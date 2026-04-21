// ============================================================
// Non-Euclidean Platformer — macOS Native (No Engine, No Library)
// Uses raw Cocoa + CoreGraphics for window and rendering
// ============================================================

#import <Cocoa/Cocoa.h>
#import <CoreGraphics/CoreGraphics.h>
#include "game.h"
#include <mach/mach_time.h>

// ============================================================
// Global game instance
// ============================================================
static Game* g_game = nullptr;

// ============================================================
// Custom NSView that handles rendering and input
// ============================================================
@interface GameView : NSView {
    NSTimer* _gameTimer;
    uint64_t _lastTime;
    mach_timebase_info_data_t _timebaseInfo;
}
@end

@implementation GameView

- (instancetype)initWithFrame:(NSRect)frame {
    self = [super initWithFrame:frame];
    if (self) {
        mach_timebase_info(&_timebaseInfo);
        _lastTime = mach_absolute_time();

        // Start game loop timer at ~60 FPS
        _gameTimer = [NSTimer scheduledTimerWithTimeInterval:1.0/60.0
                                                     target:self
                                                   selector:@selector(gameLoop:)
                                                   userInfo:nil
                                                    repeats:YES];
        // Make sure timer fires during event tracking (window dragging etc.)
        [[NSRunLoop currentRunLoop] addTimer:_gameTimer forMode:NSEventTrackingRunLoopMode];
    }
    return self;
}

- (BOOL)acceptsFirstResponder {
    return YES;
}

- (BOOL)canBecomeKeyView {
    return YES;
}

- (void)gameLoop:(NSTimer*)timer {
    // Calculate delta time
    uint64_t now = mach_absolute_time();
    uint64_t elapsed = now - _lastTime;
    _lastTime = now;

    double dt = (double)elapsed * _timebaseInfo.numer / _timebaseInfo.denom / 1e9;
    if (dt > 0.05) dt = 0.05; // cap delta time

    // Update and render
    g_game->update((float)dt);
    g_game->render();

    // Reset single-frame inputs
    g_game->input.jumpPressed = false;

    // Trigger redraw
    [self setNeedsDisplay:YES];
}

- (void)drawRect:(NSRect)dirtyRect {
    [super drawRect:dirtyRect];

    CGContextRef ctx = [[NSGraphicsContext currentContext] CGContext];
    if (!ctx) return;

    // Convert our ARGB framebuffer into a CGImage.
    // Our packColor stores as 0xAARRGGBB in a uint32_t.
    // On little-endian (all modern Mac), memory byte order is BB GG RR AA.
    // We tell CG: 32-bit, little-endian, alpha-none-skip-first →
    //   memory bytes [B G R X] with X=alpha in the first position of the
    //   big-endian interpretation. kCGBitmapByteOrder32Little flips it so
    //   CG reads the uint32 as 0xXRGB which matches our 0xARGB layout.
    CGColorSpaceRef colorSpace = CGColorSpaceCreateDeviceRGB();
    CGContextRef bitmapCtx = CGBitmapContextCreate(
        g_game->fb.pixels,
        SCREEN_W, SCREEN_H,
        8,                          // bits per component
        SCREEN_W * 4,               // bytes per row
        colorSpace,
        kCGImageAlphaNoneSkipFirst | kCGBitmapByteOrder32Little
    );

    if (bitmapCtx) {
        CGImageRef image = CGBitmapContextCreateImage(bitmapCtx);
        if (image) {
            // CG origin is bottom-left, our framebuffer origin is top-left.
            // Flip Y so row 0 of our buffer appears at the top of the window.
            CGContextSaveGState(ctx);
            CGContextTranslateCTM(ctx, 0, self.bounds.size.height);
            CGContextScaleCTM(ctx, 1.0, -1.0);

            // Draw scaled to fill the view, nearest-neighbor for crisp pixels
            CGContextSetInterpolationQuality(ctx, kCGInterpolationNone);
            CGContextDrawImage(ctx, CGRectMake(0, 0,
                self.bounds.size.width, self.bounds.size.height), image);

            CGContextRestoreGState(ctx);
            CGImageRelease(image);
        }
        CGContextRelease(bitmapCtx);
    }
    CGColorSpaceRelease(colorSpace);
}

// ---- Keyboard Input ----
- (void)keyDown:(NSEvent*)event {
    [self handleKey:event pressed:YES];
}

- (void)keyUp:(NSEvent*)event {
    [self handleKey:event pressed:NO];
}

