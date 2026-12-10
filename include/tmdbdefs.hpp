#ifndef TMDB_DEFS_HPP
#define TMDB_DEFS_HPP
//---------------------------------------------------------------------------------------------------------------------

#include <chrono>
#include <string>
#include <vector>
#include <cstdint>
#include <cstddef>
#include <optional>

#include "exerrdef.hpp"
//---------------------------------------------------------------------------------------------------------------------

namespace Tmdb::Api
{
	enum class TmdbImgFormat  : uint8_t
	{
		jpeg   ,
		png    ,
		svg    ,       
		unknown
	};

	enum class TmdbSearchType : uint8_t
	{
		person,
		movie,
		tv
	};

	enum class TmdbCreditType : uint8_t
	{
		none ,		
		movie,
		tv   ,
		all
	};

	enum class VideoType      : uint8_t
	{
		Trailer,
		Teaser,
		Clip,
		Featurette,
		BehindTheScenes,
		Bloopers,
		Unknown
	};

	enum class VideoSite      : uint8_t
	{
		YouTube,
		Vimeo,
		Unknown
	};

	enum class TmdbLanguage   : uint8_t
	{
		none ,  // Use default language
		en_US,  // English (United States)
		en_GB,  // English (United Kingdom)
		es_MX,  // Spanish (Mexico)
		es_ES,  // Spanish (Spain)
		es_AR,  // Spanish (Argentina)
		pt_BR,  // Portuguese (Brazil)
		pt_PT,  // Portuguese (Portugal)
		fr_FR,  // French (France)
		it_IT,  // Italian (Italy)
		de_DE,  // German (Germany)
		ja_JP,  // Japanese (Japan)
		ko_KR,  // Korean (South Korea)
		zh_CN,  // Simplified Chinese (China)
		ru_RU   // Russian (Russia)
	};

	enum class TmdbSource : uint8_t
	{                  // Movies  |  TV_Series  |  TV_Seasons  |  TV_Episodes  |  Persons
		imdb_id,       //   ✅          ✅            ❌             ✅           ✅
		tvdb_id,       //   ❌          ✅            ✅             ✅           ❌
		wikidata_id,   //   ✅          ✅            ✅             ✅           ✅
		facebook_id,   //   ✅          ✅            ❌             ❌           ✅
		instagram_id,  //   ✅          ✅            ❌             ❌           ✅
		twitter_id,    //   ✅          ✅            ❌             ❌           ✅
		tiktok_id,     //   ✅          ✅            ❌             ❌           ✅
		youtube_id     //   ✅          ✅            ❌             ❌           ✅
	};

	enum class TmdbImgSize : uint8_t
	{                  // BACKDROP  | LOGO  | POSTER  |  PROFILE  | STILL
		w45  ,         //    ❌        ✅      ❌          ✅       ❌
		w92  ,         //    ❌        ✅      ❌          ❌       ✅
		w154 ,         //    ❌        ✅      ✅          ❌       ❌
		w185 ,         //    ❌        ✅      ✅          ✅       ✅
		w300 ,         //    ✅        ✅      ❌          ❌       ✅
		w342 ,         //    ❌        ❌      ✅          ❌       ❌
		w500 ,         //    ❌        ✅      ✅          ❌       ❌
		w780 ,         //    ✅        ❌      ✅          ❌       ❌
		w1280,         //    ✅        ❌      ❌          ❌       ❌
		h632 ,         //    ❌        ❌      ❌          ✅       ❌
		original       //    ✅        ✅      ✅          ✅       ✅
	};

	enum class TmdbImgType : uint8_t
	{
		backdrop,
		logo,
		poster,
		profile,
		still,
		count
	};

	struct TmdbImgProfile
	{
	private:

		TmdbImgType type;
		TmdbImgSize size;

		constexpr TmdbImgProfile(TmdbImgType t, TmdbImgSize s) : type(t), size(s) {}

	public:

		// Getters to obatain type & size
		constexpr TmdbImgType GetType() const noexcept { return type; }
		constexpr TmdbImgSize GetSize() const noexcept { return size; }

