
#include <map>
#include <mutex>
#include <limits>
#include <chrono>
#include <string>
#include <atomic>
#include <thread>
#include <sstream>
#include <fstream>
#include <iostream>
#include <filesystem>

#include "tmdbclient.hpp"
#include "tmdbpoolexecutor.h"
//---------------------------------------------------------------------------------------------------------------------

#if defined(WIN32) || defined(_WIN32) || defined(__WIN32)
    #include <windows.h>
    static void EnableAnsiColors()
    {
        HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
        if (hOut == INVALID_HANDLE_VALUE) return;

        DWORD dwMode = 0;
        if (!GetConsoleMode(hOut, &dwMode)) return;

        dwMode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
        SetConsoleMode(hOut, dwMode);
    }

    static void ConfigureUnicodeConsole()
    {
        SetConsoleOutputCP(CP_UTF8);
        SetConsoleCP(CP_UTF8);
    }
#else
    static void EnableAnsiColors() {}
    static void ConfigureUnicodeConsole() {}
#endif
//---------------------------------------------------------------------------------------------------------------------

class TmdbApiTest
{
private:

    static constexpr std::string_view CXP_RESET           = "\033[0m";
    static constexpr std::string_view CXP_RED             = "\033[31m";
    static constexpr std::string_view CXP_GREEN           = "\033[32m";
    static constexpr std::string_view CXP_YELLOW          = "\033[33m";
    static constexpr std::string_view CXP_BLUE            = "\033[34m";
    static constexpr std::string_view CXP_MAGENTA         = "\033[35m";
    static constexpr std::string_view CXP_CYAN            = "\033[36m";
    static constexpr std::string_view CXP_WHITE           = "\033[37m";
    static constexpr std::string_view CXP_CLEAR_SCR       = "\033[H\033[2J\033[3J";
    static constexpr std::string_view CXP_BACKDROP_IMG    = "rSnMQ82mFlpBLRt2UvohO6sgemd.jpg"; // Miracle on 34th Street (1947)
    static constexpr std::string_view CXP_POSTER_IMG      = "vehuIm3y6BeMI7mYjxzaA1H8M0k.jpg"; // Miracle on 34th Street (1947)
    static constexpr std::string_view CXP_PROFILE_IMG     = "bVZRMlpjTAO2pJK6v90buFgVbSW.jpg"; // Michael Cain
    static constexpr std::string_view CXP_STILL_IMG       = "emCTXkkwqlJRC6wrj1qQVE8umsi.jpg"; // The Simpson
    static constexpr std::string_view CXP_IMDB_MOVIE_ID   = "tt1630029";    // Avatar: The Way of Water
    static constexpr std::string_view CXP_IMDB_TVSHOW_ID  = "tt0944947";    // Game of Thrones
    static constexpr std::string_view CXP_IMDB_EPISODE_ID = "tt1480055";    // Game of Thrones: Winter Is Coming
    static constexpr std::string_view CXP_TVDB_SEASON_ID  = "522572";       // True Detective Season 1
    static constexpr std::string_view CXP_WIKI_PERSON_ID  = "Q37079";       // Tom Cruise 
    static constexpr std::string_view CXP_MOVIE_NAME      = "Aliens";
    static constexpr std::string_view CXP_TVSHOW_NAME     = "Alien";
    static constexpr std::string_view CXP_PERSON_NAME     = "Michael Cain";
    static constexpr uint16_t CXP_MOVIE_YEAR              = 1986;
    static constexpr uint32_t CXP_TEST_PERSON_ID          = 2963;           // Nicolas Cage
    static constexpr uint32_t CXP_TEST_MOVIE_ID           = 1423191;        // Resident Evil (2026)
    static constexpr uint32_t CXP_TEST_TVSHOW_ID          = 1396;           // Breaking Bad 
    static constexpr uint16_t CXP_TEST_SEASON_NUM         = 1;
    static constexpr uint16_t CXP_TEST_EPISODE_NUM        = 1;

    using TestFunc = Tmdb::Api::TmdbResult(TmdbApiTest::*)(uint16_t);

