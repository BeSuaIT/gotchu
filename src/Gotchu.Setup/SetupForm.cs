using System;
using System.Diagnostics;
using System.Drawing;
using System.Globalization;
using System.Threading.Tasks;
using System.Windows.Forms;

namespace Gotchu.Setup
{
    internal sealed class SetupForm : Form
    {
        private readonly ComboBox cboLanguage = new ComboBox();
        private readonly Label lblTitle = new Label();
        private readonly Label lblSubtitle = new Label();
        private readonly Label lblLangLabel = new Label();
        private readonly Label lblHeadline = new Label();
        private readonly Label lblIntro = new Label();
        private readonly Label lblBullets = new Label();
        private readonly Label lblInfoInstaller = new Label();
        private readonly Label lblInfoWord = new Label();
        private readonly Label lblInfoInstalled = new Label();
        private readonly Label lblLangNote = new Label();
        private readonly Label lblUpdate = new Label();
        private readonly ProgressBar progressBar = new ProgressBar();
        private readonly LinkLabel linkUpdate = new LinkLabel();
        private readonly Button btnInstall = new Button();
        private readonly Button btnUninstall = new Button();
        private readonly Button btnClose = new Button();
        private readonly Label lblCredits = new Label();

        private bool busy;
        private bool updateInProgress;
        private bool suppressLanguageEvent;
        private InstalledInfo installedInfo = new InstalledInfo();
        private string updateKey;
        private object[] updateArgs;

        public SetupForm()
        {
            Text = "Gọt Chữ — Setup";
            StartPosition = FormStartPosition.CenterScreen;
            ClientSize = new Size(660, 600);
            FormBorderStyle = FormBorderStyle.FixedDialog;
            MaximizeBox = false;
            MinimizeBox = false;
            ShowInTaskbar = true;
            BackColor = Color.FromArgb(250, 247, 240);
            Font = new Font("Segoe UI", 9.75f);
            AutoScaleMode = AutoScaleMode.Dpi;
            AutoScaleDimensions = new SizeF(96f, 96f);

            try
            {
                Icon exeIcon = Icon.ExtractAssociatedIcon(Application.ExecutablePath);
                if (exeIcon != null) Icon = exeIcon;
            }
            catch
            {
                // dùng icon mặc định nếu không trích được
            }

            BuildHeader();
            BuildBody();
            BuildFooter();

            // Ngôn ngữ ban đầu: theo bản đã cài (nếu có), nếu chưa thì theo ngôn ngữ Windows.
            InstalledInfo initial = InstallerEngine.GetInstalledInfo();
            string lang = initial.Language;
            if (lang != "vi" && lang != "en")
            {
                try { lang = CultureInfo.CurrentUICulture.TwoLetterISOLanguageName == "vi" ? "vi" : "en"; }
                catch { lang = "vi"; }
            }
            SetupStrings.Lang = lang;
            suppressLanguageEvent = true;
            cboLanguage.SelectedIndex = lang == "en" ? 1 : 0;
            suppressLanguageEvent = false;
            SetupStrings.Lang = cboLanguage.SelectedIndex == 1 ? "en" : "vi";

            cboLanguage.SelectedIndexChanged += OnLanguageChanged;
            btnInstall.Click += OnInstallClicked;
            btnUninstall.Click += OnUninstallClicked;
            btnClose.Click += delegate { Close(); };
            linkUpdate.LinkClicked += OnCheckLinkClicked;

            ApplyLanguage();
        }

