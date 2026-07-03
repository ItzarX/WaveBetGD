#include "WaveBetAPI.hpp"

#include <Geode/Geode.hpp>
#include <Geode/utils/web.hpp>
#include <chrono>
#include <thread>
#include <memory>

using namespace geode::prelude;
namespace web = geode::utils::web;

namespace wavebet {

bool User::canClaimDaily() const {
    if (!authenticated) return false;
    auto now = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
    constexpr std::int64_t kCooldownMs = 24LL * 60 * 60 * 1000;
    return (now - lastDailyClaim) >= kCooldownMs;
}

API& API::get() {
    static API instance;
    return instance;
}

std::string API::baseUrl() const {
    auto url = Mod::get()->getSettingValue<std::string>("base-url");
    while (!url.empty() && url.back() == '/') url.pop_back();
    if (url.empty()) url = "https://wavebet.itzar.dev";
    return url;
}

std::string API::authToken() const {
    return Mod::get()->getSettingValue<std::string>("auth-token");
}

web::WebRequest API::makeRequest(bool withBody) const {
    web::WebRequest req;
    req.userAgent("WaveBet-GD");
    req.timeout(std::chrono::seconds(20));

    auto token = authToken();
    if (!token.empty()) {
        req.header("Cookie", "wt_auth=" + token);
    }
    auto origin = baseUrl();
    req.header("Origin", origin);
    req.header("Referer", origin + "/");
    if (withBody) {
        req.header("Content-Type", "application/json");
    }
    return req;
}

static std::string errorFrom(web::WebResponse const& res) {
    if (auto json = res.json()) {
        auto const& v = json.unwrap();
        if (v.contains("error")) {
            if (auto s = v["error"].asString()) return s.unwrap();
        }
    }
    if (res.code() == 401) return "You're not signed in. Add your wt_auth token in the mod settings.";
    if (res.code() == 0)   return "Couldn't reach the server. Check your connection and the Server URL setting.";
    return fmt::format("Request failed (HTTP {})", res.code());
}

void API::requestJSON(
    std::string method, std::string path,
    std::optional<matjson::Value> body, Callback<matjson::Value> cb
) {
    auto url = baseUrl() + path;
    bool hasBody = body.has_value();
    web::WebRequest req = makeRequest(hasBody);
    if (hasBody) req.bodyJSON(*body);

    auto reqPtr = std::make_shared<web::WebRequest>(std::move(req));
    std::thread([reqPtr, method = std::move(method), url = std::move(url), cb = std::move(cb)]() mutable {
        web::WebResponse res = reqPtr->sendSync(method, url);
        Response<matjson::Value> out;
        if (res.ok()) {
            if (auto json = res.json()) {
                out = Response<matjson::Value>::success(json.unwrap(), res.code());
            } else {
                out = Response<matjson::Value>::failure("Server sent malformed JSON.", res.code());
            }
        } else {
            out = Response<matjson::Value>::failure(errorFrom(res), res.code());
        }
        geode::queueInMainThread([cb = std::move(cb), out = std::move(out)]() mutable {
            cb(std::move(out));
        });
    }).detach();
}

void API::getMarkets(Callback<std::vector<Market>> cb) {
    requestJSON("GET", "/api/wt/markets", std::nullopt,
        [cb = std::move(cb)](Response<matjson::Value> r) {
            if (!r.ok) { cb(Response<std::vector<Market>>::failure(r.error, r.status)); return; }
            cb(Response<std::vector<Market>>::success(Market::parseList(r.data), r.status));
        });
}

void API::getMe(Callback<User> cb) {
    requestJSON("GET", "/api/wt/me", std::nullopt,
        [cb = std::move(cb)](Response<matjson::Value> r) {
            if (!r.ok) { cb(Response<User>::failure(r.error, r.status)); return; }
            cb(Response<User>::success(User::parse(r.data), r.status));
        });
}

void API::getLeaderboard(Callback<Leaderboard> cb) {
    requestJSON("GET", "/api/wt/leaderboard", std::nullopt,
        [cb = std::move(cb)](Response<matjson::Value> r) {
            if (!r.ok) { cb(Response<Leaderboard>::failure(r.error, r.status)); return; }
            cb(Response<Leaderboard>::success(Leaderboard::parse(r.data), r.status));
        });
}

void API::buy(std::string marketId, std::string side, int amount, Callback<User> cb) {
    matjson::Value body = matjson::Value::object();
    body["marketId"] = marketId;
    body["side"] = side;
    body["amount"] = amount;
    requestJSON("POST", "/api/wt/buy", body,
        [cb = std::move(cb)](Response<matjson::Value> r) {
            if (!r.ok) { cb(Response<User>::failure(r.error, r.status)); return; }
            User u;
            u.authenticated = true;
            u.orbs = static_cast<int>(detail::integer(r.data, "newBalance"));
            cb(Response<User>::success(u, r.status));
        });
}

void API::claimDaily(Callback<DailyResult> cb) {
    requestJSON("POST", "/api/wt/daily", matjson::Value(matjson::Value::object()),
        [cb = std::move(cb)](Response<matjson::Value> r) {
            DailyResult d;
            if (!r.ok) {
                d.success = false;
                d.error = r.error;
                d.nextClaim = detail::integer(r.data, "nextClaim");
                cb(Response<DailyResult>::failure(r.error, r.status));
                return;
            }
            d.success = true;
            d.reward = static_cast<int>(detail::integer(r.data, "reward"));
            d.newBalance = static_cast<int>(detail::integer(r.data, "newBalance"));
            cb(Response<DailyResult>::success(d, r.status));
        });
}

void API::openLoginInBrowser() {
    web::openLinkInBrowser(baseUrl() + "/api/wt/discord/start");
}

}
