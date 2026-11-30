using System;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Globalization;
using System.IO;
using System.Reflection;
using System.Runtime.InteropServices;
using System.Windows.Forms;

namespace CursorTrail.UI
{
    internal static class AppRuntime
    {
        public const string EngineResourceName = "CursorTrail.Engine.exe";
        public const string GuardResourceName = "CursorTrail.Guard.exe";
        public const string ConfigResourceName = "config.ini";
        public const string AssetsResourcePrefix = "CursorTrail.UI.assets.";

        private const uint SPI_SETCURSORS = 0x0057;
        private const uint SPIF_SENDCHANGE = 0x0002;
        private const int ENUM_CURRENT_SETTINGS = -1;

        private static readonly string versionToken = BuildVersionToken();

        public static bool IsRuntimeReady { get; private set; }
        public static string PrepareError { get; private set; }

        public static string ConfigDirectory
        {
            get
            {
                return Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),
                                    "CursorTrail");
            }
        }

        public static string ConfigPath
        {
            get { return Path.Combine(ConfigDirectory, "config.ini"); }
        }

        public static string RuntimeRoot
        {
            get { return Path.Combine(ConfigDirectory, "runtime"); }
        }

        public static string VersionToken
        {
            get { return versionToken; }
        }

        public static string RuntimeDirectory
        {
            get { return Path.Combine(RuntimeRoot, versionToken); }
        }

        public static string EnginePath
        {
            get { return Path.Combine(RuntimeDirectory, "CursorTrail.Engine.exe"); }
        }

        public static string GuardPath
        {
            get { return Path.Combine(RuntimeDirectory, "CursorTrail.Guard.exe"); }
        }

        public static void Prepare()
        {
            PrepareError = null;
            IsRuntimeReady = false;

            try
            {
                Directory.CreateDirectory(ConfigDirectory);
                EnsureConfigExists();
            }
            catch (Exception exception)
            {
                PrepareError = "Could not prepare config: " + exception.Message;
                return;
            }

            try
            {
                Directory.CreateDirectory(RuntimeDirectory);
                ExtractResourceIfMissing(EngineResourceName, EnginePath, true);
                ExtractResourceIfMissing(GuardResourceName, GuardPath, true);
                ExtractAssets();
                IsRuntimeReady = true;
            }
            catch (Exception exception)
            {
                PrepareError = "Could not extract runtime files: " + exception.Message;
            }
        }

        public static void RestoreSystemCursors()
        {
            SystemParametersInfo(SPI_SETCURSORS, 0, IntPtr.Zero, SPIF_SENDCHANGE);
        }

        public static int GetMonitorRefreshRate()
        {
            DEVMODE mode = new DEVMODE();
            mode.dmSize = (short)Marshal.SizeOf(typeof(DEVMODE));

            try
            {
                if (EnumDisplaySettings(null, ENUM_CURRENT_SETTINGS, ref mode) && mode.dmDisplayFrequency > 0)
                    return mode.dmDisplayFrequency;
            }
            catch
            {
                // Fall back to a conservative default below.
            }
            return 60;
        }

        public static Icon CreateTrayIcon()
        {
            Bitmap bitmap = new Bitmap(32, 32);
            try
            {
                using (Graphics graphics = Graphics.FromImage(bitmap))
                {
                    graphics.Clear(Color.Transparent);
                    graphics.SmoothingMode = SmoothingMode.AntiAlias;

                    using (SolidBrush disk = new SolidBrush(Color.FromArgb(0x10, 0x13, 0x1A)))
                        graphics.FillEllipse(disk, 1, 1, 30, 30);
                    using (Pen ring = new Pen(Color.FromArgb(0x58, 0xCB, 0xFF), 3))
                        graphics.DrawEllipse(ring, 5, 5, 22, 22);
                    using (SolidBrush dot = new SolidBrush(Color.White))
                        graphics.FillEllipse(dot, 14, 14, 4, 4);
                }
                return Icon.FromHandle(bitmap.GetHicon());
            }
            finally
            {
                bitmap.Dispose();
            }
        }

        private static void EnsureConfigExists()
        {
            if (File.Exists(ConfigPath))
                return;

            Stream resource = Assembly.GetExecutingAssembly().GetManifestResourceStream(ConfigResourceName);
            if (resource == null)
            {
                ConfigValues.CreateDefault().Save(ConfigPath);
                return;
            }

            string temporary = ConfigPath + ".tmp";
            using (resource)
            using (FileStream output = new FileStream(temporary, FileMode.Create, FileAccess.Write, FileShare.None))
            {
                resource.CopyTo(output);
            }

            if (File.Exists(ConfigPath))
                File.Delete(temporary);
            else
                File.Move(temporary, ConfigPath);
        }

        private static void ExtractAssets()
        {
            string[] names = Assembly.GetExecutingAssembly().GetManifestResourceNames();
            for (int i = 0; i < names.Length; ++i)
            {
                string name = names[i];
                if (!name.StartsWith(AssetsResourcePrefix, StringComparison.OrdinalIgnoreCase) ||
                    !name.EndsWith(".png", StringComparison.OrdinalIgnoreCase))
                    continue;

                string relative = name.Substring(AssetsResourcePrefix.Length);
                string extension = Path.GetExtension(relative);
                string stem = extension.Length > 0
                    ? relative.Substring(0, relative.Length - extension.Length)
                    : relative;
                stem = stem.Replace('.', '/');
                string destination = Path.Combine(RuntimeDirectory, "assets",
                                                  (stem + extension).Replace('/', Path.DirectorySeparatorChar));
                ExtractResourceIfMissing(name, destination, false);
            }
        }

        private static void ExtractResourceIfMissing(string resourceName, string destination, bool required)
        {
            if (File.Exists(destination))
                return;

            Stream resource = Assembly.GetExecutingAssembly().GetManifestResourceStream(resourceName);
            if (resource == null)
            {
                if (required)
                    throw new FileNotFoundException("Embedded resource was not found: " + resourceName);
                return;
            }

            string directory = Path.GetDirectoryName(destination);
            if (!string.IsNullOrEmpty(directory))
                Directory.CreateDirectory(directory);

            string temporary = destination + ".tmp";
            using (resource)
            using (FileStream output = new FileStream(temporary, FileMode.Create, FileAccess.Write, FileShare.None))
            {
                resource.CopyTo(output);
            }

            if (File.Exists(destination))
                File.Delete(temporary);
            else
                File.Move(temporary, destination);
        }

        private static string BuildVersionToken()
        {
            string ticks = "0";
            try
            {
                string location = Assembly.GetExecutingAssembly().Location;
                if (!string.IsNullOrEmpty(location) && File.Exists(location))
                    ticks = File.GetLastWriteTimeUtc(location).Ticks.ToString("X16", CultureInfo.InvariantCulture);
            }
            catch
            {
                // The assembly version below is still a usable token.
            }

            string version = Assembly.GetExecutingAssembly().GetName().Version.ToString().Replace('.', '_');
            return ticks + "-" + version;
        }

        [DllImport("user32.dll", EntryPoint = "SystemParametersInfoW", SetLastError = true)]
        private static extern bool SystemParametersInfo(uint uiAction, uint uiParam, IntPtr pvParam, uint fWinIni);

        [DllImport("user32.dll", EntryPoint = "EnumDisplaySettingsW", CharSet = CharSet.Unicode, SetLastError = true)]
        private static extern bool EnumDisplaySettings(string deviceName, int modeNum, ref DEVMODE devMode);

        [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Unicode)]
        private struct DEVMODE
        {
            [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 32)]
            public string dmDeviceName;
            public short dmSpecVersion;
            public short dmDriverVersion;
            public short dmSize;
            public short dmDriverExtra;
            public int dmFields;
            public int dmPositionX;
            public int dmPositionY;
            public int dmDisplayOrientation;
            public int dmDisplayFixedOutput;
            public short dmColor;
            public short dmDuplex;
            public short dmYResolution;
            public short dmTTOption;
            public short dmCollate;
            [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 32)]
            public string dmFormName;
            public short dmLogPixels;
            public int dmBitsPerPel;
            public int dmPelsWidth;
            public int dmPelsHeight;
            public int dmDisplayFlags;
            public int dmDisplayFrequency;
            public int dmICMMethod;
            public int dmICMIntent;
            public int dmMediaType;
            public int dmDitherType;
            public int dmReserved1;
            public int dmReserved2;
            public int dmPanningWidth;
            public int dmPanningHeight;
        }
    }
}
