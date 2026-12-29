#pragma once

// What the Browser says it is, the same to a site's server (xfetch's User-Agent) and to
// its pages' scripts (navigator.userAgent, xweb). A site may compare the two.

namespace fbx::shared {

inline constexpr char kWebUserAgent[] = "Mozilla/5.0 (X11; FreeBSD amd64) AppleWebKit/537.36 (KHTML, like Gecko) xweb/1.0";

}  // namespace fbx::shared
