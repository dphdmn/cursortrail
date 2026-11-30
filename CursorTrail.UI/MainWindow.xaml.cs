using System;
using System.ComponentModel;
using System.Globalization;
using System.IO;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Data;
using System.Windows.Media;
using System.Windows.Media.Imaging;
using Rectangle = System.Windows.Shapes.Rectangle;
using System.Windows.Threading;
using ColorDialog = System.Windows.Forms.ColorDialog;
using DrawingColor = System.Drawing.Color;

namespace CursorTrail.UI
{
    public partial class MainWindow : Window
    {
        private ConfigValues config;
        private readonly DispatcherTimer saveTimer;

        // Sliders with a non-zero Minimum raise ValueChanged while XAML is
        // still being initialized. Starting in the loading state ignores those
        // early events instead of touching controls that do not exist yet.
        private bool loading = true;
        private string statusNote;
        private bool applyingParts;

        public MainWindow()
        {
            InitializeComponent();

            PresetList.ItemsSource = PresetCatalog.Presets;
            BindPartList(CirclePartList, PartCatalog.Circles);
            BindPartList(TrailPartList, PartCatalog.Trails);
            BindPartList(DotPartList, PartCatalog.Middles);

            saveTimer = new DispatcherTimer();
            saveTimer.Interval = TimeSpan.FromMilliseconds(50);
            saveTimer.Tick += SaveTimer_Tick;

            App.StateChanged += App_StateChanged;

            loading = true;
            config = ConfigValues.Load(AppRuntime.ConfigPath);
            ApplyConfigToControls(config);
            loading = false;

            UpdateValueLabels();
            UpdateSwatches();
            UpdatePreview();
            RefreshStatus();
        }

        private static void BindPartList(ListBox list, PartItem[] items)
        {
            ICollectionView view = CollectionViewSource.GetDefaultView(items);
            view.GroupDescriptions.Clear();
            view.GroupDescriptions.Add(new PropertyGroupDescription("Group"));
            view.SortDescriptions.Clear();
            view.SortDescriptions.Add(new SortDescription("Group", ListSortDirection.Ascending));
            view.SortDescriptions.Add(new SortDescription("Name", ListSortDirection.Ascending));
            list.ItemsSource = view;
        }

        private void App_StateChanged(object sender, EventArgs e)
        {
            if (loading)
                return;

            if (EnabledCheckBox.IsChecked.GetValueOrDefault() != App.IsOverlayEnabled)
            {
                bool wasLoading = loading;
                loading = true;
                EnabledCheckBox.IsChecked = App.IsOverlayEnabled;
                loading = wasLoading;
            }

            statusNote = App.StatusNote;
            RefreshStatus();
        }

        private void ApplyConfigToControls(ConfigValues values)
        {
            bool wasLoading = loading;
            loading = true;

            PresetItem preset = PresetCatalog.FindPreset(values.Preset);
            applyingParts = true;
            PresetList.SelectedItem = preset;
            applyingParts = false;
            if (preset != null)
                SyncPartListsToPreset(preset);
            else
                SyncPartListsToConfig();
            UpdateAttribution();

            TrailSizeSlider.Value = values.SpriteSize;
            SpacingSlider.Value = values.Spacing;
            FadeTimeSlider.Value = values.FadeTime;
            FadeExponentSlider.Value = values.FadeExponent;
            MaxParticlesSlider.Value = values.MaxParticles;
            TrailTaperSlider.Value = values.TrailTaper;
            TrailOpacitySlider.Value = values.TrailOpacity;
            AdditiveCheckBox.IsChecked = values.AdditiveTrail;
            TrailEnabledCheckBox.IsChecked = values.TrailEnabled;

            CursorSizeSlider.Value = values.CursorSize;
            AuraRadiusSlider.Value = values.AuraRadius;
            CursorOpacitySlider.Value = values.CursorOpacity;

            MiddleEnabledCheckBox.IsChecked = values.MiddleEnabled;
            MiddleSizeSlider.Value = values.MiddleSize;
            MiddleOpacitySlider.Value = values.MiddleOpacity;

            FpsMonitorCheckBox.IsChecked = values.Fps == 0;
            FpsUnlimitedCheckBox.IsChecked = values.Fps < 0;
            FpsSlider.Value = values.Fps > 0 ? Math.Max(1, Math.Min(1000, values.Fps)) : 144;
            FpsSlider.IsEnabled = values.Fps > 0;
            HideCursorCheckBox.IsChecked = values.HideCursor;
            EnabledCheckBox.IsChecked = App.IsOverlayEnabled;

            loading = wasLoading;
        }

