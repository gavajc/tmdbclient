#ifndef JSONUTILS_HPP
#define JSONUTILS_HPP
//---------------------------------------------------------------------------------------

#include <cerrno>
#include <string>
#include <cstdint>
#include <sstream>
#include <fstream>
#include <functional>
#include <string_view>

#ifdef HUTILS_JSON_HEADER_ONLY
    #if defined(_MSC_VER) && !defined(BOOST_JSON_NO_LIB)
        #define BOOST_JSON_NO_LIB
    #endif
    #include <boost/json/src.hpp>
#else
    #include <boost/json.hpp>
#endif

#include "exerrdef.hpp"
//---------------------------------------------------------------------------------------

namespace JsonUtils
{
    /**
     * @class ParseUtils
     * @brief Class with static methods that have utils when working with JSON data.
     *
    */
    class ParseUtils
    {
    private:

        /**
         * @class NullParser
         * @brief Private class used for validate object contains a valid JSON. Discards all the data.
         *
        */
        class NullParser
        {
            struct Handler
            {
                constexpr static std::size_t max_object_size = std::size_t(-1);
                constexpr static std::size_t max_array_size  = std::size_t(-1);
                constexpr static std::size_t max_key_size    = std::size_t(-1);
                constexpr static std::size_t max_string_size = std::size_t(-1);

                bool on_document_begin(boost::system::error_code&)                             { return true; }
                bool on_document_end(boost::system::error_code&)                               { return true; }
                bool on_object_begin(boost::system::error_code&)                               { return true; }
                bool on_object_end(std::size_t, boost::system::error_code&)                    { return true; }
                bool on_array_begin(boost::system::error_code&)                                { return true; }
                bool on_array_end(std::size_t, boost::system::error_code&)                     { return true; }
                bool on_key_part(std::string_view, std::size_t, boost::system::error_code&)    { return true; }
                bool on_key(std::string_view, std::size_t, boost::system::error_code&)         { return true; }
                bool on_string_part(std::string_view, std::size_t, boost::system::error_code&) { return true; }
                bool on_string(std::string_view, std::size_t, boost::system::error_code&)      { return true; }
                bool on_number_part(std::string_view, boost::system::error_code&)              { return true; }
                bool on_int64(std::int64_t, std::string_view, boost::system::error_code&)      { return true; }
                bool on_uint64(std::uint64_t, std::string_view, boost::system::error_code&)    { return true; }
                bool on_double(double, std::string_view, boost::system::error_code&)           { return true; }
                bool on_bool(bool, boost::system::error_code&)                                 { return true; }
                bool on_null(boost::system::error_code&)                                       { return true; }
                bool on_comment_part(std::string_view, boost::system::error_code&)             { return true; }
                bool on_comment(std::string_view, boost::system::error_code&)                  { return true; }
            };

            boost::json::basic_parser<Handler> p_;

        public:

            NullParser() : p_(boost::json::parse_options()) {}
            ~NullParser() {}

            std::size_t write(char const* data, std::size_t size, boost::system::error_code& ec)
            {
                auto const n = p_.write_some(false, data, size, ec);

                if (!ec && n < size)
                    ec = boost::json::error::extra_data;
                else if (!ec && !p_.done())
                    ec = boost::json::error::incomplete;

                return n;
            }
        };

    public:

        /** @brief Method to parse JSON from memory block.
         *
         * @param  parsedJson  [OUT] Is the JSON parsed data that contains th JSON tree.
         * @param  jsonData    The jsonData as string to parse.
         * @param  options     The JSON options to use when parse(allow comments, invalid UTF-8, ...).
         * @return Execution error code. True if error and the error message & code set or false if ok.
        */
        static ExecErr::SEECode ParseFromMemory(boost::json::value &parsedJson, std::string_view jsonData, boost::json::parse_options options = {})
        {
            try
            {
                boost::system::error_code ec;

                parsedJson = boost::json::value();                          // Clear json value before start.
                parsedJson = boost::json::parse(jsonData, ec, {}, options); // Can throw bad alloc exeption.
                if (ec)
                    return EXECERR_EECODE(true, ec.value(), ec.category().name(), ec.message());

                return {};
            }
            catch (std::bad_alloc &) { return EXECERR_EECODE(true, ENOMEM, ExecErr::ErrorFamily::StdLib(), "Exception throws: Bad alloc"); }
        }

