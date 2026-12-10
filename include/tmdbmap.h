#ifndef TMDB_MAP_H
#define TMDB_MAP_H
//---------------------------------------------------------------------------------------------------------------------

#include <map>
#include <array>
#include <vector>
#include <string>
#include <optional>

#include "tmdbdefs.hpp"
//---------------------------------------------------------------------------------------------------------------------

namespace Tmdb::Api
{
    struct TmdbImagesConfig
    {
        std::string baseTarget;                  ///< The target of the base url. i.e. /t/p/
        std::string baseEndpoint;                ///< The endpoint only of the base_url. i.e. image.tmdb.org
        std::array<std::map<std::string, uint32_t>, static_cast<size_t>(TmdbImgType::count)> imgSizes; ///< Sizes arrays (logos,stills, ...). The order is defined by TmdbImgType
    };

    struct TmdbConfiguration
    {
        TmdbImagesConfig images;                 ///< The images configuration.
        std::vector<std::string> change_keys;    ///< The configuration for changes key array.
    };

    struct TmdbImageMetadata
    {
        uint32_t width;                          ///< Profile image width in pixels.
        uint32_t height;                         ///< Profile image height in pixels.
        float aspectRatio;                       ///< Profile image aspect ratio.
        float vote_average;                      ///< Community vote average for sorting.
        std::string filePath;                    ///< Image file path.
        std::string iso_639_1;                   ///< Text language inside image (empty string if null/none)
    };

    struct TmdbVideoMetadata
    {
        uint16_t size;                           ///< It's the video resolution.
        bool official;                           ///< It's official or not.
        VideoType type;                          ///< Type of video
        VideoSite site;                          ///< Video server site.
        std::string id;                          ///< Video id.
        std::string url;                         ///< Video url.
        std::string name;                        ///< Video name.  
        std::string iso_639_1;                   ///< Text language inside video (empty string if null/none).
        std::string iso_3166_1;                  ///< The region for the language.
    };

    struct TmdbImages
    {
        std::vector<TmdbImageMetadata> backdrops;
        std::vector<TmdbImageMetadata> posters;
        std::vector<TmdbImageMetadata> logos;
    };

    struct TmdbProdCompanies
    {
        uint64_t id;                             ///< The production companies id
        std::string name;                        ///< The production companies name
        std::string logo_path;                   ///< The production companies logo path. TMDB can be null here is empty if not have.
        std::string origin_country;              ///< The production companies origin country
    };

    struct TmdbGenre
    {
        uint64_t id;                             ///< The TV show or movie genre id.
        std::string name;                        ///< The TV show or movie genre name like horror, drama, ...
    };

    struct TmdbProduction
    {
        uint64_t id;                             ///< Production id
        bool adult;                              ///< Indicate whether the Production contains pornography (true) or (false) if not.
        float vote_average;                      ///< Production vote average. TMDB can be integer here is always float.
        std::string name;                        ///< Production name. Is the title in movies & name in series.
        std::string alternative_name;            ///< Is the name/title when request using another language. Can be empty.
        std::string original_language;           ///< Production original language.
        std::string overview;                    ///< Production overview, can be empty.
        std::string date;                        ///< Production date. Is release_date in movies, first_air_date in tv or empty if not have.
        std::string poster_path;                 ///< Production poster path. TMDB can be null here is empty if not have.
        std::string backdrop_path;               ///< Production backdrop path. TMDB can be null here is empty if not have.
        std::string media_type;                  ///< Production media type. Tv or Movie
    };

    struct TmdbProductionCredit : public TmdbProduction
    {
        std::optional<std::string> job;          ///< Present only in crew credits.
        std::optional<std::string> character;    ///< Present only in cast credits.

        TmdbProductionCredit() = default;
        explicit TmdbProductionCredit(TmdbProduction&& base) : TmdbProduction(std::move(base)) {}
    };

    struct TmdbProductionCredits
    {
        std::vector<TmdbProductionCredit> cast;  ///< If request for credits this is the cast array.
        std::vector<TmdbProductionCredit> crew;  ///< If request for credits this is the crew array.
    };

    struct TmdbPerson
    {
        uint64_t id;                             ///< The crew/cast/guest id
        uint32_t gender;                         ///< The crew/cast/guest  gender as number.
        bool adult;                              ///< Indicate whether that person works or has a history in the adult film industry.
        std::string job;                         ///< The crew/cast/guest job. Field for crew only, for cast is always Acting.
        std::string name;                        ///< The crew/cast/guest real name.
        std::string alternative_name;            ///< Is the name when request using another language. Can be empty.
        std::string profile_path;                ///< The crew/cast/guest profile path. TMDB can be null here is empty if not have.
        std::optional<std::string> character;    ///< The crew/cast/guest cast/guest character. Present only in Cast or Guest not present in Crew.
    };

