<div align="center">

<img src="assets/icon-128.png" width="104" alt="Gọt Chữ" />

# Gọt Chữ · gotchu

**Clean up Vietnamese spelling, punctuation and document layout — right on the Microsoft Word ribbon.**

[![License: CC BY-NC 4.0](https://img.shields.io/badge/License-CC%20BY--NC%204.0-lightgrey.svg)](LICENSE)
[![Download latest](https://img.shields.io/badge/Download-Latest-2ea44f?logo=github)](https://github.com/BeSuaIT/gotchu/releases/latest)
![Microsoft Word 2007–365](https://img.shields.io/badge/Microsoft%20Word-2007%E2%80%93365%20%C2%B7%2032%2F64--bit-2B579A?logo=microsoftword&logoColor=white)
![Windows 7+](https://img.shields.io/badge/Windows-7%2B-0078D4?logo=windows&logoColor=white)
![No .NET needed](https://img.shields.io/badge/No-.NET%20%2F%20VC%2B%2B%20Runtime-512BD4)
![Local processing](https://img.shields.io/badge/Data-Processed%20locally-1E5B45)

[Tiếng Việt](README.md) · English

[**Download & install**](#installation) · [**How to use**](#how-to-use) · [Full guide with screenshots (Vietnamese)](docs/HUONG-DAN-SU-DUNG.md) · [Report an issue](https://github.com/BeSuaIT/gotchu/issues)

</div>

---

## What does Gọt Chữ do?

Your document still has long dashes `–`, straight quotes `"…"`, `&` in the middle of a Vietnamese sentence, extra commas before “và”, or layout that does not follow Decree 30 / APA 7? **Gọt Chữ fixes it in a few clicks**, right inside Microsoft Word:

- **Vietnamese spelling & punctuation fixes:** long dashes → hyphens, straight quotes → curly quotes `“…”`, `&` → “và”, drop commas before “và”, nested quotes with `‘…’`… while **keeping** your bold, italic, fonts, colours and content.
- **One click to the right standard:** **Administrative (Decree 30/2020/NĐ-CP)**, **APA 7**, **General rules** or your own **Custom layout** — Gọt Chữ **auto-detects** the right standard, or you pick one.
- **Preview before you commit:** see what will be removed (red strikethrough), added (bold green) and every change Before → After. Not happy? Press **`Ctrl+Z`** once to undo the whole run.
- **Protect what must stay:** highlight a paragraph in yellow, bookmark it `gotchu_skip`, or add words/phrases to the **Protected terms** dictionary.
- **Batch normalize:** pick many `.docx` files or a whole folder; Gọt Chữ processes them one by one and reports every file (copies with `-gotchu` suffix or overwrite with confirmation).
- **APA 7 assistant:** build a **title page** from a form, get suggestions and assign **Heading 1–5**, **check the reference list** (ABC order, missing/year-mismatch citations — report only, never edits content).
- **Tools (3.1.0 → 3.3.0):** **Read amount** turns a selected amount into Vietnamese words and inserts it right after the number; **Tables & images** group: center tables/images, repeat table header rows, center/top-align cells, clean Excel paste, keep with next, highlight unfilled `...` placeholders; **Insert QR code** (3.5 cm inline image) from a URL or selected text.
- **One tidy Info menu & self-updates (3.2.0):** a single **Info** menu with Rules & limits, User guide (Vietnamese/English, opened in the current interface language), switch language, Check for updates…, Report an issue… and **About**. The installer checks both itself and the installed add-in: a newer installer blocks Install/Uninstall until you click **Update installer** (with **What's new**); inside Word, automatic updates download and replace the DLLs, ask you to save documents and close Word — on restart it confirms the successful update.
- **Ribbon grouped by task & many more tools (3.3.0):** the **Gọt Chữ** tab is now compact with four groups **Normalize · Check · Layout & page · Tools** and **Info**; tick **Show all tools** to reveal **Tables & images**, **Text & marks**, **Character spacing**, **View** and **Insert QR code**. Adds **Check formatting** (comments with how to fix, never edits content) + **Remove check comments**; **Page setup** (A4, Decree 30 margins); **Clean up layout** (national title/motto/issuing agency and recipients/signer into tables; fix line breaks & spaces); **Divider lines**; **Insert page numbers**; **Insert landscape/portrait page**; **Remove blank page**; **Font size 13/14/15**; **Tone marks** (oà/uý vs òa/úy); **i/y**; **Decimal comma**; **To Unicode** (.VnTime/VNI → Times New Roman); **Condense/expand**, **Fit paragraphs**; **View** toggles; **Insert QR code**.
- **Custom character-spacing step & matching QR dialog (3.4.0):** click **Character spacing → Spacing options…** to set the condense/expand step applied on each ◀ / ▶ click (default 0.1 pt, adjustable from 0.05 to 2.0 pt, e.g. 0.2 or 0.3); the **Insert QR code** dialog was rebuilt in the Fluent style (green header, logo, button footer) matching Read amount / About.
- **Easy & private:** **Vietnamese / English** interface, **offline PDF docs** inside the add-in (both Vietnamese and English), GitHub issue reporting made simple. Everything runs **on your machine**; no document content is ever sent anywhere.

## Installation

**Requirements:** Windows 7 SP1 or later · desktop Microsoft Word 2007–365 (32-bit or 64-bit) · **no** .NET, Visual C++ Runtime or Administrator rights needed.

1. Open the [**Releases**](https://github.com/BeSuaIT/gotchu/releases/latest) page and download **`Gotchu-Setup-3.4.0.exe`** (plus the `.sha256` file if you want to verify it).
2. Run `Gotchu-Setup-3.4.0.exe`. If Windows SmartScreen warns you (the installer is not code-signed), choose **More info → Run anyway**.
3. Pick **Tiếng Việt** or **English** in the top-right corner, close Word if it is open, then click **Install**.
4. When installation finishes, click **Open Word** right on the installer — every tool lives on **one “Gọt Chữ” tab** on the Word ribbon.

> **Self-update:** on start the installer compares both the installer version and the installed add-in version with the latest GitHub release. A newer installer blocks Install/Uninstall, shows **What's new** and requires clicking **Update installer** first (downloads to the same folder, deletes the old file, opens the new installer); only then does it check and offer **Update add-in**.

| Installer (Vietnamese) | Installer (English) |
| :---: | :---: |
| <img src="docs/screenshots/setup-vi.png" width="380" alt="Gọt Chữ 3.4.0 installer — Vietnamese, with Open Word button"> | <img src="docs/screenshots/setup-en.png" width="380" alt="Gọt Chữ 3.4.0 installer — English, with Open Word button"> |

**Silent install / lab deployment** (no Administrator, no UI):

```powershell
Start-Process .\Gotchu-Setup-3.4.0.exe -ArgumentList '/silent','/lang=vi' -Wait -PassThru   # or /lang=en
Start-Process .\Gotchu-Setup-3.4.0.exe -ArgumentList '/uninstall','/silent' -Wait -PassThru
```

Exit codes: `0` success · `1` install/uninstall error · `2` Word is running · `3` invalid arguments. You can also uninstall with the **Uninstall** button in the installer.

## How to use

After installation, open Word and click the **Gọt Chữ** tab on the ribbon:

<img src="docs/screenshots/en/ribbon-tab.png" width="860" alt="Gọt Chữ tab on the Word ribbon — Normalize, Check, Layout &amp; page, Tools groups plus Info menu">

| You want to… | Click… |
| --- | --- |
| Fix the whole document using the right standard (auto-detected) | **Quick normalize** |
| Only fix the selected text | Turn on **Selection only**, then click **Quick normalize** (or a standard button) |
| Apply one specific standard | **General rules** · **Decree 30 (Admin)** · **APA 7** |
| Preview, choose standard/scope/rules, save your own settings | **Options…** → adjust → **Preview** → **Apply** |
| Record every change as Word revisions (Accept/Reject) | Turn on **Track changes** |
| Normalize many `.docx` files at once | **Batch normalize…** |
| Reuse saved settings | **Apply preset** menu |
| APA 7 work (title page, headings, reference list check) | **APA 7 assistant…** |
| Check formatting issues (comments with how to fix) / remove comments | **Check formatting** · **Remove check comments** (**Check** group) |
| Page setup, clean up title/motto/agency and recipients/signer blocks, divider lines, page numbers, landscape/portrait pages, remove blank page | **Layout & page** group |
| Read an amount in words / center tables, images, repeat header rows, clean Excel paste, insert a QR code… | **Read amount** (**Tools** group); tick **Show all tools** to reveal **Tables & images**, **Text & marks**, **Character spacing**, **View** and **Insert QR code** |
| Font size 13/14/15, tone marks, i/y, decimal comma, To Unicode (.VnTime/VNI), condense/expand, fit paragraphs | Tick **Show all tools** → **Text & marks** · **Character spacing**; click **Spacing options…** to change the per-click step (default 0.1 pt) |
| Read the rules, guide (current language), switch language, check for updates, report an issue, see version | **Info** menu (**Info** group) |

- **First time?** Click **Preview** in **Options…** to see exactly what will change before you click **Apply**.
- **Skip a paragraph:** highlight it in yellow (or bookmark it `gotchu_skip`) — Gọt Chữ leaves it untouched.
- **Not happy?** Press **`Ctrl+Z`** once to restore everything (Word 2010 and later). For important documents, save a copy first (`Ctrl+S`).

## Screenshots

| **Options & Preview** — coloured preview | **Read amount** (3.1.0) |
| :---: | :---: |
| <img src="docs/screenshots/options-preview.png" width="440" alt="Options & Preview dialog with coloured change preview"> | <img src="docs/screenshots/money-reader.png" width="360" alt="Read amount dialog — prefilled from selection, reading preview, tu/le/ngan options"> |

| **Options & Preview** — tabs & controls | **Change details** — Before → After |
| :---: | :---: |
| <img src="docs/screenshots/options.png" width="440" alt="Options & Preview dialog — settings column, preset bar, 5 preview tabs"> | <img src="docs/screenshots/options-details.png" width="440" alt="Change details tab listing each change Before → After by paragraph with rule labels"> |

| **Custom layout** — paper, margins, font, spacing, page numbers | **Batch normalize** — many `.docx` files |
| :---: | :---: |
| <img src="docs/screenshots/options-custom.png" width="440" alt="Custom layout tab in Options & Preview"> | <img src="docs/screenshots/batch.png" width="440" alt="Batch normalize dialog with .docx file list and per-file report"> |

| **APA 7 assistant** — title page | Heading 1–5 | Reference list check |
| :---: | :---: | :---: |
| <img src="docs/screenshots/apa-titlepage.png" width="280" alt="APA 7 assistant — Title page tab"> | <img src="docs/screenshots/apa-headings.png" width="280" alt="APA 7 assistant — Assign Heading 1–5 tab"> | <img src="docs/screenshots/apa-references.png" width="280" alt="APA 7 assistant — Reference list tab"> |

| Result — Administrative (Decree 30) | Result — General rules | Result — APA 7 |
| :---: | :---: | :---: |
| <img src="docs/screenshots/result-admin.png" width="250" alt="Result dialog — Administrative (Decree 30)"> | <img src="docs/screenshots/result-general.png" width="250" alt="Result dialog — General rules"> | <img src="docs/screenshots/result-apa.png" width="250" alt="Result dialog — APA 7"> |

| **Check for updates** — downloads & installs with changelog | **About** |
| :---: | :---: |
| <img src="docs/screenshots/en/update-check.png" width="400" alt="Check for updates dialog with What's new and Update now button"> | <img src="docs/screenshots/en/about.png" width="330" alt="About dialog"> |

| **Report an issue…** | Installer sees a newer version — install blocked until updated |
| :---: | :---: |
| <img src="docs/screenshots/en/report-form.png" width="360" alt="Report an issue dialog to GitHub"> | <img src="docs/screenshots/en/setup-update.png" width="400" alt="Installer showing What's new and Update installer"> |

| **Gọt Chữ tab — Show all tools on** | **Info menu** |
| :---: | :---: |
| <img src="docs/screenshots/en/ribbon-full.png" width="640" alt="Gọt Chữ tab with Show all tools on: Tables &amp; images, Text &amp; marks, Character spacing, View and Insert QR code"> | <img src="docs/screenshots/en/info-menu.png" width="300" alt="Info menu: Rules &amp; limits, User guide, Tiếng Việt/English, Check for updates, Report an issue, About"> |

| **Insert QR code** — matching Fluent dialog | **Character spacing options** — custom step per click |
| :---: | :---: |
| <img src="docs/screenshots/en/qr-dialog.png" width="360" alt="Insert QR code dialog: green header, logo, content field, Insert QR code and Cancel buttons"> | <img src="docs/screenshots/en/spacing-options.png" width="360" alt="Character spacing options dialog: condense and expand step per click, default 0.1 pt"> |

More step-by-step screenshots (in Vietnamese) are in the [**User guide**](docs/HUONG-DAN-SU-DUNG.md) — also the offline PDF opened from **User guide** in Word.

## Quick notes

- Runs on **Word 2007–365** (32-bit & 64-bit). **Word 2007** cannot group the run into a single `Ctrl+Z` step — the Result dialog tells you.
- Documents with **unaccepted Track Changes**: Accept/Reject them on the **Review** tab before running.
- Gọt Chữ **never invents content**; tools that edit the document (APA 7 assistant, Clean up layout, Divider lines, Page setup, Text & marks…) only run when you click them, each is grouped as one undo step and reports its result.
- **Privacy:** no document content leaves your PC. Only when automatic update checks are on does the add-in read the latest release metadata from `api.github.com` (at most once every 24 hours) and — when a newer version exists — download the installer from GitHub (SHA-256 verified) to update the DLLs; the report dialog only opens a prefilled GitHub page, and data is sent only when you click **Submit new issue**.

## Detailed docs (for those who want to dig deeper)

| Document | Content |
| --- | --- |
| [**User guide**](docs/HUONG-DAN-SU-DUNG.md) (Vietnamese) | Step by step **with screenshots**: installing, every group of buttons, Check formatting, layout/page, text & marks, Options & Preview, presets, Batch normalize, APA 7 assistant, Read amount, Insert QR code, the Info menu, updates, troubleshooting. Also the offline PDF inside the add-in. |
| [User guide (English)](docs/HUONG-DAN-SU-DUNG.en.md) | The same guide in English with English UI screenshots (also the embedded English PDF). |
| [**Rules & limits**](docs/QUY-TAC.md) (Vietnamese) | Every rule in detail (V01–V10, Decree 30, APA 7, Custom layout, Tools) and what Gọt Chữ **deliberately does not** do. Also the offline PDF inside the add-in. |
| [Rules & limits (English)](docs/QUY-TAC.en.md) | English translation of the rules reference (also the embedded English PDF). |
| [Install & troubleshooting](docs/CAI-DAT.md) (Vietnamese) | What the installer writes, silent install, fallback script install, troubleshooting table. |
| [Architecture & tests](docs/KIEN-TRUC.md) (Vietnamese) | For the technically curious: C++/Win32 architecture, build, test and release process. |
| [CHANGELOG](CHANGELOG.md) | Version history (Vietnamese). |
| [skill/](skill/) | A standalone Markdown writing skill for AI assistants drafting and reviewing Vietnamese documents. |

## License & credits

- **Gọt Chữ** © 2026 **Bé Sữa (BeSuaIT)** — https://github.com/BeSuaIT
- Adapted from **viet-style** © 2026 **Sefxvn16** — https://github.com/sefxvn16/viet-style (CC BY-NC 4.0), modified.
- Inspiration for the tools (**Read amount**, **Tables & images**, **Check formatting**, layout/page, text & marks, view…) and the task-grouped ribbon layout, plus the use of Word's own ribbon icons: add-in **“Chuẩn hóa thể thức”** by **Nguyễn Ngọc Tiến** (@tiennn.ict) — https://ngoctien.id.vn/ · https://ngoctien.ng/chuan-hoa-the-thuc (Apache-2.0). Gọt Chữ is an independent C++/Win32 implementation and does not copy the original add-in's VBA code or assets; the credit appears in the installer footer, `NOTICE.md` and the docs.
- QR codes use the open-source **qrcodegen** library by Project Nayuki (MIT License) — https://github.com/nayuki/QR-Code-generator; the MIT licence text is at the top of `third_party/qrcodegen/qrcodegen.*`.
- Released under **CC BY-NC 4.0** (non-commercial). See [`LICENSE`](LICENSE) and [`NOTICE.md`](NOTICE.md).

When sharing or using Gọt Chữ in articles, courses or videos, please keep this attribution:

> Gọt Chữ © 2026 Bé Sữa (BeSuaIT) — https://github.com/BeSuaIT/gotchu. Adapted from viet-style © 2026 Sefxvn16. CC BY-NC 4.0; modified.

Contributions are welcome! Please read [`CONTRIBUTING.md`](CONTRIBUTING.md) first.
