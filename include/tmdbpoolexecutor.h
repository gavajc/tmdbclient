#ifndef TMDB_POOL_EXECUTOR_H
#define TMDB_POOL_EXECUTOR_H
//---------------------------------------------------------------------------------------------------------------------

#include <memory>
#include <cstdint>
#include <string_view>

#include "tmdbmap.h"
#include "tmdbexport.h"
#include "tmdbdefs.hpp"
//---------------------------------------------------------------------------------------------------------------------

namespace Tmdb::Api
{
	class TMDB_API TmdbPoolExecutor
	{
	private:

		class TmdbPoolExecutorImpl;
		std::unique_ptr<TmdbPoolExecutorImpl> pimpl;

	public:
		
		using OptionsType = TmdbPoolOptions;

		TmdbPoolExecutor(TmdbPoolExecutor&&) noexcept;
		TmdbPoolExecutor& operator=(TmdbPoolExecutor&&) noexcept;

		TmdbPoolExecutor(const TmdbPoolExecutor&) = delete;
		TmdbPoolExecutor& operator=(const TmdbPoolExecutor&) = delete;

		~TmdbPoolExecutor();
		TmdbPoolExecutor(std::string_view bearerKey, TmdbPoolOptions poolOptions, TmdbOptions &&options);

		TmdbConfiguration GetTmdbConfig();
        TmdbResult ReloadTmdbConfiguration();
        TmdbResult GetImageFromPath(std::string_view tmdbImagePath, TmdbImgProfile profile, TmdbRawImage &imgData);
        TmdbResult GetImageFromPathToFile(std::string_view tmdbImagePath, TmdbImgProfile profile, const std::string &destinationFile);
		TmdbResult SearchPerson(std::string_view name, const TmdbSearchOptions options, std::vector<TmdbPersonResult> &persons);
		TmdbResult SearchMovie (std::string_view name, const TmdbSearchOptions options, std::vector<TmdbMovieResult>  &movies);
		TmdbResult SearchTvShow(std::string_view name, const TmdbSearchOptions options, std::vector<TmdbTvShowResult> &tvShows);
		TmdbResult FindExternalId(std::string_view externalId, TmdbSource source, TmdbLanguage language, TmdbFindResult& findData);
		TmdbResult GetPersonById(uint64_t tmdbId, TmdbPersonOptions options, TmdbPersonDetail &person);
		TmdbResult GetEpisodeById(uint64_t tvShowId, uint32_t seasonNumber, uint32_t episodeNumber, TmdbMediaOptions options, TmdbEpisodeDetail &episode);
		TmdbResult GetSeasonById(uint64_t tvShowId, uint32_t seasonNumber, TmdbMediaOptions options, TmdbSeasonDetail &season);
		TmdbResult GetTvShowById(uint64_t tmdbId, TmdbTvShowOptions options, TmdbTvShowDetail &tvShow);
		TmdbResult GetMovieById(uint64_t tmdbId, TmdbMediaOptions options, TmdbMovieDetail &movie);
		TmdbResult GetTvShowAggregateCredits(uint64_t tvShowId, TmdbLanguage language, TmdbAggregateCredits& credits);
		TmdbResult GetSeasonAggregateCredits(uint64_t tvShowId, uint32_t seasonNumber, TmdbLanguage language, TmdbAggregateCredits& credits);
	};
}
//---------------------------------------------------------------------------------------------------------------------
#endif