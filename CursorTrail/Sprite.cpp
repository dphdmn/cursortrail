#include "Sprite.h"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>

#include <stb/stb_image.h>

#ifdef _WIN32
#include <windows.h>
#endif

namespace
{
std::string ExecutableDirectory()
{
#ifdef _WIN32
    std::vector<char> buffer(32768);
    const DWORD length = GetModuleFileNameA(nullptr, buffer.data(), static_cast<DWORD>(buffer.size()));
    if (length == 0 || length >= buffer.size())
        return std::string();

    std::string full(buffer.data(), length);
    const size_t slash = full.find_last_of("\\/");
    return slash == std::string::npos ? std::string() : full.substr(0, slash);
#else
    return std::string();
#endif
}

bool FileExists(const std::string& path)
{
    return !path.empty() && std::ifstream(path, std::ios::binary).good();
}

std::string FileName(const std::string& path)
{
    const size_t slash = path.find_last_of("\\/");
    return slash == std::string::npos ? path : path.substr(slash + 1);
}

Image FromStraightRgba(const unsigned char* rgba, int width, int height)
{
    Image image;
    image.width = width;
    image.height = height;
    image.bgra.resize(static_cast<size_t>(width) * height * 4);

    for (size_t pixel = 0; pixel < static_cast<size_t>(width) * height; ++pixel)
    {
        const size_t src = pixel * 4;
        const size_t dst = src;
        const uint8_t a = rgba[src + 3];
        image.bgra[dst + 0] = static_cast<uint8_t>(rgba[src + 2] * a / 255);
        image.bgra[dst + 1] = static_cast<uint8_t>(rgba[src + 1] * a / 255);
        image.bgra[dst + 2] = static_cast<uint8_t>(rgba[src + 0] * a / 255);
        image.bgra[dst + 3] = a;
    }

    return image;
}

uint8_t ClampByte(double value)
{
    return static_cast<uint8_t>((std::max)(0.0, (std::min)(255.0, value)));
}

double Smoothstep(double value)
{
    const double t = (std::max)(0.0, (std::min)(1.0, value));
    return t * t * (3.0 - 2.0 * t);
}

void SetPixel(Image& image, int x, int y, double a, double r, double g, double b)
{
    const size_t offset = (static_cast<size_t>(y) * image.width + x) * 4;
    const uint8_t alpha = ClampByte(a * 255.0);
    image.bgra[offset + 0] = ClampByte(b * alpha / 255.0);
    image.bgra[offset + 1] = ClampByte(g * alpha / 255.0);
    image.bgra[offset + 2] = ClampByte(r * alpha / 255.0);
    image.bgra[offset + 3] = alpha;
}

Image MakeImage(int width, int height)
{
    Image image;
    image.width = width;
    image.height = height;
    image.bgra.assign(static_cast<size_t>(width) * height * 4, 0);
    return image;
}
}

namespace Sprite
{
std::string ResolvePath(const std::string& path)
{
    if (path.empty())
        return path;
    if (FileExists(path))
        return path;

    const std::string dir = ExecutableDirectory();
    if (!dir.empty())
    {
        const std::string name = FileName(path);
        const std::string candidates[] = {
            dir + "\\" + path,
            dir + "\\CursorTrail\\" + name,
            dir + "\\..\\CursorTrail\\" + name,
        };

        for (const std::string& candidate : candidates)
        {
            if (FileExists(candidate))
                return candidate;
        }
    }

    return path;
}

Image Load(const std::string& path)
{
    const std::string resolved = ResolvePath(path);
    int width = 0;
    int height = 0;
    int channels = 0;
    unsigned char* data = stbi_load(resolved.c_str(), &width, &height, &channels, 4);
    if (!data)
    {
        std::cout << "Failed to load image: " << resolved << std::endl;
        return Image();
    }

    Image image = FromStraightRgba(data, width, height);
    stbi_image_free(data);
    return image;
}

Image MakeFallbackTrail()
{
    const int size = 32;
    Image image = MakeImage(size, size);
    const double half = (size - 1) / 2.0;

    for (int y = 0; y < size; ++y)
    {
        for (int x = 0; x < size; ++x)
        {
            const double dx = (x - half) / half;
            const double dy = (y - half) / half;
            const double radius = std::sqrt(dx * dx + dy * dy);
            const double alpha = radius >= 1.0 ? 0.0 : std::exp(-5.0 * radius * radius);
            SetPixel(image, x, y, alpha, 1.0, 1.0, 1.0);
        }
    }

    return image;
}

Image MakeFallbackCursor()
{
    const int size = 96;
    Image image = MakeImage(size, size);
    const double half = (size - 1) / 2.0;

    auto ring = [](double distance, double radius, double width) {
        return Smoothstep((width - std::abs(distance - radius)) / width);
    };

    for (int y = 0; y < size; ++y)
    {
        for (int x = 0; x < size; ++x)
        {
            const double distance = std::sqrt((x - half) * (x - half) + (y - half) * (y - half));
            const double outer = ring(distance, 42.0, 2.5);
            const double inner = ring(distance, 31.0, 2.0);
            const double alpha = (std::max)(outer, inner);
            SetPixel(image, x, y, alpha, 1.0, 1.0, 1.0);
        }
    }

    return image;
}

Image MakeFallbackMiddle()
{
    const int size = 48;
    Image image = MakeImage(size, size);
    const double half = (size - 1) / 2.0;

    for (int y = 0; y < size; ++y)
    {
        for (int x = 0; x < size; ++x)
        {
            const double distance = std::sqrt((x - half) * (x - half) + (y - half) * (y - half));
            const double glow = 0.7 * std::exp(-std::pow(distance / 13.0, 2.0));
            const double dot = Smoothstep((8.0 - distance) / 2.0);
            const double alpha = (std::max)(glow, dot);
            SetPixel(image, x, y, alpha, 0.47, 0.75, 1.0);
        }
    }

    return image;
}
}
