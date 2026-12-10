
#include <map>
#include <mutex>
#include <array>
#include <atomic>
#include <vector>
#include <thread>
#include <iostream>
#include <unordered_set>
#include <condition_variable>
#include <boost/asio/ip/tcp.hpp>

#include "httpclient.h"
#include "tmdbutils.hpp"
#include "tmdbrequest.hpp"
#include "tmdbresponse.hpp"
#include "tmdbpoolexecutor.h"
#include "tmdbdnsresolver.hpp"
//---------------------------------------------------------------------------------------------------------------------

#define BOOST_EC_TO_SEECODE(ec) EXECERR_EECODE(true, (ec).value(), (ec).category().name(), (ec).message())
//---------------------------------------------------------------------------------------------------------------------

namespace net   = boost::asio;  // from <boost/asio.hpp>
using     tcp   = net::ip::tcp; // from <boost/asio/ip/tcp.hpp>
//---------------------------------------------------------------------------------------------------------------------

namespace Tmdb::Api
{
    enum class HostType { 
        Base,
        Image
    };

    class ConnectionHandler
    {
    private:

        struct ConnectionData
        {
            uint8_t poolSize;
            std::string host;
            std::mutex dataMutex;
            std::condition_variable dataCV;
            std::vector<std::unique_ptr<Stream::Http::HttpClient>> connections;
        };

        std::atomic<bool> shuttingDown { 0 };
        std::map<HostType, ConnectionData, std::less<>> connPool;

        void ReleaseConnection(HostType type, std::string_view host, std::unique_ptr<Stream::Http::HttpClient> httpClient)
        {
            bool reinserted          = false;
            ConnectionData &hostPool = connPool.at(type);

            {
                std::lock_guard <std::mutex> lock(hostPool.dataMutex);
                
                // Check whether the host connection pool has reloaded. 
                // This occurs with the image endpoint when the TMDB configuration is reloaded and has changed.
                // In that case, the old connection is discarded.
                if (hostPool.host == host) {
                    hostPool.connections.push_back(std::move(httpClient));
                    reinserted = true;
                }
            }

            if (reinserted)
                hostPool.dataCV.notify_one();
        }

        void CreateConfiguredClient(uint8_t poolSize, std::vector<std::unique_ptr<Stream::Http::HttpClient>>& connections, TmdbOptions& options)
        {
            Stream::Http::Timeouts timeouts = { options.timeouts.connectTimeout, options.timeouts.ioTimeout, options.timeouts.ioTimeout };

            for (uint8_t counter = 0; counter < poolSize; ++counter)
            {
                 auto &iObj = connections.emplace_back(std::make_unique<Stream::Http::HttpClient>(Stream::Http::ProtocolType::https, true));
                 iObj->SetTimeouts(timeouts);
                 iObj->SetCaFile(options.tls.caFile);
                 iObj->SetTlsGroups(options.tls.groups);
            }
        }

    public:

        class ConnectionGuard
        {
        private:

            HostType type_;
            std::string host_;
            ExecErr::SEECode error_;
            ConnectionHandler &handler_;
            std::unique_ptr<Stream::Http::HttpClient> httpClient_;

        public:

            ConnectionGuard(ConnectionHandler& handler, HostType type,
                            std::string_view host, std::unique_ptr<Stream::Http::HttpClient> httpClient, 
                            ExecErr::SEECode error = {}) : type_(type),
                                                           host_(host),
                                                           error_(std::move(error)),
                                                           handler_(handler),
                                                           httpClient_(std::move(httpClient)) {
            }

            ~ConnectionGuard()
            { 
                if (httpClient_)
                    handler_.ReleaseConnection(type_, host_, std::move(httpClient_));
            }

