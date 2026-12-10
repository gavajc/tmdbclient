
#include <cmath>
#include <sstream>
#include <cassert>
#include <iostream>

#include "ansistrutils.hpp"

using namespace StrUtils;
//-----------------------------------------------------------------------------

void TestCStrView()
{
    std::cout << "[1/9] Testing CStrView... ";

    CStrView vNull(nullptr);
    assert(vNull.empty());
    assert(vNull.size() == 0);

    CStrView vNullWithSize(nullptr, 10);
    assert(vNullWithSize.empty());
    assert(vNullWithSize.size() == 0);

    CStrView v1("Hola");
    std::string s = "Hola";
    CStrView v2(s);
    CStrView v3("Hola Mundo", 4);

    assert(v1 == v2);
    assert(v1 == v3);
    assert(v1 != CStrView("hola"));
    assert(v1.length() == 4);
    assert(v1[1] == 'o');
    assert(v1.at(3) == 'a');

    bool threw = false;
    try {
        (void)v1.at(4);
    } catch (const std::out_of_range&) {
        threw = true;
    }
    assert(threw);

    std::ostringstream oss;
    oss << std::setw(6) << std::setfill('*') << v1;
    assert(oss.str() == "**Hola");

    CStrView p1("hola");
    CStrView p2("holamundo");
    assert(p1.CompareLexicographicalLessNoCase(p2));
    assert(!p2.CompareLexicographicalLessNoCase(p1));
    assert(p2.CompareLexicographicalGreaterNoCase(p1));
    assert(!p1.CompareLexicographicalGreaterNoCase(p2));

    std::set<std::string, SNoCaseCmpAsc> setAsc = {"Zorro", "arbol", "holamundo", "hola"};
    auto itAsc = setAsc.begin();
    assert(*itAsc++ == "arbol");
    assert(*itAsc++ == "hola");
    assert(*itAsc++ == "holamundo");
    assert(*itAsc++ == "Zorro");

    std::set<std::string, SNoCaseCmpDsc> setDsc = {"Zorro", "arbol", "holamundo", "hola"};
    auto itDsc = setDsc.begin();
    assert(*itDsc++ == "Zorro");
    assert(*itDsc++ == "holamundo");
    assert(*itDsc++ == "hola");
    assert(*itDsc++ == "arbol");

    std::cout << "OK\n";
}

void TestCaseAndTrim()
{
    std::cout << "[2/9] Testing StrToupper, StrTolower, StrTrim, EraseChars... ";

    char buf[] = "HoLa MuNdO 123!";
    CAnsiStr::StrToupper(buf);
    assert(std::string(buf) == "HOLA MUNDO 123!");
    CAnsiStr::StrTolower(buf, 4);
    assert(std::string(buf) == "hola MUNDO 123!");
    assert(CAnsiStr::StrToupper(nullptr) == nullptr);

    std::string str = "Hola Mundo";
    std::string copyUp = CAnsiStr::StrToupper(static_cast<const std::string&>(str));
    assert(copyUp == "HOLA MUNDO");
    assert(str == "Hola Mundo");

    CAnsiStr::StrTolower(str);
    assert(str == "hola mundo");

    auto b = str.begin() + 5;
    auto e = str.end();
    CAnsiStr::StrToupper(str, &b, &e);
    assert(str == "hola MUNDO");

    std::string dirty = "  \t  Hola    \n  Mundo  \r\n ";
    CAnsiStr::StrTrim(dirty);
    assert(dirty == "Hola Mundo");

    std::string onlySpaces = "     \t\n  ";
    CAnsiStr::StrTrim(onlySpaces);
    assert(onlySpaces.empty());

    std::string toClean = "a-b_c-d_e";
    CAnsiStr::EraseChars(toClean, "-_");
    assert(toClean == "abcde");

    std::cout << "OK\n";
}

void TestSearchAndReplace()
{
    std::cout << "[3/9] Testing Replace, FindSequence, CharRFind, GetAllPatternPositions... ";

    std::string s = "uno dos uno tres uno";
    CAnsiStr::ReplaceChar(s, ' ', '_');
    assert(s == "uno_dos_uno_tres_uno");

    std::string s2 = CAnsiStr::StrReplaceString(CStrView(s), "uno", "1");
    assert(s2 == "1_dos_1_tres_1");

    CAnsiStr::StrReplaceString(s, "uno", "UNO");
    assert(s == "UNO_dos_UNO_tres_UNO");

    std::string dt = "2026-01-21 09:48:58.ms";
    CAnsiStr::StrReplaceAndFill(dt, "32", 20, 2, 3, '0');
    assert(dt == "2026-01-21 09:48:58.032");

    const char* data = "ABC_123_XYZ";
    const char* found = CAnsiStr::FindSequence(data, "123");
    assert(found != nullptr && std::strncmp(found, "123", 3) == 0);
    assert(CAnsiStr::FindSequence(data, "999") == nullptr);

    auto r1 = CAnsiStr::CharRFind('/', "/usr/local/bin");
    assert(r1.first && r1.second == 10);
    auto r2 = CAnsiStr::CharRFind('z', "/usr/local/bin");
    assert(!r2.first && r2.second == 0);

    auto pos = CAnsiStr::GetAllPatternPositions("ababa_ab", "ab");
    assert(pos.size() == 3 && pos[0] == 0 && pos[1] == 2 && pos[2] == 6);

    std::cout << "OK\n";
}