        private void BuildHeader()
        {
            Panel header = new Panel();
            header.Dock = DockStyle.Top;
            header.Height = 88;
            header.BackColor = Color.FromArgb(30, 52, 42);
            Controls.Add(header);

            PictureBox logo = new PictureBox();
            try
            {
                Icon exeIcon = Icon.ExtractAssociatedIcon(Application.ExecutablePath);
                if (exeIcon != null) logo.Image = exeIcon.ToBitmap();
            }
            catch
            {
                // ignored
            }
            logo.SizeMode = PictureBoxSizeMode.Zoom;
            logo.Location = new Point(18, 20);
            logo.Size = new Size(48, 48);
            logo.BackColor = Color.Transparent;
            header.Controls.Add(logo);

            lblTitle.AutoSize = true;
            lblTitle.UseMnemonic = false;
            lblTitle.ForeColor = Color.FromArgb(255, 253, 248);
            lblTitle.Font = new Font("Cambria", 20f, FontStyle.Bold);
            lblTitle.Location = new Point(80, 10);
            header.Controls.Add(lblTitle);

            lblSubtitle.AutoSize = true;
            lblSubtitle.UseMnemonic = false;
            lblSubtitle.ForeColor = Color.FromArgb(232, 224, 207);
            lblSubtitle.Font = new Font("Segoe UI", 9.5f);
            lblSubtitle.Location = new Point(83, 48);
            header.Controls.Add(lblSubtitle);

            lblLangLabel.AutoSize = false;
            lblLangLabel.UseMnemonic = false;
            lblLangLabel.TextAlign = ContentAlignment.MiddleRight;
            lblLangLabel.ForeColor = Color.FromArgb(204, 214, 205);
            lblLangLabel.Font = new Font("Segoe UI", 8.25f);
            lblLangLabel.Location = new Point(468, 50);
            lblLangLabel.Size = new Size(174, 18);
            lblLangLabel.Anchor = AnchorStyles.Top | AnchorStyles.Right;
            header.Controls.Add(lblLangLabel);

            cboLanguage.DropDownStyle = ComboBoxStyle.DropDownList;
            cboLanguage.Location = new Point(510, 18);
            cboLanguage.Size = new Size(132, 26);
            cboLanguage.Anchor = AnchorStyles.Top | AnchorStyles.Right;
            cboLanguage.Items.AddRange(new object[] { "Tiếng Việt", "English" });
            header.Controls.Add(cboLanguage);
        }

        private void BuildBody()
        {
            Panel body = new Panel();
            body.Dock = DockStyle.Fill;
            body.BackColor = Color.FromArgb(250, 247, 240);
            Controls.Add(body);
            body.BringToFront();

            lblHeadline.AutoSize = true;
            lblHeadline.UseMnemonic = false;
            lblHeadline.Font = new Font("Segoe UI", 13f, FontStyle.Bold);
            lblHeadline.ForeColor = Color.FromArgb(29, 38, 34);
            lblHeadline.Location = new Point(22, 12);
            body.Controls.Add(lblHeadline);

            lblIntro.AutoSize = false;
            lblIntro.UseMnemonic = false;
            lblIntro.ForeColor = Color.FromArgb(60, 70, 64);
            lblIntro.Location = new Point(22, 44);
            lblIntro.Size = new Size(616, 36);
            lblIntro.Anchor = AnchorStyles.Top | AnchorStyles.Left | AnchorStyles.Right;
            body.Controls.Add(lblIntro);

            lblBullets.AutoSize = false;
            lblBullets.UseMnemonic = false;
            lblBullets.ForeColor = Color.FromArgb(29, 38, 34);
            lblBullets.Font = new Font("Segoe UI", 9.75f);
            lblBullets.Location = new Point(22, 86);
            lblBullets.Size = new Size(616, 88);
            lblBullets.Anchor = AnchorStyles.Top | AnchorStyles.Left | AnchorStyles.Right;
            body.Controls.Add(lblBullets);

            Panel infoPanel = new Panel();
            infoPanel.Location = new Point(22, 180);
            infoPanel.Size = new Size(616, 80);
            infoPanel.Anchor = AnchorStyles.Top | AnchorStyles.Left | AnchorStyles.Right;
            infoPanel.BackColor = Color.White;
            infoPanel.BorderStyle = BorderStyle.FixedSingle;
            body.Controls.Add(infoPanel);

            Label[] infoLabels = { lblInfoInstaller, lblInfoWord, lblInfoInstalled };
            for (int i = 0; i < infoLabels.Length; i++)
            {
                Label l = infoLabels[i];
                l.AutoSize = false;
                l.UseMnemonic = false;
                l.ForeColor = Color.FromArgb(40, 50, 44);
                l.Font = new Font("Segoe UI", 9.5f);
                l.Location = new Point(12, 9 + i * 22);
                l.Size = new Size(590, 20);
                l.Anchor = AnchorStyles.Top | AnchorStyles.Left | AnchorStyles.Right;
                infoPanel.Controls.Add(l);
            }

            lblLangNote.AutoSize = false;
            lblLangNote.UseMnemonic = false;
            lblLangNote.ForeColor = Color.FromArgb(100, 108, 102);
            lblLangNote.Font = new Font("Segoe UI", 8.75f);
            lblLangNote.Location = new Point(22, 266);
            lblLangNote.Size = new Size(616, 34);
            lblLangNote.Anchor = AnchorStyles.Top | AnchorStyles.Left | AnchorStyles.Right;
            body.Controls.Add(lblLangNote);

            lblUpdate.AutoSize = false;
            lblUpdate.UseMnemonic = false;
            lblUpdate.ForeColor = Color.FromArgb(30, 91, 69);
            lblUpdate.Font = new Font("Segoe UI", 9.25f, FontStyle.Bold);
            lblUpdate.Location = new Point(22, 304);
            lblUpdate.Size = new Size(616, 42);
            lblUpdate.Anchor = AnchorStyles.Top | AnchorStyles.Left | AnchorStyles.Right;
            body.Controls.Add(lblUpdate);

            progressBar.Location = new Point(22, 350);
            progressBar.Size = new Size(616, 14);
            progressBar.Anchor = AnchorStyles.Top | AnchorStyles.Left | AnchorStyles.Right;
            progressBar.Visible = false;
            body.Controls.Add(progressBar);

            linkUpdate.AutoSize = true;
            linkUpdate.UseMnemonic = false;
            linkUpdate.LinkColor = Color.FromArgb(142, 27, 22);
            linkUpdate.ActiveLinkColor = Color.FromArgb(179, 38, 30);
            linkUpdate.Font = new Font("Segoe UI", 9f);
            linkUpdate.Location = new Point(22, 374);
            linkUpdate.Anchor = AnchorStyles.Top | AnchorStyles.Left;
            body.Controls.Add(linkUpdate);
        }

