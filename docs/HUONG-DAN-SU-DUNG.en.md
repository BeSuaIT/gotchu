# Gọt Chữ 3.4.0 — User guide

Gọt Chữ is a **native COM add-in for Microsoft Word** (C++ / Win32 COM, no .NET or Visual C++ Runtime needed) that standardizes Vietnamese characters, punctuation and document layout for **General rules**, **Decree 30/2020/NĐ-CP**, **APA 7** or your own **Custom layout**. This document is the PDF embedded in the add-in (opened from **Info → User guide**), needs no network and follows the interface language (Vietnamese / English).

> The Vietnamese original is `docs/HUONG-DAN-SU-DUNG.md`. Detailed rule-by-rule reference (V01–V10, Decree 30, APA 7) is in **Rules & limits** (`docs/QUY-TAC.en.md` and the embedded `quy-tac-en.pdf`).

## 1. System requirements

| Item | Requirement |
| --- | --- |
| Operating system | Windows 7 SP1 or later (32-bit or 64-bit); Windows 10/11 recommended. |
| Microsoft Word | Desktop Word 2007, 2010, 2013, 2016, 2019, 2021 or Microsoft 365 — both 32-bit and 64-bit. Word on the web and Word for Mac are not supported. |
| Dependencies | No .NET Framework, no Visual C++ Runtime, no Administrator rights. |
| Files | Installer `Gotchu-Setup-3.4.0.exe` or package `Gotchu-3.4.0-win.zip`. |

Everything the installer and the add-in write lives in `HKCU` and `%LOCALAPPDATA%\Gotchu` of the current user.

## 2. Install and uninstall

### 2.1. Install with the installer

1. Run `Gotchu-Setup-3.4.0.exe`. If Windows SmartScreen warns you (the installer is not code-signed), choose **More info → Run anyway** after verifying the SHA-256 against the `.sha256` file.
2. Choose the interface language in the top-right corner (**Tiếng Việt** / **English**). It applies to both the installer and the Gọt Chữ interface in Word.
3. Close Microsoft Word if it is open, then click **Install**. The installer copies both `Gotchu.AddIn.x64.dll` and `Gotchu.AddIn.x86.dll` and registers COM in both 32-bit and 64-bit registry views.
4. When installation finishes, click **Open Word** on the installer (the button is enabled only when Gọt Chữ is installed). All tools are on **one tab named “Gọt Chữ”** on the Word ribbon.

![Gọt Chữ installer: choose the language in the top-right corner, click Install, then click Open Word](screenshots/en/setup-en.png){width=58%}

**Automatic installer update:** when the installer opens, it checks GitHub for the latest release and compares both the installer and the installed add-in version. If a newer **installer** exists, installing/uninstalling is blocked until you click **Update installer**: the new installer is downloaded to the same folder, the old file is deleted and the new installer starts. Its **What's new** box lists the key changes. Once the latest installer is running, it checks whether the installed add-in is older and offers **Update add-in** (also with the changelog).

![Installer with a newer version available: changelog shown and Install blocked until you click Update installer](screenshots/en/setup-update.png){width=62%}

### 2.2. Silent install / command line

For computer rooms and automated deployment; **still HKCU only, no Administrator**, no UI and no update check.

```powershell
# Silent install, Vietnamese UI (or /lang=en)
Start-Process -FilePath .\Gotchu-Setup-3.4.0.exe -ArgumentList '/silent','/lang=vi' -Wait -PassThru

# Silent uninstall
Start-Process -FilePath .\Gotchu-Setup-3.4.0.exe -ArgumentList '/uninstall','/silent' -Wait -PassThru
```

| Argument | Meaning |
| --- | --- |
| `/silent` (or `/s`) | No UI. Default action is **install** (or reinstall). |
| `/lang=vi` or `/lang=en` | Language written to the `Language` registry value. Empty: keep the installed language, or follow Windows. |
| `/uninstall` (or `/u`) | Uninstall. Combine with `/silent` for silent removal. |

**Exit codes:** `0` success; `1` install/uninstall error (e.g. locked DLL); `2` Microsoft Word is running (close Word first); `3` invalid arguments.

### 2.3. Fallback PowerShell install

Extract `Gotchu-3.4.0-win.zip`, open PowerShell in that folder:

```powershell
powershell -ExecutionPolicy Bypass -File .\install.ps1 -Language vi
# Uninstall:
powershell -ExecutionPolicy Bypass -File .\uninstall.ps1
```

### 2.4. Uninstall

Open the installer again and click **Uninstall**, use `/uninstall /silent`, or run `uninstall.ps1`. Uninstalling removes the DLLs in `%LOCALAPPDATA%\Gotchu`, the COM/add-in keys in HKCU and the `HKCU\Software\BeSuaIT\Gotchu` settings key (language, presets, protected terms). Use **Export…** in Options first if you want to keep your settings/presets.

## 3. Getting to know the “Gọt Chữ” tab

The **Gọt Chữ** tab is split into small **task-based groups** (in the style of the Chuẩn hóa thể thức add-in): the main action is a large button, related choices are stacked next to it; the default **Basic** mode stays compact, while advanced tools appear when you tick **Show all tools** (in the **Check** group).

