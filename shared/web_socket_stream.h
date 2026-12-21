#pragma once

// A page's WebSocket (FetchOpcode::WebSocket), carried between the browser and xfetch on
// a stream socket the compositor made: xfetch speaks the WebSocket protocol to the server
// (TLS, the handshake, cookies, the frames), and this stream carries whole messages.
//
// Each message is a kind byte, its payload's length (4 bytes, big-endian) and the payload:
//   'R' request, the compositor's, always first (the browser's end is handed over after it
//       was written): "<ws(s) url>\n<origin>\n<protocols, comma-separated>\n<cookies 0/1>\n"
//   'O' open (xfetch → browser): "<protocol the server chose>\n<extensions>"
//   'T' text (UTF-8) and 'B' binary: a message, either way
//   'C' close: browser → xfetch, "close it": the code (2 bytes, big-endian; 0: none) and a
//       reason; xfetch → browser, "it's closed": a byte 1 if it closed cleanly (else 0),
//       then the code and reason as the server gave them. Nothing follows.
//   'E' failed (xfetch → browser): why, for the log. Nothing follows.

#include <cerrno>
#include <cstdint>
#include <cstring>
#include <optional>
#include <string>
#include <string_view>
#include <sys/socket.h>
#include <unistd.h>

namespace fbx::shared::web_socket {

inline constexpr size_t kMaxMessage = 16u << 20;   // a message's payload, either way
inline constexpr size_t kMaxRequest = 16u << 10;   // the 'R' one
inline constexpr size_t kMaxReason = 123;          // a close frame's reason (RFC 6455: 125 bytes with the code)

inline std::string frame(char kind, std::string_view payload) {
    std::string out;
    out.reserve(5 + payload.size());
    out += kind;
    const auto n = static_cast<uint32_t>(payload.size());
    for (int shift = 24; shift >= 0; shift -= 8) out += static_cast<char>((n >> shift) & 0xff);
    out.append(payload);
    return out;
}

// A close's payload: the code (0: none) and the reason, cut to what a frame can hold.
inline std::string closePayload(uint16_t code, std::string_view reason) {
    std::string out;
    out += static_cast<char>(code >> 8);
    out += static_cast<char>(code & 0xff);
    out.append(reason.substr(0, kMaxReason));
    return out;
}

inline uint16_t closeCode(std::string_view payload) {
    if (payload.size() < 2) return 0;
    return static_cast<uint16_t>((static_cast<uint8_t>(payload[0]) << 8) | static_cast<uint8_t>(payload[1]));
}

// All of it written, waiting as need be (a stream socket, blocking). False if the other
// end has gone.
inline bool writeAll(int fd, std::string_view data) {
    while (!data.empty()) {
        const ssize_t n = ::send(fd, data.data(), data.size(), MSG_NOSIGNAL);
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) return false;
        data.remove_prefix(static_cast<size_t>(n));
    }
    return true;
}

// Messages as they come in, whatever pieces the bytes arrive in.
class Reader {
public:
    struct Message {
        char        kind = 0;
        std::string payload;
    };
    explicit Reader(size_t limit = kMaxMessage) : limit_(limit) {}

    void feed(std::string_view bytes) { buf_.append(bytes); }
    // The next whole message, if it's all here. bad() once one claims to be too long.
    std::optional<Message> next() {
        if (bad_ || buf_.size() - at_ < 5) return std::nullopt;
        const auto* p = reinterpret_cast<const uint8_t*>(buf_.data() + at_);
        const size_t n = (size_t{p[1]} << 24) | (size_t{p[2]} << 16) | (size_t{p[3]} << 8) | p[4];
        if (n > limit_) {
            bad_ = true;
            return std::nullopt;
        }
        if (buf_.size() - at_ < 5 + n) return std::nullopt;
        Message m{static_cast<char>(p[0]), buf_.substr(at_ + 5, n)};
        at_ += 5 + n;
        if (at_ == buf_.size() || at_ > (1u << 16)) {
            buf_.erase(0, at_);
            at_ = 0;
        }
        return m;
    }
    [[nodiscard]] bool bad() const noexcept { return bad_; }

private:
    std::string buf_;
    size_t      at_ = 0;
    size_t      limit_;
    bool        bad_ = false;
};

// Read from `fd` (blocking) until a whole message is in: nothing if the stream ended, or
// broke, or sent one too long first.
inline std::optional<Reader::Message> readMessage(int fd, Reader& r) {
    while (true) {
        if (auto m = r.next()) return m;
        if (r.bad()) return std::nullopt;
        char buf[16384];
        const ssize_t n = ::read(fd, buf, sizeof(buf));
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) return std::nullopt;
        r.feed(std::string_view(buf, static_cast<size_t>(n)));
    }
}

}  // namespace fbx::shared::web_socket
