#pragma once
#include "types.h"
#include "framebuffer.h"
#include "player.h"
#include "level.h"
#include "renderer.h"
#include <cmath>

// ============================================================
// Game — core logic, physics, and non-Euclidean mechanics
// ============================================================

enum class GameState {
    Title,
    Playing,
    Won
};

class Game {
public:
    Framebuffer fb;
    Player player;
    Level level;
    Renderer renderer;
    Input input;
    GameState state;
    std::vector<Particle> particles;
    float stateTimer;
    bool running;

    Game() : state(GameState::Title), stateTimer(0), running(true) {}

    void init() {
        level.buildWorld();
        level.activeRoom = 0;
        player.reset();
        player.pos = level.rooms[0].playerStart;
        player.currentRoom = 0;
        state = GameState::Title;
        stateTimer = 0;
    }

    void update(float dt) {
        stateTimer += dt;
        renderer.update(dt);

        switch (state) {
        case GameState::Title:
            updateTitle(dt);
            break;
        case GameState::Playing:
            updatePlaying(dt);
            break;
        case GameState::Won:
            updateWon(dt);
            break;
        }
    }

    void render() {
        switch (state) {
        case GameState::Title:
            renderTitle();
            break;
        case GameState::Playing:
            renderer.render(fb, level, player, particles);
            break;
        case GameState::Won:
            renderWon();
            break;
        }
    }

private:
    // ---- Title Screen ----
    void updateTitle(float /*dt*/) {
        if (input.jump || input.action) {
            state = GameState::Playing;
            stateTimer = 0;
        }
    }

    void renderTitle() {
        // Animated background
        for (int y = 0; y < SCREEN_H; y++) {
            float t = (float)y / SCREEN_H;
            float wave = sinf(stateTimer + y * 0.02f) * 0.1f;
            Color c = Color::lerp(Color(20, 10, 40), Color(5, 5, 15), t + wave);
            for (int x = 0; x < SCREEN_W; x++)
                fb.putPixel(x, y, c);
        }

        // Stars
        unsigned int seed = 42;
        for (int i = 0; i < 100; i++) {
            seed = seed * 1103515245 + 12345;
            int sx = seed % SCREEN_W;
            seed = seed * 1103515245 + 12345;
            int sy = seed % SCREEN_H;
            float twinkle = sinf(stateTimer * 2 + i) * 0.4f + 0.6f;
            fb.putPixel(sx, sy, Color((uint8_t)(200 * twinkle),
                                       (uint8_t)(200 * twinkle),
                                       (uint8_t)(255 * twinkle)));
        }

        // Title
        fb.drawText(SCREEN_W / 2 - 120, 150, "NON-EUCLIDEAN", Colors::Cyan, 3);
        fb.drawText(SCREEN_W / 2 - 90, 200, "PLATFORMER", Colors::Purple, 3);

        // Subtitle
        float pulse = sinf(stateTimer * 3) * 0.3f + 0.7f;
        Color sub(200, 200, 200, (uint8_t)(pulse * 255));
        fb.drawText(SCREEN_W / 2 - 90, 300, "PRESS SPACE TO START", sub, 1);

        // Controls
        fb.drawText(SCREEN_W / 2 - 80, 400, "ARROW KEYS TO MOVE", Colors::MidGray, 1);
        fb.drawText(SCREEN_W / 2 - 70, 420, "SPACE TO JUMP", Colors::MidGray, 1);
        fb.drawText(SCREEN_W / 2 - 100, 440, "ENTER TO USE PORTALS", Colors::MidGray, 1);

        // Decorative portals
        float t = stateTimer;
        for (int i = 0; i < 10; i++) {
            float angle = t * 2 + i * 0.628f;
            int px = SCREEN_W / 2 + (int)(cosf(angle) * 180);
            int py = 280 + (int)(sinf(angle * 0.5f) * 30);
            Color pc = (i % 2 == 0) ? Colors::PortalBlue : Colors::PortalOrange;
            pc.a = (uint8_t)(100 + sinf(t * 3 + i) * 50);
            fb.fillCircle(px, py, 3, pc);
        }
    }

