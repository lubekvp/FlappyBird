#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <string>
#include <vector>

namespace gfx {

constexpr uint32_t rgba(uint8_t r, uint8_t g, uint8_t b, uint8_t a = 255) {
    return (static_cast<uint32_t>(a) << 24) |
           (static_cast<uint32_t>(r) << 16) |
           (static_cast<uint32_t>(g) << 8) |
           static_cast<uint32_t>(b);
}

constexpr uint32_t rgb(uint8_t r, uint8_t g, uint8_t b) {
    return rgba(r, g, b, 255);
}

inline uint32_t lerpColor(uint32_t c1, uint32_t c2, float t) {
    t = std::clamp(t, 0.0f, 1.0f);
    auto r1 = static_cast<float>((c1 >> 16) & 0xFF);
    auto g1 = static_cast<float>((c1 >> 8) & 0xFF);
    auto b1 = static_cast<float>(c1 & 0xFF);
    auto r2 = static_cast<float>((c2 >> 16) & 0xFF);
    auto g2 = static_cast<float>((c2 >> 8) & 0xFF);
    auto b2 = static_cast<float>(c2 & 0xFF);
    return rgb(
        static_cast<uint8_t>(r1 + (r2 - r1) * t),
        static_cast<uint8_t>(g1 + (g2 - g1) * t),
        static_cast<uint8_t>(b1 + (b2 - b1) * t)
    );
}

struct Sprite {
    int width = 0;
    int height = 0;
    std::vector<uint32_t> pixels; // ARGB8888, alpha 0 = transparent
};

class Canvas {
public:
    int width;
    int height;
    std::vector<uint32_t> pixels;

    Canvas(int w, int h) : width(w), height(h), pixels(static_cast<size_t>(w * h), 0xFF000000u) {}

    void clear(uint32_t color) {
        std::fill(pixels.begin(), pixels.end(), color);
    }

    inline void setPixel(int x, int y, uint32_t color) {
        if (x < 0 || x >= width || y < 0 || y >= height) return;
        uint32_t a = (color >> 24) & 0xFF;
        if (a == 0) return;
        if (a == 255) {
            pixels[static_cast<size_t>(y * width + x)] = color;
            return;
        }
        uint32_t dst = pixels[static_cast<size_t>(y * width + x)];
        uint32_t invA = 255 - a;
        uint32_t r = (((color >> 16) & 0xFF) * a + ((dst >> 16) & 0xFF) * invA) / 255;
        uint32_t g = (((color >> 8) & 0xFF) * a + ((dst >> 8) & 0xFF) * invA) / 255;
        uint32_t b = ((color & 0xFF) * a + (dst & 0xFF) * invA) / 255;
        pixels[static_cast<size_t>(y * width + x)] = 0xFF000000u | (r << 16) | (g << 8) | b;
    }

    void fillRect(int x, int y, int w, int h, uint32_t color) {
        if (w <= 0 || h <= 0) return;
        int x0 = std::max(0, x);
        int y0 = std::max(0, y);
        int x1 = std::min(width, x + w);
        int y1 = std::min(height, y + h);
        if (x0 >= x1 || y0 >= y1) return;

        uint32_t a = (color >> 24) & 0xFF;
        if (a == 255) {
            for (int py = y0; py < y1; ++py) {
                uint32_t* row = &pixels[static_cast<size_t>(py * width)];
                std::fill(row + x0, row + x1, color);
            }
        } else if (a > 0) {
            for (int py = y0; py < y1; ++py) {
                for (int px = x0; px < x1; ++px) {
                    setPixel(px, py, color);
                }
            }
        }
    }

    void drawRect(int x, int y, int w, int h, uint32_t color, int thickness = 1) {
        if (w <= 0 || h <= 0 || thickness <= 0) return;
        fillRect(x, y, w, thickness, color);
        fillRect(x, y + h - thickness, w, thickness, color);
        fillRect(x, y, thickness, h, color);
        fillRect(x + w - thickness, y, thickness, h, color);
    }

