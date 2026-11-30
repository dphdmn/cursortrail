using System;
using System.Diagnostics;
using System.Drawing;
using System.Globalization;
using System.IO;
using System.Threading;
using System.Windows;
using System.Windows.Forms;

namespace CursorTrail.UI
{
    public partial class App : System.Windows.Application
    {
        private const string SingleInstanceName = "CursorTrail.SingleInstance";
        private const string ShowSettingsEventName = "CursorTrail.ShowSettings";

        private Mutex singleInstanceMutex;
        private EventWaitHandle showSettingsEvent;
        private Thread showSettingsListener;
        private NotifyIcon trayIcon;
        private Icon trayIconImage;
        private ContextMenuStrip trayMenu;
        private ToolStripMenuItem toggleItem;
        private Process engineProcess;
        private Process guardProcess;
        private bool shuttingDown;
        private bool isDuplicateInstance;
        private bool stoppingEngine;
        private bool overlayEnabled;
        private string statusNote;
        private MainWindow settingsWindow;

        public static event EventHandler StateChanged;

        public static bool IsShuttingDown
        {
            get
            {
                App app = Current as App;
                return app == null || app.shuttingDown;
            }
        }

        public static bool IsOverlayEnabled
        {
            get
            {
                App app = Current as App;
                return app != null && app.overlayEnabled;
            }
        }

        public static string StatusNote
        {
            get
            {
                App app = Current as App;
                return app == null ? null : app.statusNote;
            }
        }

        public static string ConfigPath
        {
            get { return AppRuntime.ConfigPath; }
        }

        public static string RuntimeDirectory
        {
            get { return AppRuntime.RuntimeDirectory; }
        }

        public static int MonitorRefreshRate
        {
            get { return AppRuntime.GetMonitorRefreshRate(); }
        }

        protected override void OnStartup(StartupEventArgs e)
        {
            base.OnStartup(e);
            ShutdownMode = ShutdownMode.OnExplicitShutdown;

            bool createdNew;
            singleInstanceMutex = new Mutex(true, SingleInstanceName, out createdNew);
            if (!createdNew)
            {
                isDuplicateInstance = true;
                SignalExistingInstance();
                Shutdown();
                return;
            }

            AppRuntime.Prepare();
            CreateTrayIcon();

            try
            {
                showSettingsEvent = new EventWaitHandle(false, EventResetMode.AutoReset, ShowSettingsEventName);
                StartShowSettingsListener();
            }
            catch
            {
                // A second instance simply cannot forward --settings; the tray still works.
            }

            ConfigValues config = ConfigValues.Load(AppRuntime.ConfigPath);
            if (config.Enabled && AppRuntime.IsRuntimeReady)
                SetOverlayEnabled(true, false);
            else
                SetStatus(AppRuntime.PrepareError == null ? "Overlay disabled" : AppRuntime.PrepareError);

            // Always open settings on launch so users can customize immediately.
            ShowSettings();
        }

        protected override void OnExit(ExitEventArgs e)
        {
            shuttingDown = true;
            if (isDuplicateInstance)
            {
                base.OnExit(e);
                return;
            }

            if (showSettingsEvent != null)
            {
                showSettingsEvent.Set();
                showSettingsEvent.Close();
                showSettingsEvent = null;
            }

            StopEngine();
            AppRuntime.RestoreSystemCursors();

            if (trayIcon != null)
            {
                trayIcon.Visible = false;
                trayIcon.Icon = null;
            }
            if (trayIconImage != null)
                trayIconImage.Dispose();
            if (trayMenu != null)
                trayMenu.Dispose();
            if (trayIcon != null)
                trayIcon.Dispose();
            if (guardProcess != null)
                guardProcess.Dispose();
            if (singleInstanceMutex != null)
            {
                try
                {
                    singleInstanceMutex.ReleaseMutex();
                }
                catch
                {
                    // The mutex may already have been abandoned.
                }
                singleInstanceMutex.Close();
            }

            base.OnExit(e);
        }

        public static void SetOverlayEnabled(bool enabled)
        {
            App app = Current as App;
            if (app != null)
                app.SetOverlayEnabled(enabled, true);
        }

        internal void SetOverlayEnabledFromSettings(bool enabled)
        {
            SetOverlayEnabled(enabled, false);
        }

        public static void NotifyConfigChanged()
        {
            App app = Current as App;
            if (app != null)
                app.SignalReloadEvent();
        }

        private void SignalReloadEvent()
        {
            Process process = engineProcess;
            if (process == null)
                return;

            try
            {
                if (process.HasExited)
                    return;
            }
            catch
            {
                return;
            }

            string eventName = "CursorTrail.Reload." + process.Id.ToString(CultureInfo.InvariantCulture);
            try
            {
                using (EventWaitHandle reloadEvent = EventWaitHandle.OpenExisting(eventName))
                {
                    reloadEvent.Set();
                }
            }
            catch
            {
                // Engine may not be ready yet; config is on disk and will be picked up later.
            }
        }

