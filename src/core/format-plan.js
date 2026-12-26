// @ts-check
/**
 * Lập kế hoạch thể thức (thuần, không gọi Word API) cho hai chuẩn có quy định
 * trình bày: Nghị định 30/2020/NĐ-CP và APA 7.
 *
 * Kết quả là danh sách style theo từng đoạn, để word-adapter.js áp lên Word.
 * Các quy tắc nhận diện chỉ nhắm vào những khối chắc chắn (Quốc hiệu, Tiêu ngữ,
 * địa danh ngày tháng, tên loại văn bản, Nơi nhận, mục Tài liệu tham khảo…).
 */

import { foldVietnamese } from './detect.js';

export const CM = 72 / 2.54;

/**
 * @typedef {Object} PageLayoutSpec
 * @property {number} pageWidth
 * @property {number} pageHeight
 * @property {number} topMargin
 * @property {number} bottomMargin
 * @property {number} leftMargin
 * @property {number} rightMargin
 * @property {number} headerDistance
 * @property {number} footerDistance
 * @property {string} fontName
 * @property {number} fontSize
 * @property {string} color
 * @property {number} lineSpacing
 * @property {{ enabled: boolean, align: 'center' | 'right', fontSize: number, hideFirstPage: boolean }} pageNumber
 */

/** @type {Record<'admin' | 'apa', PageLayoutSpec>} */
export const PAGE_LAYOUTS = {
  admin: {
    pageWidth: 21 * CM,
    pageHeight: 29.7 * CM,
    topMargin: 2 * CM,
    bottomMargin: 2 * CM,
    leftMargin: 3 * CM,
    rightMargin: 1.6 * CM,
    headerDistance: 1 * CM,
    footerDistance: 1 * CM,
    fontName: 'Times New Roman',
    fontSize: 14,
    color: '#000000',
    lineSpacing: 1.5,
    pageNumber: { enabled: true, align: 'center', fontSize: 13, hideFirstPage: true },
  },
  apa: {
    pageWidth: 21 * CM,
    pageHeight: 29.7 * CM,
    topMargin: 2.54 * CM,
    bottomMargin: 2.54 * CM,
    leftMargin: 2.54 * CM,
    rightMargin: 2.54 * CM,
    headerDistance: 1.27 * CM,
    footerDistance: 1.27 * CM,
    fontName: 'Times New Roman',
    fontSize: 12,
    color: '#000000',
    lineSpacing: 2,
    pageNumber: { enabled: true, align: 'right', fontSize: 12, hideFirstPage: false },
  },
};

export const LAYOUT_GUIDES = {
  admin: {
    title: 'Hành chính & hồ sơ dự án — Nghị định 30/2020/NĐ-CP',
    short: 'A4 · lề T/D 2 cm, trái 3 cm, phải 1,6 cm · Times New Roman 14 · giãn dòng 1,5 · thụt đầu dòng 1 cm',
    bullets: [
      'Khổ A4, lề trên/dưới 2 cm, trái 3 cm, phải 1,6 cm (mặc định trong khoảng Nghị định cho phép).',
      'Times New Roman, màu đen, cỡ 14; thân bài canh đều hai lề, giãn dòng 1,5, cách đoạn 6 pt, thụt đầu dòng 1 cm.',
      'Nhận diện và định dạng: Quốc hiệu (13 đậm), Tiêu ngữ (14 đậm), địa danh ngày tháng (14 nghiêng), Số/Ký hiệu (13), V/v (13), tên loại + trích yếu “Về việc…” (14 đậm), Kính gửi, Nơi nhận (12 đậm nghiêng; danh sách 11), quyền hạn ký (TM./KT./TL./TƯQ./Q. — 14 đậm), Phụ lục.',
      'Số trang: canh giữa lề trên, cỡ 13, bắt đầu từ 1 và ẩn ở trang đầu — chỉ thêm khi header/footer đang trống và tài liệu có một section.',
      'Không tự vẽ đường kẻ trang trí, khung mật/khẩn, không tự sắp xếp lại bảng/biểu, không tự tạo chỗ ký.',
    ],
  },
  apa: {
    title: 'Học thuật — APA 7',
    short: 'A4 · lề 2,54 cm · Times New Roman 12 · giãn dòng 2 · thụt đầu dòng 1,27 cm · canh trái',
    bullets: [
      'Khổ A4, lề đều 2,54 cm (1 inch); Times New Roman 12, màu đen.',
      'Thân bài canh trái (không canh đều), giãn dòng đôi, không thêm khoảng cách trước/sau đoạn, thụt đầu dòng 1,27 cm (0,5 inch).',
      'Đoạn đã canh giữa hoặc in đậm được xem là tiêu đề và giữ nguyên canh lề/thụt dòng hiện có (chỉ chuẩn hóa phông, giãn dòng, khoảng cách đoạn).',
      'Mục “Tài liệu tham khảo” / “References”: canh giữa, in đậm; các mục sau đó thụt treo 1,27 cm (hanging indent), canh trái, giãn dòng đôi.',
      'Số trang ở góc trên bên phải, cỡ 12, có ở mọi trang — chỉ thêm khi header/footer đang trống và tài liệu có một section.',
      'Không tự dựng trang bìa, không tự phân cấp tiêu đề, không tự đánh số bảng/hình, không tự sửa nội dung danh mục tài liệu tham khảo.',
    ],
  },
};