    // ---- Gameplay ----
    void updatePlaying(float dt) {
        Room& room = level.rooms[level.activeRoom];

        // Update player physics
        player.update(dt, input);

        if (!player.alive) return;

        // Apply movement with collision
        movePlayerWithCollision(dt, room);

        // Check portal interactions
        checkPortals(room);

        // Check wrap zones
        checkWrapZones(room);

        // Check gem collection
        checkGems(room);

        // Check exit
        checkExit(room);

        // Check spike death
        checkSpikes(room);

        // Update camera
        renderer.updateCamera(player, room);

        // Update particles
        for (auto& p : particles) p.update(dt);
        particles.erase(
            std::remove_if(particles.begin(), particles.end(),
                [](const Particle& p) { return !p.alive(); }),
            particles.end()
        );
    }

    void movePlayerWithCollision(float dt, const Room& room) {
        // Move X
        float newX = player.pos.x + player.vel.x * dt;
        GRect testRect(newX - player.width / 2, player.pos.y - player.height,
                      player.width, player.height);

        if (!collidesWithSolid(testRect, room)) {
            player.pos.x = newX;
        } else {
            // Nudge back out of the wall
            float dir = (player.vel.x > 0) ? -1.0f : 1.0f;
            player.vel.x = 0;
            for (int i = 0; i < 8; i++) {
                GRect nudge(player.pos.x + dir * i - player.width / 2,
                           player.pos.y - player.height,
                           player.width, player.height);
                if (!collidesWithSolid(nudge, room)) {
                    player.pos.x += dir * i;
                    break;
                }
            }
        }

        // Move Y
        float newY = player.pos.y + player.vel.y * dt;
        GRect testRectY(player.pos.x - player.width / 2, newY - player.height,
                       player.width, player.height);

        bool hitSolid = collidesWithSolid(testRectY, room);
        bool hitPlatform = false;

        // One-way platforms: only collide when falling and feet were above platform
        if (!hitSolid && player.vel.y > 0) {
            GRect feetNow(player.pos.x - player.width / 2, player.pos.y,
                         player.width, 2);
            GRect feetNew(player.pos.x - player.width / 2, newY,
                         player.width, 2);
            if (!collidesWithPlatform(feetNow, room) &&
                collidesWithPlatform(feetNew, room)) {
                hitPlatform = true;
            }
        }

        if (hitSolid || hitPlatform) {
            if (player.vel.y > 0) {
                // Landing — snap feet to top of the tile we hit
                int tileY = (int)(newY / TILE_SIZE);
                player.pos.y = tileY * TILE_SIZE;
                player.onGround = true;
            } else if (player.vel.y < 0 && hitSolid) {
                // Bonked head on ceiling
                int tileY = (int)((newY - player.height) / TILE_SIZE);
                player.pos.y = (tileY + 1) * TILE_SIZE + player.height;
            }
            player.vel.y = 0;
        } else {
            player.pos.y = newY;
            player.onGround = false;
        }

        // Fallback ground check
        GRect belowFeet(player.pos.x - player.width / 2, player.pos.y + 1,
                       player.width, 2);
        if (collidesWithSolid(belowFeet, room) ||
            collidesWithPlatform(belowFeet, room)) {
            player.onGround = true;
        }

        // Fall out of world = death
        if (player.pos.y > room.height * TILE_SIZE + 100) {
            player.die(room.playerStart);
            renderer.screenShake = 1.0f;
            spawnDeathParticles(player.pos);
        }
    }

    bool collidesWithSolid(const GRect& r, const Room& room) {
        int x0 = std::max(0, (int)(r.x / TILE_SIZE));
        int y0 = std::max(0, (int)(r.y / TILE_SIZE));
        int x1 = std::min(room.width - 1, (int)((r.x + r.w) / TILE_SIZE));
        int y1 = std::min(room.height - 1, (int)((r.y + r.h) / TILE_SIZE));

        for (int ty = y0; ty <= y1; ty++)
            for (int tx = x0; tx <= x1; tx++)
                if (room.getTile(tx, ty) == TileType::Solid)
                    return true;
        return false;
    }

