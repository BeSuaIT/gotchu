using System;
using System.Collections.Generic;
using System.Drawing;
using System.Text;
using System.Windows.Forms;
using Gotchu.Core;

namespace Gotchu.AddIn
{
    /// <summary>Hộp thoại tùy chọn & xem trước (không sửa tài liệu).</summary>
    internal sealed class OptionsForm : Form
    {
        private readonly dynamic app;
        private readonly ComboBox cboStandard = new ComboBox();
        private readonly RadioButton radDocument = new RadioButton();
        private readonly RadioButton radSelection = new RadioButton();
        private readonly CheckBox chkText = new CheckBox();
        private readonly CheckBox chkLayout = new CheckBox();
        private readonly TextBox txtInfo = new TextBox();
        private readonly TextBox txtSummary = new TextBox();
        private readonly TextBox txtPreview = new TextBox();
        private readonly Button btnPreview = new Button();
        private readonly Button btnApply = new Button();
        private readonly Button btnClose = new Button();
        private readonly Label lblStandard = MakeLabel("", 12, 12);
        private readonly Label lblPreview = MakeLabel("", 12, 160);

        public bool ApplyRequested;
        public StandardId ResolvedStandard = StandardId.General;
        public bool AutoDetected;
        public DetectionResult Detection;
        public bool UseSelection;
        public bool ApplyTextRules = true;
        public bool ApplyLayoutRules = true;

        public OptionsForm(dynamic app, bool initialSelection)
        {
            this.app = app;
            Text = Localization.T("options.window_title");
            try { Icon = RibbonResources.LoadAppIcon(); } catch { }
            StartPosition = FormStartPosition.CenterParent;
            ClientSize = new Size(980, 810);
            MinimumSize = new Size(900, 740);
            ShowInTaskbar = false;
            MaximizeBox = false;
            MinimizeBox = false;
            BackColor = Color.FromArgb(250, 247, 240);
            Font = new Font("Segoe UI", 9.75f);
            AutoScaleMode = AutoScaleMode.Dpi;
            AutoScaleDimensions = new SizeF(96f, 96f);

            BuildHeader();
            BuildBody(initialSelection);
            BuildFooter();

            cboStandard.SelectedIndex = 0;
            radDocument.Checked = !initialSelection;
            radSelection.Checked = initialSelection;
            chkText.Checked = true;
            chkLayout.Checked = true;
            UpdateStandardInfo();

            cboStandard.SelectedIndexChanged += delegate { InvalidatePreview(); UpdateStandardInfo(); };
            radDocument.CheckedChanged += delegate { InvalidatePreview(); };
            radSelection.CheckedChanged += delegate { InvalidatePreview(); };
            chkText.CheckedChanged += delegate { InvalidatePreview(); };
            chkLayout.CheckedChanged += delegate { InvalidatePreview(); };

            btnPreview.Click += delegate { RunPreview(); };
            btnApply.Click += delegate { RequestApply(); };
            btnClose.Click += delegate { DialogResult = DialogResult.Cancel; Close(); };
            AcceptButton = btnApply;
            CancelButton = btnClose;
        }

        private void BuildHeader()
        {
            Panel header = new Panel();
            header.Dock = DockStyle.Top;
            header.Height = 76;
            header.BackColor = Color.FromArgb(30, 52, 42);
            Controls.Add(header);

            PictureBox logo = new PictureBox();
            logo.Image = RibbonResources.LoadIcon("icon-32.png");
            logo.SizeMode = PictureBoxSizeMode.Zoom;
            logo.Location = new Point(18, 16);
            logo.Size = new Size(44, 44);
            logo.BackColor = Color.Transparent;
            header.Controls.Add(logo);

            Label title = new Label();
            title.AutoSize = true;
            title.UseMnemonic = false;
            title.Text = Localization.T("options.title");
            title.ForeColor = Color.FromArgb(255, 253, 248);
            title.Font = new Font("Cambria", 16f, FontStyle.Bold);
            title.Location = new Point(76, 12);
            header.Controls.Add(title);

            Label subtitle = new Label();
            subtitle.AutoSize = true;
            subtitle.UseMnemonic = false;
            subtitle.Text = Localization.T("options.subtitle");
            subtitle.ForeColor = Color.FromArgb(232, 224, 207);
            subtitle.Font = new Font("Segoe UI", 9.5f);
            subtitle.Location = new Point(78, 45);
            header.Controls.Add(subtitle);
        }