		// Definition for Original Size
		static constexpr uint32_t GetOriginalSize()        noexcept { return 99'999;                                           }

		// Backdrop group
		static constexpr TmdbImgProfile BackDropW300()     noexcept { return { TmdbImgType::backdrop, TmdbImgSize::w300     }; }
		static constexpr TmdbImgProfile BackDropW780()     noexcept { return { TmdbImgType::backdrop, TmdbImgSize::w780     }; }
		static constexpr TmdbImgProfile BackDropW1280()    noexcept { return { TmdbImgType::backdrop, TmdbImgSize::w1280    }; }
		static constexpr TmdbImgProfile BackDropOriginal() noexcept { return { TmdbImgType::backdrop, TmdbImgSize::original }; }

		// Logo group
		static constexpr TmdbImgProfile LogoW45()          noexcept { return { TmdbImgType::logo    , TmdbImgSize::w45      }; }
		static constexpr TmdbImgProfile LogoW92()          noexcept { return { TmdbImgType::logo    , TmdbImgSize::w92      }; }
		static constexpr TmdbImgProfile LogoW154()         noexcept { return { TmdbImgType::logo    , TmdbImgSize::w154     }; }
		static constexpr TmdbImgProfile LogoW185()         noexcept { return { TmdbImgType::logo    , TmdbImgSize::w185     }; }
		static constexpr TmdbImgProfile LogoW300()         noexcept { return { TmdbImgType::logo    , TmdbImgSize::w300     }; }
		static constexpr TmdbImgProfile LogoW500()         noexcept { return { TmdbImgType::logo    , TmdbImgSize::w500     }; }
		static constexpr TmdbImgProfile LogoOriginal()     noexcept { return { TmdbImgType::logo    , TmdbImgSize::original }; }

		// Poster group
		static constexpr TmdbImgProfile PosterW154()       noexcept { return { TmdbImgType::poster  , TmdbImgSize::w154     }; }
		static constexpr TmdbImgProfile PosterW185()       noexcept { return { TmdbImgType::poster  , TmdbImgSize::w185     }; }
		static constexpr TmdbImgProfile PosterW342()       noexcept { return { TmdbImgType::poster  , TmdbImgSize::w342     }; }
		static constexpr TmdbImgProfile PosterW500()       noexcept { return { TmdbImgType::poster  , TmdbImgSize::w500     }; }
		static constexpr TmdbImgProfile PosterW780()       noexcept { return { TmdbImgType::poster  , TmdbImgSize::w780     }; }
		static constexpr TmdbImgProfile PosterOriginal()   noexcept { return { TmdbImgType::poster  , TmdbImgSize::original }; }

		// Profile group
		static constexpr TmdbImgProfile ProfileW45()       noexcept { return { TmdbImgType::profile , TmdbImgSize::w45      }; }
		static constexpr TmdbImgProfile ProfileW185()      noexcept { return { TmdbImgType::profile , TmdbImgSize::w185     }; }
		static constexpr TmdbImgProfile ProfileH632()      noexcept { return { TmdbImgType::profile , TmdbImgSize::h632     }; }
		static constexpr TmdbImgProfile ProfileOriginal()  noexcept { return { TmdbImgType::profile , TmdbImgSize::original }; }

		// Still group
		static constexpr TmdbImgProfile StillW92()         noexcept { return { TmdbImgType::still   , TmdbImgSize::w92      }; }
		static constexpr TmdbImgProfile StillW185()        noexcept { return { TmdbImgType::still   , TmdbImgSize::w185     }; }
		static constexpr TmdbImgProfile StillW300()        noexcept { return { TmdbImgType::still   , TmdbImgSize::w300     }; }
		static constexpr TmdbImgProfile StillOriginal()    noexcept { return { TmdbImgType::still   , TmdbImgSize::original }; }
	};

	struct TmdbRawImage
	{
		TmdbImgFormat format;         ///< The type format of the image: jpg, png, svg or unknown.
		std::vector<std::byte> image; ///< Raw image bytes.
	};

	struct TmdbRetryPolicy
	{
		uint8_t  maxRetries    = 3;    ///< Indicate the max retries when errors.
		uint32_t baseTimeMs    = 500;  ///< Initial base delay (ms) used to compute the exponential backoff cap (baseTimeMs * 2^retry).
		uint32_t minWaitTimeMs = 200;  ///< Minimum random wait time (ms) floor for jitter calculation.
		uint32_t maxWaitTimeMs = 8000; ///< Maximum wait time (ms) cap for exponential backoff.
		uint32_t errorWaitMs   = 200;  ///< Fixed wait time between retries for other errors.
	};