    bool isMultiThread;
    std::mutex printMutex;
    std::filesystem::path tmpDir;
    std::unique_ptr<Tmdb::Api::TmdbClient<Tmdb::Api::TmdbPoolExecutor>> client;
    std::vector<std::pair<std::string_view,Tmdb::Api::TmdbImgProfile>> imgPaths =
    {
        {CXP_BACKDROP_IMG,Tmdb::Api::TmdbImgProfile::BackDropW300() },
        {CXP_POSTER_IMG  ,Tmdb::Api::TmdbImgProfile::PosterW500()   },
        {CXP_PROFILE_IMG ,Tmdb::Api::TmdbImgProfile::ProfileH632()  },
        {CXP_STILL_IMG   ,Tmdb::Api::TmdbImgProfile::StillOriginal()}
    };

    template <typename... Args>
    void SafePrint(Args&&... args)
    {
        std::unique_lock<std::mutex> printLock(printMutex, std::defer_lock);

        if (isMultiThread)
            printLock.lock();

        (std::cout << ... << std::forward<Args>(args)) << std::endl;
    }

    void ClearScreen() { std::cout << CXP_CLEAR_SCR << std::flush; }

    void PrintResult(Tmdb::Api::TmdbResult &result)
    {
        if (result)
            SafePrint(result.error, "\nTEST RESULT: [",CXP_RED,"FAILED",CXP_RESET,"]\n");
        else
            SafePrint("TEST RESULT: [",CXP_GREEN,"PASSED",CXP_RESET,"]\n");
    }

    std::filesystem::path GetUniqueImgFileName(uint16_t id)
    {
        std::stringstream ss;
        static std::atomic<uint64_t> counter{0};
        uint16_t index           = id % imgPaths.size();
        uint64_t uniqueCounter   = counter.fetch_add(1, std::memory_order_relaxed);
        auto now                 = std::chrono::high_resolution_clock::now();
        auto microseconds        = std::chrono::duration_cast<std::chrono::microseconds>(now.time_since_epoch()).count();
        std::string_view imgPath = imgPaths.at(index).first.front() == '/' ? imgPaths.at(index).first.substr(1) : imgPaths.at(index).first;

        ss << id << "_" << uniqueCounter << "_" << microseconds << "_" << imgPath;

        return tmpDir / ss.str();
    }

public:

    TmdbApiTest(std::string_view bearerKey) : isMultiThread(false)
    {
        tmpDir = std::filesystem::temp_directory_path();
        client = std::make_unique<Tmdb::Api::TmdbClient<Tmdb::Api::TmdbPoolExecutor>>(bearerKey, Tmdb::Api::TmdbPoolOptions{ 4, 4 });
    }

    Tmdb::Api::TmdbResult GetTmdbConfig(uint16_t id)
    {
        SafePrint(CXP_WHITE,"TEST [",CXP_RESET,CXP_BLUE,__func__,CXP_RESET,CXP_WHITE,"] EXECUTED BY: ",CXP_RESET,CXP_MAGENTA,id,CXP_RESET);

        std::string imgProfText;
        Tmdb::Api::TmdbConfiguration config = client->GetTmdbConfig();
        Tmdb::Api::TmdbResult result = { {true,-1,ExecErr::ErrorFamily::Logic(),"Missing data"} };

        if (config.images.baseTarget.empty())
            return result;
        if (config.images.baseEndpoint.empty())
            return result;

        std::vector<Tmdb::Api::TmdbImgType> imgTypes { Tmdb::Api::TmdbImgType::backdrop,
                                                       Tmdb::Api::TmdbImgType::logo    ,
                                                       Tmdb::Api::TmdbImgType::poster ,
                                                       Tmdb::Api::TmdbImgType::profile,
                                                       Tmdb::Api::TmdbImgType::still
                                                     };

        for (const auto type : imgTypes)
        {
            const auto &imgRef = config.images.imgSizes.at(static_cast<uint8_t>(type));
            if (imgRef.empty())
                return result;
            else {
                imgProfText += Tmdb::Api::TmdbUtils::GetImageTypeName(type);
                imgProfText += ": " + std::to_string(imgRef.size()) + "\n";
            }
        }

        SafePrint("TARGET: ",config.images.baseTarget, " ENDPOINT: ",config.images.baseEndpoint,
                  " IMG ARRAYS: ",imgProfText, " CHANGE KEYS: ", config.change_keys.size() );

        return {};
    }