void TestNumbers()
{
    std::cout << "[4/9] Testing NumToStr, StrIsNum, TryStrToNum, StrToNum... ";

    assert(CAnsiStr::NumToStr(5, 3) == "005");
    assert(CAnsiStr::NumToStr(-5, 4) == "-005");
    assert(CAnsiStr::NumToStr(static_cast<uint8_t>(42)) == "42");
    assert(CAnsiStr::NumToStr(static_cast<int8_t>(-7)) == "-7");
    assert(CAnsiStr::NumToStr(12.34, 6, 2) == "012.34");

    assert(CAnsiStr::StrIsNum("-123.45", ENumBase::DEC) == 7);
    assert(CAnsiStr::StrIsNum("12.34.56", ENumBase::DEC) == 0);
    assert(CAnsiStr::StrIsNum("101101", ENumBase::BIN) == 6);
    assert(CAnsiStr::StrIsNum("101201", ENumBase::BIN) == 0);
    assert(CAnsiStr::StrIsNum("755", ENumBase::OCT) == 3);
    assert(CAnsiStr::StrIsNum("1A2F", ENumBase::HEX) == 4);

    int iVal = 0;
    assert(CAnsiStr::TryStrToNum("-42", iVal) == ENumConvErr::OK && iVal == -42);

    uint8_t u8Val = 0;
    assert(CAnsiStr::TryStrToNum("-1", u8Val) == ENumConvErr::NEGATIVE_TO_UNSIGNED);
    assert(CAnsiStr::TryStrToNum("300", u8Val) == ENumConvErr::OUT_OF_RANGE);
    assert(CAnsiStr::TryStrToNum("FF", u8Val, ENumBase::HEX) == ENumConvErr::OK && u8Val == 255);

    double dVal = 0.0;
    assert(CAnsiStr::TryStrToNum("3.1416", dVal, ENumBase::HEX) == ENumConvErr::INVALID_BASE);
    assert(CAnsiStr::TryStrToNum("3.1416", dVal, ENumBase::DEC) == ENumConvErr::OK && std::fabs(dVal - 3.1416) < 1e-6);

    long double ldVal = 0.0L;
    assert(CAnsiStr::TryStrToNum("123456.789012345", ldVal) == ENumConvErr::OK);

    bool threw = false;
    try {
        (void)CAnsiStr::StrToNum<int>("no_numero");
    } catch (const std::logic_error&) {
        threw = true;
    }
    assert(threw);

    std::cout << "OK\n";
}

void TestSplitPath()
{
    std::cout << "[5/9] Testing SplitPathNameExt... ";

    std::string path, name, ext;
    CAnsiStr::SplitPathNameExt("/var/log/sistema.tar.gz", path, name, ext);
    assert(path == "/var/log");
    assert(name == "sistema.tar");
    assert(ext == "gz");

    CAnsiStr::SplitPathNameExt("C:\\Proyectos\\app.exe", path, name, ext, true, true);
    assert(path == "C:\\Proyectos");
    assert(name == "app.exe");
    assert(ext == ".exe");

    std::cout << "OK\n";
}

