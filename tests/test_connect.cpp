#include <Lightinator/JsonApi/Connect.h>

#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

namespace {

int failures = 0;

std::string fixture(const char* name)
{
    std::ifstream file(std::string("tests/fixtures/") + name);
    std::ostringstream stream;
    stream << file.rdbuf();
    return stream.str();
}

void expect(bool condition, const char* message)
{
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        ++failures;
    }
}

void expectError(const std::string& body, lightinator::jsonapi::ConnectErrorCode code,
                 const char* message)
{
    const lightinator::jsonapi::ConnectResult result =
        lightinator::jsonapi::importConnectBody(body);
    expect(!result.ok(), message);
    expect(result.error().code == code, message);
}

} // namespace

int main()
{
    using namespace lightinator::jsonapi;

    ConnectResult result = importConnectBody(fixture("connect-valid.json"));
    expect(result.ok(), "ConfigDB-generated payload is accepted");
    expect(result.params().ssid == "ConfigDB Home", "ssid imported");
    expect(result.params().password == "secret", "password imported");

    result = importConnectBody(fixture("connect-open-network.json"));
    expect(result.ok(), "password is optional");
    expect(result.params().password.empty(), "optional password defaults empty");

    expectError(fixture("connect-extra.json"), ConnectErrorCode::unexpected_property,
                "extra properties rejected");
    expectError(fixture("connect-empty-ssid.json"), ConnectErrorCode::missing_ssid,
                "empty ssid rejected");
    expectError(fixture("connect-wrong-type.json"), ConnectErrorCode::invalid_json,
                "wrong value type rejected");
    expectError("{\"ssid\":\"a\",\"ssid\":\"b\"}", ConnectErrorCode::duplicate_property,
                "duplicate ssid rejected");
    expectError("[]", ConnectErrorCode::invalid_json, "root must be object");
    expectError("{\"ssid\":\"unterminated}", ConnectErrorCode::invalid_json,
                "unterminated string rejected");
    expectError("{\"ssid\":\"a\"} trailing", ConnectErrorCode::invalid_json,
                "trailing data rejected");

    ConnectBodyImporter importer(8);
    expect(importer.write("{\"ssid\"", 7), "bounded chunk accepted");
    expect(!importer.write(":\"x\"}", 5), "overflow chunk rejected");
    expect(importer.finish().error().code == ConnectErrorCode::body_too_large,
           "overflow has typed result");
    importer.reset();
    expect(importer.finish().error().code == ConnectErrorCode::invalid_json,
           "reset clears overflow");

    result = importConnectBody("{\"ssid\":\"Caf\\u00e9\",\"password\":\"\\ud83d\\ude00\"}");
    expect(result.ok(), "unicode escape imported");
    expect(result.params().ssid == "Caf\xc3\xa9", "BMP unicode decoded");
    expect(result.params().password == "\xf0\x9f\x98\x80", "surrogate pair decoded");

    if (failures != 0) {
        std::cerr << failures << " test(s) failed\n";
        return 1;
    }
    std::cout << "all connect API tests passed\n";
    return 0;
}