        internal void ShowSettings()
        {
            if (shuttingDown)
                return;

            if (settingsWindow == null || !settingsWindow.IsLoaded)
                settingsWindow = new MainWindow();

            settingsWindow.Show();
            settingsWindow.WindowState = WindowState.Normal;
            settingsWindow.Activate();
        }

        private void SetOverlayEnabled(bool enabled, bool persist)
        {
            if (shuttingDown)
                return;

            if (persist)
            {
                try
                {
                    ConfigValues values = ConfigValues.Load(AppRuntime.ConfigPath);
                    values.Enabled = enabled;
                    values.Save(AppRuntime.ConfigPath);
                }
                catch (Exception exception)
                {
                    SetStatus("Could not update config: " + exception.Message);
                }
            }

            if (enabled)
                StartEngine();
            else
            {
                StopEngine();
                AppRuntime.RestoreSystemCursors();
            }

            overlayEnabled = IsEngineRunning();
            UpdateTrayMenu();

            if (enabled)
                SetStatus(overlayEnabled ? "Overlay enabled" : "Overlay could not start");
            else
                SetStatus("Overlay disabled");
        }

        private void StartEngine()
        {
            if (!AppRuntime.IsRuntimeReady)
            {
                SetStatus(AppRuntime.PrepareError == null
                    ? "Runtime files are not available"
                    : AppRuntime.PrepareError);
                return;
            }

            if (IsEngineRunning())
                return;

            ReleaseEngineProcess();
            StartGuard();

            string arguments = "--parent-pid " + Process.GetCurrentProcess().Id.ToString(CultureInfo.InvariantCulture) +
                               " --live-config --no-ui";
            ProcessStartInfo startInfo = new ProcessStartInfo(AppRuntime.EnginePath, arguments);
            // The engine reads config.ini from its working directory, while
            // Sprite::ResolvePath finds assets next to the executable.
            startInfo.WorkingDirectory = AppRuntime.ConfigDirectory;
            startInfo.UseShellExecute = false;
            startInfo.CreateNoWindow = true;
            startInfo.ErrorDialog = false;

            try
            {
                Process process = new Process();
                process.StartInfo = startInfo;
                process.EnableRaisingEvents = true;
                process.Exited += EngineProcess_Exited;
                process.Start();
                engineProcess = process;
            }
            catch (Exception exception)
            {
                SetStatus("Could not start overlay: " + exception.Message);
            }
        }

        private void StartGuard()
        {
            if (IsTrackedProcessAlive(guardProcess, AppRuntime.GuardPath))
                return;

            if (guardProcess != null)
            {
                guardProcess.Dispose();
                guardProcess = null;
            }

            string arguments = "--parent-pid " + Process.GetCurrentProcess().Id.ToString(CultureInfo.InvariantCulture);
            ProcessStartInfo startInfo = new ProcessStartInfo(AppRuntime.GuardPath, arguments);
            startInfo.WorkingDirectory = AppRuntime.RuntimeDirectory;
            startInfo.UseShellExecute = false;
            startInfo.CreateNoWindow = true;
            startInfo.ErrorDialog = false;

            try
            {
                guardProcess = new Process();
                guardProcess.StartInfo = startInfo;
                guardProcess.Start();
            }
            catch (Exception exception)
            {
                SetStatus("Could not start cursor guard: " + exception.Message);
            }
        }

        private void StopEngine()
        {
            Process process = engineProcess;
            if (process == null)
            {
                overlayEnabled = false;
                return;
            }

            try
            {
                if (process.HasExited)
                {
                    ReleaseEngineProcess();
                    overlayEnabled = false;
                    return;
                }
            }
            catch
            {
                ReleaseEngineProcess();
                overlayEnabled = false;
                return;
            }

            bool signalled = false;
            stoppingEngine = true;
            try
            {
                string eventName = "CursorTrail.Stop." + process.Id.ToString(CultureInfo.InvariantCulture);
                for (int attempt = 0; attempt < 20 && !signalled; ++attempt)
                {
                    try
                    {
                        using (EventWaitHandle stopEvent = EventWaitHandle.OpenExisting(eventName))
                        {
                            stopEvent.Set();
                            signalled = true;
                        }
                    }
                    catch (WaitHandleCannotBeOpenedException)
                    {
                        Thread.Sleep(50);
                    }
                    catch (UnauthorizedAccessException)
                    {
                        break;
                    }
                }

                if (!signalled || !process.WaitForExit(3000))
                {
                    try
                    {
                        process.Kill();
                        process.WaitForExit(3000);
                    }
                    catch
                    {
                        // The process may have exited between the checks.
                    }
                }
            }
            finally
            {
                stoppingEngine = false;
            }

            ReleaseEngineProcess();
            overlayEnabled = false;
        }