/** @typedef {'left' | 'center' | 'right' | 'justify' | 'keep'} PlannedAlignment */

/**
 * @typedef {Object} ParagraphStyle
 * @property {string} kind
 * @property {PlannedAlignment} [align]
 * @property {number} [firstLineIndent]
 * @property {number} [leftIndent]
 * @property {number} [rightIndent]
 * @property {number} [lineSpacing]
 * @property {number} [spaceBefore]
 * @property {number} [spaceAfter]
 * @property {{ size?: number, bold?: boolean, italic?: boolean }} [font]
 */

/**
 * @typedef {Object} ParagraphInfo
 * @property {string} text
 * @property {boolean} [inTable]
 * @property {boolean} [isCentered]
 * @property {boolean} [isBold]
 */

/**
 * @typedef {Object} LayoutPlan
 * @property {Array<ParagraphStyle | null>} styles
 * @property {Record<string, number>} counts
 * @property {string[]} notes
 */

const SINGLE = 12;
const ONE_AND_HALF = 18;
const DOUBLE = 24;
const ADMIN_BODY_INDENT = 1 * CM;
const APA_INDENT = 1.27 * CM;

/** @type {Record<string, ParagraphStyle>} */
const ADMIN_STYLES = {
  body: {
    kind: 'body',
    align: 'justify',
    firstLineIndent: ADMIN_BODY_INDENT,
    leftIndent: 0,
    rightIndent: 0,
    lineSpacing: ONE_AND_HALF,
    spaceBefore: 0,
    spaceAfter: 6,
  },
  centered: {
    kind: 'centered',
    align: 'keep',
    firstLineIndent: 0,
    lineSpacing: SINGLE,
    spaceBefore: 0,
    spaceAfter: 6,
  },
  'quoc-hieu': {
    kind: 'quoc-hieu',
    align: 'center',
    firstLineIndent: 0,
    leftIndent: 0,
    rightIndent: 0,
    lineSpacing: SINGLE,
    spaceBefore: 0,
    spaceAfter: 0,
    font: { size: 13, bold: true, italic: false },
  },
  'tieu-ngu': {
    kind: 'tieu-ngu',
    align: 'center',
    firstLineIndent: 0,
    leftIndent: 0,
    rightIndent: 0,
    lineSpacing: SINGLE,
    spaceBefore: 0,
    spaceAfter: 6,
    font: { size: 14, bold: true, italic: false },
  },
  'ngay-thang': {
    kind: 'ngay-thang',
    align: 'center',
    firstLineIndent: 0,
    leftIndent: 0,
    rightIndent: 0,
    lineSpacing: SINGLE,
    spaceBefore: 0,
    spaceAfter: 0,
    font: { size: 14, bold: false, italic: true },
  },
  'so-ky-hieu': {
    kind: 'so-ky-hieu',
    align: 'center',
    firstLineIndent: 0,
    leftIndent: 0,
    rightIndent: 0,
    lineSpacing: SINGLE,
    spaceBefore: 0,
    spaceAfter: 0,
    font: { size: 13, bold: false, italic: false },
  },
  'v-v': {
    kind: 'v-v',
    align: 'center',
    firstLineIndent: 0,
    leftIndent: 0,
    rightIndent: 0,
    lineSpacing: SINGLE,
    spaceBefore: 0,
    spaceAfter: 6,
    font: { size: 13, bold: false, italic: false },
  },
  'ten-loai': {
    kind: 'ten-loai',
    align: 'center',
    firstLineIndent: 0,
    leftIndent: 0,
    rightIndent: 0,
    lineSpacing: SINGLE,
    spaceBefore: 6,
    spaceAfter: 0,
    font: { size: 14, bold: true, italic: false },
  },
  'trich-yeu': {
    kind: 'trich-yeu',
    align: 'center',
    firstLineIndent: 0,
    leftIndent: 0,
    rightIndent: 0,
    lineSpacing: SINGLE,
    spaceBefore: 0,
    spaceAfter: 6,
    font: { size: 14, bold: true, italic: false },
  },
  'kinh-gui': {
    kind: 'kinh-gui',
    align: 'left',
    firstLineIndent: 0,
    leftIndent: 0,
    rightIndent: 0,
    lineSpacing: ONE_AND_HALF,
    spaceBefore: 0,
    spaceAfter: 6,
    font: { size: 14, bold: false, italic: false },
  },
  'kinh-gui-item': {
    kind: 'kinh-gui-item',
    align: 'left',
    firstLineIndent: 0,
    leftIndent: 0,
    rightIndent: 0,
    lineSpacing: ONE_AND_HALF,
    spaceBefore: 0,
    spaceAfter: 6,
    font: { size: 14, bold: false, italic: false },
  },
  'noi-nhan': {
    kind: 'noi-nhan',
    align: 'left',
    firstLineIndent: 0,
    leftIndent: 0,
    rightIndent: 0,
    lineSpacing: SINGLE,
    spaceBefore: 0,
    spaceAfter: 0,
    font: { size: 12, bold: true, italic: true },
  },
  'noi-nhan-item': {
    kind: 'noi-nhan-item',
    align: 'left',
    firstLineIndent: 0,
    leftIndent: 0,
    rightIndent: 0,
    lineSpacing: SINGLE,
    spaceBefore: 0,
    spaceAfter: 0,
    font: { size: 11, bold: false, italic: false },
  },
  'quyen-han': {
    kind: 'quyen-han',
    align: 'center',
    firstLineIndent: 0,
    leftIndent: 0,
    rightIndent: 0,
    lineSpacing: SINGLE,
    spaceBefore: 6,
    spaceAfter: 0,
    font: { size: 14, bold: true, italic: false },
  },
  'phu-luc': {
    kind: 'phu-luc',
    align: 'center',
    firstLineIndent: 0,
    leftIndent: 0,
    rightIndent: 0,
    lineSpacing: SINGLE,
    spaceBefore: 6,
    spaceAfter: 0,
    font: { size: 14, bold: true, italic: false },
  },
  'phu-luc-tieu-de': {
    kind: 'phu-luc-tieu-de',
    align: 'center',
    firstLineIndent: 0,
    leftIndent: 0,
    rightIndent: 0,
    lineSpacing: SINGLE,
    spaceBefore: 0,
    spaceAfter: 0,
    font: { size: 14, bold: true, italic: false },
  },
  'phu-luc-ghi-chu': {
    kind: 'phu-luc-ghi-chu',
    align: 'center',
    firstLineIndent: 0,
    leftIndent: 0,
    rightIndent: 0,
    lineSpacing: SINGLE,
    spaceBefore: 0,
    spaceAfter: 6,
    font: { size: 14, bold: false, italic: true },
  },
};

