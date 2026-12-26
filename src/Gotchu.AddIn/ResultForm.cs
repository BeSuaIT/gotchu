using System;
using System.Collections.Generic;
using System.Drawing;
using System.Text;
using System.Windows.Forms;
using Gotchu.Core;

namespace Gotchu.AddIn
{
    /// <summary>Hộp thoại kết quả sau khi Gọt (không dùng task pane).</summary>
    internal sealed class ResultForm : Form
    {
        public ResultForm(StandardId resolved, bool autoDetect, DetectionResult detection, ApplySummary summary, bool isSelection)
        {
            Text = Localization.T("result.window_title");
            try { Icon = RibbonResources.LoadAppIcon(); } catch { }
            StartPosition = FormStartPosition.CenterParent;
            MinimumSize = new Size(580, 520);
            Size = new Size(680, 610);
            ShowInTaskbar = false;
            MaximizeBox = false;
            MinimizeBox = false;
            BackColor = Color.FromArgb(250, 247, 240);
            Font = new Font("Segoe UI", 9.75f);

            Panel header = new Panel();
            header.Dock = DockStyle.Top;
            header.Height = 86;
            header.BackColor = Color.FromArgb(30, 52, 42);
            header.Padding = new Padding(18, 12, 18, 10);
            Controls.Add(header);

            PictureBox logo = new PictureBox();
            logo.Image = RibbonResources.LoadIcon("icon-32.png");
            logo.SizeMode = PictureBoxSizeMode.Zoom;
            logo.Location = new Point(18, 20);
            logo.Size = new Size(44, 44);
            logo.BackColor = Color.Transparent;
            header.Controls.Add(logo);

            Label title = new Label();
            title.AutoSize = true;
            title.UseMnemonic = false;
            title.Text = Localization.T("result.title");
            title.ForeColor = Color.FromArgb(255, 253, 248);
            title.Font = new Font("Cambria", 17f, FontStyle.Bold);
            title.Location = new Point(76, 14);
            header.Controls.Add(title);

            Label subtitle = new Label();
            subtitle.AutoSize = false;
            subtitle.UseMnemonic = false;
            subtitle.Text = Localization.F("result.standard_line", Localization.Standard(resolved),
                Localization.T(isSelection ? "scope.selection" : "scope.document"));
            subtitle.ForeColor = Color.FromArgb(232, 224, 207);
            subtitle.Font = new Font("Segoe UI", 9.5f);
            subtitle.Location = new Point(78, 50);
            subtitle.Size = new Size(580, 24);
            subtitle.Anchor = AnchorStyles.Top | AnchorStyles.Left | AnchorStyles.Right;
            header.Controls.Add(subtitle);

            Panel footer = new Panel();
            footer.Dock = DockStyle.Bottom;
            footer.Height = 90;
            footer.BackColor = Color.FromArgb(245, 240, 230);
            footer.Padding = new Padding(16, 10, 16, 10);
            Controls.Add(footer);

            Label undoLabel = new Label();
            undoLabel.AutoSize = false;
            undoLabel.UseMnemonic = false;
            undoLabel.Location = new Point(18, 14);
            undoLabel.Size = new Size(526, 62);
            undoLabel.Anchor = AnchorStyles.Left | AnchorStyles.Top | AnchorStyles.Right;
            undoLabel.ForeColor = summary.UndoGrouped ? Color.FromArgb(30, 91, 69) : Color.FromArgb(120, 82, 22);
            undoLabel.Font = new Font("Segoe UI", 9f, FontStyle.Bold);
            undoLabel.Text = Localization.T(summary.UndoGrouped ? "result.undo_grouped" : "result.undo_not_grouped");
            footer.Controls.Add(undoLabel);

            Button close = new Button();
            close.Text = Localization.T("options.btn_close");
            close.DialogResult = DialogResult.OK;
            close.Size = new Size(100, 36);
            close.Location = new Point(560, 27);
            close.Anchor = AnchorStyles.Top | AnchorStyles.Right;
            close.FlatStyle = FlatStyle.Flat;
            close.FlatAppearance.BorderColor = Color.FromArgb(180, 165, 140);
            close.BackColor = Color.White;
            close.ForeColor = Color.FromArgb(29, 38, 34);
            footer.Controls.Add(close);
            AcceptButton = close;
            CancelButton = close;

            Panel bodyPanel = new Panel();
            bodyPanel.Dock = DockStyle.Fill;
            bodyPanel.Padding = new Padding(16, 12, 16, 10);
            bodyPanel.BackColor = Color.FromArgb(250, 247, 240);
            Controls.Add(bodyPanel);
            bodyPanel.BringToFront();

            RichTextBox body = new RichTextBox();
            body.Dock = DockStyle.Fill;
            body.ReadOnly = true;
            body.BorderStyle = BorderStyle.None;
            body.BackColor = Color.White;
            body.ForeColor = Color.FromArgb(29, 38, 34);
            body.Font = new Font("Segoe UI", 9.75f);
            body.DetectUrls = false;
            body.Text = BuildSummary(resolved, autoDetect, detection, summary);
            body.Select(0, 0);
            bodyPanel.Controls.Add(body);

            Shown += delegate { body.Focus(); body.Select(0, 0); };
        }

