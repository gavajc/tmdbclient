
#include <charconv>
#include <boost/url.hpp>
#include <boost/json.hpp>

#include "tmdbutils.hpp"
#include "tmdbmapinvoke.h"
#include "ansistrutils.hpp"
//---------------------------------------------------------------------------------------------------------------------

constexpr std::string_view CXP_EMPTY_STR           = "";
constexpr std::string_view CXP_JOB_CREATOR         = "Creator";
constexpr std::string_view CXP_TV_MEDIA_TYPE       = "tv";
constexpr std::string_view CXP_MOVIE_MEDIA_TYPE    = "movie";
constexpr std::string_view CXP_TMDB_JOB_DEPARTMENT = "known_for_department";
constexpr std::string_view CXP_TMDB_PAGE           = "page";
constexpr std::string_view CXP_TMDB_RESULTS        = "results";
constexpr std::string_view CXP_TMDB_TOTAL_PAGES    = "total_pages";
constexpr std::string_view CXP_TMDB_KNOWN_FOR      = "known_for";
constexpr std::string_view CXP_TMDB_MEDIA_TYPE     = "media_type";
constexpr std::string_view CXP_TMDB_SHOW_ID        = "show_id";
constexpr std::string_view CXP_TMDB_ID             = "id";
constexpr std::string_view CXP_TMDB_NAME           = "name";
constexpr std::string_view CXP_TMDB_LOGO_PATH      = "logo_path";
constexpr std::string_view CXP_TMDB_ORIG_COUNTRY   = "origin_country";
constexpr std::string_view CXP_TMDB_ADULT          = "adult";
constexpr std::string_view CXP_TMDB_GENDER         = "gender";
constexpr std::string_view CXP_TMDB_PROFILES_ARRAY = "profiles";
constexpr std::string_view CXP_TMDB_ORIG_NAME      = "original_name";
constexpr std::string_view CXP_TMDB_PROF_PATH      = "profile_path";
constexpr std::string_view CXP_TMDB_CHARACTER      = "character";
constexpr std::string_view CXP_TMDB_JOB            = "job";
constexpr std::string_view CXP_TMDB_CAST           = "cast";
constexpr std::string_view CXP_TMDB_CREW           = "crew";
constexpr std::string_view CXP_TMDB_RUNTIME        = "runtime";
constexpr std::string_view CXP_TMDB_EPISODE_NUM    = "episode_number";
constexpr std::string_view CXP_TMDB_SEASON_NUM     = "season_number";
constexpr std::string_view CXP_TMDB_VOTE_AVERAGE   = "vote_average";
constexpr std::string_view CXP_TMDB_AIR_DATE       = "air_date";
constexpr std::string_view CXP_TMDB_OVERVIEW       = "overview";
constexpr std::string_view CXP_TMDB_STILL_PATH     = "still_path";
constexpr std::string_view CXP_TMDB_GUEST_STARS    = "guest_stars";
constexpr std::string_view CXP_TMDB_EPISODE_COUNT  = "episode_count";
constexpr std::string_view CXP_TMDB_CREDITS        = "credits";
constexpr std::string_view CXP_TMDB_EPISODES       = "episodes";
constexpr std::string_view CXP_TMDB_STATUS         = "status";
constexpr std::string_view CXP_TMDB_IMDB_ID        = "imdb_id";
constexpr std::string_view CXP_TMDB_HOMEPAGE       = "homepage";
constexpr std::string_view CXP_TMDB_RELEASE_DATE   = "release_date";
constexpr std::string_view CXP_TMDB_POSTER_PATH    = "poster_path";
constexpr std::string_view CXP_TMDB_BACKDROP_PATH  = "backdrop_path";
constexpr std::string_view CXP_TMDB_TITLE          = "title";
constexpr std::string_view CXP_TMDB_ORIG_TITLE     = "original_title";
constexpr std::string_view CXP_TMDB_ORIG_LANG      = "original_language";
constexpr std::string_view CXP_TMDB_GENRES         = "genres";
constexpr std::string_view CXP_TMDB_GENRE_IDS      = "genre_ids";
constexpr std::string_view CXP_TMDB_PROD_COMPANIES = "production_companies";
constexpr std::string_view CXP_TMDB_IN_PRODUCTION  = "in_production";
constexpr std::string_view CXP_TMDB_FIRST_AIR_DATE = "first_air_date";
constexpr std::string_view CXP_TMDB_CREATORS       = "created_by";
constexpr std::string_view CXP_TMDB_SEASONS        = "seasons";
constexpr std::string_view CXP_TMDB_NUM_SEASONS    = "number_of_seasons";
constexpr std::string_view CXP_TMDB_NUM_EPISODES   = "number_of_episodes";
constexpr std::string_view CXP_TMDB_ORIGINAL_SIZE  = "original";
constexpr std::string_view CXP_TMDB_CHANGE_KEYS    = "change_keys";
constexpr std::string_view CXP_TMDB_IMAGES_CFG     = "images";
constexpr std::string_view CXP_TMDB_BASE_URL       = "base_url";
constexpr std::string_view CXP_TMDB_LOGO_SIZES     = "logo_sizes";
constexpr std::string_view CXP_TMDB_STILL_SIZES    = "still_sizes";
constexpr std::string_view CXP_TMDB_POSTER_SIZES   = "poster_sizes";
constexpr std::string_view CXP_TMDB_PROFILE_SIZES  = "profile_sizes";
constexpr std::string_view CXP_TMDB_BACKDROP_SIZES = "backdrop_sizes";
constexpr std::string_view CXP_TMDB_FIND_MOVIE     = "movie_results";
constexpr std::string_view CXP_TMDB_FIND_TVSHOW    = "tv_results";
constexpr std::string_view CXP_TMDB_FIND_PERSON    = "person_results";
constexpr std::string_view CXP_TMDB_FIND_EPISODE   = "tv_episode_results";
constexpr std::string_view CXP_TMDB_FIND_SEASON    = "tv_season_results";
constexpr std::string_view CXP_TMDB_PROFILE_WIDTH  = "width";
constexpr std::string_view CXP_TMDB_PROFILE_HEIGHT = "height";
constexpr std::string_view CXP_TMDB_PROFILE_ARATIO = "aspect_ratio";
constexpr std::string_view CXP_TMDB_PROFILE_FPATH  = "file_path";
constexpr std::string_view CXP_TMDB_MOVIE_CREDITS  = "movie_credits";
constexpr std::string_view CXP_TMDB_TV_CREDITS     = "tv_credits";
constexpr std::string_view CXP_TMDB_BIOGRAPHY      = "biography";
constexpr std::string_view CXP_TMDB_BIRTHDAY       = "birthday";
constexpr std::string_view CXP_TMDB_DEATHDAY       = "deathday";
constexpr std::string_view CXP_TMDB_BIRTH_PLACE    = "place_of_birth";
constexpr std::string_view CXP_TMDB_LANG_CODE      = "iso_639_1";
constexpr std::string_view CXP_TMDB_LANG_REGION    = "iso_3166_1";
constexpr std::string_view CXP_TMDB_REQ_LANG       = "_requested_language"; // Injected key to save alternative trailer for movies.
constexpr std::string_view CXP_TMDB_SAVE_VIDEOS    = "_save_videos";        // Injected key to save videos array for movies.
constexpr std::string_view CXP_TMDB_VIDEOS         = "videos";
constexpr std::string_view CXP_TMDB_TYPE           = "type";
constexpr std::string_view CXP_TMDB_SITE           = "site";
constexpr std::string_view CXP_TMDB_SIZE           = "size";
constexpr std::string_view CXP_TMDB_KEY            = "key";
constexpr std::string_view CXP_TMDB_OFFICIAL       = "official";
constexpr std::string_view CXP_TMDB_BACKDROPS      = "backdrops";
constexpr std::string_view CXP_TMDB_POSTERS        = "posters";
constexpr std::string_view CXP_TMDB_LOGOS          = "logos";
constexpr std::string_view CXP_TMDB_LANG_ENGLISH   = "en";
constexpr std::string_view CXP_TMDB_BUDGET         = "budget";
constexpr std::string_view CXP_TMDB_REVENUE        = "revenue";
constexpr std::string_view CXP_TMDB_YOUTUBE        = "youtube";
constexpr std::string_view CXP_TMDB_HTTPS_PREFIX   = "https://";
constexpr std::string_view CXP_TMDB_DOT_COM_SLASH  = ".com/";
constexpr std::string_view CXP_TMDB_YT_WATCH_PARAM = "watch?v=";
constexpr std::string_view CXP_JOB_ACTING          = "Acting";
constexpr std::string_view CXP_TMDB_LAST_AIR_DATE  = "last_air_date";
constexpr std::string_view CXP_TMDB_EP_RUN_TIME    = "episode_run_time";
constexpr std::string_view CXP_TMDB_NETWORKS       = "networks";
constexpr std::string_view CXP_TMDB_STILLS         = "stills";
constexpr std::string_view CXP_TMDB_CREDIT_ID      = "credit_id";
constexpr std::string_view CXP_TMDB_ROLES          = "roles";
constexpr std::string_view CXP_TMDB_JOBS           = "jobs";
constexpr std::string_view CXP_TMDB_DEPARTMENT     = "department";
constexpr std::string_view CXP_TMDB_TOT_EP_COUNT   = "total_episode_count";
//---------------------------------------------------------------------------------------------------------------------