/** @type {ParagraphStyle} */
const APA_BODY = {
  kind: 'apa-body',
  align: 'left',
  firstLineIndent: APA_INDENT,
  leftIndent: 0,
  rightIndent: 0,
  lineSpacing: DOUBLE,
  spaceBefore: 0,
  spaceAfter: 0,
};

/** @type {ParagraphStyle} */
const APA_HEADING_KEEP = {
  kind: 'apa-heading',
  align: 'keep',
  lineSpacing: DOUBLE,
  spaceBefore: 0,
  spaceAfter: 0,
};

/** @type {ParagraphStyle} */
const APA_REF_HEADING = {
  kind: 'apa-ref-heading',
  align: 'center',
  firstLineIndent: 0,
  leftIndent: 0,
  rightIndent: 0,
  lineSpacing: DOUBLE,
  spaceBefore: 0,
  spaceAfter: 0,
  font: { bold: true, italic: false },
};

/** @type {ParagraphStyle} */
const APA_REF_ENTRY = {
  kind: 'apa-ref-entry',
  align: 'left',
  firstLineIndent: -APA_INDENT,
  leftIndent: APA_INDENT,
  rightIndent: 0,
  lineSpacing: DOUBLE,
  spaceBefore: 0,
  spaceAfter: 0,
};

