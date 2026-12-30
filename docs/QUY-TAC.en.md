# Rules & limits

This document cross-references the three standards in Gọt Chữ, explaining **what the add-in does itself**, **what the text skill guides**, and **what is intentionally not automated**. The full original rules are in [`skill/SKILL.md`](../skill/SKILL.md), [`skill/references/nghi-dinh-30.md`](../skill/references/nghi-dinh-30.md) and [`skill/references/apa-7.md`](../skill/references/apa-7.md).

## 1. Choosing a standard

Each document follows only one standard:

| Document type | Standard | In the add-in |
| --- | --- | --- |
| Academic: essays, papers, projects, theses, case studies, exams with source citations | **APA 7** | `apa` mode |
| Administrative: decisions, official letters, proposals, notices, minutes, reports sent to state agencies; **project dossiers**, explanatory notes, projects | **Decree 30/2020/NĐ-CP** (formality, presentation technique); where the Decree does not specify, the General rules apply | `admin` mode |
| Other: letters, internal reports, notes, website content, ordinary documents | **General rules** (V01–V05) | `general` mode |

> The English interface uses the corresponding names: **General rules** (`general`), **Administrative (Decree 30)** (`admin`), **APA 7** (`apa`); the **Options & Preview** and **Result** dialogs display the same information as the Vietnamese version. The rules applied do not depend on the interface language.

**Automatic detection** in the add-in is a keyword-based heuristic, not semantic classification:

- Administrative signals: national heading `CỘNG HÒA XÃ HỘI CHỦ NGHĨA VIỆT NAM` (+6), motto `Độc lập - Tự do - Hạnh phúc` (+5) after accent removal and dash normalization; a line starting with `Số:` (+2); `Kính gửi:` (+2); `Nơi nhận:` (+2); names of administrative document types (+1.5); administrative phrases such as `Ủy ban nhân dân`, `căn cứ` (+0.75).
- Academic signals: `Tài liệu tham khảo` (+5); a line `References` / `Reference list` / `Bibliography` (+4); DOI (+2); `et al.` (+1.5); citations of the form `(Tác giả, năm)` (+2 each occurrence, max 3 times); academic keywords (+0.75); `pp.` + page number (+1).
- Choose `admin` if the administrative score is ≥ 5.5 and ≥ the academic score; or the administrative score is ≥ 4 with at least 2 signals (an excerpt without the national heading) and the academic score is < 5. Choose `apa` if the academic score is ≥ 5 and greater than the administrative score. Otherwise `general`.
- **You can always choose manually** in item 1; a manual choice overrides detection. Click **Preview** to see the detection rationale.

Because it is a heuristic, a document that has both a national heading and a reference list (for example a project dossier with references) may be detected as administrative — which is correct if it is a project dossier. When in doubt, choose manually.

## 2. General rules V01–V05

| Code | Rule | Add-in (`general`, `admin`, APA if stated) | Text skill |
| --- | --- | --- | --- |
| V01 | Dash/hyphen: use `-` (U+002D), not `—` (U+2014), `–` (U+2013), `−` (U+2212), U+2010–U+2015 | `general`, `admin`: replace every character U+2010–U+2015, U+2212, U+FE58, U+FE63, U+FF0D with `-`. `apa`: **do not** replace dashes; keep en dash/em dash per APA. | Yes; guides how to rewrite sentences instead of using long dashes. |
| V02 | Double quotes: use `“…”`; do not use `"…"`; straight single quotes `'…'` are not used as quotation marks | All three modes: convert straight quotes to curly quotes by open/close state; outer-level single-quote pairs become curly double quotes. English apostrophes inside words (`client's`, `don't`, `students'`) are left unchanged. | Yes. |
| V03 | Conjunction “và”: use the word “và”, not `&` in Vietnamese text | `general`, `admin`: replace `&` with “và” (capitalize “Và” if at the start of a paragraph). Keep `&` in joined tokens (`R&D`, `AT&T`, `P&G`, `M&A`, `Q&A`, URLs) and in English names of the form `Capitalized Word & Capitalized Word` (for example `Johnson & Johnson`, `Apple & Google`). `apa`: **do not** replace `&`. | Yes; reminds to keep `&` in parenthetical citations and the APA reference list. |
| V04 | No comma before “và” | `general`, `admin`: `,\s*và` → ` và` (after V03 runs, so `A, & B` also becomes `A và B`). `apa`: **does not** remove the comma before “và” automatically. | Yes; Vietnamese prose follows this rule, English follows APA. |
| V05 | Nested quotation inside a quote: curly single quotes `‘…’` inside double quotes | All three modes: single/double quotes nested inside double quotes become `‘…’`; state is handled per paragraph and does not leak into the next paragraph. | Yes. |

### 2.1. Quote state (V02/V05)

The quote converter is a per-paragraph state machine:

- Outside quotes: `"` opens → `“`, closes → `”`; a `"` after whitespace/an opening bracket and before a letter is treated as opening; after a letter and before whitespace/end punctuation it is treated as closing.
- Inside double quotes: a nested `'` or `"` is converted to `‘…’`.
- An outer-level single-quote pair `'…'` is changed to curly double quotes `“…”` (V02 does not use single quotes as the main quote).
- An apostrophe between two letters or after the last letter of a word (possessive) keeps the straight mark; `'90s` and `rock 'n' roll` are recognized as apostrophes.
- Branch for already-curly quotes: keep `“…”`, `‘…’`; convert outer-level `‘…’` to `“…”`; convert nested curly double quotes to `‘…’`. Thanks to this, running a second time changes nothing (idempotent).

**Limits:** tricky open/close cases (many nested quotations, quotes used for inches/minutes symbols, paragraphs without clear punctuation) may be guessed wrong. Always preview documents with many quotations.

### 2.2. Ampersand (V03)

`&` is **kept unchanged** when:

1. It is part of a joined token: the characters immediately before and after are both Latin letters/digits (`R&D`, `P&G`, `AT&T`, `Q&A`, `?a=1&b=2`).
2. Both sides (ignoring whitespace) are two full Latin words, each starting with an uppercase letter, containing no accented Vietnamese characters, and **at least one word is not all uppercase** (`Johnson & Johnson`, `Apple & Google`, `Samsung & LG`, `Research & Development`).

`&` is changed to “và” in the remaining cases, including:

- One or both sides contain accented Vietnamese characters: `Sở Kế hoạch & Đầu tư`, `Nguyễn Văn A & Trần Thị B`, `an toàn & tiết kiệm`.
- Both sides are all uppercase: `A & B`, `Bộ NN & PTNT`, `UBND & CP`.
- `&` is adjacent to punctuation/brackets: `Sở&Đầu tư` → `Sở và Đầu tư`.

**Limits:** all-uppercase English proper names (`ACME & CO`) or unaccented Vietnamese names (`Hanoi & Halong`) may be handled the opposite way; English names with a lowercase first letter (`eBay & PayPal`) are changed to “và”. This is a deliberate trade-off so as not to break common English names/abbreviations.

### 2.3. Number ranges in APA

- `apa`: every pattern `<digit>[ \t]*[-–][ \t]*<digit>` is converted to `<number>–<number>` using en dash U+2013, with no spaces: `45-67` → `45–67`, `2018 - 2023` → `2018–2023`, `45 – 67` → `45–67`.
- Skip sequences that look like phone numbers starting with `0` and having 2–3 groups of digits separated by `-` or spaces (for example `0901-234-567`, `024-3123-4567`).
- **Do not** change `COVID-19`, `-12` (no digit on the left), or `12-abc`.
- **Do not** remove `pp.` or `tr.` in citations automatically, and do not automatically fix page ranges to `pp.` — whether to use `p.`/`pp.`/`tr.` depends on context (direct quotation, book chapter, reference list) and is covered in the skill's guidance.
- **Limits:** codes of the form `number-number` (for example the code `12-345`) may also be changed to an en dash; double-check if the document contains many codes.

## 3. Decree 30/2020/NĐ-CP — what does the add-in do?

### 3.1. Page, margins, font, page numbers

| Item | Value applied by the add-in | Source |
| --- | --- | --- |
| Paper size | A4: 21.0 × 29.7 cm (595.28 × 841.89 pt) | Appendix I, Part I, Section I |
| Margins | Top 2.0 cm; bottom 2.0 cm; left 3.0 cm; right 1.6 cm | Default within the range allowed by the Decree (top/bottom 2–2.5 cm; left 3–3.5 cm; right 1.5–2 cm) |
| Font | Times New Roman, black | Decree |
| Base font size | 14 pt (some blocks 11–13 pt per regulations) | Default size set (a) |
| Body line spacing | 1.5 lines (`LineSpacingRule = 1` in the Word Object Model); 6 pt space after; 1 cm first-line indent | Within the allowed range (single to 1.5 lines; paragraph spacing at least 6 pt; indent 1–1.27 cm) |
| Page number | Centered in the top margin, Times New Roman 13, hidden on the first page, starting from 1 | Decree |
| Header/footer distance | 1.0 cm | Gọt Chữ's choice |

Conditions for applying page setup & page numbers (the add-in is a native COM add-in on desktop Word, so the full Word Object Model is always available, independent of API sets):

- Only applied when the scope is the **whole document**. When applied to a **selection**: do not change paper size/margins/page numbers; only format paragraphs intersecting the selection.
- Only add page numbers automatically when the document has **exactly 1 section** and the header/footer (primary + first page of both header and footer) **are empty**.
- If header/footer already have content: keep everything as is, do not change `DifferentFirstPageHeaderFooter`, do not add page numbers; note this clearly.
- If the document has multiple sections: change paper size/margins for every section, but keep headers/footers as is and do not add page numbers automatically; note this clearly.

### 3.2. Blocks that are recognized and formatted

The blocks below only consider **body-level paragraphs** (paragraphs inside tables are not processed: table formatting is kept). Matching is case-insensitive, removes Vietnamese accents, collapses whitespace, normalizes all dash types to `-`, and drops a trailing colon when matching keys.

| Block | How it is recognized | Formatting applied by the add-in |
| --- | --- | --- |
| National heading | Key matches `cong hoa xa hoi chu nghia viet nam` (i.e. `CỘNG HÒA XÃ HỘI CHỦ NGHĨA VIỆT NAM` after accent removal) | Centered, Times New Roman 13, bold, not italic, single line spacing, no first-line indent, 0 space after |
| Motto | Key matches `doc lap - tu do - hanh phuc` | Centered, 14 bold, not italic, single, 6 pt space after |
| Place, date | Whole line of the form `[Place,] day D month M year YYYY` (a trailing period is allowed) | Centered, 14 italic, not bold, single, 0 space after |
| Number, symbol | Starts with `Số:` (case-insensitive) | Centered, 13 regular, not bold/italic, single, 0 space after |
| Official letter summary `V/v` | Starts with `V/v ` (with text after it) | Centered, 13 regular, not bold/italic, single, 6 pt space after |
| Document type name | Line (after accent removal, lowercasing, dropping trailing colon) is in the list of type names (nghị quyết, quyết định, chỉ thị, quy chế, quy định, thông cáo, thông báo, hướng dẫn, chương trình, kế hoạch, phương án, đề án, dự án, báo cáo, biên bản, tờ trình, công văn, công điện, bản ghi nhớ, bản thỏa thuận, hợp đồng, giấy ủy quyền, giấy mời, giấy giới thiệu, giấy nghỉ phép, phiếu gửi, phiếu chuyển, phiếu báo, thư công, thuyết minh, sao y, trích sao, sao lục) **and** all letters are uppercase | Centered, 14 bold, not italic, single, 6 pt space before, 0 space after |
| Summary “Về việc…” | The non-empty line immediately after the document type name (blank lines in between are allowed) and starts with `Về việc` | Centered, 14 bold, not italic, single, 6 pt space after |
| Salutation (Kính gửi) | Starts with `Kính gửi:` | Left-aligned, 14 regular, not bold/italic, 1.5 line spacing, no first-line indent, 6 pt space after |
| Recipient list of Kính gửi | Lines starting with `-` immediately after the Kính gửi line (until a line that does not start with `-`) | Left-aligned, 14 regular, no first-line indent, 1.5 line spacing, 6 pt space after |
| Recipients (Nơi nhận) | Starts with `Nơi nhận:` | Left-aligned, 12 bold italic, single, no indent, 0 space after |
| Nơi nhận list | Lines starting with `-` or `Lưu:` after the Nơi nhận line (blank lines skipped) | Left-aligned, 11 regular, not italic/bold, single, no indent, 0 space after |
| Signing authority | Starts with `TM.`, `KT.`, `TL.`, `TƯQ.` or `Q.` | Centered, 14 bold, not italic, single, 6 pt space before, 0 space after |
| Appendix | Line consisting only of `Phụ lục` or `Phụ lục <Roman numeral>` (trailing `:`/`.` allowed) | Centered, 14 bold, single, 6 pt space before |
| Appendix title | The non-empty line immediately after the Appendix line, not starting with `(` | Centered, 14 bold, single, 0 space after |
| Appendix note | Line starting with `(` immediately after the Appendix line or appendix title | Centered, 14 italic, not bold, single, 6 pt space after |
| Already-centered paragraph | Body-level paragraph with `alignment = Centered` that does not match the blocks above | Keep centered (`keep`), remove first-line indent, single line spacing, 6 pt space after; do not change font/size/bold |
| Body | Every remaining body-level paragraph (including blank lines) | Justified, 14 (inherits the base font), keep existing bold/italic, 1 cm first-line indent, left 0, right 0, 1.5 line spacing, 0 space before, 6 pt space after |

