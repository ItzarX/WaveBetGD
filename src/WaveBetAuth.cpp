#ifdef _WIN32
    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif
    #include <winsock2.h>
    #pragma comment(lib, "ws2_32.lib")
    using sock_t = SOCKET;
    using socklen_compat = int;
    static int sockClose(sock_t s) { return ::closesocket(s); }
#else
    #include <sys/socket.h>
    #include <netinet/in.h>
    #include <arpa/inet.h>
    #include <unistd.h>
    #include <sys/time.h>
    using sock_t = int;
    using socklen_compat = socklen_t;
    static constexpr sock_t INVALID_SOCKET = -1;
    static int sockClose(sock_t s) { return ::close(s); }
#endif

#include "WaveBetAuth.hpp"
#include "WaveBetAPI.hpp"

#include <Geode/Geode.hpp>
#include <Geode/utils/web.hpp>

#include <atomic>
#include <chrono>
#include <cstdint>
#include <optional>
#include <string>
#include <thread>

using namespace geode::prelude;
namespace web = geode::utils::web;

namespace wavebet::auth {

namespace {

std::atomic<bool> g_inProgress{false};

constexpr int kTimeoutSeconds = 300;

std::string urlDecode(std::string const& s) {
    auto hex = [](char c) -> int {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'a' && c <= 'f') return c - 'a' + 10;
        if (c >= 'A' && c <= 'F') return c - 'A' + 10;
        return -1;
    };
    std::string out;
    out.reserve(s.size());
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '%' && i + 2 < s.size()) {
            int h = hex(s[i + 1]);
            int l = hex(s[i + 2]);
            if (h >= 0 && l >= 0) {
                out.push_back(static_cast<char>(h * 16 + l));
                i += 2;
                continue;
            }
        }
        out.push_back(s[i] == '+' ? ' ' : s[i]);
    }
    return out;
}

std::optional<std::string> queryParam(std::string const& query, std::string const& key) {
    size_t pos = 0;
    while (pos <= query.size()) {
        size_t amp = query.find('&', pos);
        std::string pair = query.substr(pos, amp == std::string::npos ? std::string::npos : amp - pos);
        size_t eq = pair.find('=');
        std::string k = eq == std::string::npos ? pair : pair.substr(0, eq);
        if (k == key) {
            return urlDecode(eq == std::string::npos ? std::string{} : pair.substr(eq + 1));
        }
        if (amp == std::string::npos) break;
        pos = amp + 1;
    }
    return std::nullopt;
}

std::string queryOf(std::string const& request) {
    size_t sp1 = request.find(' ');
    if (sp1 == std::string::npos) return {};
    size_t sp2 = request.find(' ', sp1 + 1);
    if (sp2 == std::string::npos) return {};
    std::string target = request.substr(sp1 + 1, sp2 - sp1 - 1);
    size_t q = target.find('?');
    return q == std::string::npos ? std::string{} : target.substr(q + 1);
}

void respond(sock_t client, std::string const& title, std::string const& body) {
    std::string html =
        "<!doctype html><html><head><meta charset=\"utf-8\"><title>WaveBet</title></head>"
        "<body><h1>" + title + "</h1><p>" + body + "</p></body></html>";
    std::string resp =
        "HTTP/1.1 200 OK\r\nContent-Type: text/html; charset=utf-8\r\n"
        "Content-Length: " + std::to_string(html.size()) + "\r\nConnection: close\r\n\r\n" + html;
    ::send(client, resp.data(), static_cast<int>(resp.size()), 0);
}

struct Outcome {
    bool resolved = false;
    bool ok = false;
    std::string token;
    std::string error;
};