namespace Tmdb::Api
{
	template <typename T>
	static std::vector<T> GetValidGenreArray(const boost::json::object& obj, std::string_view key)
	{
		auto it = obj.find(key);
		if (it != obj.end() && !it->value().is_null() && it->value().is_array())
			return boost::json::value_to<std::vector<T>>(it->value());

		return std::vector<T>{};
	}

	static std::string GetValidString(const boost::json::object& obj, std::string_view key, std::string_view defValue = CXP_EMPTY_STR)
	{
		auto it = obj.find(key);
		if (it != obj.end() && !it->value().is_null() && it->value().is_string())
			return std::string(it->value().as_string());
		else if (!defValue.empty())
			return std::string(defValue);
		
		return "";
	}

	static float GetValidFloat(const boost::json::object& obj, std::string_view key)
	{
		auto it = obj.find(key);
		if (it != obj.end() && !it->value().is_null())
		{
			if (it->value().is_double()) return static_cast<float>(it->value().as_double());
			if (it->value().is_int64())  return static_cast<float>(it->value().as_int64());
			if (it->value().is_uint64()) return static_cast<float>(it->value().as_uint64());
		}

		return 0.0f;
	}

	template <typename T>
	static T GetValidInteger(const boost::json::object& obj, std::string_view key, T defValue = 0)
	{
		if (auto const* val = obj.if_contains(key); val && !val->is_null())
		{
			if (val->is_int64())  return static_cast<T>(val->as_int64());
			if (val->is_uint64()) return static_cast<T>(val->as_uint64());
		}
		return defValue;
	}

	static bool GetValidBool(const boost::json::object& obj, std::string_view key, bool defValue = false)
	{
		if (auto const* val = obj.if_contains(key); val && !val->is_null() && val->is_bool())
			return val->as_bool();

		return defValue;
	}

