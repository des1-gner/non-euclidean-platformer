#pragma once
#include "types.h"
#include "framebuffer.h"

// ============================================================
// Player entity with physics and animation
// ============================================================

class Player {
public:
    Vec2 pos;          // center-bottom position
    Vec2 vel;
    float width, height;
    bool onGround;
    bool facingRight;
    int currentRoom;
    int gems;
    int deaths;
    bool alive;
    float respawnTimer;
    float animTimer;
    float portalCooldown;  // prevent instant re-teleport

    // Trail effect for non-euclidean transitions
    struct TrailPoint {
        Vec2 pos;
        float alpha;
    };
    std::vector<TrailPoint> trail;

    Player() {
        reset();
    }

    void reset() {
        pos = Vec2(100, 300);
        vel = Vec2(0, 0);
        width = 20;
        height = 28;
        onGround = false;
        facingRight = true;
        currentRoom = 0;
        gems = 0;
        deaths = 0;
        alive = true;
        respawnTimer = 0;
        animTimer = 0;
        portalCooldown = 0;
    }

    GRect getBounds() const {
        return GRect(pos.x - width / 2, pos.y - height, width, height);
    }

    void update(float dt, const Input& input) {
        animTimer += dt;
        if (portalCooldown > 0) portalCooldown -= dt;

        if (!alive) {
            respawnTimer -= dt;
            if (respawnTimer <= 0) alive = true;
            return;
        }

        // Horizontal movement
        float targetVx = 0;
        if (input.left) { targetVx = -MOVE_SPEED; facingRight = false; }
        if (input.right) { targetVx = MOVE_SPEED; facingRight = true; }

        // Smooth acceleration
        float accel = onGround ? 12.0f : 6.0f;
        vel.x += (targetVx - vel.x) * accel * dt;

        // Jump
        if (input.jumpPressed && onGround) {
            vel.y = JUMP_VELOCITY;
            onGround = false;
        }

        // Variable jump height — release early to cut jump short
        if (!input.jump && vel.y < -100) {
            vel.y *= 0.92f;
        }

        // Gravity
        vel.y += GRAVITY * dt;
        if (vel.y > 600) vel.y = 600; // terminal velocity

        // Update trail
        if (vel.length() > 50) {
            TrailPoint tp;
            tp.pos = pos;
            tp.alpha = 1.0f;
            trail.push_back(tp);
        }
        for (auto& t : trail) t.alpha -= dt * 3.0f;
        trail.erase(
            std::remove_if(trail.begin(), trail.end(),
                [](const TrailPoint& t) { return t.alpha <= 0; }),
            trail.end()
        );
    }

    void die(Vec2 spawnPos) {
        if (!alive) return;
        alive = false;
        respawnTimer = 0.8f;
        deaths++;
        pos = spawnPos;
        vel = Vec2(0, 0);
    }

    void draw(Framebuffer& fb, Vec2 camera) const {
        // Draw trail
        for (const auto& t : trail) {
            int tx = (int)(t.pos.x - camera.x);
            int ty = (int)(t.pos.y - camera.y);
            Color tc = Colors::Cyan;
            tc.a = (uint8_t)(t.alpha * 100);
            fb.fillCircle(tx, ty - (int)(height / 2), 4, tc);
        }

        if (!alive) {
            // Death animation — expanding ring
            float t = 1.0f - respawnTimer / 0.8f;
            int r = (int)(t * 40);
            Color dc = Colors::Red;
            dc.a = (uint8_t)((1.0f - t) * 200);
            int sx = (int)(pos.x - camera.x);
            int sy = (int)(pos.y - height / 2 - camera.y);
            fb.drawCircle(sx, sy, r, dc);
            return;
        }

        int sx = (int)(pos.x - camera.x);
        int sy = (int)(pos.y - camera.y);

        // Body
        Color bodyColor = Colors::Cyan;
        fb.fillRect(sx - 8, sy - 26, 16, 20, bodyColor);

        // Head
        fb.fillRect(sx - 6, sy - 28, 12, 8, bodyColor);

        // Eyes
        int eyeOffset = facingRight ? 2 : -2;
        fb.fillRect(sx + eyeOffset - 1, sy - 26, 3, 3, Colors::White);
        fb.putPixel(sx + eyeOffset + (facingRight ? 1 : -1), sy - 25, Colors::Black);

        // Legs (animated)
        float legAnim = sinf(animTimer * 10.0f);
        if (onGround && fabsf(vel.x) > 20) {
            int legOff = (int)(legAnim * 4);
            fb.fillRect(sx - 5, sy - 6, 4, 6, bodyColor);
            fb.fillRect(sx + 1 - legOff, sy - 6, 4, 6, bodyColor);
        } else {
            fb.fillRect(sx - 5, sy - 6, 4, 6, bodyColor);
            fb.fillRect(sx + 1, sy - 6, 4, 6, bodyColor);
        }

        // Arm
        if (!onGround) {
            // Arms up when jumping
            fb.fillRect(sx - 10, sy - 24, 3, 8, bodyColor);
            fb.fillRect(sx + 7, sy - 24, 3, 8, bodyColor);
        }
    }
};
