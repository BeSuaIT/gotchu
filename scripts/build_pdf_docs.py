#!/usr/bin/env python3
"""Dựng PDF tài liệu offline nhúng trong add-in từ Markdown (Edge headless).

Chạy tại thư mục gốc repo:
    python scripts\\build_pdf_docs.py

Đầu ra:
    assets/docs/quy-tac.pdf            <- docs/QUY-TAC.md
    assets/docs/huong-dan-su-dung.pdf  <- docs/HUONG-DAN-SU-DUNG.md
"""
from __future__ import annotations

import html
import os
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DOCS = [
    (ROOT / "docs" / "QUY-TAC.md", ROOT / "assets" / "docs" / "quy-tac.pdf"),
    (ROOT / "docs" / "HUONG-DAN-SU-DUNG.md", ROOT / "assets" / "docs" / "huong-dan-su-dung.pdf"),
    (ROOT / "docs" / "QUY-TAC.en.md", ROOT / "assets" / "docs" / "quy-tac-en.pdf"),
    (ROOT / "docs" / "HUONG-DAN-SU-DUNG.en.md", ROOT / "assets" / "docs" / "huong-dan-su-dung-en.pdf"),
]

CSS = """
@page { size: A4; margin: 17mm 15mm 18mm 15mm; }
* { box-sizing: border-box; }
html { -webkit-print-color-adjust: exact; print-color-adjust: exact; }
body {
  font-family: "Segoe UI", "Arial", "Helvetica", sans-serif;
  font-size: 10.2pt; line-height: 1.5; color: #1f2933; margin: 0;
}
h1 { font-size: 21pt; line-height: 1.25; color: #14532d; margin: 0 0 0.6em;
     padding-bottom: 0.35em; border-bottom: 2pt solid #2e7d52; break-after: avoid; }
h2 { font-size: 14.5pt; line-height: 1.3; color: #166534; margin: 1.35em 0 0.45em;
     padding-bottom: 0.2em; border-bottom: 0.8pt solid #c8d6cc; break-after: avoid; }
h3 { font-size: 12pt; line-height: 1.35; color: #1f4d36; margin: 1.1em 0 0.35em; break-after: avoid; }
h4 { font-size: 10.8pt; color: #254b38; margin: 1em 0 0.3em; break-after: avoid; }
h5, h6 { font-size: 10.2pt; color: #2f5a42; margin: 0.8em 0 0.25em; break-after: avoid; }
p { margin: 0.45em 0 0.65em; orphans: 2; widows: 2; }
a { color: #1d4ed8; text-decoration: none; }
strong { color: #111827; }
code {
  font-family: "Consolas", "Courier New", monospace; font-size: 9pt;
  background: #eef3ef; color: #173b29; padding: 0.5pt 2.5pt; border-radius: 2pt;
  overflow-wrap: anywhere;
}
pre {
  background: #f5f8f6; border: 0.8pt solid #d5dfd8; border-radius: 3pt;
  padding: 7pt 9pt; margin: 0.6em 0 0.8em; white-space: pre-wrap;
  overflow-wrap: anywhere; break-inside: avoid;
}
pre code { background: transparent; padding: 0; font-size: 8.8pt; color: #1f2933; }
ul, ol { margin: 0.35em 0 0.65em; padding-left: 1.35em; }
li { margin: 0.18em 0; }
li > ul, li > ol { margin-top: 0.15em; margin-bottom: 0.2em; }
blockquote {
  margin: 0.6em 0 0.75em; padding: 5pt 9pt; border-left: 3pt solid #2e7d52;
  background: #f2f7f3; color: #334155; break-inside: avoid;
}
blockquote p { margin: 0.25em 0; }
hr { border: 0; border-top: 0.8pt solid #cbd5e1; margin: 1em 0; }
table {
  width: 100%; border-collapse: collapse; margin: 0.55em 0 0.9em;
  font-size: 9pt; line-height: 1.4;
}
thead { display: table-header-group; }
tr { break-inside: avoid; }
th, td { border: 0.6pt solid #b9c7bd; padding: 3.5pt 5pt; vertical-align: top; text-align: left; }
th { background: #e6efe8; color: #14532d; font-weight: 600; }
tbody tr:nth-child(even) td { background: #fafcfb; }
td code, th code { font-size: 8.4pt; }
figure.docfig { margin: 0.7em 0 0.95em; text-align: center; break-inside: avoid; }
figure.docfig img, img.inline-img {
  max-width: 100%; height: auto; border: 0.8pt solid #cbd5e1; border-radius: 3pt;
}
figure.docfig figcaption { font-size: 8.6pt; color: #475569; margin-top: 0.3em; line-height: 1.35; }
p.standalone-img { text-align: center; margin: 0.6em 0 0.8em; break-inside: avoid; }
"""