        private void PresetList_SelectionChanged(object sender, SelectionChangedEventArgs e)
        {
            if (loading || applyingParts)
                return;

            PresetItem preset = PresetList.SelectedItem as PresetItem;
            if (preset == null)
                return;

            ApplyPresetToConfig(preset);
            SyncPartListsToPreset(preset);
            ApplyConfigToControls(config);
            saveTimer.Stop();
            WriteControlsToConfig();
            SaveNow();
            UpdateValueLabels();
            UpdateSwatches();
            UpdatePreview();
            statusNote = preset.Label + " applied";
            RefreshStatus();
        }

        private void ApplyPresetToConfig(PresetItem preset)
        {
            config.Preset = preset.Id;
            config.Texture = preset.Folder + "/cursortrail.png";
            config.CursorTexture = preset.Folder + "/cursor.png";
            config.MiddleTexture = preset.Folder + "/cursormiddle.png";

            config.TrailTint = preset.TrailTint;
            config.CursorTint = preset.CursorTint;
            config.MiddleTint = preset.MiddleTint;
            config.SpriteSize = preset.SpriteSize;
            config.CursorSize = preset.CursorSize;
            config.MiddleSize = preset.MiddleSize;
            config.AuraRadius = preset.AuraRadius;
            config.CursorCoreRatio = preset.CoreRatio;
            config.TrailTaper = preset.TrailTaper;
            config.Spacing = preset.Spacing;
            config.FadeTime = preset.FadeTime;
            config.FadeExponent = preset.FadeExponent;
            config.MiddleEnabled = preset.MiddleEnabled;
            config.AdditiveTrail = preset.AdditiveTrail;
            config.TrailEnabled = true;

            config.TrailOpacity = 1.0;
            config.CursorOpacity = 1.0;
            config.MiddleOpacity = 1.0;
        }

        private void PartList_SelectionChanged(object sender, SelectionChangedEventArgs e)
        {
            if (loading || applyingParts)
                return;

            bool wasQuickPreset = PresetCatalog.FindPreset(config.Preset) != null;
            applyingParts = true;
            PresetList.SelectedItem = null;
            applyingParts = false;

            config.Preset = "custom";
            if (wasQuickPreset)
            {
                ApplyComposedDefaults();
                bool wasLoading = loading;
                loading = true;
                TrailSizeSlider.Value = config.SpriteSize;
                SpacingSlider.Value = config.Spacing;
                FadeTimeSlider.Value = config.FadeTime;
                FadeExponentSlider.Value = config.FadeExponent;
                TrailTaperSlider.Value = config.TrailTaper;
                TrailOpacitySlider.Value = config.TrailOpacity;
                CursorSizeSlider.Value = config.CursorSize;
                AuraRadiusSlider.Value = config.AuraRadius;
                CursorOpacitySlider.Value = config.CursorOpacity;
                MiddleSizeSlider.Value = config.MiddleSize;
                MiddleOpacitySlider.Value = config.MiddleOpacity;
                MiddleEnabledCheckBox.IsChecked = config.MiddleEnabled;
                AdditiveCheckBox.IsChecked = config.AdditiveTrail;
                TrailEnabledCheckBox.IsChecked = config.TrailEnabled;
                loading = wasLoading;
            }

            ApplyPartsToConfig();
            saveTimer.Stop();
            WriteControlsToConfig();
            SaveNow();
            UpdateValueLabels();
            UpdateSwatches();
            UpdatePreview();
            UpdateAttribution();
            statusNote = "Custom mix applied - changes apply live";
            RefreshStatus();
        }

        private void ApplyComposedDefaults()
        {
            config.SpriteSize = 16;
            config.CursorSize = 32;
            config.MiddleSize = 9;
            config.AuraRadius = 32;
            config.CursorCoreRatio = 0.35;
            config.TrailTaper = 0.58;
            config.Spacing = 2;
            config.FadeTime = 0.5;
            config.FadeExponent = 1.0;
            config.TrailOpacity = 1.0;
            config.CursorOpacity = 1.0;
            config.MiddleOpacity = 1.0;
            config.AdditiveTrail = true;
            config.TrailEnabled = true;
            config.MiddleEnabled = true;
        }

