#ifndef TMDB_REQUEST_HPP
#define TMDB_REQUEST_HPP
//---------------------------------------------------------------------------------------------------------------------

#include <limits>
#include <optional>
#include <boost/beast/http.hpp>
#include <boost/beast/core.hpp>

#include "tmdbmap.h"
#include "tmdbdefs.hpp"
#include "tmdbutils.hpp"
#include "ansistrutils.hpp"
//---------------------------------------------------------------------------------------------------------------------

namespace Tmdb::Api
{
	class TmdbRequest
	{
	private:

		// Common headers
		static constexpr const uint16_t CXP_HTTP_VER        = 11;
		static constexpr std::string_view CXP_USER_AGENT    = "boost-beast/1.0.0_x86_64";
		static constexpr std::string_view CXP_TYPE_ACCEPT   = "*/*";

		// Static Targets. First define the TMDB API VERSION
		#define TMDB_API_VERSION "3"
		static constexpr std::string_view CXP_TARGET_CONFIG = "/" TMDB_API_VERSION "/configuration";
		static constexpr std::string_view CXP_TARGET_SEARCH = "/" TMDB_API_VERSION "/search/";
		static constexpr std::string_view CXP_TARGET_FIND   = "/" TMDB_API_VERSION "/find/";
		static constexpr std::string_view CXP_TARGET_PERSON = "/" TMDB_API_VERSION "/person/";
		static constexpr std::string_view CXP_TARGET_MOVIE  = "/" TMDB_API_VERSION "/movie/";
		static constexpr std::string_view CXP_TARGET_TV     = "/" TMDB_API_VERSION "/tv/";
		#undef  TMDB_API_VERSION

		template<bool isRequest, class Body, class Fields>
		static void SetReqHeaders(boost::beast::http::message<isRequest, Body, Fields>& request, std::string_view host, std::string_view bearerKey)
		{
			std::string authorization("Bearer ");

			authorization.append(bearerKey);

			request.keep_alive(true);
			request.set(boost::beast::http::field::host, host);
			request.set(boost::beast::http::field::accept, CXP_TYPE_ACCEPT);
			request.set(boost::beast::http::field::user_agent, CXP_USER_AGENT);
			request.set(boost::beast::http::field::authorization, authorization);
		}

		static std::string GetTargetForImagePath(std::string_view imgPath, TmdbImgProfile profile, TmdbImagesConfig &config)
		{
			if (!config.baseTarget.empty() && !imgPath.empty())
			{	
				std::string target(config.baseTarget);
				std::string imgSizeStr(TmdbUtils::GetImageProfileString(profile.GetSize()));      // Get image profile size string.
				const auto &imgMap  = config.imgSizes.at(static_cast<size_t>(profile.GetType())); // Get the map for the profile type.
				const auto itMap    = imgMap.find(imgSizeStr);                                    // Find the profile in the TMDB images config array.
				
				// If the profile was not found in the TMDB size array configuration, let's try to get the closest match.
				if (itMap == imgMap.end())
				{
					uint32_t imgSize    = TmdbUtils::GetImageProfileSize(profile.GetSize());
					uint32_t difference = (std::numeric_limits<uint32_t>::max)();
					uint32_t result     = 0;

					for (const auto& [key, size] : imgMap)
					{
						result = (size > imgSize) ? (size - imgSize) : (imgSize - size);
						if (result < difference || (result == difference && size > imgSize)) {
							difference = result;
							imgSizeStr = key;
						}
					}

					// If not have valid image size string then return
					if (imgSizeStr.empty())
						return std::string();
				}

				target += imgSizeStr;
				// Check if image path starts with slash, if not add it
				if (imgPath.front() != '/')
					target += '/';
				// Add the path to the target
				target += imgPath;

				return target;
			}

			return std::string();
		}

		static std::string SetSimpleLanguage(TmdbLanguage language, bool hasQuery)
		{
			if (language != TmdbLanguage::none && language != TmdbLanguage::en_US)
			{
				std::string data = hasQuery ? "&language=" : "?language=";
				data += TmdbUtils::GetIETFLanguage(language);
				return data;
			}

			return "";
		}

		static std::string SetProductionLanguage(TmdbLanguage language, TmdbLanguage fallbackLang, bool images, bool videos, bool hasQuery)
		{
			std::string data = SetSimpleLanguage(language, hasQuery);

			if (!data.empty())
			{
				std::string appendVideos;
				std::string reqIETFLang(TmdbUtils::GetIETFLanguage(language)); // Language with region.
				std::string reqLang = reqIETFLang.substr(0, 2);                // Language without region.

				// For videos we set a fallback global lang.
				if (videos)
					appendVideos = "&include_video_language=" + reqIETFLang + "," + reqLang;

				// Check if have fallback language and is not the same that main language
				if (fallbackLang != TmdbLanguage::none && fallbackLang != language && (videos || images))
				{
					std::string fallbackIETFLang(TmdbUtils::GetIETFLanguage(fallbackLang));
					std::string fallLang = fallbackIETFLang.substr(0, 2);

					if (videos) {
						if (fallbackLang != TmdbLanguage::en_US)
							appendVideos += "," + fallbackIETFLang + "," + fallLang;
						else
							appendVideos += "," + fallLang;
					}

					if (images)
						data += "&include_image_language=" + reqLang + "," + fallLang + ",null";
				}

				data += appendVideos;
			}

			return data;
		}