    struct TmdbPersonCredits
    {
        std::vector<TmdbPerson> cast;            ///< If request for credits this is the cast array or empty if not.
        std::vector<TmdbPerson> crew;            ///< If request for credits this is the crew array or empty if not.
        std::optional<std::vector<TmdbPerson>> guest_stars; ///< Episode guest stars array. Only present in episodes.
    };

    struct TmdbEpisode
    {
        uint64_t id;                             ///< Episode unique ID
        uint32_t episode_number;                 ///< Episode number
        uint32_t season_number;                  ///< Season number
        float vote_average;                      ///< Episode average rating
        std::string name;                        ///< Episode name
        std::string air_date;                    ///< Air date
        std::string overview;                    ///< Plot summary
        std::string still_path;                  ///< Thumbnail image path
    };

    struct TmdbSeason
    {
        uint64_t id;                             ///< Season unique ID.
        uint32_t season_number;                  ///< Season number (0 for specials, 1, 2...)
        uint32_t episode_count = 0;              ///< Total episodes in this season. Init to 0 because is not present when request a season directly
        float vote_average;                      ///< Season average rating
        std::string name;                        ///< Season name (e.g., "Season 1")
        std::string air_date;                    ///< Season premiere air date
        std::string overview;                    ///< Season overview description
        std::string poster_path;                 ///< Season poster artwork path
    };

    struct TmdbPersonResult
    {
        TmdbPerson info;                         ///< Personal information.
        std::vector<TmdbProduction> known_for;   ///< Movies/Tv Shows he or she has worked on.
    };

    struct TmdbMovieResult
    {
        TmdbProduction info;                     ///< Basic movie information.
        std::vector<uint64_t> genre_ids;         ///< Movie genre ids array (numbers only for search/find)
    };

    struct TmdbTvShowResult
    {
        TmdbProduction info;                     ///< Basic TV Show information.
        std::vector<uint64_t> genre_ids;         ///< TV Show genre ids array (numbers only for search/find)
        std::vector<std::string> origin_country; ///< Tv Show original country.
    };

    struct TmdbSeasonResult
    {
        TmdbSeason info;                         ///< Basic season information.
        uint64_t show_id;                        ///< Parent TV Show ID (Only present with search/find)
    };

    struct TmdbEpisodeResult
    {
        TmdbEpisode info;                        ///< Basic episode information.
        uint64_t show_id;                        ///< Parent TV Show ID (Only present with find/search)
    };

    struct TmdbFindResult
    {
        std::vector<TmdbMovieResult>   movies;   ///< The Movies results.
        std::vector<TmdbTvShowResult>  shows;    ///< The Tv Shows results.
        std::vector<TmdbPersonResult>  persons;  ///< The Persons results.
        std::vector<TmdbEpisodeResult> episodes; ///< The Episodes for a TV Show results.
        std::vector<TmdbSeasonResult>  seasons;  ///< The Seasons for a TV Show results.
    };

    struct TmdbPersonDetail : public TmdbPerson
    {
        std::string biography;                   ///< Biography of the person.
        std::string birthday;                    ///< Birthday (YYYY-MM-DD) or empty.
        std::string deathday;                    ///< Deathday (YYYY-MM-DD) or empty if alive.
        std::string place_of_birth;              ///< Place of birth text.
        std::optional<TmdbProductionCredits> tvCredits;       ///< TV Shows he/she worked on (from append_to_response).
        std::optional<TmdbProductionCredits> movieCredits;    ///< Movies he/she worked on (from append_to_response).
        std::optional<std::vector<TmdbImageMetadata>> images; ///< Profile images gallery (from append_to_response).

        TmdbPersonDetail() = default;
        explicit TmdbPersonDetail(TmdbPerson&& base) : TmdbPerson(std::move(base)) {}
    };

    struct TmdbEpisodeDetail : public TmdbEpisode
    {
        uint64_t runtime = 0;                                 ///< Episode runtime in minutes.
        std::optional<TmdbPersonCredits> credits;             ///< Credits by episode.
        std::optional<std::vector<TmdbImageMetadata>> stills; ///< Stills by episode.
        std::optional<std::vector<TmdbVideoMetadata>> videos; ///< Videos by episode.

        TmdbEpisodeDetail() = default;
        explicit TmdbEpisodeDetail(TmdbEpisode&& base) : TmdbEpisode(std::move(base)) {}
    };

