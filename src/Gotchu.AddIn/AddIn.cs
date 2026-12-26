using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Drawing;
using System.Runtime.InteropServices;
using System.Windows.Forms;
using Extensibility;
using Gotchu.Core;
using Microsoft.Office.Core;

namespace Gotchu.AddIn
{
    /// <summary>
    /// COM Add-in cho Microsoft Word: hiển thị trong Word Options → Add-ins → COM Add-ins,
    /// đăng ký một tab ribbon “Gọt Chữ” và một nhóm “Gọt Chữ” trên tab Home.
    /// </summary>
    [ComVisible(true)]
    [Guid("0F317010-C158-4190-AF30-F3203BD84317")]
    [ProgId("Gotchu.WordAddIn")]
    [ClassInterface(ClassInterfaceType.AutoDual)]
    public sealed class GotchuAddIn : IDTExtensibility2, IRibbonExtensibility
    {
        private const string RulesUrl = "https://github.com/BeSuaIT/gotchu/blob/main/docs/QUY-TAC.md";
        private const string GuideUrl = "https://github.com/BeSuaIT/gotchu/blob/main/docs/CAI-DAT.md";
        private const string IssuesUrl = "https://github.com/BeSuaIT/gotchu/issues";

        private static readonly HashSet<string> LargeIconControls = new HashSet<string>
        {
            "btnHomeQuick", "btnHomeSelection", "btnHomeOptions",
            "btnQuick", "btnToggleSelection", "btnOptions",
            "btnGeneral", "btnAdmin", "btnApa", "btnRules", "btnGuide", "btnIssues"
        };

        // Word có thể tạo nhiều instance COM của lớp add-in (một cho IDTExtensibility2,
        // một cho ribbon callbacks). Trạng thái kết nối và lựa chọn vì vậy phải là static
        // để mọi callback nhìn thấy cùng một giá trị.
        private static dynamic app;
        private static IRibbonUI ribbon;
        private readonly Dictionary<string, stdole.IPictureDisp> imageCache = new Dictionary<string, stdole.IPictureDisp>();

        /// <summary>Bật: các nút Gọt chỉ xử lý vùng chọn. Tắt: toàn bộ tài liệu.</summary>
        private static bool UseSelection;

        // ------------------------------------------------------------------
        // IDTExtensibility2
        // ------------------------------------------------------------------
        static GotchuAddIn()
        {
            Localization.ApplyFromRegistry();
        }

        public void OnConnection(object Application, ext_ConnectMode ConnectMode, object AddInInst, ref Array custom)
        {
            Localization.ApplyFromRegistry();
            app = Application;
            Log.Info("OnConnection mode=" + ConnectMode + " lang=" + Localization.Lang);
        }

        public void OnDisconnection(ext_DisconnectMode RemoveMode, ref Array custom)
        {
            Log.Info("OnDisconnection mode=" + RemoveMode);
            app = null;
            ribbon = null;
        }

        public void OnAddInsUpdate(ref Array custom) { }

        public void OnStartupComplete(ref Array custom)
        {
            Log.Info("OnStartupComplete");
        }

        public void OnBeginShutdown(ref Array custom) { }

        // ------------------------------------------------------------------
        // IRibbonExtensibility + ribbon callbacks
        // ------------------------------------------------------------------
        public string GetCustomUI(string ribbonID)
        {
            try
            {
                Localization.ApplyFromRegistry();
                return RibbonResources.LoadRibbonXml();
            }
            catch (Exception ex)
            {
                Log.Error("GetCustomUI", ex);
                return "";
            }
        }

        public void OnRibbonLoaded(IRibbonUI ribbonObject)
        {
            ribbon = ribbonObject;
            Log.Info("Ribbon loaded");
        }

        public bool GetPressed(IRibbonControl control)
        {
            string id = control == null ? "" : (control.Id ?? "");
            if (id == "btnToggleSelection" || id == "btnHomeSelection") return UseSelection;
            return false;
        }

        public stdole.IPictureDisp GetImage(IRibbonControl control)
        {
            string id = control == null ? "" : (control.Id ?? "");
            string file = LargeIconControls.Contains(id) ? "icon-32.png" : "icon-16.png";
            try
            {
                stdole.IPictureDisp cached;
                if (imageCache.TryGetValue(file, out cached)) return cached;
                Image image = RibbonResources.LoadIcon(file);
                if (image == null) return null;
                stdole.IPictureDisp picture = PictureConverter.Convert(image);
                imageCache[file] = picture;
                return picture;
            }
            catch (Exception ex)
            {
                Log.Error("GetImage " + id, ex);
                return null;
            }
        }

        // Toggle button nhận thêm tham số pressed (trạng thái mới sau khi bấm).
        public void OnToggle(IRibbonControl control, bool pressed)
        {
            try
            {
                string id = control == null ? "" : (control.Id ?? "");
                if (id == "btnToggleSelection" || id == "btnHomeSelection")
                {
                    UseSelection = pressed;
                    InvalidateRibbon();
                    UpdateScopeStatus();
                }
            }
            catch (Exception ex)
            {
                Log.Error("OnToggle", ex);
                UiHelpers.ShowError(UiHelpers.OwnerFromApp(app), ex);
            }
        }

