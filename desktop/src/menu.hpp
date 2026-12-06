#pragma once

#include "brand.hpp"
#include "core.hpp"
#include "renderer.hpp"
#include "icons.hpp"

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
                const int top = 100 + candidateRow * 245;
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
        renderer.text(brand::kWordmark, 30, 22, 5, 0xf1d34a);
        renderer.text(brand::kTagline, 470, 45, 2, 0x8994bd);
        static constexpr const std::uint32_t *icons[] = {
            launcher_icons::kIcon0, launcher_icons::kIcon2, launcher_icons::kIcon1,
            launcher_icons::kIcon3, launcher_icons::kIcon4, launcher_icons::kIcon5
        };
        static constexpr const char *const *labels = brand::kLabels;
        for (int i = 0; i < 6; ++i) {
            const int column = i % 3;
            const int row = i / 3;
            const int left = 30 + column * 230;
            const int top = 100 + row * 245;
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