            Stream::Http::HttpClient* GetValidStream(TmdbDNSResolver &resolver, std::chrono::milliseconds timeout, ExecErr::SEECode &ec)
            {
                boost::system::error_code ecode;

                if (error_) {                // There is an error when the guard constructed.
                    ec = error_;
                    return nullptr;
                }
                else if (!httpClient_) {     // Safety check in case someone modifies the code and fails to initialize it.
                    ec = EXECERR_EECODE(true, -1, ExecErr::ErrorFamily::Logic(), "The HTTP client is invalid. It was not initialized upon retrieval from the pool.");
                    return nullptr;
                }
                else if (!httpClient_->IsConnected())
                {
                    auto endpoints = resolver.GetEndpoint(host_, timeout, ecode);
                    if (ecode) {
                        ec = EXECERR_EECODE(true, ecode.value(), ecode.category().name(), ecode.message());
                        return nullptr;
                    }
                    
                    httpClient_->Connect(endpoints, ecode);
                    if (ecode) {
                        ec = EXECERR_EECODE(true, ecode.value(), ecode.category().name(), ecode.message());
                        return nullptr;
                    }
                }

                return httpClient_.get();
            }
        };

        ///<  Method for create pools. The type indicates whether it is an IMAGE or BASE type endpoint. !ATTENTION!: IS NOT THREAD SAFE.
        void CreatePoolFor(HostType type, std::string_view host, uint8_t poolSize, TmdbOptions& options)
        {
            auto [itData, inserted] = connPool.try_emplace(type);

            itData->second.poolSize = poolSize;
            itData->second.host.assign(host);
            itData->second.connections.reserve(poolSize);
            CreateConfiguredClient(poolSize, itData->second.connections, options);
        }

        ///<  Method for reload pool for host. The type indicates whether it is an IMAGE or BASE type endpoint.
        void ReloadPoolFor(HostType type, std::string_view host, TmdbOptions& options)
        {
            ConnectionData &hostPool = connPool.at(type);

            {
                std::lock_guard <std::mutex> lock(hostPool.dataMutex);

                hostPool.host.assign(host);
                hostPool.connections.clear();
                CreateConfiguredClient(hostPool.poolSize, hostPool.connections, options);
            }
        }
        ///< Method for obtaining a connection for a specified endpoint. The type indicates whether it is an IMAGE or BASE type endpoint.
        ConnectionGuard AcquireConnection(HostType type, std::chrono::milliseconds timeout)
        {
            if (shuttingDown.load())
                return { *this, type, "", nullptr, EXECERR_EECODE(true, -1, 
                         ExecErr::ErrorFamily::Logic(), "Cannot obtain a connection while an application shutdown is in progress.") };

            std::string host;
            ConnectionData &hostPool = connPool.at(type);
            std::unique_ptr<Stream::Http::HttpClient> httpClient;

            {
                std::unique_lock <std::mutex> lock(hostPool.dataMutex);
                if (hostPool.connections.empty())
                {
                    hostPool.dataCV.wait_for(lock, timeout, [this, &hostPool]() { 
                        return shuttingDown.load() || !hostPool.connections.empty();
                    });

                    if (shuttingDown.load())
                        return { *this, type, "", nullptr, EXECERR_EECODE(true, -1,
                                 ExecErr::ErrorFamily::Logic(), "Operation aborted while waiting for a connection") };
                    if (hostPool.connections.empty())
                        return { *this, type, "", nullptr, EXECERR_EECODE(true, -1,
                                 ExecErr::ErrorFamily::Logic(), "Timeout expired while waiting for a connection") };
                }

                host       = hostPool.host;
                httpClient = std::move(hostPool.connections.back());
                hostPool.connections.pop_back();
            }

            return { *this, type, host, std::move(httpClient) };
        }

        ///< Method for aborting pending connections
        void AbortPending()
        {
            shuttingDown.store(true);

            for (auto& element : connPool) {
                ConnectionData &hostPool = element.second;
                {
                    std::lock_guard<std::mutex> lock(hostPool.dataMutex);
                }
                hostPool.dataCV.notify_all();
            }
        }

        ///< RAII pattern to ensure that all pending connection threads are stopped and resources are released.
        ~ConnectionHandler()
        {
            AbortPending();
        }
    };
    
    class TmdbPoolExecutor::TmdbPoolExecutorImpl
    {
    private:
        