const ADMIN_TITLE_KEYS = new Set([
  'nghi quyet',
  'quyet dinh',
  'chi thi',
  'quy che',
  'quy dinh',
  'thong cao',
  'thong bao',
  'huong dan',
  'chuong trinh',
  'ke hoach',
  'phuong an',
  'de an',
  'du an',
  'bao cao',
  'bien ban',
  'to trinh',
  'cong van',
  'cong dien',
  'ban ghi nho',
  'ban thoa thuan',
  'hop dong',
  'giay uy quyen',
  'giay moi',
  'giay gioi thieu',
  'giay nghi phep',
  'phieu gui',
  'phieu chuyen',
  'phieu bao',
  'thu cong',
  'thuyet minh',
  'sao y',
  'trich sao',
  'sao luc',
]);

const APA_REF_HEADING_KEYS = new Set([
  'tai lieu tham khao',
  'danh muc tai lieu tham khao',
  'danh muc tham khao',
  'references',
  'reference list',
]);

const APA_APPENDIX_KEYS = new Set(['phu luc', 'appendix', 'appendices']);

const ADMIN_DATE_RE =
  /^(?:[^,.;:\n]{1,60},\s*)?ngày\s+\d{1,2}\s+tháng\s+\d{1,2}\s+năm\s+\d{4}\.?\s*$/iu;
const ADMIN_KINH_GUI_RE = /^Kính gửi\s*:/iu;
const ADMIN_NOI_NHAN_RE = /^Nơi nhận\s*:/iu;
const ADMIN_SO_RE = /^Số\s*:/iu;
const ADMIN_VV_RE = /^V\/v\s+\S/iu;
const ADMIN_PHU_LUC_RE = /^Phụ lục(?:\s+[IVXLCDM]+)?\s*[:.]?\s*$/iu;
const ADMIN_QUYEN_HAN_RE = /^(?:TM\.|KT\.|TL\.|TƯQ\.|Q\.)\s*/u;

/**
 * @param {string} text
 */
function cleanText(text) {
  return text.replace(/[\r\n\u0007]+$/u, '');
}

/**
 * Khóa so khớp: bỏ dấu, chữ thường, gộp khoảng trắng, bỏ dấu hai chấm cuối.
 * @param {string} text
 */
export function matchKey(text) {
  return foldVietnamese(cleanText(text))
    .replace(/[–—−]/g, '-')
    .replace(/\s+/g, ' ')
    .trim()
    .replace(/\s*:$/, '');
}

/**
 * @param {string} text
 */
function isAllUppercase(text) {
  const trimmed = text.trim();
  if (!trimmed) return false;
  const letters = trimmed.replace(/[^\p{L}]/gu, '');
  return letters.length > 0 && letters === letters.toLocaleUpperCase('vi');
}

/**
 * Kế hoạch thể thức cho văn bản hành chính / hồ sơ dự án (Nghị định 30).
 * @param {ParagraphInfo[]} paragraphs
 * @returns {LayoutPlan}
 */
