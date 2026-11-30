using System;
using System.Windows.Media;

namespace CursorTrail.UI
{
    internal sealed class PartItem
    {
        public PartItem(string id, string name, string folder, string group, string accentHex, string defaultTint, string creator)
        {
            Id = id; Name = name; Folder = folder; Group = group; AccentHex = accentHex; DefaultTint = defaultTint; Creator = creator;
        }
        public string Id { get; private set; }
        public string Name { get; private set; }
        public string Folder { get; private set; }
        public string Group { get; private set; }
        public string AccentHex { get; private set; }
        public string DefaultTint { get; private set; }
        public string Creator { get; private set; }
        public SolidColorBrush AccentBrush { get { return Brush(AccentHex); } }
        public string Display { get { return Name; } }
        public string GroupDisplay { get { return Group; } }
        private static SolidColorBrush Brush(string hex)
        {
            try { var c = (Color)ColorConverter.ConvertFromString(hex); var b = new SolidColorBrush(c); b.Freeze(); return b; }
            catch { var b = new SolidColorBrush(Colors.White); b.Freeze(); return b; }
        }
    }

    internal static class PartCatalog
    {
        // Real osuSkinner elements. Default tints are white unless the original preset had a specific tint.
        public static readonly PartItem[] Circles = new PartItem[] {
            new PartItem("anon-ring", "Anonymous Ring", "assets/anon-ring", "Blue", "#57A6FF", "#FFFFFF", "anonymous"),
            new PartItem("archiea7", "ArchieA7", "assets/archiea7", "Cyan", "#84D8F7", "#FFFFFF", "ArchieA7"),
            new PartItem("asenne", "Asenne", "assets/asenne", "Pink", "#DD8CA2", "#FFFFFF", "Asenne"),
            new PartItem("atturbo555", "Atturbo555", "assets/atturbo555", "Cyan", "#34D2FF", "#FFFFFF", "atturbo555"),
            new PartItem("cyan", "Cyan Nova", "assets/cyan", "Cyan", "#57E6FF", "#FFFFFF", "stu00608"),
            new PartItem("frozenpheonix", "FrozenPheonix", "assets/frozenpheonix", "Green", "#49FF49", "#FFFFFF", "FrozenPheonix"),
            new PartItem("gold", "Gold Burst", "assets/gold", "Yellow", "#FFF279", "#FFF4D6", "Bakugou"),
            new PartItem("hookiezi", "Hookiezi", "assets/hookiezi", "Green", "#9BE858", "#FFFFFF", "Hookiezi"),
            new PartItem("kelinimo", "Kelinimo", "assets/kelinimo", "Red", "#FD7070", "#FFFFFF", "kelinimo"),
            new PartItem("kurume", "Kurume", "assets/kurume", "Cyan", "#66CCF0", "#FFFFFF", "dlwnstns99 Jums Kurume"),
            new PartItem("mono", "Mono Sharp", "assets/mono", "White/Gray", "#EBEBEB", "#FFFFFF", "DDK RPK"),
            new PartItem("nekokatzen", "Nekokatzen", "assets/nekokatzen", "Yellow", "#FFF4B7", "#FFFFFF", "Nekokatzen"),
            new PartItem("not-me-lo", "Not Me Lo", "assets/not-me-lo", "Yellow", "#FFE98F", "#FFFFFF", "not me lo"),
            new PartItem("notchewy", "NotChewyTheCat", "assets/notchewy", "Yellow", "#FFE75A", "#FFFFFF", "NotChewyTheCat"),
            new PartItem("rabidpan", "Rabidpan", "assets/rabidpan", "Cyan", "#48E1FE", "#FFFFFF", "anonymous"),
            new PartItem("recia", "Recia", "assets/recia", "Red", "#FA284B", "#FFFFFF", "Recia"),
            new PartItem("rose", "Rose Spark", "assets/rose", "Pink", "#FF9CC8", "#FFFFFF", "osuSkinner user"),
            new PartItem("shikima", "Shikima", "assets/shikima", "Pink", "#DF7197", "#FFFFFF", "Shikima on osu"),
            new PartItem("spook", "Spook", "assets/spook", "Purple", "#DA80FF", "#FFFFFF", "spook"),
            new PartItem("willy", "Willy", "assets/willy", "Red", "#FF0000", "#FFFFFF", "Willy"),
        };