- (void)handleKey:(NSEvent*)event pressed:(BOOL)pressed {
    // Prevent key repeat from generating multiple press events
    if (pressed && event.isARepeat) return;

    unsigned short keyCode = event.keyCode;

    switch (keyCode) {
        case 123: // Left arrow
        case 0:   // A
            g_game->input.left = pressed;
            break;
        case 124: // Right arrow
        case 2:   // D
            g_game->input.right = pressed;
            break;
        case 126: // Up arrow
        case 13:  // W
            g_game->input.up = pressed;
            break;
        case 125: // Down arrow
        case 1:   // S
            g_game->input.down = pressed;
            break;
        case 49:  // Space
            g_game->input.jump = pressed;
            if (pressed) g_game->input.jumpPressed = true;
            break;
        case 36:  // Enter/Return
            g_game->input.action = pressed;
            if (pressed) g_game->input.jumpPressed = true; // also works as jump for menus
            break;
        case 53:  // Escape
            if (pressed) {
                [NSApp terminate:nil];
            }
            break;
        default:
            break;
    }
}

// Prevent system beep on key press
- (BOOL)performKeyEquivalent:(NSEvent *)event {
    // Handle the key ourselves so the system doesn't beep,
    // but only consume keys we actually care about.
    unsigned short kc = event.keyCode;
    if (kc == 123 || kc == 124 || kc == 125 || kc == 126 || // arrows
        kc == 0 || kc == 1 || kc == 2 || kc == 13 ||        // WASD
        kc == 49 || kc == 36 || kc == 53) {                  // space/enter/esc
        [self handleKey:event pressed:(event.type == NSEventTypeKeyDown)];
        return YES;
    }
    return NO;
}

- (void)dealloc {
    [_gameTimer invalidate];
}

@end

// ============================================================
// Application Delegate
// ============================================================
@interface AppDelegate : NSObject <NSApplicationDelegate, NSWindowDelegate>
@property (strong) NSWindow* window;
@end

@implementation AppDelegate

- (void)applicationDidFinishLaunching:(NSNotification*)notification {
    // Create window
    NSRect frame = NSMakeRect(100, 100, SCREEN_W, SCREEN_H);
    NSUInteger style = NSWindowStyleMaskTitled |
                       NSWindowStyleMaskClosable |
                       NSWindowStyleMaskMiniaturizable;

    self.window = [[NSWindow alloc] initWithContentRect:frame
                                              styleMask:style
                                                backing:NSBackingStoreBuffered
                                                  defer:NO];

    [self.window setTitle:@"Non-Euclidean Platformer"];
    [self.window setDelegate:self];
    [self.window setBackgroundColor:[NSColor blackColor]];

    // Create game view
    GameView* gameView = [[GameView alloc] initWithFrame:frame];
    [self.window setContentView:gameView];
    [self.window makeFirstResponder:gameView];

    // Show window
    [self.window makeKeyAndOrderFront:nil];
    [self.window center];

    // Activate the app
    [NSApp activateIgnoringOtherApps:YES];
}

- (BOOL)windowShouldClose:(NSWindow*)sender {
    [NSApp terminate:nil];
    return YES;
}

- (BOOL)applicationShouldTerminateAfterLastWindowClosed:(NSApplication*)sender {
    return YES;
}

@end

// ============================================================
// Main Entry Point
// ============================================================
int main(int /*argc*/, const char* /*argv*/[]) {
    @autoreleasepool {
        // Initialize game
        g_game = new Game();
        g_game->init();

        // Create application
        NSApplication* app = [NSApplication sharedApplication];
        [app setActivationPolicy:NSApplicationActivationPolicyRegular];

        // Create menu bar (minimal)
        NSMenu* menuBar = [[NSMenu alloc] init];
        NSMenuItem* appMenuItem = [[NSMenuItem alloc] init];
        [menuBar addItem:appMenuItem];
        NSMenu* appMenu = [[NSMenu alloc] init];
        [appMenu addItemWithTitle:@"Quit Non-Euclidean Platformer"
                           action:@selector(terminate:)
                    keyEquivalent:@"q"];
        [appMenuItem setSubmenu:appMenu];
        [app setMainMenu:menuBar];

        // Set delegate and run
        AppDelegate* delegate = [[AppDelegate alloc] init];
        [app setDelegate:delegate];
        [app run];

        delete g_game;
    }
    return 0;
}