    void fillRoundedRect(int x, int y, int w, int h, int r, uint32_t color) {
        if (w <= 0 || h <= 0) return;
        r = std::min({r, w / 2, h / 2});
        fillRect(x + r, y, w - 2 * r, h, color);
        fillRect(x, y + r, r, h - 2 * r, color);
        fillRect(x + w - r, y + r, r, h - 2 * r, color);

        int rr = r * r;
        for (int dy = 0; dy < r; ++dy) {
            for (int dx = 0; dx < r; ++dx) {
                int ox = r - dx - 1;
                int oy = r - dy - 1;
                if (ox * ox + oy * oy <= rr) {
                    setPixel(x + dx, y + dy, color);
                    setPixel(x + w - 1 - dx, y + dy, color);
                    setPixel(x + dx, y + h - 1 - dy, color);
                    setPixel(x + w - 1 - dx, y + h - 1 - dy, color);
                }
            }
        }
    }

    void fillVerticalGradient(int x, int y, int w, int h, uint32_t topColor, uint32_t bottomColor) {
        if (w <= 0 || h <= 0) return;
        for (int dy = 0; dy < h; ++dy) {
            float t = (h > 1) ? static_cast<float>(dy) / static_cast<float>(h - 1) : 0.0f;
            fillRect(x, y + dy, w, 1, lerpColor(topColor, bottomColor, t));
        }
    }

    void fillCircle(int cx, int cy, int r, uint32_t color) {
        if (r <= 0) return;
        int rr = r * r;
        for (int dy = -r; dy <= r; ++dy) {
            for (int dx = -r; dx <= r; ++dx) {
                if (dx * dx + dy * dy <= rr) {
                    setPixel(cx + dx, cy + dy, color);
                }
            }
        }
    }

    void drawCircleOutline(int cx, int cy, int r, uint32_t color) {
        if (r <= 0) return;
        int outer = r * r;
        int inner = (r - 1) * (r - 1);
        for (int dy = -r; dy <= r; ++dy) {
            for (int dx = -r; dx <= r; ++dx) {
                int d2 = dx * dx + dy * dy;
                if (d2 <= outer && d2 >= inner) {
                    setPixel(cx + dx, cy + dy, color);
                }
            }
        }
    }

    void drawSprite(const Sprite& sprite, int dstX, int dstY, int scale = 1) {
        for (int sy = 0; sy < sprite.height; ++sy) {
            for (int sx = 0; sx < sprite.width; ++sx) {
                uint32_t c = sprite.pixels[static_cast<size_t>(sy * sprite.width + sx)];
                if ((c >> 24) == 0) continue;
                if (scale == 1) {
                    setPixel(dstX + sx, dstY + sy, c);
                } else {
                    fillRect(dstX + sx * scale, dstY + sy * scale, scale, scale, c);
                }
            }
        }
    }

    // Crisp pixel-art rotated sprite centered at (centerX, centerY)
    void drawSpriteRotated(const Sprite& sprite, float centerX, float centerY, float angleDeg, float scale = 2.0f) {
        constexpr float kPi = 3.14159265358979323846f;
        float rad = angleDeg * (kPi / 180.0f);
        float cosA = std::cos(rad);
        float sinA = std::sin(rad);

        float halfW = sprite.width * 0.5f * scale;
        float halfH = sprite.height * 0.5f * scale;
        int bound = static_cast<int>(std::ceil(std::sqrt(halfW * halfW + halfH * halfH))) + 2;

        int minX = std::max(0, static_cast<int>(std::floor(centerX)) - bound);
        int maxX = std::min(width - 1, static_cast<int>(std::ceil(centerX)) + bound);
        int minY = std::max(0, static_cast<int>(std::floor(centerY)) - bound);
        int maxY = std::min(height - 1, static_cast<int>(std::ceil(centerY)) + bound);

        float invScale = 1.0f / scale;
        float srcHalfW = sprite.width * 0.5f;
        float srcHalfH = sprite.height * 0.5f;

        for (int py = minY; py <= maxY; ++py) {
            float dy = (static_cast<float>(py) + 0.5f) - centerY;
            for (int px = minX; px <= maxX; ++px) {
                float dx = (static_cast<float>(px) + 0.5f) - centerX;
                // Inverse rotation
                float sx = (dx * cosA + dy * sinA) * invScale + srcHalfW;
                float sy = (-dx * sinA + dy * cosA) * invScale + srcHalfH;

                int ix = static_cast<int>(std::floor(sx));
                int iy = static_cast<int>(std::floor(sy));
                if (ix >= 0 && ix < sprite.width && iy >= 0 && iy < sprite.height) {
                    uint32_t c = sprite.pixels[static_cast<size_t>(iy * sprite.width + ix)];
                    if ((c >> 24) != 0) {
                        setPixel(px, py, c);
                    }
                }
            }
        }
    }

