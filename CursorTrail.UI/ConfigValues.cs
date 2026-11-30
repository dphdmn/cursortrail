using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.Text;
using System.Windows.Media;

namespace CursorTrail.UI
{
    internal sealed class ConfigValues
    {
        public bool Enabled;
        public string Preset;
        public double SpriteSize;
        public string Texture;
        public string TrailTint;
        public double TrailOpacity;
        public double TrailTaper;
        public double FadeTime;
        public double FadeExponent;
        public double Spacing;
        public int MaxParticles;
        public bool AdditiveTrail;
        public bool TrailEnabled;
        public double CursorSize;
        public double AuraRadius;
        public double CursorCoreRatio;
        public string CursorTexture;
        public string CursorTint;
        public double CursorOpacity;
        public bool MiddleEnabled;
        public double MiddleSize;
        public string MiddleTexture;
        public string MiddleTint;
        public double MiddleOpacity;
        public int Fps; // 0=monitor, -1=unlimited, >0=fixed Hz
        public bool HideCursor;

        public static ConfigValues CreateDefault()
        {
            PresetItem preset = PresetCatalog.Presets[0];
            return new ConfigValues
            {
                Enabled = false,
                Preset = preset.Id,
                SpriteSize = preset.SpriteSize,
                Texture = preset.Folder + "/cursortrail.png",
                TrailTint = preset.TrailTint,
                TrailOpacity = 1.0,
                TrailTaper = preset.TrailTaper,
                FadeTime = preset.FadeTime,
                FadeExponent = preset.FadeExponent,
                Spacing = preset.Spacing,
                MaxParticles = 2048,
                AdditiveTrail = preset.AdditiveTrail,
                TrailEnabled = true,
                CursorSize = preset.CursorSize,
                AuraRadius = preset.AuraRadius,
                CursorCoreRatio = preset.CoreRatio,
                CursorTexture = preset.Folder + "/cursor.png",
                CursorTint = preset.CursorTint,
                CursorOpacity = 1.0,
                MiddleEnabled = preset.MiddleEnabled,
                MiddleSize = preset.MiddleSize,
                MiddleTexture = preset.Folder + "/cursormiddle.png",
                MiddleTint = preset.MiddleTint,
                MiddleOpacity = 1.0,
                Fps = 0,
                HideCursor = true,
            };
        }

        public static ConfigValues Load(string path)
        {
            ConfigValues values = CreateDefault();
            Dictionary<string, string> pairs = ReadPairs(path);

            string raw;
            if (pairs.TryGetValue("enabled", out raw)) values.Enabled = ParseBool(raw, values.Enabled);
            if (pairs.TryGetValue("preset", out raw) && raw.Length > 0) values.Preset = raw;

            if (pairs.TryGetValue("spritesize", out raw)) values.SpriteSize = ParseDouble(raw, values.SpriteSize);
            if (pairs.TryGetValue("texture", out raw) && raw.Length > 0) values.Texture = raw;
            if (pairs.TryGetValue("trailtint", out raw)) values.TrailTint = NormalizeOrKeep(raw, values.TrailTint);
            if (pairs.TryGetValue("trailopacity", out raw)) values.TrailOpacity = ParseDouble(raw, values.TrailOpacity);
            if (pairs.TryGetValue("trailtaper", out raw)) values.TrailTaper = ParseDouble(raw, values.TrailTaper);
            if (pairs.TryGetValue("fadetime", out raw)) values.FadeTime = ParseDouble(raw, values.FadeTime);
            if (pairs.TryGetValue("fadeexponent", out raw)) values.FadeExponent = ParseDouble(raw, values.FadeExponent);
            if (pairs.TryGetValue("spacing", out raw)) values.Spacing = ParseDouble(raw, values.Spacing);
            if (pairs.TryGetValue("maxparticles", out raw)) values.MaxParticles = ParseInt(raw, values.MaxParticles);
            if (pairs.TryGetValue("additivetrail", out raw)) values.AdditiveTrail = ParseBool(raw, values.AdditiveTrail);
            if (pairs.TryGetValue("trailenabled", out raw)) values.TrailEnabled = ParseBool(raw, values.TrailEnabled);

            if (pairs.TryGetValue("cursorsize", out raw)) values.CursorSize = ParseDouble(raw, values.CursorSize);
            if (pairs.TryGetValue("auraradius", out raw)) values.AuraRadius = ParseDouble(raw, values.AuraRadius);
            if (pairs.TryGetValue("cursorcoreratio", out raw)) values.CursorCoreRatio = ParseDouble(raw, values.CursorCoreRatio);
            if (pairs.TryGetValue("cursortexture", out raw) && raw.Length > 0) values.CursorTexture = raw;
            if (pairs.TryGetValue("cursortint", out raw)) values.CursorTint = NormalizeOrKeep(raw, values.CursorTint);
            if (pairs.TryGetValue("cursoropacity", out raw)) values.CursorOpacity = ParseDouble(raw, values.CursorOpacity);

            if (pairs.TryGetValue("middleenabled", out raw)) values.MiddleEnabled = ParseBool(raw, values.MiddleEnabled);
            if (pairs.TryGetValue("middlesize", out raw)) values.MiddleSize = ParseDouble(raw, values.MiddleSize);
            if (pairs.TryGetValue("middletexture", out raw) && raw.Length > 0) values.MiddleTexture = raw;
            if (pairs.TryGetValue("middletint", out raw)) values.MiddleTint = NormalizeOrKeep(raw, values.MiddleTint);
            if (pairs.TryGetValue("middleopacity", out raw)) values.MiddleOpacity = ParseDouble(raw, values.MiddleOpacity);

            if (pairs.TryGetValue("fps", out raw)) values.Fps = ParseInt(raw, values.Fps);
            if (pairs.TryGetValue("hidecursor", out raw)) values.HideCursor = ParseBool(raw, values.HideCursor);

            return values;
        }