export function planAdminLayout(paragraphs) {
  /** @type {Array<ParagraphStyle | null>} */
  const styles = [];
  const counts = {};

  let prevWasTitle = false;
  let kinhGuiList = false;
  let inNoiNhan = false;
  let phuLucPending = /** @type {'none' | 'after-heading' | 'after-title'} */ ('none');

  for (const info of paragraphs) {
    const text = cleanText(info.text ?? '');
    const trimmed = text.trim();

    if (info.inTable) {
      styles.push(null);
      prevWasTitle = false;
      continue;
    }

    if (inNoiNhan) {
      if (trimmed === '') {
        // Dòng trống trong danh sách nơi nhận: để trống, không đổi style.
        styles.push({
          kind: 'noi-nhan-item',
          align: 'left',
          firstLineIndent: 0,
          lineSpacing: SINGLE,
          spaceBefore: 0,
          spaceAfter: 0,
        });
        continue;
      }
      if (/^[-–—]/u.test(trimmed) || /^Lưu\s*:/iu.test(trimmed)) {
        styles.push(ADMIN_STYLES['noi-nhan-item']);
        bump(counts, 'noi-nhan-item');
        continue;
      }
      inNoiNhan = false;
    }

    if (kinhGuiList) {
      if (trimmed === '') {
        styles.push(ADMIN_STYLES.body);
        continue;
      }
      if (/^[-–—]/u.test(trimmed)) {
        styles.push(ADMIN_STYLES['kinh-gui-item']);
        bump(counts, 'kinh-gui-item');
        continue;
      }
      kinhGuiList = false;
    }

    if (phuLucPending !== 'none' && trimmed !== '') {
      if (trimmed.startsWith('(')) {
        styles.push(ADMIN_STYLES['phu-luc-ghi-chu']);
        bump(counts, 'phu-luc-ghi-chu');
        phuLucPending = 'none';
        prevWasTitle = false;
        continue;
      }
      if (phuLucPending === 'after-heading') {
        styles.push(ADMIN_STYLES['phu-luc-tieu-de']);
        bump(counts, 'phu-luc-tieu-de');
        phuLucPending = 'after-title';
        prevWasTitle = false;
        continue;
      }
      // Sau tên phụ lục mà dòng này không phải ghi chú "(Kèm theo…)":
      // kết thúc trạng thái phụ lục và xử lý dòng này như bình thường.
      phuLucPending = 'none';
    }

    const key = matchKey(trimmed);

    // 1. Quốc hiệu, Tiêu ngữ.
    if (key === 'cong hoa xa hoi chu nghia viet nam') {
      styles.push(ADMIN_STYLES['quoc-hieu']);
      bump(counts, 'quoc-hieu');
      prevWasTitle = false;
      continue;
    }
    if (key === 'doc lap - tu do - hanh phuc') {
      styles.push(ADMIN_STYLES['tieu-ngu']);
      bump(counts, 'tieu-ngu');
      prevWasTitle = false;
      continue;
    }

    // 2. Địa danh, ngày tháng.
    if (ADMIN_DATE_RE.test(trimmed)) {
      styles.push(ADMIN_STYLES['ngay-thang']);
      bump(counts, 'ngay-thang');
      prevWasTitle = false;
      continue;
    }

    // 3. Số, ký hiệu; V/v; Kính gửi; Nơi nhận.
    if (ADMIN_SO_RE.test(trimmed)) {
      styles.push(ADMIN_STYLES['so-ky-hieu']);
      bump(counts, 'so-ky-hieu');
      prevWasTitle = false;
      continue;
    }
    if (ADMIN_VV_RE.test(trimmed)) {
      styles.push(ADMIN_STYLES['v-v']);
      bump(counts, 'v-v');
      prevWasTitle = false;
      continue;
    }
    if (ADMIN_KINH_GUI_RE.test(trimmed)) {
      styles.push(ADMIN_STYLES['kinh-gui']);
      bump(counts, 'kinh-gui');
      prevWasTitle = false;
      kinhGuiList = true;
      continue;
    }
    if (ADMIN_NOI_NHAN_RE.test(trimmed)) {
      styles.push(ADMIN_STYLES['noi-nhan']);
      bump(counts, 'noi-nhan');
      prevWasTitle = false;
      inNoiNhan = true;
      continue;
    }

    // 4. Tên loại văn bản (in hoa toàn bộ) và trích yếu ngay sau đó.
    if (ADMIN_TITLE_KEYS.has(key) && isAllUppercase(trimmed)) {
      styles.push(ADMIN_STYLES['ten-loai']);
      bump(counts, 'ten-loai');
      prevWasTitle = true;
      continue;
    }
    if (prevWasTitle && /^Về việc\b/iu.test(trimmed)) {
      styles.push(ADMIN_STYLES['trich-yeu']);
      bump(counts, 'trich-yeu');
      prevWasTitle = false;
      continue;
    }

    // 5. Quyền hạn người ký.
    if (ADMIN_QUYEN_HAN_RE.test(trimmed)) {
      styles.push(ADMIN_STYLES['quyen-han']);
      bump(counts, 'quyen-han');
      prevWasTitle = false;
      continue;
    }

    // 6. Phụ lục.
    if (ADMIN_PHU_LUC_RE.test(trimmed)) {
      styles.push(ADMIN_STYLES['phu-luc']);
      bump(counts, 'phu-luc');
      phuLucPending = 'after-heading';
      prevWasTitle = false;
      continue;
    }

    // 7. Đoạn người dùng đã canh giữa: giữ canh giữa, bỏ thụt đầu dòng.
    if (info.isCentered) {
      styles.push(ADMIN_STYLES.centered);
      bump(counts, 'centered');
      prevWasTitle = false;
      continue;
    }

    // 8. Thân bài.
    styles.push(ADMIN_STYLES.body);
    bump(counts, 'body');
    if (trimmed !== '') prevWasTitle = false;
  }

  return {
    styles,
    counts,
    notes: [
      'Không tự vẽ đường kẻ ngang dưới Quốc hiệu, Tiêu ngữ, tên cơ quan, trích yếu.',
      'Không tự tạo khung độ mật / mức độ khẩn và không sắp xếp lại bảng, biểu.',
      'Các khối không nhận diện được (ví dụ trích yếu không bắt đầu bằng “Về việc”) giữ kiểu thân bài.',
    ],
  };
}