        private void BuildBody(bool initialSelection)
        {
            Panel body = new Panel();
            body.Dock = DockStyle.Fill;
            body.BackColor = Color.FromArgb(250, 247, 240);
            Controls.Add(body);
            body.BringToFront();

            Panel left = new Panel();
            left.Location = new Point(18, 14);
            left.Size = new Size(300, 560);
            left.Anchor = AnchorStyles.Top | AnchorStyles.Left;
            left.BackColor = Color.White;
            left.Padding = new Padding(12);
            body.Controls.Add(left);

            int y = 12;
            lblStandard.Text = Localization.T("options.standard_label");
            lblStandard.Location = new Point(12, y);
            left.Controls.Add(lblStandard);
            y += 22;
            cboStandard.DropDownStyle = ComboBoxStyle.DropDownList;
            cboStandard.Location = new Point(12, y);
            cboStandard.Size = new Size(274, 28);
            cboStandard.Items.AddRange(new object[]
            {
                Localization.T("options.standard.auto"),
                Localization.T("options.standard.general"),
                Localization.T("options.standard.admin"),
                Localization.T("options.standard.apa")
            });
            left.Controls.Add(cboStandard);
            y += 42;

            left.Controls.Add(MakeLabel(Localization.T("options.scope_label"), 12, y));
            y += 22;
            radDocument.Text = Localization.T("options.scope.document");
            radDocument.Location = new Point(12, y);
            radDocument.AutoSize = true;
            radDocument.Checked = !initialSelection;
            left.Controls.Add(radDocument);
            y += 24;
            radSelection.Text = Localization.T("options.scope.selection");
            radSelection.Location = new Point(12, y);
            radSelection.AutoSize = true;
            radSelection.Checked = initialSelection;
            left.Controls.Add(radSelection);
            y += 36;

            left.Controls.Add(MakeLabel(Localization.T("options.what_label"), 12, y));
            y += 22;
            chkText.Text = Localization.T("options.check_text");
            chkText.Location = new Point(12, y);
            chkText.AutoSize = true;
            chkText.Checked = true;
            left.Controls.Add(chkText);
            y += 26;
            chkLayout.Text = Localization.T("options.check_layout");
            chkLayout.Location = new Point(12, y);
            chkLayout.AutoSize = true;
            chkLayout.Checked = true;
            left.Controls.Add(chkLayout);
            y += 34;

            left.Controls.Add(MakeLabel(Localization.T("options.info_label"), 12, y));
            y += 22;
            txtInfo.Multiline = true;
            txtInfo.ReadOnly = true;
            txtInfo.ScrollBars = ScrollBars.Vertical;
            txtInfo.BorderStyle = BorderStyle.FixedSingle;
            txtInfo.BackColor = Color.FromArgb(251, 247, 238);
            txtInfo.ForeColor = Color.FromArgb(60, 70, 64);
            txtInfo.Font = new Font("Segoe UI", 9f);
            txtInfo.Location = new Point(12, y);
            txtInfo.Size = new Size(274, 250);
            txtInfo.Anchor = AnchorStyles.Top | AnchorStyles.Left | AnchorStyles.Right;
            left.Controls.Add(txtInfo);

            Panel right = new Panel();
            right.Location = new Point(330, 14);
            right.Size = new Size(632, 560);
            right.Anchor = AnchorStyles.Top | AnchorStyles.Left | AnchorStyles.Right;
            right.BackColor = Color.White;
            right.Padding = new Padding(12);
            body.Controls.Add(right);

            Label lblSummary = MakeLabel(Localization.T("options.preview_label"), 12, 12);
            right.Controls.Add(lblSummary);

            txtSummary.Multiline = true;
            txtSummary.ReadOnly = true;
            txtSummary.ScrollBars = ScrollBars.Vertical;
            txtSummary.BorderStyle = BorderStyle.FixedSingle;
            txtSummary.BackColor = Color.FromArgb(251, 247, 238);
            txtSummary.ForeColor = Color.FromArgb(29, 38, 34);
            txtSummary.Font = new Font("Segoe UI", 9.5f);
            txtSummary.Location = new Point(12, 36);
            txtSummary.Size = new Size(608, 112);
            txtSummary.Anchor = AnchorStyles.Top | AnchorStyles.Left | AnchorStyles.Right;
            txtSummary.Text = Localization.T("options.preview_placeholder");
            right.Controls.Add(txtSummary);

            lblPreview.Text = Localization.T("options.preview_text_label");
            lblPreview.Location = new Point(12, 160);
            right.Controls.Add(lblPreview);

            txtPreview.Multiline = true;
            txtPreview.ReadOnly = true;
            txtPreview.ScrollBars = ScrollBars.Both;
            txtPreview.WordWrap = false;
            txtPreview.BorderStyle = BorderStyle.FixedSingle;
            txtPreview.BackColor = Color.FromArgb(253, 252, 249);
            txtPreview.ForeColor = Color.FromArgb(29, 38, 34);
            txtPreview.Font = new Font("Consolas", 10f);
            txtPreview.Location = new Point(12, 184);
            txtPreview.Size = new Size(608, 364);
            txtPreview.Anchor = AnchorStyles.Top | AnchorStyles.Bottom | AnchorStyles.Left | AnchorStyles.Right;
            right.Controls.Add(txtPreview);
        }

