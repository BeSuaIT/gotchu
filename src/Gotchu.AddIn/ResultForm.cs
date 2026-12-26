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
            Text = "Gọt Chữ — Kết quả";
            StartPosition = FormStartPosition.CenterParent;
            MinimumSize = new Size(560, 440);
            Size = new Size(660, 560);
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
            title.Text = "Đã gọt xong";
            title.ForeColor = Color.FromArgb(255, 253, 248);
            title.Font = new Font("Cambria", 17f, FontStyle.Bold);
            title.Location = new Point(76, 14);
            header.Controls.Add(title);

            Label subtitle = new Label();
            subtitle.AutoSize = false;
            subtitle.Text = "Chuẩn: " + Labels.Standard(resolved) + " · " + (isSelection ? "vùng chọn" : "toàn bộ tài liệu");
            subtitle.ForeColor = Color.FromArgb(232, 224, 207);
            subtitle.Font = new Font("Segoe UI", 9.5f);
            subtitle.Location = new Point(78, 50);
            subtitle.Size = new Size(560, 24);
            subtitle.Anchor = AnchorStyles.Top | AnchorStyles.Left | AnchorStyles.Right;
            header.Controls.Add(subtitle);

            Panel footer = new Panel();
            footer.Dock = DockStyle.Bottom;
            footer.Height = 58;
            footer.BackColor = Color.FromArgb(245, 240, 230);
            footer.Padding = new Padding(16, 10, 16, 10);
            Controls.Add(footer);

            Label undoLabel = new Label();
            undoLabel.AutoSize = false;
            undoLabel.Location = new Point(18, 17);
            undoLabel.Size = new Size(470, 30);
            undoLabel.Anchor = AnchorStyles.Left | AnchorStyles.Top | AnchorStyles.Right;
            undoLabel.ForeColor = summary.UndoGrouped ? Color.FromArgb(30, 91, 69) : Color.FromArgb(120, 82, 22);
            undoLabel.Font = new Font("Segoe UI", 9f, FontStyle.Bold);
            undoLabel.Text = summary.UndoGrouped
                ? "Nhấn Ctrl+Z để hoàn tác toàn bộ lần Gọt này."
                : "Lưu ý: lần Gọt này chưa gom được vào một bước hoàn tác — hãy kiểm tra trước khi tiếp tục.";
            footer.Controls.Add(undoLabel);

            Button close = new Button();
            close.Text = "Đóng";
            close.DialogResult = DialogResult.OK;
            close.Size = new Size(96, 34);
            close.Location = new Point(540, 12);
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
                sb.AppendLine("Tự động nhận diện: " + Labels.Standard(detection.Standard));
                List<string> reasons = Detector.ReasonsFor(detection);
                sb.AppendLine(reasons.Count > 0
                    ? "Dấu hiệu: " + string.Join("; ", reasons.GetRange(0, Math.Min(5, reasons.Count)).ToArray()) + "."
                    : "Không thấy dấu hiệu hành chính hay học thuật rõ ràng — dùng Quy định chung.");
                sb.AppendLine();
            }

            sb.AppendLine("KÝ TỰ & DẤU CÂU");
            if (!summary.TextApplied)
            {
                sb.AppendLine("  • Không sửa ký tự & dấu câu (đang tắt).");
            }
            else
            {
                AppendCount(sb, "gạch dài → gạch ngắn", summary.Counts.Dash);
                AppendCount(sb, "nháy thẳng → nháy cong", summary.Counts.Quote);
                AppendCount(sb, "“&” → “và”", summary.Counts.Ampersand);
                AppendCount(sb, "bỏ phẩy trước “và”", summary.Counts.CommaBeforeVa);
                AppendCount(sb, "khoảng số → gạch en dash", summary.Counts.PageRange);
                if (summary.Counts.Total == 0)
                    sb.AppendLine("  • Không có ký tự/dấu câu cần sửa.");
                else
                    sb.AppendLine("  → Đã sửa " + summary.Replacements + " vị trí trong " + summary.ChangedParagraphs + " đoạn (đã kiểm tra " + summary.ProcessedParagraphs + " đoạn).");
            }
            sb.AppendLine();

            if (summary.LayoutApplied && summary.LayoutStandard.HasValue)
            {
                sb.AppendLine("THỂ THỨC — " + Labels.Standard(summary.LayoutStandard.Value));
                if (summary.LayoutCounts.Count > 0)
                {
                    foreach (KeyValuePair<string, int> pair in summary.LayoutCounts)
                    {
                        if (pair.Value > 0) sb.AppendLine("  • " + Labels.StyleKind(pair.Key) + " ×" + pair.Value);
                    }
                }
                sb.AppendLine("  → Đã áp dụng cho toàn bộ đoạn cấp thân tài liệu (bỏ qua định dạng bố cục của đoạn trong bảng).");
                sb.AppendLine();
            }

            if (summary.Notes.Count > 0)
            {
                sb.AppendLine("GHI CHÚ");
                foreach (string note in summary.Notes) sb.AppendLine("  • " + note);
                sb.AppendLine();
            }

            sb.AppendLine("Ghi chú chung: chỉ ký tự đích được thay đổi; định dạng xung quanh (in đậm/nghiêng/cỡ chữ/màu) được giữ nguyên. Không xử lý footnote, endnote, hộp văn bản, shape, comment hay tracked changes.");
            return sb.ToString();
        }

        private static void AppendCount(StringBuilder sb, string label, int value)
        {
            if (value > 0) sb.AppendLine("  • " + value + " " + label);
        }
    }
}
