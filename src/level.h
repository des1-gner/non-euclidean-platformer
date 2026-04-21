#pragma once
#include "types.h"
#include <cstring>

// ============================================================
// Level builder — constructs non-Euclidean rooms
// ============================================================

class Level {
public:
    Room rooms[MAX_ROOMS];
    int roomCount;
    int activeRoom;

    Level() : roomCount(0), activeRoom(0) {}

    void buildWorld() {
        roomCount = 4;

        // ---- Room 0: Starting area (normal geometry) ----
        buildRoom0();

        // ---- Room 1: The Impossible Corridor ----
        buildRoom1();

        // ---- Room 2: Bigger on the Inside ----
        buildRoom2();

        // ---- Room 3: The Wrap Room ----
        buildRoom3();

        // Link portals between rooms
        linkPortals();
    }

private:
    void initRoom(Room& r, int id, int w, int h, const char* name,
                  Color bg, Color tile) {
        r.id = id;
        r.width = w;
        r.height = h;
        r.tiles.resize(w * h, TileType::Empty);
        r.bgColor = bg;
        r.tileColor = tile;
        r.name = name;
        r.scaleInside = 1.0f;
        r.innerBounds = GRect(0, 0, w * TILE_SIZE, h * TILE_SIZE);
        r.outerBounds = r.innerBounds;
    }

    void fillRow(Room& r, int y, int x0, int x1, TileType t) {
        for (int x = x0; x <= x1; x++) r.setTile(x, y, t);
    }

    void fillCol(Room& r, int x, int y0, int y1, TileType t) {
        for (int y = y0; y <= y1; y++) r.setTile(x, y, t);
    }

    void fillBox(Room& r, int x0, int y0, int x1, int y1, TileType t) {
        for (int y = y0; y <= y1; y++)
            for (int x = x0; x <= x1; x++)
                r.setTile(x, y, t);
    }

    // ---- Room 0: Tutorial / Starting Area ----
    void buildRoom0() {
        Room& r = rooms[0];
        initRoom(r, 0, 30, 20, "The Lobby",
                 Color(20, 15, 35), Color(60, 55, 80));
        r.playerStart = Vec2(3 * TILE_SIZE, 18 * TILE_SIZE);  // feet on floor row 18

        // Floor
        fillRow(r, 18, 0, 29, TileType::Solid);
        fillRow(r, 19, 0, 29, TileType::Solid);

        // Walls
        fillCol(r, 0, 0, 19, TileType::Solid);
        fillCol(r, 29, 0, 19, TileType::Solid);

        // Ceiling
        fillRow(r, 0, 0, 29, TileType::Solid);

        // Platforms for basic jumping
        fillRow(r, 15, 4, 8, TileType::Platform);
        fillRow(r, 12, 10, 14, TileType::Platform);
        fillRow(r, 14, 17, 21, TileType::Platform);
        fillRow(r, 10, 22, 26, TileType::Platform);

        // Gems to collect
        r.setTile(6, 14, TileType::Gem);
        r.setTile(12, 11, TileType::Gem);
        r.setTile(19, 13, TileType::Gem);
        r.setTile(24, 9, TileType::Gem);

        // Portal to Room 1 (blue portal on right side)
        r.setTile(27, 17, TileType::PortalA);
        r.setTile(27, 16, TileType::PortalA);

        // Small spike hazard
        r.setTile(14, 17, TileType::Spike);
        r.setTile(15, 17, TileType::Spike);
    }

    // ---- Room 1: The Impossible Corridor ----
    // This room connects back to itself — walking right eventually
    // brings you back to the left side, but the geometry is different
    // each "loop" (platforms shift). Classic non-Euclidean trick.
    void buildRoom1() {
        Room& r = rooms[1];
        initRoom(r, 1, 40, 20, "Impossible Corridor",
                 Color(15, 20, 40), Color(50, 70, 100));
        r.playerStart = Vec2(3 * TILE_SIZE, 18 * TILE_SIZE);

        // Floor and ceiling
        fillRow(r, 18, 0, 39, TileType::Solid);
        fillRow(r, 19, 0, 39, TileType::Solid);
        fillRow(r, 0, 0, 39, TileType::Solid);

        // Left wall (with portal back to room 0)
        fillCol(r, 0, 0, 19, TileType::Solid);
        r.setTile(0, 17, TileType::PortalB);
        r.setTile(0, 16, TileType::PortalB);

        // NO right wall — it wraps!
        // Platforms that create an impossible loop
        fillRow(r, 15, 5, 10, TileType::Platform);
        fillRow(r, 12, 14, 18, TileType::Solid);
        fillRow(r, 13, 14, 18, TileType::Solid);

        // Gap in the middle with spikes
        fillRow(r, 17, 20, 23, TileType::Spike);

        fillRow(r, 14, 25, 30, TileType::Platform);
        fillRow(r, 10, 32, 36, TileType::Platform);

        // Gems
        r.setTile(8, 14, TileType::Gem);
        r.setTile(16, 11, TileType::Gem);
        r.setTile(28, 13, TileType::Gem);
        r.setTile(34, 9, TileType::Gem);

        // Portal to Room 2
        r.setTile(38, 17, TileType::PortalA);
        r.setTile(38, 16, TileType::PortalA);

        // Wrap zone: walking off right edge wraps to left
        WrapZone wz;
        wz.trigger = GRect(39 * TILE_SIZE, 0, TILE_SIZE, 20 * TILE_SIZE);
        wz.offset = Vec2(-36 * TILE_SIZE, 0);
        wz.targetRoom = -1; // same room
        r.wraps.push_back(wz);
    }

