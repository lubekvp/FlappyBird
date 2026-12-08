#pragma once

#include "canvas.hpp"
#include <array>
#include <string>

namespace sprites {

struct BirdPalette {
    uint32_t outline;
    uint32_t highlight;
    uint32_t body;
    uint32_t shade;
    uint32_t wingLight;
    uint32_t wingShade;
    uint32_t beakLight;
    uint32_t beakDark;
    uint32_t eyeWhite;
    uint32_t pupil;
};

inline BirdPalette getBirdPalette(int colorIndex) {
    switch (colorIndex % 3) {
        case 0: // Classic Yellow
            return {
                gfx::rgb(58, 45, 52),    // outline (warm dark brown-black)
                gfx::rgb(254, 240, 120), // highlight
                gfx::rgb(248, 200, 38),  // body
                gfx::rgb(218, 134, 26),  // shade
                gfx::rgb(255, 250, 232), // wingLight
                gfx::rgb(236, 218, 168), // wingShade
                gfx::rgb(247, 98, 56),   // beakLight
                gfx::rgb(216, 60, 36),   // beakDark
                gfx::rgb(255, 255, 255), // eyeWhite
                gfx::rgb(42, 34, 40)     // pupil
            };
        case 1: // Sky Blue
            return {
                gfx::rgb(42, 46, 62),
                gfx::rgb(154, 234, 255),
                gfx::rgb(72, 186, 242),
                gfx::rgb(44, 128, 198),
                gfx::rgb(246, 252, 255),
                gfx::rgb(198, 228, 246),
                gfx::rgb(252, 142, 52),
                gfx::rgb(220, 96, 32),
                gfx::rgb(255, 255, 255),
                gfx::rgb(32, 36, 48)
            };
        default: // Crimson Red
            return {
                gfx::rgb(58, 34, 42),
                gfx::rgb(255, 162, 128),
                gfx::rgb(236, 74, 58),
                gfx::rgb(178, 40, 38),
                gfx::rgb(255, 242, 224),
                gfx::rgb(236, 204, 178),
                gfx::rgb(252, 194, 48),
                gfx::rgb(224, 146, 24),
                gfx::rgb(255, 255, 255),
                gfx::rgb(42, 28, 32)
            };
    }
}

// 3 animation frames: 0 = wings up, 1 = wings mid, 2 = wings down
inline std::array<gfx::Sprite, 3> buildBirdSprites(int colorIndex) {
    const BirdPalette p = getBirdPalette(colorIndex);

    static const char* kFrames[3][12] = {
        // Frame 0: Wing Up
        {
            "......OOOOOOO....",
            "....OOllllOWWO...",
            "...OllbbbbOWWWO..",
            "..OOOOObbbOWWKO..",
            ".OwwwwwObbOWWKO..",
            ".OwwwwyObOOWWWO..",
            "..OOOOObbbOOOOOO.",
            ".ObbbbbbbbOrrrrrO",
            "..OsssssssOOOOOOO",
            "...OssssssOddddO.",
            "....OOssssOOOOO..",
            "......OOOO......."
        },
        // Frame 1: Wing Mid
        {
            "......OOOOOOO....",
            "....OOllllOWWO...",
            "...OllbbbbOWWWO..",
            "..ObbbbbbbOWWKO..",
            ".OOOOOObbbOWWKO..",
            "OwwwwwwObOOWWWO..",
            "OwwwwwyObbOOOOOO.",
            ".OOOOOObbbOrrrrrO",
            "..OsssssssOOOOOOO",
            "...OssssssOddddO.",
            "....OOssssOOOOO..",
            "......OOOO......."
        },
        // Frame 2: Wing Down
        {
            "......OOOOOOO....",
            "....OOllllOWWO...",
            "...OllbbbbOWWWO..",
            "..ObbbbbbbOWWKO..",
            ".ObbbbbbbbOWWKO..",
            ".ObbbbbbbOOWWWO..",
            ".OOOOOObbbOOOOOO.",
            "OwwwwwwObbOrrrrrO",
            "OwwwwwyOssOOOOOOO",
            ".OOOOOOsssOddddO.",
            "....OOssssOOOOO..",
            "......OOOO......."
        }
    };

    std::array<gfx::Sprite, 3> out;
    for (int f = 0; f < 3; ++f) {
        gfx::Sprite& sp = out[f];
        sp.width = 17;
        sp.height = 12;
        sp.pixels.assign(static_cast<size_t>(sp.width * sp.height), 0u);
        for (int y = 0; y < 12; ++y) {
            for (int x = 0; x < 17; ++x) {
                char ch = kFrames[f][y][x];
                uint32_t c = 0u;
                switch (ch) {
                    case 'O': c = p.outline;   break;
                    case 'l': c = p.highlight; break;
                    case 'b': c = p.body;      break;
                    case 's': c = p.shade;     break;
                    case 'w': c = p.wingLight; break;
                    case 'y': c = p.wingShade; break;
                    case 'r': c = p.beakLight; break;
                    case 'd': c = p.beakDark;  break;
                    case 'W': c = p.eyeWhite;  break;
                    case 'K': c = p.pupil;     break;
                    default:  c = 0u;          break;
                }
                sp.pixels[static_cast<size_t>(y * 17 + x)] = c;
            }
        }
    }
    return out;
}

// Draw a classic glossy green Flappy Bird pipe column (with top/bottom cap)
inline void drawPipe(gfx::Canvas& canvas, int x, int gapY, int gapHeight, int groundY) {
    constexpr int kBodyW = 52;
    constexpr int kCapW = 56;
    constexpr int kCapH = 24;
    constexpr int kCapOverhang = (kCapW - kBodyW) / 2;

    const uint32_t kOutline   = gfx::rgb(52, 56, 44);
    const uint32_t kHighlight = gfx::rgb(166, 232, 92);
    const uint32_t kBright    = gfx::rgb(138, 214, 72);
    const uint32_t kMid       = gfx::rgb(115, 191, 46);
    const uint32_t kDark      = gfx::rgb(85, 152, 34);
    const uint32_t kDeep      = gfx::rgb(66, 122, 26);

    auto drawColumnBands = [&](int bx, int by, int bw, int bh) {
        if (bh <= 0) return;
        // Fill base mid green
        canvas.fillRect(bx, by, bw, bh, kMid);
        // Glossy vertical lighting bands (classic arcade cylinder look)
        canvas.fillRect(bx + 2, by, 4, bh, kBright);
        canvas.fillRect(bx + 6, by, 6, bh, kHighlight);
        canvas.fillRect(bx + 12, by, 2, bh, kBright);
        canvas.fillRect(bx + 16, by, 2, bh, kHighlight);
        canvas.fillRect(bx + bw - 14, by, 6, bh, kDark);
        canvas.fillRect(bx + bw - 8, by, 6, bh, kDeep);
        // Left & right dark outlines
        canvas.fillRect(bx, by, 2, bh, kOutline);
        canvas.fillRect(bx + bw - 2, by, 2, bh, kOutline);
    };

    auto drawCap = [&](int cx, int cy) {
        drawColumnBands(cx, cy, kCapW, kCapH);
        // Top & bottom borders of cap
        canvas.fillRect(cx, cy, kCapW, 2, kOutline);
        canvas.fillRect(cx, cy + kCapH - 2, kCapW, 2, kOutline);
        // Subtle inner specular highlight along top edge of cap
        canvas.fillRect(cx + 2, cy + 2, kCapW - 4, 2, kHighlight);
        // Subtle bottom inner shadow of cap
        canvas.fillRect(cx + 2, cy + kCapH - 4, kCapW - 4, 2, kDark);
    };

    // --- Upper pipe ---
    int topCapY = gapY - kCapH;
    int topBodyH = topCapY;
    if (topBodyH > 0) {
        drawColumnBands(x, 0, kBodyW, topBodyH);
        // Cast shadow directly above top cap lip
        canvas.fillRect(x + 2, topCapY - 3, kBodyW - 4, 3, kDeep);
    }
    drawCap(x - kCapOverhang, topCapY);

    // --- Lower pipe ---
    int botCapY = gapY + gapHeight;
    int botBodyY = botCapY + kCapH;
    int botBodyH = groundY - botBodyY;
    if (botBodyH > 0) {
        drawColumnBands(x, botBodyY, kBodyW, botBodyH);
        // Cast shadow directly beneath bottom cap lip
        canvas.fillRect(x + 2, botBodyY, kBodyW - 4, 3, kDeep);
    }
    drawCap(x - kCapOverhang, botCapY);
}

// Draw scrolling sky, clouds, distant city skyline, and bushes
inline void drawBackground(gfx::Canvas& canvas, float scrollDist, bool nightMode, int groundY) {
    // Sky gradient
    if (!nightMode) {
        canvas.fillVerticalGradient(0, 0, canvas.width, groundY,
            gfx::rgb(78, 192, 202), gfx::rgb(138, 224, 224));
    } else {
        canvas.fillVerticalGradient(0, 0, canvas.width, groundY,
            gfx::rgb(18, 42, 68), gfx::rgb(42, 92, 120));
        // Subtle twinkling stars
        const int starCoords[][2] = {
            {24, 32}, {68, 56}, {112, 24}, {158, 68}, {204, 38},
            {252, 52}, {44, 102}, {132, 96}, {226, 94}, {270, 22},
            {88, 18}, {182, 14}
        };
        for (size_t i = 0; i < sizeof(starCoords) / sizeof(starCoords[0]); ++i) {
            int sx = starCoords[i][0];
            int sy = starCoords[i][1];
            uint32_t sc = (i % 3 == 0) ? gfx::rgb(255, 250, 210) : gfx::rgb(190, 220, 245);
            canvas.fillRect(sx, sy, 2, 2, sc);
        }
        // Crescent moon
        canvas.fillCircle(238, 64, 16, gfx::rgb(252, 246, 206));
        canvas.fillCircle(244, 60, 14, gfx::rgb(24, 54, 82));
    }

    // Parallax fluffy clouds
    uint32_t cloudMain  = nightMode ? gfx::rgb(64, 110, 134) : gfx::rgb(236, 250, 244);
    uint32_t cloudShade = nightMode ? gfx::rgb(52, 94, 118)  : gfx::rgb(214, 240, 232);
    int cloudSpan = 144;
    int cloudOffset = static_cast<int>(scrollDist * 0.12f) % cloudSpan;
    int cloudBaseY = groundY - 76;
    canvas.fillRect(0, cloudBaseY + 12, canvas.width, 64, cloudMain);
    for (int x = -cloudOffset - cloudSpan; x < canvas.width + cloudSpan; x += cloudSpan) {
        canvas.fillCircle(x + 22, cloudBaseY + 14, 22, cloudMain);
        canvas.fillCircle(x + 52, cloudBaseY + 6,  26, cloudMain);
        canvas.fillCircle(x + 86, cloudBaseY + 12, 22, cloudMain);
        canvas.fillCircle(x + 118, cloudBaseY + 18, 20, cloudMain);
        // Subtle lower tint
        canvas.fillCircle(x + 52, cloudBaseY + 26, 20, cloudShade);
        canvas.fillCircle(x + 118, cloudBaseY + 30, 18, cloudShade);
    }

    // Parallax city skyline silhouettes
    uint32_t bldgBody   = nightMode ? gfx::rgb(34, 72, 92)  : gfx::rgb(198, 234, 212);
    uint32_t bldgShade  = nightMode ? gfx::rgb(26, 58, 76)  : gfx::rgb(176, 220, 194);
    uint32_t bldgWindow = nightMode ? gfx::rgb(246, 218, 120) : gfx::rgb(228, 246, 236);

    struct Bldg { int x, w, h; };
    const Bldg bldgs[] = {
        {0, 28, 56}, {32, 22, 42}, {58, 30, 68}, {92, 24, 48}, {120, 20, 38}
    };
    int citySpan = 144;
    int cityOffset = static_cast<int>(scrollDist * 0.25f) % citySpan;
    for (int tile = -cityOffset - citySpan; tile < canvas.width + citySpan; tile += citySpan) {
        for (const auto& b : bldgs) {
            int bx = tile + b.x;
            int by = groundY - 24 - b.h;
            canvas.fillRect(bx, by, b.w, b.h + 24, bldgBody);
            canvas.fillRect(bx + b.w - 5, by, 5, b.h + 24, bldgShade);
            // Tiny windows
            for (int wy = by + 6; wy < groundY - 30; wy += 9) {
                for (int wx = bx + 4; wx < bx + b.w - 8; wx += 7) {
                    canvas.fillRect(wx, wy, 4, 5, bldgWindow);
                }
            }
        }
    }

    // Foreground bushes strip right above the ground
    uint32_t bushLight = nightMode ? gfx::rgb(44, 118, 76) : gfx::rgb(122, 210, 108);
    uint32_t bushMid   = nightMode ? gfx::rgb(34, 96, 62)  : gfx::rgb(96, 186, 86);
    int bushSpan = 96;
    int bushOffset = static_cast<int>(scrollDist * 0.45f) % bushSpan;
    canvas.fillRect(0, groundY - 18, canvas.width, 18, bushMid);
    for (int x = -bushOffset - bushSpan; x < canvas.width + bushSpan; x += bushSpan) {
        canvas.fillCircle(x + 14, groundY - 14, 16, bushLight);
        canvas.fillCircle(x + 36, groundY - 18, 19, bushLight);
        canvas.fillCircle(x + 60, groundY - 13, 15, bushLight);
        canvas.fillCircle(x + 82, groundY - 16, 17, bushLight);
        canvas.fillCircle(x + 24, groundY - 6,  14, bushMid);
        canvas.fillCircle(x + 70, groundY - 5,  14, bushMid);
    }
}

// Draw scrolling classic Flappy Bird striped ground
inline void drawGround(gfx::Canvas& canvas, float scrollDist, int groundY) {
    const uint32_t kOutline    = gfx::rgb(64, 56, 44);
    const uint32_t kGrassTop   = gfx::rgb(166, 232, 92);
    const uint32_t kGrassLight = gfx::rgb(115, 206, 66);
    const uint32_t kGrassDark  = gfx::rgb(85, 166, 48);
    const uint32_t kDirtBorder = gfx::rgb(186, 162, 104);
    const uint32_t kDirtMain   = gfx::rgb(222, 216, 149);
    const uint32_t kDirtShade  = gfx::rgb(208, 198, 130);

    int h = canvas.height - groundY;
    // Top border
    canvas.fillRect(0, groundY, canvas.width, 2, kOutline);
    // Grass top sheen
    canvas.fillRect(0, groundY + 2, canvas.width, 2, kGrassTop);
    // Grass chevron band (12px tall)
    int grassY = groundY + 4;
    int grassH = 12;
    canvas.fillRect(0, grassY, canvas.width, grassH, kGrassLight);

    int stripeW = 24;
    int offset = static_cast<int>(scrollDist) % stripeW;
    for (int py = 0; py < grassH; ++py) {
        for (int px = 0; px < canvas.width; ++px) {
            int phase = (px + offset + py) % stripeW;
            if (phase < 0) phase += stripeW;
            if (phase < 12) {
                canvas.setPixel(px, grassY + py, kGrassDark);
            }
        }
    }

    // Bottom edge of grass
    canvas.fillRect(0, grassY + grassH, canvas.width, 2, kOutline);
    canvas.fillRect(0, grassY + grassH + 2, canvas.width, 3, kDirtBorder);

    // Sandy dirt area with subtle horizontal texture
    int dirtY = grassY + grassH + 5;
    int dirtH = h - (dirtY - groundY);
    if (dirtH > 0) {
        canvas.fillRect(0, dirtY, canvas.width, dirtH, kDirtMain);
        for (int py = dirtY + 8; py < canvas.height; py += 14) {
            canvas.fillRect(0, py, canvas.width, 2, kDirtShade);
        }
    }
}

// Draw shiny medal inside Game Over panel (0=none, 1=bronze, 2=silver, 3=gold, 4=platinum)
inline void drawMedal(gfx::Canvas& canvas, int cx, int cy, int tier, float animTime) {
    if (tier <= 0) {
        // Empty recessed medal slot
        canvas.fillCircle(cx, cy, 20, gfx::rgb(200, 188, 128));
        canvas.drawCircleOutline(cx, cy, 20, gfx::rgb(176, 162, 106));
        return;
    }

    uint32_t outer = 0, main = 0, hi = 0, rim = 0;
    switch (tier) {
        case 1: // Bronze
            outer = gfx::rgb(142, 76, 36);
            main  = gfx::rgb(206, 124, 62);
            hi    = gfx::rgb(242, 174, 108);
            rim   = gfx::rgb(172, 96, 46);
            break;
        case 2: // Silver
            outer = gfx::rgb(118, 126, 138);
            main  = gfx::rgb(196, 206, 218);
            hi    = gfx::rgb(242, 248, 255);
            rim   = gfx::rgb(156, 166, 178);
            break;
        case 3: // Gold
            outer = gfx::rgb(168, 118, 22);
            main  = gfx::rgb(246, 198, 46);
            hi    = gfx::rgb(255, 244, 146);
            rim   = gfx::rgb(212, 156, 28);
            break;
        default: // Platinum
            outer = gfx::rgb(112, 142, 164);
            main  = gfx::rgb(226, 244, 255);
            hi    = gfx::rgb(255, 255, 255);
            rim   = gfx::rgb(166, 206, 232);
            break;
    }

    canvas.fillCircle(cx, cy, 21, outer);
    canvas.fillCircle(cx, cy, 19, main);
    canvas.drawCircleOutline(cx, cy, 15, rim);
    // Diagonal highlight gleam
    canvas.fillCircle(cx - 6, cy - 6, 5, hi);
    // Star in center
    canvas.fillRect(cx - 1, cy - 7, 3, 15, hi);
    canvas.fillRect(cx - 7, cy - 1, 15, 3, hi);
    canvas.fillRect(cx - 4, cy - 4, 9, 9, main);
    canvas.fillRect(cx - 2, cy - 2, 5, 5, hi);

    // Animated sparkle twinkles
    int phase = static_cast<int>(animTime * 4.0f) % 4;
    const int sxOff[4] = {-12, 11, -9, 13};
    const int syOff[4] = {-11, -8, 10, 9};
    int sx = cx + sxOff[phase];
    int sy = cy + syOff[phase];
    canvas.fillRect(sx - 3, sy, 7, 1, gfx::rgb(255, 255, 255));
    canvas.fillRect(sx, sy - 3, 1, 7, gfx::rgb(255, 255, 255));
}

} // namespace sprites