	static void ExtractVideosAndTrailer(const boost::json::object& rootObj, std::string_view originalLang,
										std::optional<std::vector<TmdbVideoMetadata>>& outVideos, std::string* outTrailer = nullptr)
	{
		auto const* val = rootObj.if_contains(CXP_TMDB_VIDEOS);
		if (!val || val->is_null())
			return;

		auto const& videosObj   = val->as_object();
		auto const* resultsList = videosObj.if_contains(CXP_TMDB_RESULTS);
		if (!resultsList || resultsList->is_null())
			return;

		std::string trailerInIETF, trailerInLang, trailer;
		auto const& videoArray      = resultsList->as_array();
		std::string requestIETFLang = GetValidString(rootObj, CXP_TMDB_REQ_LANG);
		std::string requestLang     = (!requestIETFLang.empty()) ? requestIETFLang.substr(0, 2) : "";
		bool shouldSaveVideos       = GetValidBool(rootObj, CXP_TMDB_SAVE_VIDEOS, false);

		if (shouldSaveVideos) {
			outVideos = std::vector<TmdbVideoMetadata>();
			outVideos->reserve(videoArray.size());
		}

		for (auto const& videoValue : videoArray)
		{
			TmdbVideoMetadata vm = boost::json::value_to<TmdbVideoMetadata>(videoValue);

			if (outTrailer && vm.type == VideoType::Trailer && vm.official)
			{
				std::string videoIETFLang = vm.iso_639_1 + "-" + vm.iso_3166_1;

				if (vm.iso_639_1 == originalLang && trailer.empty())
					trailer = vm.url;
				if (!requestIETFLang.empty() && requestIETFLang == videoIETFLang && trailerInIETF.empty())
					trailerInIETF = vm.url;
				if (!requestLang.empty() && requestLang == vm.iso_639_1 && trailerInLang.empty())
					trailerInLang = vm.url;
			}

			if (shouldSaveVideos)
				outVideos->push_back(std::move(vm));
		}

		if (outTrailer)
		{
			if (!trailerInIETF.empty())      *outTrailer = std::move(trailerInIETF);
			else if (!trailerInLang.empty()) *outTrailer = std::move(trailerInLang);
			else if (!trailer.empty())       *outTrailer = std::move(trailer);
		}
	}

	static std::optional<TmdbPersonCredits> GetValidPersonCredits(const boost::json::object& obj)
	{
		auto it = obj.find(CXP_TMDB_CREDITS);
		if (it != obj.end() && !it->value().is_null() && it->value().is_object())
			return boost::json::value_to<TmdbPersonCredits>(it->value());

		return std::nullopt;
	}

	static std::string GetProductionMediaType(const boost::json::object& obj)
	{
		if (auto const* val = obj.if_contains(CXP_TMDB_MEDIA_TYPE); val && !val->is_null())
			return boost::json::value_to<std::string>(*val);
		if (auto const* val = obj.if_contains(CXP_TMDB_ORIG_NAME); val && !val->is_null())
			return std::string(CXP_TV_MEDIA_TYPE);
		if (auto const* val = obj.if_contains(CXP_TMDB_ORIG_TITLE); val && !val->is_null())
			return std::string(CXP_MOVIE_MEDIA_TYPE);

		return "";
	}

	static std::string BuildUniversalUrl(const std::string &site, const std::string &key)
	{
		if (site.empty() || key.empty())
			return "";
		
		std::string siteTolower = StrUtils::CAnsiStr::StrTolower(std::as_const(site));
		std::string url         = std::string(CXP_TMDB_HTTPS_PREFIX) + siteTolower + std::string(CXP_TMDB_DOT_COM_SLASH);

		if (siteTolower == CXP_TMDB_YOUTUBE)
			url += std::string(CXP_TMDB_YT_WATCH_PARAM);

		url += key;
		return url;
	}

	TmdbSearch tag_invoke(boost::json::value_to_tag<TmdbSearch>, boost::json::value const& jv)
	{
		auto const& obj   = jv.as_object();
		auto const& array = obj.at(CXP_TMDB_RESULTS).as_array(); // Check the value to save is an array.

        (void)array;

		return TmdbSearch{
			boost::json::value_to<uint16_t          >(obj.at(CXP_TMDB_PAGE)),
			boost::json::value_to<uint16_t          >(obj.at(CXP_TMDB_TOTAL_PAGES)),
			boost::json::value_to<boost::json::value>(obj.at(CXP_TMDB_RESULTS)),
		};
	}

	TmdbImagesConfig tag_invoke(boost::json::value_to_tag<TmdbImagesConfig>, boost::json::value const& jv)
	{
		auto const& obj     = jv.as_object();
		std::string baseUrl = boost::json::value_to<std::string>(obj.at(CXP_TMDB_BASE_URL));
		boost::urls::url_view uv(baseUrl);
		TmdbImagesConfig imgCfg{ uv.path(), uv.host(), {} };
		std::vector<std::pair<std::string_view, std::size_t>> keys = 
		{
			{ CXP_TMDB_LOGO_SIZES    , static_cast<std::size_t>(TmdbImgType::logo    ) }, 
			{ CXP_TMDB_STILL_SIZES   , static_cast<std::size_t>(TmdbImgType::still   ) },
			{ CXP_TMDB_POSTER_SIZES  , static_cast<std::size_t>(TmdbImgType::poster  ) },
			{ CXP_TMDB_PROFILE_SIZES , static_cast<std::size_t>(TmdbImgType::profile ) },
			{ CXP_TMDB_BACKDROP_SIZES, static_cast<std::size_t>(TmdbImgType::backdrop) }
		};

		for (const auto &key : keys)
		{
			 auto imgSizes = boost::json::value_to<std::vector<std::string_view>>(obj.at(key.first));

			 for (const auto &element : imgSizes)
			 {
				 if (element == CXP_TMDB_ORIGINAL_SIZE)
					 imgCfg.imgSizes[key.second].emplace(element, TmdbImgProfile::GetOriginalSize());
				 else
				 {
					 uint32_t value;
					 auto [ptr, ec] = std::from_chars(element.data() + 1, element.data() + element.size(), value);

					 if (ec == std::errc())
						 imgCfg.imgSizes[key.second].emplace(element,value);
				 }
			 }
		}

		return imgCfg;
	}

