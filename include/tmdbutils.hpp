#ifndef TMDB_UTILS_HPP
#define TMDB_UTILS_HPP
//---------------------------------------------------------------------------------------------------------------------

#include <cmath>
#include <random>
#include <chrono>
#include <algorithm>
#include <string_view>

#include "tmdbdefs.hpp"
//---------------------------------------------------------------------------------------------------------------------

namespace Tmdb::Api
{
    class TmdbUtils
    {
    private:

        static constexpr char toLower(char c) noexcept {
            return (c >= 'A' && c <= 'Z') ? (c + ('a' - 'A')) : c;
        }

        static constexpr bool iequals(std::string_view lhs, std::string_view rhs) noexcept
        {
            if (lhs.size() != rhs.size())
                return false;

            for (size_t i = 0; i < lhs.size(); ++i)
            {
                if (toLower(lhs[i]) != toLower(rhs[i]))
                    return false;
            }

            return true;
        }

    public:

        static constexpr std::string_view GetIETFLanguage(TmdbLanguage lang) noexcept
        {   
            switch (lang)
            {
                case TmdbLanguage::none:
                case TmdbLanguage::en_US: return "en-US";
                case TmdbLanguage::en_GB: return "en-GB";
                case TmdbLanguage::es_MX: return "es-MX";
                case TmdbLanguage::es_ES: return "es-ES";
                case TmdbLanguage::es_AR: return "es-AR";
                case TmdbLanguage::pt_BR: return "pt-BR";
                case TmdbLanguage::pt_PT: return "pt-PT";
                case TmdbLanguage::fr_FR: return "fr-FR";
                case TmdbLanguage::it_IT: return "it-IT";
                case TmdbLanguage::de_DE: return "de-DE";
                case TmdbLanguage::ja_JP: return "ja-JP";
                case TmdbLanguage::ko_KR: return "ko-KR";
                case TmdbLanguage::zh_CN: return "zh-CN";
                case TmdbLanguage::ru_RU: return "ru-RU";
            }

            return "en-US";
        }

        static constexpr std::string_view GetImageProfileString(TmdbImgSize size) noexcept
        {
            switch (size)
            {
                case TmdbImgSize::w45:      return "w45";
                case TmdbImgSize::w92:      return "w92";
                case TmdbImgSize::w154:     return "w154";
                case TmdbImgSize::w185:     return "w185";
                case TmdbImgSize::w300:     return "w300";
                case TmdbImgSize::w342:     return "w342";
                case TmdbImgSize::w500:     return "w500";
                case TmdbImgSize::w780:     return "w780";
                case TmdbImgSize::w1280:    return "w1280";
                case TmdbImgSize::h632:     return "h632";
                case TmdbImgSize::original: return "original";
            }

            return "original";
        }

        static constexpr uint32_t GetImageProfileSize(TmdbImgSize size) noexcept
        {
            switch (size)
            {
                case TmdbImgSize::w45:      return 45;
                case TmdbImgSize::w92:      return 92;
                case TmdbImgSize::w154:     return 154;
                case TmdbImgSize::w185:     return 185;
                case TmdbImgSize::w300:     return 300;
                case TmdbImgSize::w342:     return 342;
                case TmdbImgSize::w500:     return 500;
                case TmdbImgSize::w780:     return 780;
                case TmdbImgSize::w1280:    return 1280;
                case TmdbImgSize::h632:     return 632;
                case TmdbImgSize::original: return TmdbImgProfile::GetOriginalSize();
            }

            return TmdbImgProfile::GetOriginalSize();
        }

        static constexpr std::string_view GetSearchType(TmdbSearchType type) noexcept
        {
            switch (type)
            {
                case TmdbSearchType::person: return "person";
                case TmdbSearchType::movie:  return "movie";
                case TmdbSearchType::tv:     return "tv";
            }

            return "";
        }

        static constexpr std::string_view GetCreditType(TmdbCreditType type) noexcept
        {
            switch (type)
            {
                case TmdbCreditType::tv:     return "tv_credits";
                case TmdbCreditType::movie:  return "movie_credits";
                case TmdbCreditType::all:    return "movie_credits,tv_credits";
                default: break;
            }

            return "";
        }

        static constexpr std::string_view GetImageTypeName(TmdbImgType type) noexcept
        {
            switch (type)
            {
                case TmdbImgType::backdrop: return "backdrop";
                case TmdbImgType::logo:     return "logo";
                case TmdbImgType::poster:   return "poster";
                case TmdbImgType::profile:  return "profile";
                case TmdbImgType::still:    return "still";
                default: break;
            }

            return "";
        }
        
