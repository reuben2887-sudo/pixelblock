#pragma once

#include "brand.hpp"
#include "core.hpp"
#include "renderer.hpp"
#include "icons.hpp"

#include <algorithm>
#include <array>

class Menu {
public:
    int update(const Input &input) {
        const int column = selected_ % 3;
        const int row = selected_ / 3;
        int nextColumn = column;
        int nextRow = row;
        if (input.leftPressed()) nextColumn = (column + 2) % 3;
        if (input.rightPressed()) nextColumn = (column + 1) % 3;
        if (input.upPressed()) nextRow = (row + 1) % 2;
        if (input.downPressed()) nextRow = (row + 1) % 2;
        selected_ = nextRow * 3 + nextColumn;

        if (input.mouseClick) {
            for (int candidate = 0; candidate < 6; ++candidate) {
                const int candidateColumn = candidate % 3;
                const int candidateRow = candidate / 3;
                const int left = 30 + candidateColumn * 230;
                const int top = 110 + candidateRow * 245;
                if (input.mouseX >= left && input.mouseX < left + 200 &&
                    input.mouseY >= top && input.mouseY < top + 190) {
                    selected_ = candidate;
                    return selected_;
                }
            }
        }
        return input.confirmPressed() ? selected_ : -1;
    }

    void render(Renderer &renderer) const {
        renderer.clear();
        for (int i = 0; i < 24; ++i) {
            renderer.rect((i * 137 + 17) % kScreenWidth, (i * 83 + 11) % kScreenHeight,
                          2, 2, 0x252c4b);
        }
        const ui::Cutout cutout = ui::cutout();
        if (cutout.active()) {
            const bool ja = ui::japanese();
            const char *wordLines[2] = {ja ? u8"ピクセル" : "PIXEL",
                                        ja ? u8"ブロック" : "BLOCKS"};
            const char *tagLines[2] = {ja ? u8"6" : "6 PIXEL",
                                       ja ? u8"ゲーム" : "GAMES"};
            const int leftWidth = static_cast<int>(cutout.leftWidth);
            const int rightWidth = kScreenWidth - static_cast<int>(cutout.rightStart);

            int wordScale = cutout.island ? 5 : 3;
            while (wordScale > 2 &&
                   std::max(renderer.textWidth(wordLines[0], wordScale),
                            renderer.textWidth(wordLines[1], wordScale)) > leftWidth - 24) {
                --wordScale;
            }
            const int wordTop = cutout.island ? 18 : 40;
            const int wordGap = 2 * wordScale;
            for (int line = 0; line < 2; ++line) {
                const int lineWidth = renderer.textWidth(wordLines[line], wordScale);
                renderer.text(wordLines[line], (leftWidth - lineWidth) / 2,
                              wordTop + line * (7 * wordScale + wordGap),
                              wordScale, 0xf1d34a);
            }

            int tagScale = cutout.tagScale();
            while (tagScale > 2 &&
                   std::max(renderer.textWidth(tagLines[0], tagScale),
                            renderer.textWidth(tagLines[1], tagScale)) > rightWidth - 24) {
                --tagScale;
            }
            const int tagTop = cutout.tagTop();
            const int tagGap = 2 * tagScale;
            for (int line = 0; line < 2; ++line) {
                const int lineWidth = renderer.textWidth(tagLines[line], tagScale);
                renderer.text(tagLines[line],
                              static_cast<int>(cutout.rightStart) +
                                  (rightWidth - lineWidth) / 2,
                              tagTop + line * (7 * tagScale + tagGap),
                              tagScale, 0x8994bd);
            }
        } else {
            renderer.text(brand::kWordmark, 30, 22, 5, 0xf1d34a);
            renderer.text(brand::kTagline, 470, 45, 2, 0x8994bd);
        }
        static constexpr const std::uint32_t *icons[] = {
            launcher_icons::kIcon0, launcher_icons::kIcon2, launcher_icons::kIcon1,
            launcher_icons::kIcon3, launcher_icons::kIcon4, launcher_icons::kIcon5
        };
        static constexpr const char *const *labels = brand::kLabels;
        for (int i = 0; i < 6; ++i) {
            const int column = i % 3;
            const int row = i / 3;
            const int left = 30 + column * 230;
            const int top = 110 + row * 245;
            const bool selected = i == selected_;
            renderer.rect(left, top, 200, 190, selected ? 0xf1d34a : 0x5c668e);
            renderer.rect(left + 3, top + 3, 194, 184, selected ? 0x1a2139 : 0x11162a);
            renderer.icon32(icons[i], left + 68, top + 24, 2);
            renderer.textCentered(labels[i], left, top + 118, 200, 2,
                                  selected ? 0xf4e99b : 0xbec6df);
        }
    }

private:
    int selected_ = 0;
};
