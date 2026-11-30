using System;
using System.Windows.Media;

namespace CursorTrail.UI
{
    internal sealed class PresetItem
    {
        public PresetItem(string id, string label, string folder, string attribution,
                          string trailTint, string cursorTint, string middleTint,
                          double spriteSize, double cursorSize, double middleSize,
                          double auraRadius, double coreRatio, double trailTaper,
                          bool middleEnabled, bool additiveTrail)
        {
            Id = id;
            Label = label;
            Folder = folder;
            Attribution = attribution;
            TrailTint = trailTint;
            CursorTint = cursorTint;
            MiddleTint = middleTint;
            SpriteSize = spriteSize;
            CursorSize = cursorSize;
            MiddleSize = middleSize;
            AuraRadius = auraRadius;
            CoreRatio = coreRatio;
            TrailTaper = trailTaper;
            MiddleEnabled = middleEnabled;
            AdditiveTrail = additiveTrail;
        }

        public string Id { get; private set; }
        public string Label { get; private set; }
        public string Folder { get; private set; }
        public string Attribution { get; private set; }
        public string TrailTint { get; private set; }
        public string CursorTint { get; private set; }
        public string MiddleTint { get; private set; }
        public double SpriteSize { get; private set; }
        public double CursorSize { get; private set; }
        public double MiddleSize { get; private set; }
        public double AuraRadius { get; private set; }
        public double CoreRatio { get; private set; }
        public double TrailTaper { get; private set; }
        public double Spacing { get { return 4.0; } }
        public double FadeTime { get { return 0.5; } }
        public double FadeExponent { get { return 1.0; } }
        public bool MiddleEnabled { get; private set; }
        public bool AdditiveTrail { get; private set; }

        public SolidColorBrush TrailBrush { get { return BrushFromHex(TrailTint); } }
        public SolidColorBrush CursorBrush { get { return BrushFromHex(CursorTint); } }
        public SolidColorBrush MiddleBrush { get { return BrushFromHex(MiddleTint); } }

        private static SolidColorBrush BrushFromHex(string hex)
        {
            try
            {
                Color color = (Color)ColorConverter.ConvertFromString(hex);
                SolidColorBrush brush = new SolidColorBrush(color);
                brush.Freeze();
                return brush;
            }
            catch
            {
                SolidColorBrush fallback = new SolidColorBrush(Colors.White);
                fallback.Freeze();
                return fallback;
            }
        }

        public override string ToString() { return Label; }
    }

    internal static class PresetCatalog
    {
        // Coherent quick presets with matching accent colors. See README for attribution.
        public static readonly PresetItem[] Presets = new PresetItem[]
        {
            new PresetItem("cyan", "Cyan Nova", "assets/cyan", "Cursor: stu00608 | Middle: fghgf | Trail: Vostok Sisters",
                "#58CBFF", "#FFFFFF", "#58CBFF", 32, 32, 16, 32, 0.30, 0.60, true, true),
            new PresetItem("rose", "Rose Spark", "assets/rose", "Cursor: osuSkinner user | Middle: N a n a k o | Trail: Karthy",
                "#FF4FA3", "#FFFFFF", "#FF8FC8", 30, 32, 20, 32, 0.40, 0.62, true, true),
            new PresetItem("mono", "Mono Sharp", "assets/mono", "Cursor: DDK RPK | Middle: Hydrox1 | Trail: DDK RPK",
                "#FFFFFF", "#FFFFFF", "#FFFFFF", 30, 32, 18, 32, 0.62, 0.40, true, true),
            new PresetItem("gold", "Gold Burst", "assets/gold", "Cursor: Bakugou | Middle: mixed | Trail: Hi",
                "#FFC044", "#FFF4D6", "#FFE28A", 32, 32, 18, 32, 0.30, 0.65, true, true),
        };

        public static PresetItem FindPreset(string id)
        {
            if (string.IsNullOrEmpty(id)) return null;
            for (int i = 0; i < Presets.Length; ++i)
                if (string.Equals(Presets[i].Id, id, StringComparison.OrdinalIgnoreCase)) return Presets[i];
            return null;
        }

        public static PresetItem FindPresetOrDefault(string id)
        {
            PresetItem found = FindPreset(id);
            return found == null ? Presets[0] : found;
        }
    }
}