    // ---- Room 2: Bigger on the Inside ----
    // From outside (Room 1's portal), this room appears to be a small
    // closet. But once you enter, it's a vast cavern.
    void buildRoom2() {
        Room& r = rooms[2];
        initRoom(r, 2, 50, 30, "The Tardis Room",
                 Color(25, 10, 30), Color(80, 40, 90));
        r.playerStart = Vec2(3 * TILE_SIZE, 28 * TILE_SIZE);
        r.scaleInside = 2.5f; // 2.5x bigger than it appears from outside
        r.outerBounds = GRect(0, 0, 20 * TILE_SIZE, 12 * TILE_SIZE);

        // Floor
        fillRow(r, 28, 0, 49, TileType::Solid);
        fillRow(r, 29, 0, 49, TileType::Solid);

        // Walls
        fillCol(r, 0, 0, 29, TileType::Solid);
        fillCol(r, 49, 0, 29, TileType::Solid);
        fillRow(r, 0, 0, 49, TileType::Solid);

        // Complex interior — multi-level platforming
        // Lower platforms
        fillRow(r, 25, 4, 10, TileType::Platform);
        fillRow(r, 25, 15, 20, TileType::Solid);
        fillRow(r, 22, 22, 28, TileType::Platform);
        fillRow(r, 25, 32, 38, TileType::Platform);
        fillRow(r, 22, 40, 46, TileType::Solid);

        // Middle platforms
        fillRow(r, 19, 6, 12, TileType::Platform);
        fillRow(r, 16, 16, 22, TileType::Platform);
        fillRow(r, 19, 28, 34, TileType::Platform);
        fillRow(r, 16, 36, 42, TileType::Platform);

        // Upper platforms
        fillRow(r, 12, 10, 16, TileType::Platform);
        fillRow(r, 9, 20, 26, TileType::Platform);
        fillRow(r, 12, 30, 36, TileType::Platform);
        fillRow(r, 8, 38, 44, TileType::Platform);

        // Spike pits
        fillRow(r, 27, 11, 14, TileType::Spike);
        fillRow(r, 27, 28, 31, TileType::Spike);

        // Lots of gems in this big room
        r.setTile(7, 24, TileType::Gem);
        r.setTile(18, 24, TileType::Gem);
        r.setTile(25, 21, TileType::Gem);
        r.setTile(35, 24, TileType::Gem);
        r.setTile(43, 21, TileType::Gem);
        r.setTile(9, 18, TileType::Gem);
        r.setTile(19, 15, TileType::Gem);
        r.setTile(31, 18, TileType::Gem);
        r.setTile(39, 15, TileType::Gem);
        r.setTile(13, 11, TileType::Gem);
        r.setTile(23, 8, TileType::Gem);
        r.setTile(41, 7, TileType::Gem);

        // Portal back to Room 1
        r.setTile(1, 27, TileType::PortalB);
        r.setTile(1, 26, TileType::PortalB);

        // Portal to Room 3
        r.setTile(47, 27, TileType::PortalA);
        r.setTile(47, 26, TileType::PortalA);
    }

