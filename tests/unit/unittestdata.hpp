#ifndef UNIT_TEST_DATA_HPP
#define UNIT_TEST_DATA_HPP
//---------------------------------------------------------------------------------------------------------------------

#include <string_view>
#include <boost/json.hpp>

#include "tmdbdefs.hpp"
//---------------------------------------------------------------------------------------------------------------------

namespace Tmdb::UnitTest
{
    namespace json = boost::json;

    class TmdbUnitTestData
    {
    public:

        static constexpr std::string_view CXP_FAKE_TOKEN = "fake_bearer_token_for_unit_tests";
        static constexpr uint64_t CXP_SHOW_ID = 1396;
        static constexpr uint64_t CXP_MOVIE_ID = 603;
        static constexpr uint64_t CXP_PERSON_ID = 17419;
        static constexpr uint32_t CXP_SEASON_NUM = 1;
        static constexpr uint32_t CXP_EPISODE_NUM = 1;

        static json::value MakeConfigJson()
        {
            return {
                { "images", {
                    { "base_url", "http://image.tmdb.org/t/p/" },
                    { "secure_base_url", "https://image.tmdb.org/t/p/" },
                    { "backdrop_sizes", { "w300", "w780", "w1280", "original" } },
                    { "logo_sizes",     { "w45", "w185", "w500", "original" } },
                    { "poster_sizes",   { "w154", "w342", "w500", "original" } },
                    { "profile_sizes",  { "w45", "w185", "h632", "original" } },
                    { "still_sizes",    { "w92", "w185", "w300", "original" } }
                }},
                { "change_keys", { "adult", "air_date", "also_known_as" } }
            };
        }

        static json::value MakeMovieSearchPageJson(uint16_t page, uint16_t totalPages, uint64_t movieId, std::string_view title)
        {
            return {
                { "page", page },
                { "total_pages", totalPages },
                { "results", json::array{
                    {
                        { "id", movieId },
                        { "adult", false },
                        { "vote_average", 8.7 },
                        { "title", title },
                        { "original_title", "The Matrix" },
                        { "original_language", "en" },
                        { "overview", "Sci-fi classic." },
                        { "release_date", "1999-03-31" },
                        { "poster_path", "/poster.jpg" },
                        { "backdrop_path", nullptr },
                        { "genre_ids", { 28, 878 } }
                    }
                }}
            };
        }

        static json::value MakeFindJson()
        {
            return {
                { "movie_results", json::array{} },
                { "person_results", json::array{} },
                { "tv_episode_results", json::array{} },
                { "tv_season_results", json::array{} },
                { "tv_results", json::array{
                    {
                        { "id", CXP_SHOW_ID },
                        { "adult", false },
                        { "vote_average", 9.0 },
                        { "name", "Breaking Bad" },
                        { "original_name", "Breaking Bad" },
                        { "original_language", "en" },
                        { "overview", "Chemistry teacher." },
                        { "first_air_date", "2008-01-20" },
                        { "poster_path", "/bb.jpg" },
                        { "backdrop_path", "/bb_bg.jpg" },
                        { "genre_ids", { 18, 80 } },
                        { "origin_country", { "US" } }
                    }
                }}
            };
        }

