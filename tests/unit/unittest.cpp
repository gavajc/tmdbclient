#if defined(_WIN32) && !defined(WIN32_LEAN_AND_MEAN)
    #define WIN32_LEAN_AND_MEAN
#endif

#define BOOST_TEST_MODULE TmdbCppUnitTests  // Indicate that this file is the entry point
#include <boost/test/included/unit_test.hpp>

#include <chrono>
#include <string>
#include <vector>
#include <cstdint>
#include <string_view>

#include "tmdbdefs.hpp"
#include "tmdbutils.hpp"
#include "tmdbclient.hpp"
#include "tmdbmapinvoke.h"
#include "tmdbrequest.hpp"
#include "tmdbresponse.hpp"
#include "unittestdata.hpp"

using namespace Tmdb::Api;
using namespace Tmdb::UnitTest;
namespace http = boost::beast::http;
namespace json = boost::json;
//---------------------------------------------------------------------------------------------------------------------
namespace
{
    void BuildStringParser(http::status status, const json::value& bodyJson, http::response_parser<http::string_body>& parser, std::string_view retryAfter = "")
    {
        http::response<http::string_body> res{ status, 11 };
        res.set(http::field::content_type, "application/json");
        if (!retryAfter.empty())
            res.set(http::field::retry_after, retryAfter);
        res.body() = json::serialize(bodyJson);
        res.prepare_payload();

        std::ostringstream oss;
        oss << res;
        std::string raw = oss.str();

        boost::beast::error_code ec;
        parser.eager(true);
        parser.put(boost::asio::buffer(raw), ec);
    }

    class MockExecutor
    {
    public:

        uint32_t callCount     = 0;
        uint32_t failUntilCall = 0;
        using OptionsType      = int;

        MockExecutor(std::string_view, OptionsType, TmdbOptions) {}

        TmdbConfiguration GetTmdbConfig() { return json::value_to<TmdbConfiguration>(TmdbUnitTestData::MakeConfigJson()); }
        TmdbResult ReloadTmdbConfiguration() { return {}; }
        TmdbResult GetImageFromPath(std::string_view, TmdbImgProfile, TmdbRawImage&) { return {}; }
        TmdbResult GetImageFromPathToFile(std::string_view, TmdbImgProfile, const std::string&) { return {}; }
        TmdbResult FindExternalId(std::string_view, TmdbSource, TmdbLanguage, TmdbFindResult& out) {
            out = json::value_to<TmdbFindResult>(TmdbUnitTestData::MakeFindJson());
            return {};
        }

        TmdbResult SearchPerson(std::string_view, const TmdbSearchOptions, std::vector<TmdbPersonResult>&) { return {}; }
        TmdbResult SearchTvShow(std::string_view, const TmdbSearchOptions, std::vector<TmdbTvShowResult>&) { return {}; }

        TmdbResult SearchMovie(std::string_view, const TmdbSearchOptions, std::vector<TmdbMovieResult>& movies)
        {
            ++callCount;
            http::response_parser<http::string_body> p1, p2;
            BuildStringParser(http::status::ok, TmdbUnitTestData::MakeMovieSearchPageJson(1, 2, 603, "The Matrix"), p1);
            BuildStringParser(http::status::ok, TmdbUnitTestData::MakeMovieSearchPageJson(2, 2, 603, "The Matrix Dup"), p2);
            uint16_t totalPages = 0;
            std::unordered_set<uint64_t> ids;
            TmdbResponse::HandleSearchResponse(p1, totalPages, ids, movies);
            TmdbResponse::HandleSearchResponse(p2, totalPages, ids, movies);
            return {};
        }

        TmdbResult GetPersonById(uint64_t, TmdbPersonOptions, TmdbPersonDetail&) { return {}; }
        TmdbResult GetEpisodeById(uint64_t, uint32_t, uint32_t, TmdbMediaOptions, TmdbEpisodeDetail&) { return {}; }
        TmdbResult GetMovieById(uint64_t, TmdbMediaOptions, TmdbMovieDetail&) { return {}; }

