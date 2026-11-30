#ifndef SPRITE_H
#define SPRITE_H

#include <cstdint>
#include <string>
#include <vector>

// Straight-alpha PNGs are converted to premultiplied BGRA, which is the
// format expected by both the Win32 layered-window renderer and OpenGL.
struct Image
{
    int width = 0;
    int height = 0;
    std::vector<uint8_t> bgra;

    bool empty() const { return width <= 0 || height <= 0 || bgra.empty(); }
};

namespace Sprite
{
// Finds a file next to the executable, next to it in CursorTrail\, or in the
// current working directory. No recursive or drive-wide searching.
std::string ResolvePath(const std::string& path);

// Loads a PNG with stb_image and premultiplies its RGB channels.
Image Load(const std::string& path);

// Small procedural fallbacks so the overlay still works without PNG files.
Image MakeFallbackTrail();
Image MakeFallbackCursor();
Image MakeFallbackMiddle();
}

#endif // SPRITE_H