	TmdbConfiguration tag_invoke(boost::json::value_to_tag<TmdbConfiguration>, boost::json::value const& jv)
	{
		auto const& obj = jv.as_object();

		return TmdbConfiguration{
			boost::json::value_to<TmdbImagesConfig>(obj.at(CXP_TMDB_IMAGES_CFG)),
			boost::json::value_to<std::vector<std::string>>(obj.at(CXP_TMDB_CHANGE_KEYS))
		};
	}

	TmdbImageMetadata tag_invoke(boost::json::value_to_tag<TmdbImageMetadata>, boost::json::value const& jv)
	{
		auto const& obj = jv.as_object();

		return TmdbImageMetadata {
			boost::json::value_to<uint32_t>(obj.at(CXP_TMDB_PROFILE_WIDTH)) ,
			boost::json::value_to<uint32_t>(obj.at(CXP_TMDB_PROFILE_HEIGHT)),
			GetValidFloat(obj,CXP_TMDB_PROFILE_ARATIO),
			GetValidFloat(obj,CXP_TMDB_VOTE_AVERAGE),
			GetValidString(obj,CXP_TMDB_PROFILE_FPATH),
			GetValidString(obj,CXP_TMDB_LANG_CODE)
		};
	}

	TmdbVideoMetadata tag_invoke(boost::json::value_to_tag<TmdbVideoMetadata>, boost::json::value const& jv)
	{
		auto const& obj     = jv.as_object();
		uint16_t videoSize  = 0;
		auto const keyStr   = GetValidString(obj, CXP_TMDB_KEY);
		auto const siteStr  = GetValidString(obj, CXP_TMDB_SITE);
		VideoType videoType = TmdbUtils::GetVideoType(GetValidString(obj, CXP_TMDB_TYPE));
		VideoSite videoSite = TmdbUtils::GetVideoSite(siteStr);

		if (obj.contains(CXP_TMDB_SIZE) && !obj.at(CXP_TMDB_SIZE).is_null())
			videoSize = boost::json::value_to<uint16_t>(obj.at(CXP_TMDB_SIZE));

		return TmdbVideoMetadata{
			videoSize,
			boost::json::value_to<bool>(obj.at(CXP_TMDB_OFFICIAL)),
			videoType,
			videoSite,
			boost::json::value_to<std::string>(obj.at(CXP_TMDB_ID)),
			BuildUniversalUrl(siteStr,keyStr),
			GetValidString(obj, CXP_TMDB_NAME),
			GetValidString(obj, CXP_TMDB_LANG_CODE),
			GetValidString(obj,CXP_TMDB_LANG_REGION)
		};
	}

	TmdbImages tag_invoke(boost::json::value_to_tag<TmdbImages>, const boost::json::value& jv)
	{
		auto const& obj = jv.as_object();
		TmdbImages images;

		if (auto const* backdropsList = obj.if_contains(CXP_TMDB_BACKDROPS); backdropsList && !backdropsList->is_null())
			images.backdrops = boost::json::value_to<std::vector<TmdbImageMetadata>>(*backdropsList);
		if (auto const* postersList   = obj.if_contains(CXP_TMDB_POSTERS); postersList && !postersList->is_null())
			images.posters   = boost::json::value_to<std::vector<TmdbImageMetadata>>(*postersList);
		if (auto const* logosList     = obj.if_contains(CXP_TMDB_LOGOS); logosList && !logosList->is_null())
			images.logos     = boost::json::value_to<std::vector<TmdbImageMetadata>>(*logosList);

		return images;
	}

	TmdbProdCompanies tag_invoke(boost::json::value_to_tag<TmdbProdCompanies>, boost::json::value const& jv)
	{
		auto const& obj = jv.as_object();

		return TmdbProdCompanies{
			boost::json::value_to<uint64_t   >(obj.at(CXP_TMDB_ID)),
			boost::json::value_to<std::string>(obj.at(CXP_TMDB_NAME)),
			GetValidString(obj, CXP_TMDB_LOGO_PATH),
			GetValidString(obj, CXP_TMDB_ORIG_COUNTRY)
		};
	}


	TmdbGenre tag_invoke(boost::json::value_to_tag<TmdbGenre>, boost::json::value const& jv)
	{
		auto const& obj = jv.as_object();

		return TmdbGenre{
			boost::json::value_to<uint64_t   >(obj.at(CXP_TMDB_ID)),
			boost::json::value_to<std::string>(obj.at(CXP_TMDB_NAME)),
		};
	}