        private void UpdateScopeStatus()
        {
            try
            {
                if (app != null)
                {
                    app.StatusBar = Localization.T(UseSelection ? "status.selection" : "status.document");
                }
            }
            catch
            {
                // ignored
            }
        }

        public void OnAction(IRibbonControl control)
        {
            string id = control == null ? "" : (control.Id ?? "");
            try
            {
                switch (id)
                {
                    case "btnToggleSelection":
                    case "btnHomeSelection":
                        ToggleSelection();
                        break;
                    case "btnQuick":
                    case "btnHomeQuick":
                        RunQuick();
                        break;
                    case "btnGeneral":
                        RunPreset(StandardId.General);
                        break;
                    case "btnAdmin":
                        RunPreset(StandardId.Admin);
                        break;
                    case "btnApa":
                        RunPreset(StandardId.Apa);
                        break;
                    case "btnOptions":
                    case "btnHomeOptions":
                        ShowOptions();
                        break;
                    case "btnRules":
                        OpenUrl(RulesUrl);
                        break;
                    case "btnGuide":
                        OpenUrl(GuideUrl);
                        break;
                    case "btnIssues":
                        OpenUrl(IssuesUrl);
                        break;
                    default:
                        Log.Info("OnAction không rõ: " + id);
                        break;
                }
            }
            catch (Exception ex)
            {
                Log.Error("OnAction " + id, ex);
                UiHelpers.ShowError(UiHelpers.OwnerFromApp(app), ex);
            }
        }

        private void InvalidateRibbon()
        {
            try
            {
                if (ribbon == null) return;
                ribbon.Invalidate();
            }
            catch (Exception ex)
            {
                Log.Error("InvalidateRibbon", ex);
            }
        }

        private void ToggleSelection()
        {
            UseSelection = !UseSelection;
            InvalidateRibbon();
            UpdateScopeStatus();
        }

        private void RunQuick()
        {
            IWin32Window owner = UiHelpers.OwnerFromApp(app);
            try
            {
                if (app == null) throw new InvalidOperationException(Localization.T("err.not_connected"));
                bool useSelection = UseSelection;
                WordSnapshot snapshot = WordAdapter.ReadSnapshot(app, useSelection, false);
                DetectionResult detection = Detector.Detect(snapshot.Text);
                StandardId resolved = detection.Standard;
                bool layout = resolved != StandardId.General;
                ApplySummary summary = WordAdapter.Apply(app, useSelection, resolved, true, layout);
                ShowResult(resolved, true, detection, summary, useSelection);
            }
            catch (Exception ex)
            {
                UiHelpers.ShowError(owner, ex);
            }
        }

        private void RunPreset(StandardId standard)
        {
            IWin32Window owner = UiHelpers.OwnerFromApp(app);
            try
            {
                bool useSelection = UseSelection;
                bool layout = standard != StandardId.General;
                ApplySummary summary = WordAdapter.Apply(app, useSelection, standard, true, layout);
                ShowResult(standard, false, null, summary, useSelection);
            }
            catch (Exception ex)
            {
                UiHelpers.ShowError(owner, ex);
            }
        }

        private void ShowResult(StandardId resolved, bool autoDetect, DetectionResult detection, ApplySummary summary, bool useSelection)
        {
            IWin32Window owner = UiHelpers.OwnerFromApp(app);
            using (ResultForm form = new ResultForm(resolved, autoDetect, detection, summary, useSelection))
            {
                if (owner != null) form.ShowDialog(owner);
                else form.ShowDialog();
            }
        }

        private void ShowOptions()
        {
            IWin32Window owner = UiHelpers.OwnerFromApp(app);
            OptionsForm form = null;
            try
            {
                form = new OptionsForm(app, UseSelection);
                DialogResult result = owner != null ? form.ShowDialog(owner) : form.ShowDialog();
                if (result != DialogResult.OK || !form.ApplyRequested) return;

                // Đồng bộ nút “Chỉ vùng chọn” trên ribbon với phạm vi vừa chọn trong hộp thoại.
                if (UseSelection != form.UseSelection)
                {
                    UseSelection = form.UseSelection;
                    InvalidateRibbon();
                }

                UseSelection = form.UseSelection;
                IWin32Window applyOwner = UiHelpers.OwnerFromApp(app);
                try
                {
                    ApplySummary summary = WordAdapter.Apply(
                        app, form.UseSelection, form.ResolvedStandard, form.ApplyTextRules, form.ApplyLayoutRules);
                    ShowResult(form.ResolvedStandard, form.AutoDetected, form.Detection, summary, form.UseSelection);
                }
                catch (Exception ex)
                {
                    UiHelpers.ShowError(applyOwner, ex);
                }
            }
            catch (Exception ex)
            {
                UiHelpers.ShowError(owner, ex);
            }
            finally
            {
                if (form != null) form.Dispose();
            }
        }

        private void OpenUrl(string url)
        {
            try
            {
                Process.Start(url);
            }
            catch (Exception ex)
            {
                UiHelpers.ShowError(UiHelpers.OwnerFromApp(app),
                    new InvalidOperationException(Localization.F("err.browser_open", ex.Message), ex));
            }
        }
    }
}
