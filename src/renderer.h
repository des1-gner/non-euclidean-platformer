#pragma once
#include "types.h"
#include "framebuffer.h"
#include "player.h"
#include "level.h"
#include <cmath>

// ============================================================
// Renderer — draws the non-Euclidean world
// ============================================================

class Renderer {
public:
    float time;
    Vec2 camera;
    float screenShake;

    Renderer() : time(0), screenShake(0) {}

    void update(float dt) {
        time += dt;
        if (screenShake > 0) screenShake -= dt * 4.0f;
    }

    void updateCamera(const Player& player, const Room& room) {
        float targetX = player.pos.x - SCREEN_W / 2.0f;
        float targetY = player.pos.y - SCREEN_H / 2.0f - 50;

        // Smooth camera follow
        camera.x += (targetX - camera.x) * 0.08f;
        camera.y += (targetY - camera.y) * 0.08f;

        // Clamp to room bounds
        float maxX = room.width * TILE_SIZE - SCREEN_W;
        float maxY = room.height * TILE_SIZE - SCREEN_H;
        camera.x = std::max(0.0f, std::min(camera.x, maxX));
        camera.y = std::max(0.0f, std::min(camera.y, maxY));

        // Screen shake
        if (screenShake > 0) {
            camera.x += sinf(time * 50) * screenShake * 4;
            camera.y += cosf(time * 60) * screenShake * 3;
        }
    }

    void render(Framebuffer& fb, const Level& level, const Player& player,
                const std::vector<Particle>& particles) {
        const Room& room = level.rooms[level.activeRoom];

        // Background
        drawBackground(fb, room);

        // Background decorations (parallax stars)
        drawStars(fb, room);

        // Tiles
        drawTiles(fb, room);

        // Portals (animated)
        drawPortals(fb, room);

        // Particles
        for (const auto& p : particles) {
            if (p.alive()) {
                int px = (int)(p.pos.x - camera.x);
                int py = (int)(p.pos.y - camera.y);
                Color c = p.color;
                c.a = (uint8_t)(std::max(0.0f, p.life / p.maxLife) * 255);
                fb.fillCircle(px, py, (int)p.size, c);
            }
        }

        // Player
        player.draw(fb, camera);

        // HUD
        drawHUD(fb, player, room);

        // Room transition overlay for "bigger inside" rooms
        if (room.scaleInside > 1.0f) {
            drawBiggerInsideEffect(fb, room);
        }
    }

private:
    void drawBackground(Framebuffer& fb, const Room& room) {
        // Gradient background
        for (int y = 0; y < SCREEN_H; y++) {
            float t = (float)y / SCREEN_H;
            Color c = Color::lerp(room.bgColor, Colors::Void, t);
            for (int x = 0; x < SCREEN_W; x++)
                fb.putPixel(x, y, c);
        }
    }

    void drawStars(Framebuffer& fb, const Room& room) {
        // Parallax star field
        unsigned int seed = room.id * 12345;
        for (int i = 0; i < 80; i++) {
            seed = seed * 1103515245 + 12345;
            float sx = (float)(seed % 2000) - camera.x * 0.1f;
            seed = seed * 1103515245 + 12345;
            float sy = (float)(seed % 1500) - camera.y * 0.05f;

            // Wrap stars
            sx = fmodf(sx, (float)SCREEN_W);
            sy = fmodf(sy, (float)SCREEN_H);
            if (sx < 0) sx += SCREEN_W;
            if (sy < 0) sy += SCREEN_H;

            float twinkle = sinf(time * 2.0f + i * 0.7f) * 0.3f + 0.7f;
            uint8_t brightness = (uint8_t)(twinkle * 180);
            Color starColor(brightness, brightness, (uint8_t)(brightness + 40));
            fb.putPixel((int)sx, (int)sy, starColor);
            if (i % 5 == 0) {
                fb.putPixel((int)sx + 1, (int)sy, Color(brightness / 2, brightness / 2, brightness / 2));
                fb.putPixel((int)sx, (int)sy + 1, Color(brightness / 2, brightness / 2, brightness / 2));
            }
        }
    }

