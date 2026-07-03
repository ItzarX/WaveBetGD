#pragma once

#include "WaveBetModels.hpp"
#include <Geode/utils/web.hpp>
#include <functional>
#include <string>
#include <vector>

namespace wavebet {

template <class T>
struct Response {
    bool ok = false;
    int status = 0;
    T data{};
    std::string error;

    static Response success(T value, int code) { return { true, code, std::move(value), "" }; }
    static Response failure(std::string msg, int code) { return { false, code, T{}, std::move(msg) }; }
};

template <class T>
using Callback = std::function<void(Response<T>)>;

class API {
public:
    static API& get();

    std::string baseUrl() const;
    std::string authToken() const;
    bool isSignedIn() const { return !authToken().empty(); }

    void getMarkets(Callback<std::vector<Market>> cb);
    void getMe(Callback<User> cb);
    void getLeaderboard(Callback<Leaderboard> cb);

    void buy(std::string marketId, std::string side, int amount, Callback<User> cb);
    void claimDaily(Callback<DailyResult> cb);

    void openLoginInBrowser();

    void requestJSON(
        std::string method,
        std::string path,
        std::optional<matjson::Value> body,
        Callback<matjson::Value> cb
    );

private:
    API() = default;

    geode::utils::web::WebRequest makeRequest(bool withBody) const;
};

}