        static json::value MakeAggregateCreditsJson()
        {
            return {
                { "id", CXP_SHOW_ID },
                { "cast", json::array{
                    {
                        { "id", CXP_PERSON_ID },
                        { "gender", 2 },
                        { "adult", false },
                        { "name", "Bryan Cranston (ES)" },
                        { "original_name", "Bryan Cranston" },
                        { "profile_path", "/bryan.jpg" },
                        { "total_episode_count", 62 },
                        { "roles", json::array{
                            { { "credit_id", "c1" }, { "character", "Walter White" }, { "episode_count", 62 } },
                            { { "credit_id", "c2" }, { "character", "Heisenberg"   }, { "episode_count", 15 } }
                        }}
                    },
                    {
                        { "id", 99999 },
                        { "gender", 0 },
                        { "adult", false },
                        { "name", "Guest Actor" },
                        { "profile_path", nullptr },
                        { "total_episode_count", 1 },
                        { "roles", json::array{
                            { { "credit_id", "c3" }, { "character", "Doctor" }, { "episode_count", 1 } }
                        }}
                    }
                }},
                { "crew", json::array{
                    {
                        { "id", 66633 },
                        { "gender", 2 },
                        { "adult", false },
                        { "name", "Vince Gilligan" },
                        { "profile_path", nullptr },
                        { "department", "Writing" },
                        { "total_episode_count", 62 },
                        { "jobs", json::array{
                            { { "credit_id", "j1" }, { "job", "Creator" }, { "episode_count", 62 } },
                            { { "credit_id", "j2" }, { "job", "Writer"  }, { "episode_count", 13 } }
                        }}
                    }
                }}
            };
        }

        static json::value MakeTvShowJson()
        {
            return {
                { "id", CXP_SHOW_ID },
                { "adult", false },
                { "vote_average", 8.9 },
                { "name", "Breaking Bad (LA)" },
                { "original_name", "Breaking Bad" },
                { "original_language", "en" },
                { "overview", "Chemistry teacher." },
                { "first_air_date", "2008-01-20" },
                { "last_air_date", "2013-09-29" },
                { "poster_path", "/bb.jpg" },
                { "backdrop_path", nullptr },
                { "in_production", false },
                { "number_of_seasons", 1 },
                { "number_of_episodes", 7 },
                { "status", "Ended" },
                { "type", "Scripted" },
                { "homepage", "https://amc.com" },
                { "episode_run_time", { 45, 47 } },
                { "created_by", json::array{} },
                { "genres", json::array{ { { "id", 18 }, { "name", "Drama" } } } },
                { "origin_country", { "US" } },
                { "networks", json::array{} },
                { "production_companies", json::array{} },
                { "seasons", json::array{
                    {
                        { "id", 3572 },
                        { "season_number", CXP_SEASON_NUM },
                        { "episode_count", 7 },
                        { "vote_average", 8.5 },
                        { "name", "Season 1" },
                        { "air_date", "2008-01-20" },
                        { "overview", "First season." },
                        { "poster_path", "/s1.jpg" }
                    }
                }},
                { "videos", {
                    { "results", json::array{
                        { { "id", "v1" }, { "key", "HhesaQXLuRY" }, { "site", "YouTube" }, { "type", "Trailer" }, { "size", 1080 }, { "official", true }, { "name", "Trailer EN" }, { "iso_639_1", "en" }, { "iso_3166_1", "US" } },
                        { { "id", "v2" }, { "key", "esTrailerKey" }, { "site", "YouTube" }, { "type", "Trailer" }, { "size", 1080 }, { "official", true }, { "name", "Trailer ES" }, { "iso_639_1", "es" }, { "iso_3166_1", "MX" } }
                    }}
                }}
            };
        }

        static json::value MakeSeasonJson()
        {
            return {
                { "id", 3572 },
                { "season_number", CXP_SEASON_NUM },
                { "vote_average", 8.5 },
                { "name", "Temporada 1" },
                { "air_date", "2008-01-20" },
                { "overview", "Primera temporada." },
                { "poster_path", "/s1.jpg" },
                { "episodes", json::array{
                    {
                        { "id", 62085 },
                        { "episode_number", CXP_EPISODE_NUM },
                        { "season_number", CXP_SEASON_NUM },
                        { "runtime", 58 },
                        { "vote_average", 8.3 },
                        { "name", "Pilot" },
                        { "air_date", "2008-01-20" },
                        { "overview", "Diagnosed with cancer." },
                        { "still_path", "/ep1.jpg" }
                    }
                }}
            };
        }
    };
}
//---------------------------------------------------------------------------------------------------------------------
#endif