        static constexpr std::string_view GetVideoTypeName(VideoType type) noexcept
        {
            switch (type)
            {
                case VideoType::Trailer:         return "Trailer";
                case VideoType::Teaser:          return "Teaser";
                case VideoType::Clip:            return "Clip";
                case VideoType::Featurette:      return "Featurette";
                case VideoType::BehindTheScenes: return "Behind the Scenes";
                case VideoType::Bloopers:        return "Bloopers";
                default: break;
            }

            return "Unknown";
        }

        static constexpr VideoType GetVideoType(std::string_view typeStr) noexcept
        {
            if      (iequals(typeStr, "trailer"))           return VideoType::Trailer;
            else if (iequals(typeStr, "teaser"))            return VideoType::Teaser;
            else if (iequals(typeStr, "clip"))              return VideoType::Clip;
            else if (iequals(typeStr, "featurette"))        return VideoType::Featurette;
            else if (iequals(typeStr, "behind the scenes")) return VideoType::BehindTheScenes;
            else if (iequals(typeStr, "bloopers"))          return VideoType::Bloopers;

            return VideoType::Unknown;
        }

        static constexpr std::string_view GetVideoSiteName(VideoSite type) noexcept
        {
            switch (type)
            {
                case VideoSite::YouTube: return "YouTube";
                case VideoSite::Vimeo:   return "Vimeo";
                default: break;
            }

            return "Unknown";
        }

        static constexpr VideoSite GetVideoSite(std::string_view siteStr) noexcept
        {
            if      (iequals(siteStr, "youtube")) return VideoSite::YouTube;
            else if (iequals(siteStr, "vimeo"))   return VideoSite::Vimeo;

            return VideoSite::Unknown;
        }

        static std::string_view GetSourceString(TmdbSource source) noexcept
        {
            switch (source)
            {
                case TmdbSource::imdb_id:      return "imdb_id";
                case TmdbSource::tvdb_id:      return "tvdb_id";
                case TmdbSource::wikidata_id:  return "wikidata_id";
                case TmdbSource::facebook_id:  return "facebook_id";
                case TmdbSource::instagram_id: return "instagram_id";
                case TmdbSource::twitter_id:   return "twitter_id";
                case TmdbSource::tiktok_id:    return "tiktok_id";
                case TmdbSource::youtube_id:   return "youtube_id";
            }

            return "";
        }

        static std::chrono::milliseconds CalculateTmdbJitter(uint8_t retry, const TmdbRetryPolicy &retPolicy)
        {
            thread_local std::mt19937 gen(std::random_device{}());
            double expMs      = retPolicy.baseTimeMs * std::pow(2, retry);
            uint32_t maxRange = (expMs >= retPolicy.maxWaitTimeMs) ? retPolicy.maxWaitTimeMs : static_cast<uint32_t>(expMs);

            // Ensure max range is not < minWaitTimeMs
            if (maxRange < retPolicy.minWaitTimeMs)
                maxRange = retPolicy.minWaitTimeMs;

            // Full Jitter: Random between minWaitTimeMs and max range.
            std::uniform_int_distribution<uint32_t> dis(retPolicy.minWaitTimeMs, maxRange);

            return std::chrono::milliseconds(dis(gen));
        }

        static std::chrono::milliseconds IsRetryable(const TmdbResult& result, uint8_t retry, const TmdbRetryPolicy &retPolicy)
        {
            if (result)
            {
                std::string_view family(result.error.name);

                // rate limit y server errors
                if (family == TmdbErrorFamily::HttpCode())
                {
                    if (result.error.code != 429 && result.error.code < 500)
                        return std::chrono::milliseconds(-1);
                    if (result.error.code == 429 || result.error.code == 503)
                    {
                        if (result.retryAfter.has_value())
                            return result.retryAfter.value();

                        // Calculate the "Retry-After" time based on the retries.
                        return CalculateTmdbJitter(retry, retPolicy);
                    }

                    // Is other server error wait the default time
                    return std::chrono::milliseconds(retPolicy.errorWaitMs);
                }

                // bad response
                if (family == TmdbErrorFamily::HttpResponse())
                    return std::chrono::milliseconds(-1);
                // shutdown, invalid params
                if (family == ExecErr::ErrorFamily::Logic())
                    return std::chrono::milliseconds(-1);
                // memory errors or invalid access like out range, ...
                if (family == ExecErr::ErrorFamily::StdLib())
                    return std::chrono::milliseconds(-1);
            }

            // Network Error
            return std::chrono::milliseconds(retPolicy.errorWaitMs);
        }
    };
}
//---------------------------------------------------------------------------------------------------------------------
#endif