    Tmdb::Api::TmdbResult ReloadTmdbConfiguration(uint16_t id)
    {
        SafePrint(CXP_WHITE,"TEST [",CXP_RESET,CXP_BLUE,__func__,CXP_RESET,CXP_WHITE,"] EXECUTED BY: ",CXP_RESET,CXP_MAGENTA,id,CXP_RESET);

        Tmdb::Api::TmdbResult result = client->ReloadTmdbConfiguration();

        if (result)
            return result;

        return GetTmdbConfig(id);
    }

    Tmdb::Api::TmdbResult GetImageFromPath(uint16_t id)
    {
        SafePrint(CXP_WHITE,"TEST [",CXP_RESET,CXP_BLUE,__func__,CXP_RESET,CXP_WHITE,"] EXECUTED BY: ",CXP_RESET,CXP_MAGENTA,id,CXP_RESET);

        Tmdb::Api::TmdbRawImage imgData;
        uint16_t index               = id % imgPaths.size();
        Tmdb::Api::TmdbResult result = client->GetImageFromPath(imgPaths.at(index).first, imgPaths.at(index).second, imgData);

        if (result)
            return result;
        if (imgData.image.empty())
            SafePrint("Empty image nothing to save ...");
        else
        {
            std::filesystem::path fullPath = GetUniqueImgFileName(id);
            std::ofstream outputFile(fullPath, std::ios::out | std::ios::binary);

            if (!outputFile.is_open())
                SafePrint(CXP_MAGENTA,"Unable to open output file: ", fullPath, CXP_RESET);
            else
                outputFile.write(reinterpret_cast<const char*>(imgData.image.data()), imgData.image.size());
        }

        return {};
    }

    Tmdb::Api::TmdbResult GetImageFromPathToFile(uint16_t id)
    {
        SafePrint(CXP_WHITE,"TEST [",CXP_RESET,CXP_BLUE,__func__,CXP_RESET,CXP_WHITE,"] EXECUTED BY: ",CXP_RESET,CXP_MAGENTA,id,CXP_RESET);

        uint16_t index                 = id % imgPaths.size();
        std::filesystem::path fullPath = GetUniqueImgFileName(id);
        Tmdb::Api::TmdbResult result   = client->GetImageFromPathToFile(imgPaths.at(index).first, imgPaths.at(index).second, fullPath.string());

        if (result)
            return result;

        return {};
    }

    Tmdb::Api::TmdbResult FindExternalId(uint16_t id)
    {
        SafePrint(CXP_WHITE, "TEST [", CXP_RESET, CXP_BLUE, __func__, CXP_RESET, CXP_WHITE, "] EXECUTED BY: ", CXP_RESET, CXP_MAGENTA, id, CXP_RESET);

        std::string nop;
        std::vector<std::pair<std::string_view, Tmdb::Api::TmdbSource>> ids =
        { 
            { CXP_IMDB_MOVIE_ID  , Tmdb::Api::TmdbSource::imdb_id     }, // MOVIE
            { CXP_IMDB_TVSHOW_ID , Tmdb::Api::TmdbSource::imdb_id     }, // TV SHOW
            { CXP_IMDB_EPISODE_ID, Tmdb::Api::TmdbSource::imdb_id     }, // EPISODE
            { CXP_TVDB_SEASON_ID , Tmdb::Api::TmdbSource::tvdb_id     }, // SEASON
            { CXP_WIKI_PERSON_ID , Tmdb::Api::TmdbSource::wikidata_id }  // PERSON
        };
        
        for (size_t index = 0; index < ids.size(); ++index)
        {
            Tmdb::Api::TmdbFindResult findResult;
            Tmdb::Api::TmdbResult result = client->FindExternalId(ids[index].first, ids[index].second, findResult, Tmdb::Api::TmdbLanguage::es_MX);

            if (result)
                return result;

            switch (index)
            {
                case 0:
                    SafePrint("TOTAL RESULTS IN MOVIES: ", findResult.movies.size());
                    if (!findResult.movies.empty())
                        SafePrint("MOVIE TITLE: \"", findResult.movies[0].info.name, "\" YEAR: ", findResult.movies[0].info.date);
                break;
                case 1:
                    SafePrint("TOTAL RESULTS IN TV SHOWS: ", findResult.shows.size());
                    if (!findResult.shows.empty())
                        SafePrint("TV SHOW NAME: \"", findResult.shows[0].info.name, "\" YEAR: ", findResult.shows[0].info.date);
                break;
                case 2:
                    SafePrint("TOTAL RESULTS IN EPISODES: ", findResult.episodes.size());
                    if (!findResult.episodes.empty())
                        SafePrint("ESPISODE NAME: \"", findResult.episodes[0].info.name, "\" YEAR: ", findResult.episodes[0].info.air_date);
                break;
                case 3:
                    SafePrint("TOTAL RESULTS IN SEASONS: ", findResult.seasons.size());
                    if (!findResult.seasons.empty())
                        SafePrint("SEASON NAME: \"", findResult.seasons[0].info.name, "\" YEAR: ", findResult.seasons[0].info.air_date);
                break;
                case 4:
                    SafePrint("TOTAL RESULTS IN PERSONS: ", findResult.persons.size());
                    if (!findResult.persons.empty()) {
                        std::string& production = nop;

                        if (!findResult.persons[0].known_for.empty())
                            production = findResult.persons[0].known_for[0].name;

                        SafePrint("SEASON NAME: \"", findResult.persons[0].info.name, "\" KNOWN FOR: ", production);
                    }
                break;
            }
        }

        return {};
    }

