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

std::string rawSsidBody(const char* bytes, std::size_t length)
{
    return std::string("{\"ssid\":\"") + std::string(bytes, length) + "\"}";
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

    const char invalidStart[] = {'\x80'};
    expectError(rawSsidBody(invalidStart, sizeof(invalidStart)),
                ConnectErrorCode::invalid_json, "invalid raw UTF-8 start byte rejected");
    const char invalidContinuation[] = {'\xc2', 'A'};
    expectError(rawSsidBody(invalidContinuation, sizeof(invalidContinuation)),
                ConnectErrorCode::invalid_json, "invalid raw UTF-8 continuation rejected");
    const char truncated[] = {'\xe2', '\x82'};
    expectError(rawSsidBody(truncated, sizeof(truncated)),
                ConnectErrorCode::invalid_json, "truncated raw UTF-8 sequence rejected");
    const char overlong[] = {'\xe0', '\x80', '\x80'};
    expectError(rawSsidBody(overlong, sizeof(overlong)),
                ConnectErrorCode::invalid_json, "overlong raw UTF-8 encoding rejected");
    const char surrogate[] = {'\xed', '\xa0', '\x80'};
    expectError(rawSsidBody(surrogate, sizeof(surrogate)),
                ConnectErrorCode::invalid_json, "raw UTF-8 surrogate rejected");
    const char outOfRange[] = {'\xf4', '\x90', '\x80', '\x80'};
    expectError(rawSsidBody(outOfRange, sizeof(outOfRange)),
                ConnectErrorCode::invalid_json, "out-of-range raw UTF-8 code point rejected");

    result = importConnectBody(rawSsidBody("Caf\xc3\xa9 \xe2\x98\x83", 9));
    expect(result.ok(), "valid multibyte raw UTF-8 SSID accepted");
    expect(result.params().ssid == "Caf\xc3\xa9 \xe2\x98\x83",
           "valid multibyte raw UTF-8 SSID preserved");

    if (failures != 0) {
        std::cerr << failures << " test(s) failed\n";
        return 1;
    }
    std::cout << "all connect API tests passed\n";
    return 0;
}