        private void ApplyPartsToConfig()
        {
            PartItem circle = CirclePartList.SelectedItem as PartItem;
            PartItem trail = TrailPartList.SelectedItem as PartItem;
            PartItem dot = DotPartList.SelectedItem as PartItem;
            if (circle != null)
            {
                config.CursorTexture = circle.Folder + "/cursor.png";
                config.CursorTint = circle.DefaultTint;
            }
            if (trail != null)
            {
                config.Texture = trail.Folder + "/cursortrail.png";
                config.TrailTint = "#FFFFFF";
            }
            if (dot != null)
            {
                config.MiddleTexture = dot.Folder + "/cursormiddle.png";
                config.MiddleTint = dot.DefaultTint;
            }
        }

        private void SyncPartListsToPreset(PresetItem preset)
        {
            applyingParts = true;
            SelectPartByFolder(CirclePartList, PartCatalog.Circles, preset.Folder);
            SelectPartByFolder(TrailPartList, PartCatalog.Trails, preset.Folder);
            SelectPartByFolder(DotPartList, PartCatalog.Middles, preset.Folder);
            applyingParts = false;
        }

        private void SyncPartListsToConfig()
        {
            applyingParts = true;
            SelectPartByFolder(CirclePartList, PartCatalog.Circles, FolderFromTexture(config.CursorTexture));
            SelectPartByFolder(TrailPartList, PartCatalog.Trails, FolderFromTexture(config.Texture));
            SelectPartByFolder(DotPartList, PartCatalog.Middles, FolderFromTexture(config.MiddleTexture));
            applyingParts = false;
        }

        private static void SelectPartByFolder(ListBox list, PartItem[] items, string folder)
        {
            PartItem match = PartCatalog.Find(items, folder);
            list.SelectedItem = match;
            if (match != null)
                list.ScrollIntoView(match);
        }

        private static string FolderFromTexture(string texturePath)
        {
            if (string.IsNullOrEmpty(texturePath))
                return null;
            string normalized = texturePath.Replace('\\', '/');
            if (normalized.StartsWith("assets/", StringComparison.OrdinalIgnoreCase))
                normalized = normalized.Substring("assets/".Length);
            int slash = normalized.IndexOf('/');
            if (slash >= 0)
                normalized = normalized.Substring(0, slash);
            return "assets/" + normalized;
        }

        private void UpdateAttribution()
        {
            PresetItem preset = PresetList.SelectedItem as PresetItem;
            if (preset != null)
            {
                AttributionText.Text = preset.Attribution;
                return;
            }

            PartItem circle = CirclePartList.SelectedItem as PartItem;
            PartItem trail = TrailPartList.SelectedItem as PartItem;
            PartItem dot = DotPartList.SelectedItem as PartItem;
            string c = circle != null ? circle.Creator : "?";
            string t = trail != null ? trail.Creator : "?";
            string d = dot != null ? dot.Creator : "?";
            AttributionText.Text = "Custom mix | Cursor: " + c + " | Middle: " + d + " | Trail: " + t;
        }

        private void SettingSlider_ValueChanged(object sender, RoutedPropertyChangedEventArgs<double> e)
        {
            if (loading)
                return;

            WriteControlsToConfig();
            ScheduleSave();
            UpdateValueLabels();
            UpdatePreview();
            statusNote = "Changes apply live";
            RefreshStatus();
        }

        private void SettingCheckBox_Click(object sender, RoutedEventArgs e)
        {
            if (loading)
                return;

            WriteControlsToConfig();
            ScheduleSave();
            UpdatePreview();
            statusNote = "Changes apply live";
            RefreshStatus();
        }

        private void FpsModeCheckBox_Click(object sender, RoutedEventArgs e)
        {
            if (loading)
                return;

            bool wasLoading = loading;
            loading = true;
            CheckBox source = sender as CheckBox;
            if (source == FpsMonitorCheckBox && FpsMonitorCheckBox.IsChecked == true)
                FpsUnlimitedCheckBox.IsChecked = false;
            else if (source == FpsUnlimitedCheckBox && FpsUnlimitedCheckBox.IsChecked == true)
                FpsMonitorCheckBox.IsChecked = false;
            else
            {
                // Neither selected means custom slider mode.
                FpsMonitorCheckBox.IsChecked = false;
                FpsUnlimitedCheckBox.IsChecked = false;
            }
            FpsSlider.IsEnabled = FpsMonitorCheckBox.IsChecked != true && FpsUnlimitedCheckBox.IsChecked != true;
            loading = wasLoading;

            WriteControlsToConfig();
            ScheduleSave();
            UpdateValueLabels();
            statusNote = "Changes apply live";
            RefreshStatus();
        }