    bool collidesWithPlatform(const GRect& r, const Room& room) {
        int x0 = std::max(0, (int)(r.x / TILE_SIZE));
        int y0 = std::max(0, (int)(r.y / TILE_SIZE));
        int x1 = std::min(room.width - 1, (int)((r.x + r.w) / TILE_SIZE));
        int y1 = std::min(room.height - 1, (int)((r.y + r.h) / TILE_SIZE));

        for (int ty = y0; ty <= y1; ty++)
            for (int tx = x0; tx <= x1; tx++)
                if (room.getTile(tx, ty) == TileType::Platform)
                    return true;
        return false;
    }

    // ---- Non-Euclidean Mechanics ----

    void checkPortals(Room& room) {
        if (player.portalCooldown > 0) return;

        GRect playerRect = player.getBounds();
        for (const auto& portal : room.portals) {
            if (playerRect.overlaps(portal.srcRect)) {
                // Teleport!
                level.activeRoom = portal.dstRoom;
                player.currentRoom = portal.dstRoom;
                player.pos = portal.dstPos;
                player.portalCooldown = 0.5f;

                // Visual feedback
                renderer.screenShake = 0.5f;
                spawnPortalParticles(player.pos, portal.color);

                // Reset camera for new room
                renderer.camera = Vec2(
                    player.pos.x - SCREEN_W / 2.0f,
                    player.pos.y - SCREEN_H / 2.0f
                );
                break;
            }
        }
    }

    void checkWrapZones(Room& room) {
        GRect playerRect = player.getBounds();
        for (const auto& wrap : room.wraps) {
            if (playerRect.overlaps(wrap.trigger)) {
                if (wrap.targetRoom >= 0 && wrap.targetRoom != level.activeRoom) {
                    level.activeRoom = wrap.targetRoom;
                    player.currentRoom = wrap.targetRoom;
                }
                player.pos += wrap.offset;

                // Subtle visual effect for wrapping
                spawnWrapParticles(player.pos);
                break;
            }
        }
    }

    void checkGems(Room& room) {
        int tx = (int)(player.pos.x / TILE_SIZE);
        int ty = (int)((player.pos.y - player.height / 2) / TILE_SIZE);

        // Check a small area around the player
        for (int dy = -1; dy <= 1; dy++) {
            for (int dx = -1; dx <= 1; dx++) {
                int cx = tx + dx;
                int cy = ty + dy;
                if (room.getTile(cx, cy) == TileType::Gem) {
                    room.setTile(cx, cy, TileType::Empty);
                    player.gems++;
                    spawnGemParticles(Vec2(cx * TILE_SIZE + TILE_SIZE / 2,
                                          cy * TILE_SIZE + TILE_SIZE / 2));
                }
            }
        }
    }

    void checkExit(Room& room) {
        int tx = (int)(player.pos.x / TILE_SIZE);
        int ty = (int)((player.pos.y - player.height / 2) / TILE_SIZE);

        for (int dy = -1; dy <= 1; dy++) {
            for (int dx = -1; dx <= 1; dx++) {
                if (room.getTile(tx + dx, ty + dy) == TileType::Exit) {
                    state = GameState::Won;
                    stateTimer = 0;
                    return;
                }
            }
        }
    }

    void checkSpikes(Room& room) {
        GRect feet(player.pos.x - player.width / 2, player.pos.y - 4,
                  player.width, 4);
        int x0 = std::max(0, (int)(feet.x / TILE_SIZE));
        int y0 = std::max(0, (int)(feet.y / TILE_SIZE));
        int x1 = std::min(room.width - 1, (int)((feet.x + feet.w) / TILE_SIZE));
        int y1 = std::min(room.height - 1, (int)((feet.y + feet.h) / TILE_SIZE));

        for (int ty = y0; ty <= y1; ty++) {
            for (int tx = x0; tx <= x1; tx++) {
                if (room.getTile(tx, ty) == TileType::Spike) {
                    player.die(room.playerStart);
                    renderer.screenShake = 1.0f;
                    spawnDeathParticles(player.pos);
                    return;
                }
            }
        }
    }