**Not automated (intentional):**

- Horizontal lines under the national heading/motto/agency name/summary (the add-in does not insert tables, shapes or other objects, to avoid breaking the document structure).
- Two-column top/bottom layout as in the Decree templates (agency name on the left – national heading on the right; signature on the right – recipients on the left). Gọt Chữ formats existing lines and does not create tables/frames.
- Classification (confidentiality) box, urgency-level box, circulation-scope mark, agency address in the footer, drafter's initials/number of copies.
- Signer's title and full name (not reliable enough to guess; only the authority line `TM./KT./…` is recognized).
- Detailed formatting of Articles/Clauses/Points, Parts/Chapters/Sections, italicized legal basis, document citations: these are covered in the skill's guidance; the add-in keeps them as body text to avoid accidentally bolding/italicizing whole long paragraphs.
- Tables, diagrams, images, digital signatures, copies (sao y/sao lục/trích sao).
- Summary content not starting with “Về việc” (for example “Ban hành Kế hoạch…”) keeps body styling.

### 3.3. Why choose margins 2.0 / 2.0 / 3.0 / 1.6 cm?

The Decree allows these ranges: top and bottom margins 20–25 mm, left margin 30–35 mm, right margin 15–20 mm. Gọt Chữ chooses valid, common practice defaults: top/bottom 20 mm, left 30 mm, right 16 mm (close to 15–20 mm). If your agency/school requires different values within the allowed range, edit `PAGE_LAYOUTS.admin` in `src/core/format-plan.js` and update the notes/tests.

## 4. APA 7 — what does the add-in do?

### 4.1. Page, font, paragraphs, page numbers

| Item | Value applied by the add-in |
| --- | --- |
| Paper size | A4: 21.0 × 29.7 cm |
| Margins | 2.54 cm on all four sides (1 inch) |
| Base font | Times New Roman 12, black |
| Line spacing | Double (`lineSpacing = 24`), before 0, after 0 |
| Body alignment | Left (not justified), 1.27 cm first-line indent, left 0, right 0 |
| Reference list section | Heading line (see 4.2): centered, bold; items after that: 1.27 cm hanging indent (`LeftIndent = 36 pt`, `FirstLineIndent = -36 pt`), left-aligned, double line spacing |
| Page number | Top right corner, Times New Roman 12, shown on every page (`differentFirstPageHeaderFooter = false`) |

Conditions for applying page setup & page numbers are the same as section 3.1: only for the whole document, exactly 1 section, and empty header/footer.

### 4.2. Recognized blocks

| Block | How it is recognized | Add-in formatting |
| --- | --- | --- |
| Reference list heading | Key matches `tai lieu tham khao`, `danh muc tai lieu tham khao`, `danh muc tham khao`, `references`, `reference list` | Centered, bold, not italic, 0 first-line indent, left 0, double line spacing, before/after 0. Turns on the “in reference list” state. |
| Reference item | Every body-level paragraph after the list heading, until `Phụ lục` / `Appendix` / `Appendices` is encountered | Left-aligned, 1.27 cm hanging indent, left 1.27 cm, right 0, double line spacing, before/after 0. Even blank lines between items get hanging-indent formatting (harmless). |
| Paragraph already centered or fully bold (outside the reference list) | `Alignment = wdAlignParagraphCenter` (1) or `Range.Font.Bold = -1` (not `9999999` mixed) | Treated as a heading: keep existing alignment/indent as is, only normalize the base font to TNR 12, double line spacing, before/after 0. Does not force centering or bold. |
| Phụ lục / Appendix / Appendices (after the list) | Exact key match | Ends the reference-list state; keeps existing alignment/indent (like a heading), normalizes font/spacing/before-after. Subsequent paragraphs return to APA body text. |
| APA body | Remaining body-level paragraphs (including blank lines) | Left-aligned, 1.27 cm first-line indent, left 0, right 0, double line spacing, before/after 0; keep local bold/italic. |

**Not automated (intentional):**

- Title page, abstract, keywords, 5-level heading hierarchy (the add-in only “guesses” headings that are already centered/bold so as not to break existing formatting; it does not create headings).
- Citation content in the text, reference list (order, italicizing book/journal titles, DOI, `et al.`, `&`, punctuation around quotes) — covered in the text skill and requires the user/reviewer to cross-check.
- Tables, figures, table/figure notes, appendices, endnotes.
- Moving punctuation into/out of quotes: the add-in only changes quote characters and does not move commas/periods.
- Headings that are only partially bold or body paragraphs with a bold phrase at the start: `Range.Font.Bold` returns `9999999` (mixed), so such a paragraph is still processed as body text (good); however a **fully bold** body paragraph is treated as a heading and loses its first-line indent. Double-check if you bold an entire paragraph.
- Reference list headings written differently (for example “Tài liệu tham khảo chính”, “Works Cited”) are not recognized.

### 4.3. Why does the add-in keep `&` in APA?

APA uses `&` in parenthetical citations and between authors in the reference list; it uses “and” (English) or “và” (Vietnamese) in narrative prose. Because the add-in cannot reliably distinguish every citation position from prose containing proper names, APA mode **does not replace any `&`**. If your Vietnamese prose accidentally uses `&` (for example “Nguyễn & Trần cho rằng…”), fix it manually to “và”; the text skill will remind you.

## 5. Why use diff and then edit by `Range` coordinates?

1. `normalizeText()` (pure C++ in `src/native/core/normalizer.cpp`, does not call Word) produces the target text for each paragraph.
2. `hunkDiff()` (character-level Myers diff in `src/native/core/diff.cpp`, trimming the common prefix/suffix first) finds the minimal character spans that need changing between old and new text, instead of replacing the whole paragraph.
3. `wd::apply()` (`src/native/addin/word_adapter.cpp`) reads all necessary data first (main-story paragraphs, text, `Range.Start`, alignment, bold, section, header/footer; **since 2.6.0** also reads footnotes, endnotes, text boxes/shapes and headers/footers when the option is enabled; paragraphs with hidden characters are reconstructed with `U+FFFC` + `posMap`), then **verifies each hunk**: creates a sub-`Range` in the correct story (`doc.Range` for the main story; `Range.Duplicate` + `SetRange` for footnote/endnote/text box/header/footer) and compares `Range.Text` with the exact old string. If it does not match (fields, content controls, tracked changes…), the add-in throws an error and **stops before writing any change**.
4. Only after all hunks match does the add-in begin writing inside one `UndoRecord` (“Gọt Chữ”) if Word supports it (Word 2010 and later):
   - edits characters from **the end of the document back to the beginning** (including extended regions) so the coordinates of earlier hunks do not shift; replaces a hunk with `Range.Text = newString` or `Range.Delete()` if empty (for deletion right at the end of a paragraph it uses `Range.Text = ""` so Word does not leave a stray space);
   - only then formats paragraphs, page and header (main story only; re-reads the paragraph collection after editing text).
5. Because only the target character spans are edited, the surrounding text preserves its bold/italic/size/color formatting (including formatting in headers/footers or footnotes). On Word 2010 and later, all changes (main story + extended regions: characters, formatting, page, header) are in one undo step: one `Ctrl+Z` restores the original state. If an error occurs midway, the add-in closes the UndoRecord and calls `Undo` once to restore the previous state. **Word 2007 has no `UndoRecord`:** the add-in still edits normally but cannot group the changes into a single undo step — the Result dialog notes this.

**Tests:** `src/native/tests/tests.cpp` contains 60 native C++ tests: V01–V05, APA, idempotency, standard detection, Myers diff (250 random string pairs + edge cases), Decree 30/APA 7 layout plan, display labels, protected dictionary (V01–V05/APA, case-insensitive, overlapping terms, list read/write), skip regions (planner skips marked paragraphs), presets (write/read, fault tolerance, standard lock, `headersFooters`), **8 tests for optional rules V06–V10** (off by default; each rule; APA + Protected dictionary combination; idempotency; preset roundtrip + compatibility with old `presets.txt`) and **2 Custom layout tests** (preset `standard=custom` with all 17 `custom*` keys, compatibility with old `presets.txt`, comma/clamped-range parsing; `planCustom`, `PageLayoutSpec::fromCustom`, Custom character rules = General) and **2 APA 7 Assistant tests** (Heading 1–5 suggestions; reference list ABC/citation check). `WordAdapter` is verified manually/by automation in 64-bit desktop Word (Microsoft 365 on Windows): admin, APA, general rules, tables, selection, existing header, one-step undo, track changes, skip regions/protected dictionary, preset/defaults, optional rules V06–V10, extended regions footnote/endnote/text box/header-footer, Batch normalize, Custom layout and APA 7 Assistant; see [`KIEN-TRUC.md`](KIEN-TRUC.md) section 6.

## 6. Security & privacy

- No backend, no telemetry, no document content stored.
- All processing runs in the Word process on the local machine; the add-in is a native C++ DLL (in-proc COM) registered under `HKCU` (no Admin rights needed, no .NET Framework needed).
- No automatic network connections; the browser is opened to GitHub only when the user clicks the **Rules / User guide / Report an issue** buttons.
- The log `%LOCALAPPDATA%\Gotchu\addin.log` records only load/unload events and technical errors, never document text.
- When reporting a public issue, remove sensitive information from sample text.

## 7. Checklist before normalizing

- [ ] A copy of the document has been saved (`Ctrl+S` / **Save a Copy**) — recommended, even though on Word 2010 and later every normalize can be undone with one `Ctrl+Z` (Word 2007 cannot group into one undo step).
- [ ] The correct standard has been chosen (or the automatically detected standard has been re-checked with **Preview**).
- [ ] The correct scope has been chosen (whole document or selection).
- [ ] For documents with many English proper names, nested quotations or `number-number` codes: the changes have been previewed.
- [ ] It is understood that existing headers/footers will be kept as is (no page numbers added automatically).
- [ ] After normalizing: re-check the title page, section headings, tables/figures, reference list and layout blocks that are not automated.
- [ ] If **Track Changes** is enabled: review the revisions in the **Review** tab (Accept/Reject) before normalizing further or saving the final version.
- [ ] Proper names/brands/special headings have been added to the **Protected dictionary** (if needed) and paragraphs to be kept completely unchanged have been highlighted yellow / given the `gotchu_skip` bookmark (see section 9).
- [ ] If you regularly use a standard/scope: the correct preset has been selected or **Save as default** has been clicked in Options so **Quick normalize** uses the right settings (see section 10).
- [ ] **Preview** has been clicked, the red strikethrough/green edits have been checked in the **Preview** tab and the Before → After list in the **Change details** tab; to keep a copy, click **Copy report** (see section 11).
- [ ] If you want to additionally normalize whitespace, ellipses, bullet markers, tone-mark placement or dates: the right rules have been enabled in the **Extra rules** tab (off by default) and Preview has been re-checked (see section 12).
- [ ] Documents with footnotes/endnotes/text boxes/shapes or needing text fixes in existing headers/footers: Preview/Change details have been reviewed (these regions only get character fixes, no layout applied) and the **Fix text in existing headers/footers** option has been enabled if desired (see section 13).
- [ ] If using Batch normalize: the original folder/files have been backed up (especially when choosing **Overwrite** — cannot be undone with `Ctrl+Z`), the correct standard/rules/save mode has been chosen and files to normalize are closed in Word (see section 14).
- [ ] If using Custom layout: paper size, margins, font, size, line spacing, first-line indent, alignment, paragraph spacing, page-number position/visibility have been checked and previewed; saved as a separate preset (“University X”, “Agency Y”…) or saved as default if used regularly (see section 15).
- [ ] If using the **APA 7 Assistant**: the title page has been created from the template (re-check title/author/institution/course/instructor/date), the Heading 1–5 suggestion list has been reviewed (use “Skip” for non-heading lines, check that levels 4–5 have a trailing period) and the reference list check report has been read carefully — the report is **for reference only and does not edit the document automatically** (see section 16).

## 8. Track Changes

Gọt Chữ can record all of its changes as **Word revisions** so you can review them as usual instead of editing directly.

### 8.1. Turning on/off

- The **Track Changes** button on the **Gọt Chữ** tab (toggle) or the **Track Changes** checkbox in **Options & Preview** — the two are kept in sync.
- The choice is remembered in `HKCU\Software\BeSuaIT\Gotchu\TrackChanges` (`1` = on, `0` = off; off by default). When on, Word's status bar additionally shows “Track Changes: on”.
- This button is **independent** of Word's own Track Changes button: if Word already has Track Changes on, all edits are still recorded by Word as revisions even when the Gọt Chữ button is off.

### 8.2. When on, what does Gọt Chữ do?

1. Remembers Word's current state: `Document.TrackRevisions`, `Document.TrackFormatting` (and does not touch them if the document is protected).
2. Turns on `TrackRevisions = true` and `TrackFormatting = true` while writing.
3. Edits characters/punctuation, paragraph formatting, paper size/margins and page numbers as usual — every change becomes a revision (character insertions/deletions, paragraph formatting, section/header properties…).
4. Restores the **exact original state** of `TrackRevisions`/`TrackFormatting` after writing finishes, even if an error occurred midway (if Word had it on it stays on; if it was off it returns to off).
5. The entire normalization still sits in one `UndoRecord` on Word 2010+: pressing `Ctrl+Z` once undoes the whole normalization (and removes the revisions just created).