        private void ColorButton_Click(object sender, RoutedEventArgs e)
        {
            if (loading)
                return;

            Button button = sender as Button;
            if (button == null)
                return;

            string element = button.Tag as string;
            Color current;
            if (element == "Middle")
                current = ConfigValues.ColorFromHex(config.MiddleTint, Colors.White);
            else
                return;

            ColorDialog dialog = new ColorDialog();
            dialog.FullOpen = true;
            dialog.Color = DrawingColor.FromArgb(current.R, current.G, current.B);
            try
            {
                if (dialog.ShowDialog() != System.Windows.Forms.DialogResult.OK)
                    return;

                string hex = string.Format(CultureInfo.InvariantCulture,
                    "#{0:X2}{1:X2}{2:X2}", dialog.Color.R, dialog.Color.G, dialog.Color.B);
                if (element == "Middle")
                    config.MiddleTint = hex;

                WriteControlsToConfig();
                ScheduleSave();
                UpdateSwatches();
                UpdatePreview();
                statusNote = element + " color changed - changes apply live";
                RefreshStatus();
            }
            finally
            {
                dialog.Dispose();
            }
        }

        private void EnabledCheckBox_Click(object sender, RoutedEventArgs e)
        {
            if (loading)
                return;

            bool enabled = EnabledCheckBox.IsChecked == true;
            saveTimer.Stop();
            WriteControlsToConfig();
            SaveNow();

            App app = Application.Current as App;
            if (app != null)
                app.SetOverlayEnabledFromSettings(enabled);
        }

        private void ResetButton_Click(object sender, RoutedEventArgs e)
        {
            if (loading)
                return;

            // Reset the look and timing, but do not silently kill a running
            // overlay. The user can still toggle it on the Runtime tab.
            bool enabled = config.Enabled;
            config = ConfigValues.CreateDefault();
            config.Enabled = enabled;

            ApplyConfigToControls(config);
            saveTimer.Stop();
            WriteControlsToConfig();
            SaveNow();
            UpdateValueLabels();
            UpdateSwatches();
            UpdatePreview();
            statusNote = "Defaults restored - overlay state unchanged";
            RefreshStatus();
        }

        private void SaveButton_Click(object sender, RoutedEventArgs e)
        {
            saveTimer.Stop();
            WriteControlsToConfig();
            SaveNow();
        }

        private void CloseButton_Click(object sender, RoutedEventArgs e)
        {
            Hide();
        }

        protected override void OnClosing(CancelEventArgs e)
        {
            if (!App.IsShuttingDown)
            {
                e.Cancel = true;
                Hide();
            }
            base.OnClosing(e);
        }

        private void SaveTimer_Tick(object sender, EventArgs e)
        {
            saveTimer.Stop();
            if (loading)
                return;

            WriteControlsToConfig();
            SaveNow();
        }

        private void ScheduleSave()
        {
            if (loading)
                return;

            saveTimer.Stop();
            saveTimer.Start();
        }

        private void SaveNow()
        {
            try
            {
                config.Save(AppRuntime.ConfigPath);
                statusNote = "Saved - changes apply live";
                App.NotifyConfigChanged();
            }
            catch (Exception exception)
            {
                statusNote = "Could not save config: " + exception.Message;
            }
            RefreshStatus();
        }

