#include <iostream>
#include <cassert>
#include <sstream>
#include <fstream>
#include <cstdio>
#include "jsonutils.hpp"

using namespace JsonUtils;

void TestParseFromMemoryAndValidate()
{
    std::cout << "[1/4] Testing ParseFromMemory & ContainsValidJson... ";

    const std::string validJson = R"({"nombre":"Juan","activo":true,"edad":40,"items":[1,2,3],"nulo":null})";

    assert(!ParseUtils::ContainsValidJson(validJson));
    assert(ParseUtils::ContainsValidJson(""));
    assert(ParseUtils::ContainsValidJson(R"({"incompleto": [1, 2)"));
    assert(ParseUtils::ContainsValidJson(R"({"extra": 1} basura)"));

    boost::json::value doc;
    auto err = ParseUtils::ParseFromMemory(doc, validJson);
    assert(!err);
    assert(doc.is_object());
    assert(doc.at("nombre").as_string() == "Juan");

    auto errBad = ParseUtils::ParseFromMemory(doc, "{mal_json}");
    assert(errBad);
    assert(doc.is_null());

    std::cout << "OK\n";
}

void TestGetValueAsString()
{
    std::cout << "[2/4] Testing GetValueAsString... ";

    boost::json::value doc;
    ParseUtils::ParseFromMemory(doc, R"({"s":"texto","i":-10,"u":25,"b":false,"n":null,"arr":[1,2]})");

    const auto& obj = doc.as_object();
    assert(ParseUtils::GetValueAsString(obj.at("s")) == "texto");
    assert(ParseUtils::GetValueAsString(obj.at("i")) == "-10");
    assert(ParseUtils::GetValueAsString(obj.at("u")) == "25");
    assert(ParseUtils::GetValueAsString(obj.at("b")) == "false");
    assert(ParseUtils::GetValueAsString(obj.at("n")) == "");
    assert(ParseUtils::GetValueAsString(obj.at("arr")) == "[1,2]");

    std::cout << "OK\n";
}

void TestPrettyPrint()
{
    std::cout << "[3/4] Testing PrettyPrint... ";

    boost::json::value doc;
    ParseUtils::ParseFromMemory(doc, R"({"a":{"b":[1,true]}})");

    // Indentación por defecto (2 espacios)
    std::ostringstream oss2;
    ParseUtils::PrettyPrint(oss2, doc);
    assert(oss2.str().find("  \"a\": {\n    \"b\": [") != std::string::npos);

    // Indentación personalizada (4 espacios)
    std::ostringstream oss4;
    ParseUtils::PrettyPrint(oss4, doc, 4);
    assert(oss4.str().find("    \"a\": {\n        \"b\": [") != std::string::npos);

    std::cout << "OK\n";
}

void TestParseFromFile()
{
    std::cout << "[4/4] Testing ParseFromFile... ";

    const std::string tmpFile = "temp_test_hutils.json";

    // Archivo inexistente
    boost::json::value doc;
    assert(ParseUtils::ParseFromFile("archivo_que_no_existe_12345.json", doc));

    // Archivo con datos extra al final
    {
        std::ofstream out(tmpFile, std::ios::binary);
        out << R"({"ok":true})";
        out << " DATOS_EXTRA_AL_FINAL";
    }

    // Con allowExtraData = false debe fallar
    assert(ParseUtils::ParseFromFile(tmpFile, doc, false));

    // Con allowExtraData = true debe tener éxito
    assert(!ParseUtils::ParseFromFile(tmpFile, doc, true));
    assert(doc.is_object() && doc.at("ok").as_bool() == true);

    std::remove(tmpFile.c_str());

    std::cout << "OK\n";
}

int main()
{
    std::cout << "=== Iniciando suite de pruebas de JsonUtils ===\n\n";

    TestParseFromMemoryAndValidate();
    TestGetValueAsString();
    TestPrettyPrint();
    TestParseFromFile();

    std::cout << "\n=== Todas las pruebas pasaron exitosamente! ===\n";
    return 0;
}