        public void Save(string path)
        {
            string directory = Path.GetDirectoryName(path);
            if (!string.IsNullOrEmpty(directory))
                Directory.CreateDirectory(directory);

            string temporary = path + ".tmp";
            File.WriteAllText(temporary, BuildText(), new UTF8Encoding(false));

            try
            {
                if (File.Exists(path))
                    File.Replace(temporary, path, null);
                else
                    File.Move(temporary, path);

                // ReplaceFile keeps the original timestamp on Windows, so the
                // engine's live-config watcher needs an explicit refresh.
                File.SetLastWriteTimeUtc(path, DateTime.UtcNow);
            }
            catch
            {
                try
                {
                    if (File.Exists(temporary))
                        File.Delete(temporary);
                }
                catch
                {
                    // Keep the original failure as the meaningful error.
                }
                throw;
            }
        }

        public string BuildText()
        {
            StringBuilder text = new StringBuilder();
            text.AppendLine("# Cursor Trail configuration");
            text.AppendLine("# Edited by CursorTrail.exe. The overlay applies changes live.");
            text.AppendLine();
            text.AppendLine("enabled=" + FormatBool(Enabled));
            text.AppendLine("preset=" + (string.IsNullOrEmpty(Preset) ? "cyan" : Preset));
            text.AppendLine();
            text.AppendLine("# Trail appearance");
            text.AppendLine("spriteSize=" + FormatNumber(SpriteSize));
            text.AppendLine("texture=" + (string.IsNullOrEmpty(Texture) ? "assets/cyan/cursortrail.png" : Texture));
            text.AppendLine("trailTint=" + NormalizeOrKeep(TrailTint, "#FFFFFF"));
            text.AppendLine("trailOpacity=" + FormatNumber(TrailOpacity));
            text.AppendLine("trailTaper=" + FormatNumber(TrailTaper));
            text.AppendLine("fadeTime=" + FormatNumber(FadeTime));
            text.AppendLine("fadeExponent=" + FormatNumber(FadeExponent));
            text.AppendLine("spacing=" + FormatNumber(Spacing));
            text.AppendLine("maxParticles=" + MaxParticles.ToString(CultureInfo.InvariantCulture));
            text.AppendLine("additiveTrail=" + FormatBool(AdditiveTrail));
            text.AppendLine("trailEnabled=" + FormatBool(TrailEnabled));
            text.AppendLine();
            text.AppendLine("# Cursor circle and aura");
            text.AppendLine("cursorSize=" + FormatNumber(CursorSize));
            text.AppendLine("auraRadius=" + FormatNumber(AuraRadius));
            text.AppendLine("cursorCoreRatio=" + FormatNumber(CursorCoreRatio));
            text.AppendLine("cursorTexture=" + (string.IsNullOrEmpty(CursorTexture) ? "assets/cyan/cursor.png" : CursorTexture));
            text.AppendLine("cursorTint=" + NormalizeOrKeep(CursorTint, "#FFFFFF"));
            text.AppendLine("cursorOpacity=" + FormatNumber(CursorOpacity));
            text.AppendLine("middleEnabled=" + FormatBool(MiddleEnabled));
            text.AppendLine("middleSize=" + FormatNumber(MiddleSize));
            text.AppendLine("middleTexture=" + (string.IsNullOrEmpty(MiddleTexture) ? "assets/cyan/cursormiddle.png" : MiddleTexture));
            text.AppendLine("middleTint=" + NormalizeOrKeep(MiddleTint, "#FFFFFF"));
            text.AppendLine("middleOpacity=" + FormatNumber(MiddleOpacity));
            text.AppendLine();
            text.AppendLine("# Runtime");
            text.AppendLine("fps=" + Fps.ToString(CultureInfo.InvariantCulture));
            text.AppendLine("hideCursor=" + FormatBool(HideCursor));
            return text.ToString();
        }

