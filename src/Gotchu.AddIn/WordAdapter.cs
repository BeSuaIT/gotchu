using System;
using System.Collections.Generic;
using System.Runtime.InteropServices;
using System.Text;
using Gotchu.Core;

namespace Gotchu.AddIn
{
    public sealed class ParagraphSnapshot
    {
        public string Text;
        public int Start;
        public bool InTable;
        public bool IsCentered;
        public bool IsBold;
    }

    public sealed class WordSnapshot
    {
        public List<ParagraphSnapshot> Paragraphs = new List<ParagraphSnapshot>();
        public string Text = "";
        public bool IsSelection;
    }

    public sealed class ApplySummary
    {
        public Counts Counts = new Counts();
        public int ProcessedParagraphs;
        public int Replacements;
        public int ChangedParagraphs;
        public bool TextApplied;
        public bool LayoutApplied;
        public StandardId? LayoutStandard;
        public Dictionary<string, int> LayoutCounts = new Dictionary<string, int>();
        public List<string> Notes = new List<string>();
        public bool UndoGrouped;
    }

    /// <summary>
    /// Cầu nối Word Object Model (late binding). Đọc toàn bộ dữ liệu cần thiết trước,
    /// kiểm tra vị trí ký tự, rồi mới ghi trong một UndoRecord duy nhất.
    /// </summary>
    public static class WordAdapter
    {
        private const int WdWithInTable = 12;
        private const int WdMainTextStory = 1;
        private const int WdSelectionIP = 1;
        private const int WdFieldPage = 33;
        private const int WdCollapseStart = 1;

        public static string CleanParagraphText(string raw)
        {
            if (raw == null) return "";
            return raw.TrimEnd('\r', '\n', '\a', '\u0007');
        }

        private static bool IsBlank(string text)
        {
            return string.IsNullOrEmpty(text) || text.Trim().Length == 0;
        }

        public static WordSnapshot ReadSnapshot(dynamic app, bool useSelection, bool includeLayoutInfo)
        {
            if (app == null) throw new InvalidOperationException("Chưa kết nối được với Microsoft Word.");
            dynamic doc = GetActiveDocument(app);

            WordSnapshot snapshot = new WordSnapshot();
            snapshot.IsSelection = useSelection;
            dynamic paragraphs;

            if (useSelection)
            {
                dynamic selection = app.Selection;
                int storyType = Convert.ToInt32(selection.StoryType);
                if (storyType != WdMainTextStory)
                {
                    throw new InvalidOperationException(
                        "Vùng chọn phải nằm trong phần thân tài liệu (không chọn trong header/footer, footnote hay hộp văn bản).");
                }
                int selType = Convert.ToInt32(selection.Type);
                if (selType == WdSelectionIP || IsBlank((string)selection.Text))
                {
                    throw new InvalidOperationException(
                        "Chưa có vùng chọn nào trong tài liệu. Hãy bôi đen đoạn cần Gọt hoặc tắt “Chỉ vùng chọn”.");
                }
                paragraphs = selection.Paragraphs;
            }
            else
            {
                paragraphs = doc.Paragraphs;
            }

            int count = Convert.ToInt32(paragraphs.Count);
            StringBuilder all = new StringBuilder();
            for (int i = 1; i <= count; i++)
            {
                dynamic paragraph = paragraphs.Item(i);
                dynamic range = paragraph.Range;
                string raw = (string)range.Text;
                ParagraphSnapshot item = new ParagraphSnapshot();
                item.Text = CleanParagraphText(raw);
                item.Start = Convert.ToInt32(range.Start);

                if (includeLayoutInfo)
                {
                    item.InTable = Convert.ToBoolean(range.Information(WdWithInTable));
                    item.IsCentered = Convert.ToInt32(paragraph.Format.Alignment) == 1;
                    item.IsBold = Convert.ToInt32(range.Font.Bold) == -1;
                }

                snapshot.Paragraphs.Add(item);
                if (i > 1) all.Append('\n');
                all.Append(item.Text);
            }

            snapshot.Text = all.ToString();
            return snapshot;
        }

        private static dynamic GetActiveDocument(dynamic app)
        {
            try
            {
                int docs = Convert.ToInt32(app.Documents.Count);
                if (docs == 0) throw new InvalidOperationException("Chưa có tài liệu nào đang mở trong Word.");
                dynamic doc = app.ActiveDocument;
                if (doc == null) throw new InvalidOperationException("Chưa có tài liệu nào đang mở trong Word.");
                return doc;
            }
            catch (InvalidOperationException)
            {
                throw;
            }
            catch (Exception ex)
            {
                throw new InvalidOperationException("Chưa có tài liệu nào đang mở trong Word. (" + ex.Message + ")", ex);
            }
        }

