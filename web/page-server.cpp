// Tiny page server for the local demo: serves one folder on 127.0.0.1, nothing else.
// Usage: page-server FOLDER PORT
#include <arpa/inet.h>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <netinet/in.h>
#include <sstream>
#include <string>
#include <sys/socket.h>
#include <sys/time.h>
#include <thread>
#include <unistd.h>

static std::string g_root;

static bool send_all(int s, const char* data, size_t size)
{
    while (size > 0) {
        const ssize_t n = send(s, data, size, 0);
        if (n <= 0) {
            return false;
        }
        data += n;
        size -= static_cast<size_t>(n);
    }
    return true;
}

static const char* kind_of(const std::string& path)
{
    const auto ends = [&](const char* ext) { const size_t n = strlen(ext); return path.size() > n && path.compare(path.size() - n, n, ext) == 0; };
    if (ends(".html")) { return "text/html; charset=utf-8"; }
    if (ends(".js")) { return "text/javascript; charset=utf-8"; }
    if (ends(".wasm")) { return "application/wasm"; }
    return "application/octet-stream";
}

static void reply(int s, const char* status, const char* kind, const std::string& body, bool head)
{
    std::ostringstream h;
    h << "HTTP/1.1 " << status << "\r\nContent-Type: " << kind << "\r\nContent-Length: " << body.size() << "\r\nCache-Control: no-cache\r\nConnection: close\r\n\r\n";
    const std::string header = h.str();
    if (send_all(s, header.data(), header.size()) && !head) {
        send_all(s, body.data(), body.size());
    }
}

static void serve(int s)
{
    timeval limit {20, 0};
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &limit, sizeof(limit));
    setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, &limit, sizeof(limit));
    std::string req;
    char buf[4096];
    while (req.find("\r\n\r\n") == std::string::npos && req.size() < 32768) {
        const ssize_t n = recv(s, buf, sizeof(buf), 0);
        if (n <= 0) {
            break;
        }
        req.append(buf, static_cast<size_t>(n));
    }
    std::istringstream line(req);
    std::string method;
    std::string path;
    line >> method >> path;
    path = path.substr(0, path.find('?'));
    const bool head = method == "HEAD";
    if (path == "/") {
        path = "/index.html";
    }
    if ((method != "GET" && !head) || path.empty() || path[0] != '/' || path.find("..") != std::string::npos || path.find('%') != std::string::npos) {
        reply(s, "400 Bad Request", "text/plain", "bad request", head);
    }
    else if (std::ifstream file(g_root + path, std::ios::binary); file && path.back() != '/') {
        std::ostringstream body;
        body << file.rdbuf();
        reply(s, "200 OK", kind_of(path), body.str(), head);
    }
    else {
        reply(s, "404 Not Found", "text/plain", "not found", head);
    }
    shutdown(s, SHUT_RDWR);
    close(s);
}

int main(int argc, char** argv)
{
    if (argc != 3) {
        fprintf(stderr, "usage: page-server FOLDER PORT\n");
        return 2;
    }
    signal(SIGPIPE, SIG_IGN);
    g_root = argv[1];
    const int l = socket(AF_INET, SOCK_STREAM, 0);
    int on = 1;
    setsockopt(l, SOL_SOCKET, SO_REUSEADDR, &on, sizeof(on));
    sockaddr_in a {};
    a.sin_family = AF_INET;
    a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    a.sin_port = htons(static_cast<unsigned short>(atoi(argv[2])));
    if (l < 0 || bind(l, reinterpret_cast<sockaddr*>(&a), sizeof(a)) != 0 || listen(l, 32) != 0) {
        perror("page-server");
        return 1;
    }
    while (true) {
        const int s = accept(l, nullptr, nullptr);
        if (s >= 0) {
            std::thread(serve, s).detach();
        }
    }
}
