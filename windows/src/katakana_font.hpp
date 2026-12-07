#pragma once

namespace ui {

inline Glyph japaneseGlyph(std::uint32_t cp) {
    switch (cp) {
        case 0x30a1: return {127, 27, 30, 24, 16, 48, 32}; // ァ
        case 0x30a2: return {127, 3, 30, 24, 24, 48, 32}; // ア
        case 0x30a3: return {3, 7, 12, 124, 12, 12, 12}; // ィ
        case 0x30a4: return {3, 6, 28, 124, 12, 12, 12}; // イ
        case 0x30a6: return {16, 126, 102, 70, 4, 12, 16}; // ウ
        case 0x30a8: return {127, 8, 8, 8, 8, 127, 0}; // エ
        case 0x30aa: return {4, 63, 63, 12, 52, 100, 12}; // オ
        case 0x30ab: return {8, 63, 63, 25, 17, 51, 102}; // カ
        case 0x30ac: return {3, 26, 126, 18, 18, 54, 108}; // ガ
        case 0x30ad: return {24, 30, 120, 15, 126, 12, 12}; // キ
        case 0x30ae: return {3, 30, 124, 26, 126, 8, 8}; // ギ
        case 0x30af: return {24, 30, 54, 100, 12, 24, 48}; // ク
        case 0x30b0: return {3, 30, 62, 102, 12, 24, 48}; // グ
        case 0x30b1: return {16, 63, 63, 100, 12, 24, 16}; // ケ
        case 0x30b2: return {3, 18, 62, 108, 12, 24, 16}; // ゲ
        case 0x30b3: return {127, 3, 3, 3, 3, 127, 127}; // コ
        case 0x30b4: return {6, 124, 124, 4, 4, 124, 124}; // ゴ
        case 0x30b5: return {54, 118, 127, 54, 4, 12, 8}; // サ
        case 0x30b6: return {7, 54, 126, 52, 4, 12, 24}; // ザ
        case 0x30b7: return {48, 24, 97, 35, 6, 28, 48}; // シ
        case 0x30b8: return {19, 18, 96, 34, 6, 24, 48}; // ジ
        case 0x30b9: return {62, 6, 4, 12, 30, 51, 99}; // ス
        case 0x30ba: return {3, 62, 4, 12, 28, 54, 98}; // ズ
        case 0x30bb: return {16, 19, 127, 114, 16, 16, 31}; // セ
        case 0x30bc: return {3, 18, 62, 118, 20, 16, 30}; // ゼ
        case 0x30bd: return {99, 99, 50, 6, 4, 28, 16}; // ソ
        case 0x30be: return {3, 66, 102, 38, 12, 24, 16}; // ゾ
        case 0x30bf: return {24, 30, 54, 124, 12, 28, 48}; // タ
        case 0x30c0: return {3, 30, 54, 118, 12, 28, 48}; // ダ
        case 0x30c1: return {62, 60, 13, 127, 8, 24, 48}; // チ
        case 0x30c2: return {60, 59, 26, 126, 8, 16, 48}; // ヂ
        case 0x30c3: return {25, 107, 42, 6, 12, 24, 16}; // ッ
        case 0x30c4: return {25, 107, 42, 2, 4, 28, 16}; // ツ
        case 0x30c5: return {3, 18, 106, 34, 4, 12, 16}; // ヅ
        case 0x30c6: return {62, 0, 127, 12, 8, 24, 48}; // テ
        case 0x30c7: return {3, 60, 0, 126, 8, 16, 48}; // デ
        case 0x30c8: return {32, 32, 56, 62, 34, 32, 32}; // ト
        case 0x30c9: return {38, 36, 48, 60, 36, 32, 32}; // ド
        case 0x30ca: return {8, 8, 127, 8, 8, 24, 48}; // ナ
        case 0x30cb: return {62, 0, 0, 0, 127, 127, 0}; // ニ
        case 0x30cd: return {8, 62, 6, 12, 123, 9, 8}; // ネ
        case 0x30ce: return {6, 6, 4, 12, 24, 48, 96}; // ノ
        case 0x30cf: return {20, 22, 50, 35, 99, 65, 0}; // ハ
        case 0x30d0: return {3, 20, 54, 34, 34, 99, 0}; // バ
        case 0x30d1: return {3, 23, 20, 54, 34, 99, 67}; // パ
        case 0x30d2: return {96, 70, 124, 96, 64, 98, 62}; // ヒ
        case 0x30d3: return {6, 68, 92, 112, 64, 64, 124}; // ビ
        case 0x30d4: return {70, 70, 124, 112, 64, 64, 124}; // ピ
        case 0x30d5: return {127, 3, 2, 6, 12, 56, 48}; // フ
        case 0x30d6: return {3, 126, 6, 6, 12, 24, 48}; // ブ
        case 0x30d7: return {3, 127, 6, 6, 12, 24, 48}; // プ
        case 0x30d8: return {0, 24, 60, 102, 3, 1, 0}; // ヘ
        case 0x30d9: return {3, 26, 60, 102, 3, 1, 0}; // ベ
        case 0x30da: return {2, 26, 60, 102, 3, 1, 0}; // ペ
        case 0x30db: return {8, 127, 60, 42, 107, 73, 24}; // ホ
        case 0x30dc: return {11, 10, 126, 8, 42, 73, 24}; // ボ
        case 0x30dd: return {3, 11, 126, 8, 42, 73, 24}; // ポ
        case 0x30de: return {127, 2, 38, 28, 12, 4, 0}; // マ
        case 0x30df: return {56, 14, 32, 60, 0, 120, 12}; // ミ
        case 0x30e0: return {24, 24, 16, 22, 50, 127, 97}; // ム
        case 0x30e1: return {2, 34, 62, 12, 30, 51, 96}; // メ
        case 0x30e2: return {62, 24, 24, 127, 24, 24, 15}; // モ
        case 0x30e4: return {48, 63, 123, 22, 24, 8, 8}; // ヤ
        case 0x30e5: return {0, 62, 6, 6, 6, 127, 0}; // ュ
        case 0x30e6: return {0, 62, 6, 6, 6, 127, 0}; // ユ
        case 0x30e7: return {126, 6, 6, 126, 2, 126, 126}; // ョ
        case 0x30e8: return {126, 2, 6, 126, 2, 126, 126}; // ヨ
        case 0x30e9: return {60, 0, 126, 6, 4, 24, 48}; // ラ
        case 0x30ea: return {34, 34, 34, 34, 6, 12, 8}; // リ
        case 0x30eb: return {60, 52, 52, 45, 46, 100, 0}; // ル
        case 0x30ec: return {64, 64, 64, 70, 76, 120, 96}; // レ
        case 0x30ed: return {127, 99, 65, 65, 65, 127, 127}; // ロ
        case 0x30ef: return {127, 99, 67, 2, 6, 28, 24}; // ワ
        case 0x30f3: return {96, 48, 19, 2, 14, 56, 112}; // ン
        case 0x30fc: return {0, 0, 127, 127, 0, 0, 0}; // ー
        default: return {};
    }
}

}  // namespace ui