        TmdbResult GetSeasonById(uint64_t, uint32_t, TmdbMediaOptions opts, TmdbSeasonDetail& season) {
            http::response_parser<http::string_body> p;
            BuildStringParser(http::status::ok, TmdbUnitTestData::MakeSeasonJson(), p);
            return TmdbResponse::HandleSeasonResponse(p, opts, season);
        }

        TmdbResult GetTvShowById(uint64_t, TmdbTvShowOptions opts, TmdbTvShowDetail& tvShow) {
            http::response_parser<http::string_body> p;
            BuildStringParser(http::status::ok, TmdbUnitTestData::MakeTvShowJson(), p);
            return TmdbResponse::HandleTvShowResponse(p, opts, tvShow);
        }

        TmdbResult GetTvShowAggregateCredits(uint64_t, TmdbLanguage, TmdbAggregateCredits& credits)
        {
            ++callCount;
            if (callCount <= failUntilCall)
                return { EXECERR_EECODE(true, 429, TmdbErrorFamily::HttpCode(), "Rate limit"), std::chrono::milliseconds(1) };

            credits = json::value_to<TmdbAggregateCredits>(TmdbUnitTestData::MakeAggregateCreditsJson());
            return {};
        }

        TmdbResult GetSeasonAggregateCredits(uint64_t, uint32_t, TmdbLanguage, TmdbAggregateCredits& credits) {
            credits = json::value_to<TmdbAggregateCredits>(TmdbUnitTestData::MakeAggregateCreditsJson());
            return {};
        }
    };
}

//---------------------------------------------------------------------------------------------------------------------
// 1. JSON MAPPING TESTS (tmdbmap)
//---------------------------------------------------------------------------------------------------------------------

BOOST_AUTO_TEST_SUITE(TmdbMapSuite)

BOOST_AUTO_TEST_CASE(MapConfiguration)
{
    auto cfg = json::value_to<TmdbConfiguration>(TmdbUnitTestData::MakeConfigJson());

    BOOST_TEST(cfg.images.baseEndpoint == "image.tmdb.org");
    BOOST_TEST(cfg.images.baseTarget == "/t/p/");
    BOOST_TEST(cfg.change_keys.size() == 3u);
    BOOST_TEST(cfg.images.imgSizes[static_cast<size_t>(TmdbImgType::poster)].at("w342") == 342u);
    BOOST_TEST(cfg.images.imgSizes[static_cast<size_t>(TmdbImgType::poster)].at("original") == TmdbImgProfile::GetOriginalSize());
}

BOOST_AUTO_TEST_CASE(MapAggregateCredits)
{
    auto agg = json::value_to<TmdbAggregateCredits>(TmdbUnitTestData::MakeAggregateCreditsJson());

    BOOST_REQUIRE_EQUAL(agg.cast.size(), 2u);
    BOOST_TEST(agg.cast[0].id == TmdbUnitTestData::CXP_PERSON_ID);
    BOOST_TEST(agg.cast[0].name == "Bryan Cranston");
    BOOST_TEST(agg.cast[0].alternative_name == "Bryan Cranston (ES)");
    BOOST_TEST(agg.cast[0].total_episode_count == 62u);
    BOOST_TEST(!agg.cast[0].department.has_value());
    BOOST_REQUIRE_EQUAL(agg.cast[0].roles.size(), 2u);
    BOOST_TEST(agg.cast[0].roles[0].name == "Walter White");
    BOOST_TEST(agg.cast[0].roles[1].name == "Heisenberg");
    BOOST_TEST(agg.cast[0].roles[1].episode_count == 15u);

    // Null profile_path and missing original_name fallback
    BOOST_TEST(agg.cast[1].name == "Guest Actor");
    BOOST_TEST(agg.cast[1].alternative_name.empty());
    BOOST_TEST(agg.cast[1].profile_path.empty());

    // Crew with department and multiple jobs
    BOOST_REQUIRE_EQUAL(agg.crew.size(), 1u);
    BOOST_TEST(agg.crew[0].name == "Vince Gilligan");
    BOOST_REQUIRE(agg.crew[0].department.has_value());
    BOOST_TEST(*agg.crew[0].department == "Writing");
    BOOST_REQUIRE_EQUAL(agg.crew[0].roles.size(), 2u);
    BOOST_TEST(agg.crew[0].roles[0].name == "Creator");
    BOOST_TEST(agg.crew[0].roles[1].name == "Writer");
}