    // 5x7 arcade bitmap font
    static const uint8_t* glyph5x7(char c) {
        static const uint8_t kBlank[7] = {0, 0, 0, 0, 0, 0, 0};
        if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
        switch (c) {
            case 'A': { static const uint8_t g[7] = {0x0E,0x11,0x11,0x1F,0x11,0x11,0x11}; return g; }
            case 'B': { static const uint8_t g[7] = {0x1E,0x11,0x11,0x1E,0x11,0x11,0x1E}; return g; }
            case 'C': { static const uint8_t g[7] = {0x0E,0x11,0x10,0x10,0x10,0x11,0x0E}; return g; }
            case 'D': { static const uint8_t g[7] = {0x1E,0x11,0x11,0x11,0x11,0x11,0x1E}; return g; }
            case 'E': { static const uint8_t g[7] = {0x1F,0x10,0x10,0x1E,0x10,0x10,0x1F}; return g; }
            case 'F': { static const uint8_t g[7] = {0x1F,0x10,0x10,0x1E,0x10,0x10,0x10}; return g; }
            case 'G': { static const uint8_t g[7] = {0x0E,0x11,0x10,0x17,0x11,0x11,0x0F}; return g; }
            case 'H': { static const uint8_t g[7] = {0x11,0x11,0x11,0x1F,0x11,0x11,0x11}; return g; }
            case 'I': { static const uint8_t g[7] = {0x0E,0x04,0x04,0x04,0x04,0x04,0x0E}; return g; }
            case 'J': { static const uint8_t g[7] = {0x07,0x02,0x02,0x02,0x12,0x12,0x0C}; return g; }
            case 'K': { static const uint8_t g[7] = {0x11,0x12,0x14,0x18,0x14,0x12,0x11}; return g; }
            case 'L': { static const uint8_t g[7] = {0x10,0x10,0x10,0x10,0x10,0x10,0x1F}; return g; }
            case 'M': { static const uint8_t g[7] = {0x11,0x1B,0x15,0x15,0x11,0x11,0x11}; return g; }
            case 'N': { static const uint8_t g[7] = {0x11,0x19,0x15,0x13,0x11,0x11,0x11}; return g; }
            case 'O': { static const uint8_t g[7] = {0x0E,0x11,0x11,0x11,0x11,0x11,0x0E}; return g; }
            case 'P': { static const uint8_t g[7] = {0x1E,0x11,0x11,0x1E,0x10,0x10,0x10}; return g; }
            case 'Q': { static const uint8_t g[7] = {0x0E,0x11,0x11,0x11,0x15,0x12,0x0D}; return g; }
            case 'R': { static const uint8_t g[7] = {0x1E,0x11,0x11,0x1E,0x14,0x12,0x11}; return g; }
            case 'S': { static const uint8_t g[7] = {0x0F,0x10,0x10,0x0E,0x01,0x01,0x1E}; return g; }
            case 'T': { static const uint8_t g[7] = {0x1F,0x04,0x04,0x04,0x04,0x04,0x04}; return g; }
            case 'U': { static const uint8_t g[7] = {0x11,0x11,0x11,0x11,0x11,0x11,0x0E}; return g; }
            case 'V': { static const uint8_t g[7] = {0x11,0x11,0x11,0x11,0x11,0x0A,0x04}; return g; }
            case 'W': { static const uint8_t g[7] = {0x11,0x11,0x11,0x15,0x15,0x1B,0x11}; return g; }
            case 'X': { static const uint8_t g[7] = {0x11,0x11,0x0A,0x04,0x0A,0x11,0x11}; return g; }
            case 'Y': { static const uint8_t g[7] = {0x11,0x11,0x0A,0x04,0x04,0x04,0x04}; return g; }
            case 'Z': { static const uint8_t g[7] = {0x1F,0x01,0x02,0x04,0x08,0x10,0x1F}; return g; }
            case '0': { static const uint8_t g[7] = {0x0E,0x11,0x13,0x15,0x19,0x11,0x0E}; return g; }
            case '1': { static const uint8_t g[7] = {0x04,0x0C,0x04,0x04,0x04,0x04,0x0E}; return g; }
            case '2': { static const uint8_t g[7] = {0x0E,0x11,0x01,0x06,0x08,0x10,0x1F}; return g; }
            case '3': { static const uint8_t g[7] = {0x1E,0x01,0x01,0x0E,0x01,0x01,0x1E}; return g; }
            case '4': { static const uint8_t g[7] = {0x02,0x06,0x0A,0x12,0x1F,0x02,0x02}; return g; }
            case '5': { static const uint8_t g[7] = {0x1F,0x10,0x1E,0x01,0x01,0x11,0x0E}; return g; }
            case '6': { static const uint8_t g[7] = {0x0E,0x10,0x1E,0x11,0x11,0x11,0x0E}; return g; }
            case '7': { static const uint8_t g[7] = {0x1F,0x01,0x02,0x04,0x08,0x08,0x08}; return g; }
            case '8': { static const uint8_t g[7] = {0x0E,0x11,0x11,0x0E,0x11,0x11,0x0E}; return g; }
            case '9': { static const uint8_t g[7] = {0x0E,0x11,0x11,0x0F,0x01,0x02,0x0C}; return g; }
            case '!': { static const uint8_t g[7] = {0x04,0x04,0x04,0x04,0x04,0x00,0x04}; return g; }
            case ':': { static const uint8_t g[7] = {0x00,0x04,0x04,0x00,0x04,0x04,0x00}; return g; }
            case '.': { static const uint8_t g[7] = {0x00,0x00,0x00,0x00,0x00,0x0C,0x0C}; return g; }
            case '-': { static const uint8_t g[7] = {0x00,0x00,0x00,0x1F,0x00,0x00,0x00}; return g; }
            case '/': { static const uint8_t g[7] = {0x01,0x02,0x02,0x04,0x08,0x08,0x10}; return g; }
            case '[': { static const uint8_t g[7] = {0x0E,0x08,0x08,0x08,0x08,0x08,0x0E}; return g; }
            case ']': { static const uint8_t g[7] = {0x0E,0x02,0x02,0x02,0x02,0x02,0x0E}; return g; }
            case '+': { static const uint8_t g[7] = {0x00,0x04,0x04,0x1F,0x04,0x04,0x00}; return g; }
            default: return kBlank;
        }
    }

