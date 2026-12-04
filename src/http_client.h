#pragma once
#include <string>
#include <cpr/cpr.h>

class IHttpClient {
public:
    virtual ~IHttpClient() = default;
    virtual cpr::Response Get(const std::string& url, const cpr::Parameters& params) = 0;
};

class RealHttpClient : public IHttpClient {
public:
    cpr::Response Get(const std::string& url, const cpr::Parameters& params) override;
};