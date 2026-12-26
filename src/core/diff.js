// @ts-check
/**
 * So khớp ký tự giữa văn bản cũ và văn bản đã chuẩn hóa (Myers diff), rồi phân
 * bổ thay đổi về từng run của Word. Nhờ vậy chỉ run nào thật sự đổi mới bị ghi
 * lại; định dạng in đậm/nghiêng của các run khác được giữ nguyên.
 */

/** @typedef {{ start: number, end: number, text: string }} Hunk */
/** @typedef {{ op: 'equal' | 'delete' | 'insert', ch: string }} DiffOp */

/**
 * @param {Int32Array[]} trace
 * @param {string} oldText
 * @param {string} newText
 * @param {number} n
 * @param {number} m
 * @param {number} offset
 * @returns {DiffOp[]}
 */
function backtrack(trace, oldText, newText, n, m, offset) {
  let x = n;
  let y = m;
  /** @type {DiffOp[]} */
  const reversed = [];

  for (let d = trace.length - 1; d > 0; d -= 1) {
    const v = trace[d];
    const k = x - y;
    /** @type {number} */
    let prevK;
    if (k === -d || (k !== d && v[offset + k - 1] < v[offset + k + 1])) {
      prevK = k + 1;
    } else {
      prevK = k - 1;
    }
    const prevX = v[offset + prevK];
    const prevY = prevX - prevK;

    while (x > prevX && y > prevY) {
      reversed.push({ op: 'equal', ch: oldText[x - 1] });
      x -= 1;
      y -= 1;
    }

    if (x === prevX) {
      reversed.push({ op: 'insert', ch: newText[y - 1] });
      y -= 1;
    } else {
      reversed.push({ op: 'delete', ch: oldText[x - 1] });
      x -= 1;
    }
  }

  while (x > 0 && y > 0) {
    reversed.push({ op: 'equal', ch: oldText[x - 1] });
    x -= 1;
    y -= 1;
  }
  while (x > 0) {
    reversed.push({ op: 'delete', ch: oldText[x - 1] });
    x -= 1;
  }
  while (y > 0) {
    reversed.push({ op: 'insert', ch: newText[y - 1] });
    y -= 1;
  }

  return reversed.reverse();
}

/**
 * @param {string} oldText
 * @param {string} newText
 * @returns {DiffOp[]}
 */
export function diffOps(oldText, newText) {
  const n = oldText.length;
  const m = newText.length;
  if (oldText === newText) {
    return Array.from(oldText, (ch) => ({ op: /** @type {const} */ ('equal'), ch }));
  }

  const max = n + m;
  const offset = max + 1;
  const size = 2 * max + 3;
  const v = new Int32Array(size);
  v[offset + 1] = 0;
  /** @type {Int32Array[]} */
  const trace = [];

  for (let d = 0; d <= max; d += 1) {
    trace.push(v.slice());
    for (let k = -d; k <= d; k += 2) {
      let x;
      if (k === -d || (k !== d && v[offset + k - 1] < v[offset + k + 1])) {
        x = v[offset + k + 1];
      } else {
        x = v[offset + k - 1] + 1;
      }
      let y = x - k;
      while (x < n && y < m && oldText.charCodeAt(x) === newText.charCodeAt(y)) {
        x += 1;
        y += 1;
      }
      v[offset + k] = x;
      if (x >= n && y >= m) {
        return backtrack(trace, oldText, newText, n, m, offset);
      }
    }
  }

  return [];
}

/**
 * Gom các thay đổi liên tiếp thành hunk: thay `oldText[start..end)` bằng `text`.
 * @param {string} oldText
 * @param {string} newText
 * @returns {Hunk[]}
 */
export function diffHunks(oldText, newText) {
  if (oldText === newText) return [];

  const ops = diffOps(oldText, newText);
  /** @type {Hunk[]} */
  const hunks = [];
  /** @type {Hunk | null} */
  let current = null;
  let oldIndex = 0;

  for (const op of ops) {
    if (op.op === 'equal') {
      if (current) {
        hunks.push(current);
        current = null;
      }
      oldIndex += 1;
    } else if (op.op === 'delete') {
      if (!current) current = { start: oldIndex, end: oldIndex, text: '' };
      oldIndex += 1;
      current.end = oldIndex;
    } else {
      if (!current) current = { start: oldIndex, end: oldIndex, text: '' };
      current.text += op.ch;
    }
  }
  if (current) hunks.push(current);
  return hunks;
}

/**
 * Áp các hunk lên mảng text của các run, giữ nguyên ranh giới run nhiều nhất có
 * thể. Văn bản chèn vào một hunk nằm ở run chứa ký tự đầu tiên của hunk.
 * @param {string[]} runTexts
 * @param {Hunk[]} hunks
 * @returns {string[]}
 */
export function applyHunksToRuns(runTexts, hunks) {
  if (hunks.length === 0) return [...runTexts];

  /** @type {number[]} */
  const starts = [];
  let total = 0;
  for (const text of runTexts) {
    starts.push(total);
    total += text.length;
  }

  return runTexts.map((oldRun, runIndex) => {
    const s = starts[runIndex];
    const e = s + oldRun.length;
    if (s === e) return oldRun;

    let out = '';
    let pos = s;

    for (const hunk of hunks) {
      if (hunk.start === hunk.end) {
        // Chèn thuần túy (hiếm khi xảy ra với bộ quy tắc hiện tại).
        const isTarget =
          (hunk.start >= s && hunk.start < e) || (hunk.start === total && e === total);
        if (isTarget && hunk.start >= pos) {
          out += oldRun.slice(pos - s, hunk.start - s) + hunk.text;
          pos = hunk.start;
        }
        continue;
      }

      if (hunk.end <= s || hunk.start >= e) continue;

      const overlapStart = Math.max(hunk.start, s);
      const overlapEnd = Math.min(hunk.end, e);
      if (overlapStart < pos) continue;

      out += oldRun.slice(pos - s, overlapStart - s);
      if (hunk.start >= s && hunk.start < e) out += hunk.text;
      pos = overlapEnd;
    }

    out += oldRun.slice(pos - s, e - s);
    return out;
  });
}

/**
 * Tiện ích cho kiểm thử và xem trước: trả về text sau khi thay đổi.
 * @param {string[]} runTexts
 * @param {string} newText
 */
export function rebuildWithRuns(runTexts, newText) {
  const oldText = runTexts.join('');
  return applyHunksToRuns(runTexts, diffHunks(oldText, newText)).join('');
}