        private void EngineProcess_Exited(object sender, EventArgs e)
        {
            if (shuttingDown || stoppingEngine || !object.ReferenceEquals(sender, engineProcess))
                return;

            // Restore immediately on the event thread; the UI update follows on the dispatcher.
            AppRuntime.RestoreSystemCursors();

            Dispatcher.Invoke(new Action(delegate
            {
                if (shuttingDown || stoppingEngine)
                    return;

                ReleaseEngineProcess();
                overlayEnabled = false;
                UpdateTrayMenu();
                SetStatus("Overlay stopped unexpectedly");
            }));
        }

        private bool IsEngineRunning()
        {
            return IsTrackedProcessAlive(engineProcess, AppRuntime.EnginePath);
        }

        private static bool IsTrackedProcessAlive(Process process, string expectedPath)
        {
            if (process == null)
                return false;

            try
            {
                if (process.HasExited)
                    return false;
                return string.Equals(process.MainModule.FileName, expectedPath, StringComparison.OrdinalIgnoreCase);
            }
            catch
            {
                return false;
            }
        }

        private void ReleaseEngineProcess()
        {
            Process process = engineProcess;
            engineProcess = null;
            if (process == null)
                return;

            try
            {
                process.Exited -= EngineProcess_Exited;
            }
            catch
            {
                // Ignore failures from a process that has already exited.
            }
            process.Dispose();
        }

        private void CreateTrayIcon()
        {
            trayMenu = new ContextMenuStrip();

            ToolStripMenuItem settingsItem = new ToolStripMenuItem("Open Settings");
            settingsItem.Click += delegate { ShowSettings(); };

            toggleItem = new ToolStripMenuItem("Enable Cursor");
            toggleItem.Click += delegate { SetOverlayEnabled(!IsOverlayEnabled); };

            ToolStripMenuItem configItem = new ToolStripMenuItem("Open Config File");
            configItem.Click += delegate { OpenConfigFile(); };

            ToolStripMenuItem exitItem = new ToolStripMenuItem("Exit");
            exitItem.Click += delegate { Shutdown(); };

            trayMenu.Items.AddRange(new ToolStripItem[]
            {
                settingsItem,
                toggleItem,
                configItem,
                new ToolStripSeparator(),
                exitItem
            });

            trayIcon = new NotifyIcon();
            trayIconImage = AppRuntime.CreateTrayIcon();
            trayIcon.Icon = trayIconImage;
            trayIcon.Text = "awesucursor v1.0.0";
            trayIcon.ContextMenuStrip = trayMenu;
            trayIcon.DoubleClick += delegate { ShowSettings(); };
            trayIcon.Visible = true;
            UpdateTrayMenu();
        }

        private void UpdateTrayMenu()
        {
            if (toggleItem != null)
                toggleItem.Text = overlayEnabled ? "Disable Cursor" : "Enable Cursor";
            if (trayIcon != null)
                trayIcon.Text = overlayEnabled ? "awesucursor - enabled" : "awesucursor - disabled";
        }

        private static void OpenConfigFile()
        {
            try
            {
                ProcessStartInfo startInfo = new ProcessStartInfo("notepad.exe", "\"" + AppRuntime.ConfigPath + "\"");
                startInfo.UseShellExecute = false;
                Process.Start(startInfo);
            }
            catch (Exception exception)
            {
                App app = Current as App;
                if (app != null)
                    app.SetStatus("Could not open config: " + exception.Message);
            }
        }

        private void SetStatus(string note)
        {
            statusNote = note;
            EventHandler handler = StateChanged;
            if (handler != null)
                handler(this, EventArgs.Empty);
        }

        private void StartShowSettingsListener()
        {
            if (showSettingsEvent == null)
                return;

            showSettingsListener = new Thread(new ThreadStart(delegate
            {
                while (!shuttingDown && showSettingsEvent != null)
                {
                    if (!showSettingsEvent.WaitOne(500))
                        continue;

                    Dispatcher.Invoke(new Action(ShowSettings));
                }
            }));
            showSettingsListener.IsBackground = true;
            showSettingsListener.Start();
        }

        private static bool HasArgument(string[] args, string wanted)
        {
            if (args == null)
                return false;

            for (int i = 0; i < args.Length; ++i)
            {
                if (string.Equals(args[i], wanted, StringComparison.OrdinalIgnoreCase))
                    return true;
            }
            return false;
        }

        private static void SignalExistingInstance()
        {
            try
            {
                using (EventWaitHandle existing = EventWaitHandle.OpenExisting(ShowSettingsEventName))
                {
                    existing.Set();
                }
            }
            catch
            {
                // No running instance is listening, or the event is unavailable.
            }
        }
    }
}