    int measureText(const std::string& text, int scale) const {
        if (text.empty()) return 0;
        return static_cast<int>(text.size()) * 6 * scale - scale;
    }

    void drawTextRaw(const std::string& text, int x, int y, int scale, uint32_t color) {
        int curX = x;
        for (char c : text) {
            const uint8_t* g = glyph5x7(c);
            for (int row = 0; row < 7; ++row) {
                uint8_t bits = g[row];
                for (int col = 0; col < 5; ++col) {
                    if (bits & (1 << (4 - col))) {
                        fillRect(curX + col * scale, y + row * scale, scale, scale, color);
                    }
                }
            }
            curX += 6 * scale;
        }
    }

    void drawTextOutlined(const std::string& text, int x, int y, int scale, uint32_t fill, uint32_t outline, int outlinePx = 1) {
        for (int dy = -outlinePx; dy <= outlinePx; ++dy) {
            for (int dx = -outlinePx; dx <= outlinePx; ++dx) {
                if (dx == 0 && dy == 0) continue;
                drawTextRaw(text, x + dx, y + dy, scale, outline);
            }
        }
        // Subtle drop shadow
        drawTextRaw(text, x, y + outlinePx + 1, scale, outline);
        drawTextRaw(text, x, y, scale, fill);
    }

    void drawTextCenteredOutlined(const std::string& text, int centerX, int y, int scale, uint32_t fill, uint32_t outline, int outlinePx = 1) {
        int w = measureText(text, scale);
        drawTextOutlined(text, centerX - w / 2, y, scale, fill, outline, outlinePx);
    }

    bool savePPM(const std::string& path) const {
        std::ofstream out(path, std::ios::binary);
        if (!out) return false;
        out << "P6\n" << width << " " << height << "\n255\n";
        std::vector<uint8_t> rgbBuf(static_cast<size_t>(width * height * 3));
        for (size_t i = 0; i < pixels.size(); ++i) {
            uint32_t p = pixels[i];
            rgbBuf[i * 3 + 0] = static_cast<uint8_t>((p >> 16) & 0xFF);
            rgbBuf[i * 3 + 1] = static_cast<uint8_t>((p >> 8) & 0xFF);
            rgbBuf[i * 3 + 2] = static_cast<uint8_t>(p & 0xFF);
        }
        out.write(reinterpret_cast<const char*>(rgbBuf.data()), static_cast<std::streamsize>(rgbBuf.size()));
        return out.good();
    }
};

} // namespace gfx