        private void BuildFooter()
        {
            Panel footer = new Panel();
            footer.Dock = DockStyle.Bottom;
            footer.Height = 90;
            footer.BackColor = Color.FromArgb(245, 240, 230);
            Controls.Add(footer);

            btnClose.Text = Localization.T("options.btn_close");
            btnClose.Size = new Size(96, 36);
            btnClose.Location = new Point(868, 27);
            btnClose.Anchor = AnchorStyles.Top | AnchorStyles.Right;
            StyleButton(btnClose, false);
            footer.Controls.Add(btnClose);

            btnPreview.Text = Localization.T("options.btn_preview");
            btnPreview.Size = new Size(114, 36);
            btnPreview.Location = new Point(744, 27);
            btnPreview.Anchor = AnchorStyles.Top | AnchorStyles.Right;
            StyleButton(btnPreview, false);
            footer.Controls.Add(btnPreview);

            btnApply.Text = Localization.T("options.btn_apply");
            btnApply.Size = new Size(134, 36);
            btnApply.Location = new Point(600, 27);
            btnApply.Anchor = AnchorStyles.Top | AnchorStyles.Right;
            StyleButton(btnApply, true);
            footer.Controls.Add(btnApply);

            Label hint = new Label();
            hint.AutoSize = false;
            hint.UseMnemonic = false;
            hint.Text = Localization.T("options.caution");
            hint.ForeColor = Color.FromArgb(120, 82, 22);
            hint.Font = new Font("Segoe UI", 8.75f);
            hint.Location = new Point(18, 12);
            hint.Size = new Size(560, 66);
            hint.Anchor = AnchorStyles.Left | AnchorStyles.Top | AnchorStyles.Right;
            footer.Controls.Add(hint);
        }

