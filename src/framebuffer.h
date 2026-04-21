#pragma once
#include "types.h"
#include <cstring>

// ============================================================
// Software Framebuffer — all rendering done manually
// ============================================================

class Framebuffer {
public:
    uint32_t pixels[SCREEN_W * SCREEN_H];
    int width, height;

    Framebuffer() : width(SCREEN_W), height(SCREEN_H) {
        clear(Colors::Black);
    }

    void clear(Color c) {
        uint32_t val = packColor(c);
        for (int i = 0; i < width * height; i++)
            pixels[i] = val;
    }

    void putPixel(int x, int y, Color c) {
        if (x >= 0 && x < width && y >= 0 && y < height) {
            if (c.a == 255) {
                pixels[y * width + x] = packColor(c);
            } else if (c.a > 0) {
                // Alpha blend
                uint32_t dst = pixels[y * width + x];
                uint8_t dr = (dst >> 16) & 0xFF;
                uint8_t dg = (dst >> 8) & 0xFF;
                uint8_t db = dst & 0xFF;
                float a = c.a / 255.0f;
                uint8_t r = (uint8_t)(c.r * a + dr * (1 - a));
                uint8_t g = (uint8_t)(c.g * a + dg * (1 - a));
                uint8_t b = (uint8_t)(c.b * a + db * (1 - a));
                pixels[y * width + x] = (255u << 24) | (r << 16) | (g << 8) | b;
            }
        }
    }

    void fillRect(int x, int y, int w, int h, Color c) {
        int x0 = std::max(0, x);
        int y0 = std::max(0, y);
        int x1 = std::min(width, x + w);
        int y1 = std::min(height, y + h);
        for (int py = y0; py < y1; py++)
            for (int px = x0; px < x1; px++)
                putPixel(px, py, c);
    }

    void drawRect(int x, int y, int w, int h, Color c) {
        for (int px = x; px < x + w; px++) {
            putPixel(px, y, c);
            putPixel(px, y + h - 1, c);
        }
        for (int py = y; py < y + h; py++) {
            putPixel(x, py, c);
            putPixel(x + w - 1, py, c);
        }
    }

    void drawLine(int x0, int y0, int x1, int y1, Color c) {
        int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
        int dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
        int err = dx + dy;
        while (true) {
            putPixel(x0, y0, c);
            if (x0 == x1 && y0 == y1) break;
            int e2 = 2 * err;
            if (e2 >= dy) { err += dy; x0 += sx; }
            if (e2 <= dx) { err += dx; y0 += sy; }
        }
    }

    void fillCircle(int cx, int cy, int r, Color c) {
        for (int y = -r; y <= r; y++)
            for (int x = -r; x <= r; x++)
                if (x * x + y * y <= r * r)
                    putPixel(cx + x, cy + y, c);
    }

    void drawCircle(int cx, int cy, int r, Color c) {
        int x = r, y = 0, err = 1 - r;
        while (x >= y) {
            putPixel(cx + x, cy + y, c);
            putPixel(cx - x, cy + y, c);
            putPixel(cx + x, cy - y, c);
            putPixel(cx - x, cy - y, c);
            putPixel(cx + y, cy + x, c);
            putPixel(cx - y, cy + x, c);
            putPixel(cx + y, cy - x, c);
            putPixel(cx - y, cy - x, c);
            y++;
            if (err < 0) {
                err += 2 * y + 1;
            } else {
                x--;
                err += 2 * (y - x) + 1;
            }
        }
    }

    // Draw a filled triangle (for decorative elements)
    void fillTriangle(int x0, int y0, int x1, int y1, int x2, int y2, Color c) {
        int minY = std::max(0, std::min({y0, y1, y2}));
        int maxY = std::min(height - 1, std::max({y0, y1, y2}));
        for (int y = minY; y <= maxY; y++) {
            int minX = width, maxX = 0;
            auto scanEdge = [&](int ax, int ay, int bx, int by) {
                if ((ay <= y && by > y) || (by <= y && ay > y)) {
                    int x = ax + (y - ay) * (bx - ax) / (by - ay);
                    minX = std::min(minX, x);
                    maxX = std::max(maxX, x);
                }
            };
            scanEdge(x0, y0, x1, y1);
            scanEdge(x1, y1, x2, y2);
            scanEdge(x2, y2, x0, y0);
            minX = std::max(0, minX);
            maxX = std::min(width - 1, maxX);
            for (int x = minX; x <= maxX; x++)
                putPixel(x, y, c);
        }
    }

    // Simple 5x7 bitmap font rendering
    void drawChar(int x, int y, char ch, Color c, int scale = 1);
    void drawText(int x, int y, const char* text, Color c, int scale = 1);

private:
    static uint32_t packColor(Color c) {
        return (c.a << 24) | (c.r << 16) | (c.g << 8) | c.b;
    }
};