### 8.3. After normalizing

- The **Result** dialog has a **TRACK CHANGES** section recording the number of revisions created (for example “Recorded 9 changes as Word revisions…”) and reminding you to review them in the **Review** tab.
- If Word already has Track Changes on but the Gọt Chữ button is off, this section notes “Word has Track Changes on, so … changes were recorded as revisions”.
- The **Track Changes** button only controls how Gọt Chữ writes; it does not turn Word's Track Changes on/off after normalizing (Word is restored as before).
- Revisions are created under your current Word author name; Gọt Chữ does not change the markup display color (per Word settings).

### 8.4. Limits

- **Document with unaccepted revisions:** Gọt Chữ stops before editing and reports “The document has unaccepted changes (Track Changes)…”. Accept/Reject all of them in the **Review** tab and normalize again. This applies whether the revisions come from a previous normalization or from Word.
- **Protected document** (Protect Document): Gọt Chữ does not turn on `TrackRevisions`/`TrackFormatting` to avoid leaving residual state (Word does not allow turning TrackRevisions off once protected); the write operation reports an error as before and the document's Track Changes setting is unchanged.
- **Word 2007:** `TrackRevisions`, `TrackFormatting`, `Revisions` are all in the Word Object Model since Word 2007; however Word 2007 has no `UndoRecord`, so changes cannot be grouped into one undo step (revisions are still recorded and reviewed normally).
- If the normalization only changed page setup/formatting and Word recorded no revisions, the Result dialog notes this clearly.
- Tracking formatting changes increases the number of revisions (each paragraph/block may get a formatting revision) — this is Word's behavior, not a bug.

## 9. Protected dictionary & skip regions

Two mechanisms supplement the heuristic limits of rules V01–V05/APA (and V06–V10 when enabled), configured in **Options & Preview**.

### 9.1. Protected dictionary

- **Purpose:** keep exactly a word/phrase unchanged (proper name, brand, special heading, abbreviation…) that no character/punctuation rule should touch — for example `ACME & CO`, `eBay & PayPal`, `Works Cited`, `A, B, và C`, `2020-2025`.
- **Input:** the **PROTECTED DICTIONARY** box (the **Protected dictionary** tab in Options) — one word/phrase per line; blank lines are ignored; lines starting with `#` are comments; leading/trailing whitespace on each line is trimmed; at most 1,000 entries, each entry at most 300 characters. You can also edit the file `%LOCALAPPDATA%\Gotchu\protected-terms.txt` directly (UTF-8, one entry per line).
- **Matching:** **case-insensitive** substring; overlapping matches are merged into one protected region; if an entry lies inside a longer entry, the whole region is kept.
- **Effect:** every rule V01–V05/APA (dashes, quotes, `&`, comma before “và”, en dash for number ranges) and V06–V10 when enabled (whitespace, ellipsis, bullets, tone marks, dates) **does not modify** characters inside the protected region; text outside the protected region is still normalized normally (quote marks surrounding a protected phrase are still curved). The change counts in Result/Preview only include what was actually edited (characters in protected regions are not counted).
- **Does not affect layout:** the protected dictionary does not prevent Decree 30/APA layout from being applied to the paragraph containing that phrase (alignment, line spacing, font… still follow the standard); to keep the whole paragraph, use skip regions below.
- **Saving:** the dictionary file is written immediately when the Options dialog closes (including clicking **Close**/Esc), no need to click Apply; normalized content (duplicates removed, comments removed) is saved. Uninstalling deletes the `%LOCALAPPDATA%\Gotchu` folder (including the dictionary file).

### 9.2. Skip regions

- **Skip yellow-highlighted paragraphs** (on by default): a paragraph with `HighlightColorIndex = wdYellow` (7) — or a paragraph that is only partially highlighted yellow (Word returns `wdUndefined`, Gọt Chữ checks each word for yellow) — is skipped **completely**: no character/punctuation fixes and no layout applied (font, size, alignment, line spacing, indent… stay as before normalizing).
- **Skip paragraphs with the `gotchu_skip` bookmark** (on by default): a paragraph intersecting the bookmark named `gotchu_skip` (case-insensitive) is skipped completely as above.
  - **Note on the bookmark name:** Word does not allow the hyphen `-` in bookmark names (it reports “Bad bookmark name”), so the actual name in Word is **`gotchu_skip`**. Gọt Chữ also recognizes `gotchu-skip` if the document already has that bookmark.
  - The bookmark should span the whole paragraph (select the paragraph → Insert → Bookmark → type `gotchu_skip` → Add). If the bookmark covers only part of a paragraph, the whole paragraph is still skipped.
  - **Extended regions (since 2.6.0):** paragraphs in footnotes, endnotes, text boxes/shapes or headers/footers are skipped when **highlighted yellow** (checked on that paragraph itself); the `gotchu_skip` bookmark only applies to paragraphs in the main story (Word bookmarks belong to the main-story story).
- **Turning an option off:** uncheck the corresponding box in Options (stored in the registry as `SkipYellowHighlight`, `SkipBookmark`; a missing key = on). Once off, the paragraph is normalized normally like any other paragraph.
- **Intentional side effects:**
  - Skipped paragraphs are not counted in the number of checked paragraphs and do not participate in automatic standard detection; the Result dialog says “Skipped N paragraphs…”.
  - In the layout planner (Decree 30/APA), a skipped paragraph is treated as “unformatted”: following paragraphs are still recognized normally but do not rely on the content of the skipped paragraph (for example a “Về việc…” line right after a skipped document type name will not be recognized as a summary).
  - If **all** paragraphs in the scope are skipped, Gọt Chữ reports “All paragraphs in the selected scope are skipped…” and changes nothing.
  - Paper size/margins/page numbers (when applying Decree 30/APA to the whole document) are still applied as usual — skip regions only affect paragraphs.
- **Interaction with Track Changes:** skipped paragraphs create no revisions; the rest is still recorded as revisions normally when Track Changes is on.

## 10. Default settings & presets

Each **profile** stores 6 basic choices, 1 header/footer option and 5 optional rules V06–V10 (off by default):

| Field | Meaning | Factory default |
| --- | --- | --- |
| `standard` | Standard to apply: `auto` (auto-detect), `general`, `admin`, `apa` | `auto` |
| `scope` | Scope: `document` (whole document) or `selection` (selection) | `document` |
| `text` | Enable/disable **Fix characters & punctuation** | on |
| `layout` | Enable/disable **Apply layout (Decree 30 / APA 7)** | on |
| `skipYellow` | Skip yellow-highlighted paragraphs | on |
| `skipBookmark` | Skip paragraphs with the `gotchu_skip` bookmark | on |
| `headersFooters` | **Fix text in existing headers/footers** (characters only, no layout changes) | off |
| `v06Spaces` | Enable/disable **V06 — Extra whitespace** | off |
| `v07Ellipsis` | Enable/disable **V07 — Ellipsis** (`...` → `…`) | off |
| `v08Bullets` | Enable/disable **V08 — Bullets** (`•`, `▪`, `+` → `-`) | off |
| `v09Tone` | **V09 — Tone-mark placement**: `keep` (unchanged), `old` (old style: hoà, thuỷ, khoẻ), `new` (new style: hòa, thủy, khỏe) | `keep` |
| `v10Dates` | Enable/disable **V10 — Decree 30 dates** (`ngày 5 tháng 1 năm 2026` → `ngày 05 tháng 01 năm 2026`) | off |

**Track Changes** is not part of the profile — the ribbon toggle and the checkbox in Options remain separate settings, remembered independently. The **Protected dictionary** is also a shared list and is not part of presets. Details of the 5 optional rules: see section 12.

### 10.1. Defaults, current settings and the Apply button

- **Default** is the profile stored in the `[default]` block of `%LOCALAPPDATA%\Gotchu\presets.txt`. When Word loads the add-in, the *current settings* are initialized from the default (including scope → the **Selection only** button on the ribbon on/off accordingly).
- **Quick normalize** uses the *current settings*: if `standard` is not `auto`, Quick normalize uses exactly that standard (no auto-detection — the Result has no “Auto-detected” line); if `text` and `layout` are both off (or the standard is General rules with `text` off) → reports “Please choose at least one action…”. The **Selection only** button on the ribbon can always change the scope for the current session and updates the current settings.
- **Apply** in Options & Preview: applies the choices in the dialog to this normalization, and also sets them as the session's *current settings* (and remembers the Track Changes / skip checkboxes as before). It does **not** change the saved *default* or presets.
- **Save as default**: saves the whole profile currently selected in the dialog (6 basic choices + `headersFooters` option + 5 optional rules V06–V10) as the `[default]` block; the current settings are also set to the new default. Next time Word opens, Quick normalize uses this default.
- **Restore defaults**: asks for confirmation, resets `[default]` to the factory values in the table above, reloads them into the dialog and applies them to the current settings. **Saved presets are not deleted.**
- The **Track Changes** checkbox in the dialog still only takes effect when **Apply** is clicked (as before).

### 10.2. Presets and quick switching

