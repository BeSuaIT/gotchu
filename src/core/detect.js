// @ts-check
/**
 * Nhận diện loại văn bản để gợi ý chuẩn phù hợp.
 * Chỉ là một trợ giúp theo từ khóa — người dùng luôn có thể chọn lại chuẩn.
 */

/** @typedef {'general' | 'admin' | 'apa'} DetectedStandard */
/** @typedef {'high' | 'medium' | 'low'} Confidence */

const FOLD_MAP = {
  đ: 'd',
  Đ: 'd',
};

/**
 * Bỏ dấu tiếng Việt và đưa về chữ thường để so khớp ổn định.
 * @param {string} input
 */
export function foldVietnamese(input) {
  return input
    .replace(/[đĐ]/g, (ch) => FOLD_MAP[/** @type {'đ' | 'Đ'} */ (ch)])
    .normalize('NFD')
    .replace(/\p{M}+/gu, '')
    .toLowerCase();
}

/**
 * @typedef {Object} Signal
 * @property {RegExp} re
 * @property {number} weight
 * @property {string} label
 */

/** @type {Signal[]} */
const ADMIN_SIGNALS = [
  {
    re: /cong hoa xa hoi chu nghia viet nam/,
    weight: 6,
    label: 'Quốc hiệu Việt Nam',
  },
  {
    re: /doc lap\s*-\s*tu do\s*-\s*hanh phuc/,
    weight: 5,
    label: 'Tiêu ngữ "Độc lập - Tự do - Hạnh phúc"',
  },
  {
    re: /(^|\n)\s*so\s*:/,
    weight: 2,
    label: 'dòng "Số:"',
  },
  {
    re: /\bkinh gui\s*:/,
    weight: 2,
    label: '"Kính gửi:"',
  },
  {
    re: /\bnoi nhan\s*:/,
    weight: 2,
    label: '"Nơi nhận:"',
  },
  {
    re: /\b(quyet dinh|to trinh|cong van|bao cao|ke hoach|thong bao|bien ban|giay moi|du an|thuyet minh|de an|phuong an|chuong trinh|quy che|quy dinh|chi thi|nghi quyet)\b/,
    weight: 1.5,
    label: 'tên loại văn bản hành chính',
  },
  {
    re: /\b(uy ban nhan dan|hoi dong nhan dan|bo truong|thu tuong|co quan|don vi|can cu)\b/,
    weight: 0.75,
    label: 'cụm từ hành chính',
  },
];

/** @type {Signal[]} */
const ACADEMIC_SIGNALS = [
  {
    re: /\btai lieu tham khao\b/,
    weight: 5,
    label: 'mục "Tài liệu tham khảo"',
  },
  {
    re: /(^|\n)\s*(references|reference list|bibliography)\s*(\n|$)/,
    weight: 4,
    label: 'mục "References"',
  },
  {
    re: /\bdoi\s*:|\bhttps?:\/\/(dx\.)?doi\.org\//,
    weight: 2,
    label: 'DOI',
  },
  {
    re: /\bet al\.?/,
    weight: 1.5,
    label: '"et al."',
  },
  {
    // Trích dẫn trong ngoặc kiểu (Nguyễn, 2020), (Smith & Jones, 2019, tr. 45)
    re: /\(\s*[^()\n]{1,80},\s*(19|20)\d{2}[a-z]?\s*(,\s*(tr\.|p\.|pp\.)\s*[\d–-]+)?\s*\)/u,
    weight: 2,
    label: 'trích dẫn (Tác giả, năm)',
  },
  {
    re: /\b(luan van|luan an|khoa luan|bai bao|nghien cuu|tap chi|hoc thuat|phuong phap nghien cuu|apa)\b/,
    weight: 0.75,
    label: 'từ khóa học thuật',
  },
  {
    re: /(^|\n)\s*pp\.\s*\d+/,
    weight: 1,
    label: '"pp." + số trang',
  },
];

/** @typedef {{ score: number, labels: string[], hits: number }} SignalResult */

/**
 * @param {string} folded
 * @param {Signal[]} signals
 * @returns {SignalResult}
 */
function scoreSignals(folded, signals) {
  let score = 0;
  /** @type {string[]} */
  const labels = [];
  let hits = 0;
  for (const signal of signals) {
    const matches = folded.match(new RegExp(signal.re.source, `${signal.re.flags.replace('g', '')}g`));
    if (matches && matches.length > 0) {
      hits += 1;
      // Tín hiệu trích dẫn lặp lại được cộng thêm tối đa 3 lần.
      const repeat = signal.label.startsWith('trích dẫn') ? Math.min(matches.length, 3) : 1;
      score += signal.weight * repeat;
      labels.push(signal.label);
    }
  }
  return { score, labels, hits };
}

/**
 * @typedef {Object} DetectionResult
 * @property {DetectedStandard} standard
 * @property {Confidence} confidence
 * @property {{ admin: number, academic: number }} scores
 * @property {{ admin: string[], academic: string[] }} reasons
 */

/**
 * Gợi ý chuẩn theo dấu hiệu trong văn bản.
 * @param {string} rawText
 * @returns {DetectionResult}
 */
export function detectStandard(rawText) {
  const sample = (rawText ?? '').slice(0, 60_000);
  const folded = foldVietnamese(sample).replace(/[–—−]/g, '-');

  const admin = scoreSignals(folded, ADMIN_SIGNALS);
  const academic = scoreSignals(folded, ACADEMIC_SIGNALS);

  /** @type {DetectedStandard} */
  let standard = 'general';

  if (admin.score >= 5.5 && admin.score >= academic.score) {
    standard = 'admin';
  } else if (academic.score >= 5 && academic.score > admin.score) {
    standard = 'apa';
  } else if (admin.score >= 4 && admin.hits >= 2 && academic.score < 5) {
    // Ví dụ: có "Số:" + "Kính gửi:" nhưng thiếu Quốc hiệu (bản trích).
    standard = 'admin';
  }

  const winningScore = standard === 'admin' ? admin.score : standard === 'apa' ? academic.score : 0;
  /** @type {Confidence} */
  const confidence =
    standard === 'general' ? 'low' : winningScore >= 8 ? 'high' : 'medium';

  return {
    standard,
    confidence,
    scores: {
      admin: Math.round(admin.score * 100) / 100,
      academic: Math.round(academic.score * 100) / 100,
    },
    reasons: {
      admin: admin.labels,
      academic: academic.labels,
    },
  };
}