        private void WriteControlsToConfig()
        {
            PresetItem preset = PresetList.SelectedItem as PresetItem;
            if (preset != null)
            {
                config.Preset = preset.Id;
                config.Texture = preset.Folder + "/cursortrail.png";
                config.CursorTexture = preset.Folder + "/cursor.png";
                config.MiddleTexture = preset.Folder + "/cursormiddle.png";
            }
            else
            {
                config.Preset = "custom";
                PartItem circle = CirclePartList.SelectedItem as PartItem;
                PartItem trail = TrailPartList.SelectedItem as PartItem;
                PartItem dot = DotPartList.SelectedItem as PartItem;
                if (circle != null) config.CursorTexture = circle.Folder + "/cursor.png";
                if (trail != null) config.Texture = trail.Folder + "/cursortrail.png";
                if (dot != null) config.MiddleTexture = dot.Folder + "/cursormiddle.png";
            }

            config.Enabled = EnabledCheckBox.IsChecked == true;
            config.SpriteSize = TrailSizeSlider.Value;
            config.Spacing = SpacingSlider.Value;
            config.FadeTime = FadeTimeSlider.Value;
            config.FadeExponent = FadeExponentSlider.Value;
            config.MaxParticles = (int)Math.Round(MaxParticlesSlider.Value);
            config.TrailTaper = TrailTaperSlider.Value;
            config.TrailOpacity = TrailOpacitySlider.Value;
            config.AdditiveTrail = AdditiveCheckBox.IsChecked == true;
            config.TrailEnabled = TrailEnabledCheckBox.IsChecked == true;

            config.CursorSize = CursorSizeSlider.Value;
            config.AuraRadius = AuraRadiusSlider.Value;
            config.CursorOpacity = CursorOpacitySlider.Value;

            config.MiddleEnabled = MiddleEnabledCheckBox.IsChecked == true;
            config.MiddleSize = MiddleSizeSlider.Value;
            config.MiddleOpacity = MiddleOpacitySlider.Value;

            if (FpsUnlimitedCheckBox.IsChecked == true)
                config.Fps = -1;
            else if (FpsMonitorCheckBox.IsChecked == true)
                config.Fps = 0;
            else
                config.Fps = Math.Max(1, Math.Min(1000, (int)Math.Round(FpsSlider.Value)));
            config.HideCursor = HideCursorCheckBox.IsChecked == true;
        }

        private void UpdateValueLabels()
        {
            TrailSizeValue.Text = Format(TrailSizeSlider.Value, " px");
            SpacingValue.Text = SpacingSlider.Value <= 0 ? "auto" : Format(SpacingSlider.Value, " px");
            FadeTimeValue.Text = Format(FadeTimeSlider.Value, " s");
            FadeExponentValue.Text = FadeExponentSlider.Value.ToString("0.0", CultureInfo.InvariantCulture);
            MaxParticlesValue.Text = ((int)Math.Round(MaxParticlesSlider.Value)).ToString(CultureInfo.InvariantCulture);
            TrailTaperValue.Text = Percent(TrailTaperSlider.Value);
            TrailOpacityValue.Text = Percent(TrailOpacitySlider.Value);
            CursorSizeValue.Text = Format(CursorSizeSlider.Value, " px");
            AuraRadiusValue.Text = AuraRadiusSlider.Value <= 0
                ? "core only"
                : Format(AuraRadiusSlider.Value, " px");
            CursorOpacityValue.Text = Percent(CursorOpacitySlider.Value);
            MiddleSizeValue.Text = Format(MiddleSizeSlider.Value, " px");
            MiddleOpacityValue.Text = Percent(MiddleOpacitySlider.Value);

            if (FpsUnlimitedCheckBox.IsChecked == true)
                FpsValue.Text = "Unlimited";
            else if (FpsMonitorCheckBox.IsChecked == true)
                FpsValue.Text = "Monitor (" + App.MonitorRefreshRate.ToString(CultureInfo.InvariantCulture) + " Hz)";
            else
                FpsValue.Text = ((int)Math.Round(FpsSlider.Value)).ToString(CultureInfo.InvariantCulture) + " Hz";
        }

        private void UpdateSwatches()
        {
            SetSwatch(MiddleSwatch, config.MiddleTint);
        }

        private static void SetSwatch(Rectangle swatch, string hex)
        {
            swatch.Fill = new SolidColorBrush(ConfigValues.ColorFromHex(hex, Colors.White));
        }

        private void UpdatePreview()
        {
            // Live preview removed; the actual overlay is always the preview.
        }

        private void RefreshStatus()
        {
            string state = App.IsOverlayEnabled ? "Overlay enabled" : "Overlay disabled";
            string text = state + " - changes apply live";
            if (!string.IsNullOrEmpty(statusNote))
                text += " - " + statusNote;
            StatusText.Text = text;
        }

        private static double Clamp01(double value)
        {
            if (value < 0)
                return 0;
            if (value > 1)
                return 1;
            return value;
        }

        private static string Format(double value, string suffix)
        {
            return value.ToString("0.##", CultureInfo.InvariantCulture) + suffix;
        }

        private static string Percent(double value)
        {
            return (value * 100).ToString("0", CultureInfo.InvariantCulture) + "%";
        }
    }
}