        std::string tmdbKey;
        std::mutex configMutex;
        TmdbOptions execOptions;
        TmdbConfiguration config;
        ConnectionHandler cHandler;
        TmdbDNSResolver dnsResolver;
        std::chrono::milliseconds resolveTimeout {10000};

        template <typename ResponseBody, typename RequestBody>
        TmdbResult ExecuteRequest(ConnectionHandler::ConnectionGuard &connGuard, http::response_parser<ResponseBody> &response, http::request<RequestBody> &&request)
        {
            ExecErr::SEECode ecode;
            auto stream = connGuard.GetValidStream(dnsResolver, resolveTimeout, ecode);

            if (!ecode)
            {
                boost::system::error_code ec;

                stream->Write(std::move(request), ec);
                if (ec) return BOOST_EC_TO_SEECODE(ec);

                stream->Read(response, ec);
                if (ec) return BOOST_EC_TO_SEECODE(ec);
            }

            return ecode;
        }

        template <typename RequestFn, typename ResponseFn>
        TmdbResult ExecuteWithRetries(ConnectionHandler::ConnectionGuard& connGuard, uint8_t maxRetries, RequestFn&& buildReq, ResponseFn&& handleResp)
        {
            TmdbResult result;

            for (uint8_t counter = 0; counter < maxRetries; ++counter)
            {
                http::response_parser<http::string_body> response;
                result = ExecuteRequest<http::string_body, http::empty_body>(connGuard, response, buildReq());

                if (result)
                {
                    if ((counter + 1) == maxRetries)
                        return result;

                    std::this_thread::sleep_for(std::chrono::milliseconds(execOptions.retries.errorWaitMs));
                    continue;
                }

                result = handleResp(response);
                if (!result)
                    break;

                std::chrono::milliseconds waitTime = TmdbUtils::IsRetryable(result, counter, execOptions.retries);
                if ((counter + 1) < maxRetries && waitTime != std::chrono::milliseconds(-1))
                    std::this_thread::sleep_for(waitTime);
                else
                    return result;
            }

            return result;
        }

        TmdbResult LoadTmdbConfiguration(std::string* imgEndpoint = nullptr)
        {
            http::response_parser<http::string_body> response;
            http::request<http::empty_body> request = TmdbRequest::TmdbConfigRequest(tmdbKey);
            auto connGuard    = cHandler.AcquireConnection(HostType::Base, execOptions.timeouts.acquireTimeout);
            TmdbResult result = ExecuteRequest(connGuard, response, std::move(request));

            if (!result)
            {
                std::lock_guard <std::mutex> lock(configMutex);
                result = TmdbResponse::HandleConfigResponse(response, config);

                if (!result && imgEndpoint)
                    *imgEndpoint = config.images.baseEndpoint;
            }

            return result;
        }

        TmdbImagesConfig GetImageConfigSnapShot()
        {
            std::lock_guard <std::mutex> lock(configMutex);
            return config.images;
        }

    public:

        TmdbPoolExecutorImpl(std::string_view bearerKey, TmdbPoolOptions poolOptions, TmdbOptions&& options) : tmdbKey(bearerKey),
                                                                                                               execOptions(std::move(options))
        {
            if (bearerKey.empty())
                EXECERR_THROW(-1, ExecErr::ErrorFamily::Logic(), "Invalid bearerKey parameter, it cannot be empty.");
            
            // Set valid values for the pool size.
            poolOptions.apiPoolSize = poolOptions.apiPoolSize ? poolOptions.apiPoolSize : 1;
            poolOptions.imgPoolSize = poolOptions.imgPoolSize ? poolOptions.imgPoolSize : 1;

            if (execOptions.timeouts.connectTimeout != std::chrono::milliseconds::zero())
                resolveTimeout = execOptions.timeouts.connectTimeout;

            // Create the conection pool for the root TMDB API endpoint.
            cHandler.CreatePoolFor(HostType::Base, TmdbRequest::CXP_TMDB_BASE_ENDPOINT, poolOptions.apiPoolSize, execOptions);
            
            // We need to load the TMDB configurations to extract images sizes arrays & image endpoint.
            TmdbResult result = LoadTmdbConfiguration();
            if (result)
                EXECERR_THROW_CODE(std::move(result.error));

            // Loaded TMDB configuration then create the images connection pool.
            cHandler.CreatePoolFor(HostType::Image, config.images.baseEndpoint, poolOptions.imgPoolSize, execOptions);
        }