    // ---- Win Screen ----
    void updateWon(float /*dt*/) {
        if (stateTimer > 2.0f && (input.jump || input.action)) {
            init();
            state = GameState::Title;
        }
    }

    void renderWon() {
        // Celebration background
        for (int y = 0; y < SCREEN_H; y++) {
            float t = (float)y / SCREEN_H;
            float wave = sinf(stateTimer * 2 + y * 0.01f) * 0.1f;
            Color c = Color::lerp(Color(10, 5, 30), Color(30, 10, 50), t + wave);
            for (int x = 0; x < SCREEN_W; x++)
                fb.putPixel(x, y, c);
        }

        fb.drawText(SCREEN_W / 2 - 100, 180, "YOU ESCAPED!", Colors::Yellow, 3);

        char gemText[64];
        snprintf(gemText, sizeof(gemText), "GEMS COLLECTED: %d", player.gems);
        fb.drawText(SCREEN_W / 2 - 80, 280, gemText, Colors::Cyan, 2);

        char deathText[64];
        snprintf(deathText, sizeof(deathText), "DEATHS: %d", player.deaths);
        fb.drawText(SCREEN_W / 2 - 50, 320, deathText, Colors::Red, 2);

        if (stateTimer > 2.0f) {
            float pulse = sinf(stateTimer * 3) * 0.3f + 0.7f;
            Color sub(200, 200, 200, (uint8_t)(pulse * 255));
            fb.drawText(SCREEN_W / 2 - 90, 420, "PRESS SPACE TO RESTART", sub, 1);
        }

        // Firework particles
        for (int i = 0; i < 30; i++) {
            float angle = stateTimer * 2 + i * 0.21f;
            float radius = 50 + sinf(stateTimer + i * 0.5f) * 30;
            int px = SCREEN_W / 2 + (int)(cosf(angle) * radius);
            int py = 250 + (int)(sinf(angle) * radius * 0.3f);
            Color pc = (i % 3 == 0) ? Colors::Yellow :
                       (i % 3 == 1) ? Colors::Cyan : Colors::Purple;
            pc.a = (uint8_t)(150 + sinf(stateTimer * 5 + i) * 50);
            fb.fillCircle(px, py, 2, pc);
        }
    }

    // ---- Particle Effects ----
    void spawnPortalParticles(Vec2 pos, Color color) {
        for (int i = 0; i < 20; i++) {
            Particle p;
            p.pos = pos;
            float angle = (float)i / 20.0f * 6.28f;
            float speed = 80 + (i % 5) * 30.0f;
            p.vel = Vec2(cosf(angle) * speed, sinf(angle) * speed);
            p.color = color;
            p.life = p.maxLife = 0.6f;
            p.size = 3;
            particles.push_back(p);
        }
    }

    void spawnWrapParticles(Vec2 pos) {
        for (int i = 0; i < 8; i++) {
            Particle p;
            p.pos = pos;
            p.vel = Vec2((float)(i % 3 - 1) * 50, -100 - i * 20.0f);
            p.color = Colors::Cyan;
            p.life = p.maxLife = 0.4f;
            p.size = 2;
            particles.push_back(p);
        }
    }

    void spawnGemParticles(Vec2 pos) {
        for (int i = 0; i < 12; i++) {
            Particle p;
            p.pos = pos;
            float angle = (float)i / 12.0f * 6.28f;
            p.vel = Vec2(cosf(angle) * 60, sinf(angle) * 60);
            p.color = Colors::Yellow;
            p.life = p.maxLife = 0.5f;
            p.size = 2;
            particles.push_back(p);
        }
    }

    void spawnDeathParticles(Vec2 pos) {
        for (int i = 0; i < 25; i++) {
            Particle p;
            p.pos = pos;
            float angle = (float)i / 25.0f * 6.28f;
            float speed = 100 + (i % 4) * 40.0f;
            p.vel = Vec2(cosf(angle) * speed, sinf(angle) * speed - 100);
            p.color = Colors::Red;
            p.life = p.maxLife = 0.8f;
            p.size = 3;
            particles.push_back(p);
        }
    }
};
