#ifndef TMDB_RESPONSE_HPP
#define TMDB_RESPONSE_HPP
//---------------------------------------------------------------------------------------------------------------------

#include <vector>
#include <cstddef>
#include <charconv>
#include <optional>
#include <filesystem>
#include <type_traits>
#include <unordered_set>
#include <boost/beast/http.hpp>
#include <boost/beast/core.hpp>
#include <boost/beast/http/vector_body.hpp>

#include "tmdbdefs.hpp"
#include "jsonutils.hpp"
#include "ansistrutils.hpp"
#include "tmdbmapinvoke.h"
//---------------------------------------------------------------------------------------------------------------------

namespace Tmdb::Api
{
	namespace beast = boost::beast;
	namespace http = beast::http;
	namespace json = boost::json;

	class TmdbResponse
	{
	private:

		static constexpr std::string_view CXP_TMDB_SAVE_VIDEOS = "_save_videos";
		static constexpr std::string_view CXP_TMDB_REQ_LANG    = "_requested_language";

		template<class Body, class Fields>
		static std::optional<std::chrono::milliseconds> ExtractRetryAfter(http::response<Body, Fields> const& response)
		{
			auto resultCode = response.result();

			// Check if is a rate limit error (429) or service unavailable (503)
			if (resultCode == http::status::too_many_requests || resultCode == http::status::service_unavailable)
			{
				auto it = response.find(http::field::retry_after);

				// Header found
				if (it != response.end())
				{
					uint32_t ws = 0;
					auto value = it->value();
					const char* last = value.data() + value.size();
					auto [ptr, ec] = std::from_chars(value.data(), last, ws);

					// If the Retry-After header is a number, the conversion succeeds.
					if (ec == std::errc{} && ptr == last)
						return std::chrono::milliseconds(std::chrono::seconds(ws == 0 ? 1 : ws));

					// If the header is not a number, it must be formatted as a date.
					auto tp = StrUtils::CAnsiStr::StringDateToTimePoint(value, "%a, %d %b %Y %H:%M:%S GMT", StrUtils::EDateParseMode::UTC_DATE);
					if (tp != std::chrono::system_clock::time_point{}) {
						auto wait = std::chrono::ceil<std::chrono::milliseconds>(tp - std::chrono::system_clock::now());
						return wait.count() > 0 ? wait : std::chrono::milliseconds(0);
					}
				}
			}

			return std::nullopt;
		}

		static void AppendTmdbJsonDetail(const json::value& parsedJson, std::string& msg)
		{
			if (parsedJson.is_object())
			{
				const auto& obj = parsedJson.as_object();
				if (const auto* statusMsg = obj.if_contains("status_message"); statusMsg && statusMsg->is_string())
				{
					msg += " TMDB detail";
					if (const auto* statusCode = obj.if_contains("status_code"); statusCode && statusCode->is_int64())
						msg += " [" + std::to_string(statusCode->as_int64()) + "]";
					msg += ": " + std::string(statusMsg->as_string());
					return;
				}
			}

			msg += " (response JSON does not contain TMDB error details).";
		}

		template<class Body, class Fields>
		static std::string BuildHttpErrorMessage(http::response<Body, Fields> const& response, std::string_view contextName)
		{
			std::string msg = "HTTP " + std::to_string(response.result_int()) + " " +
				std::string(response.reason()) + " in TMDB " + std::string(contextName) + " response.";

			std::string_view rawBody;
			if constexpr (std::is_same_v<Body, http::string_body>)
				rawBody = response.body();
			else if constexpr (std::is_same_v<Body, http::vector_body<std::byte>>)
				rawBody = std::string_view(reinterpret_cast<const char*>(response.body().data()), response.body().size());

			if (!rawBody.empty())
			{
				json::value parsedJson;
				ExecErr::SEECode parseErr = JsonUtils::ParseUtils::ParseFromMemory(parsedJson, rawBody);
				if (parseErr)
					msg += " Unable to parse error detail: " + parseErr.message;
				else
					AppendTmdbJsonDetail(parsedJson, msg);
			}

			return msg;
		}

		template <typename T, typename PreMapFn = std::nullptr_t>
		static TmdbResult HandleJsonResponse(http::response_parser<http::string_body>& parser, T& outData,
			std::string_view contextName, PreMapFn preMap = nullptr)
		{
			auto& response = parser.get();

			if (response.result() != http::status::ok)
				return { EXECERR_EECODE(true, response.result_int(), TmdbErrorFamily::HttpCode(),
										BuildHttpErrorMessage(response, contextName)), ExtractRetryAfter(response) };

			json::value jsonResponse;
			ExecErr::SEECode parseErr = JsonUtils::ParseUtils::ParseFromMemory(jsonResponse, response.body());
			if (parseErr)
				return { EXECERR_EECODE(true, parseErr.code, parseErr.name,
										"JSON Parse failed in " + std::string(contextName) + ": " + parseErr.message) };

			if constexpr (!std::is_same_v<PreMapFn, std::nullptr_t>)
			{
				if (jsonResponse.is_object())
					preMap(jsonResponse.as_object());
			}

			auto result = json::try_value_to<T>(jsonResponse);
			if (!result)
				return { EXECERR_EECODE(true, result.error().value(), result.error().category().name(),
										"JSON Mapping failed in " + std::string(contextName) + ": " + result.error().message()) };

			outData = std::move(*result);

			return {};
		}