    // ---- Room 3: The Wrap Room ----
    // Walking off any edge wraps to the opposite side.
    // Gravity direction can shift. Exit is in the "center"
    // but you can only reach it by wrapping around.
    void buildRoom3() {
        Room& r = rooms[3];
        initRoom(r, 3, 25, 20, "Escher's Playground",
                 Color(10, 25, 20), Color(40, 90, 70));
        r.playerStart = Vec2(3 * TILE_SIZE, 18 * TILE_SIZE);

        // Floor and ceiling
        fillRow(r, 18, 0, 24, TileType::Solid);
        fillRow(r, 19, 0, 24, TileType::Solid);
        fillRow(r, 0, 0, 24, TileType::Solid);

        // NO side walls — wraps horizontally
        // Floating platforms in a pattern
        fillRow(r, 15, 2, 5, TileType::Platform);
        fillRow(r, 12, 8, 11, TileType::Platform);
        fillRow(r, 9, 14, 17, TileType::Platform);
        fillRow(r, 6, 19, 22, TileType::Platform);

        // Platforms that only make sense with wrapping
        fillRow(r, 14, 20, 24, TileType::Platform);
        fillRow(r, 11, 0, 3, TileType::Platform);

        // Spikes
        r.setTile(6, 17, TileType::Spike);
        r.setTile(12, 17, TileType::Spike);
        r.setTile(18, 17, TileType::Spike);

        // Gems
        r.setTile(4, 14, TileType::Gem);
        r.setTile(10, 11, TileType::Gem);
        r.setTile(15, 8, TileType::Gem);
        r.setTile(21, 5, TileType::Gem);
        r.setTile(22, 13, TileType::Gem);
        r.setTile(2, 10, TileType::Gem);

        // Exit!
        r.setTile(12, 5, TileType::Exit);
        fillRow(r, 6, 11, 13, TileType::Platform);

        // Portal back
        r.setTile(1, 17, TileType::PortalB);
        r.setTile(1, 16, TileType::PortalB);

        // Horizontal wrap zones
        WrapZone wzRight;
        wzRight.trigger = GRect(24 * TILE_SIZE, 0, TILE_SIZE, 20 * TILE_SIZE);
        wzRight.offset = Vec2(-23 * TILE_SIZE, 0);
        wzRight.targetRoom = -1;
        r.wraps.push_back(wzRight);

        WrapZone wzLeft;
        wzLeft.trigger = GRect(-TILE_SIZE, 0, TILE_SIZE, 20 * TILE_SIZE);
        wzLeft.offset = Vec2(23 * TILE_SIZE, 0);
        wzLeft.targetRoom = -1;
        r.wraps.push_back(wzLeft);
    }

    void linkPortals() {
        // Room 0 portal A -> Room 1 entrance
        Portal p0to1;
        p0to1.srcRoom = 0;
        p0to1.srcRect = GRect(27 * TILE_SIZE, 16 * TILE_SIZE, TILE_SIZE, 2 * TILE_SIZE);
        p0to1.dstRoom = 1;
        p0to1.dstPos = rooms[1].playerStart;
        p0to1.color = Colors::PortalBlue;
        rooms[0].portals.push_back(p0to1);

        // Room 1 portal B -> Room 0
        Portal p1to0;
        p1to0.srcRoom = 1;
        p1to0.srcRect = GRect(0, 16 * TILE_SIZE, TILE_SIZE, 2 * TILE_SIZE);
        p1to0.dstRoom = 0;
        p1to0.dstPos = Vec2(26 * TILE_SIZE, 18 * TILE_SIZE);
        p1to0.color = Colors::PortalOrange;
        rooms[1].portals.push_back(p1to0);

        // Room 1 portal A -> Room 2
        Portal p1to2;
        p1to2.srcRoom = 1;
        p1to2.srcRect = GRect(38 * TILE_SIZE, 16 * TILE_SIZE, TILE_SIZE, 2 * TILE_SIZE);
        p1to2.dstRoom = 2;
        p1to2.dstPos = rooms[2].playerStart;
        p1to2.color = Colors::PortalBlue;
        rooms[1].portals.push_back(p1to2);

        // Room 2 portal B -> Room 1
        Portal p2to1;
        p2to1.srcRoom = 2;
        p2to1.srcRect = GRect(TILE_SIZE, 26 * TILE_SIZE, TILE_SIZE, 2 * TILE_SIZE);
        p2to1.dstRoom = 1;
        p2to1.dstPos = Vec2(37 * TILE_SIZE, 18 * TILE_SIZE);
        p2to1.color = Colors::PortalOrange;
        rooms[2].portals.push_back(p2to1);

        // Room 2 portal A -> Room 3
        Portal p2to3;
        p2to3.srcRoom = 2;
        p2to3.srcRect = GRect(47 * TILE_SIZE, 26 * TILE_SIZE, TILE_SIZE, 2 * TILE_SIZE);
        p2to3.dstRoom = 3;
        p2to3.dstPos = rooms[3].playerStart;
        p2to3.color = Colors::PortalBlue;
        rooms[2].portals.push_back(p2to3);

        // Room 3 portal B -> Room 2
        Portal p3to2;
        p3to2.srcRoom = 3;
        p3to2.srcRect = GRect(TILE_SIZE, 16 * TILE_SIZE, TILE_SIZE, 2 * TILE_SIZE);
        p3to2.dstRoom = 2;
        p3to2.dstPos = Vec2(46 * TILE_SIZE, 28 * TILE_SIZE);
        p3to2.color = Colors::PortalOrange;
        rooms[3].portals.push_back(p3to2);
    }
};