| Group (Basic) | Button | Purpose |
| --- | --- | --- |
| **Normalize** | **Quick normalize** (large) | Auto-detects the standard (or uses the document's remembered standard), fixes characters/punctuation and applies suitable layout to the whole document or the selection. |
| | **General rules** · **Decree 30 (Admin)** · **APA 7** (large) | Apply one standard: characters/punctuation only (General) or Decree 30 / APA 7 layout as well. |
| | **APA 7 assistant…** | Title page, Heading 1–5 assignment, reference list check (report only). |
| | **Apply preset** | Run the saved default or a preset immediately. |
| | **Options…** | Opens **Options & Preview**: choose standard, scope, rules, custom layout, preview, manage presets, export/import settings. |
| | **Batch normalize…** | Process many `.docx` files or a folder. |
| | **Selection only** · **Track changes** | Toggles: process only the selected paragraphs; record changes as Word revisions. |
| **Check** | **Check formatting** (large) | Checks page size, margins, national title/motto, font, font size, line spacing and first-line indent against Decree 30, and adds comments with how to fix — **never edits content**. |
| | **Remove check comments** | Deletes every comment created by Gọt Chữ; other people's comments are kept. |
| | **Show all tools** (checkbox) | Reveals the advanced groups **Tables & images**, **Text & marks**, **Character spacing**, **View** and **Insert QR code**. |
| **Layout & page** | **Page setup** (large) | Sets A4 and Decree 30 margins (top/bottom 2 cm, left 3 cm, right 1.6 cm) for every section, keeping portrait/landscape. |
| | **Clean up layout** (menu) | **National title – motto – issuing agency**; **Recipients – signer**; **Both blocks above**; **Fix line breaks and spaces**. |
| | **Divider lines** (menu) | Insert divider lines under the motto, issuing agency, subject, appendix, or **Insert all**. |
| | **Insert page numbers** (large) | Footer page number (centered), hidden on page 1; every Appendix section restarts at 1. |
| | **Insert landscape page** · **Insert portrait page** · **Remove blank page** | Insert one page with a different orientation at the cursor; remove a trailing blank page. |
| **Tools** | **Read amount** (large) | Read an amount in Vietnamese words and insert it after the selected number (tư/lẻ/ngàn options). |
| **Info** | **Info** (menu) | **Rules & limits**, **User guide** (current language), switch **Tiếng Việt / English**, **Check for updates…**, **Report an issue…** and **About**. |

![The Gọt Chữ tab on the Word ribbon — four task-based groups: Normalize, Check, Layout & page, Tools, plus the Info menu](screenshots/en/ribbon-tab.png){width=100%}

Advanced groups (tick **Show all tools** — see section 19): **Tables & images** (center tables/images, repeat header rows, center/top-align cells, clean Excel paste, keep with next, highlight placeholders), **Text & marks** (font size 13/14/15, tone marks oà/uý vs òa/úy, i/y, decimal comma, convert to Unicode), **Character spacing** (condense/expand/normal, fit paragraphs), **View** (text boundaries, crop marks, formatting marks).

### 3.1. The Info menu

The **Info** group has a single **Info** menu containing:

| Item | Action |
| --- | --- |
| **Rules & limits** | Opens the embedded PDF `quy-tac-en.pdf` (Vietnamese UI: `quy-tac.pdf`) — offline, in the current interface language. |
| **User guide** | Opens this guide (`huong-dan-su-dung-en.pdf` / `huong-dan-su-dung.pdf`). |
| **Tiếng Việt / English** (with ✓ on the active one) | Switches the interface language (saved to `HKCU\Software\BeSuaIT\Gotchu\Language`). Save your documents, close Word completely and reopen it to apply. |
| **Check for updates…** | Opens the update dialog: checks GitHub, shows the **What's new** list, and lets you click **Update now**. |
| **Report an issue…** | Opens the report form and prefills a GitHub issue. |
| **About** | Shows add-in version, Word version/build, Windows version, interface language, install path and license; buttons **Copy info** and **Project page**. |

![Info menu on the Gọt Chữ tab — Rules & limits shows a literal &, the active language has a ✓](screenshots/en/info-menu.png){width=62%}

![About dialog (English): version, Word/Windows environment, install path and license](screenshots/en/about.png){width=55%}

### 3.2. Interface language

Choose **Info → English** (or **Tiếng Việt**). Gọt Chữ saves the language to the registry and reminds you to save documents, close Word completely and reopen it — after restarting, the interface, ribbon, offline PDFs and messages all use the new language. (Since 3.3.0 the language selector was removed from the **Options** dialog; language changes live in the **Info** menu.)

## 4. Quick normalize and the built-in standards

### 4.1. Quick normalize

- If the document **already remembers a standard** (see section 7), Quick normalize uses it. Otherwise the add-in detects the standard from signals in the text and applies it.
- With **Selection only** on, only paragraphs touched by the selection are processed (page size/margins/page numbers are not changed).
- The result is summarised in the **Gọt Chữ — Result** dialog; press `Ctrl+Z` to undo the whole run (Word 2010 and later).

### 4.2. General rules (V01–V05)

For ordinary text: long dashes → short hyphens, straight quotes → curly quotes, `&` → “và” in Vietnamese sentences, drop commas before “và”, nested quotations. **No** page, margin or font changes.

![Gọt Chữ — Result dialog after applying General rules](screenshots/en/result-general.png){width=50%}

### 4.3. Administrative & project documents (Decree 30/2020/NĐ-CP)

Fixes characters/punctuation like General rules and applies the layout: A4, standard margins, Times New Roman 14, 1.5 line spacing, national header / motto / number & symbol / date / document type & summary / recipients / signature authority blocks, centred page number in the footer hidden on page 1. Already-centred paragraphs stay centred; table paragraphs and skipped paragraphs are not formatted.

![Gọt Chữ — Result dialog after applying Administrative (Decree 30)](screenshots/en/result-admin.png){width=50%}

### 4.4. APA 7

Fixes characters/punctuation per APA (keeps `&` in citations/references, en dash for number/page ranges) and applies A4, 2.54 cm margins, Times New Roman 12, double spacing, 1.27 cm hanging indent for references, page number at the top right. See **Rules & limits** for the exact rules.

## 5. Options & Preview

The dialog has a settings column on the left, the preview area on the right with 5 tabs (**Preview**, **Change details**, **Protected terms**, **Extra rules**, **Custom layout**) and the preset bar on top.

![Options & Preview — settings column on the left, preview area on the right, preset bar on top](screenshots/en/options.png){width=88%}

### 5.1. Left settings column

- **Standard:** Auto-detect, General rules, Administrative (Decree 30), APA 7 or Custom layout.
- **Scope:** Whole document or Selection.
- **What to do:** Fix characters & punctuation; Apply layout; Track changes.
- **Skip:** yellow-highlighted paragraphs; paragraphs with the `gotchu_skip` bookmark.
- **Fix text in existing headers/footers:** fix characters/punctuation in headers/footers that already have content without changing layout (off by default).
- **Add page number (keep existing content):** when the target header/footer already has content, **append** the page-number field and keep the old content (see section 8).
- **Preview:** shows the standard that will be applied, the number of character/punctuation changes, expected layout blocks and the text after normalization.
- **Apply:** edits the real document. **Close** only saves settings changed in the dialog (protected terms, presets/default if saved). (Change the language in **Info → Tiếng Việt / English**.)

### 5.2. Preview tabs

- **Preview:** normalized text coloured (red strikethrough = removed, green = added) plus the summary.
- **Change details:** every change Before → After by paragraph and rule; **Copy report** copies the whole preview report to the clipboard.
- **Protected terms:** one word/phrase per line that must stay unchanged (case-insensitive; lines starting with `#` are comments). Saved to `%LOCALAPPDATA%\Gotchu\protected-terms.txt`.
- **Extra rules (V06–V10, off by default):** V06 extra spaces; V07 `...` → `…`; V08 unify bullet markers to `-`; V09 old/new tone-mark placement; V10 pad day/month for Decree 30 dates.
- **Custom layout:** define paper size (A4/A5/Letter/Legal or custom cm, including landscape), margins, header/footer distance, font, font size, line spacing, first-line indent (negative = hanging), alignment, space before/after, page-number position and hide page number on page 1.

![Preview tab — normalized text coloured: red strikethrough = removed, green = added](screenshots/en/options-preview.png){width=88%}

![Change details tab — each change Before → After by paragraph and rule](screenshots/en/options-details.png){width=88%}

![Protected terms tab — one word/phrase per line that must stay unchanged](screenshots/en/options-protected.png){width=88%}

![Extra rules tab — V06 to V10 (off by default)](screenshots/en/options-rules.png){width=88%}

![Change details with optional rules enabled — each change labelled V06–V10](screenshots/en/options-details-rules.png){width=88%}

![Custom layout tab — paper size, margins, font, line spacing, indent, alignment, paragraph spacing, page numbers](screenshots/en/options-custom.png){width=88%}

### 5.3. Presets, default settings and export/import

The preset bar at the top has:

- **Save as preset…:** stores the current settings as a named preset (up to 30 presets, name up to 60 characters). Duplicate names ask to overwrite.
- **Delete preset:** deletes the selected saved preset.
- **Save as default:** makes the current settings the default for **Quick normalize**, the **Apply preset** menu and future Word sessions.
- **Restore defaults:** resets the default to factory values (saved presets are kept).
- **Export…:** saves the default settings + all presets to a `.gotchu` file (or `.txt`) for backup/sharing.
- **Import…:** select a previously exported `.gotchu`/`.txt` file. After confirmation, the current default and all presets are **replaced** by the file's content; files without valid `[default]`/`[preset]` sections are rejected.

Exported files use the same UTF-8 text format as `presets.txt` (blocks `[default]` / `[preset]` with `key=value` lines) and can be edited with Notepad. The file does **not** contain protected terms, interface language or the update-check setting.

![Preset bar — pick a saved preset then click Preview to see the expected result](screenshots/en/options-presets.png){width=88%}

## 6. Extra areas and optional rules

- With **Fix characters & punctuation** on, Gọt Chữ also fixes characters/punctuation inside **footnotes, endnotes** and **text boxes/shapes** (including text boxes in a group) — characters only, no layout formatting.
- For headers/footers that already have content, turn on **Fix text in existing headers/footers** to fix text only and keep the layout.
- Paragraphs with **yellow highlight** or the **`gotchu_skip`** bookmark are skipped completely (no text or layout changes).
- Changes are grouped into one `UndoRecord` so `Ctrl+Z` undoes the whole run (Word 2010 and later; Word 2007 has no UndoRecord).
- Comments and existing tracked changes are not processed. If the document has unaccepted revisions, Gọt Chữ stops and asks you to Accept/Reject them first.

![Paragraphs with yellow highlight are skipped completely — only the other paragraphs are normalized](screenshots/en/word-skip.png){width=82%}

![Track changes on — every Gọt Chữ change appears as a Word revision on the Review tab to Accept/Reject](screenshots/en/word-track.png){width=82%}

## 7. Per-document standard memory

Since 3.0.0, after every successful run the applied standard is stored in the **document variable `GotchuStandard`** of that document (`general`, `admin`, `apa` or `custom`):

- The next **Quick normalize** run on the same document reuses the remembered standard instead of re-detecting — avoiding flips between Administrative and APA after small edits.
- Opening **Options & Preview** shows the remembered standard in the **Standard** box (when the setting is Auto-detect).
- To re-detect: open **Options & Preview**, choose **Auto-detect (recommended)** and click **Apply**. The new result overwrites the variable.
- The remembered standard travels with the `.docx` file. Uninstalling the add-in does not remove it (you can delete it manually in Word's Variables dialog).

## 8. Append a page number when the header/footer already has content

By default, when the header/footer already has content Gọt Chữ does not add page numbers (to avoid overwriting/duplicates) and only notes it in the result. Turn on **Add page number (keep existing content)** (in Options or saved in presets/defaults) to change this:

- If the target area (header for APA 7, footer for Decree 30, chosen position for Custom layout) is empty while the other area has content, the page number is added to the empty area.
- If the target area already has content, Gọt Chữ **only appends** a tab + `PAGE` field at the end of the existing content, **keeping the old content and paragraph formatting unchanged**; the page-number font follows the standard. The result notes “appended page number… kept existing content”.
- Only single-section documents are handled; multi-section documents keep their headers/footers untouched.
- Saved in presets/defaults and in `.gotchu` export/import files.

## 9. Batch normalize

Click **Batch normalize…** to pick many `.docx` files or a whole folder (optionally including subfolders), choose the standard/rules and how to save:

- **Save a copy next to the original** with the `-gotchu` suffix (default), or
- **Overwrite the original** (with confirmation).

Files with no changes are skipped (no copy, no overwrite). A per-file report lists success / unchanged / errors. Only `.docx` files are processed; files open in Word, read-only files (in overwrite mode) or corrupt files are reported separately. Batch normalize always saves clean files (no revisions), uses the current custom layout/append-page-number settings and remembers the standard in each file.

![Batch normalize dialog — .docx file list, standard, extra rules, save mode and per-file result](screenshots/en/batch.png){width=88%}

## 10. APA 7 assistant

**APA 7 assistant…** opens a 3-tab dialog:

1. **Title page:** build an APA 7 student title page from a form (title, author, affiliation, course, instructor, date). Inserted at the top of the document in Times New Roman 12, centred, double-spaced, bold title, page break before the old content, A4 / 2.54 cm margins and a top-right page number when the header is empty.
2. **Assign Heading 1–5:** suggested heading lines (bold/italic/centred, uppercase, numbered `1.`, `1.1`… or keywords) to choose a level and apply APA Heading 1–5 (Times New Roman 12, black, double-spaced; level 1 centred bold; level 2 left bold; level 3 left bold italic; levels 4/5 indented 1.27 cm and ending with a period).
3. **Reference list:** checks ABC order (ignoring Vietnamese diacritics) and matches in-text citations against the list (missing, year mismatch, uncited entries). **Report only, never edits the content**; **Copy report** copies the report.

![APA 7 assistant — Title page tab: fill in the form and click Create title page](screenshots/en/apa-titlepage.png){width=62%}

![APA 7 assistant — Assign Heading 1–5 tab: pick a level for each suggested heading line](screenshots/en/apa-headings.png){width=62%}

![APA 7 assistant — Reference list tab: ABC order and citation matching report (report only)](screenshots/en/apa-references.png){width=62%}

## 11. Offline embedded PDF docs

- **Info → Rules & limits** opens `quy-tac-en.pdf` (English UI) or `quy-tac.pdf` (Vietnamese UI); **Info → User guide** opens this guide (`huong-dan-su-dung-en.pdf` / `huong-dan-su-dung.pdf`).
- The four PDFs are embedded in the DLL as `RCDATA` resources, extracted to `%LOCALAPPDATA%\Gotchu\docs` on first open and opened in the default PDF viewer. No network or GitHub access is needed and users cannot edit them like Word files.
- The opened document **follows the interface language** (`Language` registry value): Vietnamese UI → Vietnamese documents; English UI → English documents (with English UI screenshots).
- The Markdown sources are in `docs/HUONG-DAN-SU-DUNG.md`, `docs/HUONG-DAN-SU-DUNG.en.md`, `docs/QUY-TAC.md` and `docs/QUY-TAC.en.md`.

## 12. Check for updates (inside Word)

The **Info → Check for updates…** dialog checks the latest GitHub release and shows the result, the **What's new** list (short bullet points from the release notes) and the automatic-check option:

- **Automatic (default on, at most once every 24 hours):** when Word starts, Gọt Chữ checks `api.github.com/repos/BeSuaIT/gotchu/releases/latest`. If a newer version exists, it **downloads and installs it automatically**: the new installer file is verified (SHA-256), the new DLLs are extracted from it and written into `%LOCALAPPDATA%\Gotchu`, then a message with the changelog asks you to **save all open documents, close Word completely and reopen it**. On the next start, Gọt Chữ confirms **“updated successfully”** with the version and changelog. No document or personal data is sent; only the User-Agent `Gotchu/<version>` is used.
- **Manual:** click **Info → Check for updates…** → the dialog shows **“Version x.y.z is available”** with the changelog; click **Update now** to do the same auto-install as above. If you are on the latest version it says so and **Update now** stays disabled. A link opens the GitHub Releases page as a fallback.
- The update dialog also has the checkbox **Automatically check and update when Word starts** (stored in `HKCU\Software\BeSuaIT\Gotchu\AutoUpdateCheck`).

![Check for updates dialog — a newer version is available with its changelog and the Update now button](screenshots/en/update-check.png){width=72%}

## 13. Report an issue to GitHub

**Info → Report an issue…** opens a form for people who are new to GitHub:

1. **Contact email (optional):** if entered, it must be a valid email address; it is included in the issue body.
2. **Issue title:** short summary (required).
3. **Issue details:** describe the bug/steps/expected result (required).
4. **Image attachment (optional):** **Choose image…** for `.png`, `.jpg`, `.jpeg`, `.gif` or `.bmp`.
5. Click **Send to GitHub**. Gọt Chữ opens the GitHub new-issue page prefilled with title and body (including Gọt Chữ version, Word version, interface language). **Nothing is sent until you click “Submit new issue” on GitHub.**
6. If an image was chosen, it is **copied to the clipboard**: on the GitHub page click the issue body and press `Ctrl+V`, then **Submit new issue**. You can also drag-and-drop the image into the GitHub page.
7. GitHub requires signing in to create an issue. Do not post personal or sensitive document content.

![Report an issue dialog — email, issue title, details and optional image attachment](screenshots/en/report-form.png){width=68%}

## 14. Privacy and data

- All document processing happens **on your machine**; the add-in never sends document content anywhere.
- Automatic update checks only send an HTTPS request to `api.github.com` to read the latest release metadata (at most once every 24 hours). When an update is found, the new installer is downloaded from GitHub and verified by SHA-256 before the DLLs are extracted.
- The offline PDF docs are opened from embedded resources; no network access is needed.
- The report dialog only opens a GitHub new-issue page with content you entered; data is sent only when you click **Submit new issue** on GitHub.
- Local settings live in `HKCU\Software\BeSuaIT\Gotchu` and `%LOCALAPPDATA%\Gotchu` (DLLs, `presets.txt`, `protected-terms.txt`, `docs\*.pdf`, `updates\`, log).

## 15. Troubleshooting

| Symptom | Fix |
| --- | --- |
| No **Gọt Chữ** tab after installing | Close Word completely (check Task Manager for `WINWORD.EXE`), reopen. Check **File → Options → Add-ins → Manage: COM Add-ins → Go…** that “Gọt Chữ” is ticked. |
| Installer says Word is running | Close all Word windows (including hidden documents) and retry; `/silent` exit code is `2`. |
| **Rules & limits** / **User guide** does not open | No default PDF viewer. Install Edge/Adobe Reader or open the files in `%LOCALAPPDATA%\Gotchu\docs` directly. |
| Groups **Tables & images**, **Text & marks**, **Character spacing**, **View** or **Insert QR code** are missing | You are in Basic mode — tick **Show all tools** in the **Check** group; the setting is remembered (`FullTools`). |
| **Clean up layout** says a block is not recognized | The header needs the expected lines (“CỘNG HÒA XÃ HỘI CHỦ NGHĨA VIỆT NAM”, “Độc lập - Tự do - Hạnh phúc”, “Số: …”, a date line) and the end needs “Nơi nhận:” plus a signature (“TM./KT.”). Gọt Chữ skips instead of guessing. |
| **Check formatting** adds many comments | Those are suggestions (1.5 spacing, 1 cm first-line indent, 13–14 pt, Times New Roman, A4/margins, national title/motto). Click **Remove check comments** to clean up, or run **Decree 30 (Admin)** to fix automatically and check again. |
| Language changed but UI did not | Close Word completely and reopen; the language is applied on Word startup. |
| Installer blocks Install/Uninstall and shows **Update installer** | A newer installer is available: click **Update installer** first (required before any install/uninstall); the new installer starts automatically. |
| Installer shows **Update add-in** | The running installer is the latest but the installed add-in in Word is older: click **Update add-in** (same as Reinstall) to install the bundled version. |
| Update check does nothing | You may already be on the latest version, offline, or checked within 24 hours. Use **Info → Check for updates…** to check manually. |
| Automatic update downloaded but Word still uses the old version | Save everything, close Word completely and reopen; the new DLLs load on next start. |
| Quick normalize used a different standard than before | The document remembers its standard; open **Options & Preview**, choose **Auto-detect (recommended)** and **Apply**. |
| Document has unaccepted revisions | Accept/Reject them on the **Review** tab before running. |
| Undo after normalizing | Press `Ctrl+Z` (Word 2010 and later) or use a copy saved before running. |
| Report could not open GitHub | Check the default browser and network; the entered content stays in the dialog so you can retry. |

## 16. Files and registry

| Path | Content |
| --- | --- |
| `%LOCALAPPDATA%\Gotchu\Gotchu.AddIn.x64.dll`, `Gotchu.AddIn.x86.dll` | 64-bit / 32-bit add-in (replaced automatically when a new version is installed). |
| `%LOCALAPPDATA%\Gotchu\presets.txt` | Default settings and saved presets. |
| `%LOCALAPPDATA%\Gotchu\protected-terms.txt` | Protected terms dictionary. |
| `%LOCALAPPDATA%\Gotchu\docs\quy-tac.pdf`, `quy-tac-en.pdf`, `huong-dan-su-dung.pdf`, `huong-dan-su-dung-en.pdf` | Offline PDF docs extracted from embedded resources when opened. |
| `%LOCALAPPDATA%\Gotchu\updates\` | Temporary folder for a downloaded installer used by the add-in self-update (cleaned after use). |
| `HKCU\Software\BeSuaIT\Gotchu` | `Language`, `TrackChanges`, `FullTools`, `InstalledVersion`, `AutoUpdateCheck`, `LastUpdateCheck`, `PendingUpdateNotice`, `PendingUpdateNotes`, `SkipYellowHighlight`, `SkipBookmark`. |
| `HKCU\Software\Microsoft\Office\Word\Addins\Gotchu.WordAddIn` | COM add-in registration (HKCU, both registry views on 64-bit Windows). |

## 17. Tools (3.1.0): Read amount & Layout tools

### 17.1. Read amount

**Tools → Read amount** (on the **Gọt Chữ** tab):

1. Select an amount in the document (e.g. `1250000`, `1.250.000`, `1.234,56`, `2.500.000 VNĐ`) and click **Read amount** — the dialog prefills the selected number; you can also type or paste another one.
2. The dialog shows the **reading** immediately and offers 3 options:
   - **Read 4 as “tu”** (`24` → *hai mươi tư* instead of *hai mươi bốn*);
   - **“lẻ” instead of “linh”** (`105` → *một trăm lẻ năm* instead of *một trăm linh năm*);
   - **“ngàn” instead of “nghìn”** (`2000` → *hai ngàn* instead of *hai nghìn*).
3. Click **Insert after selection**: the original number is kept and the reading is inserted in parentheses right after it — e.g. `1250000 (Một triệu hai trăm năm mươi nghìn đồng)`.
4. Supports `.`/`,` thousand separators and up to 2 decimal digits (decimals read digit by digit, trailing zeros dropped); ignores currency symbols `đ`, `₫`, `VNĐ`, `VND`, `$`; negatives start with “âm”. Up to 18 integer digits. Invalid input shows “(Not a valid amount yet)” and disables the insert button.
5. `Ctrl+Z` undoes the insertion.

![Read amount dialog — prefilled from the selection, reading preview and the tu/le/ngan options](screenshots/en/money-reader.png){width=58%}

### 17.2. “Layout tools” (split into **Tables & images** since 3.3.0)

Since 3.1.0 the **Layout tools** menu gathered the actions below; **since 3.3.0** they are separate buttons in the **Tables & images** group (tick **Show all tools** — see section 19), plus **Clean Excel paste**:

| Item | Effect |
| --- | --- |
| **Center tables** | Asks to confirm the number of tables, centres and window-AutoFits every table in the document. |
| **Center images** | Asks to confirm the number of inline images, centres the paragraph and shrinks images wider than the usable page width to fit (keeping aspect ratio). |
| **Repeat table header rows** | Repeats the first row of every table on each page. |
| **Center cell contents** | With the cursor/selection in a table: centres horizontally and vertically the cell contents of that table. |
| **Top-align cells** | Top-aligns the cell contents of the table at the cursor/selection. |
| **Keep with next** | Sets “Keep with next” for the selected paragraph(s) or the paragraph at the cursor. |
| **Highlight placeholders (...)** | Asks to confirm the number of placeholders and highlights `...` and `…` in the main body in yellow so unfilled spots stand out. |

All actions use one Word undo step (when supported) and report the result in a message box.

### 17.3. Interface

- The ribbon uses **Word's own icons** (`imageMso`) for every button; dialogs and installer use a Fluent look (neutral surface, white cards, green accent, Segoe UI titles).
- The installer includes **Open Word** after a successful install.
- The credit for the tool ideas is kept in the installer footer and documentation only (not on the ribbon, menus or dialogs).

## 18. Update 3.2.0 — tidy Info menu, bilingual docs & two-layer updates

- **Single Info menu:** the **Info** group gathers Rules & limits, User guide, language Tiếng Việt/English, Check for updates…, Report an issue… and About into one menu.
- **Bilingual offline docs:** both **Rules & limits** and **User guide** come in Vietnamese and English (English UI screenshots included); they open in the current interface language.
- **Installer updates:** the installer checks both its own version and the installed add-in; a newer installer blocks Install/Uninstall and requires **Update installer** first (downloads to the same folder, deletes the old file, opens the new one); only then does it check and offer **Update add-in**.
- **In-Word updates:** automatic (at most once every 24 hours) downloads and replaces the DLLs, then reminds you to save documents and close Word; the next start confirms the successful update. Manual checks show the new version + **What's new**, and **Update now** installs the same way. Every update message shows the changelog as short bullets.

## 19. Update 3.3.0 — task-based ribbon & more tools from “Chuẩn hóa thể thức”

Version 3.3.0 redesigns the ribbon in the style of **Chuẩn hóa thể thức**: compact task groups, main actions as large buttons, related choices stacked; less-used tools live in advanced groups toggled by **Show all tools** (remembered in `FullTools`).

![Gọt Chữ tab — compact Basic mode with four task groups](screenshots/en/ribbon-tab.png){width=100%}

![Show all tools on — reveals Tables & images, Text & marks, Character spacing, View and Insert QR code](screenshots/en/ribbon-full.png){width=100%}

### 19.1. Check group

- **Check formatting (never edits content):** checks A4 page size, Decree 30 margins (top/bottom 2–2.5 cm, left 3–3.5 cm, right 1.5–2 cm), the national title “CỘNG HÒA XÃ HỘI CHỦ NGHĨA VIỆT NAM” and motto “Độc lập - Tự do - Hạnh phúc”, Times New Roman font, 13–14 pt size, 1.5 line spacing and 1 cm first-line indent on body paragraphs (Heading styles, centred/right-aligned and very short paragraphs are skipped). Every issue gets a Word **comment** starting with `Gọt Chữ:` explaining how to fix it; the dialog summarises checked paragraphs and issue counts per category.
- **Remove check comments:** removes every Gọt Chữ comment (other comments stay).
- **Show all tools:** toggles advanced groups.

### 19.2. Layout & page group

- **Page setup:** A4, margins 2/2/3/1.6 cm, header/footer distance 1 cm for every section; each section keeps its portrait/landscape orientation.
- **Clean up layout → National title – motto – issuing agency:** detects the top block (national title, motto, `Số: …`, date line; issuing agency before `Số:`) and converts it into a **borderless two-column table**: left = issuing agency + number (agency bold), right = national title (bold), motto (bold), date — centred, Times New Roman 13. If required lines are missing, it reports “not recognized” and changes nothing.
- **Clean up layout → Recipients – signer:** detects `Nơi nhận:` with bullet lines (`-`, `+`, `•`…) and the signature block (`TM.`/`KT.`/all-caps lines…) at the end (signature may come before or after recipients) and converts them into a **two-column table**: left = recipients + list, right = signature centred (all-caps lines bold), Times New Roman 12–13.
- **Clean up layout → Both blocks above**; **Fix line breaks and spaces:** splits manual line breaks (Shift+Enter) into paragraphs, trims leading/trailing spaces and starts every **Appendix** heading on a new page (except at the very top); shows what will change and asks first.
- **Divider lines (menu):** bottom paragraph borders under the **motto**, **issuing agency** (paragraph before `Số:`), **subject** (“Về việc…”, “v/v” or the line after the document type title) and **appendix**; **Insert all** does all four. Reports how many elements were processed or that nothing matched.
- **Insert page numbers:** footer PAGE field (centred), hidden on page 1; sections starting with “Phụ lục” restart at 1. Re-running never duplicates fields.
- **Insert landscape page / Insert portrait page:** inserts one page with a different orientation at the cursor using two section breaks, keeping margins and orientation of the following text; if the cursor is already on a page with that orientation it just says so.
- **Remove blank page:** handles a trailing blank page (usually caused by a table at the bottom of the last page). If shrinking the last paragraph does not remove a page, the old formatting is restored and you are told to check manually.

### 19.3. Advanced groups (Show all tools)

- **Tables & images:** **Center tables**; **Center images**; **Repeat header rows**; **Center cells**; **Top-align cells**; **Clean Excel paste** (removes non-breaking spaces, invisible characters and repeated spaces in the selected table); **Keep with next**; **Highlight (...)**.
- **Text & marks:**
  - **Font size 13 / 14 / 15:** set the whole document body (Heading paragraphs are kept); the Normal style is updated too.
  - **Tone marks:** unify Vietnamese tone placement for oa/oe/uy syllables — **oà, uý style** (tone on the main vowel: hòa, thúy, khỏe) or **òa, úy style** (tone on the first vowel: hoà, thuỷ, khoẻ). The national title “CỘNG HÒA XÃ HỘI CHỦ NGHĨA VIỆT NAM” is always kept unchanged.
  - **i / y:** switch between the **i style** (hi vọng, kỉ niệm, kĩ thuật, lí luận, mĩ thuật, tỉ lệ, sĩ…) and **y style** (hy vọng, kỷ niệm, kỹ thuật, lý luận, mỹ thuật, tỷ lệ, sỹ…), word by word, preserving case.
  - **Decimal comma:** converts numbers to Vietnamese style: `1,234,567.89` → `1.234.567,89`; `0.5` → `0,5`; skips dates (`05.01.2026`) and multi-dot numbers (`3.2.0`).
  - **To Unicode:** converts paragraphs typed in legacy fonts (.VnTime, .VnArial, VNI-Times, VNI-Helve…) to Unicode and sets **Times New Roman**; TCVN3 fonts ending in H (VnTimeH…) are treated as capitals.
- **Character spacing:** **◀** condenses the selection by the configured step (default 0.1 pt, limit –1.5 pt); **⬤** resets character spacing to 0 pt; **▶** expands by the configured step (default 0.1 pt, limit 3 pt); click **Spacing options…** to change the per-click condense/expand step (0.05–2.0 pt, see section 20); **Fit paragraphs:** for selected paragraphs whose last line has only 1–2 orphan words, condenses character spacing 0.1 pt at a time until the last line is no longer an orphan; if it cannot fit within the limit the paragraph is left unchanged, and a summary reports fixed/no-orphan/failed/skipped counts.
- **View:** toggles for **Text boundaries**, **Crop marks**, **Formatting marks** (same as Word Options).
- **Insert QR code** (**Tools** group, with all tools on): click **Insert QR code**, enter a URL or text (pre-filled from the current selection if any), click **Insert QR code** — Gọt Chữ creates a 3.5 cm QR image and inserts it as an inline image at the cursor (or right after the selection). Content longer than about 600 characters is rejected. Since 3.4.0 the dialog uses the same Fluent style as the other dialogs (see section 20).

### 19.4. Other changes

- Removed the **Interface language** section from the **Options** dialog (use **Info → Tiếng Việt / English**); the left info box is taller.
- **Info → Rules & limits** now shows a literal `&` instead of an underlined accelerator.
- Both **User guide** and **Rules & limits** (Vietnamese + English), README, UI screenshots, offline PDFs and the installer were updated.
- QR codes use the open-source `qrcodegen` library by Project Nayuki (MIT); see `NOTICE.md` and the header of `third_party/qrcodegen/qrcodegen.*`.

## 20. Update 3.4.0 — custom character-spacing step & matching QR dialog

- **Spacing options…** (in the **Character spacing** group, with **Show all tools** on): opens a dialog to set separate **condense** and **expand** steps applied on each ◀ or ▶ click.
  - Defaults to **0.1 pt** for both; accepts **0.05 to 2.0 pt** (e.g. `0.2`, `0,3`, `0.5`); invalid or out-of-range values show an error and keep the dialog open.
  - Saved immediately to registry `HKCU\Software\BeSuaIT\Gotchu\CharSpacingStepCondense` and `CharSpacingStepExpand` for future Word sessions; **Cancel** changes nothing.
  - Limits remain **–1.5 pt** to **+3 pt**; **Fit paragraphs** still searches in 0.1 pt steps.
  - **⬤** always resets character spacing to 0 pt (Normal). When a selection mixes spacing values, the first click starts from 0 pt.
- **Insert QR code dialog rebuilt in the Fluent style:** dark green header + logo + subtitle, cream background, footer buttons **Insert QR code** / **Cancel**, framed input with selected text — matching **Read amount**, **About**, **Check for updates**… The current selection is pre-filled (up to 600 characters).
- New UI screenshots (Vietnamese + English), User guide, Rules & limits, README and all 4 offline PDFs were updated; QR codes still use `qrcodegen` (MIT).

![Insert QR code dialog in the matching Fluent style: green header, logo, content field, Insert QR code / Cancel footer](screenshots/en/qr-dialog.png){width=58%}

![Character spacing options dialog: condense and expand step per click, default 0.1 pt](screenshots/en/spacing-options.png){width=58%}

## 21. Links

- Project & releases: <https://github.com/BeSuaIT/gotchu>
- Releases: <https://github.com/BeSuaIT/gotchu/releases>
- Rules & limits: `docs/QUY-TAC.en.md` (and the embedded **Rules & limits** PDF)
- This guide: `docs/HUONG-DAN-SU-DUNG.en.md` (and the embedded **User guide** PDF)
- Install & troubleshooting (Vietnamese): `docs/CAI-DAT.md`
- Architecture & tests (Vietnamese): `docs/KIEN-TRUC.md`
- Report an issue: **Info → Report an issue…** or <https://github.com/BeSuaIT/gotchu/issues>

Gọt Chữ © 2026 Bé Sữa (BeSuaIT). Adapted from viet-style © 2026 Sefxvn16. Tool inspiration: “Chuẩn hóa thể thức” by Nguyễn Ngọc Tiến (<https://ngoctien.id.vn/>). Released under CC BY-NC 4.0 (non-commercial).