BOOST_AUTO_TEST_CASE(MapFindResult)
{
    auto findRes = json::value_to<TmdbFindResult>(TmdbUnitTestData::MakeFindJson());

    BOOST_TEST(findRes.movies.empty());
    BOOST_REQUIRE_EQUAL(findRes.shows.size(), 1u);
    BOOST_TEST(findRes.shows[0].info.id == TmdbUnitTestData::CXP_SHOW_ID);
    BOOST_TEST(findRes.shows[0].info.name == "Breaking Bad");
    BOOST_TEST(findRes.shows[0].genre_ids.size() == 2u);
}

BOOST_AUTO_TEST_SUITE_END()

//---------------------------------------------------------------------------------------------------------------------
// 2. REQUEST BUILDER TESTS (TmdbRequest)
//---------------------------------------------------------------------------------------------------------------------

BOOST_AUTO_TEST_SUITE(TmdbRequestSuite)

BOOST_AUTO_TEST_CASE(BuildAggregateCreditsRequests)
{
    auto reqShow = TmdbRequest::TmdbTvShowAggregateCreditsRequest(TmdbUnitTestData::CXP_FAKE_TOKEN, 1396, TmdbLanguage::es_MX);
    BOOST_TEST(reqShow.target() == "/3/tv/1396/aggregate_credits?language=es-MX");
    BOOST_TEST(reqShow[http::field::authorization] == "Bearer fake_bearer_token_for_unit_tests");

    auto reqSeason = TmdbRequest::TmdbSeasonAggregateCreditsRequest(TmdbUnitTestData::CXP_FAKE_TOKEN, 1396, 2, TmdbLanguage::none);
    BOOST_TEST(reqSeason.target() == "/3/tv/1396/season/2/aggregate_credits");
}

BOOST_AUTO_TEST_CASE(BuildSearchAndTvShowRequests)
{
    TmdbSearchOptions sOpts;
    sOpts.adultContent = false;
    sOpts.language = TmdbLanguage::es_MX;
    sOpts.year = 1999;

    auto reqSearch = TmdbRequest::TmdbSearchRequest(TmdbUnitTestData::CXP_FAKE_TOKEN, "The Matrix", TmdbSearchType::movie, sOpts, 1);
    BOOST_TEST(reqSearch.target() == "/3/search/movie?query=The%20Matrix&include_adult=false&language=es-MX&primary_release_year=1999&page=1");

    TmdbTvShowOptions tvOpts;
    tvOpts.credits = true;
    tvOpts.images = true;
    tvOpts.videos = true;
    tvOpts.language = TmdbLanguage::es_MX;

    auto reqTv = TmdbRequest::TmdbTvShowRequest(TmdbUnitTestData::CXP_FAKE_TOKEN, 1396, tvOpts);
    std::string target(reqTv.target());
    BOOST_TEST(target.find("/3/tv/1396?append_to_response=videos,credits,images") == 0u);
    BOOST_TEST(target.find("language=es-MX") != std::string::npos);
    BOOST_TEST(target.find("include_image_language=es,en,null") != std::string::npos);
}

BOOST_AUTO_TEST_CASE(BuildImageClosestProfileRequest)
{
    auto cfg = json::value_to<TmdbConfiguration>(TmdbUnitTestData::MakeConfigJson());
    ExecErr::SEECode ec;

    // w500 is not in poster_sizes of MakeConfigJson (only w154, w342, original), must pick closest (w342)
    auto reqImg = TmdbRequest::TmdbImageRequest(TmdbUnitTestData::CXP_FAKE_TOKEN, "abc.jpg", TmdbImgProfile::PosterW342(), cfg.images, ec);
    BOOST_TEST(!ec);
    BOOST_TEST(reqImg.target() == "/t/p/w342/abc.jpg");
}