    Tmdb::Api::TmdbResult SearchPerson(uint16_t id)
    {
        SafePrint(CXP_WHITE,"TEST [",CXP_RESET,CXP_BLUE,__func__,CXP_RESET,CXP_WHITE,"] EXECUTED BY: ",CXP_RESET,CXP_MAGENTA,id,CXP_RESET);

        std::string nop;
        std::vector<Tmdb::Api::TmdbPersonResult> persons;
        Tmdb::Api::TmdbResult result = client->SearchPerson(CXP_PERSON_NAME,{ std::nullopt, 0 }, persons);

        if (result)
            return result;

        for (const auto& person : persons)
        {
            std::string &production = nop;

            if (!person.known_for.empty())
                production = person.known_for[0].name;

             SafePrint("NAME: \"",person.info.name,"\" KNOWN FOR: ",production);
        }

        return {};
    }

    Tmdb::Api::TmdbResult SearchMovie(uint16_t id)
    {
        SafePrint(CXP_WHITE, "TEST [", CXP_RESET, CXP_BLUE, __func__, CXP_RESET, CXP_WHITE, "] EXECUTED BY: ", CXP_RESET, CXP_MAGENTA, id, CXP_RESET);

        std::vector<Tmdb::Api::TmdbMovieResult> movies;
        Tmdb::Api::TmdbResult result = client->SearchMovie(CXP_MOVIE_NAME, { CXP_MOVIE_YEAR }, movies);

        if (result)
            return result;

        for (const auto& movie : movies)
             SafePrint("TITLE: \"", movie.info.name, "\" YEAR: ", movie.info.date);

        return {};
    }

    Tmdb::Api::TmdbResult SearchTvShow(uint16_t id)
    {
        SafePrint(CXP_WHITE, "TEST [", CXP_RESET, CXP_BLUE, __func__, CXP_RESET, CXP_WHITE, "] EXECUTED BY: ", CXP_RESET, CXP_MAGENTA, id, CXP_RESET);

        std::vector<Tmdb::Api::TmdbTvShowResult> shows;
        Tmdb::Api::TmdbResult result = client->SearchTvShow(CXP_TVSHOW_NAME, { std::nullopt, 0 }, shows);

        if (result)
            return result;

        for (const auto& show : shows)
            SafePrint("NAME: \"", show.info.name, "\" YEAR: ", show.info.date);

        return {};
    }

    Tmdb::Api::TmdbResult GetPersonById(uint16_t id)
    {
        SafePrint(CXP_WHITE, "TEST [", CXP_RESET, CXP_BLUE, __func__, CXP_RESET, CXP_WHITE, "] EXECUTED BY: ", CXP_RESET, CXP_MAGENTA, id, CXP_RESET);

        Tmdb::Api::TmdbPersonDetail person;
        Tmdb::Api::TmdbPersonOptions options = { true, Tmdb::Api::TmdbCreditType::all, Tmdb::Api::TmdbLanguage::es_MX };
        Tmdb::Api::TmdbResult result         = client->GetPersonById(CXP_TEST_PERSON_ID, options, person);

        if (result)
            return result;

        size_t imgSize = (person.images) ? person.images->size() : 0;
        SafePrint("NAME: \"", person.name, "\" JOB: ", person.job, " PROFILE PATH: ", person.profile_path, " IMAGES SIZE: ",imgSize);

        return {};
    }