	TmdbProduction tag_invoke(boost::json::value_to_tag<TmdbProduction>, boost::json::value const& jv)
	{
		std::string date;
		std::string name;
		std::string alternativeName;
		auto const& obj       = jv.as_object();
		std::string mediaType = GetProductionMediaType(obj);

		if (mediaType == CXP_TV_MEDIA_TYPE)
		{
			alternativeName = GetValidString(obj, CXP_TMDB_NAME);
			name            = boost::json::value_to<std::string>(obj.at(CXP_TMDB_ORIG_NAME));	
			date            = GetValidString(obj, CXP_TMDB_FIRST_AIR_DATE);
		}
		else if (mediaType == CXP_MOVIE_MEDIA_TYPE)
		{
			alternativeName = GetValidString(obj, CXP_TMDB_TITLE);
			name            = boost::json::value_to<std::string>(obj.at(CXP_TMDB_ORIG_TITLE));
			date            = GetValidString(obj, CXP_TMDB_RELEASE_DATE);
		}

		return TmdbProduction {
			boost::json::value_to<uint64_t   >(obj.at(CXP_TMDB_ID)),
			GetValidBool(obj, CXP_TMDB_ADULT),
			GetValidFloat(obj, CXP_TMDB_VOTE_AVERAGE),
			name,
			alternativeName,
			GetValidString(obj, CXP_TMDB_ORIG_LANG),
			GetValidString(obj, CXP_TMDB_OVERVIEW),
			date,
			GetValidString(obj, CXP_TMDB_POSTER_PATH),
			GetValidString(obj, CXP_TMDB_BACKDROP_PATH),
			mediaType
		};
	}

	TmdbProductionCredit tag_invoke(boost::json::value_to_tag<TmdbProductionCredit>, boost::json::value const& jv)
	{
		auto const& obj = jv.as_object();
		TmdbProductionCredit detail(boost::json::value_to<TmdbProduction>(jv));

		if (auto const* val  = obj.if_contains(CXP_TMDB_JOB); val && !val->is_null())
			detail.job       = boost::json::value_to<std::string>(*val);
		if (auto const* val  = obj.if_contains(CXP_TMDB_CHARACTER); val && !val->is_null())
			detail.character = boost::json::value_to<std::string>(*val);

		return detail;
	}

	TmdbProductionCredits tag_invoke(boost::json::value_to_tag<TmdbProductionCredits>, boost::json::value const& jv)
	{
		auto const& obj = jv.as_object();
		TmdbProductionCredits credits;

		if (auto const* val = obj.if_contains(CXP_TMDB_CAST); val && !val->is_null())
			credits.cast    = boost::json::value_to<std::vector<TmdbProductionCredit>>(*val);
		if (auto const* val = obj.if_contains(CXP_TMDB_CREW); val && !val->is_null())
			credits.crew    = boost::json::value_to<std::vector<TmdbProductionCredit>>(*val);

		return credits;
	}

	TmdbPerson tag_invoke(boost::json::value_to_tag<TmdbPerson>, boost::json::value const& jv)
	{
		auto const& obj         = jv.as_object();
		std::string_view defJob = CXP_JOB_CREATOR;
		std::optional<std::string> character;
		std::string alternativeName;
		std::string realName;

		if (auto const* val = obj.if_contains(CXP_TMDB_CHARACTER); val && !val->is_null())
		{
			character = boost::json::value_to<std::string>(*val);
			defJob = CXP_JOB_ACTING; // Cast or guest star defaults to Acting instead of known_for_department.
		}
		else if (auto const* val = obj.if_contains(CXP_TMDB_JOB_DEPARTMENT); val && !val->is_null())
			defJob = val->as_string();

		// Standardization of names for all endpoints.
		if (auto const* val = obj.if_contains(CXP_TMDB_ORIG_NAME); val && !val->is_null()) {
			realName = boost::json::value_to<std::string>(*val);
			alternativeName = boost::json::value_to<std::string>(obj.at(CXP_TMDB_NAME));
		}
		else
			realName = boost::json::value_to<std::string>(obj.at(CXP_TMDB_NAME));

		return TmdbPerson{
			boost::json::value_to<uint64_t>(obj.at(CXP_TMDB_ID)),
			GetValidInteger<uint32_t>(obj, CXP_TMDB_GENDER),
			GetValidBool(obj, CXP_TMDB_ADULT),
			GetValidString(obj, CXP_TMDB_JOB, defJob),
			std::move(realName),
			std::move(alternativeName),
			GetValidString(obj, CXP_TMDB_PROF_PATH),
			std::move(character)
		};
	}

	TmdbPersonCredits tag_invoke(boost::json::value_to_tag<TmdbPersonCredits>, boost::json::value const& jv)
	{
		auto const& obj = jv.as_object();
		TmdbPersonCredits credits{
			boost::json::value_to<std::vector<TmdbPerson>>(obj.at(CXP_TMDB_CAST)),
			boost::json::value_to<std::vector<TmdbPerson>>(obj.at(CXP_TMDB_CREW)),
			std::nullopt
		};

		if (auto const* val = obj.if_contains(CXP_TMDB_GUEST_STARS); val && !val->is_null())
			credits.guest_stars = boost::json::value_to<std::vector<TmdbPerson>>(*val);

		return credits;
	}

	TmdbEpisode tag_invoke(boost::json::value_to_tag<TmdbEpisode>, boost::json::value const& jv)
	{
		auto const &obj  = jv.as_object();

		return TmdbEpisode {
			boost::json::value_to<uint64_t   >(obj.at(CXP_TMDB_ID)),
			boost::json::value_to<uint32_t   >(obj.at(CXP_TMDB_EPISODE_NUM)),
			boost::json::value_to<uint32_t   >(obj.at(CXP_TMDB_SEASON_NUM)),
			GetValidFloat(obj, CXP_TMDB_VOTE_AVERAGE),
			boost::json::value_to<std::string>(obj.at(CXP_TMDB_NAME)),
			GetValidString(obj, CXP_TMDB_AIR_DATE),
			GetValidString(obj, CXP_TMDB_OVERVIEW),
			GetValidString(obj, CXP_TMDB_STILL_PATH)
		};
	}

