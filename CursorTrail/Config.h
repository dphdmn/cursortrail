#ifndef CONFIG_H
#define CONFIG_H

#include <string>

// Configuration for the osu-style cursor overlay. The tray app writes every
// value in config.ini; the engine only accepts the internal control arguments
// --parent-pid, --live-config, and --no-ui.
struct Config
{
    // Trail appearance
    float spriteSize;          // Display width of one trail sprite, in pixels
    std::string texturePath;   // Trail texture
    std::string trailTint;     // #RRGGBB multiplier for the trail texture
    float trailOpacity;        // Trail alpha multiplier
    float trailTaper;          // 0 = uniform sprites, 1 = thick head / thin tail
    bool trailEnabled;         // Draw trail sprites

    // Cursor appearance (centred hot point)
    float cursorSize;          // Display width of the bright circle
    float auraRadius;          // Outer radius of the soft shine, in pixels
    float cursorCoreRatio;     // Fraction of the ring texture that is the circle
    float middleSize;          // Display width of the centre dot
    bool middleEnabled;        // Draw the centre dot at all
    std::string cursorTexture; // Ring texture
    std::string middleTexture; // Centre texture
    std::string cursorTint;    // #RRGGBB multiplier for the ring texture
    std::string middleTint;    // #RRGGBB multiplier for the centre texture
    float cursorOpacity;       // Ring alpha multiplier
    float middleOpacity;       // Centre alpha multiplier

    // Trail behaviour
    float fadeTime;            // Seconds before a trail sprite disappears
    float fadeExponent;        // osu!-style fade curve (1 = legacy)
    float spacing;             // Pixels between interpolated sprites; 0 = spriteSize / 2.5
    int maxParticles;          // Maximum live trail sprites

    // Runtime
    int fpsCap;                // 0=monitor refresh, -1=unlimited, >0=fixed cap
    bool enabled;              // Tray app remembers whether the cursor is active
    bool hideSystemCursor;     // Hide the Windows cursor and draw our own
    bool additiveTrail;        // Additive trail blending, like osu! legacy
    bool liveConfig;           // Reload config.ini while the overlay is running
    unsigned long parentProcessId; // Tray app to watch; 0 = no watchdog parent
    std::string preset;        // Last selected complete look preset id

    Config();

    bool LoadFromFile(const std::string& filename);
    bool SaveToFile(const std::string& filename) const;
    bool ParseInternalArguments(int argc, char* argv[]);

    void Validate();

private:
    void SetDefaults();
};

extern Config g_config;

// Accepts #RGB or #RRGGBB. Returns false for malformed values; callers keep
// their previous colour in that case.
bool ParseHexColor(const std::string& value, float out[3]);
std::string NormalizeHexColor(const std::string& value);

#endif // CONFIG_H