/**
 * Kế hoạch thể thức cho bài học thuật theo APA 7.
 * @param {ParagraphInfo[]} paragraphs
 * @returns {LayoutPlan}
 */
export function planApaLayout(paragraphs) {
  /** @type {Array<ParagraphStyle | null>} */
  const styles = [];
  const counts = {};
  let inReferences = false;

  for (const info of paragraphs) {
    const text = cleanText(info.text ?? '');
    const trimmed = text.trim();

    if (info.inTable) {
      styles.push(null);
      continue;
    }

    const key = matchKey(trimmed);

    if (APA_REF_HEADING_KEYS.has(key)) {
      styles.push(APA_REF_HEADING);
      bump(counts, 'apa-ref-heading');
      inReferences = true;
      continue;
    }

    if (inReferences) {
      if (APA_APPENDIX_KEYS.has(key)) {
        inReferences = false;
        styles.push(APA_HEADING_KEEP);
        bump(counts, 'apa-heading');
        continue;
      }
      styles.push(APA_REF_ENTRY);
      bump(counts, 'apa-ref-entry');
      continue;
    }

    if (info.isCentered || info.isBold) {
      styles.push(APA_HEADING_KEEP);
      bump(counts, 'apa-heading');
      continue;
    }

    styles.push(APA_BODY);
    bump(counts, 'apa-body');
  }

  return {
    styles,
    counts,
    notes: [
      'Trang bìa, phân cấp tiêu đề, bảng, hình và nội dung danh mục tài liệu tham khảo không được tự động dàn trang.',
      'Đoạn đã canh giữa hoặc in đậm được coi là tiêu đề và giữ nguyên canh lề/thụt dòng hiện có.',
      'Mục “Tài liệu tham khảo” / “References” được nhận diện theo đúng tên mục; các mục sau đó được thụt treo đến khi gặp “Phụ lục” / “Appendix”.',
    ],
  };
}

/**
 * @param {Record<string, number>} counts
 * @param {string} key
 */
function bump(counts, key) {
  counts[key] = (counts[key] ?? 0) + 1;
}

/**
 * Nhãn tiếng Việt cho từng loại khối thể thức (dùng trong báo cáo kết quả).
 * @type {Record<string, string>}
 */
export const STYLE_KIND_LABELS = {
  body: 'thân bài',
  centered: 'đoạn canh giữa',
  'quoc-hieu': 'Quốc hiệu',
  'tieu-ngu': 'Tiêu ngữ',
  'ngay-thang': 'địa danh, ngày tháng',
  'so-ky-hieu': 'Số, ký hiệu',
  'v-v': 'trích yếu V/v',
  'ten-loai': 'tên loại văn bản',
  'trich-yeu': 'trích yếu “Về việc…”',
  'kinh-gui': 'Kính gửi',
  'kinh-gui-item': 'dòng nơi nhận của Kính gửi',
  'noi-nhan': 'Nơi nhận',
  'noi-nhan-item': 'dòng danh sách Nơi nhận',
  'quyen-han': 'quyền hạn người ký',
  'phu-luc': 'Phụ lục',
  'phu-luc-tieu-de': 'tên phụ lục',
  'phu-luc-ghi-chu': 'ghi chú phụ lục',
  'apa-body': 'đoạn thân bài APA',
  'apa-heading': 'tiêu đề (giữ canh lề)',
  'apa-ref-heading': 'tiêu đề danh mục tham khảo',
  'apa-ref-entry': 'mục tài liệu tham khảo',
};