        ///< We ensure that the connection handler is destroyed before the DNS resolver, in order to guarantee a proper shutdown.        
        ~TmdbPoolExecutorImpl()
        {
            cHandler.AbortPending();
        }

        TmdbConfiguration GetTmdbConfig()
        {
            std::lock_guard <std::mutex> lock(configMutex);
            return config;
        }

        TmdbResult ReloadTmdbConfiguration()
        {
            std::string imgEndpoint;
            TmdbResult result = LoadTmdbConfiguration(&imgEndpoint);

            // If no error while updating Tmdb configuration then we must now recreate the connection pool
            // for the TMDB image endpoint, as the endpoint might have changed.
            if (!result)    
                cHandler.ReloadPoolFor(HostType::Image, imgEndpoint, execOptions);

            return result;
        }

        TmdbResult GetImageFromPath(std::string_view tmdbImagePath, TmdbImgProfile profile, TmdbRawImage &imgData)
        {
            ExecErr::SEECode ecode;
            TmdbImagesConfig imgConfig              = GetImageConfigSnapShot();
            http::request<http::empty_body> request = TmdbRequest::TmdbImageRequest(tmdbKey, tmdbImagePath, profile, imgConfig, ecode);

            if (ecode)
                return ecode;

            http::response_parser<http::vector_body<std::byte>> response;
            auto connGuard    = cHandler.AcquireConnection(HostType::Image, execOptions.timeouts.acquireTimeout);
            TmdbResult result = ExecuteRequest(connGuard, response, std::move(request));

            if (!result)
                return TmdbResponse::HandleImageResponse(response, imgData);

            return result;
        }

        TmdbResult GetImageFromPathToFile(std::string_view tmdbImagePath, TmdbImgProfile profile, const std::string &destinationFile)
        {
            ExecErr::SEECode ecode;
            TmdbImagesConfig imgConfig = GetImageConfigSnapShot();
            http::request<http::empty_body> request = TmdbRequest::TmdbImageRequest(tmdbKey, tmdbImagePath, profile, imgConfig, ecode);

            if (ecode)
                return ecode;

            beast::error_code ec;
            http::response_parser<http::file_body> response;

            response.body_limit(boost::none);
            response.get().body().open(destinationFile.c_str(), beast::file_mode::write, ec);

            if (ec.failed())
                return BOOST_EC_TO_SEECODE(ec);

            auto connGuard    = cHandler.AcquireConnection(HostType::Image, execOptions.timeouts.acquireTimeout);
            TmdbResult result = ExecuteRequest(connGuard, response, std::move(request));

            if (!result)
                return TmdbResponse::HandleFileImageResponse(response, destinationFile);

            return result;
        }
                
        template<typename T>
        TmdbResult SearchInformation(std::string_view name, TmdbSearchType searchType, TmdbSearchOptions options, std::vector<T>& searchData)
        {
            TmdbResult result;
            uint16_t page       = 1;
            uint16_t totalPages = 1;
            auto connGuard      = cHandler.AcquireConnection(HostType::Base, execOptions.timeouts.acquireTimeout);
            std::unordered_set<uint64_t> searchIds; // TMDB API sometimes duplicate records this allow us to save unique records.

            do
            {
                result = ExecuteWithRetries(connGuard, execOptions.retries.maxRetries, [this, name, searchType, &options, page]() {
                        return TmdbRequest::TmdbSearchRequest(tmdbKey, name, searchType, options, page);
                    },
                    [&totalPages, &searchIds, &searchData](http::response_parser<http::string_body>& response) {
                        return TmdbResponse::HandleSearchResponse(response, totalPages, searchIds, searchData);
                    }
                );

                if (result)
                    return result;

                page++;
            } while (page <= totalPages && (!options.maxPages || page <= options.maxPages));

            return result;
        }