def slugify(text: str) -> str:
    text = re.sub(r"<[^>]+>", "", text).lower()
    text = re.sub(r"[^\w\s-]", "", text, flags=re.UNICODE)
    return re.sub(r"[\s_-]+", "-", text).strip("-") or "muc"


def split_table_row(line: str) -> list[str]:
    s = line.strip()
    if s.startswith("|"):
        s = s[1:]
    if s.endswith("|"):
        s = s[:-1]
    return [c.strip() for c in s.split("|")]


def resolve_image(src: str, img_base: Path | None) -> Path | None:
    if not src or not img_base:
        return None
    if src.startswith("file://"):
        return Path(src[7:])
    p = Path(src)
    if not p.is_absolute():
        p = img_base / p
    try:
        p = p.resolve()
    except OSError:
        return None
    return p if p.is_file() else None


def inline_markdown(text: str, img_base: Path | None = None) -> str:
    tokens: list[str] = []

    def stash(value: str) -> str:
        tokens.append(value)
        return f"\x01{len(tokens) - 1}\x02"

    # Code spans first
    text = re.sub(r"`([^`]+)`", lambda m: stash("<code>" + html.escape(m.group(1)) + "</code>"), text)

    # Inline images: embed local image when the file exists, otherwise keep the alt text.
    def img_repl(m: re.Match) -> str:
        alt = m.group(1)
        src = m.group(2).strip()
        p = resolve_image(src, img_base)
        if p:
            return stash(f'<img class="inline-img" src="{html.escape(p.as_uri(), quote=True)}" alt="{html.escape(alt, quote=True)}">')
        return stash("<em>[Hình: " + html.escape(alt) + "]</em>")

    text = re.sub(r"!\[([^\]]*)\]\(([^)]+)\)", img_repl, text)
    # Markdown links
    def link_repl(m: re.Match) -> str:
        label = m.group(1)
        url = m.group(2).strip()
        if url.startswith("<") and url.endswith(">"):
            url = url[1:-1]
        if url.startswith("http://") or url.startswith("https://"):
            return stash(f'<a href="{html.escape(url, quote=True)}">{html.escape(label)}</a>')
        return stash(html.escape(label))

    text = re.sub(r"\[([^\]]+)\]\(([^)]+)\)", link_repl, text)
    # Autolinks <https://...>
    text = re.sub(r"<(https?://[^>\s]+)>", lambda m: stash(f'<a href="{html.escape(m.group(1), quote=True)}">{html.escape(m.group(1))}</a>'), text)

    text = html.escape(text)
    # Inline formatting
    text = re.sub(r"\*\*(.+?)\*\*", r"<strong>\1</strong>", text)
    text = re.sub(r"__(.+?)__", r"<strong>\1</strong>", text)
    text = re.sub(r"(?<!\*)\*([^*\n]+)\*(?!\*)", r"<em>\1</em>", text)
    text = re.sub(r"(?<!\w)_([^_\n]+)_(?!\w)", r"<em>\1</em>", text)
    text = re.sub(r"~~(.+?)~~", r"<del>\1</del>", text)

    def restore(m: re.Match) -> str:
        return tokens[int(m.group(1))]

    # Tokens may contain other tokens? code inside link label etc. Restore until stable.
    for _ in range(3):
        new = re.sub(r"\x01(\d+)\x02", restore, text)
        if new == text:
            break
        text = new
    return text


LIST_RE = re.compile(r"^(\s*)([-*+]|\d+[.)])\s+(.*)$")


def is_table_sep(line: str) -> bool:
    s = line.strip()
    if "|" not in s:
        return False
    cells = split_table_row(s)
    return all(re.fullmatch(r":?-{2,}:?", c.replace(" ", "")) is not None for c in cells if c) and bool(cells)


