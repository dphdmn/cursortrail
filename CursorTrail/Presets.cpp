#include "Presets.h"

#include <algorithm>

namespace
{
const std::vector<CursorPreset> kPresets = {
    { "cyan", "Cyan Nova", "assets/cyan", "Cursor: stu00608 | Middle: fghgf | Trail: Vostok Sisters", 32.0f, 32.0f, 16.0f, 32.0f, 0.30f, 0.60f, 4.0f, 0.5f, 1.0f, "#58CBFF", "#FFFFFF", "#58CBFF", true, true },
    { "rose", "Rose Spark", "assets/rose", "Cursor: osuSkinner user | Middle: N a n a k o | Trail: Karthy", 30.0f, 32.0f, 20.0f, 32.0f, 0.40f, 0.62f, 4.0f, 0.5f, 1.0f, "#FF4FA3", "#FFFFFF", "#FF8FC8", true, true },
    { "mono", "Mono Sharp", "assets/mono", "Cursor: DDK RPK | Middle: Hydrox1 | Trail: DDK RPK", 30.0f, 32.0f, 18.0f, 32.0f, 0.62f, 0.40f, 4.0f, 0.5f, 1.0f, "#FFFFFF", "#FFFFFF", "#FFFFFF", true, true },
    { "gold", "Gold Burst", "assets/gold", "Cursor: Bakugou | Middle: mixed | Trail: Hi", 32.0f, 32.0f, 18.0f, 32.0f, 0.30f, 0.65f, 4.0f, 0.5f, 1.0f, "#FFC044", "#FFF4D6", "#FFE28A", true, true },
};
}

const std::vector<CursorPreset>& CursorPresets()
{
    return kPresets;
}

bool FindCursorPreset(const std::string& id, CursorPreset& out)
{
    auto it = std::find_if(kPresets.begin(), kPresets.end(),
                           [&id](const CursorPreset& preset) { return preset.id == id; });
    if (it == kPresets.end())
        return false;
    out = *it;
    return true;
}

bool ApplyCursorPreset(Config& config, const std::string& id)
{
    CursorPreset preset;
    if (!FindCursorPreset(id, preset))
        return false;

    config.preset = preset.id;
    config.texturePath = preset.folder + "/cursortrail.png";
    config.cursorTexture = preset.folder + "/cursor.png";
    config.middleTexture = preset.folder + "/cursormiddle.png";
    config.spriteSize = preset.spriteSize;
    config.cursorSize = preset.cursorSize;
    config.middleSize = preset.middleSize;
    config.auraRadius = preset.auraRadius;
    config.cursorCoreRatio = preset.coreRatio;
    config.trailTaper = preset.trailTaper;
    config.spacing = preset.spacing;
    config.fadeTime = preset.fadeTime;
    config.fadeExponent = preset.fadeExponent;
    config.trailTint = NormalizeHexColor(preset.trailTint);
    config.cursorTint = NormalizeHexColor(preset.cursorTint);
    config.middleTint = NormalizeHexColor(preset.middleTint);
    config.middleEnabled = preset.middleEnabled;
    config.trailOpacity = 1.0f;
    config.cursorOpacity = 1.0f;
    config.middleOpacity = 1.0f;
    config.additiveTrail = preset.additive;
    config.trailEnabled = true;
    return true;
}
