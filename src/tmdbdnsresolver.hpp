#ifndef TMDB_DNSRESOLVER_H
#define TMDB_DNSRESOLVER_H
//---------------------------------------------------------------------------------------------------------------------

#include <map>
#include <mutex>
#include <chrono>
#include <thread>
#include <string>
#include <future>
#include <atomic>
#include <string_view>
#include <shared_mutex>
#include <condition_variable>
#include <boost/asio/ip/tcp.hpp>
#include <boost/system/error_code.hpp>
//---------------------------------------------------------------------------------------------------------------------

namespace Tmdb::Api
{
    class TmdbDNSResolver
    {
    private:

        static constexpr std::string_view CXP_SECURE_PROTOCOL = "https";

        struct CachedEntry
        {
            bool isResolving;
            std::chrono::steady_clock::time_point timestamp;
            boost::asio::ip::tcp::resolver::results_type endpoint;
        };

        struct ResolveGuard
        {
            bool isReleased;
            TmdbDNSResolver& resolver_;
            std::map<std::string, CachedEntry, std::less<>>::iterator targetIt;

            ResolveGuard(TmdbDNSResolver& resolver) : isReleased(false), resolver_(resolver), targetIt(resolver.dnsCache.end()) {
                resolver_.inFlightOps.fetch_add(1);
            }

            ~ResolveGuard()
            {
                if (!isReleased && targetIt != resolver_.dnsCache.end())
                {
                    {
                        std::unique_lock<std::shared_mutex> lock(resolver_.cacheMutex);
                        resolver_.dnsCache.erase(targetIt);
                    }

                    resolver_.cacheCV.notify_all();
                }

                if (resolver_.inFlightOps.fetch_sub(1) == 1 && resolver_.shuttingDown.load()) {
                    std::lock_guard<std::mutex> lock(resolver_.shutdownMutex);
                    resolver_.shutdownCV.notify_one();
                }
            }
        };

        boost::asio::ip::tcp::resolver::results_type ResolveDomain(std::string_view host, std::chrono::milliseconds timeout, boost::system::error_code &ec)
        {
            auto promise = std::make_shared<std::promise<std::pair<boost::system::error_code,boost::asio::ip::tcp::resolver::results_type>>>();
            auto future  = promise->get_future();
            std::string domain(host);

            std::thread([host = std::move(domain), promise]()
            {
                boost::system::error_code ec;
                static boost::asio::io_context ioc;
                boost::asio::ip::tcp::resolver resolver(ioc);

                auto result = resolver.resolve(host, CXP_SECURE_PROTOCOL, ec);
                promise->set_value({ ec, std::move(result) });

            }).detach();

            if (future.wait_for(timeout) == std::future_status::timeout) {
                ec = boost::asio::error::timed_out;
                return boost::asio::ip::tcp::resolver::results_type();
            }
            
            auto [error, endpoints] = future.get();
            ec                      = error;

            return endpoints;
        }

        std::mutex shutdownMutex;
        std::shared_mutex cacheMutex;
        std::chrono::seconds expireTTL;
        std::atomic<bool> shuttingDown;
        std::atomic<uint64_t> inFlightOps;
        std::condition_variable shutdownCV;
        std::condition_variable_any cacheCV;
        std::map<std::string, CachedEntry, std::less<>> dnsCache;

    public:

        TmdbDNSResolver(std::chrono::seconds ttl = std::chrono::seconds(300)) : expireTTL(ttl), shuttingDown(false), inFlightOps(0) {
        }

        ~TmdbDNSResolver()
        {
            shuttingDown.store(true);
            
            {
                std::unique_lock<std::shared_mutex> lock(cacheMutex);
            }

            cacheCV.notify_all();

            std::unique_lock<std::mutex> dstLock(shutdownMutex);
            shutdownCV.wait(dstLock, [this]() {
                return inFlightOps.load() == 0;
            });
        }

        boost::asio::ip::tcp::resolver::results_type GetEndpoint(std::string_view host, std::chrono::milliseconds timeout, boost::system::error_code &ec)
        {
            try
            {
                if (shuttingDown.load()) {
                    ec = boost::asio::error::shut_down;
                    return boost::asio::ip::tcp::resolver::results_type();
                }

                ResolveGuard guard{ *this };
                std::map<std::string, CachedEntry, std::less<>>::iterator currentIt;

                ec.clear();
                while (true)
                {
                    // 1. Find in cache. Read lock
                    {
                        std::shared_lock<std::shared_mutex> readLock(cacheMutex);

                        auto itDns = dnsCache.find(host);
                        if (itDns != dnsCache.end())
                        {
                            auto now = std::chrono::steady_clock::now();
                            if (!itDns->second.isResolving && (now - itDns->second.timestamp < expireTTL))
                                return itDns->second.endpoint;
                            else if (itDns->second.isResolving)
                            {
                                // Here release the mutex an sleep until finish.
                                cacheCV.wait(readLock, [this, host]() {
                                    auto it = dnsCache.find(host);
                                    return shuttingDown.load() || it == dnsCache.end() || !it->second.isResolving;
                                });

                                // Something or someone woke us up so adquire again the mutex and check if not aborted. If not check record again.
                                if (shuttingDown.load()) {
                                    ec = boost::asio::error::operation_aborted;
                                    return boost::asio::ip::tcp::resolver::results_type();
                                }

                                continue;
                            }
                        }
                    }

                    // 2. Double check. Write lock
                    {
                        std::unique_lock<std::shared_mutex> writeLock(cacheMutex);

                        auto check_it = dnsCache.find(host);  // Check if another thread executed this before us so DNS record exists
                        if (check_it != dnsCache.end())
                        {
                            if (check_it->second.isResolving) // Is updating by another thread then wait for it.
                                continue;

                            currentIt = check_it;
                            currentIt->second.isResolving = true;
                        }
                        else
                            currentIt = dnsCache.emplace(host, CachedEntry{ true, std::chrono::steady_clock::now(), boost::asio::ip::tcp::resolver::results_type() }).first;

                        guard.targetIt = currentIt; // Pass the iterator to the Guard to use it when exception.                            
                    }

                    break;
                }

                // If we have reached this point, it is because the DNS record has expired or is not in the cache, so we must perform a resolution operation.
                // 3. Resolve domain
                auto resolvedEnpoint = ResolveDomain(host, timeout, ec);

                // 4. Update the DNS cache if not error
                if (!ec)
                {
                    {
                        std::unique_lock<std::shared_mutex> write_lock(cacheMutex);

                        currentIt->second.endpoint    = resolvedEnpoint;
                        currentIt->second.timestamp   = std::chrono::steady_clock::now();
                        currentIt->second.isResolving = false;
                        guard.isReleased = true;
                    }

                    cacheCV.notify_all();
                }

                return resolvedEnpoint;
            }
            catch (const std::bad_alloc&)                { ec = boost::system::errc::make_error_code(boost::system::errc::not_enough_memory); }
            catch (const boost::system::system_error& e) { ec = e.code();                                                                     }
            catch (...)                                  { ec = boost::system::errc::make_error_code(boost::system::errc::interrupted);       }

            return boost::asio::ip::tcp::resolver::results_type();
        }

        boost::asio::ip::tcp::resolver::results_type GetEndpoint(std::string_view host, std::chrono::milliseconds timeout)
        {
            boost::system::error_code ec;
            boost::asio::ip::tcp::resolver::results_type endpoints = GetEndpoint(host,timeout,ec);

            if (ec)
                throw boost::system::system_error(ec);

            return endpoints;
        }
    };
}
//---------------------------------------------------------------------------------------------------------------------
#endif