        private void BuildFooter()
        {
            Panel footer = new Panel();
            footer.Dock = DockStyle.Bottom;
            footer.Height = 82;
            footer.BackColor = Color.FromArgb(245, 240, 230);
            Controls.Add(footer);

            lblCredits.AutoSize = false;
            lblCredits.UseMnemonic = false;
            lblCredits.ForeColor = Color.FromArgb(112, 120, 114);
            lblCredits.Font = new Font("Segoe UI", 8f);
            lblCredits.Location = new Point(18, 18);
            lblCredits.Size = new Size(246, 44);
            lblCredits.Anchor = AnchorStyles.Left | AnchorStyles.Top;
            footer.Controls.Add(lblCredits);

            btnInstall.Size = new Size(140, 38);
            btnInstall.Location = new Point(280, 22);
            btnInstall.Anchor = AnchorStyles.Top | AnchorStyles.Right;
            StyleButton(btnInstall, true);
            footer.Controls.Add(btnInstall);

            btnUninstall.Size = new Size(114, 38);
            btnUninstall.Location = new Point(428, 22);
            btnUninstall.Anchor = AnchorStyles.Top | AnchorStyles.Right;
            StyleButton(btnUninstall, false);
            footer.Controls.Add(btnUninstall);

            btnClose.Size = new Size(92, 38);
            btnClose.Location = new Point(550, 22);
            btnClose.Anchor = AnchorStyles.Top | AnchorStyles.Right;
            StyleButton(btnClose, false);
            footer.Controls.Add(btnClose);
        }

        private static void StyleButton(Button button, bool primary)
        {
            button.FlatStyle = FlatStyle.Flat;
            button.FlatAppearance.BorderSize = 1;
            if (primary)
            {
                button.BackColor = Color.FromArgb(179, 38, 30);
                button.ForeColor = Color.White;
                button.FlatAppearance.BorderColor = Color.FromArgb(142, 27, 22);
                button.Font = new Font("Segoe UI", 9.75f, FontStyle.Bold);
            }
            else
            {
                button.BackColor = Color.White;
                button.ForeColor = Color.FromArgb(29, 38, 34);
                button.FlatAppearance.BorderColor = Color.FromArgb(180, 165, 140);
                button.Font = new Font("Segoe UI", 9.75f);
            }
        }

        private void OnLanguageChanged(object sender, EventArgs e)
        {
            if (suppressLanguageEvent) return;
            SetupStrings.Lang = cboLanguage.SelectedIndex == 1 ? "en" : "vi";
            ApplyLanguage();
        }