void TestTokenizers()
{
    std::cout << "[6/9] Testing StrTokeniza & StrTokenizaKeys & StrTokenizaToNum... ";

    std::vector<std::string> tokens;
    CAnsiStr::StrTokeniza("uno, dos | tres", ",| ", tokens, false, true, true);
    assert(tokens.size() == 3 && tokens[0] == "uno" && tokens[1] == "dos" && tokens[2] == "tres");

    std::vector<std::string> exprTokens;
    CAnsiStr::StrTokeniza("a==b && c!=d", {"==", "&&", "!=", ""}, exprTokens, true, false, true, true, true);
    assert(exprTokens.size() == 7);
    assert(exprTokens[0] == "a" && exprTokens[1] == "==" && exprTokens[2] == "b");
    assert(exprTokens[3] == "&&" && exprTokens[4] == "c" && exprTokens[5] == "!=" && exprTokens[6] == "d");

    std::set<std::string, SNoCaseCmpAsc> uniqueTokens;
    CAnsiStr::StrTokeniza("Casa, CASA, perro, Perro", {", "}, uniqueTokens, true, false, true);
    assert(uniqueTokens.size() == 2);

    std::map<std::string, std::string, SNoCaseCmpAsc> kv;
    size_t count = CAnsiStr::StrTokenizaKeys("nombre=Juan%20Carlos|NOMBRE=Duplicado|ciudad=M%C3%A9xico|vacio=",
                                             "=", "|", kv, false, false, true, true, true);
    assert(count == 2);
    assert(kv["nombre"] == "Juan Carlos");
    assert(kv["ciudad"] == "México");

    std::vector<int> nums;
    CAnsiStr::StrTokenizaToNum("10, 20, , 30", ",", nums, true, false, true);
    assert(nums.size() == 4 && nums[0] == 10 && nums[1] == 20 && nums[2] == 0 && nums[3] == 30);

    std::cout << "OK\n";
}

void TestPercentEncodeDecode()
{
    std::cout << "[7/9] Testing PercentEncode & PercentDecode... ";

    std::string raw = "Hola Mundo & C++!";
    std::string enc = CAnsiStr::PercentEncode(CStrView(raw), EUriStyles::ENCODE_URI_COMPONENT_AWS);
    assert(enc == "Hola%20Mundo%20%26%20C%2B%2B%21");

    std::string encAgain = CAnsiStr::PercentEncode(CStrView(enc), EUriStyles::ENCODE_URI_COMPONENT_AWS, false);
    assert(encAgain == enc);

    std::string dec = CAnsiStr::PercentDecode(CStrView(enc));
    assert(dec == raw);

    std::string withPlus = "A+B%2BC";
    assert(CAnsiStr::PercentDecode(CStrView(withPlus), true) == "AB+C");
    assert(CAnsiStr::PercentDecode(CStrView(withPlus), false) == "A+B+C");

    std::cout << "OK\n";
}

void TestValidateDateTime()
{
    std::cout << "[8/9] Testing ValidateDateTime... ";

    assert(CAnsiStr::ValidateDateTime("2024/02/29 23:59:59.999", "y/m/d h:n:s.t") == 1);
    assert(CAnsiStr::ValidateDateTime("29/02", "d/m") == -1);
    assert(CAnsiStr::ValidateDateTime("05-01-1981", "m/d/y", false) == 1);

    assert(CAnsiStr::ValidateDateTime("2023/02/29", "y/m/d") == 0);
    assert(CAnsiStr::ValidateDateTime("2024abc/05/10", "y/m/d") == 0);
    assert(CAnsiStr::ValidateDateTime("2024/13/01", "y/m/d") == 0);
    assert(CAnsiStr::ValidateDateTime("2024-05-10", "y/m/d", true) == 0);

    assert(CAnsiStr::ValidateDateTime("2024/05/10", "yy/mm/dd") == -1);
    assert(CAnsiStr::ValidateDateTime("2024/05/10", "y/y/d") == -1);

    std::cout << "OK\n";
}

void TestDateTimeConversions()
{
    std::cout << "[9/9] Testing StringDateToTimePoint & TimePointToString & Timestamp... ";

    auto tp = CAnsiStr::StringDateToTimePoint("2026-12-04 15:30:45", "%Y-%m-%d %H:%M:%S", EDateParseMode::UTC_DATE);
    assert(tp != std::chrono::system_clock::time_point{});

    std::string yearOnly = CAnsiStr::TimePointToUTCString(tp, "%Y");
    assert(yearOnly == "2026");

    auto tpWithMs = tp + std::chrono::milliseconds(75);
    std::string fullUtc = CAnsiStr::TimePointToUTCString(tpWithMs, "%Y-%m-%d %H:%M:%S.ms");
    assert(fullUtc == "2026-12-04 15:30:45.075");

    std::string fromEpoch = CAnsiStr::TimestampToUTCString<std::chrono::milliseconds>(1752263211128ULL, "%Y-%m-%d %H:%M:%S.ms");
    assert(fromEpoch == "2025-07-11 19:46:51.128");

    assert(CAnsiStr::GetCurrentTimeStamp<std::chrono::seconds>() > 1700000000);

    std::cout << "OK\n";
}

int main()
{
    std::cout << "=== Iniciando suite de pruebas de StrUtils ===\n\n";

    TestCStrView();
    TestCaseAndTrim();
    TestSearchAndReplace();
    TestNumbers();
    TestSplitPath();
    TestTokenizers();
    TestPercentEncodeDecode();
    TestValidateDateTime();
    TestDateTimeConversions();

    std::cout << "\n=== Todas las pruebas pasaron exitosamente! ===\n";
    return 0;
}
