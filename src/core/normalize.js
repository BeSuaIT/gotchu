// @ts-check
/**
 * Bộ quy tắc ký tự và dấu câu của Gọt Chữ.
 *
 * Đây là phần thuần văn bản (không phụ thuộc Word, DOM hay mạng) để có thể
 * chạy trong task pane, trong trang demo và trong kiểm thử Node.
 *
 * Ba chuẩn:
 *  - general: Quy định chung V01–V05.
 *  - admin:   Quy định chung V01–V05 cho văn bản hành chính / hồ sơ dự án.
 *  - apa:     APA 7 (nháy cong, gạch en dash cho khoảng số; giữ `&`).
 */

/** @typedef {'general' | 'admin' | 'apa'} StandardId */

/**
 * @typedef {Object} Counts
 * @property {number} dash
 * @property {number} quote
 * @property {number} ampersand
 * @property {number} commaBeforeVa
 * @property {number} pageRange
 */

/** @typedef {{ text: string, counts: Counts }} NormalizeResult */

/** @returns {Counts} */
export function emptyCounts() {
  return { dash: 0, quote: 0, ampersand: 0, commaBeforeVa: 0, pageRange: 0 };
}

/**
 * @param {Counts} target
 * @param {Partial<Counts>} source
 * @returns {Counts}
 */
export function addCounts(target, source) {
  target.dash += source.dash ?? 0;
  target.quote += source.quote ?? 0;
  target.ampersand += source.ampersand ?? 0;
  target.commaBeforeVa += source.commaBeforeVa ?? 0;
  target.pageRange += source.pageRange ?? 0;
  return target;
}

/** @param {Counts} counts */
export function totalChanges(counts) {
  return (
    counts.dash +
    counts.quote +
    counts.ampersand +
    counts.commaBeforeVa +
    counts.pageRange
  );
}

/** Gạch dài, gạch en dash, dấu trừ và các biến thể gạch ngang cần đưa về `-`. */
const LONG_DASH_RE = /[\u2010-\u2015\u2212\uFE58\uFE63\uFF0D]/g;

/** @param {string} ch */
function isWordChar(ch) {
  return ch !== '' && /[\p{L}\p{N}]/u.test(ch);
}

/** @param {string} ch */
function isSpace(ch) {
  return /^\s$/u.test(ch);
}

/** Các ký tự mở thường đứng ngay trước một dấu mở nháy. */
const OPEN_BEFORE_RE = /[\s([{“‘\-–—\/]/u;

/** Các ký tự đóng / ngắt câu thường đứng ngay sau một dấu đóng nháy. */
const CLOSE_AFTER_RE = /[\s.,;:!?…)\]}”’]/u;

/**
 * V01 — chuẩn hóa gạch ngang dài về gạch nối ngắn U+002D.
 * @param {string} input
 */
export function normalizeDashes(input) {
  let count = 0;
  const text = input.replace(LONG_DASH_RE, () => {
    count += 1;
    return '-';
  });
  return { text, count };
}

/**
 * V02 + V05 — chuyển nháy thẳng thành nháy cong, xử lý trích lồng.
 * Apostrophe giữa từ tiếng Anh (client's, don't, students') được giữ nguyên.
 * @param {string} input
 */
