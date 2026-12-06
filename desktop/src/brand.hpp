#pragma once

// All user-visible names live here so the games share one identity.

namespace brand {
constexpr const char *kTitle = u8"像素方块厅";
constexpr const char *kWordmark = "PIXELBLOCK";
constexpr const char *kTagline = "6 PIXEL GAMES";
constexpr const char *kWindowName = "pixelblock";
constexpr const char *kWindowClass = "Pixelblock";
constexpr const char *kErrorName = "Pixelblock";
constexpr const char *kLabels[6] = {
    "BLOCKS", "BREAKER", "SNAKE", "RACING", "CRATES", "AIR FIGHT"
};
constexpr const char *kGameTitles[6] = {
    "PIXEL BLOCKS", "PIXEL BREAKER", "PIXEL SNAKE",
    "PIXEL RACING", "PIXEL CRATES", "PIXEL AIR FIGHT"
};
}  // namespace brand
