#include "http_client.h"

cpr::Response RealHttpClient::Get(const std::string& url, const cpr::Parameters& params) {
    return cpr::Get(
        cpr::Url{url},
        params,
        cpr::Timeout{5000} // 5 секунд таймаут
    );
}