export function normalizeQuotes(input) {
  let out = '';
  let count = 0;

  /** Đang ở trong một cặp nháy kép (hoặc cặp nháy đơn cấp ngoài đã đổi thành kép). */
  let doubleOpen = false;
  /** Đang ở trong nháy đơn lồng bên trong nháy kép. */
  let nestedSingleOpen = false;
  /** Cặp nháy kép hiện tại được mở bằng một dấu nháy đơn cấp ngoài. */
  let topSingle = false;

  for (let i = 0; i < input.length; i += 1) {
    const ch = input[i];
    const prev = i > 0 ? input[i - 1] : '';
    const next = i + 1 < input.length ? input[i + 1] : '';

    if (ch === '"') {
      const openBefore = prev === '' || OPEN_BEFORE_RE.test(prev);
      const closeAfter = next === '' || CLOSE_AFTER_RE.test(next);
      const looksOpen = openBefore && !closeAfter;
      const looksClose = prev !== '' && !isSpace(prev) && closeAfter;

      if (!doubleOpen) {
        if (looksClose && !openBefore) {
          // Nháy đóng lẻ khi chưa có nháy mở: vẫn đưa về dạng cong.
          out += '”';
        } else {
          out += '“';
          doubleOpen = true;
          nestedSingleOpen = false;
          topSingle = false;
        }
        count += 1;
        continue;
      }

      if (nestedSingleOpen) {
        // Trong lòng nháy đơn lồng, dấu kép được hiểu là đóng nháy đơn.
        out += looksOpen && !looksClose ? '‘' : '’';
        nestedSingleOpen = looksOpen && !looksClose;
        count += 1;
        continue;
      }

      if (looksOpen && !looksClose) {
        // Nháy kép lồng bên trong một nháy kép khác → nháy đơn cong.
        out += '‘';
        nestedSingleOpen = true;
        count += 1;
        continue;
      }

      out += '”';
      doubleOpen = false;
      topSingle = false;
      count += 1;
      continue;
    }

    if (ch === "'") {
      // Apostrophe trong từ: giữ nguyên ký tự thẳng theo quy tắc tiếng Anh.
      if (isWordChar(prev) && isWordChar(next)) {
        out += "'";
        continue;
      }

      // '90s, 'tis… : apostrophe đầu từ, không phải nháy trích dẫn.
      if (next !== '' && /[0-9]/.test(next) && (prev === '' || OPEN_BEFORE_RE.test(prev))) {
        out += "'";
        continue;
      }

      // 'n' trong "rock 'n' roll": cả hai dấu đều là apostrophe.
      if (
        /^[nN]$/.test(next) &&
        input[i + 2] === "'" &&
        (i + 3 >= input.length || !isWordChar(input[i + 3]))
      ) {
        out += "'";
        continue;
      }

      const openBefore = prev === '' || OPEN_BEFORE_RE.test(prev);
      const closeAfter = next === '' || CLOSE_AFTER_RE.test(next);
      const looksOpen = openBefore && next !== '' && !isSpace(next);
      const looksClose = prev !== '' && !isSpace(prev) && closeAfter;

      if (nestedSingleOpen) {
        if (looksClose || !looksOpen) {
          out += '’';
          nestedSingleOpen = false;
        } else {
          out += '‘';
        }
        count += 1;
        continue;
      }

      if (topSingle && doubleOpen) {
        if (looksClose || !looksOpen) {
          out += '”';
          doubleOpen = false;
          topSingle = false;
        } else {
          out += '‘';
          nestedSingleOpen = true;
        }
        count += 1;
        continue;
      }

      // Apostrophe sở hữu cuối từ (students') hoặc sau từ khi không có nháy đơn đang mở.
      if (isWordChar(prev) && !looksOpen) {
        out += "'";
        continue;
      }

      if (!doubleOpen) {
        if (looksClose && !looksOpen) {
          out += "'";
          continue;
        }
        // Cặp nháy đơn cấp ngoài → nháy kép cong (V02).
        out += '“';
        doubleOpen = true;
        topSingle = true;
        nestedSingleOpen = false;
        count += 1;
        continue;
      }

      // Đang trong nháy kép: nháy đơn mở trích lồng.
      if (looksOpen) {
        out += '‘';
        nestedSingleOpen = true;
        count += 1;
        continue;
      }

      out += "'";
      continue;
    }

    // Nháy cong đã có sẵn: chuẩn hóa trạng thái và cấp lồng nếu cần.
    if (ch === '“') {
      if (!doubleOpen) {
        out += '“';
        doubleOpen = true;
        topSingle = false;
        nestedSingleOpen = false;
      } else if (!nestedSingleOpen) {
        out += '‘';
        nestedSingleOpen = true;
        count += 1;
      } else {
        out += '‘';
      }
      continue;
    }

    if (ch === '”') {
      if (nestedSingleOpen) {
        out += '’';
        nestedSingleOpen = false;
        count += 1;
      } else {
        out += '”';
        doubleOpen = false;
        topSingle = false;
      }
      continue;
    }

    if (ch === '‘') {
      if (!doubleOpen) {
        out += '“';
        doubleOpen = true;
        topSingle = true;
        nestedSingleOpen = false;
        count += 1;
      } else {
        out += '‘';
        nestedSingleOpen = true;
      }
      continue;
    }

    if (ch === '’') {
      if (nestedSingleOpen) {
        out += '’';
        nestedSingleOpen = false;
      } else if (topSingle && doubleOpen) {
        out += '”';
        doubleOpen = false;
        topSingle = false;
      } else {
        out += '’';
      }
      continue;
    }

    out += ch;
  }

  return { text: out, count };
}