        /** @brief Method to parse JSON from file. It's parsed in chunks of 4096 max
         *
         * @param  filePath      The complete path of the json file to parse.
         * @param  parsedJson    [OUT] Is the JSON parsed data that contains th JSON tree.
         * @param  options       The JSON options to use when parse(allow comments, invalid UTF-8, ...).
         * @param allowExtraData If true and there is extra data in the JSON file, it is ignored so only parse the JSON part. If false and have extra data, an error is returned.
         * @return Execution error code. True if error and the error message & code set or false if ok.
        */
        static ExecErr::SEECode ParseFromFile(std::string_view filePath, boost::json::value &parsedJson, bool allowExtraData = false, boost::json::parse_options options = {})
        {
            try
            {
                boost::system::error_code ec;
                std::vector<char> buffer(4096);
                std::string fName{ filePath };
                std::ifstream file(fName, std::ios::binary);
                boost::json::stream_parser parser({}, options);
                std::function<size_t(boost::json::stream_parser*, const char*, size_t, boost::system::error_code&)> writer;

                if (allowExtraData)
                    writer = static_cast<size_t(boost::json::stream_parser::*)(const char*, size_t, boost::system::error_code&)>(&boost::json::stream_parser::write_some);
                else
                    writer = static_cast<size_t(boost::json::stream_parser::*)(const char*, size_t, boost::system::error_code&)>(&boost::json::stream_parser::write);

                // Clear json value before start.
                parsedJson = boost::json::value();

                // Check if the file was opened
                if (!file.is_open())
                    return EXECERR_EECODE(true, errno, ExecErr::ErrorFamily::StdLib(), "Unable to open file: " + fName);

                // Read in chunks the file
                while (file.read(buffer.data(), buffer.size()) || file.gcount() > 0)
                {
                    std::streamsize bytes_read = file.gcount();

                    // Pass the chunk to the stream parser
                    writer(&parser, buffer.data(), static_cast<size_t>(bytes_read), ec);

                    if (ec) // On error return immediately the error information.
                        return EXECERR_EECODE(true, ec.value(), ec.category().name(), "Parsing error: " + ec.message());
                    if (parser.done() && allowExtraData) // When JSON object has closed completely and allow extra data.
                        break;
                }

                if (file.bad())
                    return EXECERR_EECODE(true, errno, ExecErr::ErrorFamily::StdLib(), "I/O error while reading file: " + fName);

                // If not allowed extra data in JSON file or not parser completion, we must signal parser finish.
                if (!allowExtraData || !parser.done())
                    parser.finish(ec);
                if (ec)
                    return EXECERR_EECODE(true, ec.value(), ec.category().name(), "Parsing finish error: " + ec.message());

                // Retrieve the fully parsed JSON tree (or the root element)
                parsedJson = parser.release();

                return {};
            }
            catch (std::bad_alloc &) { return EXECERR_EECODE(true, ENOMEM, ExecErr::ErrorFamily::StdLib(), "Exception throws: Bad alloc"); }
        }

        /** @brief Method that checks if a string contains a valid JSON. It is useful when the JSON
         *         is constructed manually and is important to check if is correct.
         *
         * @param  json    The JSON data to check if is valid.
         * @return Execution error code. True if error and the error message & code set or false if ok.
        */
        static ExecErr::SEECode ContainsValidJson(std::string_view svJson)
        {
            try
            {
                NullParser parser;
                boost::system::error_code ec;

                if (svJson.empty())
                    return EXECERR_EECODE(true, -1, ExecErr::ErrorFamily::Logic(), "Invalid json param");
                parser.write(svJson.data(), svJson.size(), ec);
                if (ec)
                    return EXECERR_EECODE(true, ec.value(), ec.category().name(), "Parsing error: " + ec.message());

                return {};
            }
            catch (std::bad_alloc &) { return EXECERR_EECODE(true, ENOMEM, ExecErr::ErrorFamily::StdLib(), "Exception throws: Bad alloc" ); }
        }

