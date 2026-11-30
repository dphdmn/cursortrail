#include "Config.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <exception>
#include <fstream>
#include <iostream>
#include <string>

#include "Presets.h"

namespace
{
std::string Lower(std::string value)
{
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return value;
}

void Trim(std::string& value)
{
    value.erase(0, value.find_first_not_of(" \t\r\n"));
    const size_t last = value.find_last_not_of(" \t\r\n");
    value.erase(last == std::string::npos ? 0 : last + 1);
}

std::string Unquote(std::string value)
{
    Trim(value);
    if (value.size() >= 2 && value.front() == '"' && value.back() == '"')
        return value.substr(1, value.size() - 2);
    return value;
}

bool ParseBool(const std::string& raw, bool& out)
{
    const std::string value = Lower(raw);
    if (value == "1" || value == "true" || value == "yes" || value == "on")
    {
        out = true;
        return true;
    }
    if (value == "0" || value == "false" || value == "no" || value == "off")
    {
        out = false;
        return true;
    }
    return false;
}

template <typename T>
T Clamp(T value, T low, T high)
{
    return (std::max)(low, (std::min)(value, high));
}

int HexDigit(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

// Only treat '#' as a comment at the start of a line or after whitespace.
// Colour values such as trailTint=#FF4FA3 must keep their leading '#'.
void StripComment(std::string& line)
{
    for (size_t i = 0; i < line.size(); ++i)
    {
        const bool standalone = i == 0 ||
            std::isspace(static_cast<unsigned char>(line[i - 1])) != 0;
        if (line[i] == '#' && standalone)
        {
            line.erase(i);
            return;
        }
    }
}
}

bool ParseHexColor(const std::string& value, float out[3])
{
    std::string raw = value;
    Trim(raw);
    if (!raw.empty() && raw.front() == '#')
        raw.erase(raw.begin());

    if (raw.size() == 3)
    {
        raw = std::string(1, raw[0]) + raw[0] + raw[1] + raw[1] + raw[2] + raw[2];
    }

    if (raw.size() != 6)
        return false;

    for (char c : raw)
    {
        if (HexDigit(c) < 0)
            return false;
    }

    for (int channel = 0; channel < 3; ++channel)
    {
        const int high = HexDigit(raw[channel * 2]);
        const int low = HexDigit(raw[channel * 2 + 1]);
        out[channel] = static_cast<float>(high * 16 + low) / 255.0f;
    }
    return true;
}

std::string NormalizeHexColor(const std::string& value)
{
    std::string raw = value;
    Trim(raw);
    if (!raw.empty() && raw.front() == '#')
        raw.erase(raw.begin());

    if (raw.size() == 3)
        raw = std::string(1, raw[0]) + raw[0] + raw[1] + raw[1] + raw[2] + raw[2];

    if (raw.size() != 6)
        return std::string();

    std::string result = "#";
    for (char c : raw)
    {
        const int digit = HexDigit(c);
        if (digit < 0)
            return std::string();
        result += static_cast<char>(digit < 10 ? '0' + digit : 'a' + digit - 10);
    }
    return result;
}

Config g_config;

Config::Config()
{
    SetDefaults();
}

void Config::SetDefaults()
{
    // Legacy osu! sizing: texture pixels are divided by 1.6.
    preset = "cyan";
    texturePath = "assets/cyan/cursortrail.png";
    spriteSize = 32.0f;
    trailTint = "#58cbff";
    trailOpacity = 1.0f;
    trailTaper = 0.60f;
    trailEnabled = true;

    cursorTexture = "assets/cyan/cursor.png";
    cursorSize = 32.0f;
    auraRadius = 32.0f;
    cursorCoreRatio = 0.30f;
    cursorTint = "#ffffff";
    cursorOpacity = 1.0f;
    middleTexture = "assets/cyan/cursormiddle.png";
    middleSize = 16.0f;
    middleEnabled = true;
    middleTint = "#58cbff";
    middleOpacity = 1.0f;

    // Legacy osu! trail: 500 ms linear fade, additive blending, and a
    // display-width / 2.5 spawn interval.
    fadeTime = 0.5f;
    fadeExponent = 1.0f;
    spacing = 4.0f;
    maxParticles = 2048;

    fpsCap = 0;
    enabled = true;
    hideSystemCursor = true;
    additiveTrail = true;
    liveConfig = false;
    parentProcessId = 0;
}

void Config::Validate()
{
    spriteSize = Clamp(spriteSize, 1.0f, 256.0f);
    cursorSize = Clamp(cursorSize, 1.0f, 512.0f);
    auraRadius = Clamp(auraRadius, 1.0f, 512.0f);
    cursorCoreRatio = Clamp(cursorCoreRatio, 0.05f, 1.0f);
    middleSize = Clamp(middleSize, 1.0f, 256.0f);
    trailTaper = Clamp(trailTaper, 0.0f, 1.0f);

    if (texturePath.empty()) texturePath = "assets/cyan/cursortrail.png";
    if (cursorTexture.empty()) cursorTexture = "assets/cyan/cursor.png";
    if (middleTexture.empty()) middleTexture = "assets/cyan/cursormiddle.png";

    const std::string trail = NormalizeHexColor(trailTint);
    const std::string cursor = NormalizeHexColor(cursorTint);
    const std::string middle = NormalizeHexColor(middleTint);
    if (!trail.empty()) trailTint = trail;
    if (!cursor.empty()) cursorTint = cursor;
    if (!middle.empty()) middleTint = middle;

    trailOpacity = Clamp(trailOpacity, 0.0f, 1.0f);
    cursorOpacity = Clamp(cursorOpacity, 0.0f, 1.0f);
    middleOpacity = Clamp(middleOpacity, 0.0f, 1.0f);

    fadeTime = Clamp(fadeTime, 0.05f, 10.0f);
    fadeExponent = Clamp(fadeExponent, 0.1f, 8.0f);
    spacing = Clamp(spacing, 0.0f, 256.0f);
    maxParticles = Clamp(maxParticles, 1, 16384);
    if (fpsCap < -1) fpsCap = -1;
    if (fpsCap > 1000) fpsCap = 1000;
}

bool Config::LoadFromFile(const std::string& filename)
{
    std::ifstream file(filename.c_str());
    if (!file.is_open())
    {
        Validate();
        return false;
    }

    std::string line;
    int lineNumber = 0;

    while (std::getline(file, line))
    {
        ++lineNumber;
        StripComment(line);
        Trim(line);
        if (line.empty())
            continue;

        const size_t equal = line.find('=');
        if (equal == std::string::npos)
        {
            std::cerr << "Warning: invalid config line " << lineNumber << ": " << line << std::endl;
            continue;
        }

        const std::string key = Lower(line.substr(0, equal));
        std::string value = Unquote(line.substr(equal + 1));

        try
        {
            if (key == "preset")
                ApplyCursorPreset(*this, value);
            else if (key == "spritesize" || key == "sprite_size" || key == "trailsize")
                spriteSize = std::stof(value);
            else if (key == "texture" || key == "texturepath" || key == "texture_path" || key == "trailtexture")
                texturePath = value;
            else if (key == "trailtint" || key == "trail_tint" || key == "trailcolor")
                trailTint = value;
            else if (key == "trailopacity" || key == "trail_opacity")
                trailOpacity = std::stof(value);
            else if (key == "trailtaper" || key == "trail_taper")
                trailTaper = std::stof(value);
            else if (key == "cursorsize" || key == "cursor_size")
                cursorSize = std::stof(value);
            else if (key == "auraradius" || key == "aura_radius")
                auraRadius = std::stof(value);
            else if (key == "cursorcoreratio" || key == "cursor_core_ratio")
                cursorCoreRatio = std::stof(value);
            else if (key == "middlesize" || key == "middle_size")
                middleSize = std::stof(value);
            else if (key == "middleenabled" || key == "middle_enabled")
            {
                if (!ParseBool(value, middleEnabled))
                    std::cerr << "Warning: could not parse '" << key << "' on line " << lineNumber << std::endl;
            }
            else if (key == "cursortexture" || key == "cursor_texture")
                cursorTexture = value;
            else if (key == "middletexture" || key == "middle_texture" || key == "cursormiddle")
                middleTexture = value;
            else if (key == "cursortint" || key == "cursor_tint" || key == "ringtint")
                cursorTint = value;
            else if (key == "cursoropacity" || key == "cursor_opacity" || key == "ringopacity")
                cursorOpacity = std::stof(value);
            else if (key == "middletint" || key == "middle_tint" || key == "centretint")
                middleTint = value;
            else if (key == "middleopacity" || key == "middle_opacity" || key == "centreopacity")
                middleOpacity = std::stof(value);
            else if (key == "fadetime" || key == "fade_time")
                fadeTime = std::stof(value);
            else if (key == "fadeexponent" || key == "fade_exponent")
                fadeExponent = std::stof(value);
            else if (key == "spacing" || key == "spawnfrequency" || key == "spawn_frequency")
                spacing = std::stof(value);
            else if (key == "maxparticles" || key == "max_particles" || key == "particles")
                maxParticles = std::stoi(value);
            else if (key == "fps" || key == "fpscap" || key == "fps_cap")
                fpsCap = std::stoi(value);
            else if (key == "enabled")
            {
                if (!ParseBool(value, enabled))
                    std::cerr << "Warning: could not parse '" << key << "' on line " << lineNumber << std::endl;
            }
            else if (key == "hidecursor" || key == "hide_cursor")
            {
                if (!ParseBool(value, hideSystemCursor))
                    std::cerr << "Warning: could not parse '" << key << "' on line " << lineNumber << std::endl;
            }
            else if (key == "additivetrail" || key == "additive_trail")
            {
                if (!ParseBool(value, additiveTrail))
                    std::cerr << "Warning: could not parse '" << key << "' on line " << lineNumber << std::endl;
            }
            else if (key == "trailenabled" || key == "trail_enabled")
            {
                if (!ParseBool(value, trailEnabled))
                    std::cerr << "Warning: could not parse '" << key << "' on line " << lineNumber << std::endl;
            }
            else
            {
                std::cerr << "Warning: unknown config key '" << key << "' on line " << lineNumber << std::endl;
            }
        }
        catch (const std::exception& e)
        {
            std::cerr << "Warning: failed to parse '" << key << "' on line " << lineNumber
                      << ": " << e.what() << std::endl;
        }
    }

    Validate();
    return true;
}

bool Config::SaveToFile(const std::string& filename) const
{
    std::ofstream file(filename.c_str());
    if (!file.is_open())
        return false;

    file << "# Cursor Trail configuration. Edited by the GUI.\n\n";
    file << "enabled=" << (enabled ? "true" : "false") << "\n";
    file << "preset=" << preset << "\n\n";
    file << "# Trail appearance\n";
    file << "spriteSize=" << spriteSize << "\n";
    file << "texture=" << texturePath << "\n";
    file << "trailTint=" << trailTint << "\n";
    file << "trailOpacity=" << trailOpacity << "\n";
    file << "trailTaper=" << trailTaper << "\n";
    file << "fadeTime=" << fadeTime << "\n";
    file << "fadeExponent=" << fadeExponent << "\n";
    file << "spacing=" << spacing << "\n";
    file << "maxParticles=" << maxParticles << "\n";
    file << "additiveTrail=" << (additiveTrail ? "true" : "false") << "\n";
    file << "trailEnabled=" << (trailEnabled ? "true" : "false") << "\n\n";
    file << "# Cursor circle, aura, and centre dot\n";
    file << "cursorSize=" << cursorSize << "\n";
    file << "auraRadius=" << auraRadius << "\n";
    file << "cursorCoreRatio=" << cursorCoreRatio << "\n";
    file << "cursorTexture=" << cursorTexture << "\n";
    file << "cursorTint=" << cursorTint << "\n";
    file << "cursorOpacity=" << cursorOpacity << "\n";
    file << "middleEnabled=" << (middleEnabled ? "true" : "false") << "\n";
    file << "middleSize=" << middleSize << "\n";
    file << "middleTexture=" << middleTexture << "\n";
    file << "middleTint=" << middleTint << "\n";
    file << "middleOpacity=" << middleOpacity << "\n\n";
    file << "# Runtime\n";
    file << "fps=" << fpsCap << "\n";
    file << "hideCursor=" << (hideSystemCursor ? "true" : "false") << "\n";
    return true;
}

// Only the tray app's internal control arguments are accepted. All appearance
// settings live in config.ini; there is no user-facing command-line interface.
bool Config::ParseInternalArguments(int argc, char* argv[])
{
    bool found = false;
    for (int i = 1; i < argc; ++i)
    {
        const std::string arg = argv[i];
        if (arg == "--no-ui")
        {
            found = true;
        }
        else if (arg == "--live-config")
        {
            liveConfig = true;
            found = true;
        }
        else if (arg == "--parent-pid" && i + 1 < argc)
        {
            try
            {
                parentProcessId = static_cast<unsigned long>(std::stoul(argv[++i]));
                found = true;
            }
            catch (const std::exception&)
            {
                parentProcessId = 0;
            }
        }
    }

    Validate();
    return found;
}