- The **PRESET** bar at the top of the Options dialog: `— Custom —`, `Default`, then the saved presets. Selecting an item loads the profile into the boxes (standard, scope, fix characters, apply layout, skip), the **Fix text in existing headers/footers** option **and** the 5 optional rules V06–V10; editing any box automatically switches back to `— Custom —` (when the values no longer match `Default` or any preset). The Track Changes checkbox and Protected dictionary do not change when selecting a preset.
- **Save as preset…**: opens a name dialog (pre-filled with a suggestion based on the selected standard or the selected preset's name); name up to 60 characters, must not match reserved names (`Mặc định`, `Tùy chỉnh`, `Default`, `Custom`). If the name already exists → asks whether to overwrite. At most **30 presets**.
- **Delete preset**: only saved presets can be deleted (Default/Custom cannot be deleted), with a confirmation prompt.
- **Apply preset** menu on the **Gọt Chữ** tab (Word 2007–365): contains *Apply default settings*, each saved preset, and *Manage presets…* (opens Options & Preview). Selecting a preset → sets it as the current settings (including the preset's scope) and then immediately normalizes the document/selection with exactly that profile; the Result displays as usual. Selecting *Apply default settings* also runs immediately with the default profile (without changing the `[default]` block).
- Sample presets (created only when there is no `presets.txt` yet): **Agency documents** (Administrative Decree 30, whole document, fix characters/layout/skip on) and **APA essay** (APA 7, same); both leave the 5 optional rules V06–V10 **off**. They can be edited over or deleted like ordinary presets.

### 10.3. Storage & limits

- The file `%LOCALAPPDATA%\Gotchu\presets.txt` (UTF-8 with BOM) consists of a `[default]` block and `[preset]` blocks; each block has `name=…` (for presets) and the lines `standard=`, `scope=`, `text=`, `layout=`, `skipYellow=`, `skipBookmark=`, `headersFooters=`, `v06Spaces=`, `v07Ellipsis=`, `v08Bullets=`, `v09Tone=`, `v10Dates=`; lines starting with `#`/`;` are comments; unknown keys are ignored; boolean values accept `1/0`, `true/false`, `on/off`, `yes/no`; `v09Tone` accepts `keep`/`old`/`new` (or `0`/`1`/`2`); invalid/missing values use safe defaults (`auto`, `document`, on; missing optional rule and `headersFooters` keys = off/`keep`). Duplicate (case-insensitive) or empty preset names are ignored when reading.
- The file is written when the Options dialog closes (including **Close**/Esc) if presets/default changed. Deleting the file = returning to factory defaults plus the 2 sample presets (the skip options are taken from the registry `SkipYellowHighlight`/`SkipBookmark` if present, for soft upgrade from 2.2.0).
- The registry `SkipYellowHighlight`/`SkipBookmark` continues to be written according to the current settings for document compatibility; the official source since 2.3.0 is the profile in `presets.txt`.
- Uninstalling deletes both `presets.txt` and `protected-terms.txt` in `%LOCALAPPDATA%\Gotchu`.
- If multiple presets have the same profile, the **Default** item is preferred when auto-selecting in the PRESET bar; if none matches, the first matching item is selected.

## 11. Visual preview & Change details

Since **2.4.0**, the right-hand area of the **Options & Preview** dialog is a tab strip with **Preview**, **Change details** and **Protected dictionary**; since **2.5.0** there is also the **Extra rules** tab (V06–V10). The **Preview** button remains the only place that computes the preview; changing any setting (preset, standard, scope, fix characters/layout, Track Changes, skip options, Protected dictionary content, optional rules V06–V10, Restore defaults) **clears the old preview** and disables the **Copy report** button until **Preview** is clicked again.

### 11.1. Preview tab (color-coded changes)

- The preview text shows **inline changes** right in the line:
  - **Red + strikethrough**: old characters that will be removed (for example `&`, a straight `"` mark, a long `–`, a deleted comma).
  - **Dark green**: new characters that will be added (for example `và`, curly quotes `“…”`, a short `-`, an APA en dash `–`).
  - **Uncolored**: unchanged parts.
- The caption line right above the preview box states the color convention and the **30,000-character** limit; longer text is cut at the first 30,000 characters with the line “(… characters remaining; preview truncated)”.
- The preview uses the exact data of the real normalization: applied standard (auto-detected or manually chosen), scope, protected dictionary, skipped paragraphs (yellow highlight/bookmark — shown verbatim, not colored) and the **Fix characters & punctuation** option plus the optional rules V06–V10 as currently on/off.
- **Layout** (Decree 30 / APA 7) is not rendered in the preview box — it is only listed in the **Preview result** box (number of expected blocks) and in the **Change details** tab.
- Technical: the preview box is **RichEdit** (`Msftedit.dll` → class `RICHEDIT50W`; if unavailable, `Riched20.dll` → `RichEdit20W`); if neither can load, Gọt Chữ falls back to a plain-text `EDIT` box (shows the text after normalizing, and the caption changes to “Plain-text preview (no colors)”).

### 11.2. Change details tab

- **By paragraph:** each paragraph with changes starts with `Paragraph N — X changes:`; each change is one line `• [Rule] Before: […] → After: […]`. An empty part shows `(empty)` (for example when removing a comma: `Before: [,] → After: [(empty)]`).
- **Token-based matching (since 2.5.0):** the list uses a token diff (words/numbers, whitespace runs, punctuation) instead of individual characters, so it reads more easily: `Before: [hoà] → After: [hòa]`, `Before: [5] → After: [05]`, `Before: ["...  ] → After: [”… ]`. Adjacent changes (1–2 spaces apart) are merged into one line; strings consisting only of whitespace display `·` for space and `→` for tab (for example `Before: [··] → After: [·]`, `Before: [·] → After: [(empty)]`). Very long paragraphs (more than ~1,200 tokens) automatically fall back to character diff.
- **Rule labels** are assigned heuristically from the old → new pair (a change may carry several labels joined by ` + `):
  - **V01 — long dash → short dash**, **V02 — straight quotes → curly quotes** (double quotes), **V03 — “&” → “và”**, **V04 — remove comma before “và”**, **V05 — curly single quotes (nested quotation)**, **APA — number range → en dash** (when the standard is APA 7), otherwise **Other**.
  - With optional rules enabled: **V06 — extra whitespace**, **V07 — ellipsis → …**, **V08 — bullet → -**, **V09 — tone-mark placement** (old style ↔ new style), **V10 — Decree 30 dates** (zero-padding, for example `5` → `05`).
- **By layout:** when the preview applies layout, after the character section there is an `Expected layout (<standard>):` section listing each paragraph `• Paragraph N — <block type>` (for example `APA body paragraph`, `National heading`, `Recipients`…). If **Fix characters & punctuation** is off, the list only contains the layout part.
- **List limits:** at most **500** character changes and **500** layout lines are shown; the remainder says “(… more changes; list truncated)”. If there are no changes, it says “No character/punctuation or layout changes.”
- Before **Preview** is clicked, the tab shows the hint “Click ‘Preview’ to see the list of changes by paragraph and rule.”

### 11.3. Copy report button

- Enabled only after **Preview** succeeds; clicking it copies a **plain-text report** (UTF-16, `CF_UNICODETEXT`) to the clipboard, with 3 parts: the title `Gọt Chữ — Preview report`, the summary from the **Preview result** box, the **CHANGE DETAILS** section (the exact content of the Change details tab) and the **TEXT AFTER NORMALIZING** section (the final text **without** old struck-through characters; truncated to 30,000 characters if too long).
- After copying, Gọt Chữ reports “Report copied to clipboard.” (or the error “Could not copy to clipboard.” if the clipboard is busy). Clicking before previewing (button disabled) does nothing.
- The report is handy to paste into an email/notes/cross-check before clicking **Apply**. The preview and report are read-only — they do not modify the document.

### 11.4. Limits

- Rule labels in Change details are only **heuristic** based on the old/new character pair of each change; when one change merges several fixes, the label may contain multiple rules or fall into **Other** even though the final result is correct.
- The font size/color in the preview box are illustrative only (Consolas 9.5 pt, red strikethrough/dark green); they do not reflect the real font, size or layout of the document after normalizing.
- **Preview** does not modify the document, does not create revisions and does not change the Undo stack; everything only happens when **Apply** (or the Quick normalize/preset buttons on the ribbon) is clicked.

## 12. Optional rules V06–V10 (off by default)

Since **2.5.0**, the **Extra rules** tab in **Options & Preview** provides 5 new rules. **All are off by default** (V09 = *Keep unchanged*) so that Gọt Chữ behaves exactly like previous versions: only when you check a box (or choose a style for V09) does that rule run. Enabled rules are applied to **Preview**, **Change details**, **Apply**, **Quick normalize**, the standard-specific normalize buttons and presets.

Execution order: V01–V05/APA first, then **V07 → V08 → V09 → V10 → V06** (V06 cleans up whitespace last). Every rule respects the **Protected dictionary** (no edits inside protected phrases) and **skip regions** (yellow-highlighted paragraphs / `gotchu_skip` bookmark are not touched at all).

### 12.1. V06 — Extra whitespace

- Remove spaces/tabs **before punctuation**: `. , ; : ! ? …` and before closing brackets `) ] }` — for example `nói :` → `nói:`, `( xem )` → `(xem)`, `chờ …` → `chờ…`.
- Remove spaces/tabs **immediately after opening brackets** `( [ {` — for example `( xem` → `(xem`.
- **Merge consecutive spaces/tabs** into one space — for example `Anh  nói` → `Anh nói`; a run of tabs is also merged into one space.
- Remove spaces/tabs **at the end of a paragraph**.
- **Do not touch** leading indentation whitespace at the start of a paragraph (and at the start of a line after a soft line break `Shift+Enter`), do not change non-breaking spaces (NBSP), and do not fix whitespace inside the Protected dictionary.
- Each removal/merge counts as 1 change (`extra whitespace`). In **Change details**, whitespace-only parts display `·` (space) / `→` (tab).

### 12.2. V07 — Ellipsis

- `...` (3 consecutive periods) → `…` (U+2026). For example `chờ chút ...` → `chờ chút …`.
- `..` (2 periods) is left as is; `....` → `….`; `......` → `……`. Running again changes nothing (idempotent).
- If enabled together with V06, the space before `…` is also removed (`chờ chút…`).

### 12.3. V08 — Bullets

- At the **start of a paragraph** (after leading indentation whitespace or after a soft line break), unify the bullet symbols `•` (U+2022), `▪` (U+25AA) and `+` to `-` — for example `• Mục một` → `- Mục một`, `▪Mục` → `-Mục`, `+ Mục ba` → `- Mục ba`.
- `+` is only changed when followed by a space/tab or a letter (list item like `+Mục`), so it **does not** change `+84 123…` (phone number), `+5`, `+ (expression)` or mid-line addition (`A + B`). `•`/`▪` mid-line are also unchanged.
- Does not add a space after `-` if there was none; if enabled together with V06, multiple spaces after `-` are merged into one.
- Most useful when normalizing Decree 30 documents (lists often mix several bullet symbol styles).

### 12.4. V09 — Old/new style tone-mark placement

- Only applies to **open rhymes** `oa`, `oe`, `uy` at the **end of a syllable** (no final consonant), which is where the two tone-mark placement styles differ:
  - **Old style** (`old`): `hoà, thuỷ, khoẻ, thoả, tuỳ, nguỵ` — tone mark on the second vowel.
  - **New style** (`new`): `hòa, thủy, khỏe, thỏa, tùy, ngụy` — tone mark on the first vowel.
- Choose one of three settings in the **V09 — Tone-mark placement** box: *Keep unchanged (default)* / *Old style* / *New style*. The rule converts both ways (old → new or new → old) and handles uppercase (`HOÀ` ↔ `HÒA`, `THUỶ` ↔ `THỦY`, `KHOẺ` ↔ `KHỎE`).
- **Unchanged**: syllables with a final consonant such as `hoàn`, `toàn`, `hoàng` (the mark always sits on the main vowel) and words with `qu` such as `quý`, `quỳ`, `quỷ`, `quỹ`, `quỵ` (`qu` is the initial consonant, not the `uy` rhyme).
- Only moves the tone mark, does not change spelling/other content; running again changes nothing. Each converted syllable counts as 1 change (`tone-mark placement`).

### 12.5. V10 — Decree 30 dates

- Normalizes the full date form: `ngày D tháng M năm YYYY` → `ngày 0D tháng 0M năm YYYY` (zero-pads day/month with a single digit) — for example `Hà Nội, ngày 5 tháng 1 năm 2026` → `Hà Nội, ngày 05 tháng 01 năm 2026`.
- Case-insensitive keywords (`Ngày`, `Tháng`, `Năm`, `NGÀY`…); allows spaces/tabs between parts and **keeps** the original whitespace (enabling V06 merges them). Day/month already having 2 digits are left as is.
- Only accepts days **1–31**, months **1–12**, years of **exactly 4 digits**; forms missing the year (`ngày 5 tháng 1`), 2-digit years (`năm 26`) or invalid values (`ngày 35 tháng 13 năm 2026`) are left as is. Does not handle numeric forms like `5/1/2026` or `05-01-2026`.
- Each padded `0` counts as 1 change (`date → 05/01`), so `ngày 5 tháng 1 năm 2026` counts as 2 changes.
- The rule runs when you enable this box under any standard (General rules, Administrative, APA 7); the name “Decree 30” reflects the target style (date lines in administrative documents always have 2 digits).

### 12.6. Stored in presets & limits

- All 5 rules are part of the profile (see the table in section 10): keys `v06Spaces`, `v07Ellipsis`, `v08Bullets`, `v09Tone`, `v10Dates` in `%LOCALAPPDATA%\Gotchu\presets.txt` (`[default]` block and each `[preset]`). Old `presets.txt` files missing these keys are read as **off/`keep`** — not automatically enabled on upgrade. Sample presets (Agency documents, APA essay) also leave all 5 off.
- Toggling a rule (or changing V09) switches the PRESET bar to `— Custom —`, clears the old preview and disables the **Copy report** button; click **Preview** again. Selecting a preset reloads that preset's exact rule states (for example sample presets → all off).
- The **Preview** summary adds the line `Extra rules: V06, V07, V08, V09 new style, V10.` when any rule is on; the `Characters & punctuation: … changes: …` line and the **Result** dialog list each type separately (`extra whitespace`, `ellipsis → …`, `bullet → -`, `tone-mark placement`, `date → 05/01`).
- These rules intentionally **do not** fix: content inside the Protected dictionary/skipped paragraphs, leading indentation whitespace, `qu` and rhymes with a final consonant (V09), phone numbers/expressions with `+` (V08), missing/invalid dates (V10). For documents with many exceptions, enable rules one at a time and check the **Preview** + **Change details** tabs carefully before **Apply** (or use **Track Changes** to review revisions).

## 13. Extending character processing scope (footnotes, endnotes, text boxes, headers/footers)

Since **2.6.0**, when **Fix characters & punctuation** is on, Gọt Chữ fixes characters/punctuation not only in the main story but also in **extended stories** — especially needed for APA 7 because citations and number ranges often sit in footnotes/endnotes.

### 13.1. Scope

| Region | Processing | Notes |
| --- | --- | --- |
| **Main story** (including tables) | Characters/punctuation + layout (Decree 30 / APA 7) | As before; paragraphs with footnote/endnote reference marks or figure anchors are still fixed correctly thanks to hidden-character handling (section 13.3) |
| **Footnote** (`doc.Footnotes`) | Characters/punctuation only | Every paragraph in each footnote, including multi-paragraph footnotes; no layout applied |
| **Endnote** (`doc.Endnotes`) | Characters/punctuation only | Same as footnotes; very useful for APA 7 (`45-67` → `45–67`, curly quotes, keeping `&`) |
| **Text boxes/shapes** (`doc.Shapes`) | Characters/punctuation only | Every shape with `TextFrame.HasText`, including text boxes inside a **group** (`GroupItems`, recursive); every paragraph in the box; no layout applied |
| **Headers/footers with existing content** | Characters/punctuation only — **only when the option is enabled** | The **Fix text in existing headers/footers** option (**off** by default, key `headersFooters` in profile/preset); all 3 types primary / first page / even pages of each section; skip headers/footers that are `LinkToPrevious`; no layout changes, no inserting/changing page numbers |

- Rules applied to extended regions are identical to the main story: V01–V05/APA (according to the current standard) and enabled optional rules V06–V10 (section 12), respecting the **Protected dictionary**.
- **No layout** is applied to extended regions: no font/size/bold/italic changes, no alignment/indent/line-spacing changes, no PageSetup changes or page numbers added in footnotes/endnotes/text boxes/headers/footers. Headers/footers only get the exact target characters edited; surrounding formatting is kept.
- **Empty** headers/footers are still left alone for the automatic page-number mechanism of Decree 30/APA (as before); when a header/footer has content and the option is enabled, automatic page numbers are still not added (content already exists) and the message “Header/footer already has content…” is updated to explain this.

### 13.2. “Selection only” scope, skipping & reporting

- **Selection only** (ribbon button or **Selection** checkbox in Options): only processes selected paragraphs in the **main story**; does not touch footnotes, endnotes, text boxes/shapes or headers/footers (same behavior as before).
- **Skip regions:** paragraphs in extended regions that are **highlighted yellow** (whole paragraph or part) are skipped (no character fixes); the `gotchu_skip` bookmark only applies to main-story paragraphs (Word bookmarks belong to the main-story story).
- **Preview:** text from extended regions is appended after the main story (same red/green coloring), the summary line adds `Extended regions: footnotes: N paragraphs, endnotes: N paragraphs, text boxes/shapes: N, headers/footers: N paragraphs.` (plus `skipped (yellow): N paragraphs` if any).
- **Change details:** each region has its own heading instead of `Paragraph N`: `Footnote 1 — …`, `Endnote 1 — …`, `Text box/shape 1 — …`, `Header (section 1) — …`, `Footer (section 1) — …` (adding `(first page)` / `(even pages)` for first-page / even-pages).
- **Result:** adds an **EXTENDED REGIONS (FOOTNOTES, SHAPES, HEADERS/FOOTERS)** section listing the number of processed paragraphs per type (and skipped paragraphs if any); the number of fixed positions / checked paragraphs in the Characters & punctuation section now includes extended regions.
- **Copy report:** the `TEXT AFTER NORMALIZING` section appends the fixed text of extended regions after the main story (one paragraph per line).

### 13.3. Hidden characters, coordinate verification & undo

- In Word, a paragraph with a **footnote/endnote reference mark** (or inline shape anchor…) occupies character positions in the `Range` but `Range.Text` does not return that character. Gọt Chữ reconstructs the text with a placeholder symbol `U+FFFC` at the exact positions of hidden characters (found by binary-searching the length of the prefix `Range.Text`, only runs when the `Range` length is greater than `Range.Text`), so:
  - hunks never cut across a hidden character → **footnote/endnote reference marks are never lost**;
  - hunk ↔ `Range` coordinates are always 1:1 with Word (even for paragraphs with multiple footnotes/endnotes or inline objects in the same paragraph);
  - the `U+FFFC` symbol is filtered out when displaying Preview/Change details/report and when computing layout/detection.
- **Coordinate verification (fail-closed):** before writing, every hunk in every story gets a sub-`Range` in the correct story (main story uses `Document.Range`; footnote/endnote/text box/header/footer use `Range.Duplicate` + `SetRange` on the original story) and compares `Range.Text` with the old text; on mismatch → stop immediately, report “Could not determine the character positions to fix in Word…” and **nothing has been changed**.
- **Undo & Track Changes:** all changes (main story + every extended region, including headers/footers) are in the **same `UndoRecord`**, written in reverse order from the end to the beginning; one `Ctrl+Z` restores everything (verified by automation: one `Undo(1)` restores the main story, multi-paragraph footnote, endnote, text box, shape group and header/footer with the same formatting). When **Track Changes** is on, edits in extended regions are also recorded by Word as revisions normally.

### 13.4. Limits

- Does not process **comments** (not in scope yet), **existing tracked changes** (still blocked as before when the document has unaccepted revisions), **text boxes/shapes inside headers/footers** and **inline shapes** (`InlineShapes` have no `TextFrame`).
- Only processes text boxes/shapes at the document body layer (`Document.Shapes` + `GroupItems`); text boxes nested in complex canvases/drawing frames may not be recognized.
- **Fields** (for example page numbers, cross-references) in headers/footers/text boxes: if the field result contains characters that a rule would edit, Gọt Chữ may replace characters in the field result; page numbers contain only digits so they are unaffected by V01–V05/APA (unless V06–V10 are enabled and affect surrounding spaces/dates).
- **Selecting part of a footnote/text box** is not supported: **Selection only** applies to the main story only; to limit changes in a footnote/text box, highlight yellow the part to keep or use **Preview** to check first.
- For important documents, still save a copy or enable **Track Changes**; check the **Change details** tab (headings `Footnote…`, `Text box/shape…`, `Header…`, `Footer…`) carefully before **Apply**.

## 14. Batch normalize (multiple `.docx` files / whole folders)

Since **2.7.0**, the **Batch normalize…** button on the **Gọt Chữ** tab opens the dialog of the same name (`IDD_BATCH`, `src/native/addin/batch.cpp`) to normalize multiple files in sequence without opening each one.

### 14.1. Adding files & folders

- **Add files…**: the Open dialog allows selecting **multiple files** at once; only files with the `.docx` extension (case-insensitive) are added. Files with other extensions (`.doc`, `.docm`, `.pdf`, `.txt`…) are ignored.
- **Add folder…**: picks a folder with the standard folder picker (`IFileOpenDialog` + `FOS_PICKFOLDERS`); scans `.docx` files directly in that folder in name order (case-insensitive). Enable **Include subfolders when adding a folder** to scan subfolders too (recursive). Word temporary files (`~$…docx`) are always ignored.
- The list shows full paths, without duplicate entries (case-insensitive path comparison), at most **2000 files**. **Clear all** empties the list. A folder with no `.docx` files reports “No .docx files found in the selected folder.”
- When adding a folder without recursion, only top-level files are added; to get subfolders too, enable the recursive checkbox and add again (existing files are not duplicated). Adding only changes the pending list, **no files are modified yet**.

### 14.2. Settings in the dialog

The boxes are pre-filled from the **current settings** (same as **Quick normalize**/the last normalize) but changes here **do not** overwrite the current settings, saved presets or the saved default:

- **Standard to apply**: `Auto-detect (recommended)` — each file is detected separately with the same signals as Quick normalize; or force `General rules — V01 to V05`, `Administrative & project dossiers — Decree 30/2020/NĐ-CP`, `Academic — APA 7`, `Custom layout` — uses exactly the `CustomLayout` of the **current settings** (to use a “University X” preset, select that preset in **Options & Preview** or the **Apply preset** menu first, then open Batch normalize; see section 15).
- **Fix characters & punctuation** (on by default), **Apply layout (Decree 30 / APA 7 / custom)** (on by default; only effective when the applied standard is Administrative, APA or Custom layout — for example forcing Administrative on a file that is otherwise a plain document still applies the layout), **Fix text in existing headers/footers** (off by default) — same meaning as in **Options & Preview**.
- **Extra rules**: V06 extra whitespace, V07 ellipsis, V08 bullets, V10 Decree 30 dates (all off by default) and V09 tone-mark placement (`Keep unchanged (default)` / old style / new style).
- If both **Fix characters & punctuation** and **Apply layout** are off (or the standard has no layout), each file reports “Nothing to do with the detected standard…”.
- The **Protected dictionary** in use and the default skip options (yellow highlight + `gotchu_skip` bookmark) are always applied to each file.
- The dialog has no separate Quick normalize button: to use the saved settings exactly, choose the corresponding standard/rules in the dialog.

### 14.3. Save modes

- **Save a copy next to the original file (suffix `-gotchu`)** (default): the result file is `<name>-gotchu.docx` in the **same folder** as the original (`01-general.docx` → `01-general-gotchu.docx`). If the copy already exists it is overwritten; the original file is not modified. Read-only original files can still be copied (the copy has normal attributes).
- **Overwrite original files (with confirmation)**: before running, the dialog asks `Overwriting will directly replace N original files and cannot be undone without a backup. Continue overwriting?`; choosing **No** does nothing (list and files unchanged); only **Yes** overwrites. Read-only files are refused with a separate message; overwritten originals cannot be restored with `Ctrl+Z` — back up first.
- **Files with no changes** (no character hunks and no new layout applied): reports `• … (no changes — skipped)`, and does **not** create a copy or overwrite. So in overwrite mode, already-compliant files are preserved exactly.
- **Files open in Word** (in the same Word instance running the command) or **locked by another program**: report a separate error and skip that file, continue with the others. A `-gotchu.docx` copy that is open in Word is checked the same way.

### 14.4. Per-file processing

1. Check the file: exists, not a folder, readable; in overwrite mode not read-only; first 4 bytes must be the ZIP signature (`PK`) of an OOXML package — corrupt or password-protected/encrypted files (actually OLE files, not ZIP) are rejected immediately with a clear message, avoiding Word hanging on a password/repair dialog.
2. Open the file with `Documents.Open` (Word is running with alerts hidden and `ScreenUpdating` off), activate the document, temporarily set `TrackRevisions = false` so the result has no new revisions regardless of the original file's Track Changes setting. (Documents with unaccepted tracked changes are still blocked by the fail-closed mechanism of `wd::apply` as in normal normalize.)
3. Determine the standard: **Auto** → `detect(snapshot.processableText)` on that file; or use the forced standard in the dialog.
4. Call `wd::apply(..., useSelection=false, ...)` — exact standard, characters, layout, rules V06–V10, **Protected dictionary**, yellow highlight/`gotchu_skip` skipping; all `Range.Text` coordinate checks and a single `UndoRecord` still happen as in normalizing an open document (no “Selection only” for batch).
5. If there are changes: overwrite with `Save`, or save a copy with `SaveAs(<name>-gotchu.docx, 12)` (compatible with both Word 2007 and 2010+). If no changes: do not save. Close the document (`Close(0)`) before moving to the next file.
6. After all are done, re-activate the user's previously open document and restore Word's `ScreenUpdating`/`DisplayAlerts`. An error on one file only affects that file; other files are still processed.

### 14.5. Report & status

- While running: the status line shows `Processing i/N: <file name>`, the list/settings and the **Batch normalize**/**Close** buttons are locked (cannot close the dialog midway). The **RESULT** box is updated progressively per file.
- Each result line:
  - `✓ <source> → <copy> (N positions fixed)` or adds `, layout applied` when layout was applied;
  - `✓ <file> (overwritten, N positions fixed[, layout applied])` in overwrite mode;
  - `• <file> (no changes — skipped)`;
  - `✗ <file>: <reason>` — specific reason: file is open in Word, copy file is open, file is read-only, file is in use by another program, no read permission, not a valid `.docx` (or password-protected), could not open/activate/save, nothing to do with the selected standard…
- Final status line: `Done: N files — X succeeded, Y failed.` (files with no changes still count as “succeeded” because they were processed without error). Results are kept until the next **Batch normalize** or **Clear all**.

### 14.6. Limits & notes

- Only plain `.docx` files are processed (not `.doc`, `.docm`, `.dotx`, `.pdf`, encrypted/password files). Files open in Word are not processed.
- No **Selection only**, no per-file preview/details before writing, no pause/cancel midway, no merging multiple files into one, no logging to a file. To preview a special file, open it and use **Options & Preview** as usual.
- Overwriting directly modifies disk files and **cannot be undone with `Ctrl+Z`**; back up first. A `-gotchu` copy is overwritten if it already exists; an original file whose name already ends in `-gotchu` produces `-gotchu-gotchu.docx` (not detected automatically).
- Files on network drives/OneDrive must be available locally (synced) and writable; files being synced/locked may report open or save errors.
- The dialog runs on the Word thread, so the Word UI is temporarily unresponsive while processing many large files; wait for the `Done: …` status line before continuing.
- Result files use exactly the same mechanisms as normal normalize: extended regions (footnotes/endnotes/text boxes/headers-footers) only get character fixes, existing headers/footers only get text fixes when the option is on, tables only get character fixes, comments/existing tracked changes are not processed… (see section 13). For important documents, try on copies and check a few representative files carefully before running on a whole folder.

## 15. Custom layout — define your school/agency layout yourself

Since **2.8.0**, besides **General rules**, **Administrative (Decree 30)** and **Academic (APA 7)**, Gọt Chữ lets you define your own presentation layout and save it as multiple **custom presets** — for example “University X”, “Agency Y”, “Project report” — to reuse for **Preview**, **Apply**, **Quick normalize**, the **Apply preset** menu and **Batch normalize**.

### 15.1. Opening & editing custom layout

1. Open **Options & Preview** → 5th tab **Custom layout**.
2. Select the standard **Custom layout** in the **STANDARD TO APPLY** box, or simply edit any box in the tab — Gọt Chữ automatically switches the standard to Custom layout, turns on **Apply layout** automatically, clears the old preview and updates the **WHAT DOES THIS STANDARD DO?** table with a summary of the layout in use.
3. Options that can be set:

| Item | Meaning & limits |
| --- | --- |
| **Paper size** | Combo `A4` (21 × 29.7 cm), `A5` (14.8 × 21 cm), `Letter` (21.59 × 27.94 cm), `Legal` (21.59 × 35.56 cm), `Custom` + two boxes **Width (cm)** / **Height (cm)** (5–60 cm). Choosing the combo fills Width/Height automatically; editing Width/Height to match a standard size re-selects the combo, otherwise `Custom`. **Set Width > Height for landscape** — Gọt Chữ sets `Orientation` accordingly. |
| **Margins** | **Top / bottom / left / right margin (cm)** — each 0–10 cm; left + right (or top + bottom) margins must be smaller than the paper size by at least 1 cm (leaving a content area). |
| **Header/footer distance** | **Header distance (cm)**, **Footer distance (cm)** — 0–10 cm (`HeaderDistance`/`FooterDistance`). |
| **Font** | Quick-pick Times New Roman, Arial, Calibri, Cambria, Georgia, Verdana, Tahoma, Courier New or type another font name (not empty, at most 64 characters). |
| **Font size** | 6–72 pt (decimals allowed, e.g. `12.5`). |
| **Line spacing** | Number of **lines** 0.8–5.0: `1` = single (`LineSpacingRule 0`), `1.5` = 1.5 lines (`1`), `2` = double (`2`); other values (e.g. `1.15`, `1.25`) use Word's multiple (`LineSpacingRule 5`, `LineSpacing = 12 × lines` points). |
| **First-line indent** | −5…5 cm. Positive = first-line indent; **negative = hanging indent** — useful for school-style reference lists. |
| **Alignment** | `Left`, `Center`, `Right`, `Justified` — body paragraph alignment. |
| **Space before / Space after** | Paragraph spacing before/after (pt) 0–100 (`SpaceBefore`/`SpaceAfter`). |
| **Page number position** | `No page numbers`, `Header — left/center/right`, `Footer — left/center/right`. Page numbers use the selected font and size. |
| **Hide page number on first page** | Turns on `DifferentFirstPageHeaderFooter` so the first page has no page number (applies when page numbering is on). |

4. Decimal numbers can be entered with a period (`2.5`) or comma (`2,5`); in the preview/result, numbers display according to the interface language (Vietnamese uses commas).
5. Invalid values (text in a numeric box, out of range, margins exceeding the paper size, empty font) are blocked right when you click **Preview**, **Apply**, **Save as preset…** or **Save as default**, with a message stating the item and valid range; the cursor is moved to the invalid box and the dialog stays open. Boxes being typed in only use default/clamped values temporarily for the summary table, and nothing is written to the document.

### 15.2. How custom layout is applied

- **Character rules:** the Custom layout standard uses exactly the character/punctuation rules of **General rules** (V01–V05) plus enabled optional rules **V06–V10**, the Protected dictionary and skip regions. It does **not** use APA rules (keeping `&`, en dash for number ranges) — if you need APA style, select the APA 7 standard.
- **Paragraphs that get layout:** every body-level paragraph **except** paragraphs inside tables and skipped paragraphs (yellow highlight / `gotchu_skip` bookmark); paragraphs in tables still get character fixes but keep their font/size/alignment/line spacing.
- **Already-centered paragraphs** (the paragraph's existing centered alignment): stay **centered** and get **no first-line indent**, but still receive font/size/line spacing/paragraph spacing from the custom layout — handy for centered headings.
- **Existing bold / italic** of each paragraph/character is kept (only font, size, black color are set).
- **Page setup:** applied to **every section** of the document: paper size, orientation, 4 margins, header/footer distance (when not in **Selection only** mode). In **Selection only** mode, only selected paragraphs get formatting; paper size/margins/page numbers are not changed (like Decree 30/APA).
- **Page number:** only added when the document has **one section** and the **region where the page number will be inserted** (header if Header is chosen, or footer if Footer is chosen) is empty (both first page and regular pages). Unlike Decree 30/APA (which checks both header and footer), Custom layout only checks the target region — so you can have a school/agency name in the header and still get a page number in the footer. If the target region already has content, Gọt Chữ keeps it and notes “The header/footer region for the page number already has content…” (`note.page_number_area_present`). Multi-section documents: paper size/margins are still applied but no page number is added automatically (existing headers/footers kept).
- **Not touched:** footnotes/endnotes/text boxes/existing headers/footers (except character fixes as in section 13), no auto-created headings, lines, frames, no table relayout, no edits to reference list content.
- **One `Ctrl+Z`** undoes the entire normalization (Word 2010 and later).

### 15.3. Saving as multiple presets (“University X”, “Agency Y”…)

- After editing the layout in the **Custom layout** tab, click **Save as preset…** (the PRESET bar above) → enter a name (e.g. `University X`) → **Save preset**. The preset stores the **entire** current selection: standard (usually Custom layout), scope, fix characters/layout, skip, rules V06–V10, the header/footer option and **the whole custom layout** (paper size, margins, font, size, line spacing, first-line indent, alignment, paragraph spacing, header/footer distance, page number position, hide first page).
- Create “Agency Y” next by editing the boxes and clicking **Save as preset…** again. At most 30 presets, name up to 60 characters; duplicate names ask to overwrite; names “Mặc định”/“Tùy chỉnh” (and their English equivalents) cannot be used.
- Presets are written to `%LOCALAPPDATA%\Gotchu\presets.txt` when **the dialog closes** (including **Close**/Cancel, no need to click Apply). Missing `custom*` keys (files from ≤ 2.7.0 or presets that are not Custom layout) = default custom layout (A4, margins 2/2/3/1.5 cm, Times New Roman 14, 1.5 line spacing, 1 cm first-line indent, justified, before 0/after 6 pt, page number footer center, first page not hidden).
- **Reusing:**
  - Choose the preset in the **PRESET** bar in Options & Preview → the boxes reflect the preset's exact layout; click **Preview** / **Apply**.
  - **Apply preset** menu on the **Gọt Chữ** tab → choose `University X` / `Agency Y` → normalize immediately with that preset (no need to open Options).
  - **Save as default** → every subsequent **Quick normalize** (even after reopening Word) uses that custom layout.
  - **Batch normalize**: choose the `Custom layout` standard in the Batch normalize dialog to use the custom layout of the **current settings** (to use a particular preset, select it first via the **Apply preset** menu or **Save as default**).
- **Keys stored in `presets.txt`:** `standard=custom` plus 17 keys `customPageWidth`, `customPageHeight`, `customMarginTop`, `customMarginBottom`, `customMarginLeft`, `customMarginRight`, `customHeaderDistance`, `customFooterDistance`, `customFont`, `customFontSize`, `customLineSpacing`, `customFirstLineIndent`, `customAlign` (`left|center|right|justify`), `customSpaceBefore`, `customSpaceAfter`, `customPageNumber` (`none|header-left|header-center|header-right|footer-left|footer-center|footer-right`), `customHideFirstPage` (`1|0`). Numeric values use a period; reading is fault-tolerant: invalid/out-of-range numbers keep the default or are clamped to the valid range.

### 15.4. Preview, Result & limits

- **Preview** states explicitly `Standard applied: Custom layout (manually chosen)`, the section `Expected layout (Custom layout):` with the number of body paragraphs / centered paragraphs, and the line `Custom layout: size 16 × 24 cm, margins T/B/L/R 1.5/2.5/2/1.8 cm, Arial 12.5 pt, line spacing 1.25 lines, first-line indent 0.6 cm, alignment Right, space before 4 pt, space after 8 pt, page number: Footer — right, hide page number on first page.` (when No page numbers is chosen: `no page numbers.`).
- **Change details** has lines `• Paragraph N — body` / `• Paragraph N — centered paragraph` under `Expected layout (Custom layout):`; the Copy report contains the full summary/details/text after normalizing.
- **Result** has a `LAYOUT — Custom layout` section, the line `→ Settings: …` and 2 specific notes (centered paragraphs; paragraphs in tables/skipped paragraphs).
- **Limits:** does not auto-recognize heading/summary blocks like Decree 30 or reference headings/items like APA; applies only one body style + keeps centered paragraphs. Does not create frames/lines/title pages, does not relayout tables, does not change table font/formatting, does not change signature/note fonts. Does not apply layout to footnotes/endnotes/text boxes. Page numbers only apply to single-section documents. Word may round/snap margin and spacing values to twips (very small deviation). Font names must exist on the machine; Word will substitute if missing. For multi-section documents or complex headers/footers, check again after Apply and use `Ctrl+Z` if not satisfied.

## 16. APA 7 Assistant (title page, assign Heading 1–5, check reference list)

Since **2.9.0**, the **APA 7 Assistant…** button on the **Gọt Chữ** tab opens the `APA 7 Assistant` dialog (`IDD_APA`, 3 tabs). This is an **extra helper** tool for APA 7 writing, separate from Gọt Chữ's APA 7 standard; both write operations (title page, Heading) are grouped in one `UndoRecord` so `Ctrl+Z` undoes them in one step, while the reference list check is **read-only**.

### 16.1. “Title page” tab — create an APA 7 (student) title page from a template

- **Input fields:** **Paper/project title** (required), **Author** (required), **Institution / Department / School**, **Course code and name**, **Instructor**, **Submission date**. The date box is pre-filled with today's date in the interface language (`December 29, 2026` / `Ngày 29 tháng 12 năm 2026`); it can be edited freely. Optional fields left empty are **not inserted** (no extra blank lines are left). Missing title or author reports a separate error and moves the cursor to that box.
- **Content inserted at the beginning of the document** (before all existing content):
  1. **3 blank lines** (the title starts around line 4, per the APA 7 student title page template);
  2. **Title** (exactly as typed, **bold**, centered);
  3. **1 blank line** if there is at least one additional field;
  4. then in order **Author**, **Institution/Department/School**, **Course code and name**, **Instructor**, **Submission date** (empty fields skipped).
- **Formatting of each title page line:** Normal style, Times New Roman 12, black, centered, **double** line spacing, first-line/left/right indent 0, space before/after 0, no automatic caps/no underline/no italic; only the title line is bold; `OutlineLevel` = body text. The title page is not treated as a Heading.
- **Page break:** if the document already has text/numeric content, the first existing content paragraph gets `PageBreakBefore` to start on a new page; existing content is not deleted/edited.
- **Paper size & margins:** set for **every section** per APA 7: A4 (21 × 29.7 cm), portrait, all 4 margins 2.54 cm, header/footer distance 1.27 cm.
- **Page number:** if the document has **exactly 1 section** and the primary header is empty, Gọt Chữ adds a `PAGE` field to the header, **right**-aligned, Times New Roman 12, black, and turns off `DifferentFirstPageHeaderFooter` so the page number shows on the title page too (page 1). If the header already has content or the document has multiple sections, Gọt Chữ **does not** add a page number and the status line states why; the footer is not touched.
- The status line reports `Created an APA 7 title page at the beginning of the document. Press Ctrl+Z to undo.` plus `Added page number at top right.` or a note that no page number was added.
- **Note:** the tool inserts a new title page every time it is clicked; if clicked by mistake, press `Ctrl+Z` before clicking again. The tool does not fix body paragraphs (use the **APA 7** standard / **Quick normalize** for the body), does not create a professional paper title page and does not delete an old title page.

### 16.2. “Assign Heading 1–5” tab — suggest heading lines & apply APA formatting

- **How suggestions work (`suggestApaHeadings`):** scans body-level paragraphs (skipping paragraphs in tables, yellow-highlighted/bookmarked paragraphs), skips blank lines, sentences ending in `.`/`!`/`?`, lines starting with a bullet (`-`, `–`, `—`, `•`, `▪`, `+`, `*`, `·`), lines that are too long (>120 characters or >18 words). A line is suggested when it has at least one signal:
  - **Formatting:** bold, italic or centered (read from Word);
  - **All uppercase** (≥3 letters, no lowercase);
  - **Numbering:** `1.`, `1.1`, `1.1.1`, `1.1.1.1`, `1.1.1.1.1` at the start of the line (up to 5 levels);
  - **Keywords:** `Chương`/`Phần`/`Chapter`/`Part`/`Section` → level 1; `Mục`/`Tiểu mục`/`Subsection` → level 2; main sections `Giới thiệu`, `Phương pháp`/`Phương pháp nghiên cứu`, `Kết quả`, `Bàn luận`/`Thảo luận`, `Kết luận`, `Tổng quan`, `Cơ sở lý thuyết`, `Literature review`, `Tài liệu tham khảo`/`References`, `Lời cảm ơn`/`Acknowledgments`, `Tóm tắt`/`Abstract`, `Phụ lục`/`Appendix` (and their English equivalents) → level 1. Accented letters are kept when matching keywords so `phần` is not confused with `phân tích`, `mục` with `mức`.
- **Suggested level:** numbering depth (priority) → keyword level → centered = 1 → italic = 3 → bold = 2 → uppercase = 1 → otherwise 1. At most 80 suggested lines.
- **Interface:** the list shows `[Level N] <line>` or `[Skip] <line>`. Selecting a line → the **Level for selected line** combo shows the current level; changing the combo (**Skip (no change)** or **Level 1–5**) updates that line in the list immediately. **Rescan suggestions** re-reads the document and resets all suggestions. **Apply Heading 1–5** only applies to lines with level 1–5 (lines set to “Skip” stay completely unchanged); if everything is skipped it reports “No lines selected to apply”.
- **Formatting when applied** (one `UndoRecord`; iterates from the last paragraph to the first):
  - Assigns the **built-in Word style Heading 1–5** (`Styles.Item(-2…-6)`) so it has **Outline level 1–5** (shows in Navigation Pane/TOC) and `KeepWithNext`.
  - Overrides direct APA 7 formatting: Times New Roman 12, black, bold, **double** line spacing, space before/after 0, left/right indent 0, removes all caps/small caps/underline:

| Level | Alignment | Bold | Italic | First-line indent | Trailing mark |
| --- | --- | --- | --- | --- | --- |
| **1** | Center | Yes | No | 0 | None added |
| **2** | Left | Yes | No | 0 | None added |
| **3** | Left | Yes | Yes | 0 | None added |
| **4** | Left | Yes | No | 1.27 cm | **Add `.` if missing** |
| **5** | Left | Yes | Yes | 1.27 cm | **Add `.` if missing** |

  - Levels 4–5 in APA are **run-in headings** with the content following; the tool only formats the heading line (1.27 cm indent, bold/(bold italic), adds a trailing period if missing) and **does not** merge the following line into the same paragraph — you join or type the content after the period yourself.
  - Unselected/skipped lines do not change style, font, text or punctuation.
- **Limits:** suggestions rely on formal/keyword signals so they may miss unformatted headings or wrongly suggest bold/centered non-heading lines; lines already ending with a period (including level 4–5 headings that already have a period) are not suggested; multi-line headings or lines longer than 120 characters/18 words are skipped; does not auto-number sections, create a table of contents, or delete old Headings. Check the list before **Apply** and use `Ctrl+Z` if needed.

### 16.3. “References” tab — check ABC order & match citations (report only)

- **Principle:** only reads the document and shows a report in a read-only box — **does not edit any character, order, style or citation**. The **Copy report** button copies the entire report to the clipboard for pasting elsewhere.
- **Finding the reference section:** the first line matching (after removing accents/case, dropping a trailing colon) one of `Tài liệu tham khảo`, `Danh mục tài liệu tham khảo`, `Danh mục tham khảo`, `Tài liệu trích dẫn`, `References`, `Reference list`, `Bibliography`. Not found → reports `Could not find a “Tài liệu tham khảo” / “References” section…` (still scans citations in the whole document to report missing entries).
- **Splitting the reference section:** each non-empty paragraph after the heading is **one entry** until `Phụ lục`/`Appendix`/`Appendices` is encountered (stop) or the end of the document; blank paragraphs are skipped. Each entry takes:
  - **First author:** the part before the `(`/`[` of the year (or before the year if there is no parenthesis), cut before the first comma (`Smith, J., & Jones, K.` → `Smith`; `Nguyễn Văn A. (2020)` → `Nguyễn Văn A`; `Bộ Giáo dục và Đào tạo. (2020)` → the whole organization name), removing `& …` if any.
  - **Year:** the first 4 digits inside `(YYYY)`/`[YYYY]` (also accepts `2020a`); if not present, looks for a standalone 4-digit number; entries without a year are warned `could not determine year`.
  - **Comparison/sort key:** lowercase, Vietnamese accents removed (folded), punctuation/`&`/`/` removed, whitespace collapsed (`apaSortKey`).
- **A. ABC order:** sorted by first-author key ascending; same author then year ascending; same year then full text. Correct → `✓ ABC order is correct.`; incorrect → `✗ ABC order is incorrect — suggested order…` with a numbered list of all entries in the correct order (max 80 entries, remainder noted). No entries → `No entries to sort.`
- **B. In-text citations ↔ reference list:** only scans paragraphs **before** the reference section (does not scan after an Appendix). Recognizes:
  - **Parenthetical:** `(Author, year)`, `(Author, year, p. 12)`, multiple citations separated by `;`, prefixes `e.g.,`/`vd.,`/`see`/`xem`, `et al.`; the author is the part before the comma right before the year, taking the first author before `&`/`and`/`và`/`et al.`/`và cộng sự`.
  - **Narrative:** `Smith (2020)`, `Smith et al. (2021)`, `Theo Nguyễn Văn A (2020)`, `Smith & Jones (2019)`, `Smith và Jones (2019)`, `Jones & Lee (2018)` — walks back to the start of the phrase before `(year)`, removes leading words (`Theo`, `According to`, …) and trailing conjunctions; requires the phrase to contain uppercase letters and ≤7 words to avoid confusing common nouns.
  - Deduplicated by (author key, year). For each citation: no author in the reference list → **Missing from reference list** (with paragraph); author present but no matching year → **Year mismatch** (with the years present in the list); entry in the reference list with no citation → **In reference list but no in-text citation found**. No missing/year mismatch/no-citation → `✓ No issues found…`.
- **C. Notes & limits:** the report always includes heuristic notes (organization names, Vietnamese names with/without accents, `et al.`, `&`/`và`/`and`, other spellings may be missed), a note that it is **report only, does NOT auto-fix** and how the list is split.
- **Limits:** only understands the “one entry per paragraph” structure after the section heading until an Appendix; does not handle reference lists spanning multiple paragraphs/entries, tables, text boxes, footnotes; does not check hanging indents, italicizing book/journal titles, DOI/URL or the order of multiple authors within an entry; citations not following `(Author, year)` / `Author (year)` patterns (e.g. “theo nghiên cứu năm 2020 của Smith”, “[1]”, numbered notes) may not be recognized; abbreviated organization author names (`WHO` ↔ `World Health Organization`) are not linked automatically; a year in parentheses without a preceding comma (`(Smith 2020)`) is not counted as a citation; a phrase may be misidentified if sentence-initial capitalization appears before `(year)` — check warnings manually. The tool **does not fix** order or content: use the report as a checklist and fix them yourself in Word.

## 17. Per-document standard memory, insert extra page numbers & 3.0.0 changes

### 17.1. Per-document standard memory (`GotchuStandard`)

- Since **3.0.0**, after every successful normalize (Quick normalize, standard buttons, Apply in Options or Batch normalize), the applied standard is written to the document's **document variable** named `GotchuStandard`: `general`, `admin`, `apa` or `custom`.
- **Quick normalize** on a document that already has this variable uses the remembered standard directly instead of re-running detection — avoiding detection drift when content changes between normalizations. The variable travels with the `.docx` file; it does not affect displayed content, is not printed, and is not counted as a paragraph.
- **Options & Preview** shows the remembered standard when the current setting is Auto-detect. To re-detect: choose **Auto-detect (recommended)** then **Apply**; the new result overwrites the variable.
- Uninstalling the add-in does not remove the document variable from saved files.

### 17.2. “Insert extra page numbers (keep existing content)” option

- Default (off) keeps the old behavior: if the header/footer region where the page number would be inserted already has content (or with Decree 30/APA 7, any header or footer has content), **no** page number is inserted and the reason is noted.
- When this option is on (stored in profile/preset, key `addPageNumberWhenHeaderNotEmpty=1`):
  - Target region empty but the other region has content → insert the page number into the target region, keep the other region as is.
  - Target region already has content → **only append** a tab + `PAGE` field at the end of the existing content (before the final paragraph mark), **without deleting/editing old content**, without changing the existing paragraph's alignment/indent/line spacing; only set font/size/color/bold/italic for the page-number field per the standard.
  - Multi-section documents still do not get automatic page numbers (existing headers/footers kept).
- This option applies to Quick normalize, standard buttons, Options & Preview, presets and Batch normalize (according to the current settings).

### 17.3. Update check, issue reporting, offline docs & silent install

- **Check for updates:** automatically when Word starts (at most once/24 hours, only calls `api.github.com/repos/BeSuaIT/gotchu/releases/latest`, sends no documents/personal data; silent on failure) and manually via the button that opens the Releases page. Auto-check on/off is stored in the registry `AutoUpdateCheck`.
- **Report an issue / suggestion:** dialog for email (optional), issue title, details, attached image; opens the GitHub `issues/new` page with pre-filled content (including Gọt Chữ version, Word version, interface language). The image is copied to the clipboard for `Ctrl+V` into the issue. **No data is sent before the user clicks “Submit new issue” on GitHub.**
- **Offline documentation:** **Rules & limits** and **User guide** are two PDF files embedded in the DLL (RCDATA), written to `%LOCALAPPDATA%\Gotchu\docs` and opened with the default PDF viewer; no network needed, and they are not editable Word documents.
- **Silent install:** `Gotchu-Setup.exe /silent /lang=vi|en` and `/uninstall /silent`; still only writes HKCU, no Administrator needed. Exit codes: 0 success, 1 error, 2 Word is open, 3 invalid arguments.

## 18. 3.1.0 utilities — Read amount & Layout tools

> **Attribution:** the **Utilities** group and the way native Word icons are used on the ribbon are inspired by the **“Chuẩn hóa thể thức”** add-in by **Nguyễn Ngọc Tiến** (@tiennn.ict) — <https://ngoctien.id.vn/> / <https://ngoctien.ng/chuan-hoa-the-thuc> (Apache-2.0). Gọt Chữ is implemented independently in C++/Win32 and does not copy VBA code or resources from the original add-in. The attribution line is in the installer footer, `NOTICE.md` and documentation (not on the ribbon/dialogs).

### 18.1. Read amount (`money_text.cpp`, `tools_ui.cpp`, `IDD_MONEY`)

- **Input:** auto-fills the currently selected text (at most 78 characters; longer selections are ignored) or the user types/pastes. The string is normalized: leading/trailing whitespace removed, currency symbols `đ`, `₫`, `VNĐ`, `VND`, `$` removed (case-insensitive, including `VNĐ`/`VND` after the number), a leading `-`/`−` is accepted as a negative number (reading starts with “âm”).
- **Parsing:** supports `.` or `,` as thousands separators (groups of 3 digits) and the other (`.` or `,`) as decimal separator; at most **2 decimal digits**. Integer part at most **18 digits**; beyond that or malformed → invalid.
- **Reading the integer part:** reads by thousands groups (tỷ/triệu/nghìn), within each group 3 digits per standard Vietnamese rules (mười/mươi, mốt, lăm, linh, tư/bốn…). Options:
  - **Read 4 as “tư”** (`fourAsTu`): units digit 4 after a tens digit ≥ 2 is read “tư” (24 → *hai mươi tư*) instead of “bốn”.
  - **“lẻ” instead of “linh”** (`leAsLe`): a non-zero units digit after an empty tens place in a hundreds group is read “lẻ” (105 → *một trăm lẻ năm*) instead of “linh”.
  - **“ngàn” instead of “nghìn”** (`nganAsNgan`): thousands group read “ngàn” (2000 → *hai ngàn*) instead of “nghìn”.
- **Decimal part:** read digit by digit (not by groups), trailing `0` digits dropped; the fractional part follows “phẩy” (e.g. `1,5` → *một phẩy năm*; `1,50` → *một phẩy năm*).
- **Unit:** amounts are read with “đồng” at the end; the first letter is always capitalized when displayed/inserted.
- **Preview & insert button:** the preview box updates immediately when the string or an option changes; an empty string shows a hint, an invalid string shows “(Not a valid amount yet)” (“(Chưa phải số tiền hợp lệ)”) and the insert button is disabled.
- **Insert:** keeps the selected text and inserts ` (<Reading>)` right after it (one `UndoRecord`); if there is no valid selection an error is reported. Clicking **Cancel**/Esc leaves the document unchanged.

### 18.2. Layout tools group (`word_tools.cpp`, `tools_ui.cpp`)

- Only affects the **main story** (MainTextStory); each action runs in one `UndoRecord` (when Word supports it) with screen updating off; results are reported in a message box (title “Gọt Chữ — Tools” / “Gọt Chữ — Tiện ích”).
- **Center tables:** counts every table in the document; asks for confirmation; sets `Rows.Alignment = wdAlignRowCenter` (1) and `AutoFitBehavior(wdAutoFitWindow)` for each table. No tables → message.
- **Center images:** counts every **inline** image (`InlineShapes`); asks for confirmation; centers the paragraph containing the image (`ParagraphFormat.Alignment = wdAlignParagraphCenter`) and if the image is wider than the content width (PageWidth − LeftMargin − RightMargin), scales it down to exactly that width (keeping aspect ratio; temporarily disables LockAspectRatio if needed, then re-enables it). Floating images/shapes are not processed.
- **Repeat table header row:** sets `Rows(1).HeadingFormat = True` for every table (minimum 1 row; single-row tables are still set).
- **Center cells / Top-align cells:** determines the table(s) intersecting the selection or containing the cursor; center cells sets `Cell.VerticalAlignment = wdCellAlignVerticalCenter` (1) and horizontally centers paragraphs in the cell; top-align cells sets `VerticalAlignment = wdCellAlignVerticalTop` (0). Cursor outside a table → guidance to place the cursor/selection inside a table.
- **Keep with next:** sets `ParagraphFormat.KeepWithNext = True` for selected paragraphs or the paragraph containing the cursor.
- **Highlight ellipses (...):** finds in the main story every paragraph containing `...` (three periods) or `…` (U+2026); asks to confirm the count; highlights (`HighlightColorIndex = wdYellow`, 7) exactly those ellipses, without changing text content and without highlighting single sentence-ending periods. None found → message.
- The attribution to the author of the idea appears only in the documentation and installer footer (not in menus/dialogs).

### 18.3. Limits

- **Read amount:** does not read numbers written in words/Roman numerals, does not handle other currencies (USD, EUR… are still read as “đồng”), does not read the decimal part by groups, does not modify the original number; selected text longer than 78 characters is not auto-filled.
- **Layout tools:** *Center tables* and *Repeat table header row* apply to every table in the document (no per-table selection); *Center images* does not handle floating images, drawings or shape groups; *Center cells*/*Top-align cells* only apply to the table containing the cursor/selection; *Highlight ellipses* recognizes ellipses (does not recognize `..` two periods or single periods), main story only, does not handle footnotes/endnotes/text boxes/headers-footers.

## 19. Info menu, bilingual docs & updates (3.2.0)

### 19.1. Info menu & About

- The **Info** group on the **Gọt Chữ** tab is one dynamic **Info** menu (`GetInfoMenu`): **Rules & limits**, **User guide**, language choice **Tiếng Việt / English** (✓ marks the active one), **Check for updates…**, **Report an issue…** and **About**.
- **About** shows the add-in version, Word version/build, add-in bitness (32/64-bit), Windows version, interface language, DLL path, CC BY-NC 4.0 license and project link, with **Copy info** and **Project page** buttons. No author-credit line appears in the dialog (credit stays in the installer footer and docs).
- **Language switch:** choosing Tiếng Việt/English from the Info menu (since 3.3.0 there is no language selector in Options) writes `HKCU\Software\BeSuaIT\Gotchu\Language` immediately and shows a message asking to save documents, close Word completely and reopen it. The language applies from the next Word start (ribbon, dialogs, messages, PDF docs).

### 19.2. Bilingual offline documents

- The DLL embeds four PDFs: `quy-tac.pdf`, `quy-tac-en.pdf`, `huong-dan-su-dung.pdf`, `huong-dan-su-dung-en.pdf` (RCDATA 120–123). When opened, the document is chosen by the **interface language** (`vi` → Vietnamese, `en` → English with English UI screenshots) and extracted to `%LOCALAPPDATA%\Gotchu\docs`.
- `scripts/build_pdf_docs.py` builds all four PDFs from `docs/QUY-TAC.md`, `docs/QUY-TAC.en.md`, `docs/HUONG-DAN-SU-DUNG.md`, `docs/HUONG-DAN-SU-DUNG.en.md`.

### 19.3. Update check in the installer

- On start the installer reads the latest release (`/releases/latest`, overridable with the `GOTCHU_UPDATE_FEED` environment variable) and compares **both** its own installer version and the installed add-in version (`InstalledVersion` registry / DLL file version).
- If a newer installer exists on GitHub: **Install**, **Uninstall** and **Open Word** are disabled; a block shows **"Installer x.y.z is available"** with the changelog (short bullets from the release `body`) and an **Update installer** button. Clicking it downloads the new installer to the same folder as the old one (SHA-256 verified when available), starts a helper that waits for the old installer to exit, **deletes the old installer** and launches the new one.
- Once the running installer is the latest, it checks the installed add-in: if it is older than the bundled version, a block shows **"Gọt Chữ x.y.z update is available for Word"** with the changelog and the main button becomes **Update add-in** (installs the bundled DLLs). The installer does not install the add-in update until the user clicks.

### 19.4. Update check inside Word (add-in)

- **Automatic** (`AutoUpdateCheck=1`, at most once per 24 hours, `LastUpdateCheck`): in `OnStartupComplete` the add-in calls `releases/latest`; when a newer version exists it **downloads the new installer** (SHA-256 verified from the `.sha256` asset), opens it with `LoadLibraryEx(LOAD_LIBRARY_AS_DATAFILE)` to **extract the embedded x64/x86 DLLs** (RCDATA 202/201), overwrites `Gotchu.AddIn.x64.dll`/`x86.dll` in `%LOCALAPPDATA%\Gotchu` (old files renamed `.old.<pid>`, cleaned on the next start), updates `InstalledVersion`, stores `PendingUpdateNotice`/`PendingUpdateNotes`, then shows a message with the changelog: save all documents, close Word completely and reopen. On the next start the add-in confirms **"updated successfully"** (when the running version matches `PendingUpdateNotice`) and clears the pending flag. Automatic failures are silent.
- **Manual** (`Info → Check for updates…`): dialog `IDD_UPDATE` checks in a background thread ("Checking…"), then reports "Version x.y.z is available (you are using a.b.c)" or "You are using the latest version" with a **What's new** box; **Update now** (enabled only when newer) downloads and installs like the automatic path and shows the restart message; the dialog also has a Releases link and the **Automatically check and update when Word starts** checkbox.
- Changelogs everywhere are summarised from the GitHub release `body` by `util::summarizeReleaseNotes`: only bullet lines are kept (headings, tables, code, images dropped; `**`, backticks, links stripped), up to 8 bullets, 150 characters each, ~900 characters total, rendered as "• " lines.
- Testing hooks: set registry value `HKCU\Software\BeSuaIT\Gotchu\UpdateFeed` (add-in) or environment variable `GOTCHU_UPDATE_FEED` (installer) to a JSON URL in GitHub Releases API format to exercise the update flow without a real release.

## 20. Manual tools in 3.3.0 — checks, layout, page, text & marks

The tools below **only run when the user clicks them** (they are not part of the automatic normalize flow), each is grouped into one undo step when Word supports it, and they do not change any automatic rule V01–V10/Decree 30/APA above.

### 20.1. Task-based ribbon & full mode

- The **Gọt Chữ** tab has four basic groups: **Normalize**, **Check**, **Layout & page**, **Tools** (plus the **Info** menu). Advanced groups **Tables & images**, **Text & marks**, **Character spacing**, **View** and the **Insert QR code** button appear only when **Show all tools** is ticked (checkbox in **Check**, callback `GetVisible`, stored in registry `FullTools`).
- The language selector was removed from the **Options** dialog (change it in **Info → Tiếng Việt / English**). The **Rules & limits** menu label now shows a literal `&` instead of an accelerator underline.

### 20.2. Check formatting & remove comments

- **Check formatting** only **reports issues as comments** (prefix `Gọt Chữ:`), **never edits content**: A4 page size and Decree 30 margins (top/bottom 1.9–2.6 cm, left 2.9–3.6 cm, right 1.4–2.1 cm); national title “CỘNG HÒA XÃ HỘI CHỦ NGHĨA VIỆT NAM” and motto “Độc lập - Tự do - Hạnh phúc” present; body paragraphs (not in a table, not Heading 1–9 style, not centred/right-aligned, at least 28 characters) use Times New Roman, 12.5–14.5 pt, 1.5 line spacing (or equivalent) and 1 cm first-line indent (±0.12 cm). One merged comment per paragraph (at most 70 comments per run); re-running removes previous Gọt Chữ comments first.
- **Remove check comments** deletes only comments starting with `Gọt Chữ:`; other people's comments stay.
- **Limits:** no spell checking and no complete Decree 30 structure check (number/symbol, subject, recipients, seal, signature), no Viettel/Party rule sets; it is a quick Decree 30 review helper.

### 20.3. Layout, page setup, page numbers, divider lines

- **Page setup:** sets A4 and margins 2/2/3/1.6 cm (header/footer distance 1 cm) for every section, keeping each section's existing portrait/landscape orientation.
- **Clean up layout → National title – motto – issuing agency:** matches accent-insensitively (national title, “Độc lập/Tự do/Hạnh phúc”, `Số:`, date line with ngày/tháng/năm; agency = up to 2 paragraphs before `Số:`), then converts the block into a borderless two-column table (left: agency + number; right: title, motto, date; Times New Roman 13, centred; agency/national title/motto bold). Only runs when the four required lines exist; blocks over 12 paragraphs or 6000 characters are reported as not recognized. **Kính gửi** is not converted.
- **Clean up layout → Recipients – signer:** detects `Nơi nhận:` with bullet lines (`-`, `+`, `•`, `*`, en/em dash) and the adjacent signature block before or after it (with `TM.`/`KT.`/`T/M`/“thay mặt” or all-caps lines; up to 8 lines, no long body line); converts them into a two-column table (left: recipients; right: signature centred). Without signature markers it reports “not recognized” and edits nothing.
- **Fix line breaks and spaces:** main story only (table paragraphs skipped); splits manual line breaks `U+000B` into paragraphs, trims leading/trailing spaces/tabs/NBSP, sets “Page break before” on paragraphs starting with “Phụ lục” (except at the top); asks for confirmation first.
- **Divider lines:** uses a **bottom paragraph border** (not a floating shape) on the motto paragraph, the paragraph before `Số:` (agency), the subject line (“Về việc…”, “v/v” or the line after an all-caps document type title) and the first “Phụ lục” paragraph; idempotent.
- **Insert page numbers:** removes existing PAGE fields from all header/footer types of every section, then inserts a PAGE field in the **primary footer** (centred, Times New Roman 13). Section 1 and sections starting with “Phụ lục”/“Phu luc” enable “Different first page” (hidden on first page); appendix sections restart numbering at 1. Other footer content is not deleted.
- **Insert landscape/portrait page:** reads the current orientation + 4 margins, inserts two Next Page section breaks, changes the middle section orientation, restores the original 4 margins on both the middle and following section (Word swaps margins on orientation change), moves the cursor to the start of the middle section. If the cursor is already on a page with that orientation it does nothing and says so.
- **Remove blank page:** only applies when the last paragraph is empty, outside a table, preceded by a table, on the last page, and the preceding content is on an earlier page; tries 1 pt font, Exactly 1 pt line spacing, zero before/after spacing; if the page count drops by exactly 1 it keeps the change, otherwise it restores the old values and reports failure.

### 20.4. Text & marks, character spacing, view, QR

- **Font size 13/14/15:** sets the size of every non-empty paragraph except Heading 1–9 styles (tables included) and updates the Normal style; the font family is unchanged.
- **Tone marks:** uses the core `normalizeTonePlacement` (only oa/oe/uy syllables with a tone mark; respects q- words); always skips paragraphs containing the national title “CỘNG HÒA XÃ HỘI CHỦ NGHĨA VIỆT NAM”. Applies to the main story (not tables), diffing characters to keep other formatting.
- **i/y:** fixed list of 20 pairs (hi/hy, hí/hý, hỉ/hỷ, kí/ký, kì/kỳ, kỉ/kỷ, kĩ/kỹ, kị/kỵ, lí/lý, lì/lỳ, lỉ/lỷ, lĩ/lỹ, lị/lỵ, li/ly, mĩ/mỹ, tỉ/tỷ, tí/tý, tì/tỳ, tị/tỵ, sĩ/sỹ), case-insensitive, capitalisation preserved; words outside the list are untouched (“quý”, “thủy” are tone-placement cases, not i/y).
- **Decimal comma:** `1,234` / `1,234,567.89` / `0.5` (1–2 decimal digits) become `1.234` / `1.234.567,89` / `0,5`; numbers with two or more dots (dates, versions) are skipped, `1.234` stays (Vietnamese grouping), `1,234` without proper 3-digit groups stays.
- **To Unicode:** only paragraphs whose font name contains `VnTime`, `VnArial`, `VnHelv`, `VnCentury`, `VnTahoma`, `VnVerdana`, `VnCourier`, starts with `.Vn`, or contains `VNI`; TCVN3/VNI-Windows tables come from VietUnicode/vietnameseConverter (`legacy_tables.inc`); TCVN3 fonts ending with `H` map to capitals; the paragraph font becomes Times New Roman. VPS/VIQR/VISCII are not handled; no guessing when the font name is not a legacy one.
- **Character spacing:** condense/expand require a selection (otherwise asks you to select text); the per-click step comes from `CharSpacingStepCondense` / `CharSpacingStepExpand` (default 0.1 pt; 0.05–2.0 pt allowed, see 20.5), clamped to [–1.5; 3] pt; mixed `wdUndefined` is treated as 0 pt; results are rounded to 2 decimals.
- **Fit paragraphs:** for each selected non-empty paragraph, if the last line has only 1–2 words (checked over the last 80 characters using vertical positions), condense character spacing 0.1 pt at a time down to –1.5 pt until the line count decreases; restore the original spacing if it cannot fit. Paragraphs with mixed character spacing are skipped.
- **Clean Excel paste:** only the table containing the cursor/selection; replaces NBSP/tab/soft line breaks with spaces, drops U+200B/U+200C/U+200D/U+FEFF/U+2060/U+00AD, collapses repeated spaces and trims cell text.
- **View:** toggles `ShowTextBoundaries`, `ShowCropMarks`, `ShowAll` on the active window (same as Word Options); never edits the document.
- **Insert QR code:** uses `qrcodegen` (Nayuki, MIT) to create a medium-ECC QR from UTF-8 content (≤ 800 bytes), renders a PNG with a 4-module white margin and inserts a 3.5 × 3.5 cm inline image at the cursor (selection collapsed to its end first); the temporary PNG is deleted afterwards. Logos / embedded images inside the QR are not supported.

### 20.5. Spacing options & QR dialog (3.4.0)

- **Spacing options…** (**Character spacing** group, full mode): `showSpacingOptionsDialog` (`IDD_SPACING_OPTS`, dynamic Fluent dialog like Read amount) accepts separate **condense** and **expand** steps. Valid values are 0.05–2.0 pt (comma or dot decimal separator accepted), rounded to 2 decimals; invalid/out-of-range input shows a message and keeps the dialog open. Stored compactly (trailing zeros removed, e.g. `0.2`, `0.3`) in `HKCU\Software\BeSuaIT\Gotchu\CharSpacingStepCondense` and `CharSpacingStepExpand`; missing or corrupt values fall back to 0.1 pt (`getCharSpacingStep`). Each ◀/▶ click adds/subtracts this step in `adjustSelectionSpacing`, then clamps to [–1.5; 3] and rounds to 2 decimals; **Fit paragraphs** still scans in 0.1 pt steps independently.
- The **Insert QR code** dialog is now a dynamic Fluent dialog (`IDD_QR` empty, `ToolsGfx`, dark green header + logo + title/subtitle, cream footer, buttons `IDC_QR_BTN_INSERT` 7110 / `IDC_QR_BTN_CANCEL` 7111, input `IDC_QR_TEXT` 7104), matching Read amount/About/Check for updates; behaviour is unchanged (pre-fill from selection up to 600 characters, 800-byte UTF-8 limit, 3.5 cm QR image).