        /** @brief Method to convert a JSON value into C++ std::string
         *         If the value is a complex type like JSON array or JSON object
         *         then it is serialized as string.
         *
         * @param value JSON value to convert to std::string
         * @return The value as std::string if JSON value is null then return an empty string.
        */
        static std::string GetValueAsString(const boost::json::value &value)
        {
            switch (value.kind())
            {
                case boost::json::kind::null:    return "";
                case boost::json::kind::bool_:   return value.get_bool() ? "true" : "false";
                case boost::json::kind::int64:   return std::to_string(value.get_int64());
                case boost::json::kind::uint64:  return std::to_string(value.get_uint64());
                case boost::json::kind::double_: return std::to_string(value.get_double());
                case boost::json::kind::string:  return std::string(value.get_string());
                case boost::json::kind::array:   return boost::json::serialize(value);
                case boost::json::kind::object:  return boost::json::serialize(value);
            }

            return "";
        }

        /** @brief Method for pretty print. Extracted from boost::examples,
         *         only can throws if the system is out of memory.
         *
         * @param os        The output stream where print the JSON.
         * @param jsonObj   The Json object to print
         * @param defSpaces Is the default number of spaces to add to the indentation.
         * @param indent    Adjusts indentation depth when printing, 1, 2, 4 spaces or tab (/t), etc or nullptr to use only defSpaces
        */
        static void PrettyPrint(std::ostream &os, boost::json::value const &jsonObj, uint8_t defSpaces = 2, std::string *indent = nullptr)
        {
            std::string indent_;
            
            if (!indent)
                indent = &indent_;

            switch (jsonObj.kind())
            {
                case boost::json::kind::object:
                {                    
                    auto const &obj = jsonObj.get_object();

                    os << "{\n";
                    indent->append(defSpaces,' ');
                    if (!obj.empty())
                    {
                        auto it = obj.begin();
                        for (;;)
                        {
                            os << *indent << boost::json::serialize(it->key()) << ": ";
                            PrettyPrint(os, it->value(), defSpaces, indent);
                            
                            if (++it == obj.end())
                                break;
                            
                            os << ",\n";
                        }
                    }

                    indent->resize(indent->size() - defSpaces);
                    os << "\n" << *indent << "}";
                    break;
                }

                case boost::json::kind::array:
                {
                    auto const& arr = jsonObj.get_array();

                    os << "[\n";
                    indent->append(defSpaces, ' ');
                    if (!arr.empty())
                    {
                        auto it = arr.begin();
                        for (;;)
                        {
                            os << *indent;
                            PrettyPrint(os, *it, defSpaces, indent);
                            if (++it == arr.end())
                                break;

                            os << ",\n";
                        }
                    }

                    indent->resize(indent->size() - defSpaces);
                    os << "\n" << *indent << "]";
                    break;
                }

                case boost::json::kind::string: {
                    os << boost::json::serialize(jsonObj.get_string());
                    break;
                }

                case boost::json::kind::uint64:
                    os << jsonObj.get_uint64();
                break;

                case boost::json::kind::int64:
                    os << jsonObj.get_int64();
                break;

                case boost::json::kind::double_:
                    os << jsonObj.get_double();
                break;

                case boost::json::kind::bool_:
                    os << (jsonObj.get_bool() ? "true" : "false");
                break;

                case boost::json::kind::null:
                    os << "null";
                break;
            }
        }
    };
}
//---------------------------------------------------------------------------------------
#endif