	public:

		static constexpr std::string_view CXP_TMDB_BASE_ENDPOINT = "api.themoviedb.org";

		static boost::beast::http::request<boost::beast::http::empty_body>
		TmdbConfigRequest(std::string_view bearerKey)
		{
			boost::beast::http::request<boost::beast::http::empty_body> request{ boost::beast::http::verb::get, CXP_TARGET_CONFIG, CXP_HTTP_VER };
			SetReqHeaders(request, CXP_TMDB_BASE_ENDPOINT, bearerKey);

			return request;
		}

		static boost::beast::http::request<boost::beast::http::empty_body>
		TmdbImageRequest(std::string_view bearerKey, std::string_view imgPath, TmdbImgProfile profile, TmdbImagesConfig &config, ExecErr::SEECode &ecode)
		{
			std::string target = GetTargetForImagePath(imgPath, profile, config);
			boost::beast::http::request<boost::beast::http::empty_body> request{ boost::beast::http::verb::get, target, CXP_HTTP_VER };
			SetReqHeaders(request, config.baseEndpoint, bearerKey);

			if (target.empty())
				ecode = EXECERR_EECODE(true, -1, ExecErr::ErrorFamily::Logic(), "The image target cannot be created. One or more values are invalid.");
			
			return request;
		}

		static boost::beast::http::request<boost::beast::http::empty_body>
		TmdbFindRequest(std::string_view bearerKey, std::string_view externalId, TmdbSource source, TmdbLanguage language)
		{
			std::string target(CXP_TARGET_FIND);

			target += externalId;
			target += "?external_source=";
			target += TmdbUtils::GetSourceString(source);
			target += SetSimpleLanguage(language, true);

			boost::beast::http::request<boost::beast::http::empty_body> request{ boost::beast::http::verb::get, target, CXP_HTTP_VER };
			SetReqHeaders(request, CXP_TMDB_BASE_ENDPOINT, bearerKey);

			return request;
		}

		static boost::beast::http::request<boost::beast::http::empty_body>
		TmdbSearchRequest(std::string_view bearerKey, std::string_view name, TmdbSearchType type, TmdbSearchOptions options, uint16_t page)
		{
			std::string target(CXP_TARGET_SEARCH);

			target += TmdbUtils::GetSearchType(type);
			target += "?query=" + StrUtils::CAnsiStr::PercentEncode(name, StrUtils::EUriStyles::ENCODE_URI_COMPONENT);
			target += (options.adultContent) ? "&include_adult=true" : "&include_adult=false";
			target += SetSimpleLanguage(options.language, true);

			if (type == TmdbSearchType::tv && options.year)
				target += "&first_air_date_year="  + std::to_string(options.year.value());
			else if (type == TmdbSearchType::movie && options.year)
				target += "&primary_release_year=" + std::to_string(options.year.value());

			target += "&page=" + std::to_string(page);

			boost::beast::http::request<boost::beast::http::empty_body> request{ boost::beast::http::verb::get, target, CXP_HTTP_VER };
			SetReqHeaders(request, CXP_TMDB_BASE_ENDPOINT, bearerKey);

			return request;
		}

		static boost::beast::http::request<boost::beast::http::empty_body>
		TmdbPersonRequest(std::string_view bearerKey, uint64_t tmdbId, TmdbPersonOptions options)
		{
			std::string target(CXP_TARGET_PERSON);
			std::string appendTo;

			target += std::to_string(tmdbId);
			if (options.credits != TmdbCreditType::none || options.images)
			{
				target   += "?append_to_response=";
				appendTo += TmdbUtils::GetCreditType(options.credits);
				
				if (options.images)
				{
					if (appendTo.empty()) appendTo += "images";
					else                  appendTo += ",images";
				}
			}

			target += appendTo;
			target += SetSimpleLanguage(options.language, !appendTo.empty());
			boost::beast::http::request<boost::beast::http::empty_body> request{ boost::beast::http::verb::get, target, CXP_HTTP_VER };
			SetReqHeaders(request, CXP_TMDB_BASE_ENDPOINT, bearerKey);

			return request;
		}