        public static bool TryNormalizeHexColor(string raw, out string normalized)
        {
            normalized = null;
            if (raw == null)
                return false;

            string value = raw.Trim();
            if (value.Length != 7 || value[0] != '#')
                return false;

            for (int i = 1; i < value.Length; ++i)
            {
                if (!Uri.IsHexDigit(value[i]))
                    return false;
            }

            normalized = "#" + value.Substring(1).ToUpperInvariant();
            return true;
        }

        public static Color ColorFromHex(string hex, Color fallback)
        {
            string normalized;
            if (!TryNormalizeHexColor(hex, out normalized))
                return fallback;

            byte r = byte.Parse(normalized.Substring(1, 2), NumberStyles.HexNumber, CultureInfo.InvariantCulture);
            byte g = byte.Parse(normalized.Substring(3, 2), NumberStyles.HexNumber, CultureInfo.InvariantCulture);
            byte b = byte.Parse(normalized.Substring(5, 2), NumberStyles.HexNumber, CultureInfo.InvariantCulture);
            return Color.FromRgb(r, g, b);
        }

        private static Dictionary<string, string> ReadPairs(string path)
        {
            Dictionary<string, string> pairs = new Dictionary<string, string>(StringComparer.OrdinalIgnoreCase);
            if (!File.Exists(path))
                return pairs;

            foreach (string rawLine in File.ReadAllLines(path))
            {
                string line = rawLine;
                int comment = FindCommentStart(line);
                if (comment >= 0)
                    line = line.Substring(0, comment);

                line = line.Trim();
                if (line.Length == 0)
                    continue;

                int equals = line.IndexOf('=');
                if (equals < 0)
                    continue;

                string key = line.Substring(0, equals).Trim();
                string value = Unquote(line.Substring(equals + 1).Trim());
                if (key.Length > 0)
                    pairs[key] = value;
            }
            return pairs;
        }

        private static int FindCommentStart(string line)
        {
            for (int i = 0; i < line.Length; ++i)
            {
                if (line[i] == '#' && (i == 0 || char.IsWhiteSpace(line[i - 1])))
                    return i;
            }
            return -1;
        }

        private static string Unquote(string value)
        {
            if (value.Length >= 2 && value[0] == '"' && value[value.Length - 1] == '"')
                return value.Substring(1, value.Length - 2);
            return value;
        }

        private static double ParseDouble(string raw, double fallback)
        {
            double value;
            if (double.TryParse(raw, NumberStyles.Float, CultureInfo.InvariantCulture, out value))
                return value;
            return fallback;
        }

        private static int ParseInt(string raw, int fallback)
        {
            int value;
            if (int.TryParse(raw, NumberStyles.Integer, CultureInfo.InvariantCulture, out value))
                return value;
            return fallback;
        }

        private static bool ParseBool(string raw, bool fallback)
        {
            string value = raw.Trim().ToLowerInvariant();
            if (value == "1" || value == "true" || value == "yes" || value == "on")
                return true;
            if (value == "0" || value == "false" || value == "no" || value == "off")
                return false;
            return fallback;
        }

        private static string FormatBool(bool value)
        {
            return value ? "true" : "false";
        }

        private static string FormatNumber(double value)
        {
            return value.ToString("0.###", CultureInfo.InvariantCulture);
        }

        private static string NormalizeOrKeep(string raw, string fallback)
        {
            string normalized;
            if (TryNormalizeHexColor(raw, out normalized))
                return normalized;
            return fallback;
        }
    }
}