        private string SelectedLanguage
        {
            get { return cboLanguage.SelectedIndex == 1 ? "en" : "vi"; }
        }

        private void ApplyLanguage()
        {
            Text = SetupStrings.T("app.window_title");
            lblTitle.Text = "Gọt Chữ";
            lblSubtitle.Text = SetupStrings.T("app.subtitle");
            lblLangLabel.Text = SetupStrings.T("lang.label");
            lblHeadline.Text = SetupStrings.T("headline");
            lblIntro.Text = SetupStrings.T("intro");
            lblBullets.Text = SetupStrings.T("bullets");
            lblLangNote.Text = SetupStrings.T("lang.note");
            linkUpdate.Text = SetupStrings.T("update.link");
            btnClose.Text = SetupStrings.T("btn.close");
            lblCredits.Text = SetupStrings.T("credits");
            if (updateKey != null) RenderUpdateStatus();
            RefreshInfo();
        }

        private void RefreshInfo()
        {
            installedInfo = InstallerEngine.GetInstalledInfo();
            string platform = InstallerEngine.DetectOfficePlatform();
            string wordValue = platform == "x64" ? SetupStrings.T("word.detected")
                : (platform == "x86" ? SetupStrings.T("word.x86") : SetupStrings.T("word.not_found"));
            string installedValue = installedInfo.Registered
                ? SetupStrings.F("installed.yes", installedInfo.Version ?? "?")
                : SetupStrings.T("installed.no");

            lblInfoInstaller.Text = SetupStrings.F("info.installer", InstallerEngine.Version3);
            lblInfoWord.Text = SetupStrings.F("info.word", wordValue);
            lblInfoInstalled.Text = SetupStrings.F("info.installed", installedValue);
            btnInstall.Text = SetupStrings.T(installedInfo.Registered ? "btn.reinstall" : "btn.install");
            btnUninstall.Text = SetupStrings.T("btn.uninstall");
            SetButtons();
        }

        private void SetButtons()
        {
            bool locked = busy || updateInProgress;
            btnInstall.Enabled = !locked;
            btnUninstall.Enabled = !locked && installedInfo.Registered;
            linkUpdate.Enabled = !locked;
            cboLanguage.Enabled = !locked;
            btnClose.Enabled = !busy;
        }

        private void SetUpdateStatus(string key, params object[] args)
        {
            updateKey = key;
            updateArgs = args ?? new object[0];
            RenderUpdateStatus();
        }

        private void RenderUpdateStatus()
        {
            lblUpdate.Text = updateArgs != null && updateArgs.Length > 0
                ? SetupStrings.F(updateKey, updateArgs)
                : SetupStrings.T(updateKey);
        }

        private void OnInstallClicked(object sender, EventArgs e)
        {
            if (busy || updateInProgress) return;
            if (InstallerEngine.IsWordRunning())
            {
                MessageBox.Show(this, SetupStrings.T("install.word_running"), "Gọt Chữ", MessageBoxButtons.OK, MessageBoxIcon.Warning);
                return;
            }
            if (InstallerEngine.DetectOfficePlatform() == "x86")
            {
                MessageBox.Show(this, SetupStrings.F("install.office_x86", InstallerEngine.Version3), "Gọt Chữ", MessageBoxButtons.OK, MessageBoxIcon.Error);
                return;
            }

            busy = true;
            SetButtons();
            Cursor = Cursors.WaitCursor;
            try
            {
                InstallerEngine.Install(SelectedLanguage);
                RefreshInfo();
                MessageBox.Show(this, SetupStrings.F("install.success", InstallerEngine.Version3), "Gọt Chữ",
                    MessageBoxButtons.OK, MessageBoxIcon.Information);
            }
            catch (Exception ex)
            {
                MessageBox.Show(this, SetupStrings.F("install.failed", ex.Message), "Gọt Chữ",
                    MessageBoxButtons.OK, MessageBoxIcon.Error);
            }
            finally
            {
                Cursor = Cursors.Default;
                busy = false;
                RefreshInfo();
            }
        }