def convert_markdown(md: str, img_base: Path | None = None) -> str:
    lines = md.replace("\r\n", "\n").replace("\r", "\n").split("\n")
    out: list[str] = []
    i = 0
    n = len(lines)
    heading_counts: dict[str, int] = {}

    while i < n:
        line = lines[i]
        stripped = line.strip()

        # Standalone image line -> figure with caption; optional {width=NN%}
        im = re.fullmatch(r"!\[([^\]]*)\]\(([^)]+)\)\s*(?:\{width=(\d+)%\})?", stripped)
        if im:
            alt = im.group(1)
            src = im.group(2).strip()
            width_pct = im.group(3)
            p = resolve_image(src, img_base)
            if p:
                style = f' style="width:{int(width_pct)}%"' if width_pct else ""
                cap = f"<figcaption>{html.escape(alt)}</figcaption>" if alt else ""
                out.append(f'<figure class="docfig"><img src="{html.escape(p.as_uri(), quote=True)}" alt="{html.escape(alt, quote=True)}"{style}>{cap}</figure>')
            else:
                out.append("<p><em>[Hình: " + html.escape(alt) + "]</em></p>")
            i += 1
            continue

        # Fenced code block
        if stripped.startswith("```") or stripped.startswith("~~~"):
            fence = stripped[:3]
            i += 1
            code_lines = []
            while i < n and not lines[i].strip().startswith(fence):
                code_lines.append(lines[i])
                i += 1
            if i < n:
                i += 1
            out.append("<pre><code>" + html.escape("\n".join(code_lines)) + "</code></pre>")
            continue

        if not stripped:
            i += 1
            continue

        # Heading
        m = re.match(r"^(#{1,6})\s+(.*?)\s*#*\s*$", stripped)
        if m:
            level = len(m.group(1))
            inner = inline_markdown(m.group(2), img_base)
            base = slugify(m.group(2))
            count = heading_counts.get(base, 0)
            heading_counts[base] = count + 1
            anchor = base if count == 0 else f"{base}-{count}"
            out.append(f'<h{level} id="{anchor}">{inner}</h{level}>')
            i += 1
            continue

        # Horizontal rule
        if re.fullmatch(r"(\*\s*){3,}|(-\s*){3,}|(_\s*){3,}", stripped):
            out.append("<hr>")
            i += 1
            continue

        # Table
        if "|" in line and i + 1 < n and is_table_sep(lines[i + 1]):
            header = split_table_row(line)
            i += 2
            rows: list[list[str]] = []
            while i < n and lines[i].strip() and "|" in lines[i]:
                rows.append(split_table_row(lines[i]))
                i += 1
            html_parts = ["<table><thead><tr>"]
            for cell in header:
                html_parts.append("<th>" + inline_markdown(cell, img_base) + "</th>")
            html_parts.append("</tr></thead><tbody>")
            for row in rows:
                html_parts.append("<tr>")
                for cell in row:
                    html_parts.append("<td>" + inline_markdown(cell, img_base) + "</td>")
                html_parts.append("</tr>")
            html_parts.append("</tbody></table>")
            out.append("".join(html_parts))
            continue

        # Blockquote
        if stripped.startswith(">"):
            quote_lines = []
            while i < n and lines[i].strip().startswith(">"):
                q = re.sub(r"^\s*>\s?", "", lines[i])
                quote_lines.append(q)
                i += 1
            inner = convert_markdown("\n".join(quote_lines), img_base)
            out.append("<blockquote>" + inner + "</blockquote>")
            continue

        # Lists (nested by indentation)
        if LIST_RE.match(line):
            stack: list[tuple[int, str]] = []  # (indent, tag)
            parts: list[str] = []
            while i < n:
                lm = LIST_RE.match(lines[i])
                if not lm:
                    if lines[i].strip() and stack and (lines[i].startswith(" ") or lines[i].startswith("\t")):
                        # Continuation line of the current list item
                        parts.append(" " + inline_markdown(lines[i].strip(), img_base))
                        i += 1
                        continue
                    break
                indent = len(lm.group(1).replace("\t", "    "))
                marker = lm.group(2)
                tag = "ol" if marker[0].isdigit() else "ul"
                content = inline_markdown(lm.group(3).strip(), img_base)
                if not stack:
                    parts.append(f"<{tag}>")
                    stack.append((indent, tag))
                else:
                    while len(stack) > 1 and indent < stack[-1][0]:
                        _, top_tag = stack.pop()
                        parts.append(f"</li></{top_tag}>")
                    if indent > stack[-1][0]:
                        parts.append(f"<{tag}>")
                        stack.append((indent, tag))
                    elif stack[-1][1] != tag:
                        _, old_tag = stack.pop()
                        parts.append(f"</li></{old_tag}>")
                        if stack and indent == stack[-1][0]:
                            # Đổi kiểu danh sách cùng cấp: mở danh sách mới sau khi đóng danh sách cũ.
                            pass
                        parts.append(f"<{tag}>")
                        stack.append((indent, tag))
                    else:
                        parts.append("</li>")
                parts.append("<li>" + content)
                i += 1
            while stack:
                _, top_tag = stack.pop()
                parts.append(f"</li></{top_tag}>")
            out.append("".join(parts))
            continue

        # Paragraph: join consecutive plain lines
        para_lines = [line.strip()]
        i += 1
        while i < n:
            nxt = lines[i]
            nxt_s = nxt.strip()
            if not nxt_s or nxt_s.startswith("#") or nxt_s.startswith(">") or LIST_RE.match(nxt) or nxt_s.startswith("```") or nxt_s.startswith("~~~") or re.fullmatch(r"(\*\s*){3,}|(-\s*){3,}|(_\s*){3,}", nxt_s):
                break
            if "|" in nxt and i + 1 < n and is_table_sep(lines[i + 1]):
                break
            para_lines.append(nxt_s)
            i += 1
        out.append("<p>" + inline_markdown(" ".join(para_lines), img_base) + "</p>")

    return "\n".join(out)