	TmdbSeason tag_invoke(boost::json::value_to_tag<TmdbSeason>, boost::json::value const& jv)
	{
		auto const &obj       = jv.as_object();
		uint64_t seasonId     = 0;
		uint32_t episodeCount = 0;

		if (auto const* val = obj.if_contains(CXP_TMDB_ID); val && !val->is_null())
			seasonId = boost::json::value_to<uint64_t>(obj.at(CXP_TMDB_ID));
		if (auto const* val = obj.if_contains(CXP_TMDB_EPISODE_COUNT); val && !val->is_null())
			episodeCount = boost::json::value_to<uint32_t>(obj.at(CXP_TMDB_EPISODE_COUNT));

		return TmdbSeason{
			seasonId,
			boost::json::value_to<uint32_t>(obj.at(CXP_TMDB_SEASON_NUM)),
			episodeCount,
			GetValidFloat(obj, CXP_TMDB_VOTE_AVERAGE),
			boost::json::value_to<std::string>(obj.at(CXP_TMDB_NAME)),
			GetValidString(obj, CXP_TMDB_AIR_DATE),
			GetValidString(obj, CXP_TMDB_OVERVIEW),
			GetValidString(obj, CXP_TMDB_POSTER_PATH)
		};
	}

	TmdbPersonResult tag_invoke(boost::json::value_to_tag<TmdbPersonResult>, boost::json::value const& jv)
	{
		auto const& obj = jv.as_object();

		return TmdbPersonResult {
			boost::json::value_to<TmdbPerson>(jv),
            boost::json::value_to<std::vector<TmdbProduction>>(obj.at(CXP_TMDB_KNOWN_FOR))
		};
	}

	TmdbMovieResult tag_invoke(boost::json::value_to_tag<TmdbMovieResult>, boost::json::value const& jv)
	{
		auto const& obj = jv.as_object();

		return TmdbMovieResult {
			boost::json::value_to<TmdbProduction>(jv),
			GetValidGenreArray<uint64_t>(obj, CXP_TMDB_GENRE_IDS)
		};
	}

	TmdbTvShowResult tag_invoke(boost::json::value_to_tag<TmdbTvShowResult>, boost::json::value const& jv)
	{
		auto const& obj = jv.as_object();

		return TmdbTvShowResult{
			boost::json::value_to<TmdbProduction>(jv),
			GetValidGenreArray<uint64_t>(obj, CXP_TMDB_GENRE_IDS),
			boost::json::value_to<std::vector<std::string>>(obj.at(CXP_TMDB_ORIG_COUNTRY))
		};
	}

	TmdbSeasonResult tag_invoke(boost::json::value_to_tag<TmdbSeasonResult>, boost::json::value const& jv)
	{
		auto const& obj = jv.as_object();

		return TmdbSeasonResult{
			boost::json::value_to<TmdbSeason>(jv),
			boost::json::value_to<uint64_t   >(obj.at(CXP_TMDB_SHOW_ID))
		};
	}

	TmdbEpisodeResult tag_invoke(boost::json::value_to_tag<TmdbEpisodeResult>, boost::json::value const& jv)
	{
		auto const& obj = jv.as_object();
		
		return TmdbEpisodeResult{
			boost::json::value_to<TmdbEpisode>(jv),
			boost::json::value_to<uint64_t   >(obj.at(CXP_TMDB_SHOW_ID))
		};
	}

	TmdbFindResult tag_invoke(boost::json::value_to_tag<TmdbFindResult>, boost::json::value const& jv)
	{
		auto const& obj = jv.as_object();
		TmdbFindResult findData;

		auto it_movies = obj.find(CXP_TMDB_FIND_MOVIE);
		if (it_movies != obj.end() && !it_movies->value().is_null())
			findData.movies = boost::json::value_to<std::vector<TmdbMovieResult>>(it_movies->value());

		auto it_tv = obj.find(CXP_TMDB_FIND_TVSHOW);
		if (it_tv != obj.end() && !it_tv->value().is_null())
			findData.shows = boost::json::value_to<std::vector<TmdbTvShowResult>>(it_tv->value());

		auto it_person = obj.find(CXP_TMDB_FIND_PERSON);
		if (it_person != obj.end() && !it_person->value().is_null())
			findData.persons = boost::json::value_to<std::vector<TmdbPersonResult>>(it_person->value());

		auto it_episodes = obj.find(CXP_TMDB_FIND_EPISODE);
		if (it_episodes != obj.end() && !it_episodes->value().is_null())
			findData.episodes = boost::json::value_to<std::vector<TmdbEpisodeResult>>(it_episodes->value());

		auto it_seasons = obj.find(CXP_TMDB_FIND_SEASON);
		if (it_seasons != obj.end() && !it_seasons->value().is_null())
			findData.seasons = boost::json::value_to<std::vector<TmdbSeasonResult>>(it_seasons->value());

		return findData;
	}

	TmdbPersonDetail tag_invoke(boost::json::value_to_tag<TmdbPersonDetail>, boost::json::value const& jv)
	{
		auto const& obj = jv.as_object();
		TmdbPersonDetail detail(boost::json::value_to<TmdbPerson>(jv));

		// Extract Image Gallery
		if (auto const* val = obj.if_contains(CXP_TMDB_IMAGES_CFG); val && !val->is_null())
		{
			auto const& imagesObj = val->as_object();
			if (auto const* profilesList = imagesObj.if_contains(CXP_TMDB_PROFILES_ARRAY); profilesList && !profilesList->is_null())
				detail.images = boost::json::value_to<std::vector<TmdbImageMetadata>>(*profilesList);
		}

		// Extract TV Credits
		if (auto const* val     = obj.if_contains(CXP_TMDB_TV_CREDITS); val && !val->is_null())
			detail.tvCredits    = boost::json::value_to<TmdbProductionCredits>(*val);
		// Extract Movie Credits
		if (auto const* val     = obj.if_contains(CXP_TMDB_MOVIE_CREDITS); val && !val->is_null())
			detail.movieCredits = boost::json::value_to<TmdbProductionCredits>(*val);

		detail.biography        = GetValidString(obj, CXP_TMDB_BIOGRAPHY);
		detail.birthday         = GetValidString(obj, CXP_TMDB_BIRTHDAY);
		detail.deathday         = GetValidString(obj, CXP_TMDB_DEATHDAY);
		detail.place_of_birth   = GetValidString(obj, CXP_TMDB_BIRTH_PLACE);

		return detail;
	}

