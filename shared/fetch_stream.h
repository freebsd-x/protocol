#pragma once

// A script's request answered as it arrives (kFetchStream): the stream socket xfetch
// makes and hands over with its reply, once the response's headers are in. Its messages
// are framed as a WebSocket stream's are (web_socket_stream.h: a kind byte, the payload's
// length, the payload), all from xfetch:
//   'H' head, always first: "<final url>\n<content type>\n<n>\n" and then n bytes of
//       response headers ("name: value\r\n"; never Set-Cookie), as a whole answer's body
//       begins
//   'D' data: the body's next bytes (kMaxData at most a message)
//   'E' end: all of it has come. Nothing follows.
//   'F' failed part-way: why, for the log. Nothing follows.
// A stream that ends without 'E' or 'F' failed too. The reader closing its end stops the
// transfer.

#include "web_socket_stream.h"

namespace fbx::shared::fetch_stream {

inline constexpr size_t kMaxData = 64u << 10;   // a 'D' message's payload
inline constexpr size_t kMaxHead = 1u << 20;    // the 'H' one (headers are held to less)

using web_socket::frame;
using web_socket::Reader;
using web_socket::readMessage;

// `data` as 'D' messages, appended to `out`.
inline void appendData(std::string& out, std::string_view data) {
    while (!data.empty()) {
        const size_t n = data.size() < kMaxData ? data.size() : kMaxData;
        out += frame('D', data.substr(0, n));
        data.remove_prefix(n);
    }
}

}  // namespace fbx::shared::fetch_stream
