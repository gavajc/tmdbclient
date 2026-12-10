#ifndef TMDB_MAP_INVOKE_H
#define TMDB_MAP_INVOKE_H
//---------------------------------------------------------------------------------------------------------------------

#include <cstdint>
#include <boost/json.hpp>

#include "tmdbmap.h"
//---------------------------------------------------------------------------------------------------------------------

namespace Tmdb::Api
{
    struct TmdbSearch
    {
        uint16_t page;              ///< The current page in search result.
        uint16_t totalPages;        ///< Total pages in search.
        boost::json::value results; ///< The array of results in the search.
    };

    TmdbSearch            tag_invoke(boost::json::value_to_tag<TmdbSearch>            ,boost::json::value const& jv);
    TmdbImagesConfig      tag_invoke(boost::json::value_to_tag<TmdbImagesConfig>      ,boost::json::value const& jv);
    TmdbConfiguration     tag_invoke(boost::json::value_to_tag<TmdbConfiguration>     ,boost::json::value const& jv);
    TmdbImageMetadata     tag_invoke(boost::json::value_to_tag<TmdbImageMetadata>     ,boost::json::value const& jv);
    TmdbVideoMetadata     tag_invoke(boost::json::value_to_tag<TmdbVideoMetadata>     ,boost::json::value const& jv);
    TmdbImages            tag_invoke(boost::json::value_to_tag<TmdbImages>            ,boost::json::value const& jv);
    TmdbProdCompanies     tag_invoke(boost::json::value_to_tag<TmdbProdCompanies>     ,boost::json::value const& jv);
    TmdbGenre             tag_invoke(boost::json::value_to_tag<TmdbGenre>             ,boost::json::value const& jv);
    TmdbProduction        tag_invoke(boost::json::value_to_tag<TmdbProduction>        ,boost::json::value const& jv);
    TmdbProductionCredit  tag_invoke(boost::json::value_to_tag<TmdbProductionCredit>  ,boost::json::value const& jv);
    TmdbProductionCredits tag_invoke(boost::json::value_to_tag<TmdbProductionCredits> ,boost::json::value const& jv);
    TmdbPerson            tag_invoke(boost::json::value_to_tag<TmdbPerson>            ,boost::json::value const& jv);
    TmdbPersonCredits     tag_invoke(boost::json::value_to_tag<TmdbPersonCredits>     ,boost::json::value const& jv);
    TmdbEpisode           tag_invoke(boost::json::value_to_tag<TmdbEpisode>           ,boost::json::value const& jv);
    TmdbSeason            tag_invoke(boost::json::value_to_tag<TmdbSeason>            ,boost::json::value const& jv);
    TmdbPersonResult      tag_invoke(boost::json::value_to_tag<TmdbPersonResult>      ,boost::json::value const& jv);
    TmdbMovieResult       tag_invoke(boost::json::value_to_tag<TmdbMovieResult>       ,boost::json::value const& jv);
    TmdbTvShowResult      tag_invoke(boost::json::value_to_tag<TmdbTvShowResult>      ,boost::json::value const& jv);
    TmdbSeasonResult      tag_invoke(boost::json::value_to_tag<TmdbSeasonResult>      ,boost::json::value const& jv);
    TmdbEpisodeResult     tag_invoke(boost::json::value_to_tag<TmdbEpisodeResult>     ,boost::json::value const& jv);
    TmdbFindResult        tag_invoke(boost::json::value_to_tag<TmdbFindResult>        ,boost::json::value const& jv);
    TmdbPersonDetail      tag_invoke(boost::json::value_to_tag<TmdbPersonDetail>      ,boost::json::value const& jv);
    TmdbEpisodeDetail     tag_invoke(boost::json::value_to_tag<TmdbEpisodeDetail>     ,boost::json::value const& jv);
    TmdbSeasonDetail      tag_invoke(boost::json::value_to_tag<TmdbSeasonDetail>      ,boost::json::value const& jv);
    TmdbTvShowDetail      tag_invoke(boost::json::value_to_tag<TmdbTvShowDetail>      ,boost::json::value const& jv);
    TmdbMovieDetail       tag_invoke(boost::json::value_to_tag<TmdbMovieDetail>       ,boost::json::value const& jv);
    TmdbAggregateRole     tag_invoke(boost::json::value_to_tag<TmdbAggregateRole>     ,boost::json::value const& jv);
    TmdbAggregatePerson   tag_invoke(boost::json::value_to_tag<TmdbAggregatePerson>   ,boost::json::value const& jv);
    TmdbAggregateCredits  tag_invoke(boost::json::value_to_tag<TmdbAggregateCredits>  ,boost::json::value const& jv);
}
//---------------------------------------------------------------------------------------------------------------------
#endif
