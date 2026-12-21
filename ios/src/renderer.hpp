#pragma once

#include "core.hpp"
#include "localization.hpp"

#include <algorithm>
#include <array>
#include <string>
#include <vector>

class Renderer {
public:
    Renderer() : pixels_(kScreenWidth * kScreenHeight, 0x0d1020) {}

    const Pixel *pixels() const { return pixels_.data(); }

    void clear(Pixel color = 0x0d1020) {
        std::fill(pixels_.begin(), pixels_.end(), color);
    }

    void pixel(int x, int y, Pixel color) {
        if (x < 0 || y < 0 || x >= kScreenWidth || y >= kScreenHeight) return;
        pixels_[y * kScreenWidth + x] = color;
    }

    void rect(int x, int y, int width, int height, Pixel color) {
        const int left = std::max(0, x);
        const int top = std::max(0, y);
        const int right = std::min(kScreenWidth, x + width);
        const int bottom = std::min(kScreenHeight, y + height);
        if (left >= right || top >= bottom) return;
        for (int row = top; row < bottom; ++row) {
            std::fill(pixels_.begin() + row * kScreenWidth + left,
                      pixels_.begin() + row * kScreenWidth + right, color);
        }
    }

    void block(int x, int y, int width, int height, Pixel color) {
        const int unit = std::min(width, height);
        const int border = std::max(1, unit / 14);
        const int bevel = std::max(1, unit / 12);
        rect(x, y, width, height, 0x080a14);
        rect(x + border, y + border, width - border * 2, height - border * 2, color);
        rect(x + border, y + border, width - border * 2, bevel, shade(color, true));
        rect(x + border, y + border, bevel, height - border * 2, shade(color, true));
        rect(x + border, y + height - border - bevel, width - border * 2, bevel, shade(color, false));
        rect(x + width - border - bevel, y + border, bevel, height - border * 2, shade(color, false));
    }

    int textWidth(const std::string &value, int scale) const {
        const std::string translated = ui::translate(value);
        int width = 0;
        for (std::size_t offset = 0; offset < translated.size();) {
            const std::uint32_t cp = ui::nextCodepoint(translated, offset);
            width += (cp < 128 ? 6 : 8) * scale;
        }
        return width - scale;
    }

    void text(const std::string &value, int x, int y, int scale, Pixel color) {
        const ui::Cutout cutout = ui::cutout();
        if (cutout.active() && value == "8BIT" && y == 29 && scale == 2) {
            const int rightWidth = kScreenWidth - static_cast<int>(cutout.rightStart);
            x = static_cast<int>(cutout.rightStart) + (rightWidth - textWidth(value, scale)) / 2;
            y = cutout.tagCenterY() - (7 * scale) / 2;
        }
        if (cutout.active() && y == 20 && scale == 4) {
            const int leftWidth = static_cast<int>(cutout.leftWidth);
            const int top = 30;
            if (ui::japanese()) {
                const std::string title = ui::translate(value);
                int titleScale = 3;
                while (titleScale > 2 && textWidth(title, titleScale) > leftWidth - 36) {
                    --titleScale;
                }
                text(title, (leftWidth - textWidth(title, titleScale)) / 2, top, titleScale, color);
                return;
            }
            if (value.rfind("PIXEL ", 0) == 0) {
                const std::string first = "PIXEL";
                const std::string second = value.substr(6);
                int titleScale = 3;
                while (titleScale > 2 &&
                       std::max(textWidth(first, titleScale), textWidth(second, titleScale)) >
                           leftWidth - 36) {
                    --titleScale;
                }
                const int gap = 2 * titleScale;
                text(first, (leftWidth - textWidth(first, titleScale)) / 2, top, titleScale, color);
                text(second, (leftWidth - textWidth(second, titleScale)) / 2,
                     top + 7 * titleScale + gap, titleScale, color);
                return;
            }
        }
        const std::string translated = ui::translate(value);
        int cursor = x;
        for (std::size_t offset = 0; offset < translated.size();) {
            const std::uint32_t cp = ui::nextCodepoint(translated, offset);
            const char c = cp < 128 && cp >= 'a' && cp <= 'z'
                ? static_cast<char>(cp - 'a' + 'A') : static_cast<char>(cp);
            const Glyph glyph = cp < 128 ? glyphFor(c) : ui::japaneseGlyph(cp);
            const int columns = cp < 128 ? 5 : 7;
            for (int row = 0; row < 7; ++row) {
                for (int column = 0; column < columns; ++column) {
                    if (glyph[row] & (1 << (columns - 1 - column))) {
                        rect(cursor + column * scale, y + row * scale, scale, scale, color);
                    }
                }
            }
            cursor += (cp < 128 ? 6 : 8) * scale;
        }
    }

