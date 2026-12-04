#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "route_finder.h"

using ::testing::_;
using ::testing::Return;
using ::testing::AtLeast;

class MockHttpClient : public IHttpClient {
public:
    MOCK_METHOD(cpr::Response, Get, (const std::string& url, const cpr::Parameters& params), (override));
};

TEST(RouteFinderTest, CacheHitTest) {
    MockHttpClient mock;
    
    cpr::Response fakeResp;
    fakeResp.status_code = 200;
    fakeResp.text = R"({"segments":[{"thread":{"title":"Test Train"}}]})";

    // Ожидаем ровно 1 вызов, так как второй должен взяться из кэша
    EXPECT_CALL(mock, Get(_, _)).Times(1).WillOnce(Return(fakeResp));

    RouteFinder finder(&mock, "fake_api_key");
    
    // Делаем два одинаковых запроса
    finder.FindRoutes("c1", "c2", "2023-10-10");
    finder.FindRoutes("c1", "c2", "2023-10-10");
}