    void drawTiles(Framebuffer& fb, const Room& room) {
        // Only draw visible tiles
        int startTX = std::max(0, (int)(camera.x / TILE_SIZE));
        int startTY = std::max(0, (int)(camera.y / TILE_SIZE));
        int endTX = std::min(room.width, (int)((camera.x + SCREEN_W) / TILE_SIZE) + 1);
        int endTY = std::min(room.height, (int)((camera.y + SCREEN_H) / TILE_SIZE) + 1);

        for (int ty = startTY; ty < endTY; ty++) {
            for (int tx = startTX; tx < endTX; tx++) {
                TileType tile = room.getTile(tx, ty);
                if (tile == TileType::Empty) continue;

                int sx = (int)(tx * TILE_SIZE - camera.x);
                int sy = (int)(ty * TILE_SIZE - camera.y);
                int ts = (int)TILE_SIZE;

                switch (tile) {
                case TileType::Solid:
                    drawSolidTile(fb, sx, sy, ts, room.tileColor, tx, ty, room);
                    break;
                case TileType::Platform:
                    drawPlatformTile(fb, sx, sy, ts, room.tileColor);
                    break;
                case TileType::Spike:
                    drawSpikeTile(fb, sx, sy, ts);
                    break;
                case TileType::Gem:
                    drawGemTile(fb, sx, sy, ts);
                    break;
                case TileType::PortalA:
                    drawPortalTile(fb, sx, sy, ts, Colors::PortalBlue);
                    break;
                case TileType::PortalB:
                    drawPortalTile(fb, sx, sy, ts, Colors::PortalOrange);
                    break;
                case TileType::Exit:
                    drawExitTile(fb, sx, sy, ts);
                    break;
                default:
                    break;
                }
            }
        }
    }

    void drawSolidTile(Framebuffer& fb, int x, int y, int s,
                       Color base, int tx, int ty, const Room& room) {
        fb.fillRect(x, y, s, s, base);

        // Top edge highlight if exposed
        if (room.getTile(tx, ty - 1) == TileType::Empty ||
            room.getTile(tx, ty - 1) == TileType::Gem) {
            Color highlight(
                (uint8_t)std::min(255, base.r + 40),
                (uint8_t)std::min(255, base.g + 40),
                (uint8_t)std::min(255, base.b + 40)
            );
            fb.fillRect(x, y, s, 3, highlight);

            // Grass-like tufts
            if ((tx + ty * 7) % 3 == 0) {
                Color grass(50, (uint8_t)(base.g + 60), 50);
                fb.fillRect(x + 4, y - 2, 2, 3, grass);
                fb.fillRect(x + 12, y - 3, 2, 4, grass);
                fb.fillRect(x + 24, y - 2, 2, 3, grass);
            }
        }

        // Subtle grid lines
        Color dark(
            (uint8_t)(base.r * 0.7f),
            (uint8_t)(base.g * 0.7f),
            (uint8_t)(base.b * 0.7f)
        );
        fb.drawLine(x + s - 1, y, x + s - 1, y + s - 1, dark);
        fb.drawLine(x, y + s - 1, x + s - 1, y + s - 1, dark);
    }

    void drawPlatformTile(Framebuffer& fb, int x, int y, int s, Color base) {
        Color top(
            (uint8_t)std::min(255, base.r + 50),
            (uint8_t)std::min(255, base.g + 50),
            (uint8_t)std::min(255, base.b + 50)
        );
        fb.fillRect(x, y, s, 6, top);
        // Dashed underside
        for (int i = 0; i < s; i += 4) {
            fb.fillRect(x + i, y + 6, 2, 2, base);
        }
    }

    void drawSpikeTile(Framebuffer& fb, int x, int y, int s) {
        Color spike = Colors::Red;
        int triW = s / 3;
        for (int i = 0; i < 3; i++) {
            int bx = x + i * triW;
            fb.fillTriangle(
                bx, y + s,
                bx + triW / 2, y + s / 3,
                bx + triW, y + s,
                spike
            );
        }
    }

    void drawGemTile(Framebuffer& fb, int x, int y, int s) {
        int cx = x + s / 2;
        int cy = y + s / 2;
        float bob = sinf(time * 3.0f + x * 0.1f) * 3;
        cy += (int)bob;

        // Diamond shape
        float glow = sinf(time * 4.0f + x * 0.2f) * 0.3f + 0.7f;
        Color gemColor(
            (uint8_t)(240 * glow),
            (uint8_t)(220 * glow),
            (uint8_t)(60 * glow)
        );

        fb.fillTriangle(cx, cy - 8, cx - 6, cy, cx + 6, cy, gemColor);
        fb.fillTriangle(cx - 6, cy, cx, cy + 8, cx + 6, cy, gemColor);

        // Sparkle
        Color sparkle(255, 255, 200, (uint8_t)(glow * 150));
        fb.putPixel(cx - 2, cy - 3, sparkle);
        fb.putPixel(cx + 3, cy + 1, sparkle);
    }