    Tmdb::Api::TmdbResult GetEpisodeById(uint16_t id)
    {
        SafePrint(CXP_WHITE, "TEST [", CXP_RESET, CXP_BLUE, __func__, CXP_RESET, CXP_WHITE, "] EXECUTED BY: ", CXP_RESET, CXP_MAGENTA, id, CXP_RESET);

        Tmdb::Api::TmdbEpisodeDetail episode;
        Tmdb::Api::TmdbMediaOptions options = { true, true, true, Tmdb::Api::TmdbLanguage::es_MX };
        Tmdb::Api::TmdbResult result        = client->GetEpisodeById(CXP_TEST_TVSHOW_ID, CXP_TEST_SEASON_NUM, CXP_TEST_EPISODE_NUM, options, episode);

        if (result)
            return result;

        size_t stillsSize = (episode.stills) ? episode.stills->size() : 0;
        size_t vidSize    = (episode.videos) ? episode.videos->size() : 0;
        size_t guestSize  = (episode.credits && episode.credits->guest_stars) ? episode.credits->guest_stars->size() : 0;
        SafePrint("NAME: \"", episode.name, "\" RUNTIME: ", episode.runtime, " GUESTS: ", guestSize, " STILLS: ", stillsSize, " VIDEOS: ", vidSize);

        return {};
    }

    Tmdb::Api::TmdbResult GetSeasonById(uint16_t id)
    {
        SafePrint(CXP_WHITE, "TEST [", CXP_RESET, CXP_BLUE, __func__, CXP_RESET, CXP_WHITE, "] EXECUTED BY: ", CXP_RESET, CXP_MAGENTA, id, CXP_RESET);

        Tmdb::Api::TmdbSeasonDetail season;
        Tmdb::Api::TmdbMediaOptions options = { true, true, true, Tmdb::Api::TmdbLanguage::es_MX };
        Tmdb::Api::TmdbResult result        = client->GetSeasonById(CXP_TEST_TVSHOW_ID, CXP_TEST_SEASON_NUM, options, season);

        if (result)
            return result;

        size_t posterSize = (season.posters) ? season.posters->size() : 0;
        size_t vidSize    = (season.videos)  ? season.videos->size()  : 0;
        SafePrint("NAME: \"", season.name, "\" EPISODES: ", season.episodes.size(), " TRAILER: ", season.trailer, " POSTERS: ", posterSize, " VIDEOS: ", vidSize);

        return {};
    }

    Tmdb::Api::TmdbResult GetTvShowById(uint16_t id)
    {
        SafePrint(CXP_WHITE, "TEST [", CXP_RESET, CXP_BLUE, __func__, CXP_RESET, CXP_WHITE, "] EXECUTED BY: ", CXP_RESET, CXP_MAGENTA, id, CXP_RESET);

        Tmdb::Api::TmdbTvShowDetail tvShow;
        Tmdb::Api::TmdbTvShowOptions options;
        options.credits       = true;
        options.images        = true;
        options.videos        = true;
        options.seasonsDetail = true;
        options.language      = Tmdb::Api::TmdbLanguage::es_MX;

        Tmdb::Api::TmdbResult result = client->GetTvShowById(CXP_TEST_TVSHOW_ID, options, tvShow);

        if (result)
            return result;

        size_t totalEpisodes = 0;
        for (const auto& s : tvShow.seasons)
            totalEpisodes += s.episodes.size();

        size_t vidSize = (tvShow.videos) ? tvShow.videos->size() : 0;
        SafePrint("NAME: \"", tvShow.name, "\" ALTERNATIVE NAME: ", tvShow.alternative_name,
                  " SEASONS: ", tvShow.seasons.size(), " EPISODES: ", totalEpisodes,
                  " TRAILER: ", tvShow.trailer, " VIDEOS: ", vidSize);

        return {};
    }

    Tmdb::Api::TmdbResult GetMovieById(uint16_t id)
    {
        SafePrint(CXP_WHITE, "TEST [", CXP_RESET, CXP_BLUE, __func__, CXP_RESET, CXP_WHITE, "] EXECUTED BY: ", CXP_RESET, CXP_MAGENTA, id, CXP_RESET);

        Tmdb::Api::TmdbMovieDetail movie;
        Tmdb::Api::TmdbMediaOptions options = { true,true,true,Tmdb::Api::TmdbLanguage::es_MX };
        Tmdb::Api::TmdbResult result        = client->GetMovieById(CXP_TEST_MOVIE_ID, options, movie);

        if (result)
            return result;

        size_t vidSize = (movie.videos) ? movie.videos->size() : 0;
        SafePrint("NAME: \"", movie.name, "\" ALTERNATIVE NAME: ", movie.alternative_name, " DATE: ", movie.date, " MEDIA TYPE: ", movie.media_type, " TRAILER: ", movie.trailer, " VIDEOS SIZE: ", vidSize);

        return {};
    }