        public static string BuildSummary(StandardId resolved, bool autoDetect, DetectionResult detection, ApplySummary summary)
        {
            StringBuilder sb = new StringBuilder();
            if (autoDetect && detection != null)
            {
                sb.AppendLine(Localization.F("result.auto_detected", Localization.Standard(detection.Standard)));
                List<string> reasons = Localization.Reasons(detection);
                sb.AppendLine(reasons.Count > 0
                    ? Localization.F("result.signals", string.Join("; ", reasons.GetRange(0, Math.Min(5, reasons.Count)).ToArray()))
                    : Localization.T("result.no_signals"));
                sb.AppendLine();
            }

            sb.AppendLine(Localization.T("result.section_text"));
            if (!summary.TextApplied)
            {
                sb.AppendLine(Localization.T("result.text_disabled"));
            }
            else
            {
                AppendCount(sb, Localization.CountLabel("dash"), summary.Counts.Dash);
                AppendCount(sb, Localization.CountLabel("quote"), summary.Counts.Quote);
                AppendCount(sb, Localization.CountLabel("ampersand"), summary.Counts.Ampersand);
                AppendCount(sb, Localization.CountLabel("commaBeforeVa"), summary.Counts.CommaBeforeVa);
                AppendCount(sb, Localization.CountLabel("pageRange"), summary.Counts.PageRange);
                if (summary.Counts.Total == 0)
                    sb.AppendLine(Localization.T("result.no_text_changes"));
                else
                    sb.AppendLine(Localization.F("result.replaced", summary.Replacements, summary.ChangedParagraphs, summary.ProcessedParagraphs));
            }
            sb.AppendLine();

            if (summary.LayoutApplied && summary.LayoutStandard.HasValue)
            {
                sb.AppendLine(Localization.F("result.section_layout", Localization.Standard(summary.LayoutStandard.Value)));
                foreach (KeyValuePair<string, int> pair in summary.LayoutCounts)
                {
                    if (pair.Value > 0) sb.AppendLine("  • " + Localization.StyleKind(pair.Key) + " ×" + pair.Value);
                }
                sb.AppendLine(Localization.T("result.layout_applied"));
                sb.AppendLine();
            }

            if (summary.Notes.Count > 0)
            {
                sb.AppendLine(Localization.T("result.section_notes"));
                foreach (string note in summary.Notes) sb.AppendLine(Localization.F("result.one_note", note));
                sb.AppendLine();
            }

            sb.AppendLine(Localization.T("result.general_note"));
            return sb.ToString();
        }

        private static void AppendCount(StringBuilder sb, string label, int value)
        {
            if (value > 0) sb.AppendLine("  • " + value + " " + label);
        }
    }
}