	struct TmdbTimeouts
	{
		std::chrono::milliseconds ioTimeout      { 30000 }; ///< In read or write operations. A value of zero means "no limit".
		std::chrono::milliseconds connectTimeout { 10000 }; ///< To connect to the TMDB servers. A value of zero means "no limit".
		std::chrono::milliseconds acquireTimeout { 15000 }; ///< To obtain a resource, such as a connection from a pool etc.
														    ///< A value of zero means "do not wait, and return immediately if it is busy".
	};

	struct TmdbSearchOptions
	{
		std::optional<uint16_t> year { std::nullopt       }; ///< Optional used only when search movies or tv shows. Ignored with persons
		uint16_t maxPages            { 50                 }; ///< Max pages to retrieve from search result.
		TmdbLanguage language        { TmdbLanguage::none }; ///< Use TMDB API default that is en-US
		bool adultContent            { true               }; ///< Indicate if retrieve adult contect from TMDB API.
	};

	/// @brief Query options for a Person profile (Cast / Crew).
	struct TmdbPersonOptions
	{
		bool images            = false;                ///< Enable 'images' in append_to_response.
		TmdbCreditType credits = TmdbCreditType::none; ///< Specify which production credits to append.
		TmdbLanguage language  = TmdbLanguage::none;   ///< Primary target language for the query.
	};

	/// @brief Query options for Movies and TV Shows.
	struct TmdbMediaOptions
	{	
		bool credits = false;        ///< Enable 'credits' in append_to_response.
		bool images  = false;        ///< Enable 'images' in append_to_response.
		bool videos  = false;        ///< Enable full 'videos' in append_to_response.
		TmdbLanguage language         = TmdbLanguage::none;  ///< Primary target language for the query.
		TmdbLanguage fallbackLanguage = TmdbLanguage::en_US; ///< Language fallback if primary metadata is missing. none == en_US becuase tmdb default is en-US.
	};

	struct TmdbTvShowOptions : public TmdbMediaOptions
	{ 
		bool seasonsDetail = false;  ///< Indicate to retrieve all season details or not. i.e. chapters, credits, etc.
	};

	struct TmdbPoolOptions
	{
		uint8_t apiPoolSize = 1;     ///< Connection pool size for api endpoint.
		uint8_t imgPoolSize = 1;     ///< Conenction pool size for images endpoint.
	};

	struct TmdbTlsOptions
	{
		std::string caFile;          ///< Additional PEM file with trusted CAs. Empty to use system storage. If invalid produces context error.
		std::string groups;          ///< Key-exchange groups offered in the TLS handshake. For example: "X25519:P-256". 
		                             ///< Empty to use OpenSSL defaults. If invalid, fails with asio::error::invalid_argument
	};

	struct TmdbOptions
	{
		TmdbTlsOptions tls;          ///< TLS paths for PEM file & key-exchange groups.
		TmdbTimeouts timeouts;       ///< Timeouts to use with transport layer.
		TmdbRetryPolicy retries;     ///< The retry policy to apply.
	};

	struct TmdbResult
	{
		ExecErr::SEECode error;                              ///< The error code.
		std::optional<std::chrono::milliseconds> retryAfter; ///< Milliseconds to retry after reaching the rate limit.

		TmdbResult() = default;
		TmdbResult(ExecErr::SEECode &&ecode,
				   std::optional<std::chrono::milliseconds> retryIn = std::nullopt) : error(std::move(ecode)), 
                                                                                      retryAfter(retryIn) {
		}

		explicit operator bool() const noexcept {
			return error.fail;
		}
	};

	struct TmdbErrorFamily
	{
		static const char* HttpResponse() noexcept {
			static constexpr const char* name = "http.response.error"; ///< Missing or invalid data in the response.
			return name;
		}

		static const char* HttpCode() noexcept {
			static constexpr const char* name = "http.error.code";     ///< HTTP status other than 200 (includes 429).
			return name;
		}
	};
}
//---------------------------------------------------------------------------------------------------------------------
#endif