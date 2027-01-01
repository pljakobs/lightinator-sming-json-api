#include <Lightinator/JsonApi/Connect.h>

#include <cerrno>
#include <cstdlib>
#include <limits>

namespace lightinator {
namespace jsonapi {
namespace {

class Parser {
public:
    explicit Parser(const std::string& input) : input_(input) {}

    ConnectResult parse()
    {
        skipWhitespace();
        if (!consume('{')) {
            return error(ConnectErrorCode::invalid_json, "Expected JSON object");
        }
        skipWhitespace();
        bool haveSsid = false;
        bool havePassword = false;
        if (consume('}')) {
            return error(ConnectErrorCode::missing_ssid, "Missing required property 'ssid'");
        }

        while (true) {
            std::string key;
            if (!parseString(key)) {
                return error(ConnectErrorCode::invalid_json, "Expected property name string");
            }
            skipWhitespace();
            if (!consume(':')) {
                return error(ConnectErrorCode::invalid_json, "Expected ':' after property name");
            }
            skipWhitespace();
            if (key != "ssid" && key != "password") {
                return error(ConnectErrorCode::unexpected_property, "Unexpected property");
            }
            std::string value;
            if (!parseString(value)) {
                return error(ConnectErrorCode::invalid_json, "Property values must be strings");
            }

            if (key == "ssid") {
                if (haveSsid) {
                    return error(ConnectErrorCode::duplicate_property, "Duplicate property 'ssid'");
                }
                haveSsid = true;
                params_.ssid = value;
            } else if (key == "password") {
                if (havePassword) {
                    return error(ConnectErrorCode::duplicate_property, "Duplicate property 'password'");
                }
                havePassword = true;
                params_.password = value;
            }

            skipWhitespace();
            if (consume('}')) {
                break;
            }
            if (!consume(',')) {
                return error(ConnectErrorCode::invalid_json, "Expected ',' or '}'");
            }
            skipWhitespace();
        }
        skipWhitespace();
        if (position_ != input_.size()) {
            return error(ConnectErrorCode::invalid_json, "Trailing data");
        }
        if (!haveSsid || params_.ssid.empty()) {
            return error(ConnectErrorCode::missing_ssid, "Missing required property 'ssid'");
        }
        return ConnectResult::success(params_);
    }

private:
    bool consume(char expected)
    {
        if (position_ >= input_.size() || input_[position_] != expected) {
            return false;
        }
        ++position_;
        return true;
    }

    void skipWhitespace()
    {
        while (position_ < input_.size()) {
            const char c = input_[position_];
            if (c != ' ' && c != '\t' && c != '\r' && c != '\n') {
                break;
            }
            ++position_;
        }
    }

    static int hexValue(char c)
    {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'a' && c <= 'f') return c - 'a' + 10;
        if (c >= 'A' && c <= 'F') return c - 'A' + 10;
        return -1;
    }

    bool parseHex(unsigned& value)
    {
        value = 0;
        for (unsigned i = 0; i < 4; ++i) {
            if (position_ >= input_.size()) return false;
            const int digit = hexValue(input_[position_++]);
            if (digit < 0) return false;
            value = (value << 4U) | static_cast<unsigned>(digit);
        }
        return true;
    }

    static void appendUtf8(std::string& output, unsigned codepoint)
    {
        if (codepoint <= 0x7fU) {
            output.push_back(static_cast<char>(codepoint));
        } else if (codepoint <= 0x7ffU) {
            output.push_back(static_cast<char>(0xc0U | (codepoint >> 6U)));
            output.push_back(static_cast<char>(0x80U | (codepoint & 0x3fU)));
        } else if (codepoint <= 0xffffU) {
            output.push_back(static_cast<char>(0xe0U | (codepoint >> 12U)));
            output.push_back(static_cast<char>(0x80U | ((codepoint >> 6U) & 0x3fU)));
            output.push_back(static_cast<char>(0x80U | (codepoint & 0x3fU)));
        } else {
            output.push_back(static_cast<char>(0xf0U | (codepoint >> 18U)));
            output.push_back(static_cast<char>(0x80U | ((codepoint >> 12U) & 0x3fU)));
            output.push_back(static_cast<char>(0x80U | ((codepoint >> 6U) & 0x3fU)));
            output.push_back(static_cast<char>(0x80U | (codepoint & 0x3fU)));
        }
    }

    static bool isContinuationByte(unsigned char c)
    {
        return c >= 0x80U && c <= 0xbfU;
    }