	TmdbEpisodeDetail tag_invoke(boost::json::value_to_tag<TmdbEpisodeDetail>, boost::json::value const& jv)
	{
		auto const& obj = jv.as_object();
		TmdbEpisodeDetail detail(boost::json::value_to<TmdbEpisode>(jv));

		detail.runtime = GetValidInteger<uint32_t>(obj, CXP_TMDB_RUNTIME);
		detail.credits = GetValidPersonCredits(obj);

		// When parsed inside a season list, crew and guest_stars appear at the episode root
		if (!detail.credits)
		{
			auto const* crewVal  = obj.if_contains(CXP_TMDB_CREW);
			auto const* guestVal = obj.if_contains(CXP_TMDB_GUEST_STARS);
			bool hasCrew         = (crewVal  && !crewVal->is_null()  && crewVal->is_array());
			bool hasGuest        = (guestVal && !guestVal->is_null() && guestVal->is_array());

			if (hasCrew || hasGuest)
			{
				TmdbPersonCredits epCredits;
				if (hasCrew)
					epCredits.crew        = boost::json::value_to<std::vector<TmdbPerson>>(*crewVal);
				if (hasGuest)
					epCredits.guest_stars = boost::json::value_to<std::vector<TmdbPerson>>(*guestVal);

				detail.credits = std::move(epCredits);
			}
		}

		// Extract optional stills gallery (via append_to_response=images)
		if (auto const* val = obj.if_contains(CXP_TMDB_IMAGES_CFG); val && !val->is_null())
		{
			auto const& imagesObj = val->as_object();
			if (auto const* stillsList = imagesObj.if_contains(CXP_TMDB_STILLS); stillsList && !stillsList->is_null())
				detail.stills = boost::json::value_to<std::vector<TmdbImageMetadata>>(*stillsList);
		}

		// Extract optional episode videos (via append_to_response=videos)
		ExtractVideosAndTrailer(obj, CXP_EMPTY_STR, detail.videos);

		return detail;
	}

	TmdbSeasonDetail tag_invoke(boost::json::value_to_tag<TmdbSeasonDetail>, boost::json::value const& jv)
	{
		auto const& obj = jv.as_object();
		TmdbSeasonDetail detail(boost::json::value_to<TmdbSeason>(jv));

		if (auto const* val = obj.if_contains(CXP_TMDB_EPISODES); val && !val->is_null())
			detail.episodes = boost::json::value_to<std::vector<TmdbEpisodeDetail>>(*val);

		detail.credits = GetValidPersonCredits(obj);

		// Extract optional season posters gallery (via append_to_response=images)
		if (auto const* val = obj.if_contains(CXP_TMDB_IMAGES_CFG); val && !val->is_null())
		{
			auto const& imagesObj = val->as_object();
			if (auto const* postersList = imagesObj.if_contains(CXP_TMDB_POSTERS); postersList && !postersList->is_null())
				detail.posters = boost::json::value_to<std::vector<TmdbImageMetadata>>(*postersList);
		}

		// Extract optional season videos (via append_to_response=videos)
		ExtractVideosAndTrailer(obj, CXP_TMDB_LANG_ENGLISH, detail.videos, &detail.trailer);

		return detail;
	}

	TmdbTvShowDetail tag_invoke(boost::json::value_to_tag<TmdbTvShowDetail>, boost::json::value const& jv)
	{
		auto const& obj = jv.as_object();
		TmdbTvShowDetail detail(boost::json::value_to<TmdbProduction>(jv));

		detail.in_production        = GetValidBool(obj, CXP_TMDB_IN_PRODUCTION);
		detail.number_of_seasons    = GetValidInteger<uint32_t>(obj, CXP_TMDB_NUM_SEASONS);
		detail.number_of_episodes   = GetValidInteger<uint32_t>(obj, CXP_TMDB_NUM_EPISODES);
		detail.status               = GetValidString(obj, CXP_TMDB_STATUS);
		detail.type                 = GetValidString(obj, CXP_TMDB_TYPE);
		detail.last_air_date        = GetValidString(obj, CXP_TMDB_LAST_AIR_DATE);
		detail.homepage             = GetValidString(obj, CXP_TMDB_HOMEPAGE);

		detail.episode_run_time     = boost::json::value_to<std::vector<uint32_t>>(obj.at(CXP_TMDB_EP_RUN_TIME));
		detail.created_by           = boost::json::value_to<std::vector<TmdbPerson>>(obj.at(CXP_TMDB_CREATORS));
		detail.genres               = boost::json::value_to<std::vector<TmdbGenre>>(obj.at(CXP_TMDB_GENRES));
		detail.seasons              = boost::json::value_to<std::vector<TmdbSeasonDetail>>(obj.at(CXP_TMDB_SEASONS));
		detail.origin_country       = boost::json::value_to<std::vector<std::string>>(obj.at(CXP_TMDB_ORIG_COUNTRY));
		detail.networks             = boost::json::value_to<std::vector<TmdbProdCompanies>>(obj.at(CXP_TMDB_NETWORKS));
		detail.production_companies = boost::json::value_to<std::vector<TmdbProdCompanies>>(obj.at(CXP_TMDB_PROD_COMPANIES));

		// Extract optional credits sub-object (via append_to_response)
		detail.credits = GetValidPersonCredits(obj);

		// Extract optional extended image galleries (via append_to_response)
		if (auto const* val = obj.if_contains(CXP_TMDB_IMAGES_CFG); val && !val->is_null())
			detail.images = boost::json::value_to<TmdbImages>(*val);

		// Extract videos and select best matching trailer (via append_to_response)
		ExtractVideosAndTrailer(obj, detail.original_language, detail.videos, &detail.trailer);

		return detail;
	}