        TmdbResult FindExternalId(std::string_view externalId, TmdbSource source, TmdbLanguage language, TmdbFindResult& findData)
        {
            http::response_parser<http::string_body> response;
            http::request<http::empty_body> request = TmdbRequest::TmdbFindRequest(tmdbKey, externalId, source, language);
            auto connGuard = cHandler.AcquireConnection(HostType::Base, execOptions.timeouts.acquireTimeout);
            TmdbResult result = ExecuteRequest(connGuard, response, std::move(request));

            if (!result)
                return TmdbResponse::HandleFindResponse(response, findData);

            return result;
        }

        TmdbResult GetPersonById(uint64_t tmdbId, TmdbPersonOptions options, TmdbPersonDetail &person)
        {
            http::response_parser<http::string_body> response;
            http::request<http::empty_body> request = TmdbRequest::TmdbPersonRequest(tmdbKey, tmdbId, options);
            auto connGuard    = cHandler.AcquireConnection(HostType::Base, execOptions.timeouts.acquireTimeout);
            TmdbResult result = ExecuteRequest(connGuard, response, std::move(request));

            if (!result)
                return TmdbResponse::HandlePersonResponse(response, person);

            return result;
        }

        TmdbResult GetEpisodeById(uint64_t tvShowId, uint32_t seasonNumber, uint32_t episodeNumber, TmdbMediaOptions options, TmdbEpisodeDetail& episode)
        {
            http::response_parser<http::string_body> response;
            http::request<http::empty_body> request = TmdbRequest::TmdbEpisodeRequest(tmdbKey, tvShowId, seasonNumber, episodeNumber, options);
            auto connGuard    = cHandler.AcquireConnection(HostType::Base, execOptions.timeouts.acquireTimeout);
            TmdbResult result = ExecuteRequest(connGuard, response, std::move(request));

            if (!result)
                return TmdbResponse::HandleEpisodeResponse(response, options, episode);

            return result;
        }

        TmdbResult GetSeasonById(uint64_t tvShowId, uint32_t seasonNumber, TmdbMediaOptions options,
                                 TmdbSeasonDetail& season, ConnectionHandler::ConnectionGuard* extConn = nullptr)
        {
            uint32_t prevEpisodeCount = season.episode_count;

            auto runSeason = [this, tvShowId, seasonNumber, &options, &season](ConnectionHandler::ConnectionGuard& guard) -> TmdbResult {
                http::response_parser<http::string_body> response;
                http::request<http::empty_body> request = TmdbRequest::TmdbSeasonRequest(tmdbKey, tvShowId, seasonNumber, options);
                TmdbResult result = ExecuteRequest<http::string_body, http::empty_body>(guard, response, std::move(request));

                if (!result)
                    return TmdbResponse::HandleSeasonResponse(response, options, season);

                return result;
            };

            TmdbResult result;
            if (extConn)
                result = runSeason(*extConn);
            else
            {
                auto localGuard = cHandler.AcquireConnection(HostType::Base, execOptions.timeouts.acquireTimeout); // Guaranteed RVO
                result = runSeason(localGuard);
            }

            if (!result && season.episode_count == 0)
                season.episode_count = prevEpisodeCount ? prevEpisodeCount : static_cast<uint32_t>(season.episodes.size());

            return result;
        }