Outcome handleClient(sock_t client) {
#ifdef _WIN32
    DWORD tv = 5000;
    ::setsockopt(client, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char*>(&tv), sizeof(tv));
#else
    timeval tv{5, 0};
    ::setsockopt(client, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
#endif

    std::string request;
    char buf[2048];
    for (int i = 0; i < 4 && request.find("\r\n") == std::string::npos; ++i) {
        int n = ::recv(client, buf, static_cast<int>(sizeof(buf)), 0);
        if (n <= 0) break;
        request.append(buf, n);
    }

    std::string query = queryOf(request);
    Outcome out;
    if (auto token = queryParam(query, "token"); token && !token->empty()) {
        out.resolved = true;
        out.ok = true;
        out.token = *token;
        respond(client, "You're signed in!", "Return to Geometry Dash. WaveBet is connected.");
    } else if (auto err = queryParam(query, "error")) {
        out.resolved = true;
        out.ok = false;
        out.error = *err == "banned" ? "This account is banned."
                  : *err == "discord-email-unverified" ? "Verify your Discord email, then try again."
                  : "Discord login failed. Please try again.";
        respond(client, "Login failed", "You can close this tab and try again from the game.");
    } else {
        respond(client, "WaveBet", "Waiting for sign-in...");
    }
    return out;
}

}

bool isLoginInProgress() {
    return g_inProgress.load();
}

void startLogin(std::function<void(bool, std::string)> onDone) {
    if (g_inProgress.exchange(true)) {
        onDone(false, "A login is already in progress.");
        return;
    }

    auto fail = [&onDone](std::string msg) {
        g_inProgress.store(false);
        onDone(false, std::move(msg));
    };

#ifdef _WIN32
    WSADATA wsa;
    if (::WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        fail("Couldn't start the local login listener.");
        return;
    }
#endif

    sock_t listenSock = ::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (listenSock == INVALID_SOCKET) {
#ifdef _WIN32
        ::WSACleanup();
#endif
        fail("Couldn't open a local socket for login.");
        return;
    }

    int reuse = 1;
    ::setsockopt(listenSock, SOL_SOCKET, SO_REUSEADDR,
                 reinterpret_cast<const char*>(&reuse), sizeof(reuse));

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    addr.sin_port = 0;

    if (::bind(listenSock, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) != 0 ||
        ::listen(listenSock, 4) != 0) {
        sockClose(listenSock);
#ifdef _WIN32
        ::WSACleanup();
#endif
        fail("Couldn't start the local login listener.");
        return;
    }

    socklen_compat len = sizeof(addr);
    if (::getsockname(listenSock, reinterpret_cast<sockaddr*>(&addr), &len) != 0) {
        sockClose(listenSock);
#ifdef _WIN32
        ::WSACleanup();
#endif
        fail("Couldn't determine the local login port.");
        return;
    }
    int port = ntohs(addr.sin_port);

    std::string url = API::get().baseUrl() +
        "/api/wt/discord/start?mode=login&return=loopback&port=" + std::to_string(port);
    web::openLinkInBrowser(url);

    std::thread([listenSock, onDone = std::move(onDone)]() mutable {
        auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(kTimeoutSeconds);
        Outcome result;

        while (std::chrono::steady_clock::now() < deadline) {
            fd_set rfds;
            FD_ZERO(&rfds);
            FD_SET(listenSock, &rfds);
            timeval tv{1, 0};
            int r = ::select(static_cast<int>(listenSock) + 1, &rfds, nullptr, nullptr, &tv);
            if (r < 0) break;
            if (r == 0) continue;

            sock_t client = ::accept(listenSock, nullptr, nullptr);
            if (client == INVALID_SOCKET) continue;

            Outcome o = handleClient(client);
            sockClose(client);
            if (o.resolved) {
                result = o;
                break;
            }
        }

        sockClose(listenSock);
#ifdef _WIN32
        ::WSACleanup();
#endif

        queueInMainThread([onDone = std::move(onDone), result = std::move(result)]() mutable {
            g_inProgress.store(false);
            if (!result.resolved) {
                onDone(false, "Login timed out. Please try again.");
                return;
            }
            if (!result.ok) {
                onDone(false, result.error.empty() ? "Discord login failed." : result.error);
                return;
            }
            Mod::get()->setSettingValue<std::string>("auth-token", result.token);
            if (Mod::get()->getSettingValue<std::string>("auth-token") != result.token) {
                onDone(false, "Signed in, but couldn't save the token.");
                return;
            }
            onDone(true, "Signed in with Discord!");
        });
    }).detach();
}

}