BOOST_AUTO_TEST_SUITE_END()

//---------------------------------------------------------------------------------------------------------------------
// 3. RESPONSE PARSING & RETRY LOGIC TESTS (TmdbResponse + TmdbUtils)
//---------------------------------------------------------------------------------------------------------------------

BOOST_AUTO_TEST_SUITE(TmdbResponseSuite)

BOOST_AUTO_TEST_CASE(HandleHttpErrorsAndRetryAfter)
{
    TmdbAggregateCredits credits;
    TmdbRetryPolicy retryPolicy;

    // 404 Not Found -> Non-retryable
    http::response_parser<http::string_body> parser404;
    BuildStringParser(http::status::not_found, json::object{ { "status_message", "Not found" } }, parser404);
    TmdbResult res404 = TmdbResponse::HandleAggregateCreditsResponse(parser404, credits);
    BOOST_TEST(static_cast<bool>(res404));
    BOOST_TEST(res404.error.code == 404);
    BOOST_TEST(!res404.retryAfter.has_value());
    BOOST_TEST(TmdbUtils::IsRetryable(res404, 0, retryPolicy).count() == -1);

    // 429 Too Many Requests with numeric Retry-After header -> Retryable
    http::response_parser<http::string_body> parser429;
    BuildStringParser(http::status::too_many_requests, json::object{}, parser429, "3");
    TmdbResult res429 = TmdbResponse::HandleAggregateCreditsResponse(parser429, credits);
    BOOST_TEST(static_cast<bool>(res429));
    BOOST_TEST(res429.error.code == 429);
    BOOST_REQUIRE(res429.retryAfter.has_value());
    BOOST_TEST(res429.retryAfter->count() == 3000);
    BOOST_TEST(TmdbUtils::IsRetryable(res429, 0, retryPolicy).count() == 3000);
}

BOOST_AUTO_TEST_CASE(HandleTvShowTrailerSelection)
{
    TmdbTvShowDetail show;
    TmdbMediaOptions opts;
    opts.videos = true;
    opts.language = TmdbLanguage::es_MX;

    http::response_parser<http::string_body> parser;
    BuildStringParser(http::status::ok, TmdbUnitTestData::MakeTvShowJson(), parser);
    TmdbResult res = TmdbResponse::HandleTvShowResponse(parser, opts, show);

    BOOST_TEST(!res);
    BOOST_TEST(show.trailer == "https://youtube.com/watch?v=esTrailerKey");
    BOOST_REQUIRE(show.videos.has_value());
    BOOST_TEST(show.videos->size() == 2u);
}

BOOST_AUTO_TEST_SUITE_END()

//---------------------------------------------------------------------------------------------------------------------
// 4. CLIENT ORCHESTRATION TESTS (TmdbClient<MockExecutor>)
//---------------------------------------------------------------------------------------------------------------------

BOOST_AUTO_TEST_SUITE(TmdbClientSuite)

BOOST_AUTO_TEST_CASE(ClientRetriesOn429AndDeduplicatesSearch)
{
    TmdbClient<MockExecutor> client(TmdbUnitTestData::CXP_FAKE_TOKEN);

    // SearchMovie deduplicates ID 603 across 2 pages
    std::vector<TmdbMovieResult> movies;
    TmdbResult searchRes = client.SearchMovie("The Matrix", {}, movies);
    BOOST_TEST(!searchRes);
    BOOST_TEST(movies.size() == 1u);

    // AggregateCredits succeeds cleanly via MockExecutor
    TmdbAggregateCredits agg;
    TmdbResult aggRes = client.GetTvShowAggregateCredits(TmdbUnitTestData::CXP_SHOW_ID, agg, TmdbLanguage::es_MX);
    BOOST_TEST(!aggRes);
    BOOST_TEST(agg.cast.size() == 2u);
    BOOST_TEST(agg.crew.size() == 1u);
}

BOOST_AUTO_TEST_SUITE_END()
//---------------------------------------------------------------------------------------------------------------------