    Tmdb::Api::TmdbResult GetTvShowAggregateCredits(uint16_t id)
    {
        SafePrint(CXP_WHITE, "TEST [", CXP_RESET, CXP_BLUE, __func__, CXP_RESET, CXP_WHITE, "] EXECUTED BY: ", CXP_RESET, CXP_MAGENTA, id, CXP_RESET);

        Tmdb::Api::TmdbAggregateCredits credits;
        Tmdb::Api::TmdbResult result = client->GetTvShowAggregateCredits(CXP_TEST_TVSHOW_ID, credits, Tmdb::Api::TmdbLanguage::es_MX);

        if (result)
            return result;

        std::string topCast = !credits.cast.empty() ? credits.cast[0].name : "";
        std::string topRole = (!credits.cast.empty() && !credits.cast[0].roles.empty()) ? credits.cast[0].roles[0].name : "";
        SafePrint("TV SHOW AGGREGATE -> CAST: ", credits.cast.size(), " CREW: ", credits.crew.size(),
                  " TOP ACTOR: \"", topCast, "\" ROLE: \"", topRole, "\"");

        return {};
    }

    Tmdb::Api::TmdbResult GetSeasonAggregateCredits(uint16_t id)
    {
        SafePrint(CXP_WHITE, "TEST [", CXP_RESET, CXP_BLUE, __func__, CXP_RESET, CXP_WHITE, "] EXECUTED BY: ", CXP_RESET, CXP_MAGENTA, id, CXP_RESET);

        Tmdb::Api::TmdbAggregateCredits credits;
        Tmdb::Api::TmdbResult result = client->GetSeasonAggregateCredits(CXP_TEST_TVSHOW_ID, CXP_TEST_SEASON_NUM, credits, Tmdb::Api::TmdbLanguage::es_MX);

        if (result)
            return result;

        std::string topCrew = !credits.crew.empty() ? credits.crew[0].name : "";
        std::string topDept = (!credits.crew.empty() && credits.crew[0].department) ? *credits.crew[0].department : "";
        SafePrint("SEASON AGGREGATE -> CAST: ", credits.cast.size(), " CREW: ", credits.crew.size(),
                  " TOP CREW: \"", topCrew, "\" DEPT: \"", topDept, "\"");

        return {};
    }

    void MultiThreadTest(std::vector<std::pair<std::string, TestFunc>> &menu)
    {
        isMultiThread = true;
        std::atomic<uint32_t> passed{ 0 };
        std::atomic<uint32_t> failed{ 0 };
        std::vector<std::thread> workers;
        uint16_t numThreads       = 6;
        const size_t firstTestIdx = 3;
        const size_t totalTests   = menu.size() - firstTestIdx;

        SafePrint(CXP_WHITE, "TEST [", CXP_RESET, CXP_BLUE, __func__, CXP_RESET, CXP_WHITE, "]", CXP_RESET);

        workers.reserve(numThreads);
        for (uint16_t tid = 0; tid < numThreads; ++tid)
        {
            workers.emplace_back([&, tid]() {
                try
                {
                    for (size_t i = 0; i < totalTests; ++i)
                    {
                        size_t menuIdx = firstTestIdx + ((i + tid) % totalTests);
                        if (menu[menuIdx].second == &TmdbApiTest::ReloadTmdbConfiguration)
                            continue;

                        Tmdb::Api::TmdbResult res = (this->*menu[menuIdx].second)(tid);
                        PrintResult(res);

                        if (res) failed.fetch_add(1, std::memory_order_relaxed);
                        else     passed.fetch_add(1, std::memory_order_relaxed);
                    }
                }
                catch (std::exception& e) { 
                    SafePrint(CXP_RED, "EXCEPTION CAUGHT: ", CXP_RESET, CXP_WHITE, e.what(), CXP_RESET);
                    failed.fetch_add(1, std::memory_order_relaxed);
                }
                catch (...) {
                    SafePrint(CXP_RED, "UNKNOWN EXCEPTION CAUGHT", CXP_RESET);
                    failed.fetch_add(1, std::memory_order_relaxed);
                }
            });
        }

        for (auto& w : workers)
            w.join();

        isMultiThread = false;
        SafePrint(CXP_WHITE, "SUMMARY -> PASSED: ", CXP_GREEN, passed.load(), CXP_RESET,
                  CXP_WHITE, " FAILED: ", CXP_RED, failed.load(), CXP_RESET);
    }

