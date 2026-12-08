#include "http_client.h"
#include <iostream>

cpr::Response RealHttpClient::Get(const std::string& url, const cpr::Parameters& params) {
    return cpr::Get(
        cpr::Url{url},
        params,
        cpr::Timeout{10000} // 10 секунд
    );
}