    void drawPortalTile(Framebuffer& fb, int x, int y, int s, Color base) {
        int cx = x + s / 2;
        int cy = y + s / 2;

        // Swirling portal effect
        for (int ring = 12; ring > 2; ring -= 2) {
            float phase = time * 3.0f + ring * 0.5f;
            float wobble = sinf(phase) * 2;
            Color ringColor = base;
            float intensity = (float)ring / 12.0f;
            ringColor.a = (uint8_t)(intensity * 180);
            fb.drawCircle(cx + (int)wobble, cy, ring, ringColor);
        }

        // Bright center
        Color bright(
            (uint8_t)std::min(255, base.r + 100),
            (uint8_t)std::min(255, base.g + 100),
            (uint8_t)std::min(255, base.b + 100)
        );
        fb.fillCircle(cx, cy, 3, bright);
    }

    void drawExitTile(Framebuffer& fb, int x, int y, int s) {
        int cx = x + s / 2;
        int cy = y + s / 2;

        // Pulsing golden exit
        float pulse = sinf(time * 2.0f) * 0.3f + 0.7f;
        Color exitColor(
            (uint8_t)(255 * pulse),
            (uint8_t)(200 * pulse),
            (uint8_t)(50 * pulse)
        );

        for (int ring = 14; ring > 0; ring -= 3) {
            float phase = time * 2.0f + ring;
            Color rc = exitColor;
            rc.a = (uint8_t)((float)ring / 14.0f * 200);
            int ox = (int)(sinf(phase) * 2);
            int oy = (int)(cosf(phase) * 2);
            fb.drawCircle(cx + ox, cy + oy, ring, rc);
        }

        fb.fillCircle(cx, cy, 4, Colors::Yellow);
        fb.drawText(cx - 8, cy - 20, "EXIT", Colors::Yellow, 1);
    }

    void drawPortals(Framebuffer& fb, const Room& room) {
        for (const auto& portal : room.portals) {
            int px = (int)(portal.srcRect.x - camera.x);
            int py = (int)(portal.srcRect.y - camera.y);
            int pw = (int)portal.srcRect.w;
            int ph = (int)portal.srcRect.h;

            // Portal shimmer effect
            for (int i = 0; i < 20; i++) {
                float angle = time * 3.0f + i * 0.31415f;
                float radius = 15 + sinf(time * 2 + i) * 5;
                int sx = px + pw / 2 + (int)(cosf(angle) * radius);
                int sy = py + ph / 2 + (int)(sinf(angle) * radius);
                Color pc = portal.color;
                pc.a = (uint8_t)(150 + sinf(time * 5 + i) * 50);
                fb.fillCircle(sx, sy, 2, pc);
            }
        }
    }

    void drawBiggerInsideEffect(Framebuffer& fb, const Room& /*room*/) {
        // Subtle warping border effect to hint at non-Euclidean space
        float pulse = sinf(time * 1.5f) * 0.5f + 0.5f;
        Color warp = Colors::Purple;
        warp.a = (uint8_t)(pulse * 40);

        for (int i = 0; i < 8; i++) {
            fb.drawRect(i, i, SCREEN_W - i * 2, SCREEN_H - i * 2, warp);
        }

        // "SPACE DISTORTED" indicator
        if (fmodf(time, 4.0f) < 2.0f) {
            fb.drawText(SCREEN_W / 2 - 60, 30, "SPACE DISTORTED", Colors::Purple, 1);
        }
    }

    void drawHUD(Framebuffer& fb, const Player& player, const Room& room) {
        // Semi-transparent HUD background
        fb.fillRect(0, 0, SCREEN_W, 24, Color(0, 0, 0, 150));

        // Room name
        fb.drawText(10, 6, room.name.c_str(), Colors::White, 1);

        // Gems
        char gemText[32];
        snprintf(gemText, sizeof(gemText), "GEMS: %d", player.gems);
        fb.drawText(SCREEN_W / 2 - 30, 6, gemText, Colors::Yellow, 1);

        // Deaths
        char deathText[32];
        snprintf(deathText, sizeof(deathText), "DEATHS: %d", player.deaths);
        fb.drawText(SCREEN_W - 100, 6, deathText, Colors::Red, 1);
    }
};