	TmdbMovieDetail tag_invoke(boost::json::value_to_tag<TmdbMovieDetail>, boost::json::value const& jv)
	{
		auto const& obj = jv.as_object();
		TmdbMovieDetail detail(boost::json::value_to<TmdbProduction>(jv));

		// Extract primitive financial and technical values from the root object
		detail.budget   = GetValidInteger<uint64_t>(obj, CXP_TMDB_BUDGET);
		detail.revenue  = GetValidInteger<uint64_t>(obj, CXP_TMDB_REVENUE);
		detail.runtime  = GetValidInteger<uint32_t>(obj, CXP_TMDB_RUNTIME);
		detail.status   = GetValidString(obj, CXP_TMDB_STATUS);
		detail.imdb_id  = GetValidString(obj, CXP_TMDB_IMDB_ID);
		detail.homepage = GetValidString(obj, CXP_TMDB_HOMEPAGE);

		// Extract standard nested arrays using Boost.JSON native mapping
		detail.genres               = boost::json::value_to<std::vector<TmdbGenre>>(obj.at(CXP_TMDB_GENRES));
		detail.origin_country       = boost::json::value_to<std::vector<std::string>>(obj.at(CXP_TMDB_ORIG_COUNTRY));
		detail.production_companies = boost::json::value_to<std::vector<TmdbProdCompanies>>(obj.at(CXP_TMDB_PROD_COMPANIES));

		// Extract optional credits sub-object (via append_to_response)
		detail.credits = GetValidPersonCredits(obj);

		// Extract optional extended image galleries (via append_to_response)
		if (auto const* val = obj.if_contains(CXP_TMDB_IMAGES_CFG); val && !val->is_null())
			detail.images = boost::json::value_to<TmdbImages>(*val);

		// Extract videos and select best matching trailer (via append_to_response)
		ExtractVideosAndTrailer(obj, detail.original_language, detail.videos, &detail.trailer);

		return detail;
	}

	TmdbAggregateRole tag_invoke(boost::json::value_to_tag<TmdbAggregateRole>, boost::json::value const& jv)
	{
		auto const& obj      = jv.as_object();
		std::string roleName = GetValidString(obj, CXP_TMDB_CHARACTER);

		if (roleName.empty())
			roleName = GetValidString(obj, CXP_TMDB_JOB);

		return TmdbAggregateRole{
			GetValidInteger<uint32_t>(obj, CXP_TMDB_EPISODE_COUNT),
			GetValidString(obj, CXP_TMDB_CREDIT_ID),
			std::move(roleName)
		};
	}

	TmdbAggregatePerson tag_invoke(boost::json::value_to_tag<TmdbAggregatePerson>, boost::json::value const& jv)
	{
		auto const& obj = jv.as_object();
		std::string realName;
		std::string alternativeName;
		std::optional<std::string> department;
		std::vector<TmdbAggregateRole> roles;

		if (auto const* val = obj.if_contains(CXP_TMDB_ORIG_NAME); val && !val->is_null())
		{
			realName        = boost::json::value_to<std::string>(*val);
			alternativeName = boost::json::value_to<std::string>(obj.at(CXP_TMDB_NAME));
		}
		else
			realName = boost::json::value_to<std::string>(obj.at(CXP_TMDB_NAME));

		if (auto const* val = obj.if_contains(CXP_TMDB_DEPARTMENT); val && !val->is_null())
			department = boost::json::value_to<std::string>(*val);

		if (auto const* val = obj.if_contains(CXP_TMDB_ROLES); val && !val->is_null())
			roles = boost::json::value_to<std::vector<TmdbAggregateRole>>(*val);
		else if (auto const* val = obj.if_contains(CXP_TMDB_JOBS); val && !val->is_null())
			roles = boost::json::value_to<std::vector<TmdbAggregateRole>>(*val);

		return TmdbAggregatePerson{
			boost::json::value_to<uint64_t>(obj.at(CXP_TMDB_ID)),
			GetValidInteger<uint32_t>(obj, CXP_TMDB_GENDER),
			GetValidInteger<uint32_t>(obj, CXP_TMDB_TOT_EP_COUNT),
			GetValidBool(obj, CXP_TMDB_ADULT),
			std::move(realName),
			std::move(alternativeName),
			GetValidString(obj, CXP_TMDB_PROF_PATH),
			std::move(department),
			std::move(roles)
		};
	}

	TmdbAggregateCredits tag_invoke(boost::json::value_to_tag<TmdbAggregateCredits>, boost::json::value const& jv)
	{
		auto const& obj = jv.as_object();
		TmdbAggregateCredits credits;

		if (auto const* val = obj.if_contains(CXP_TMDB_CAST); val && !val->is_null())
			credits.cast = boost::json::value_to<std::vector<TmdbAggregatePerson>>(*val);
		if (auto const* val = obj.if_contains(CXP_TMDB_CREW); val && !val->is_null())
			credits.crew = boost::json::value_to<std::vector<TmdbAggregatePerson>>(*val);

		return credits;
	}
}
//---------------------------------------------------------------------------------------------------------------------