        TmdbResult GetTvShowById(uint64_t tmdbId, TmdbTvShowOptions options, TmdbTvShowDetail& tvShow)
        {
            auto connGuard    = cHandler.AcquireConnection(HostType::Base, execOptions.timeouts.acquireTimeout);
            TmdbResult result = ExecuteWithRetries(connGuard, execOptions.retries.maxRetries,
                [this, tmdbId, &options]() {
                    return TmdbRequest::TmdbTvShowRequest(tmdbKey, tmdbId, options);
                },
                [&options, &tvShow](http::response_parser<http::string_body>& response) {
                    return TmdbResponse::HandleTvShowResponse(response, options, tvShow);
                }
            );

            if (result)
                return result;

            if (options.seasonsDetail)
            {
                TmdbMediaOptions seasonOpts{
                    options.credits,
                    false, // Do not fetch season poster galleries when hydrating full TV show
                    false, // Do not fetch season videos when hydrating full TV show
                    options.language,
                    options.fallbackLanguage
                };

                for (auto& season : tvShow.seasons)
                {
                    uint32_t seasonNumber = season.season_number;

                    result = ExecuteWithRetries(connGuard, execOptions.retries.maxRetries,
                        [this, tmdbId, seasonNumber, &seasonOpts]() {
                            return TmdbRequest::TmdbSeasonRequest(tmdbKey, tmdbId, seasonNumber, seasonOpts);
                        },
                        [&seasonOpts, &season](http::response_parser<http::string_body>& response) {
                            uint32_t prevEpisodeCount = season.episode_count;
                            TmdbResult res = TmdbResponse::HandleSeasonResponse(response, seasonOpts, season);

                            if (!res && season.episode_count == 0)
                                season.episode_count = prevEpisodeCount ? prevEpisodeCount : static_cast<uint32_t>(season.episodes.size());

                            return res;
                        }
                    );

                    if (result)
                        return result;
                }
            }

            return {};
        }

        TmdbResult GetMovieById(uint64_t tmdbId, TmdbMediaOptions options, TmdbMovieDetail& movie)
        {
            http::response_parser<http::string_body> response;
            http::request<http::empty_body> request = TmdbRequest::TmdbMovieRequest(tmdbKey, tmdbId, options);
            auto connGuard    = cHandler.AcquireConnection(HostType::Base, execOptions.timeouts.acquireTimeout);
            TmdbResult result = ExecuteRequest(connGuard, response, std::move(request));

            if (!result)
                return TmdbResponse::HandleMovieResponse(response, options, movie);

            return result;
        }

        TmdbResult GetTvShowAggregateCredits(uint64_t tvShowId, TmdbLanguage language, TmdbAggregateCredits& credits)
        {
            http::response_parser<http::string_body> response;
            http::request<http::empty_body> request = TmdbRequest::TmdbTvShowAggregateCreditsRequest(tmdbKey, tvShowId, language);
            auto connGuard    = cHandler.AcquireConnection(HostType::Base, execOptions.timeouts.acquireTimeout);
            TmdbResult result = ExecuteRequest(connGuard, response, std::move(request));

            if (!result)
                return TmdbResponse::HandleAggregateCreditsResponse(response, credits);

            return result;
        }

        TmdbResult GetSeasonAggregateCredits(uint64_t tvShowId, uint32_t seasonNumber, TmdbLanguage language, TmdbAggregateCredits& credits)
        {
            http::response_parser<http::string_body> response;
            http::request<http::empty_body> request = TmdbRequest::TmdbSeasonAggregateCreditsRequest(tmdbKey, tvShowId, seasonNumber, language);
            auto connGuard    = cHandler.AcquireConnection(HostType::Base, execOptions.timeouts.acquireTimeout);
            TmdbResult result = ExecuteRequest(connGuard, response, std::move(request));

            if (!result)
                return TmdbResponse::HandleAggregateCreditsResponse(response, credits);

            return result;
        }
    };

    /*******************************************************************************
    *                              TMDB POOL EXECUTOR                              *
    *                            PUBLIC IMPLEMENTATION                             *
    *******************************************************************************/

    //--------------------- DESTRUCTOR & MOVEMENT AS DEFAULT ----------------------
    TmdbPoolExecutor::~TmdbPoolExecutor() = default;
    TmdbPoolExecutor::TmdbPoolExecutor(TmdbPoolExecutor&&) noexcept = default;
    TmdbPoolExecutor& TmdbPoolExecutor::operator=(TmdbPoolExecutor&&) noexcept = default;


    TmdbPoolExecutor::TmdbPoolExecutor(std::string_view bearerKey, TmdbPoolOptions poolOptions, TmdbOptions &&options) {
        pimpl = std::make_unique<TmdbPoolExecutorImpl>(bearerKey, poolOptions, std::move(options));
    }