    void textCentered(const std::string &value, int x, int y, int width, int scale, Pixel color) {
        text(value, x + (width - textWidth(value, scale)) / 2, y, scale, color);
    }

    void icon32(const std::uint32_t *icon, int x, int y, int scale) {
        for (int row = 0; row < 32; ++row) {
            for (int column = 0; column < 32; ++column) {
                const std::uint32_t value = icon[row * 32 + column];
                if ((value >> 24) == 0) continue;
                rect(x + column * scale, y + row * scale, scale, scale, value & 0xffffff);
            }
        }
    }

    void overlay(const std::string &title, const std::string &subtitle, Pixel color,
                 Bounds board) {
        const int width = std::min(388, std::max(160, board.width - 32));
        const int left = board.left + (board.width - width) / 2;
        const int top = board.top + (board.height - 126) / 2;
        rect(left, top, width, 126, 0x080a14);
        rect(left + 4, top + 4, width - 8, 118, 0x5c668e);
        rect(left + 8, top + 8, width - 16, 110, 0x11162a);
        textCentered(title, left + 8, top + 28, width - 16, 4, color);
        textCentered(subtitle, left + 8, top + 80, width - 16, 2, 0xf4f4f4);
    }

private:
    using Glyph = ui::Glyph;

    static Glyph glyphFor(char c) {
        switch (c) {
            case '0': return {14, 17, 19, 21, 25, 17, 14};
            case '1': return {4, 12, 4, 4, 4, 4, 14};
            case '2': return {14, 17, 1, 2, 4, 8, 31};
            case '3': return {30, 1, 1, 14, 1, 1, 30};
            case '4': return {2, 6, 10, 18, 31, 2, 2};
            case '5': return {31, 16, 16, 30, 1, 1, 30};
            case '6': return {14, 16, 16, 30, 17, 17, 14};
            case '7': return {31, 1, 2, 4, 8, 8, 8};
            case '8': return {14, 17, 17, 14, 17, 17, 14};
            case '9': return {14, 17, 17, 15, 1, 1, 14};
            case 'A': return {14, 17, 17, 31, 17, 17, 17};
            case 'B': return {30, 17, 17, 30, 17, 17, 30};
            case 'C': return {14, 17, 16, 16, 16, 17, 14};
            case 'D': return {30, 17, 17, 17, 17, 17, 30};
            case 'E': return {31, 16, 16, 30, 16, 16, 31};
            case 'F': return {31, 16, 16, 30, 16, 16, 16};
            case 'G': return {14, 17, 16, 23, 17, 17, 15};
            case 'H': return {17, 17, 17, 31, 17, 17, 17};
            case 'I': return {14, 4, 4, 4, 4, 4, 14};
            case 'J': return {7, 2, 2, 2, 18, 18, 12};
            case 'K': return {17, 18, 20, 24, 20, 18, 17};
            case 'L': return {16, 16, 16, 16, 16, 16, 31};
            case 'M': return {17, 27, 21, 21, 17, 17, 17};
            case 'N': return {17, 25, 21, 19, 17, 17, 17};
            case 'O': return {14, 17, 17, 17, 17, 17, 14};
            case 'P': return {30, 17, 17, 30, 16, 16, 16};
            case 'Q': return {14, 17, 17, 17, 21, 18, 13};
            case 'R': return {30, 17, 17, 30, 20, 18, 17};
            case 'S': return {15, 16, 16, 14, 1, 1, 30};
            case 'T': return {31, 4, 4, 4, 4, 4, 4};
            case 'U': return {17, 17, 17, 17, 17, 17, 14};
            case 'V': return {17, 17, 17, 17, 17, 10, 4};
            case 'W': return {17, 17, 17, 21, 21, 21, 10};
            case 'X': return {17, 17, 10, 4, 10, 17, 17};
            case 'Y': return {17, 17, 10, 4, 4, 4, 4};
            case 'Z': return {31, 1, 2, 4, 8, 16, 31};
            case '-': return {0, 0, 0, 31, 0, 0, 0};
            case '.': return {0, 0, 0, 0, 0, 12, 12};
            case ':': return {0, 12, 12, 0, 12, 12, 0};
            case '/': return {1, 2, 2, 4, 8, 8, 16};
            default: return {0, 0, 0, 0, 0, 0, 0};
        }
    }

    std::vector<Pixel> pixels_;
};