        private static Label MakeLabel(string text, int x, int y)
        {
            Label label = new Label();
            label.AutoSize = true;
            label.Text = text;
            label.ForeColor = Color.FromArgb(79, 90, 84);
            label.Font = new Font("Segoe UI", 8.25f, FontStyle.Bold);
            label.Location = new Point(x, y);
            return label;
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

        private StandardId? SelectedManualStandard()
        {
            switch (cboStandard.SelectedIndex)
            {
                case 1: return StandardId.General;
                case 2: return StandardId.Admin;
                case 3: return StandardId.Apa;
                default: return null;
            }
        }

        private void UpdateStandardInfo()
        {
            StandardId? manual = SelectedManualStandard();
            if (!manual.HasValue)
            {
                chkLayout.Enabled = true;
                StringBuilder sb = new StringBuilder();
                sb.AppendLine(Localization.T("options.auto.line1"));
                sb.AppendLine();
                sb.AppendLine(Localization.T("options.auto.admin"));
                sb.AppendLine(Localization.T("options.auto.academic"));
                sb.AppendLine(Localization.T("options.auto.other"));
                sb.AppendLine();
                sb.AppendLine(Localization.T("options.auto.note"));
                txtInfo.Text = sb.ToString();
                txtInfo.Select(0, 0);
                return;
            }

            StandardId standard = manual.Value;
            chkLayout.Enabled = standard != StandardId.General;
            chkLayout.Checked = standard != StandardId.General;

            StringBuilder text = new StringBuilder();
            text.AppendLine(Localization.Standard(standard));
            text.AppendLine(Localization.GuideShort(standard));
            text.AppendLine();
            text.AppendLine(Localization.T("options.info.rules_heading"));
            string[] bullets = Localization.GuideBullets(standard);
            for (int i = 0; i < bullets.Length; i++) text.AppendLine("• " + bullets[i]);
            text.AppendLine();
            if (standard == StandardId.Admin) text.AppendLine(Localization.T("options.info.admin_note"));
            else if (standard == StandardId.Apa) text.AppendLine(Localization.T("options.info.apa_note"));
            txtInfo.Text = text.ToString();
            txtInfo.Select(0, 0);
        }

        private void InvalidatePreview()
        {
            txtSummary.Text = Localization.T("options.preview_placeholder");
            txtPreview.Text = "";
        }

        private bool ResolveStandard(string text, out StandardId resolved, out DetectionResult detection)
        {
            StandardId? manual = SelectedManualStandard();
            if (manual.HasValue)
            {
                resolved = manual.Value;
                detection = null;
                return false;
            }
            detection = Detector.Detect(text);
            resolved = detection.Standard;
            return true;
        }

        private void RunPreview()
        {
            try
            {
                UseWaitCursor = true;
                bool textOn = chkText.Checked;
                bool layoutOn = chkLayout.Checked;
                bool selection = radSelection.Checked;
                WordSnapshot snapshot = WordAdapter.ReadSnapshot(app, selection, true);
                if (snapshot.Paragraphs.Count == 0)
                {
                    MessageBox.Show(this, Localization.T("options.err_no_paragraphs"), "Gọt Chữ",
                        MessageBoxButtons.OK, MessageBoxIcon.Information);
                    return;
                }

                StandardId resolved;
                DetectionResult detection;
                bool auto = ResolveStandard(snapshot.Text, out resolved, out detection);
                bool wantsLayout = layoutOn && (resolved == StandardId.Admin || resolved == StandardId.Apa);
                if (!textOn && !wantsLayout)
                {
                    MessageBox.Show(this, Localization.T("err.no_action"), "Gọt Chữ",
                        MessageBoxButtons.OK, MessageBoxIcon.Information);
                    return;
                }

                NormalizeResult normalized = textOn
                    ? Normalizer.NormalizeBlock(snapshot.Text, resolved)
                    : new NormalizeResult { Text = snapshot.Text };

                LayoutPlan plan = null;
                if (wantsLayout)
                {
                    List<ParagraphInfo> infos = new List<ParagraphInfo>();
                    for (int i = 0; i < snapshot.Paragraphs.Count; i++)
                    {
                        ParagraphSnapshot p = snapshot.Paragraphs[i];
                        string normalizedParagraph = textOn ? Normalizer.NormalizeText(p.Text, resolved).Text : p.Text;
                        infos.Add(new ParagraphInfo(normalizedParagraph, p.InTable, p.IsCentered, p.IsBold));
                    }
                    plan = resolved == StandardId.Apa ? FormatPlanner.PlanApa(infos) : FormatPlanner.PlanAdmin(infos);
                }

                StringBuilder summary = new StringBuilder();
                summary.AppendLine(Localization.F(auto ? "preview.standard_auto" : "preview.standard_manual", Localization.Standard(resolved)));
                summary.AppendLine(Localization.F("preview.scope", Localization.T(selection ? "scope.selection" : "scope.document"), snapshot.Paragraphs.Count));
                if (auto && detection != null)
                {
                    List<string> reasons = Localization.Reasons(detection);
                    summary.AppendLine(reasons.Count > 0
                        ? Localization.F("preview.signals", string.Join("; ", reasons.GetRange(0, Math.Min(5, reasons.Count)).ToArray()))
                        : Localization.T("preview.no_signals"));
                }
                summary.AppendLine();
                if (textOn)
                {
                    summary.Append(Localization.T("preview.text_prefix"));
                    if (normalized.Counts.Total == 0)
                    {
                        summary.AppendLine(Localization.T("preview.text_none"));
                    }
                    else
                    {
                        List<string> parts = new List<string>();
                        AddCountPart(parts, normalized.Counts.Dash, "dash");
                        AddCountPart(parts, normalized.Counts.Quote, "quote");
                        AddCountPart(parts, normalized.Counts.Ampersand, "ampersand");
                        AddCountPart(parts, normalized.Counts.CommaBeforeVa, "commaBeforeVa");
                        AddCountPart(parts, normalized.Counts.PageRange, "pageRange");
                        summary.AppendLine(Localization.F("preview.changes", normalized.Counts.Total, string.Join(", ", parts.ToArray())));
                    }
                }
                else
                {
                    summary.AppendLine(Localization.T("preview.text_prefix") + Localization.T("preview.text_off"));
                }

                if (plan != null)
                {
                    summary.AppendLine(Localization.F("preview.layout_heading", Localization.Short(resolved)));
                    foreach (KeyValuePair<string, int> pair in plan.Counts)
                    {
                        if (pair.Value > 0) summary.Append("  " + Localization.StyleKind(pair.Key) + " ×" + pair.Value + ";");
                    }
                    summary.AppendLine();
                    summary.AppendLine(Localization.T("preview.layout_note"));
                }

                txtSummary.Text = summary.ToString();
                txtSummary.Select(0, 0);

                const int limit = 30000;
                string previewSource = normalized.Text ?? "";
                bool truncated = previewSource.Length > limit;
                string previewShown = truncated
                    ? previewSource.Substring(0, limit) + "\n" + Localization.F("preview.truncated", previewSource.Length - limit)
                    : previewSource;
                txtPreview.Text = previewShown.Replace("\r\n", "\n").Replace('\r', '\n').Replace("\n", Environment.NewLine);
                txtPreview.Select(0, 0);
            }
            catch (Exception ex)
            {
                UiHelpers.ShowError(this, ex);
            }
            finally
            {
                UseWaitCursor = false;
            }
        }

        private static void AddCountPart(List<string> parts, int value, string key)
        {
            if (value > 0) parts.Add(value + " " + Localization.CountLabel(key));
        }

        private void RequestApply()
        {
            try
            {
                UseWaitCursor = true;
                bool selection = radSelection.Checked;
                bool textOn = chkText.Checked;
                bool layoutOn = chkLayout.Checked;

                // Luôn đọc thử phạm vi để báo lỗi (chưa chọn vùng, tài liệu trống…) trước khi đóng hộp thoại.
                WordSnapshot snapshot = WordAdapter.ReadSnapshot(app, selection, false);

                StandardId resolved;
                DetectionResult detection;
                bool auto = ResolveStandard(snapshot.Text, out resolved, out detection);

                bool wantsLayout = layoutOn && (resolved == StandardId.Admin || resolved == StandardId.Apa);
                if (!textOn && !wantsLayout)
                {
                    MessageBox.Show(this, Localization.T("err.no_action"), "Gọt Chữ",
                        MessageBoxButtons.OK, MessageBoxIcon.Information);
                    return;
                }

                ResolvedStandard = resolved;
                AutoDetected = auto;
                Detection = detection;
                UseSelection = selection;
                ApplyTextRules = textOn;
                ApplyLayoutRules = wantsLayout;
                ApplyRequested = true;
                DialogResult = DialogResult.OK;
                Close();
            }
            catch (Exception ex)
            {
                UiHelpers.ShowError(this, ex);
            }
            finally
            {
                UseWaitCursor = false;
            }
        }
    }
}