        public static readonly PartItem[] Middles = new PartItem[] {
            new PartItem("anon-ring", "Anonymous Ring", "assets/anon-ring", "White/Gray", "#FFFFFF", "#FFFFFF", "Trigger"),
            new PartItem("archiea7", "ArchieA7", "assets/archiea7", "Purple", "#FF00F0", "#FFFFFF", "Ayreth"),
            new PartItem("asenne", "Asenne", "assets/asenne", "Green", "#73E679", "#FFFFFF", "A M"),
            new PartItem("atturbo555", "Atturbo555", "assets/atturbo555", "White/Gray", "#FFFFFF", "#FFFFFF", "pasi123567"),
            new PartItem("cyan", "Cyan Nova", "assets/cyan", "Blue", "#6B94EF", "#58CBFF", "fghgf"),
            new PartItem("frozenpheonix", "FrozenPheonix", "assets/frozenpheonix", "Yellow", "#F9E355", "#FFFFFF", "Toy Various Artists"),
            new PartItem("gold", "Gold Burst", "assets/gold", "Yellow", "#F8F884", "#FFE28A", "mixed"),
            new PartItem("hookiezi", "Hookiezi", "assets/hookiezi", "Pink", "#FFB2E4", "#FFFFFF", "Clarity"),
            new PartItem("kelinimo", "Kelinimo", "assets/kelinimo", "Yellow", "#F8F885", "#FFFFFF", "Seouless Various Artists"),
            new PartItem("kurume", "Kurume", "assets/kurume", "Red", "#FF0000", "#FFFFFF", "Lots of people"),
            new PartItem("mono", "Mono Sharp", "assets/mono", "White/Gray", "#525252", "#FFFFFF", "Hydrox1"),
            new PartItem("nekokatzen", "Nekokatzen", "assets/nekokatzen", "Blue", "#6A94EF", "#FFFFFF", "Mayoler"),
            new PartItem("not-me-lo", "Not Me Lo", "assets/not-me-lo", "White/Gray", "#D0E6E9", "#FFFFFF", "piska"),
            new PartItem("notchewy", "NotChewyTheCat", "assets/notchewy", "Yellow", "#FFFF35", "#FFFFFF", "anonymous"),
            new PartItem("rabidpan", "Rabidpan", "assets/rabidpan", "White/Gray", "#F5F5F5", "#FFFFFF", "Karthy"),
            new PartItem("recia", "Recia", "assets/recia", "Cyan", "#82D7FF", "#FFFFFF", "anonymous"),
            new PartItem("rose", "Rose Spark", "assets/rose", "Red", "#E56A84", "#FF8FC8", "N a n a k o"),
            new PartItem("shikima", "Shikima", "assets/shikima", "Blue", "#71C3FB", "#FFFFFF", "Seouless Various Artists"),
            new PartItem("spook", "Spook", "assets/spook", "Pink", "#FFA7E0", "#FFFFFF", "Raniemi"),
            new PartItem("willy", "Willy", "assets/willy", "Yellow", "#FFF5D3", "#FFFFFF", "atturbo555"),
        };

        public static readonly PartItem[] Trails = new PartItem[] {
            new PartItem("anon-ring", "Anonymous Ring", "assets/anon-ring", "Orange", "#FAD978", "#FFFFFF", "anonymous"),
            new PartItem("archiea7", "ArchieA7", "assets/archiea7", "Green", "#2DD87E", "#FFFFFF", "remake by Pyorn"),
            new PartItem("asenne", "Asenne", "assets/asenne", "Green", "#00FF87", "#FFFFFF", "cieu sagwayaya megatron is bad silence037"),
            new PartItem("atturbo555", "Atturbo555", "assets/atturbo555", "White/Gray", "#FFFFFF", "#FFFFFF", "anonymous"),
            new PartItem("cyan", "Cyan Nova", "assets/cyan", "Cyan", "#00D5FF", "#58CBFF", "Vostok Sisters"),
            new PartItem("frozenpheonix", "FrozenPheonix", "assets/frozenpheonix", "Yellow", "#FFD902", "#FFFFFF", "NotChewyTheCat"),
            new PartItem("gold", "Gold Burst", "assets/gold", "Yellow", "#FFFF00", "#FFC044", "Hi"),
            new PartItem("hookiezi", "Hookiezi", "assets/hookiezi", "White/Gray", "#E5EFFF", "#FFFFFF", "anonymous"),
            new PartItem("kelinimo", "Kelinimo", "assets/kelinimo", "Cyan", "#27A5E3", "#FFFFFF", "dlwnstns99 Jums Kurume"),
            new PartItem("kurume", "Kurume", "assets/kurume", "Blue", "#B1DDFF", "#FFFFFF", "asuasuyura"),
            new PartItem("mono", "Mono Sharp", "assets/mono", "White/Gray", "#E8E8E8", "#FFFFFF", "DDK RPK"),
            new PartItem("nekokatzen", "Nekokatzen", "assets/nekokatzen", "Blue", "#0078FF", "#FFFFFF", "anonymous"),
            new PartItem("not-me-lo", "Not Me Lo", "assets/not-me-lo", "Red", "#EE0000", "#FFFFFF", "kelinimo"),
            new PartItem("notchewy", "NotChewyTheCat", "assets/notchewy", "Green", "#2EFFAE", "#FFFFFF", "dlwnstns99"),
            new PartItem("rabidpan", "Rabidpan", "assets/rabidpan", "Orange", "#F4D06E", "#FFFFFF", "rabidpan"),
            new PartItem("recia", "Recia", "assets/recia", "Blue", "#67CCFF", "#FFFFFF", "Azur33"),
            new PartItem("rose", "Rose Spark", "assets/rose", "Yellow", "#FFF0A8", "#FF4FA3", "Karthy"),
            new PartItem("shikima", "Shikima", "assets/shikima", "Cyan", "#00DDFF", "#FFFFFF", "anonymous"),
            new PartItem("spook", "Spook", "assets/spook", "Yellow", "#FFE400", "#FFFFFF", "Bakugou"),
            new PartItem("willy", "Willy", "assets/willy", "White/Gray", "#FEFEFE", "#FFFFFF", "Pyjama Miko"),
        };

        public static PartItem Find(PartItem[] items, string folder)
        {
            if (string.IsNullOrEmpty(folder)) return null;
            for (int i = 0; i < items.Length; ++i)
                if (string.Equals(items[i].Folder, folder, StringComparison.OrdinalIgnoreCase)) return items[i];
            return null;
        }
    }
}