def make_html(md: str, title: str, img_base: Path | None = None) -> str:
    body = convert_markdown(md, img_base)
    return f"""<!DOCTYPE html>
<html lang="vi">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>{html.escape(title)}</title>
<style>{CSS}</style>
</head>
<body>
{body}
</body>
</html>
"""


def find_edge() -> str:
    candidates = [
        os.environ.get("GOTCHU_EDGE", ""),
        r"C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe",
        r"C:\Program Files\Microsoft\Edge\Application\msedge.exe",
        r"C:\Program Files\Google\Chrome\Application\chrome.exe",
        r"C:\Program Files (x86)\Google\Chrome\Application\chrome.exe",
    ]
    for candidate in candidates:
        if candidate and Path(candidate).is_file():
            return candidate
    raise RuntimeError("Không tìm thấy Microsoft Edge hoặc Google Chrome để dựng PDF.")


def build_pdf(edge: str, html_text: str, out_pdf: Path, title: str) -> None:
    out_pdf.parent.mkdir(parents=True, exist_ok=True)
    tmpdir = Path(tempfile.mkdtemp(prefix="gotchu-pdf-"))
    html_path = tmpdir / "doc.html"
    profile_dir = tmpdir / "profile"
    html_path.write_text(html_text, encoding="utf-8")
    try:
        cmd = [
            edge,
            "--headless=new",
            "--disable-gpu",
            "--no-first-run",
            "--no-default-browser-check",
            "--disable-extensions",
            "--disable-background-networking",
            "--disable-component-update",
            "--disable-sync",
            "--metrics-recording-only",
            "--mute-audio",
            f"--user-data-dir={profile_dir}",
            "--no-pdf-header-footer",
            "--print-to-pdf-no-header",
            f"--print-to-pdf={out_pdf}",
            html_path.as_uri(),
        ]
        proc = subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=120)
        log = proc.stdout.decode("utf-8", errors="replace")
        if proc.returncode != 0 or not out_pdf.exists() or out_pdf.stat().st_size < 4096:
            raise RuntimeError(f"Edge không tạo được PDF {out_pdf} (mã {proc.returncode}):\n{log[-2000:]}")
        data = out_pdf.read_bytes()[:5]
        if data != b"%PDF-":
            raise RuntimeError(f"Tệp {out_pdf} không phải PDF hợp lệ.")
        print(f"  OK {out_pdf.relative_to(ROOT)} ({out_pdf.stat().st_size:,} bytes) <- {title}")
    finally:
        shutil.rmtree(tmpdir, ignore_errors=True)


def main() -> int:
    edge = find_edge()
    for md_path, pdf_path in DOCS:
        if not md_path.is_file():
            print(f"Thiếu tài liệu nguồn: {md_path}", file=sys.stderr)
            return 1
        md = md_path.read_text(encoding="utf-8")
        html_text = make_html(md, md_path.stem, md_path.parent)
        build_pdf(edge, html_text, pdf_path, md_path.name)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
