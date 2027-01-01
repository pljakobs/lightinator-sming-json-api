#pragma once

#include <cstddef>
#include <string>

#include <Lightinator/JsonApi/ConnectContract.generated.h>

namespace lightinator {
namespace jsonapi {

enum class ConnectErrorCode {
    none,
    body_too_large,
    invalid_json,
    missing_ssid,
    invalid_ssid,
    invalid_password,
    unexpected_property,
    duplicate_property
};

struct ConnectError {
    ConnectErrorCode code = ConnectErrorCode::none;
    std::string message;
    std::size_t offset = 0;
};

class ConnectResult {
public:
    static ConnectResult success(const ConnectParams& params);
    static ConnectResult failure(ConnectErrorCode code, const std::string& message, std::size_t offset = 0);

    bool ok() const { return error_.code == ConnectErrorCode::none; }
    const ConnectParams& params() const { return params_; }
    const ConnectError& error() const { return error_; }

private:
    ConnectParams params_;
    ConnectError error_;
};

class ConnectBodyImporter {
public:
    explicit ConnectBodyImporter(std::size_t maxBodyBytes = contract::kConnectMaxBodyBytes);

    void reset();
    bool write(const char* data, std::size_t length);
    ConnectResult finish() const;
    std::size_t size() const { return body_.size(); }
    bool overflow() const { return overflow_; }

private:
    std::size_t maxBodyBytes_;
    std::string body_;
    bool overflow_ = false;
};

ConnectResult importConnectBody(const char* data, std::size_t length);
ConnectResult importConnectBody(const std::string& body);

} // namespace jsonapi
} // namespace lightinator