/**
 * Có nên giữ `&` vì đó là một phần tên riêng / từ viết tắt tiếng Anh?
 * Ví dụ giữ: R&D, AT&T, P&G, Johnson & Johnson, Apple & Google.
 * Ví dụ đổi: Sở Kế hoạch & Đầu tư, Nguyễn Văn A & Trần Thị B, Bộ NN & PTNT.
 * @param {string} text
 * @param {number} index
 */
function shouldKeepAmpersand(text, index) {
  const prev = index > 0 ? text[index - 1] : '';
  const next = index + 1 < text.length ? text[index + 1] : '';

  // Token dính liền kiểu R&D, P&G, AT&T, M&A, Q&A, URL ?a=1&b=2.
  if (/[A-Za-z0-9]/.test(prev) && /[A-Za-z0-9]/.test(next)) {
    return true;
  }

  const left = text
    .slice(0, index)
    .match(/(?<![\p{L}\p{N}])([A-Za-z][A-Za-z.'’-]*)\s*$/u);
  const right = text.slice(index + 1).match(/^\s*([A-Za-z][A-Za-z.'’-]*)(?![\p{L}\p{N}])/u);
  if (!left || !right) return false;

  const leftWord = left[1];
  const rightWord = right[1];
  const capitalised = (/** @type {string} */ w) => /^[A-Z]/.test(w);
  const mixedCase = (/** @type {string} */ w) => /[a-z]/.test(w);

  // Cả hai phía đều là từ Latin viết hoa đầu và ít nhất một từ không viết hoa toàn bộ
  // → gần như chắc chắn là tên riêng tiếng Anh (Johnson & Johnson, Apple & Google).
  return (
    capitalised(leftWord) &&
    capitalised(rightWord) &&
    (mixedCase(leftWord) || mixedCase(rightWord))
  );
}

/**
 * V03 — thay `&` bằng "và" trong phần tiếng Việt, giữ `&` trong tên tiếng Anh.
 * @param {string} input
 */
export function normalizeAmpersands(input) {
  if (!input.includes('&')) return { text: input, count: 0 };

  let out = '';
  let count = 0;

  for (let i = 0; i < input.length; i += 1) {
    const ch = input[i];
    if (ch !== '&' || shouldKeepAmpersand(input, i)) {
      out += ch;
      continue;
    }

    const prev = i > 0 ? input[i - 1] : '';
    const next = i + 1 < input.length ? input[i + 1] : '';
    const leftBoundary = prev === '' || OPEN_BEFORE_RE.test(prev);
    const rightBoundary =
      next === '' || /[\s)\]},.;:!?”’]/u.test(next) || /^[.,;:!?]$/.test(next);
    const atStart = input.slice(0, i).trim() === '';

    out +=
      (leftBoundary ? '' : ' ') +
      (atStart ? 'Và' : 'và') +
      (rightBoundary ? '' : ' ');
    count += 1;
  }

  return { text: out, count };
}

/** Dấu phẩy (và khoảng trắng) ngay trước "và" → chỉ còn một khoảng trắng. */
const COMMA_BEFORE_VA_RE = /,\s*[vV]à(?![\p{L}\p{N}])/gu;

/**
 * V04 — bỏ dấu phẩy trước "và": "A, B, và C" → "A, B và C".
 * @param {string} input
 */
export function normalizeCommaBeforeVa(input) {
  let count = 0;
  const text = input.replace(COMMA_BEFORE_VA_RE, () => {
    count += 1;
    return ' và';
  });
  return { text, count };
}

/**
 * APA 7 — khoảng số / khoảng trang dùng en dash, không có khoảng trắng.
 * Bỏ qua số điện thoại dạng 0901-234-567.
 * @param {string} input
 */
export function normalizeNumericRanges(input) {
  /** @type {Array<[number, number]>} */
  const protectedRanges = [];
  const phoneRe = /\b0\d{1,4}[- ]\d{3,4}[- ]\d{3,4}\b/g;
  for (const match of input.matchAll(phoneRe)) {
    if (match.index !== undefined) {
      protectedRanges.push([match.index, match.index + match[0].length]);
    }
  }

  let out = '';
  let lastIndex = 0;
  let count = 0;
  const rangeRe = /(\p{N})[ \t]*[-\u2013][ \t]*(\p{N})/gu;

  for (const match of input.matchAll(rangeRe)) {
    const start = match.index ?? 0;
    const end = start + match[0].length;
    const insideProtected = protectedRanges.some(
      ([from, to]) => start >= from && end <= to,
    );
    const replacement = `${match[1]}–${match[2]}`;
    if (insideProtected || match[0] === replacement) continue;

    out += input.slice(lastIndex, start) + replacement;
    lastIndex = end;
    count += 1;
  }

  out += input.slice(lastIndex);
  return { text: out, count };
}

/**
 * Chuẩn hóa một đoạn văn (một dòng / một paragraph) theo chuẩn đã chọn.
 * @param {string} input
 * @param {StandardId} standard
 * @returns {NormalizeResult}
 */
export function normalizeText(input, standard = 'general') {
  const counts = emptyCounts();
  if (!input) return { text: input ?? '', counts };

  let text = input;

  if (standard === 'apa') {
    const quotes = normalizeQuotes(text);
    text = quotes.text;
    counts.quote = quotes.count;

    const ranges = normalizeNumericRanges(text);
    text = ranges.text;
    counts.pageRange = ranges.count;

    return { text, counts };
  }

  const dashes = normalizeDashes(text);
  text = dashes.text;
  counts.dash = dashes.count;

  const ampersands = normalizeAmpersands(text);
  text = ampersands.text;
  counts.ampersand = ampersands.count;

  // V04 chạy sau V03 để "A, & B" cũng thành "A và B".
  const commas = normalizeCommaBeforeVa(text);
  text = commas.text;
  counts.commaBeforeVa = commas.count;

  const quotes = normalizeQuotes(text);
  text = quotes.text;
  counts.quote = quotes.count;

  return { text, counts };
}

/**
 * Chuẩn hóa văn bản nhiều dòng/đoạn. Mỗi dòng được xử lý độc lập để trạng thái
 * nháy không rò sang đoạn sau; ký tự xuống dòng được giữ nguyên.
 * @param {string} input
 * @param {StandardId} standard
 * @returns {NormalizeResult}
 */
export function normalizeBlock(input, standard = 'general') {
  const counts = emptyCounts();
  if (!input) return { text: input ?? '', counts };

  /** @type {string[]} */
  const lines = [];
  const lineRe = /([^\r\n]*)(\r\n|\r|\n|$)/g;
  let match;

  while ((match = lineRe.exec(input)) !== null) {
    const [, line, ending] = match;
    if (line === '' && ending === '') break;

    const result = normalizeText(line, standard);
    addCounts(counts, result.counts);
    lines.push(result.text + ending.replace(/\r\n|\r/g, '\n'));

    if (ending === '') break;
  }

  return { text: lines.join(''), counts };
}