    bool parseRawUtf8(std::string& output, unsigned char first)
    {
        std::size_t remaining;
        unsigned char secondMin = 0x80U;
        unsigned char secondMax = 0xbfU;
        if (first >= 0xc2U && first <= 0xdfU) {
            remaining = 1;
        } else if (first >= 0xe0U && first <= 0xefU) {
            remaining = 2;
            if (first == 0xe0U) {
                secondMin = 0xa0U;
            } else if (first == 0xedU) {
                secondMax = 0x9fU;
            }
        } else if (first >= 0xf0U && first <= 0xf4U) {
            remaining = 3;
            if (first == 0xf0U) {
                secondMin = 0x90U;
            } else if (first == 0xf4U) {
                secondMax = 0x8fU;
            }
        } else {
            return false;
        }

        if (input_.size() - position_ < remaining) return false;
        const unsigned char second =
            static_cast<unsigned char>(input_[position_]);
        if (second < secondMin || second > secondMax) return false;
        for (std::size_t i = 1; i < remaining; ++i) {
            if (!isContinuationByte(
                    static_cast<unsigned char>(input_[position_ + i]))) {
                return false;
            }
        }

        output.push_back(static_cast<char>(first));
        while (remaining-- != 0) {
            output.push_back(input_[position_++]);
        }
        return true;
    }

    bool parseString(std::string& output)
    {
        if (!consume('"')) return false;
        output.clear();
        while (position_ < input_.size()) {
            const unsigned char c = static_cast<unsigned char>(input_[position_++]);
            if (c == '"') return true;
            if (c < 0x20U) return false;
            if (c != '\\') {
                if (c < 0x80U) {
                    output.push_back(static_cast<char>(c));
                } else if (!parseRawUtf8(output, c)) {
                    return false;
                }
                continue;
            }
            if (position_ >= input_.size()) return false;
            const char escaped = input_[position_++];
            switch (escaped) {
            case '"': case '\\': case '/': output.push_back(escaped); break;
            case 'b': output.push_back('\b'); break;
            case 'f': output.push_back('\f'); break;
            case 'n': output.push_back('\n'); break;
            case 'r': output.push_back('\r'); break;
            case 't': output.push_back('\t'); break;
            case 'u': {
                unsigned codepoint;
                if (!parseHex(codepoint)) return false;
                if (codepoint >= 0xd800U && codepoint <= 0xdbffU) {
                    if (position_ + 2 > input_.size() || input_[position_] != '\\' ||
                        input_[position_ + 1] != 'u') {
                        return false;
                    }
                    position_ += 2;
                    unsigned low;
                    if (!parseHex(low) || low < 0xdc00U || low > 0xdfffU) return false;
                    codepoint = 0x10000U + ((codepoint - 0xd800U) << 10U) + (low - 0xdc00U);
                } else if (codepoint >= 0xdc00U && codepoint <= 0xdfffU) {
                    return false;
                }
                appendUtf8(output, codepoint);
                break;
            }
            default: return false;
            }
        }
        return false;
    }

    ConnectResult error(ConnectErrorCode code, const char* message) const
    {
        return ConnectResult::failure(code, message, position_);
    }

    const std::string& input_;
    std::size_t position_ = 0;
    ConnectParams params_;
};

} // namespace

ConnectResult ConnectResult::success(const ConnectParams& params)
{
    ConnectResult result;
    result.params_ = params;
    return result;
}

ConnectResult ConnectResult::failure(ConnectErrorCode code, const std::string& message, std::size_t offset)
{
    ConnectResult result;
    result.error_.code = code;
    result.error_.message = message;
    result.error_.offset = offset;
    return result;
}

ConnectBodyImporter::ConnectBodyImporter(std::size_t maxBodyBytes)
    : maxBodyBytes_(maxBodyBytes)
{
    body_.reserve(maxBodyBytes);
}

void ConnectBodyImporter::reset()
{
    body_.clear();
    overflow_ = false;
}

bool ConnectBodyImporter::write(const char* data, std::size_t length)
{
    if (overflow_) return false;
    if (length > maxBodyBytes_ - body_.size()) {
        overflow_ = true;
        return false;
    }
    if (length != 0) body_.append(data, length);
    return true;
}

ConnectResult ConnectBodyImporter::finish() const
{
    if (overflow_ || body_.size() > maxBodyBytes_) {
        return ConnectResult::failure(ConnectErrorCode::body_too_large,
                                      "JSON body exceeds configured maximum", maxBodyBytes_);
    }
    if (body_.empty()) {
        return ConnectResult::failure(ConnectErrorCode::invalid_json, "Empty JSON body");
    }
    return Parser(body_).parse();
}

ConnectResult importConnectBody(const char* data, std::size_t length)
{
    ConnectBodyImporter importer;
    if (data == 0 && length != 0) {
        return ConnectResult::failure(ConnectErrorCode::invalid_json, "Invalid body buffer");
    }
    importer.write(data, length);
    return importer.finish();
}

ConnectResult importConnectBody(const std::string& body)
{
    return importConnectBody(body.data(), body.size());
}

} // namespace jsonapi
} // namespace lightinator
