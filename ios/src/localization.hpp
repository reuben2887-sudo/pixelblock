#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>

namespace ui {

using Glyph = std::array<std::uint8_t, 7>;

}  // namespace ui

#include "katakana_font.hpp"

namespace ui {

inline bool &japaneseFlag() {
    static bool enabled = false;
    return enabled;
}

inline void setJapanese(bool enabled) { japaneseFlag() = enabled; }
inline bool japanese() { return japaneseFlag(); }

struct Cutout {
    float leftWidth = 0.0f;
    float rightStart = 0.0f;
    float height = 0.0f;
    bool island = false;

    bool active() const { return rightStart > leftWidth + 20.0f && height > 0.0f; }
    int tagScale() const { return island ? 4 : 2; }
    int tagTop() const { return island ? 24 : 50; }
    int tagCenterY() const { return tagTop() + 8 * tagScale(); }
};

inline Cutout &cutoutState() {
    static Cutout state;
    return state;
}

inline void setCutout(float leftWidth, float rightStart, float height, bool island = false) {
    cutoutState() = {leftWidth, rightStart, height, island};
}

inline Cutout cutout() { return cutoutState(); }

inline std::uint32_t nextCodepoint(const std::string &value, std::size_t &offset) {
    const auto first = static_cast<std::uint8_t>(value[offset++]);
    if (first < 0x80) return first;
    if ((first & 0xe0) == 0xc0 && offset < value.size()) {
        const auto second = static_cast<std::uint8_t>(value[offset++]);
        return ((first & 0x1f) << 6) | (second & 0x3f);
    }
    if ((first & 0xf0) == 0xe0 && offset + 1 < value.size()) {
        const auto second = static_cast<std::uint8_t>(value[offset++]);
        const auto third = static_cast<std::uint8_t>(value[offset++]);
        return ((first & 0x0f) << 12) | ((second & 0x3f) << 6) | (third & 0x3f);
    }
    return first;
}

inline std::string translate(const std::string &value) {
    if (!japanese()) return value;
    static constexpr std::pair<const char *, const char *> entries[] = {
        {"PIXELBLOCK", u8"ピクセルブロック"}, {"6 PIXEL GAMES", u8"6 ゲーム"},
        {"BLOCKS", u8"テトリス"}, {"BREAKER", u8"ブレイカー"},
        {"SNAKE", u8"スネーク"}, {"RACING", u8"レーシング"},
        {"CRATES", u8"ソコバン"}, {"AIR FIGHT", u8"エアファイト"},
        {"PIXEL BLOCKS", u8"テトリス"}, {"PIXEL BREAKER", u8"ブレイカー"},
        {"PIXEL SNAKE", u8"スネーク"}, {"PIXEL RACING", u8"レーシング"},
        {"PIXEL CRATES", u8"ソコバン"}, {"PIXEL AIR FIGHT", u8"エアファイト"},
        {"SCORE", u8"スコア"}, {"BEST", u8"ベスト"}, {"LINES", u8"ライン"},
        {"LEVEL", u8"レベル"}, {"NEXT", u8"ネクスト"}, {"LIVES", u8"ライフ"},
        {"BRICKS", u8"レンガ"}, {"LENGTH", u8"ナガサ"}, {"SPEED", u8"スピード"},
        {"POSITION", u8"ポジション"},
        {"MOVES", u8"イドウ"}, {"PUSHES", u8"オス"}, {"GOALS", u8"ゴール"},
        {"ARROWS/WASD", u8"カーソル/WASD"}, {"DRIVE", u8"ドライブ"},
        {"MOVE", u8"イドウ"}, {"AUTO FIRE", u8"オートファイア"},
        {"UP/X ROTATE", u8"カイテン"}, {"SPACE DROP", u8"ハードドロップ"},
        {"DOWN SOFT DROP", u8"ソフトドロップ"}, {"ARROWS MOVE", u8"カーソル イドウ"},
        {"SPACE LAUNCH", u8"SPACE スタート"}, {"Z UNDO", u8"Z モドス"},
        {"ENTER NEXT", u8"ENTER ツギヘ"}, {"READY", u8"レディー"},
        {"PRESS SPACE", u8"SPACE スタート"}, {"PRESS R TO RESTART", u8"R リスタート"},
        {"PRESS R TO PLAY AGAIN", u8"R モウイチド"}, {"PRESS ENTER", u8"ENTER ツギヘ"},
        {"PAUSED", u8"ポーズ"}, {"PRESS P", u8"P ポーズ"}, {"PRESS B", u8"B ポーズ"},
        {"TAP B", u8"B モドル"}, {"GAME OVER", u8"ゲームオーバー"},
        {"ALL 12 CLEAR", u8"12 クリア"}, {"ALL 108 CLEAR", u8"108 クリア"},
        {"LEVEL CLEAR", u8"レベルクリア"}, {"MENU", u8"メニュー"},
    };
    for (const auto &entry : entries) {
        if (value == entry.first) return entry.second;
    }
    if (value.rfind("LEVEL ", 0) == 0) return u8"レベル " + value.substr(6);

    static constexpr std::pair<const char *, const char *> footers[] = {
        {"CLICK A CARD OR PRESS ENTER  ", u8"カード センタク  ENTER スタート  "},
        {"ESC MENU  P PAUSE  R RESTART  ", u8"ESC メニュー  P ポーズ  R リスタート  "},
        {"TAP A CARD OR USE A  ", u8"カード センタク  A スタート  "},
        {"TAP A CARD OR PRESS A  ", u8"カード センタク  A スタート  "},
        {"MENU  B PAUSE  R RESTART  ", u8"B ポーズ  R リスタート  "},
    };
    for (const auto &entry : footers) {
        const std::string prefix = entry.first;
        if (value.rfind(prefix, 0) != 0) continue;
        const std::string suffix = value.substr(prefix.size());
        if (suffix == "M SOUND ON") return std::string(entry.second) + u8"M オン";
        if (suffix == "M SOUND OFF") return std::string(entry.second) + u8"M オフ";
    }
    return value;
}

}  // namespace ui