    struct TmdbSeasonDetail : public TmdbSeason
    {
        std::string trailer;                                    ///< Original or localized trailer for the requested language.
        std::vector<TmdbEpisodeDetail> episodes;                ///< Full detail episode list.
        std::optional<TmdbPersonCredits> credits;               ///< Season credits arrays if requested.
        std::optional<std::vector<TmdbImageMetadata>> posters;  ///< Extra images paths. 
        std::optional<std::vector<TmdbVideoMetadata>> videos;   ///< Extra videos paths.

        TmdbSeasonDetail() = default;
        explicit TmdbSeasonDetail(TmdbSeason&& base) : TmdbSeason(std::move(base)) {}
    };

    struct TmdbTvShowDetail : public TmdbProduction
    {
        bool in_production = false;              ///< TV Show is still being produced.
        uint32_t number_of_seasons  = 0;         ///< Number of Seasons for the TV Show.
        uint32_t number_of_episodes = 0;         ///< Total number of episodes for the TV Show.
        std::string status;                      ///< Current TV Show situation (Returning, Ended, etc.).
        std::string type;                        ///< TV Show format type (Scripted, Miniseries, etc.).
        std::string last_air_date;               ///< Date of the last aired episode.
        std::string homepage;                    ///< TV Show homepage.
        std::string trailer;                     ///< Original or localized trailer for the requested language.
        std::vector<uint32_t> episode_run_time;  ///< Average episode runtimes in minutes.
        std::vector<TmdbPerson> created_by;      ///< TV Show creators array.
        std::vector<TmdbGenre> genres;           ///< TV Show genres array.
        std::vector<TmdbSeasonDetail> seasons;   ///< Season list (populated with episodes if requested).
        std::vector<std::string> origin_country; ///< Tv Show original country.
        std::vector<TmdbProdCompanies> networks; ///< Networks/platforms where the show airs.
        std::vector<TmdbProdCompanies> production_companies;  ///< Production companies array.
        std::optional<TmdbPersonCredits> credits;///< TV Show credits arrays (crew, cast) if requested.
        std::optional<TmdbImages> images;        ///< Extra images paths. 
        std::optional<std::vector<TmdbVideoMetadata>> videos; ///< Extra videos paths.

        TmdbTvShowDetail() = default;
        explicit TmdbTvShowDetail(TmdbProduction&& base) : TmdbProduction(std::move(base)) {}
    };

    struct TmdbMovieDetail : public TmdbProduction
    {
        uint64_t budget  = 0;                    ///< Movie budget in USD.
        uint64_t revenue = 0;                    ///< Movie revenue in USD.
        uint32_t runtime = 0;                    ///< Movie runtime in minutes.
        std::string status;                      ///< Indicates the technical and commercial phase of production.
        std::string imdb_id;                     ///< Movie external IMDB ID.
        std::string homepage;                    ///< Movie homepage.
        std::string trailer;                     ///< Can be original or localized trailer for the requested language.
        std::vector<TmdbGenre> genres;           ///< Movie genres like horror, comedy, family, ....
        std::vector<std::string> origin_country; ///< Movie origin country or countries.
        std::vector<TmdbProdCompanies> production_companies;  ///< Movie production companies array.
        std::optional<TmdbPersonCredits> credits;///< Movie credits (crew, cast) if requested.
        std::optional<TmdbImages> images;        ///< Extra images paths. 
        std::optional<std::vector<TmdbVideoMetadata>> videos; ///< Extra videos paths.

        TmdbMovieDetail() = default;
        explicit TmdbMovieDetail(TmdbProduction&& base) : TmdbProduction(std::move(base)) {}
    };

    struct TmdbAggregateRole
    {
        uint32_t episode_count = 0;              ///< Number of episodes for this specific character or job.
        std::string credit_id;                   ///< Unique credit identifier in TMDB.
        std::string name;                        ///< Character name (for cast) or job title (for crew).
    };

    struct TmdbAggregatePerson
    {
        uint64_t id;                             ///< Person unique ID.
        uint32_t gender;                         ///< Person gender as number.
        uint32_t total_episode_count = 0;        ///< Total episodes across all roles/jobs in the show or season.
        bool adult;                              ///< Indicate whether that person has a history in the adult film industry.
        std::string name;                        ///< Person real name.
        std::string alternative_name;            ///< Original/alternative name when requested in another language. Can be empty.
        std::string profile_path;                ///< Profile image path. Empty if null in TMDB.
        std::optional<std::string> department;   ///< Department name (e.g., "Directing", "Writing"). Present only in crew.
        std::vector<TmdbAggregateRole> roles;    ///< List of characters (cast) or jobs (crew) performed.
    };

    struct TmdbAggregateCredits
    {
        std::vector<TmdbAggregatePerson> cast;   ///< Aggregated cast list.
        std::vector<TmdbAggregatePerson> crew;   ///< Aggregated crew list.
    };
}
//---------------------------------------------------------------------------------------------------------------------
#endif