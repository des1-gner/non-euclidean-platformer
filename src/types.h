#pragma once
#include <cstdint>
#include <cmath>
#include <vector>
#include <string>
#include <algorithm>
#include <array>

// ============================================================
// Core types for the Non-Euclidean Platformer
// ============================================================

constexpr int SCREEN_W = 800;
constexpr int SCREEN_H = 600;
constexpr float GRAVITY = 980.0f;
constexpr float JUMP_VELOCITY = -420.0f;
constexpr float MOVE_SPEED = 200.0f;
constexpr float TILE_SIZE = 32.0f;
constexpr int MAX_ROOMS = 8;

struct Color {
    uint8_t r, g, b, a;
    Color() : r(0), g(0), b(0), a(255) {}
    Color(uint8_t r, uint8_t g, uint8_t b, uint8_t a = 255)
        : r(r), g(g), b(b), a(a) {}

    static Color lerp(Color a, Color b, float t) {
        t = std::max(0.0f, std::min(1.0f, t));
        return Color(
            (uint8_t)(a.r + (b.r - a.r) * t),
            (uint8_t)(a.g + (b.g - a.g) * t),
            (uint8_t)(a.b + (b.b - a.b) * t),
            (uint8_t)(a.a + (b.a - a.a) * t)
        );
    }
};

namespace Colors {
    const Color Black(0, 0, 0);
    const Color White(255, 255, 255);
    const Color Red(220, 50, 50);
    const Color Green(50, 200, 80);
    const Color Blue(60, 100, 220);
    const Color Cyan(80, 220, 220);
    const Color Yellow(240, 220, 60);
    const Color Purple(160, 60, 220);
    const Color Orange(240, 150, 40);
    const Color DarkGray(40, 40, 50);
    const Color MidGray(80, 80, 100);
    const Color PortalBlue(40, 120, 255);
    const Color PortalOrange(255, 140, 40);
    const Color Sky(25, 20, 45);
    const Color Void(10, 8, 20);
}

struct Vec2 {
    float x, y;
    Vec2() : x(0), y(0) {}
    Vec2(float x, float y) : x(x), y(y) {}
    Vec2 operator+(Vec2 o) const { return {x + o.x, y + o.y}; }
    Vec2 operator-(Vec2 o) const { return {x - o.x, y - o.y}; }
    Vec2 operator*(float s) const { return {x * s, y * s}; }
    Vec2& operator+=(Vec2 o) { x += o.x; y += o.y; return *this; }
    float length() const { return sqrtf(x * x + y * y); }
    float dot(Vec2 o) const { return x * o.x + y * o.y; }
};

struct GRect {
    float x, y, w, h;
    GRect() : x(0), y(0), w(0), h(0) {}
    GRect(float x, float y, float w, float h) : x(x), y(y), w(w), h(h) {}
    bool contains(float px, float py) const {
        return px >= x && px < x + w && py >= y && py < y + h;
    }
    bool overlaps(const GRect& o) const {
        return x < o.x + o.w && x + w > o.x && y < o.y + o.h && y + h > o.y;
    }
    float left() const { return x; }
    float right() const { return x + w; }
    float top() const { return y; }
    float bottom() const { return y + h; }
    float centerX() const { return x + w * 0.5f; }
    float centerY() const { return y + h * 0.5f; }
};

// Tile types for the level
enum class TileType : uint8_t {
    Empty = 0,
    Solid,
    Platform,    // one-way platform, pass through from below
    Spike,
    PortalA,     // portal entrance (blue)
    PortalB,     // portal exit (orange)
    WrapLeft,    // non-euclidean wrap point
    WrapRight,
    Gem,         // collectible
    Exit,        // level exit
    BigInside,   // marker for "bigger on inside" room entrance
};

// Portal linking two points across rooms
struct Portal {
    int srcRoom;
    GRect srcRect;
    int dstRoom;
    Vec2 dstPos;
    Color color;
    float animPhase;

    Portal() : srcRoom(0), dstRoom(0), animPhase(0) {}
};

// Non-Euclidean wrap zone
struct WrapZone {
    GRect trigger;
    Vec2 offset;    // teleport offset applied to player
    int targetRoom;  // -1 means same room
    WrapZone() : targetRoom(-1) {}
};

// A room that can be "bigger on the inside"
struct Room {
    int id;
    int width, height;          // in tiles
    std::vector<TileType> tiles;
    Vec2 playerStart;
    float scaleInside;          // 1.0 = normal, >1.0 = bigger inside
    GRect outerBounds;           // how big it appears from outside
    GRect innerBounds;           // actual playable area
    std::vector<Portal> portals;
    std::vector<WrapZone> wraps;
    Color bgColor;
    Color tileColor;
    std::string name;

    Room() : id(0), width(0), height(0), scaleInside(1.0f) {}

    TileType getTile(int tx, int ty) const {
        if (tx < 0 || tx >= width || ty < 0 || ty >= height)
            return TileType::Solid;
        return tiles[ty * width + tx];
    }

    void setTile(int tx, int ty, TileType t) {
        if (tx >= 0 && tx < width && ty >= 0 && ty < height)
            tiles[ty * width + tx] = t;
    }
};

// Input state
struct Input {
    bool left, right, up, down, jump, action;
    bool jumpPressed;  // true only on the frame jump was pressed
    Input() : left(false), right(false), up(false), down(false),
              jump(false), action(false), jumpPressed(false) {}
};

// Particle for visual effects
struct Particle {
    Vec2 pos, vel;
    Color color;
    float life, maxLife;
    float size;

    Particle() : life(0), maxLife(1), size(2) {}

    bool alive() const { return life > 0; }

    void update(float dt) {
        pos += vel * dt;
        vel.y += 200.0f * dt; // particle gravity
        life -= dt;
    }
};