    TmdbConfiguration TmdbPoolExecutor::GetTmdbConfig() {
        return pimpl->GetTmdbConfig();
    }

    TmdbResult TmdbPoolExecutor::ReloadTmdbConfiguration() {
        return pimpl->ReloadTmdbConfiguration();
    }

    TmdbResult TmdbPoolExecutor::GetImageFromPath(std::string_view tmdbImagePath, TmdbImgProfile profile, TmdbRawImage &imgData) {
        return pimpl->GetImageFromPath(tmdbImagePath, profile, imgData);
    }

    TmdbResult TmdbPoolExecutor::GetImageFromPathToFile(std::string_view tmdbImagePath, TmdbImgProfile profile, const std::string &destinationFile) {
        return pimpl->GetImageFromPathToFile(tmdbImagePath, profile, destinationFile);
    }

    TmdbResult TmdbPoolExecutor::SearchPerson(std::string_view name, const TmdbSearchOptions options, std::vector<TmdbPersonResult> &persons) {
        return pimpl->SearchInformation<TmdbPersonResult>(name, TmdbSearchType::person, options, persons);
    }

    TmdbResult TmdbPoolExecutor::SearchMovie (std::string_view name, const TmdbSearchOptions options, std::vector<TmdbMovieResult> &movies)   {
        return pimpl->SearchInformation<TmdbMovieResult>(name, TmdbSearchType::movie, options, movies);
    }

    TmdbResult TmdbPoolExecutor::SearchTvShow(std::string_view name, const TmdbSearchOptions options, std::vector<TmdbTvShowResult> &tvShows) {
        return pimpl->SearchInformation<TmdbTvShowResult>(name, TmdbSearchType::tv, options, tvShows);
    }

    TmdbResult TmdbPoolExecutor::FindExternalId(std::string_view externalId, TmdbSource source, TmdbLanguage language, TmdbFindResult& findData) {
        return pimpl->FindExternalId(externalId, source, language, findData);
    }

    TmdbResult TmdbPoolExecutor::GetPersonById(uint64_t tmdbId, TmdbPersonOptions options, TmdbPersonDetail &person) {
        return pimpl->GetPersonById(tmdbId, options, person);
    }

    TmdbResult TmdbPoolExecutor::GetEpisodeById(uint64_t tvShowId, uint32_t seasonNumber, uint32_t episodeNumber, TmdbMediaOptions options, TmdbEpisodeDetail& episode) {
        return pimpl->GetEpisodeById(tvShowId, seasonNumber, episodeNumber, options, episode);
    }

    TmdbResult TmdbPoolExecutor::GetSeasonById(uint64_t tvShowId, uint32_t seasonNumber, TmdbMediaOptions options, TmdbSeasonDetail& season) {
        return pimpl->GetSeasonById(tvShowId, seasonNumber, options, season);
    }

    TmdbResult TmdbPoolExecutor::GetTvShowById(uint64_t tmdbId, TmdbTvShowOptions options, TmdbTvShowDetail& tvShow) {
        return pimpl->GetTvShowById(tmdbId, options, tvShow);
    }

    TmdbResult TmdbPoolExecutor::GetMovieById(uint64_t tmdbId, TmdbMediaOptions options, TmdbMovieDetail& movie) {
        return pimpl->GetMovieById(tmdbId, options, movie);
    }

    TmdbResult TmdbPoolExecutor::GetTvShowAggregateCredits(uint64_t tvShowId, TmdbLanguage language, TmdbAggregateCredits& credits) {
        return pimpl->GetTvShowAggregateCredits(tvShowId, language, credits);
    }

    TmdbResult TmdbPoolExecutor::GetSeasonAggregateCredits(uint64_t tvShowId, uint32_t seasonNumber, TmdbLanguage language, TmdbAggregateCredits& credits) {
        return pimpl->GetSeasonAggregateCredits(tvShowId, seasonNumber, language, credits);
    }

}
//---------------------------------------------------------------------------------------------------------------------