<div align="center">

<img src="assets/icon-128.png" width="104" alt="Gọt Chữ" />

# Gọt Chữ · gotchu

**Clean up Vietnamese spelling, punctuation and document layout — right on the Microsoft Word ribbon.**

[![License: CC BY-NC 4.0](https://img.shields.io/badge/License-CC%20BY--NC%204.0-lightgrey.svg)](LICENSE)
[![Download latest](https://img.shields.io/badge/Download-Latest%20release-2ea44f?logo=github)](https://github.com/BeSuaIT/gotchu/releases/latest)
![Microsoft Word 2007–365](https://img.shields.io/badge/Microsoft%20Word-2007%E2%80%93365%20%C2%B7%2032%2F64--bit-2B579A?logo=microsoftword&logoColor=white)
![Windows 7+](https://img.shields.io/badge/Windows-7%20or%20later-0078D4?logo=windows&logoColor=white)
![No .NET required](https://img.shields.io/badge/No%20.NET%20%2F%20VC%2B%2B%20Runtime-required-512BD4)
![Local processing](https://img.shields.io/badge/Data-Stays%20on%20your%20PC-1E5B45)

[Tiếng Việt](README.md) · English

[**Download & install**](#installation) · [How to use](#how-to-use) · [User guide (Vietnamese)](docs/HUONG-DAN-SU-DUNG.md) · [Rules & limits](docs/QUY-TAC.md) · [Install & troubleshooting](docs/CAI-DAT.md) · [Report an issue](https://github.com/BeSuaIT/gotchu/issues)

</div>

---

## What does Gọt Chữ do?

You have finished writing a document, but it still mixes long dashes `–`, straight quotes `"..."`, ampersands `&` in the middle of Vietnamese sentences, extra commas before “và”, or the layout is not quite standard. Gọt Chữ fixes all of that **in a few clicks**, right inside Microsoft Word:

- **Fixes characters & punctuation** — long dashes become `-`, straight quotes become curly `“…”`, `&` becomes “và”, commas before “và” are removed, nested quotes use single curly `‘…’`.
- **Three built-in standards** — General rules, Administrative documents under Decree 30/2020/NĐ-CP, and Academic APA 7. Gọt Chữ detects the right standard automatically, or you can pick one yourself.
- **Changes only what needs changing** — bold, italic, fonts, colours and your content are preserved.
- **Visual preview before applying** — click **Preview** to see edits coloured right in the text (red strikethrough = removed, bold green = added), open the **Change details** tab for a paragraph-by-paragraph Before → After list with rule labels (plus expected formatting), and **Copy report** when you want to keep it.
- **Track changes when you need it** — turn on **Track changes** to record every edit (text and formatting) as Word revisions; accept or reject them as usual, and Word's Track Changes state is restored afterwards.
- **Protected terms & skipped regions** — add words/phrases that must stay unchanged (proper names, brands, special titles…) to the **Protected terms** list; mark paragraphs to skip completely (no text or layout changes) with a yellow highlight or the `gotchu_skip` bookmark.
- **Default settings & presets** — save your preferred standard, scope, character/layout toggles and skip options as the default for **Quick normalize**; create multiple presets (“Office documents”, “APA paper”…) and switch quickly from the **Apply preset** menu on the ribbon.
- **Optional rules V06–V10 (off by default)** — when you need them, turn them on in the **Extra rules** tab: **V06** removes extra spaces (before punctuation, inside brackets, repeated spaces, at paragraph end), **V07** `...` → `…`, **V08** unifies bullet markers `•`, `▪`, `+` → `-`, **V09** picks old-style (`hoà, thuỷ, khoẻ`) or new-style (`hòa, thủy, khỏe`) tone-mark placement, **V10** zero-pads Decree 30 dates (`ngày 5 tháng 1 năm 2026` → `ngày 05 tháng 01 năm 2026`).
- **Wider character-fix coverage** — fixes characters/punctuation inside **footnotes, endnotes** and **text boxes/shapes** (including shapes in a group) too; the **Fix text in existing headers/footers** option (off by default) fixes text only inside headers/footers that already have content without changing layout. Everything is still undone by one `Ctrl+Z`.
- **Batch normalize a whole folder** — the **Batch normalize…** button on the *Gọt Chữ* tab lets you pick many `.docx` files or a folder (optionally including subfolders), choose a standard/rules, then normalize and save copies next to the originals (`-gotchu` suffix) or overwrite with confirmation; get a per-file report of success / unchanged / errors.
- **Custom layout for your school or agency** — beyond Decree 30 and APA 7, define your own **paper size** (A4/A5/Letter/Legal or custom cm, including landscape), **margins**, **font & size**, **line spacing**, **first-line indent** (including hanging indent), **alignment**, **paragraph spacing**, **page-number position** (header/footer left/centre/right or none) and **hide the page number on the first page** in the **Custom layout** tab; save as many presets as you like (“University X”, “Agency Y”…) for **Quick normalize**, **Apply preset** and **Batch normalize**. Already-centred paragraphs stay centred; table/skipped paragraphs are left unformatted.
- **APA 7 assistant** — three helpers for an APA 7 paper right in Word: **build a title page** from a template (title, author, affiliation, course, instructor, date); **suggest heading lines** so you can pick a level and assign **Heading 1–5** per APA (Times New Roman 12, black, double-spaced; level 1 centred bold, level 2 flush left bold, level 3 flush left bold italic, levels 4/5 indented 1.27 cm and ending with a period); and **check the reference list** (ABC order ignoring Vietnamese diacritics, match in-text citations ↔ reference list to warn about missing entries, year mismatches and uncited entries — **report only, never edits content**, with a Copy report button).
- **One “Gọt Chữ” tab only (3.0.0)** — removed the three Home-tab buttons and gathered everything on one ribbon tab; switch **Vietnamese/English** in Options (applies after reopening Word); **export/import settings & presets** as a `.gotchu` file; **remember the standard per document** via a document variable so later Quick normalize runs do not mis-detect; optional **Add page number (keep existing content)** for headers/footers that already have content.
- **Offline docs, update check & issue report inside the add-in (3.0.0)** — **Rules & limits** and **User guide** are **PDFs embedded in the add-in** (no network, not directly editable like Word); **Check for updates…** offers automatic checks on Word startup (at most once every 24 hours) and opening the Releases page manually; **Report an issue…** collects email, issue title, details and an image, opens the GitHub new-issue page prefilled (the image is copied to the clipboard for `Ctrl+V`); the installer supports **`/silent /lang=vi`** and **`/uninstall /silent`** for lab deployment.
- **New “Tools” group (3.1.0)** — **Read amount**: select an amount and click *Read amount* to preview it in Vietnamese words (options: read 4 as “tư”, “lẻ” instead of “linh”, “ngàn” instead of “nghìn”) and insert the reading in parentheses right after the original number; **Layout tools**: a menu of quick actions — center tables, center inline images (fit to page width), repeat table header rows, center cell contents, top-align cells, keep with next, highlight unfilled placeholders (`...`/`…`) in yellow.
- **Office-style ribbon & UI (3.1.0)** — every button on the **Gọt Chữ** tab uses **Word's own icons** (`imageMso`) instead of a repeated PNG icon, blending into Office; dialogs and installer are refreshed in a Fluent style (neutral surface, white cards, green accent, Segoe UI titles) and the installer adds an **Open Word** button right after installation.
- **One `Ctrl+Z` to undo** — each run is grouped into a single undo step (Word 2010 and later; Word 2007 does not have Word's UndoRecord feature).
- **Lightweight, nothing else to install** — native C++, no .NET Framework or Visual C++ Runtime; runs on Word 2007–365 (both 32-bit and 64-bit) and Windows 7 or later.
- **Private by design** — all document processing runs on your PC; the add-in never sends document content anywhere. When automatic update checks are on, it only reads the latest release metadata from `api.github.com` (at most once every 24 hours). The report dialog only opens a prefilled GitHub page; data is sent only when you click **Submit new issue** on GitHub.

| Standard | Best for | What Gọt Chữ does |
| --- | --- | --- |
| **General rules** | Letters, notes, internal reports, web content… | Fixes dashes, double/single quotes, `&` and commas before “và” (rules V01–V05). Does not touch page size, margins or fonts. |
| **Administrative (Decree 30)** | Official letters, proposals, decisions, notices, minutes… | Fixes characters & punctuation and applies Decree 30 layout: A4, margins, Times New Roman 14, 1.5 line spacing, first-line indent, formatting for national header / motto / number & symbol / date / document type & summary / recipients / signature authority, centred page number hidden on the first page. |
| **Academic (APA 7)** | Essays, research reports, theses, papers… | Curly quotes, en dash `–` for number/page ranges, keeps `&`; A4, 2.54 cm margins, Times New Roman 12, double spacing, 1.27 cm first-line indent, hanging indent for references, page number at the top right. |

Full rules and what Gọt Chữ **deliberately does not** do: [docs/QUY-TAC.md](docs/QUY-TAC.md) (Vietnamese).

## Screenshots

| **Gọt Chữ** tab on the Word ribbon | **Options & Preview** — coloured preview |
| :---: | :---: |
| <img src="docs/screenshots/ribbon-tab.png" width="520" alt="Gọt Chữ tab on the Word ribbon"> | <img src="docs/screenshots/options-preview.png" width="300" alt="Options & Preview dialog with the coloured change preview"> |

| **Change details** — Before → After by paragraph & rule | **Protected terms** tab |
| :---: | :---: |
| <img src="docs/screenshots/options-details.png" width="420" alt="Change details tab listing each change as Before → After by paragraph with rule labels"> | <img src="docs/screenshots/options-protected.png" width="420" alt="Protected terms tab in Options & Preview"> |

| Extra rules V06–V10 (off by default) | Change details with optional rules enabled |
| :---: | :---: |
| <img src="docs/screenshots/options-rules.png" width="420" alt="Extra rules tab with V06 extra spaces, V07 ellipsis, V08 bullet markers, V09 tone mark placement, V10 Decree 30 dates"> | <img src="docs/screenshots/options-details-rules.png" width="420" alt="Change details showing V06–V10 labels on each Before → After line"> |

| Preview including footnotes/endnotes/text boxes/headers-footers | Change details by extra area |
| :---: | :---: |
| <img src="docs/screenshots/options-extras-preview.png" width="420" alt="Coloured preview covering footnote, endnote, text box and header/footer content"> | <img src="docs/screenshots/options-extras.png" width="420" alt="Change details with Footnote, Endnote, Text box/shape, Header and Footer headings"> |

| **Batch normalize** — pick files/folders & per-file report | **Batch normalize** — English UI |
| :---: | :---: |
| <img src="docs/screenshots/batch.png" width="420" alt="Batch normalize dialog with the .docx file list, standard, extra rules, save mode and per-file report"> | <img src="docs/screenshots/batch-en.png" width="420" alt="Batch normalize dialog with file list, standard, extra rules, save mode and per-file report in English"> |

| **Custom layout** — paper, margins, font, line spacing, page numbers | Preview & summary with a custom layout |
| :---: | :---: |
| <img src="docs/screenshots/options-custom.png" width="420" alt="Custom layout tab in Options &amp; Preview with paper size, margins, font, font size, line spacing, first-line indent, alignment, paragraph spacing, page-number position and hide-on-first-page"> | <img src="docs/screenshots/options-custom-preview.png" width="420" alt="Preview with a custom layout: summary lists paper size, margins, font, line spacing, indent, alignment, page numbers and expected formatting"> |

| **APA 7 assistant** — title page from a template | Suggested heading lines & Heading 1–5 assignment |
| :---: | :---: |
| <img src="docs/screenshots/apa-titlepage.png" width="360" alt="APA 7 assistant Title page tab with title, author, affiliation, course, instructor and date fields"> | <img src="docs/screenshots/apa-headings.png" width="360" alt="Assign Heading 1–5 tab with suggested heading lines and level selector"> |

| **APA 7 assistant** — reference list check (report only) |
| :---: |
| <img src="docs/screenshots/apa-references.png" width="520" alt="Reference list tab with the report showing ABC order, missing/year-mismatch/uncited warnings and report-only notes"> |

| Result — Administrative (Decree 30) | Result — General rules | Result — APA 7 (English UI) |
| :---: | :---: | :---: |
| <img src="docs/screenshots/result-admin.png" width="260" alt="Result dialog — Administrative (Decree 30)"> | <img src="docs/screenshots/result-general.png" width="260" alt="Result dialog — General rules"> | <img src="docs/screenshots/result-apa-en.png" width="260" alt="Result dialog — APA 7"> |

| Track changes — revisions in Word | Result with tracked revisions |
| :---: | :---: |
| <img src="docs/screenshots/word-track.png" width="520" alt="Word showing Gọt Chữ changes as revisions on the Review tab"> | <img src="docs/screenshots/result-track.png" width="260" alt="Result dialog showing the number of recorded revisions"> |

| Skipped regions & protected terms in Word | Result reporting skipped paragraphs |
| :---: | :---: |
| <img src="docs/screenshots/word-skip.png" width="520" alt="Yellow-highlighted paragraph kept unchanged while other paragraphs are normalized"> | <img src="docs/screenshots/result-skip.png" width="260" alt="Result dialog showing the number of skipped paragraphs"> |

| Quick preset switch on the ribbon | Presets & default settings in Options |
| :---: | :---: |
| <img src="docs/screenshots/preset-menu.png" width="520" alt="Apply preset menu on the Gọt Chữ tab"> | <img src="docs/screenshots/options-presets.png" width="360" alt="Preset bar, coloured preview tab and protected terms in Options & Preview"> |

| **3.1.0** — Options & Preview (new Fluent look) | **Check for updates** — automatic & manual |
| :---: | :---: |
| <img src="docs/screenshots/options.png" width="520" alt="Options &amp; Preview 3.1.0 with language selector, Export/Import settings buttons and Add page number (keep existing content) option"> | <img src="docs/screenshots/update-check.png" width="360" alt="Check for updates dialog with automatic check on Word startup and Open Releases page button"> |

| **3.1.0** — Read amount (Vietnamese UI) | **3.1.0** — Read amount (English UI) |
| :---: | :---: |
| <img src="docs/screenshots/money-reader.png" width="420" alt="Đọc số tiền dialog with amount field, reading preview, tu/le/ngan options and credit line"> | <img src="docs/screenshots/money-reader-en.png" width="420" alt="Read amount dialog with amount field, reading preview, tu/le/ngan options and credit line"> |

| **3.0.0** — Report an issue to GitHub (email, issue title, details, image) |
| :---: |
| <img src="docs/screenshots/report-form.png" width="420" alt="Report an issue dialog with email, issue title, details and image attachment fields"> |

| Installer 3.1.0 (Vietnamese) — with **Mở Word** | Installer 3.1.0 (English) — with **Open Word** |
| :---: | :---: |
| <img src="docs/screenshots/setup-vi.png" width="360" alt="Gọt Chữ 3.1.0 installer — Vietnamese, with Open Word button"> | <img src="docs/screenshots/setup-en.png" width="360" alt="Gọt Chữ 3.1.0 installer — English, with Open Word button"> |

## Installation

**Requirements:**
- **Windows 7 SP1 or later** (32-bit or 64-bit; Windows 10/11 recommended).
- **Desktop Microsoft Word 2007, 2010, 2013, 2016, 2019, 2021 or Microsoft 365** — both 32-bit and 64-bit editions.
- **No .NET Framework, no Visual C++ Runtime, no Administrator rights needed.** Both the installer and the add-in are native.
- Word on the web and Word for Mac are not supported.

1. Open the [**Releases**](https://github.com/BeSuaIT/gotchu/releases/latest) page and download **`Gotchu-Setup-3.1.0.exe`** (plus the `.sha256` file if you want to verify it).
2. Run `Gotchu-Setup-3.1.0.exe`. If Windows SmartScreen warns you (the installer is not code-signed), choose **More info → Run anyway**.
3. In the top-right corner of the installer, choose **Tiếng Việt** or **English** — this language is used for both the installer and the Gọt Chữ interface in Word (you can change it later in Options).
4. Click **Install**. The installer detects 32-bit or 64-bit Word and installs the matching add-in (in fact both editions are installed so any Office edition works). When installation finishes, click **Open Word** right on the installer (or open Word yourself afterwards). Every tool is on a **single “Gọt Chữ” ribbon tab** (the old Home-tab group has been removed in 3.0.0).

**Silent install / lab deployment** (still HKCU only, no Administrator; no UI, no automatic update check):

```powershell
Start-Process .\Gotchu-Setup-3.1.0.exe -ArgumentList '/silent','/lang=vi' -Wait -PassThru   # or /lang=en
Start-Process .\Gotchu-Setup-3.1.0.exe -ArgumentList '/uninstall','/silent' -Wait -PassThru
```

Exit codes: `0` success, `1` install/uninstall error, `2` Microsoft Word is running, `3` invalid arguments.

> The same installer works for **both old and new Windows/Word** — there is no separate build for Windows 7/Word 2007 versus Windows 11/Word 365.
>
> No release yet? You can [build and package it yourself](docs/CAI-DAT.md) (requires only Visual Studio Build Tools, not Microsoft Office).

## How to use

After installation, every Gọt Chữ tool lives on a **single “Gọt Chữ” ribbon tab** (3.0.0 removed the Home-tab group; see the screenshot above):

| Button | What it does |
| --- | --- |
| **Quick normalize** | Detects the right standard, then fixes characters, punctuation and layout (for Administrative or APA 7). |
| **Selection only** | Toggle. On: only paragraphs touched by your selection are processed. Off: the whole document. |
| **Track changes** | Toggle (on the **Gọt Chữ** tab only; also available in **Options & Preview**; remembered, off by default). On: every Gọt Chữ change (text and formatting) is recorded as Word revisions to accept/reject on the Review tab; Word's Track Changes state is restored afterwards. |
| **Options & Preview…** | Choose standard, scope, rules, Track changes, **Protected terms**, **Extra rules (V06–V10)**, **Custom layout** (paper, margins, font, size, line spacing, indent, alignment, page numbers…), the **Fix text in existing headers/footers** option, **Add page number (keep existing content)** and skip options; choose the **interface language** (applies after reopening Word); **Export…/Import…** settings & presets as a `.gotchu` file; click **Preview** to see changes coloured in the text (including footnotes/endnotes/text boxes/headers/footers), open **Change details** for a Before → After list by paragraph & rule, then **Apply** or **Copy report**. |
| **Batch normalize…** | Opens the **Batch normalize** dialog for many `.docx` files or a folder: choose the standard, character/layout/header-footer toggles and V06–V10 rules, pick copy mode (`-gotchu` suffix) or overwrite with confirmation, then review the per-file report. |
| **General rules** | Immediately applies the General rules (characters & punctuation). |
| **Administrative (Decree 30)** | Immediately applies Decree 30 administrative layout. |
| **APA 7** | Immediately applies APA 7 academic layout. |
| **APA 7 assistant…** | Opens the **APA 7 assistant** with 3 tabs: build a **title page** from a template; **suggest heading lines** and assign **Heading 1–5**; **check the reference list** (ABC order + in-text citations ↔ reference list, report only, Copy report). |
| **Apply preset** | Quick-switch menu: *Apply default settings*, your saved presets (“Office documents”, “APA paper”…) and *Manage presets…*. Pick a preset to normalize right away with that preset’s standard, scope, character/layout toggles and skip options. |
| **Rules & limits** | Opens `quy-tac.pdf` — **PDF embedded in the add-in**, no network required, not directly editable like a Word file. |
| **User guide** | Opens `huong-dan-su-dung.pdf` — the full guide for every feature (embedded PDF, offline; Vietnamese). |
| **Check for updates…** | Two items: toggle **automatic update check on Word startup** (at most once every 24 hours, only notifies when a newer release exists) and **Open Releases page** for a manual check. |
| **Report an issue…** | Opens a form for email (optional), issue title, details and an image attachment, then opens the GitHub new-issue page prefilled with your content (plus app version, Word version, UI language). The image is copied to the clipboard for pasting with `Ctrl+V`; nothing is sent until you click **Submit new issue** on GitHub. |
| **Read amount** (3.1.0) | Opens the **Read amount** dialog: pre-fills the selected number, previews the reading in Vietnamese words, offers read 4 as “tư” / “lẻ” instead of “linh” / “ngàn” instead of “nghìn”, then **Insert after selection** (original number + reading in parentheses). |
| **Layout tools** (3.1.0) | 7-action menu: **Center tables** (with AutoFit to window), **Center images** (inline images, fit to page width), **Repeat table header rows**, **Center cell contents**, **Top-align cells**, **Keep with next**, **Highlight placeholders (...)** — each asks for confirmation when needed and reports the result; the last line credits the tool ideas' author. |

After each run, a **Result** dialog summarises the standard used, the number of changes, the layout blocks formatted, skipped paragraphs and any notes. When **Track changes** is on (or Word's own Track Changes is on), the dialog also states how many revisions were recorded — review them with **Accept/Reject** on the **Review** tab before running Gọt Chữ again. Not happy with the result? Press **`Ctrl+Z`** once to restore everything (Word 2010 and later; this also works when changes were recorded as revisions). For important documents, save a copy before running Gọt Chữ.

**Protected terms & skipped regions:** in **Options & Preview**, open the **Protected terms** tab and enter words/phrases that must stay unchanged (one per line, case-insensitive; lines starting with `#` are comments) — Gọt Chữ will not change characters or punctuation inside them (for example `ACME & CO`, `eBay & PayPal`, `Works Cited`). Paragraphs with **yellow highlight** (the whole paragraph or any part of it) or inside the **`gotchu_skip`** bookmark are **skipped completely** — no text or layout changes; the Result dialog reports how many paragraphs were skipped. Each skip option can be turned off in **Options & Preview**. Protected terms are stored in `%LOCALAPPDATA%\Gotchu\protected-terms.txt`.

**Default settings & presets:** **Quick normalize** uses the *current settings*, initialised from the **saved default** (preferred standard, scope, character/layout toggles and both skip options). In **Options & Preview**, the **PRESET** bar at the top loads **Default** or a stored preset into the dialog; changing any field switches it to **— Custom —**. **Save as preset…** names and stores the current settings (two sample presets are provided: **Office documents**, **APA paper**; presets can be overwritten or deleted); **Save as default** makes the current settings the default for the next time Word starts; **Restore defaults** resets the default to factory values (saved presets are kept). **Apply** only applies the current choices for this run and makes them the current session settings — it does not change the saved default. On the **Gọt Chữ** tab, the **Apply preset** menu runs the saved default or any preset right away (including its selection/document scope). Settings are stored in `%LOCALAPPDATA%\Gotchu\presets.txt`; presets also store the **Custom layout** (paper size, margins, font, line spacing, page numbers…). See [QUY-TAC.md](docs/QUY-TAC.md) sections 10 and 15 (Vietnamese) for details.

**Coloured preview, Change details & Copy report:** open **Options & Preview** and click **Preview**. The **Preview** tab shows edits right in the text — removed text is **red with strikethrough**, added text is **bold green**, unchanged text keeps its colour (up to the first 30,000 characters, with a truncation note). The **Change details** tab lists each change as **Before → After** by paragraph with a rule label (V01–V05, APA or Other) and — whenever formatting is applied — an **Expected formatting** list per paragraph (up to 500 changes + 500 formatting lines). **Copy report** copies the summary, details and the **text after normalization** (without the struck-out old text) to the clipboard, ready to paste into an email or note. The preview is read-only — it never edits the document; changing any setting clears the old preview, so click **Preview** again before **Apply** or copying. See [QUY-TAC.md](docs/QUY-TAC.md) section 11 (Vietnamese) for details.

**Optional rules V06–V10 (off by default):** open the **Extra rules** tab in **Options & Preview** to enable each rule separately — **V06** removes extra spaces before punctuation, inside brackets, repeated spaces and at paragraph end, **V07** `...` → `…`, **V08** unifies bullet markers `•`, `▪`, `+` → `-`, **V09** tone-mark placement (*keep* / old style `hoà, thuỷ, khoẻ` / new style `hòa, thủy, khỏe`), **V10** Decree 30 dates (`ngày 5 tháng 1 năm 2026` → `ngày 05 tháng 01 năm 2026`). These rules are separate because they can change style/characters beyond V01–V05: enable them only when you really want them; they are stored in your presets/defaults and still respect Protected terms and skipped paragraphs. See [QUY-TAC.md](docs/QUY-TAC.md) section 12 (Vietnamese) for details.

**Extra areas (footnotes, endnotes, text boxes, headers/footers):** when **Fixes characters & punctuation** is on, Gọt Chữ also fixes characters/punctuation inside **footnotes**, **endnotes** and **text boxes/shapes** (including text boxes in a group) — characters only, no layout formatting. For headers/footers that already have content, turn on **Fix text in existing headers/footers** (off by default; stored with presets/defaults) to fix text only while keeping font/size/alignment/layout unchanged. With **Selection only**, only the selected paragraphs in the main body are processed. See [QUY-TAC.md](docs/QUY-TAC.md) section 13 (Vietnamese) for details.

**Custom layout:** open **Options & Preview → Custom layout** tab and pick the **Custom layout (custom format)** standard or edit any field (Gọt Chữ switches to the custom standard automatically). Set the **paper size** (A4 / A5 / Letter / Legal / custom Width × Height — Width > Height for landscape), **margins**, **header/footer distance**, **font** (pick or type), **font size**, **line spacing** (1.0 / 1.5 / 2.0 or other values such as 1.15 / 1.25), **first-line indent** (negative = hanging), **alignment**, **space before/after paragraphs**, **page-number position** (no numbers / header or footer — left, centre, right) and **hide the page number on the first page**. Invalid values (text in a numeric field, margins wider than the page, empty font…) are rejected with a clear message. Click **Save as preset…** to store several custom presets (e.g. “University X”, “Agency Y”); pick one from the **PRESET** bar or the **Apply preset** menu to run immediately, or **Save as default** so **Quick normalize** uses it. Custom layout uses the **General rules** character rules (V01–V05 + enabled V06–V10), keeps already-centred paragraphs centred with no first-line indent, leaves table/skipped paragraphs unformatted, and only adds page numbers when the chosen header/footer area is empty in a single-section document. See [QUY-TAC.md](docs/QUY-TAC.md) section 15 (Vietnamese) for details.

**APA 7 assistant:** click **APA 7 assistant…** on the **Gọt Chữ** tab to open a 3-tab dialog:
- **Title page:** enter the title (required), author (required), affiliation/department/institution, course code & name, instructor and date (pre-filled with today's date), then click **Create title page** — Gọt Chữ inserts an APA 7 student title page at the top of the document (Times New Roman 12, centred, double-spaced, bold title, 3 blank lines above), puts a page break before the existing content, sets A4 / 2.54 cm margins and adds the page number at the top right when the header is empty — all undone by one `Ctrl+Z`.
- **Assign Heading 1–5:** a list of suggested heading lines (bold/italic/centred, uppercase, numbered `1.`, `1.1`… or keywords such as “Phương pháp nghiên cứu”). Select a line, choose **Skip / Level 1–5** (updates immediately), then click **Apply Heading 1–5** to apply Word's built-in Heading 1–5 style with APA formatting (Times New Roman 12, black, double-spaced; level 1 centred bold; level 2 flush left bold; level 3 flush left bold italic; levels 4/5 indented 1.27 cm and ending with a period, added if missing).
- **Reference list:** click **Check references & citations** for a **read-only** report — it never edits the document. The report covers ABC order (Vietnamese diacritics ignored, case-insensitive; when out of order the suggested order is printed), in-text citations in `(Author, year)` / `Author (year)` / `et al.` / `&`/`và`/`and` forms matched against the list (missing from the reference list, year mismatch, or entries in the list not cited in the body), plus notes on the heuristic limits. **Copy report** copies it to the clipboard. See [QUY-TAC.md](docs/QUY-TAC.md) section 16 (Vietnamese) for details.

**Batch normalize (.docx):** click **Batch normalize…** on the **Gọt Chữ** tab to pick many `.docx` files (**Add files…**) or a folder (**Add folder…**; tick **Include subfolders when adding a folder** to include nested folders). Choose the standard (Auto-detect / General rules / Administrative Decree 30 / APA 7), the character, layout, header/footer and V06–V10 options just like in Options, then choose **Save a copy next to the original (-gotchu suffix)** (writes `<name>-gotchu.docx` in the same folder) or **Overwrite the original file (with confirmation)**. Each file is opened in Word, normalized, saved and closed one after another; your own open document is left untouched. The report lists every file: ✓ changed (with replacement count and “layout applied” when relevant), • no changes (skipped — no copy, no overwrite), ✗ error (with reason: file open in Word, read-only file in overwrite mode, not a valid `.docx` or password-protected, file locked by another program…). Only `.docx` files are accepted (`~$…`, `.doc`, `.docm`, `.pdf` are ignored); overwritten files are saved clean without revisions even if the original had Track Changes on. In overwrite mode, keep a backup first — overwriting cannot be undone with `Ctrl+Z`. See [QUY-TAC.md](docs/QUY-TAC.md) section 14 (Vietnamese) for details.

**3.0.0 — Language, per-document standard memory, export/import & extra page number:**

- **Switch Vietnamese/English in Options:** choose it at the bottom of the left column; the choice is written immediately to the registry value `Language` and **applies after closing Word completely and reopening it**. Previously the language could only be chosen during setup or followed Windows.
- **Remember the standard per document:** after every successful run, the applied standard is stored in the document variable **`GotchuStandard`** (`general`/`admin`/`apa`/`custom`) inside that `.docx`. The next **Quick normalize** reuses that remembered standard instead of re-detecting; Options also shows it for the document. To re-detect, choose **Auto-detect (recommended)** and click **Apply**.
- **Export/Import settings & presets:** **Export…** saves the default settings + all presets to a `.gotchu` file (UTF-8, same layout as `presets.txt`); **Import…** validates the file, asks for confirmation and replaces the current default + presets. Useful for backup, restore or sharing between machines.
- **Add page number when the header/footer already has content:** enable **Add page number (keep existing content)** (stored in presets/defaults). When the target header/footer already has content, Gọt Chữ **only appends** a tab + `PAGE` field before the final paragraph mark, **keeping the old content and its paragraph formatting unchanged**; when the target area is empty but the other area has content, the number is added to the empty target area. Multi-section documents still keep their headers/footers untouched.

**3.1.0 — Tools & refreshed UI:**

- **Read amount:** select an amount in the document (e.g. `1250000`, `1.250.000`, `2.500.000 VNĐ`) and click **Read amount** — the dialog pre-fills the selection (you can also type/paste another number), previews the reading immediately and offers 3 options: **Read 4 as “tu”** (*hai mươi tư*), **“lẻ” instead of “linh”** (*một trăm lẻ năm*), **“ngàn” instead of “nghìn”** (*hai ngàn*). Click **Insert after selection** to insert the reading in parentheses right after the original number, keeping the number itself intact. Supports `.`/`,` thousand separators, up to 2 decimal digits (read digit by digit, trailing zeros dropped), ignores currency symbols `đ`, `₫`, `VNĐ`, `VND`, `$`; negative amounts read starting with “âm”; up to 18 integer digits. Invalid input shows “(Not a valid amount yet)” and disables the insert button.
- **Layout tools:** menu with **Center tables** (all tables: centred + AutoFit to window), **Center images** (all inline images: centre the containing paragraph + shrink images wider than the usable page width to fit, keeping aspect ratio), **Repeat table header rows**, **Center cell contents** / **Top-align cells** (the table containing the cursor or selection), **Keep with next** (selected paragraph / paragraph at cursor) and **Highlight placeholders (...)** (unfilled `...` and `…` in the main body). Each action is grouped into one Word undo step (when supported) and reports the result.
- **UI:** the ribbon uses **Word's own icons** (`imageMso`) for all 16 buttons and adds a **Tools** group; dialogs and installer use a neutral Fluent palette, **Segoe UI** titles and an accent line under the header; the installer adds an **Open Word** button (enabled once Gọt Chữ is installed) and moves focus to it after a successful install.

## Updates & uninstall

- **Installer self-update:** whenever the installer is opened, it checks GitHub for a newer release. If one exists, it notifies you, downloads the new installer in the background into the same folder, verifies its SHA-256 if the release provides `.sha256`, then closes itself, deletes the old installer and launches the new one. You can also click **Check for updates** at any time.
  - The installer tries WinHTTP first; if an old Windows lacks TLS 1.2 (error 12175), it automatically retries with a **bundled TLS client (mbedTLS + embedded CA bundle)**, so self-update still works on old Windows 7/8 without installing KB3140245.
- **Update check from the add-in:** the **Check for updates…** button on the Gọt Chữ tab offers two items — **Automatically check for updates when Word starts** (on by default, at most once every 24 hours, only queries `api.github.com/repos/BeSuaIT/gotchu/releases/latest`, notifies when a newer version exists; network errors fail silently) and **Open Releases page (manual check)**. The toggle is stored at `HKCU\Software\BeSuaIT\Gotchu\AutoUpdateCheck`.
- **Uninstall:** open the installer again and click **Uninstall**, or run `Gotchu-Setup-3.1.0.exe /uninstall /silent`, or `uninstall.ps1`. (Word does not need to be open to install or uninstall; if Word is running, the installer will ask you to close it first — in `/silent` mode the exit code is `2`.) Use **Export…** before uninstalling if you want to keep your settings/presets (uninstall removes the registry key and `%LOCALAPPDATA%\Gotchu`).

## Known limitations

- Only for **Windows + desktop Microsoft Word** (Word 2007–365, 32-bit and 64-bit).
- **Word 2007** has no `UndoRecord`: changes are still applied, but the run is not grouped into a single undo step — the Result dialog notes this.
- When the document already contains unaccepted tracked changes, Gọt Chữ stops and asks you to **Accept/Reject** them on the Review tab before running again. Protected documents fail as before without changing their Track Changes setting.
- **Protected terms** only keep the characters of the matched phrase unchanged (they do not prevent layout formatting of the paragraph); to skip a whole paragraph, use a yellow highlight or the `gotchu_skip` bookmark. Word does not allow `-` in bookmark names, so the bookmark is `gotchu_skip` (Gọt Chữ also recognises `gotchu-skip` if a document already contains it). If every paragraph in the scope is skipped, Gọt Chữ reports that there is nothing to normalize.
- The preview is read-only and shows at most the first 30,000 characters (the rest is noted as truncated); colours/font in the preview box are illustrative only. **Change details** lists at most 500 text changes + 500 formatting lines; rule labels (V01–V05/APA/V06–V10/Other) are heuristic guesses from the old → new characters, so a change may carry several labels or “Other” even though the final result is correct.
- Optional rules **V06–V10 are off by default** and have their own limits: V09 does not touch `qu` (`quý`, `quỳ`) or closed syllables (`hoàn`, `hoàng`); V10 only recognises `ngày D tháng M năm YYYY` with a 4-digit year; V08 leaves `+84…`/mid-line plus signs alone; V06 keeps leading indentation — see [docs/QUY-TAC.md](docs/QUY-TAC.md) section 12 (Vietnamese) for details.
- **Extra areas:** footnotes, endnotes and text boxes/shapes only get **character/punctuation fixes** (no Decree 30 / APA 7 layout formatting); existing headers/footers get character fixes only when **Fix text in existing headers/footers** is enabled (no layout changes). With **Add page number (keep existing content)**, Gọt Chữ only appends a tab + `PAGE` field to the existing target header/footer (or fills a blank target area when the other area has content) and keeps all old content/formatting; multi-section documents still get no automatic page numbers. Comments, existing tracked changes, text boxes inside headers/footers and inline shapes are not processed; **Selection only** applies to the main body; the `gotchu_skip` bookmark applies to the main body (yellow-highlighted paragraphs in extra areas are still skipped). Paragraphs inside main-body tables only get character fixes, not layout formatting.
- Standard detection, English proper-noun detection and layout block detection are heuristic; for documents with many proper nouns or complex quotations, use **Options & Preview**.
- **APA 7 assistant** is an extra helper, not a full APA 7 replacement: the title page uses the student template (no professional title page); heading suggestions rely on visual/keyword signals, so unformatted headings may be missed and bold lines may be suggested — review the list and use **Skip**; the reference check is heuristic (reads one paragraph per entry after the “Tài liệu tham khảo”/“References” heading until “Phụ lục”/“Appendix”, recognises common `(Author, year)` / `Author (year)` citations and does not fully cover complex organisation authors, unusual abbreviations or other citation styles); it **reports only and never fixes content, order or citations** — edit the document in Word yourself using the report.
- **Custom layout** applies one body style only (already-centred paragraphs stay centred); it does not detect Decree 30 header blocks or APA headings/references, does not format footnotes/endnotes/text boxes, only adds page numbers for single-section documents when the target header/footer area is empty (or already has content if **Add page number (keep existing content)** is enabled — append only), and uses the General character rules (not APA text rules). Input limits: width/height 5–60 cm, margins 0–10 cm, font size 6–72 pt, line spacing 0.8–5.0×, first-line indent −5…5 cm, paragraph spacing 0–100 pt. Word may round values slightly (twips); fonts must be installed.
- **Per-document standard memory** (`GotchuStandard` document variable): Quick normalize prefers the remembered standard over re-detection; to re-detect, choose **Auto-detect (recommended)** in Options and **Apply**. Uninstalling the add-in does not remove the variable from saved documents.
- **Report an issue & update check:** nothing is transmitted until you click **Submit new issue** on the GitHub page; the attached image is copied to the clipboard for pasting with `Ctrl+V` (GitHub does not accept image attachments through a prefilled URL). Automatic update checks require network access to `api.github.com`, run at most once every 24 hours and never send documents or personal data.
- **Offline docs:** the **Rules & limits** and **User guide** PDFs are embedded in the DLL, extracted to `%LOCALAPPDATA%\Gotchu\docs` and opened in the default PDF viewer; PDF content is in Vietnamese. A PDF viewer (Edge/Adobe Reader…) must be available.
- **Batch normalize** only accepts `.docx` (not `.doc`, `.docm`, `.pdf`), refuses files currently open in Word and has no pause/cancel button mid-run; overwrite mode requires writable, non-read-only files (keep a backup — overwriting cannot be undone with `Ctrl+Z`). Password-protected/encrypted, corrupt or locked files are reported individually and skipped; files with no changes are neither copied nor overwritten.
- Does not create cover pages, draw decorative borders, reformat tables or rewrite reference-list content.
- **Tools (3.1.0):** **Read amount** reads numbers by Vietnamese rules (up to 18 integer digits, up to 2 decimal digits; decimals are read digit by digit with trailing zeros dropped; negatives start with “âm”); it never edits the original number, it only inserts the reading after the selection. **Layout tools** only apply to the main body: *Center tables*/*Repeat table header rows* affect every table in the document; *Center images* handles inline pictures only (not floating shapes); *Center cell contents*/*Top-align cells* need the cursor or a selection inside a table; *Highlight placeholders* matches three-dot ellipses `...`/`…`.
- **Ribbon icons use Word's `imageMso`:** the icon glyphs follow the icon set of the installed Word version (Word 2007–365 may look slightly different); if Word does not recognise a particular `imageMso`, the button still works.
- The Decree 30 and APA 7 rules bundled with Gọt Chữ are practical summaries, not a substitute for the official legal text or the APA manual.

See the full list in [docs/QUY-TAC.md](docs/QUY-TAC.md) (Vietnamese).

## Learn more

- [docs/HUONG-DAN-SU-DUNG.md](docs/HUONG-DAN-SU-DUNG.md) — full **user guide** for every feature (also the PDF embedded in the add-in; Vietnamese).
- [docs/CAI-DAT.md](docs/CAI-DAT.md) — detailed installation guide, what the installer writes, silent install, troubleshooting, fallback script install (Vietnamese).
- [docs/QUY-TAC.md](docs/QUY-TAC.md) — all character, punctuation and layout rules for the three standards (also the embedded **Rules & limits** PDF; Vietnamese).
- [docs/KIEN-TRUC.md](docs/KIEN-TRUC.md) — native architecture, tests, build & release process (Vietnamese).
- [skill/](skill/) — a standalone Markdown-only writing skill for AI assistants drafting and reviewing Vietnamese documents.

## License & credits

- **Gọt Chữ** © 2026 **Bé Sữa (BeSuaIT)** — https://github.com/BeSuaIT
- Adapted from **viet-style** © 2026 **Sefxvn16** — https://github.com/sefxvn16/viet-style (CC BY-NC 4.0), modified.
- Tool-group inspiration (**Read amount**, **Layout tools**) and the use of Word's own ribbon icons: add-in **“Chuẩn hóa thể thức”** by **Nguyễn Ngọc Tiến** (@tiennn.ict) — https://ngoctien.id.vn/ · https://ngoctien.ng/chuan-hoa-the-thuc (Apache-2.0). Gọt Chữ is an independent C++/Win32 implementation and does not copy the original add-in's VBA code or assets; see [`NOTICE.md`](NOTICE.md).
- Released under **CC BY-NC 4.0** (non-commercial). See [`LICENSE`](LICENSE) and [`NOTICE.md`](NOTICE.md).

When sharing or using Gọt Chữ in articles, courses or videos, please keep this attribution:

> Gọt Chữ © 2026 Bé Sữa (BeSuaIT) — https://github.com/BeSuaIT/gotchu. Adapted from viet-style © 2026 Sefxvn16. CC BY-NC 4.0; modified.

Contributions are welcome! Please read [`CONTRIBUTING.md`](CONTRIBUTING.md) first.
