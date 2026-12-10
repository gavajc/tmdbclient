#ifndef TMDB_CLIENT_H
#define TMDB_CLIENT_H
//---------------------------------------------------------------------------------------------------------------------

#include <chrono>
#include <string>
#include <thread>
#include <vector>
#include <cstdint>
#include <utility>
#include <type_traits>
#include <string_view>

#include "tmdbmap.h"
#include "tmdbdefs.hpp"
#include "tmdbutils.hpp"
//---------------------------------------------------------------------------------------------------------------------

namespace Tmdb::Api
{
	template<typename TExecutor>
	class TmdbClient
	{
	private:

		TmdbRetryPolicy policy_;
		TExecutor executor;

		static TmdbOptions NormalizeOptions(TmdbOptions&& opts) noexcept
		{
			if (opts.retries.maxRetries == 0)
				opts.retries.maxRetries = 1;

			return std::move(opts);
		}

		template <typename ExecFn>
		TmdbResult ExecuteWithRetries(ExecFn&& execCall)
		{
			TmdbResult result;

			for (uint8_t counter = 0; counter < policy_.maxRetries; ++counter)
			{
				result = execCall();
				if (!result)
					break;

				std::chrono::milliseconds waitTime = TmdbUtils::IsRetryable(result, counter, policy_);
				if ((counter + 1) < policy_.maxRetries && waitTime != std::chrono::milliseconds(-1))
					std::this_thread::sleep_for(waitTime);
				else
					return result;
			}

			return result;
		}

		TmdbClient(std::string_view bearerKey, typename TExecutor::OptionsType&& executorOptions,
				   TmdbOptions&& options, int) : policy_(options.retries),
												 executor(bearerKey, std::move(executorOptions), std::move(options)) {
		}

	public:

		TmdbClient(TmdbClient&& other)            noexcept = default;
		TmdbClient& operator=(TmdbClient&& other) noexcept = default;

		TmdbClient(const TmdbClient&)            = delete;
		TmdbClient& operator=(const TmdbClient&) = delete;

		TmdbClient(std::string_view bearerKey,
				   typename TExecutor::OptionsType executorOptions = {},
				   TmdbOptions options = {}) : TmdbClient(bearerKey, std::move(executorOptions), NormalizeOptions(std::move(options)), 0) {
		}

		TmdbConfiguration GetTmdbConfig() {
			return executor.GetTmdbConfig();
		}

		TmdbResult ReloadTmdbConfiguration() {
			return ExecuteWithRetries([this]() { return executor.ReloadTmdbConfiguration(); });
		}

		TmdbResult GetImageFromPath(std::string_view tmdbImagePath, TmdbImgProfile profile, TmdbRawImage& imgData) {
			return ExecuteWithRetries([&]() { return executor.GetImageFromPath(tmdbImagePath, profile, imgData); });
		}

		TmdbResult GetImageFromPathToFile(std::string_view tmdbImagePath, TmdbImgProfile profile, const std::string& destinationFile) {
			return ExecuteWithRetries([&]() { return executor.GetImageFromPathToFile(tmdbImagePath, profile, destinationFile); });
		}

		TmdbResult SearchPerson(std::string_view name, TmdbSearchOptions options, std::vector<TmdbPersonResult>& persons) {
			return executor.SearchPerson(name, options, persons);
		}

		TmdbResult SearchMovie(std::string_view name, TmdbSearchOptions options, std::vector<TmdbMovieResult>& movies) {
			return executor.SearchMovie(name, options, movies);
		}

		TmdbResult SearchTvShow(std::string_view name, TmdbSearchOptions options, std::vector<TmdbTvShowResult>& tvShows) {
			return executor.SearchTvShow(name, options, tvShows);
		}

		TmdbResult FindExternalId(std::string_view externalId, TmdbSource source, TmdbFindResult& findData, TmdbLanguage language = TmdbLanguage::none) {
			return ExecuteWithRetries([&]() { return executor.FindExternalId(externalId, source, language, findData); });
		}

		TmdbResult GetPersonById(uint64_t tmdbId, TmdbPersonOptions options, TmdbPersonDetail& person) {
			return ExecuteWithRetries([&]() { return executor.GetPersonById(tmdbId, options, person); });
		}

		TmdbResult GetMovieById(uint64_t tmdbId, TmdbMediaOptions options, TmdbMovieDetail& movie) {
			return ExecuteWithRetries([&]() { return executor.GetMovieById(tmdbId, options, movie); });
		}

		TmdbResult GetEpisodeById(uint64_t tvShowId, uint32_t seasonNumber, uint32_t episodeNumber, TmdbMediaOptions options, TmdbEpisodeDetail& episode) {
			return ExecuteWithRetries([&]() { return executor.GetEpisodeById(tvShowId, seasonNumber, episodeNumber, options, episode); });
		}

		TmdbResult GetSeasonById(uint64_t tvShowId, uint32_t seasonNumber, TmdbMediaOptions options, TmdbSeasonDetail& season) {
			return ExecuteWithRetries([&]() { return executor.GetSeasonById(tvShowId, seasonNumber, options, season); });
		}

		TmdbResult GetTvShowById(uint64_t tmdbId, TmdbTvShowOptions options, TmdbTvShowDetail& tvShow) {
			return executor.GetTvShowById(tmdbId, options, tvShow);
		}

		TmdbResult GetTvShowAggregateCredits(uint64_t tvShowId, TmdbAggregateCredits& credits, TmdbLanguage language = TmdbLanguage::none) {
			return ExecuteWithRetries([&]() { return executor.GetTvShowAggregateCredits(tvShowId, language, credits); });
		}

		TmdbResult GetSeasonAggregateCredits(uint64_t tvShowId, uint32_t seasonNumber, TmdbAggregateCredits& credits, TmdbLanguage language = TmdbLanguage::none) {
			return ExecuteWithRetries([&]() { return executor.GetSeasonAggregateCredits(tvShowId, seasonNumber, language, credits); });
		}
	};
}
//---------------------------------------------------------------------------------------------------------------------
#endif