    void Execute(int option)
    {
        Tmdb::Api::TmdbResult result;
        std::vector<std::pair<std::string,TestFunc>> menu
        {
            {"Exit tests"             , nullptr                              },
            {"Execute all test (MT)"  , nullptr                              },
            {"Execute all test (ST)"  , nullptr                              },
            {"Get configuration"      , &TmdbApiTest::GetTmdbConfig          },
            {"Reload configuration"   , &TmdbApiTest::ReloadTmdbConfiguration},
            {"Get image"              , &TmdbApiTest::GetImageFromPath       },
            {"Get image to file"      , &TmdbApiTest::GetImageFromPathToFile },
            {"Find by external id"    , &TmdbApiTest::FindExternalId         },
            {"Search person"          , &TmdbApiTest::SearchPerson           },
            {"Search movie"           , &TmdbApiTest::SearchMovie            },
            {"Search tv show"         , &TmdbApiTest::SearchTvShow           },
            {"Get person by id"       , &TmdbApiTest::GetPersonById          },
            {"Get Episode by id"      , &TmdbApiTest::GetEpisodeById         },
            {"Get Season  by id"      , &TmdbApiTest::GetSeasonById          },
            {"Get TV Show by id"      , &TmdbApiTest::GetTvShowById          },
            {"Get Movie by id"        , &TmdbApiTest::GetMovieById           },
            {"Get TV Show agg credits", &TmdbApiTest::GetTvShowAggregateCredits},
            {"Get Season  agg credits", &TmdbApiTest::GetSeasonAggregateCredits}
        };
            
        while (true)
        {
            for (size_t index = 0; index < menu.size(); index++)
                 std::cout << CXP_WHITE << index << ".-" << menu[index].first << CXP_RESET << "\n";

            if (option < 0)
            {
                std::cout << CXP_BLUE << "\nPlease select a test to execute: " << CXP_RESET;
                if (!(std::cin >> option) || option < 0 || static_cast<size_t>(option) >= menu.size())
                {
                    std::cout << CXP_RED << "Invalid option. Please select a valid option to continue\n" << CXP_RESET;
                    std::cin.clear();
                    std::cin.ignore((std::numeric_limits<std::streamsize>::max)(), '\n');
                    option = -1;

                    std::cout << CXP_YELLOW << "Press any key to try again...\n" << CXP_RESET;
                    std::cin.get();
                    ClearScreen();
                    continue;
                }
            }

            if (!option)            // Exit
                break;
            else if (option == 1)   // All test mutli  thread
                this->MultiThreadTest(menu);
            else if (option == 2) { // All test single thread
                for (size_t index = 3; index < menu.size(); index++) {
                     result = (this->*menu[index].second)(0);
                     PrintResult(result);
                }
            }
            else {                  // Individual Tests
                result = (this->*menu[option].second)(0);
                PrintResult(result);
            }
            
            std::cout << CXP_YELLOW << "\nPress any key to continue...\n" << CXP_RESET;
            std::cin.ignore((std::numeric_limits<std::streamsize>::max)(), '\n');
            std::cin.get();
            ClearScreen();
            option = -1;
        }
    }
};
//---------------------------------------------------------------------------------------------------------------------

int main(int argc, char* argv[])
{
    EnableAnsiColors();
    ConfigureUnicodeConsole();

    if (argc < 2) {
        std::cout << "Usage: " << argv[0] << " <bearer_key> [test_option]\n";
        return 1;
    }

    try
    {
        std::string_view bearerKey = argv[1];
        int option = (argc >= 3) ? std::atoi(argv[2]) : -1;
        TmdbApiTest tests(bearerKey);

        tests.Execute(option);
    }
    catch (const std::exception& e) {
        std::cout << "Exception: " << e.what() << std::endl;
    }

    return 0;
}
//---------------------------------------------------------------------------------------------------------------------