        private void OnUninstallClicked(object sender, EventArgs e)
        {
            if (busy || updateInProgress) return;
            if (InstallerEngine.IsWordRunning())
            {
                MessageBox.Show(this, SetupStrings.T("uninstall.word_running"), "Gọt Chữ", MessageBoxButtons.OK, MessageBoxIcon.Warning);
                return;
            }
            if (MessageBox.Show(this, SetupStrings.T("uninstall.confirm"), "Gọt Chữ", MessageBoxButtons.YesNo, MessageBoxIcon.Question) != DialogResult.Yes)
                return;

            busy = true;
            SetButtons();
            Cursor = Cursors.WaitCursor;
            try
            {
                InstallerEngine.Uninstall();
                RefreshInfo();
                MessageBox.Show(this, SetupStrings.T("uninstall.success"), "Gọt Chữ", MessageBoxButtons.OK, MessageBoxIcon.Information);
            }
            catch (Exception ex)
            {
                MessageBox.Show(this, SetupStrings.F("uninstall.failed", ex.Message), "Gọt Chữ", MessageBoxButtons.OK, MessageBoxIcon.Error);
            }
            finally
            {
                Cursor = Cursors.Default;
                busy = false;
                RefreshInfo();
            }
        }

        private async void OnCheckLinkClicked(object sender, LinkLabelLinkClickedEventArgs e)
        {
            await RunUpdateCheckAsync(true);
        }

        protected override async void OnShown(EventArgs e)
        {
            base.OnShown(e);
            await RunUpdateCheckAsync(false);
        }

        private async Task RunUpdateCheckAsync(bool manual)
        {
            if (updateInProgress) return;
            updateInProgress = true;
            SetButtons();
            progressBar.Style = ProgressBarStyle.Marquee;
            progressBar.MarqueeAnimationSpeed = 30;
            progressBar.Value = 0;
            progressBar.Visible = true;
            SetUpdateStatus("update.checking");
            string phase = "check";

            try
            {
                UpdateInfo info = await UpdateService.CheckAsync();
                if (info == null)
                {
                    progressBar.Visible = false;
                    SetUpdateStatus("update.latest", InstallerEngine.Version3);
                    if (manual)
                    {
                        MessageBox.Show(this, SetupStrings.F("update.latest", InstallerEngine.Version3), SetupStrings.T("update.title"),
                            MessageBoxButtons.OK, MessageBoxIcon.Information);
                    }
                    return;
                }

                SetUpdateStatus("update.downloading", info.LatestVersion);
                MessageBox.Show(this,
                    SetupStrings.F("update.available", info.LatestVersion, InstallerEngine.Version3),
                    SetupStrings.T("update.title"), MessageBoxButtons.OK, MessageBoxIcon.Information);

                string targetPath = UpdateService.GetTargetPath(info);
                phase = "download";
                progressBar.Style = ProgressBarStyle.Continuous;
                progressBar.MarqueeAnimationSpeed = 0;
                progressBar.Minimum = 0;
                progressBar.Maximum = 100;
                progressBar.Value = 0;
                Progress<int> progress = new Progress<int>(delegate(int percent)
                {
                    try
                    {
                        progressBar.Value = Math.Max(0, Math.Min(100, percent));
                    }
                    catch
                    {
                        // ignored
                    }
                });
                await UpdateService.DownloadAsync(info, targetPath, progress);
                bool checksumOk = await UpdateService.VerifyChecksumAsync(info, targetPath);
                if (!checksumOk)
                {
                    try { System.IO.File.Delete(targetPath); } catch { }
                    progressBar.Visible = false;
                    SetUpdateStatus("update.failed_checksum");
                    return;
                }

                SetUpdateStatus("update.downloaded_restart", info.LatestVersion);
                await Task.Delay(900);
                UpdateService.LaunchReplacementAndExit(targetPath);
            }
            catch (Exception ex)
            {
                progressBar.Visible = false;
                if (phase == "download") SetUpdateStatus("update.failed_download", ex.Message);
                else if (manual) SetUpdateStatus("update.failed_check_manual", ex.Message);
                else SetUpdateStatus("update.failed_check_auto");
            }
            finally
            {
                updateInProgress = false;
                progressBar.Style = ProgressBarStyle.Blocks;
                progressBar.MarqueeAnimationSpeed = 0;
                SetButtons();
            }
        }
    }
}