		template <typename TDetail>
		static TmdbResult HandleMediaResponse(http::response_parser<http::string_body>& parser,
			TmdbMediaOptions options, TDetail& detail, std::string_view contextName)
		{
			return HandleJsonResponse(parser, detail, contextName, [&options](json::object& obj) {
				std::string_view fullLang = TmdbUtils::GetIETFLanguage(options.language);

				// Inject save videos and requested language keys to save videos array and localized trailer.
				obj[CXP_TMDB_SAVE_VIDEOS] = options.videos;
				if (fullLang.size() >= 2)
					obj[CXP_TMDB_REQ_LANG] = fullLang;
				});
		}

	public:

		static TmdbResult HandleConfigResponse(http::response_parser<http::string_body>& parser, TmdbConfiguration& config) {
			return HandleJsonResponse(parser, config, "Configuration");
		}

		static TmdbResult HandleImageResponse(http::response_parser<http::vector_body<std::byte>>& parser, TmdbRawImage& imgData)
		{
			auto& response = parser.get();

			if (response.result() != http::status::ok)
				return { EXECERR_EECODE(true, response.result_int(), TmdbErrorFamily::HttpCode(),
										BuildHttpErrorMessage(response, "Image")), ExtractRetryAfter(response) };

			auto it = response.find(http::field::content_type);
			if (it == response.end() || !it->value().starts_with("image/"))
			{
				std::string gotType = (it != response.end()) ? std::string(it->value()) : "missing";
				return { EXECERR_EECODE(true, -1, TmdbErrorFamily::HttpResponse(),
										"Invalid image data in HTTP response (Content-Type: " + gotType + ").") };
			}

			auto contentType = it->value();

			if (contentType == "image/jpeg" || contentType == "image/jpg")
				imgData.format = TmdbImgFormat::jpeg;
			else if (contentType == "image/png")
				imgData.format = TmdbImgFormat::png;
			else if (contentType == "image/svg+xml")
				imgData.format = TmdbImgFormat::svg;
			else
				imgData.format = TmdbImgFormat::unknown;

			imgData.image = std::move(response.body());

			return {};
		}

		static TmdbResult HandleFileImageResponse(http::response_parser<http::file_body>& parser, const std::string& destinationFile)
		{
			auto& response = parser.get();

			// First, close the output file to handle reads/removals in the event of an error.
			response.body().close();
			if (response.result() != http::status::ok)
			{
				std::string errMsg = BuildHttpErrorMessage(response, "Image");

				json::value parsedJson;
				ExecErr::SEECode parseErr = JsonUtils::ParseUtils::ParseFromFile(destinationFile, parsedJson);
				if (parseErr)
					errMsg += " Unable to read/parse error detail from file: " + parseErr.message;
				else
					AppendTmdbJsonDetail(parsedJson, errMsg);

				std::error_code remove_ec;
				std::filesystem::remove(destinationFile, remove_ec);

				return { EXECERR_EECODE(true, response.result_int(), TmdbErrorFamily::HttpCode(), std::move(errMsg)), ExtractRetryAfter(response) };
			}

			return {};
		}

		template <typename T>
		static TmdbResult HandleSearchResponse(http::response_parser<http::string_body>& parser, uint16_t& totalPages, std::unordered_set<uint64_t>& ids, std::vector<T>& searchData)
		{
			TmdbSearch brSearch;
			TmdbResult jsonResult = HandleJsonResponse(parser, brSearch, "Search");

			if (jsonResult)
				return jsonResult;

			auto const& searchResults = brSearch.results.get_array();
			std::string pageStr = std::to_string(brSearch.page);
			uint64_t entityId = 0;

			for (const auto& result : searchResults)
			{
				if (result.is_object()) {
					auto resMapped = boost::json::try_value_to<T>(result);
					if (!resMapped)
						return { EXECERR_EECODE(true, resMapped.error().value(), resMapped.error().category().name(),
												"JSON Mapping failed Search Result in page: " + pageStr + " with error: " + resMapped.error().message()) };

					entityId = resMapped.value().info.id;
					// Only insert unique ids. Remember TMDB sometimes duplicate records.
					if (ids.insert(entityId).second)
						searchData.push_back(std::move(resMapped.value()));
				}
			}

			totalPages = brSearch.totalPages;

			return {};
		}

		static TmdbResult HandleFindResponse(http::response_parser<http::string_body>& parser, TmdbFindResult& findData) {
			return HandleJsonResponse(parser, findData, "Find");
		}

		static TmdbResult HandlePersonResponse(http::response_parser<http::string_body>& parser, TmdbPersonDetail& person) {
			return HandleJsonResponse(parser, person, "Person Detail");
		}

		static TmdbResult HandleEpisodeResponse(http::response_parser<http::string_body>& parser, TmdbMediaOptions options, TmdbEpisodeDetail& episode) {
			return HandleMediaResponse(parser, options, episode, "Episode Detail");
		}

		static TmdbResult HandleSeasonResponse(http::response_parser<http::string_body>& parser, TmdbMediaOptions options, TmdbSeasonDetail& season) {
			return HandleMediaResponse(parser, options, season, "Season Detail");
		}

		static TmdbResult HandleTvShowResponse(http::response_parser<http::string_body>& parser, TmdbMediaOptions options, TmdbTvShowDetail& tvShow) {
			return HandleMediaResponse(parser, options, tvShow, "TvShow Detail");
		}

		static TmdbResult HandleMovieResponse(http::response_parser<http::string_body>& parser, TmdbMediaOptions options, TmdbMovieDetail& movie) {
			return HandleMediaResponse(parser, options, movie, "Movie Detail");
		}

		static TmdbResult HandleAggregateCreditsResponse(http::response_parser<http::string_body>& parser, TmdbAggregateCredits& credits) {
			return HandleJsonResponse(parser, credits, "Aggregate Credits");
		}
	};
}
//---------------------------------------------------------------------------------------------------------------------
#endif