        private static int AlignToWord(PlanAlign align)
        {
            switch (align)
            {
                case PlanAlign.Center: return 1;
                case PlanAlign.Right: return 2;
                case PlanAlign.Justify: return 3;
                default: return 0;
            }
        }

        private static void ApplyParagraphStyle(dynamic paragraph, ParagraphStyle style)
        {
            if (style == null) return;
            dynamic fmt = paragraph.Format;
            if (style.Align.HasValue) fmt.Alignment = AlignToWord(style.Align.Value);
            if (style.FirstLineIndent.HasValue) fmt.FirstLineIndent = style.FirstLineIndent.Value;
            if (style.LeftIndent.HasValue) fmt.LeftIndent = style.LeftIndent.Value;
            if (style.RightIndent.HasValue) fmt.RightIndent = style.RightIndent.Value;
            if (style.LineSpacingRule.HasValue) fmt.LineSpacingRule = style.LineSpacingRule.Value;
            if (style.SpaceBefore.HasValue) fmt.SpaceBefore = style.SpaceBefore.Value;
            if (style.SpaceAfter.HasValue) fmt.SpaceAfter = style.SpaceAfter.Value;

            if (style.Font != null)
            {
                dynamic font = paragraph.Range.Font;
                if (style.Font.Size.HasValue) font.Size = style.Font.Size.Value;
                if (style.Font.Bold.HasValue) font.Bold = style.Font.Bold.Value ? -1 : 0;
                if (style.Font.Italic.HasValue) font.Italic = style.Font.Italic.Value ? -1 : 0;
            }
        }

