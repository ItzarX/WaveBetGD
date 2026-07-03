#pragma once

#include <matjson.hpp>
#include <string>
#include <vector>
#include <cstdint>

namespace wavebet {

namespace detail {
    inline std::string str(matjson::Value const& v, std::string_view key, std::string def = "") {
        if (!v.contains(key)) return def;
        return v[key].asString().unwrapOr(def);
    }
    inline std::int64_t integer(matjson::Value const& v, std::string_view key, std::int64_t def = 0) {
        if (!v.contains(key)) return def;
        return static_cast<std::int64_t>(v[key].asInt().unwrapOr(def));
    }
    inline double number(matjson::Value const& v, std::string_view key, double def = 0.0) {
        if (!v.contains(key)) return def;
        return v[key].asDouble().unwrapOr(def);
    }
    inline bool boolean(matjson::Value const& v, std::string_view key, bool def = false) {
        if (!v.contains(key)) return def;
        return v[key].asBool().unwrapOr(def);
    }
}

struct Market {
    std::string id;
    std::string title;
    int yesPrice = 50;
    int noPrice = 50;
    int totalVolume = 0;
    int betCount = 0;
    bool resolved = false;
    std::string resolution;
    std::string closeDate;

    bool isOpen() const { return !resolved && resolution.empty(); }

    static Market parse(matjson::Value const& v) {
        Market m;
        m.id          = detail::str(v, "id");
        m.title       = detail::str(v, "title");
        m.yesPrice    = static_cast<int>(detail::integer(v, "yesPrice", 50));
        m.noPrice     = static_cast<int>(detail::integer(v, "noPrice", 100 - m.yesPrice));
        m.totalVolume = static_cast<int>(detail::integer(v, "totalVolume"));
        m.betCount    = static_cast<int>(detail::integer(v, "betCount"));
        m.resolved    = detail::boolean(v, "resolved");
        m.resolution  = detail::str(v, "resolution");
        m.closeDate   = detail::str(v, "closeDate");
        return m;
    }

    static std::vector<Market> parseList(matjson::Value const& arr) {
        std::vector<Market> out;
        if (auto a = arr.asArray()) {
            for (auto const& v : a.unwrap()) out.push_back(parse(v));
        }
        return out;
    }
};

struct User {
    int id = 0;
    std::string username;
    int orbs = 0;
    int loginStreak = 0;
    int moderator = 0;
    int plushieCount = 0;
    std::int64_t lastDailyClaim = 0;
    bool discordLinked = false;
    std::string discordUsername;
    bool authenticated = false;

    int statCorrect = 0;
    int statIncorrect = 0;

    bool canClaimDaily() const;

    static User parse(matjson::Value const& root) {
        matjson::Value const& v = root.contains("user") ? root["user"] : root;
        User u;
        u.id            = static_cast<int>(detail::integer(v, "id"));
        u.username      = detail::str(v, "username");
        u.orbs          = static_cast<int>(detail::integer(v, "orbs"));
        u.loginStreak   = static_cast<int>(detail::integer(v, "loginStreak"));
        u.moderator     = static_cast<int>(detail::integer(v, "moderator"));
        u.plushieCount  = static_cast<int>(detail::integer(v, "plushieCount"));
        u.lastDailyClaim = detail::integer(v, "lastDailyClaim");
        u.discordLinked = detail::boolean(v, "discordLinked");
        u.discordUsername = detail::str(v, "discordUsername");
        u.authenticated = u.id != 0;
        if (v.contains("stats")) {
            u.statCorrect   = static_cast<int>(detail::integer(v["stats"], "correct"));
            u.statIncorrect = static_cast<int>(detail::integer(v["stats"], "incorrect"));
        }
        return u;
    }
};

struct LeaderboardEntry {
    int id = 0;
    std::string username;
    std::string discordUsername;
    bool showDiscordUsernames = false;
    int orbs = 0;
    int totalOrbs = 0;
    int moderator = 0;
    int plushieCount = 0;
    int plushieScore = 0;

    std::string displayName() const {
        if (showDiscordUsernames && !discordUsername.empty()) return discordUsername;
        return username;
    }

    static LeaderboardEntry parse(matjson::Value const& v) {
        LeaderboardEntry e;
        e.id              = static_cast<int>(detail::integer(v, "id"));
        e.username        = detail::str(v, "username");
        e.discordUsername = detail::str(v, "discordUsername");
        e.showDiscordUsernames = detail::boolean(v, "showDiscordUsernames");
        e.orbs            = static_cast<int>(detail::integer(v, "orbs"));
        e.totalOrbs       = static_cast<int>(detail::integer(v, "totalOrbs", e.orbs));
        e.moderator       = static_cast<int>(detail::integer(v, "moderator"));
        e.plushieCount    = static_cast<int>(detail::integer(v, "plushieCount"));
        e.plushieScore    = static_cast<int>(detail::integer(v, "plushieScore"));
        return e;
    }
};

struct Leaderboard {
    std::vector<LeaderboardEntry> orbs;
    std::vector<LeaderboardEntry> plushies;

    static Leaderboard parse(matjson::Value const& root) {
        Leaderboard lb;
        if (root.contains("users")) {
            if (auto a = root["users"].asArray()) for (auto const& v : a.unwrap()) lb.orbs.push_back(LeaderboardEntry::parse(v));
        }
        if (root.contains("plushieUsers")) {
            if (auto a = root["plushieUsers"].asArray()) for (auto const& v : a.unwrap()) lb.plushies.push_back(LeaderboardEntry::parse(v));
        }
        return lb;
    }
};

struct BetEntry {
    std::string marketId;
    int userId = 0;
    std::string username;
    int moderator = 0;
    std::string side;
    int shares = 0;
    int cost = 0;
    std::int64_t timestamp = 0;

    static BetEntry parse(matjson::Value const& v) {
        BetEntry b;
        b.marketId  = detail::str(v, "marketId");
        b.userId    = static_cast<int>(detail::integer(v, "userId"));
        b.username  = detail::str(v, "username");
        b.moderator = static_cast<int>(detail::integer(v, "moderator"));
        b.side      = detail::str(v, "side");
        b.shares    = static_cast<int>(detail::integer(v, "shares"));
        b.cost      = static_cast<int>(detail::integer(v, "cost"));
        b.timestamp = detail::integer(v, "timestamp");
        return b;
    }
};

struct DailyResult {
    bool success = false;
    int reward = 0;
    int newBalance = 0;
    std::string error;
    std::int64_t nextClaim = 0;
};

}