		static boost::beast::http::request<boost::beast::http::empty_body>
		TmdbEpisodeRequest(std::string_view bearerKey, uint64_t tvShowId, uint32_t seasonNumber, uint32_t episodeNumber, TmdbMediaOptions options)
		{
			bool hasQuery = false;
			std::string append;
			std::string target(CXP_TARGET_TV);

			target += std::to_string(tvShowId) + "/season/" + std::to_string(seasonNumber) + "/episode/" + std::to_string(episodeNumber);

			if (options.credits) append += "credits,";
			if (options.images)  append += "images,";
			if (options.videos)  append += "videos,";

			if (!append.empty())
			{
				append.pop_back(); // Remove trailing comma
				target  += "?append_to_response=" + append;
				hasQuery = true;
			}

			target += SetProductionLanguage(options.language, options.fallbackLanguage, options.images, options.videos, hasQuery);

			boost::beast::http::request<boost::beast::http::empty_body> request{ boost::beast::http::verb::get, target, CXP_HTTP_VER };
			SetReqHeaders(request, CXP_TMDB_BASE_ENDPOINT, bearerKey);

			return request;
		}

		static boost::beast::http::request<boost::beast::http::empty_body>
		TmdbSeasonRequest(std::string_view bearerKey, uint64_t tvShowId, uint32_t seasonNumber, TmdbMediaOptions options)
		{
			std::string target(CXP_TARGET_TV);

			// Always include videos to get the season trailer.
			target += std::to_string(tvShowId) + "/season/" + std::to_string(seasonNumber) + "?append_to_response=videos";
			target += (options.credits) ? ",credits" : "";
			target += (options.images) ? ",images" : "";
			target += SetProductionLanguage(options.language, options.fallbackLanguage, options.images, true, true);

			boost::beast::http::request<boost::beast::http::empty_body> request{ boost::beast::http::verb::get, target, CXP_HTTP_VER };
			SetReqHeaders(request, CXP_TMDB_BASE_ENDPOINT, bearerKey);

			return request;
		}

		static boost::beast::http::request<boost::beast::http::empty_body>
		TmdbTvShowRequest(std::string_view bearerKey, uint64_t tmdbId, TmdbTvShowOptions options)
		{
			std::string target(CXP_TARGET_TV);

			// Always include videos to get the trailer.
			target += std::to_string(tmdbId) + "?append_to_response=videos";
			target += (options.credits) ? ",credits" : "";
			target += (options.images) ? ",images" : "";
			target += SetProductionLanguage(options.language, options.fallbackLanguage, options.images, true, true);

			boost::beast::http::request<boost::beast::http::empty_body> request{ boost::beast::http::verb::get, target, CXP_HTTP_VER };
			SetReqHeaders(request, CXP_TMDB_BASE_ENDPOINT, bearerKey);

			return request;
		}

		static boost::beast::http::request<boost::beast::http::empty_body>
		TmdbMovieRequest(std::string_view bearerKey, uint64_t tmdbId, TmdbMediaOptions options)
		{
			std::string target(CXP_TARGET_MOVIE);

			// Always include videos to get the trailer.
			target += std::to_string(tmdbId) + "?append_to_response=videos";
			target += (options.credits) ? ",credits" : "";
			target += (options.images) ? ",images" : "";
			target += SetProductionLanguage(options.language, options.fallbackLanguage, options.images, true, true);

			boost::beast::http::request<boost::beast::http::empty_body> request{ boost::beast::http::verb::get, target, CXP_HTTP_VER };
			SetReqHeaders(request, CXP_TMDB_BASE_ENDPOINT, bearerKey);

			return request;
		}

		static boost::beast::http::request<boost::beast::http::empty_body>
		TmdbTvShowAggregateCreditsRequest(std::string_view bearerKey, uint64_t tvShowId, TmdbLanguage language)
		{
			std::string target(CXP_TARGET_TV);

			target += std::to_string(tvShowId) + "/aggregate_credits";
			target += SetSimpleLanguage(language, false);

			boost::beast::http::request<boost::beast::http::empty_body> request{ boost::beast::http::verb::get, target, CXP_HTTP_VER };
			SetReqHeaders(request, CXP_TMDB_BASE_ENDPOINT, bearerKey);

			return request;
		}

		static boost::beast::http::request<boost::beast::http::empty_body>
		TmdbSeasonAggregateCreditsRequest(std::string_view bearerKey, uint64_t tvShowId, uint32_t seasonNumber, TmdbLanguage language)
		{
			std::string target(CXP_TARGET_TV);

			target += std::to_string(tvShowId) + "/season/" + std::to_string(seasonNumber) + "/aggregate_credits";
			target += SetSimpleLanguage(language, false);

			boost::beast::http::request<boost::beast::http::empty_body> request{ boost::beast::http::verb::get, target, CXP_HTTP_VER };
			SetReqHeaders(request, CXP_TMDB_BASE_ENDPOINT, bearerKey);

			return request;
		}
	};
}
//---------------------------------------------------------------------------------------------------------------------
#endif