        public static ApplySummary Apply(dynamic app, bool useSelection, StandardId standard, bool applyText, bool applyLayout)
        {
            if (app == null) throw new InvalidOperationException("Chưa kết nối được với Microsoft Word.");
            bool wantsLayout = applyLayout && (standard == StandardId.Admin || standard == StandardId.Apa);
            if (!applyText && !wantsLayout) throw new InvalidOperationException("Chưa chọn thao tác nào để áp dụng.");

            dynamic doc = GetActiveDocument(app);
            bool isSelection = useSelection;

            WordSnapshot snapshot = ReadSnapshot(app, isSelection, wantsLayout);
            if (snapshot.Paragraphs.Count == 0) throw new InvalidOperationException("Không tìm thấy đoạn văn nào để Gọt.");

            ApplySummary summary = new ApplySummary();
            summary.TextApplied = applyText;
            summary.LayoutApplied = wantsLayout;
            summary.LayoutStandard = wantsLayout ? (StandardId?)standard : null;
            summary.ProcessedParagraphs = snapshot.Paragraphs.Count;

            // 1) Lập kế hoạch văn bản (chưa ghi).
            List<List<Hunk>> hunksByParagraph = new List<List<Hunk>>();
            List<ParagraphInfo> infos = new List<ParagraphInfo>();
            Counts totalCounts = new Counts();

            for (int i = 0; i < snapshot.Paragraphs.Count; i++)
            {
                ParagraphSnapshot p = snapshot.Paragraphs[i];
                string normalizedText = p.Text;
                List<Hunk> hunks = new List<Hunk>();

                if (applyText)
                {
                    NormalizeResult nr = Normalizer.NormalizeText(p.Text, standard);
                    normalizedText = nr.Text;
                    if (!string.Equals(normalizedText, p.Text, StringComparison.Ordinal))
                    {
                        hunks = Diff.Hunk(p.Text, normalizedText);
                        if (hunks.Count > 0)
                        {
                            totalCounts.Add(nr.Counts);
                            summary.ChangedParagraphs++;
                        }
                    }
                }

                hunksByParagraph.Add(hunks);
                infos.Add(new ParagraphInfo(normalizedText, p.InTable, p.IsCentered, p.IsBold));
            }
            summary.Counts = totalCounts;

            // 2) Kiểm tra vị trí ký tự trước khi ghi (fail-closed).
            foreach (int pi in GetChangedParagraphIndexes(hunksByParagraph))
            {
                List<Hunk> hunks = hunksByParagraph[pi];
                int pStart = snapshot.Paragraphs[pi].Start;
                string pText = snapshot.Paragraphs[pi].Text;
                for (int hi = 0; hi < hunks.Count; hi++)
                {
                    Hunk h = hunks[hi];
                    if (h.End <= h.Start)
                        throw new InvalidOperationException("Không xác định được vị trí ký tự cần sửa trong Word. Gọt Chữ chưa thay đổi tài liệu của bạn.");
                    string expected = pText.Substring(h.Start, h.End - h.Start);
                    dynamic r = doc.Range(pStart + h.Start, pStart + h.End);
                    string actual = (string)r.Text;
                    if (!string.Equals(actual, expected, StringComparison.Ordinal))
                    {
                        throw new InvalidOperationException(
                            "Không xác định được đúng vị trí ký tự cần sửa trong đoạn văn (có thể do field, content control hoặc theo dõi thay đổi). Gọt Chữ chưa thay đổi tài liệu của bạn.");
                    }
                }
            }

            // 3) Lập kế hoạch thể thức (chưa ghi).
            LayoutPlan layoutPlan = null;
            if (wantsLayout)
            {
                layoutPlan = standard == StandardId.Apa ? FormatPlanner.PlanApa(infos) : FormatPlanner.PlanAdmin(infos);
                summary.LayoutCounts = new Dictionary<string, int>(layoutPlan.Counts);
                summary.Notes.AddRange(layoutPlan.Notes);
            }

            // 4) Quyết định phần trang & số trang trước khi ghi.
            PageLayoutSpec page = wantsLayout ? PageLayoutSpec.For(standard) : null;
            bool pageSetup = wantsLayout && !isSelection;
            bool headerEligible = false;
            int sectionCount = 0;

            if (pageSetup)
            {
                dynamic sectionsCol = doc.Sections;
                sectionCount = Convert.ToInt32(sectionsCol.Count);
                if (sectionCount == 1 && page.PageNumber.Enabled)
                {
                    dynamic section = sectionsCol.Item(1);
                    bool anyHeaderFooter = false;
                    if (!IsBlank((string)section.Headers.Item(1).Range.Text)) anyHeaderFooter = true;
                    if (!IsBlank((string)section.Headers.Item(2).Range.Text)) anyHeaderFooter = true;
                    if (!IsBlank((string)section.Footers.Item(1).Range.Text)) anyHeaderFooter = true;
                    if (!IsBlank((string)section.Footers.Item(2).Range.Text)) anyHeaderFooter = true;

                    if (anyHeaderFooter)
                    {
                        summary.Notes.Add(
                            "Header/footer đang có nội dung nên Gọt Chữ giữ nguyên, không tự thêm số trang để tránh trùng hoặc ghi đè.");
                    }
                    else
                    {
                        headerEligible = true;
                    }
                }
                else if (sectionCount > 1)
                {
                    summary.Notes.Add(
                        "Tài liệu có nhiều section: Gọt Chữ áp dụng khổ giấy/lề cho mọi section nhưng giữ nguyên header/footer hiện có và không tự thêm số trang.");
                }
            }
            else if (wantsLayout && isSelection)
            {
                summary.Notes.Add(
                    "Bạn đang áp dụng cho vùng chọn: khổ giấy, lề và số trang không bị thay đổi; chỉ đoạn được chọn được định dạng.");
            }

            // 5) Ghi thay đổi trong một UndoRecord.
            bool undoStarted = false;
            bool wrote = false;
            bool oldScreenUpdating = true;
            dynamic undoRecord = null;

            try
            {
                try
                {
                    oldScreenUpdating = Convert.ToBoolean(app.ScreenUpdating);
                    app.ScreenUpdating = false;
                }
                catch
                {
                    oldScreenUpdating = true;
                }

                try
                {
                    undoRecord = app.UndoRecord;
                    undoRecord.StartCustomRecord("Gọt Chữ");
                    undoStarted = true;
                }
                catch (Exception ex)
                {
                    Log.Info("Không dùng được UndoRecord: " + ex.Message);
                }

                // 5a) Sửa ký tự / dấu câu: từ cuối tài liệu về đầu để toạ độ không đổi.
                for (int pi = snapshot.Paragraphs.Count - 1; pi >= 0; pi--)
                {
                    List<Hunk> hunks = hunksByParagraph[pi];
                    if (hunks.Count == 0) continue;
                    int pStart = snapshot.Paragraphs[pi].Start;
                    for (int hi = hunks.Count - 1; hi >= 0; hi--)
                    {
                        Hunk h = hunks[hi];
                        dynamic range = doc.Range(pStart + h.Start, pStart + h.End);
                        wrote = true;
                        if (h.Text.Length == 0) range.Delete();
                        else range.Text = h.Text;
                        summary.Replacements++;
                    }
                }

                // 5b) Định dạng đoạn.
                if (layoutPlan != null)
                {
                    dynamic content = isSelection ? app.Selection.Range : doc.Content;
                    content.Font.Name = page.FontName;
                    content.Font.Size = page.FontSize;
                    content.Font.Color = page.Color;

                    dynamic paragraphs = isSelection ? app.Selection.Paragraphs : doc.Paragraphs;
                    int count = Convert.ToInt32(paragraphs.Count);
                    int limit = Math.Min(count, layoutPlan.Styles.Count);
                    for (int i = 1; i <= limit; i++)
                    {
                        ParagraphStyle style = layoutPlan.Styles[i - 1];
                        if (style == null) continue;
                        dynamic paragraph = paragraphs.Item(i);
                        ApplyParagraphStyle(paragraph, style);
                        wrote = true;
                    }
                }

                // 5c) Khổ giấy, lề, số trang.
                if (pageSetup)
                {
                    dynamic sectionsCol = doc.Sections;
                    for (int i = 1; i <= sectionCount; i++)
                    {
                        dynamic setup = sectionsCol.Item(i).PageSetup;
                        setup.PageWidth = page.PageWidth;
                        setup.PageHeight = page.PageHeight;
                        setup.TopMargin = page.TopMargin;
                        setup.BottomMargin = page.BottomMargin;
                        setup.LeftMargin = page.LeftMargin;
                        setup.RightMargin = page.RightMargin;
                        setup.HeaderDistance = page.HeaderDistance;
                        setup.FooterDistance = page.FooterDistance;
                        wrote = true;
                    }

                    if (sectionCount == 1 && headerEligible)
                    {
                        dynamic section = sectionsCol.Item(1);
                        dynamic setup = section.PageSetup;
                        setup.DifferentFirstPageHeaderFooter = page.PageNumber.HideFirstPage ? -1 : 0;

                        dynamic header = section.Headers.Item(1);
                        dynamic headerRange = header.Range;
                        headerRange.Collapse(WdCollapseStart);
                        header.Range.Fields.Add(headerRange, WdFieldPage, "", false);

                        dynamic hp = header.Range.Paragraphs.Item(1);
                        dynamic hpFormat = hp.Format;
                        hpFormat.Alignment = page.PageNumber.Align == PlanAlign.Center ? 1 : 2;
                        hpFormat.FirstLineIndent = 0;
                        hpFormat.LeftIndent = 0;
                        hpFormat.RightIndent = 0;
                        hpFormat.SpaceBefore = 0;
                        hpFormat.SpaceAfter = 0;
                        hpFormat.LineSpacingRule = 0;
                        dynamic hpFont = hp.Range.Font;
                        hpFont.Name = page.FontName;
                        hpFont.Size = page.PageNumber.FontSize;
                        hpFont.Color = page.Color;
                        hpFont.Bold = 0;
                        hpFont.Italic = 0;
                        wrote = true;
                    }
                }
            }
            catch (Exception ex)
            {
                if (undoStarted)
                {
                    try { undoRecord.EndCustomRecord(); } catch { }
                    undoStarted = false;
                    if (wrote)
                    {
                        try { app.Undo(1); } catch { }
                    }
                }
                Log.Error("Lỗi khi áp dụng Gọt Chữ", ex);
                if (ex is InvalidOperationException) throw;
                throw new InvalidOperationException(
                    "Không thể áp dụng thay đổi vào tài liệu. Tài liệu có thể đang được bảo vệ, chỉ đọc hoặc có nội dung đặc biệt. Chi tiết: " + ex.Message, ex);
            }
            finally
            {
                if (undoStarted)
                {
                    try { undoRecord.EndCustomRecord(); summary.UndoGrouped = true; }
                    catch (Exception ex) { Log.Error("Lỗi EndCustomRecord", ex); }
                }
                try { app.ScreenUpdating = oldScreenUpdating; } catch { }
            }

            if (wrote) summary.UndoGrouped = undoStarted;
            else summary.UndoGrouped = false;
            return summary;
        }

        private static IEnumerable<int> GetChangedParagraphIndexes(List<List<Hunk>> hunks)
        {
            for (int i = 0; i < hunks.Count; i++)
            {
                if (hunks[i] != null && hunks[i].Count > 0) yield return i;
            }
        }
    }
}
