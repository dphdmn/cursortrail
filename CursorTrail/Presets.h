#ifndef PRESETS_H
#define PRESETS_H

#include <string>
#include <vector>

#include "Config.h"

struct CursorPreset
{
    std::string id;
    std::string label;
    std::string folder;
    std::string attribution;
    float spriteSize;
    float cursorSize;
    float middleSize;
    float auraRadius;
    float coreRatio;
    float trailTaper;
    float spacing;
    float fadeTime;
    float fadeExponent;
    std::string trailTint;
    std::string cursorTint;
    std::string middleTint;
    bool middleEnabled;
    bool additive;
};

const std::vector<CursorPreset>& CursorPresets();
bool FindCursorPreset(const std::string& id, CursorPreset& out);
bool ApplyCursorPreset(Config& config, const std::string& id);

#endif // PRESETS_H
