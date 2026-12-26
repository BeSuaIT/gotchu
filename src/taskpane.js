import { detectStandard } from './core/detect.js';
import {
  emptyCounts,
  normalizeBlock,
  totalChanges,
} from './core/normalize.js';
import {
  LAYOUT_GUIDES,
  STYLE_KIND_LABELS,
  planAdminLayout,
  planApaLayout,
} from './core/format-plan.js';
import { applyToWord, getCapabilities, readTargetText } from './word-adapter.js';

/* -------------------------------------------------------------------------- */
/* Dữ liệu tĩnh                                                               */
/* -------------------------------------------------------------------------- */

const STANDARD_LABELS = {
  general: 'Quy định chung (V01–V05)',
  admin: 'Hành chính & hồ sơ dự án (NĐ 30/2020/NĐ-CP)',
  apa: 'Học thuật (APA 7)',
};

const STANDARD_SHORT = {
  general: 'Quy định chung',
  admin: 'NĐ 30/2020/NĐ-CP',
  apa: 'APA 7',
};

const COUNT_LABELS = {
  dash: 'gạch dài → gạch ngắn',
  quote: 'nháy thẳng → nháy cong',
  ampersand: '“&” → “và”',
  commaBeforeVa: 'bỏ phẩy trước “và”',
  pageRange: 'khoảng số → gạch en dash',
};

const TEXT_HINTS = {
  auto: 'Quy tắc ký tự & dấu câu theo chuẩn được nhận diện (V01–V05 hoặc APA 7).',
  general: 'Gạch dài → “-”, nháy thẳng → nháy cong, “&” → “và”, bỏ phẩy trước “và”.',
  admin: 'Gạch dài → “-”, nháy thẳng → nháy cong, “&” → “và”, bỏ phẩy trước “và”.',
  apa: 'Nháy cong, khoảng số → gạch en dash; giữ “&” trong trích dẫn và danh mục.',
};

const DEMO_SAMPLES = {
  general: {
    label: 'Quy định chung',
    text: `Ghi chú họp nhóm — tuần 4

Minh nói: "Tuần này mình làm giao diện – còn kiểm thử để sau".
Chị Lan bổ sung: "Nhớ dùng 'từ khóa' thống nhất trong tài liệu".
Sản phẩm gồm: máy tính, màn hình, và bàn phím.
Nhóm thống nhất chọn giải pháp an toàn & tiết kiệm, mốc thời gian 2020–2025.`,
  },
  admin: {
    label: 'Hành chính',
    text: `CỘNG HÒA XÃ HỘI CHỦ NGHĨA VIỆT NAM
Độc lập – Tự do – Hạnh phúc

Số: 05/TTr-UBND
Hà Nội, ngày 05 tháng 01 năm 2026

TỜ TRÌNH
Về việc phê duyệt chủ trương đầu tư dự án

Kính gửi: Ủy ban nhân dân thành phố

Căn cứ Luật Đầu tư công;
Thực hiện Kế hoạch số 12/KH-UBND, Ủy ban nhân dân xã trình bày:
Dự án gồm 3 hạng mục: hạ tầng, thiết bị, và phần mềm – dự kiến hoàn thành giai đoạn 2026–2030.
Dự án được thực hiện bởi Ban Quản lý & các đơn vị tư vấn.

Nơi nhận:
- Như trên;
- Lưu: VT, VP.`,
  },
  apa: {
    label: 'APA 7',
    text: `Tác động của phản hồi viết đến kỹ năng soạn thảo

Nghiên cứu gần đây (Nguyễn & Trần, 2020) cho thấy phản hồi có ảnh hưởng tích cực đến sinh viên. Tác giả nhấn mạnh: "Phản hồi cụ thể giúp người học nhìn rõ khoảng cách giữa bài viết hiện tại và mục tiêu" (tr. 45-67).
Một số nghiên cứu khác (Smith et al., 2021) cũng báo cáo kết quả tương tự trong giai đoạn 2018 - 2023.

TÀI LIỆU THAM KHẢO

Nguyễn, V. A., & Trần, T. B. (2020). Phản hồi trong dạy viết. Nhà xuất bản Giáo dục.

Smith, J., Brown, A., & Lee, K. (2021). Feedback and writing development. Journal of Writing Research, 12(3), 45-67. https://doi.org/10.1234/jwr.2021.003`,
  },
};

/* -------------------------------------------------------------------------- */
/* DOM helpers                                                                */
/* -------------------------------------------------------------------------- */

const $ = (/** @type {string} */ id) => {
  const node = document.getElementById(id);
  if (!node) throw new Error(`Thiếu phần tử #${id} trong giao diện.`);
  return node;
};

/**
 * @param {string} tag
 * @param {Record<string, string | undefined>} [attrs]
 * @param {...(Node | string | null | undefined | Array<Node | string | null | undefined>)} children
 */
function h(tag, attrs = {}, ...children) {
  const node = document.createElement(tag);
  for (const [key, value] of Object.entries(attrs)) {
    if (value === undefined) continue;
    if (key === 'class') node.className = value;
    else if (key === 'text') node.textContent = value;
    else node.setAttribute(key, value);
  }
  for (const child of children.flat()) {
    if (child === null || child === undefined) continue;
    node.append(child instanceof Node ? child : document.createTextNode(String(child)));
  }
  return node;
}

const els = {
  standard: $('standard'),
  standardInfo: $('standardInfo'),
  hostBadge: $('hostBadge'),
  hostBadgeText: $('hostBadgeText'),
  wordControls: $('wordControls'),
  demoControls: $('demoControls'),
  textRules: $('textRules'),
  textRulesHint: $('textRulesHint'),
  layoutOption: $('layoutOption'),
  layoutRules: $('layoutRules'),
  layoutRulesLabel: $('layoutRulesLabel'),
  layoutRulesHint: $('layoutRulesHint'),
  wordCompatibilityNote: $('wordCompatibilityNote'),
  applyBtn: $('applyBtn'),
  previewBtn: $('previewBtn'),
  demoTextRules: $('demoTextRules'),
  demoTextRulesHint: $('demoTextRulesHint'),
  demoLayoutOption: $('demoLayoutOption'),
  demoLayoutRules: $('demoLayoutRules'),
  demoLayoutRulesLabel: $('demoLayoutRulesLabel'),
  demoLayoutRulesHint: $('demoLayoutRulesHint'),
  demoInput: $('demoInput'),
  demoRunBtn: $('demoRunBtn'),
  demoClearBtn: $('demoClearBtn'),
  resultCard: $('resultCard'),
  resultEyebrow: $('resultEyebrow'),
  resultTitle: $('resultTitle'),
  resultSubtitle: $('resultSubtitle'),
  resultDetected: $('resultDetected'),
  resultChips: $('resultChips'),
  resultLayout: $('resultLayout'),
  resultNotes: $('resultNotes'),
  resultUndoHint: $('resultUndoHint'),
  previewCard: $('previewCard'),
  previewText: $('previewText'),
  previewNote: $('previewNote'),
  copyPreviewBtn: $('copyPreviewBtn'),
  toast: $('toast'),
};

const state = {
  isWord: false,
  host: 'checking',
  capabilities: null,
  busy: false,
  busyButton: /** @type {HTMLButtonElement | null} */ (null),
  lastDetection: /** @type {ReturnType<typeof detectStandard> | null} */ (null),
  previewOutput: '',
};

let toastTimer = 0;
let copyTimer = 0;

/* -------------------------------------------------------------------------- */
/* Tiện ích                                                                   */
/* -------------------------------------------------------------------------- */

const prefersReducedMotion = () =>
  Boolean(window.matchMedia?.('(prefers-reduced-motion: reduce)').matches);

function selectedScope() {
  const checked = document.querySelector('input[name="scope"]:checked');
  return checked && 'value' in checked && checked.value === 'selection' ? 'selection' : 'document';
}

function currentStandard() {
  return /** @type {'auto' | 'general' | 'admin' | 'apa'} */ (els.standard.value);
}

/**
 * @param {string} message
 * @param {'info' | 'success' | 'error'} [kind]
 * @param {number} [duration]
 */
function showToast(message, kind = 'info', duration = 4200) {
  window.clearTimeout(toastTimer);
  els.toast.textContent = message;
  els.toast.dataset.kind = kind;
  els.toast.hidden = false;
  toastTimer = window.setTimeout(
    () => {
      els.toast.hidden = true;
    },
    kind === 'error' ? Math.max(duration, 7000) : duration,
  );
}

function formatError(error) {
  if (!error) return 'Có lỗi không xác định. Vui lòng thử lại.';
  if (typeof error === 'string') return error;
  if (error instanceof Error) {
    return error.message || 'Có lỗi xảy ra. Vui lòng thử lại.';
  }
  if (typeof error === 'object' && 'message' in error && error.message) {
    return String(error.message);
  }
  return 'Có lỗi xảy ra. Vui lòng thử lại.';
}

function scrollIntoViewSoft(element) {
  element.scrollIntoView({
    behavior: prefersReducedMotion() ? 'auto' : 'smooth',
    block: 'nearest',
  });
}

/**
 * @param {ReturnType<typeof detectStandard>} detection
 */
function reasonsFor(detection) {
  if (detection.standard === 'admin') return detection.reasons.admin;
  if (detection.standard === 'apa') return detection.reasons.academic;
  return [];
}

/**
 * @param {ReturnType<typeof detectStandard>} detection
 */
function detectionSentence(detection) {
  const reasons = reasonsFor(detection);
  const reasonText = reasons.length
    ? `Dấu hiệu: ${reasons.slice(0, 5).join('; ')}.`
    : 'Không thấy dấu hiệu hành chính hay học thuật rõ ràng.';
  return `Tự động nhận diện: ${STANDARD_LABELS[detection.standard]}. ${reasonText}`;
}

/* -------------------------------------------------------------------------- */
/* Mô tả chuẩn trong info panel                                               */
/* -------------------------------------------------------------------------- */

/**
 * @param {string} value
 */
function buildInfoPanel(value) {
  const wrap = h('div');

  if (value === 'auto') {
    wrap.append(
      h('p', { class: 'info-title', text: 'Cách Gọt Chữ tự chọn chuẩn' }),
      h('p', {
        text: 'Gọt Chữ đọc văn bản trong phạm vi bạn chọn rồi áp đúng một chuẩn, không trộn:',
      }),
      h(
        'ul',
        {},
        h(
          'li',
          {},
          h('strong', { text: 'Hành chính / hồ sơ dự án' }),
          ': có Quốc hiệu, “Số: …”, “Kính gửi:”, “Nơi nhận:”, tên loại văn bản… → Nghị định 30/2020/NĐ-CP.',
        ),
        h(
          'li',
          {},
          h('strong', { text: 'Học thuật' }),
          ': có mục “Tài liệu tham khảo” / “References”, DOI, trích dẫn (Tác giả, năm), “et al.”… → APA 7.',
        ),
        h(
          'li',
          {},
          h('strong', { text: 'Còn lại' }),
          ': thư, ghi chú, báo cáo nội bộ, nội dung web… → Quy định chung (V01–V05).',
        ),
      ),
      h('p', {
        text: 'Bạn luôn có thể tự chọn chuẩn ở danh sách trên; lựa chọn thủ công sẽ ghi đè nhận diện tự động.',
      }),
      h('div', { class: 'detect-box', id: 'detectBox', hidden: '' }),
    );
    return wrap;
  }

  if (value === 'general') {
    wrap.append(
      h('p', { class: 'info-title', text: 'Quy định chung (V01–V05)' }),
      h('p', {
        text: 'Dùng cho thư, ghi chú, báo cáo nội bộ, nội dung website và văn bản tiếng Việt không thuộc hành chính hay học thuật.',
      }),
      h(
        'ul',
        {},
        h('li', {}, h('strong', { text: 'V01' }), ' — gạch dài (—, –), dấu trừ (−) và biến thể gạch ngang → gạch nối ngắn ', h('code', { text: '-' }), '.'),
        h('li', {}, h('strong', { text: 'V02' }), ' — nháy kép thẳng ', h('code', { text: '"…"' }), ' → nháy kép cong ', h('code', { text: '“…”' }), '.'),
        h('li', {}, h('strong', { text: 'V03' }), ' — “&” → “và” trong phần tiếng Việt; giữ trong tên/viết tắt tiếng Anh như R&D, Johnson & Johnson.'),
        h('li', {}, h('strong', { text: 'V04' }), ' — bỏ phẩy trước “và”: “A, B, và C” → “A, B và C”.'),
        h('li', {}, h('strong', { text: 'V05' }), ' — trích lồng dùng nháy đơn cong ', h('code', { text: '‘…’' }), ' bên trong nháy kép.'),
      ),
      h('p', {
        text: 'Không sửa nội dung trích nguyên văn, code, URL hay tiếng Anh; một số tên riêng tiếng Anh được giữ “&” theo quy tắc nhận diện.',
      }),
    );
    return wrap;
  }

  const guide = value === 'apa' ? LAYOUT_GUIDES.apa : LAYOUT_GUIDES.admin;
  wrap.append(
    h('p', { class: 'info-title', text: guide.title }),
    h('p', { text: guide.short }),
    h('ul', {}, ...guide.bullets.map((line) => h('li', { text: line }))),
  );
  if (value === 'admin') {
    wrap.append(
      h('p', {
        text: 'Chỗ Nghị định không quy định (nháy cong, “và”, phẩy trước “và”…) dùng Quy định chung. Nghị định 30/2020/NĐ-CP là văn bản pháp quy của Chính phủ Việt Nam.',
      }),
    );
  } else {
    wrap.append(
      h('p', {
        text: 'APA 7 thắng Quy định chung: giữ “&” trong trích dẫn trong ngoặc và danh mục tài liệu tham khảo, dùng en dash cho khoảng trang; câu văn xuôi tiếng Việt vẫn dùng “và”.',
      }),
    );
  }
  return wrap;
}

/* -------------------------------------------------------------------------- */
/* Cập nhật giao diện theo chuẩn                                              */
/* -------------------------------------------------------------------------- */

function updateStandardUI() {
  const value = currentStandard();
  els.standardInfo.replaceChildren(buildInfoPanel(value));
  applyOptionHints(value);
  refreshDetectionBox();
}

/**
 * @param {string} value
 */
function applyOptionHints(value) {
  const supportsLayout = value !== 'general';
  const textHint = TEXT_HINTS[value] ?? TEXT_HINTS.auto;
  els.textRulesHint.textContent = textHint;
  els.demoTextRulesHint.textContent = textHint;

  /** @type {Array<{ checkbox: HTMLInputElement, label: HTMLElement, hint: HTMLElement }>} */
  const layoutPairs = [
    { checkbox: els.layoutRules, label: els.layoutRulesLabel, hint: els.layoutRulesHint },
    { checkbox: els.demoLayoutRules, label: els.demoLayoutRulesLabel, hint: els.demoLayoutRulesHint },
  ];

  for (const pair of layoutPairs) {
    pair.checkbox.disabled = !supportsLayout;
    pair.checkbox.checked = supportsLayout;
    if (value === 'admin') {
      pair.label.textContent = 'Áp dụng thể thức Nghị định 30';
      pair.hint.textContent =
        'A4, lề chuẩn, Times New Roman 14, giãn dòng 1,5, thụt đầu dòng 1 cm; định dạng khối tiêu đề, Nơi nhận và số trang khi có thể.';
    } else if (value === 'apa') {
      pair.label.textContent = 'Áp dụng thể thức APA 7';
      pair.hint.textContent =
        'A4, lề 2,54 cm, Times New Roman 12, giãn dòng đôi, thụt đầu dòng 1,27 cm, thụt treo mục tài liệu tham khảo và số trang khi có thể.';
    } else if (value === 'auto') {
      pair.label.textContent = 'Áp dụng thể thức (nếu là hành chính hoặc học thuật)';
      pair.hint.textContent =
        'Tự bật thể thức Nghị định 30 hoặc APA 7 khi nhận diện được; văn bản thường chỉ sửa ký tự và dấu câu.';
    } else {
      pair.label.textContent = 'Áp dụng thể thức trình bày';
      pair.hint.textContent = 'Quy định chung chỉ sửa ký tự và dấu câu, không đổi trang, lề hay phông chữ.';
    }
  }
}

function refreshDetectionBox() {
  if (currentStandard() !== 'auto') return;
  const box = document.getElementById('detectBox');
  if (!box) return;
  const detection = state.lastDetection;
  if (!detection) {
    box.hidden = true;
    box.replaceChildren();
    return;
  }
  box.hidden = false;
  box.replaceChildren(
    h('strong', { text: `Nhận diện gần nhất: ${STANDARD_LABELS[detection.standard]}.` }),
    ' ',
    (() => {
      const reasons = reasonsFor(detection);
      return reasons.length
        ? `Dấu hiệu: ${reasons.slice(0, 5).join('; ')}.`
        : 'Không thấy dấu hiệu hành chính hay học thuật rõ ràng.';
    })(),
  );
}

function updateApplyLabel() {
  const label = els.applyBtn.querySelector('.btn-label');
  if (label) {
    label.textContent = selectedScope() === 'selection' ? 'Gọt vùng chọn' : 'Gọt tài liệu';
  }
}

function updateButtonsEnabled() {
  const wordLocked = state.isWord && Boolean(state.capabilities && !state.capabilities.wordApi13);
  els.applyBtn.disabled = state.busy || wordLocked;
  els.previewBtn.disabled = state.busy || wordLocked;
  els.demoRunBtn.disabled = state.busy;
  els.demoClearBtn.disabled = state.busy;
  for (const button of [els.applyBtn, els.previewBtn, els.demoRunBtn, els.demoClearBtn]) {
    button.classList.toggle('is-busy', state.busy && state.busyButton === button);
  }
}

/**
 * @param {HTMLButtonElement} button
 * @param {() => Promise<void>} task
 */
async function runBusy(button, task) {
  if (state.busy) return;
  state.busy = true;
  state.busyButton = button;
  button.setAttribute('aria-busy', 'true');
  updateButtonsEnabled();
  try {
    await task();
  } catch (error) {
    showToast(formatError(error), 'error');
  } finally {
    state.busy = false;
    state.busyButton = null;
    button.removeAttribute('aria-busy');
    updateButtonsEnabled();
  }
}

/* -------------------------------------------------------------------------- */
/* Kết xuất kết quả / xem trước                                               */
/* -------------------------------------------------------------------------- */

function hideOutputs() {
  els.resultCard.hidden = true;
  els.previewCard.hidden = true;
  els.resultChips.replaceChildren();
  els.resultNotes.replaceChildren();
  els.resultLayout.replaceChildren();
  els.resultDetected.replaceChildren();
  state.previewOutput = '';
}

/**
 * @param {string} text
 * @param {string} note
 */
function renderPreview(text, note) {
  state.previewOutput = text;
  els.previewCard.hidden = false;
  const limit = 8000;
  const shown =
    text.length > limit
      ? `${text.slice(0, limit)}\n… (còn ${text.length - limit} ký tự; bản xem trước đã rút gọn)`
      : text || '(không có nội dung)';
  els.previewText.textContent = shown;
  els.previewNote.textContent = note;
  els.copyPreviewBtn.hidden = false;
  els.copyPreviewBtn.textContent = 'Sao chép';
}

/**
 * @typedef {Object} ResultOptions
 * @property {string} eyebrow
 * @property {string} title
 * @property {string} subtitle
 * @property {ReturnType<typeof detectStandard> | null} detection
 * @property {boolean} autoDetect
 * @property {import('./core/normalize.js').Counts} counts
 * @property {boolean} textRulesApplied
 * @property {string | null} layoutStandard
 * @property {Record<string, number>} layoutCounts
 * @property {boolean} planOnly
 * @property {string[]} notes
 * @property {'none' | 'text' | 'layout'} undoHint
 */

/**
 * @param {ResultOptions} options
 */
function showResult(options) {
  els.resultEyebrow.textContent = options.eyebrow;
  els.resultTitle.textContent = options.title;
  els.resultSubtitle.textContent = options.subtitle;

  if (options.autoDetect && options.detection) {
    els.resultDetected.hidden = false;
    els.resultDetected.replaceChildren(
      h('strong', { text: 'Tự động nhận diện: ' }),
      `${STANDARD_LABELS[options.detection.standard]}. `,
      (() => {
        const reasons = reasonsFor(options.detection);
        return reasons.length
          ? `Dấu hiệu: ${reasons.slice(0, 5).join('; ')}.`
          : 'Không thấy dấu hiệu hành chính hay học thuật rõ ràng — dùng Quy định chung.';
      })(),
    );
  } else {
    els.resultDetected.hidden = true;
    els.resultDetected.replaceChildren();
  }

  els.resultChips.replaceChildren();
  if (!options.textRulesApplied) {
    els.resultChips.append(h('span', { class: 'chip', text: 'Không sửa ký tự & dấu câu' }));
  } else {
    const entries = Object.entries(options.counts).filter(([, count]) => count > 0);
    if (entries.length === 0) {
      els.resultChips.append(h('span', { class: 'chip', text: 'Không có ký tự/dấu câu cần sửa' }));
    } else {
      for (const [key, count] of entries) {
        els.resultChips.append(
          h(
            'span',
            { class: 'chip' },
            h('strong', { text: String(count) }),
            COUNT_LABELS[key] ?? key,
          ),
        );
      }
    }
  }

  if (options.layoutStandard) {
    els.resultLayout.hidden = false;
    els.resultLayout.replaceChildren();
    const intro = options.planOnly
      ? `Thể thức ${STANDARD_LABELS[options.layoutStandard]} sẽ được áp dụng khi chạy trong Word.`
      : `Thể thức ${STANDARD_LABELS[options.layoutStandard]} đã được áp dụng.`;
    els.resultLayout.append(h('strong', { text: intro }));

    const entries = Object.entries(options.layoutCounts).filter(
      ([key, count]) => count > 0 && STYLE_KIND_LABELS[key],
    );
    if (entries.length > 0) {
      els.resultLayout.append(
        options.planOnly
          ? ' Ước tính các khối nhận diện theo dòng:'
          : ' Các khối đã nhận diện:',
      );
      const list = h('div', { class: 'layout-list' });
      for (const [key, count] of entries) {
        list.append(h('span', { class: 'layout-pill', text: `${STYLE_KIND_LABELS[key]} ×${count}` }));
      }
      els.resultLayout.append(list);
    }
  } else {
    els.resultLayout.hidden = true;
    els.resultLayout.replaceChildren();
  }

  els.resultNotes.replaceChildren(...options.notes.map((note) => h('li', { text: note })));
  els.resultUndoHint.hidden = options.undoHint === 'none';
  els.resultUndoHint.textContent =
    options.undoHint === 'layout'
      ? 'Bạn vừa đổi thể thức: Word có thể không hoàn tác hết mọi thay đổi bằng Ctrl+Z. Nếu cần bản cũ, hãy dùng bản sao đã lưu trước khi Gọt.'
      : 'Nhấn Ctrl+Z (hoặc Cmd+Z trên Mac) để hoàn tác các thay đổi ký tự vừa rồi.';
  els.resultCard.hidden = false;
  scrollIntoViewSoft(els.resultCard);
}

/* -------------------------------------------------------------------------- */
/* Xử lý trong Word                                                           */
/* -------------------------------------------------------------------------- */

function validateWordOptions() {
  const textOn = els.textRules.checked;
  const value = currentStandard();
  const layoutOn = els.layoutRules.checked && value !== 'general';
  if (!textOn && !layoutOn) {
    throw new Error('Hãy chọn ít nhất một việc: sửa ký tự & dấu câu hoặc áp dụng thể thức.');
  }
}

async function handlePreviewClick() {
  await runBusy(els.previewBtn, async () => {
    validateWordOptions();
    const scope = selectedScope();
    const target = await readTargetText(scope);
    if (!target.text.trim()) {
      throw new Error(
        scope === 'selection'
          ? 'Chưa có vùng chọn nào trong tài liệu. Hãy bôi đen đoạn cần xem trước.'
          : 'Tài liệu đang trống, chưa có nội dung để xem trước.',
      );
    }

    const value = currentStandard();
    const resolved = resolveStandard(target.text, value);
    state.lastDetection = resolved.auto ? resolved.detection : null;
    refreshDetectionBox();

    const textOn = els.textRules.checked;
    const normalized = textOn
      ? normalizeBlock(target.text, resolved.standard)
      : { text: target.text, counts: emptyCounts() };
    const layoutOn =
      els.layoutRules.checked && (resolved.standard === 'admin' || resolved.standard === 'apa');
    const plan = layoutOn ? makeLinePlan(target.text, resolved.standard) : null;

    const parts = [];
    if (textOn) {
      const total = totalChanges(normalized.counts);
      parts.push(total > 0 ? `${total} thay đổi ký tự/dấu câu` : 'không có ký tự/dấu câu cần sửa');
    }
    if (layoutOn) parts.push('có ước tính thể thức theo dòng');

    showResult({
      eyebrow: 'Xem trước',
      title: 'Sẵn sàng gọt',
      subtitle: `Chuẩn: ${STANDARD_LABELS[resolved.standard]}. ${parts.join(' · ')}. Chưa có thay đổi nào được ghi vào tài liệu.`,
      detection: resolved.detection,
      autoDetect: resolved.auto,
      counts: normalized.counts,
      textRulesApplied: textOn,
      layoutStandard: plan ? resolved.standard : null,
      layoutCounts: plan ? plan.counts : {},
      planOnly: true,
      notes: [
        'Bản xem trước chỉ kiểm tra phần ký tự & dấu câu; chưa ghi thay đổi nào vào Word.',
        ...(plan
          ? [
              'Ước tính thể thức theo từng dòng: bản xem trước chưa biết đoạn nào đang canh giữa hay in đậm.',
              ...plan.notes.slice(0, 2),
            ]
          : []),
      ],
      undoHint: 'none',
    });

    renderPreview(
      normalized.text,
      `Xem trước cho ${scope === 'selection' ? 'vùng chọn' : 'toàn bộ tài liệu'} · chuẩn ${STANDARD_SHORT[resolved.standard]}. Chưa ghi thay đổi nào vào Word.`,
    );
  });
}

async function handleApplyClick() {
  await runBusy(els.applyBtn, async () => {
    validateWordOptions();
    const scope = selectedScope();
    const value = currentStandard();
    const textOn = els.textRules.checked;

    let resolved = {
      standard: /** @type {'general' | 'admin' | 'apa'} */ (
        value === 'auto' ? 'general' : value
      ),
      auto: false,
      detection: /** @type {ReturnType<typeof detectStandard> | null} */ (null),
    };

    if (value === 'auto') {
      const target = await readTargetText(scope);
      if (!target.text.trim()) {
        throw new Error(
          scope === 'selection'
            ? 'Chưa có vùng chọn nào trong tài liệu. Hãy bôi đen đoạn cần Gọt.'
            : 'Tài liệu đang trống, chưa có nội dung để Gọt.',
        );
      }
      const detection = detectStandard(target.text);
      resolved = { standard: detection.standard, auto: true, detection };
    }

    const layoutOn =
      els.layoutRules.checked && (resolved.standard === 'admin' || resolved.standard === 'apa');
    if (!textOn && !layoutOn) {
      throw new Error('Hãy chọn ít nhất một việc: sửa ký tự & dấu câu hoặc áp dụng thể thức.');
    }

    const summary = await applyToWord({
      standard: resolved.standard,
      scope,
      applyText: textOn,
      applyLayout: layoutOn,
    });

    state.lastDetection = resolved.auto ? resolved.detection : null;
    refreshDetectionBox();
    els.previewCard.hidden = true;

    const textChanges = totalChanges(summary.counts);
    const subtitleParts = [`Chuẩn: ${STANDARD_LABELS[resolved.standard]}`];
    if (summary.replacements > 0) {
      subtitleParts.push(`${summary.changedParagraphs} đoạn được sửa (${summary.replacements} vị trí)`);
    } else if (textOn) {
      subtitleParts.push('không có ký tự/dấu câu cần sửa');
    }
    subtitleParts.push(`${summary.processedParagraphs} đoạn đã kiểm tra`);
    if (summary.layoutApplied) subtitleParts.push('đã cập nhật thể thức');

    /** @type {string[]} */
    const notes = [];
    notes.push(
      'Chỉ các ký tự đích được thay bằng Word search; định dạng xung quanh như in đậm/nghiêng được giữ nguyên. Không xử lý footnote, endnote, hộp văn bản và shape.',
    );
    notes.push(...summary.notes);

    showResult({
      eyebrow: 'Đã áp dụng',
      title: 'Đã gọt xong',
      subtitle: `${subtitleParts.join(' · ')}.`,
      detection: resolved.detection,
      autoDetect: resolved.auto,
      counts: summary.counts,
      textRulesApplied: textOn,
      layoutStandard: summary.layoutApplied ? resolved.standard : null,
      layoutCounts: summary.layoutCounts,
      planOnly: false,
      notes,
      undoHint: summary.layoutApplied ? 'layout' : 'text',
    });

    if (textChanges === 0 && !summary.layoutApplied) {
      showToast('Không tìm thấy chỗ nào cần sửa — văn bản đã đúng chuẩn đang chọn.', 'success');
    } else if (summary.layoutApplied) {
      showToast('Đã gọt xong. Nếu cần bản cũ, hãy dùng bản sao đã lưu trước khi Gọt.', 'success');
    } else {
      showToast('Đã gọt xong. Nhấn Ctrl+Z nếu muốn hoàn tác.', 'success');
    }
  });
}

/* -------------------------------------------------------------------------- */
/* Xử lý chế độ xem trước (không có Word)                                     */
/* -------------------------------------------------------------------------- */

/**
 * @param {string} text
 * @param {'auto' | 'general' | 'admin' | 'apa'} value
 */
function resolveStandard(text, value) {
  if (value === 'auto') {
    const detection = detectStandard(text);
    return { standard: detection.standard, auto: true, detection };
  }
  return { standard: value, auto: false, detection: null };
}

/**
 * Lập kế hoạch thể thức ước tính theo từng dòng (không biết canh lề/in đậm thật).
 * @param {string} text
 * @param {'admin' | 'apa'} standard
 */
function makeLinePlan(text, standard) {
  const lines = text.split(/\r\n|\r|\n|\u0007/);
  const infos = lines.map((line) => ({
    text: line,
    inTable: false,
    isCentered: false,
    isBold: false,
  }));
  return standard === 'apa' ? planApaLayout(infos) : planAdminLayout(infos);
}

async function handleDemoRun() {
  await runBusy(els.demoRunBtn, async () => {
    const text = els.demoInput.value;
    if (!text.trim()) {
      throw new Error('Hãy nhập văn bản hoặc chọn một mẫu để gọt thử.');
    }

    const value = currentStandard();
    const resolved = resolveStandard(text, value);
    const textOn = els.demoTextRules.checked;
    const layoutOn =
      els.demoLayoutRules.checked && (resolved.standard === 'admin' || resolved.standard === 'apa');
    if (!textOn && !layoutOn) {
      throw new Error('Hãy chọn ít nhất một việc: sửa ký tự & dấu câu hoặc xem trước thể thức.');
    }

    const normalized = textOn
      ? normalizeBlock(text, resolved.standard)
      : { text, counts: emptyCounts() };
    const plan = layoutOn ? makeLinePlan(text, resolved.standard) : null;

    state.lastDetection = resolved.auto ? resolved.detection : null;
    refreshDetectionBox();

    const total = totalChanges(normalized.counts);
    const parts = [`Chuẩn: ${STANDARD_LABELS[resolved.standard]}`];
    if (textOn) parts.push(total > 0 ? `${total} thay đổi ký tự/dấu câu` : 'không có ký tự/dấu câu cần sửa');
    else parts.push('không sửa ký tự & dấu câu');
    if (plan) parts.push('có ước tính thể thức theo dòng');

    showResult({
      eyebrow: 'Kết quả xem trước',
      title: 'Đã gọt thử',
      subtitle: `${parts.join(' · ')}.`,
      detection: resolved.detection,
      autoDetect: resolved.auto,
      counts: normalized.counts,
      textRulesApplied: textOn,
      layoutStandard: plan ? resolved.standard : null,
      layoutCounts: plan ? plan.counts : {},
      planOnly: true,
      notes: [
        'Đây là bản xem trước trong trình duyệt; chưa có tài liệu Word nào bị thay đổi.',
        ...(plan
          ? [
              'Ước tính thể thức theo từng dòng: trình duyệt chưa biết đoạn nào đang canh giữa hay in đậm.',
              ...plan.notes.slice(0, 2),
            ]
          : []),
        'Khi cài vào Word, Gọt Chữ mới thực sự đổi trang, lề, phông chữ, giãn dòng và số trang.',
      ],
      undoHint: 'none',
    });

    renderPreview(
      normalized.text,
      plan
        ? 'Bản xem trước ký tự & dấu câu; phần thể thức chỉ là ước tính theo dòng và sẽ do Word áp dụng khi cài add-in.'
        : 'Bản xem trước ký tự & dấu câu; chưa có tài liệu Word nào bị thay đổi.',
    );
  });
}

function handleDemoClear() {
  els.demoInput.value = '';
  state.lastDetection = null;
  refreshDetectionBox();
  hideOutputs();
  els.demoInput.focus();
}

/**
 * @param {keyof typeof DEMO_SAMPLES} key
 */
function loadDemoSample(key) {
  const sample = DEMO_SAMPLES[key];
  if (!sample) return;
  els.demoInput.value = sample.text;
  els.standard.value = 'auto';
  state.lastDetection = null;
  hideOutputs();
  updateStandardUI();
  showToast(`Đã nạp mẫu “${sample.label}”. Bấm “Gọt thử” để xem kết quả.`, 'info', 3200);
  els.demoInput.focus();
}

/* -------------------------------------------------------------------------- */
/* Sao chép bản xem trước                                                     */
/* -------------------------------------------------------------------------- */

async function handleCopyPreview() {
  if (!state.previewOutput) return;
  try {
    if (!navigator.clipboard?.writeText) {
      throw new Error('Trình duyệt không cho phép truy cập bộ nhớ tạm.');
    }
    await navigator.clipboard.writeText(state.previewOutput);
    window.clearTimeout(copyTimer);
    els.copyPreviewBtn.textContent = 'Đã chép ✓';
    copyTimer = window.setTimeout(() => {
      els.copyPreviewBtn.textContent = 'Sao chép';
    }, 1800);
  } catch {
    showToast('Không thể sao chép tự động. Hãy bôi đen văn bản xem trước và nhấn Ctrl+C.', 'error');
  }
}

/* -------------------------------------------------------------------------- */
/* Khởi động                                                                  */
/* -------------------------------------------------------------------------- */

function bindEvents() {
  els.standard.addEventListener('change', () => {
    state.lastDetection = null;
    hideOutputs();
    updateStandardUI();
  });

  for (const radio of document.querySelectorAll('input[name="scope"]')) {
    radio.addEventListener('change', updateApplyLabel);
  }

  els.previewBtn.addEventListener('click', handlePreviewClick);
  els.applyBtn.addEventListener('click', handleApplyClick);
  els.demoRunBtn.addEventListener('click', handleDemoRun);
  els.demoClearBtn.addEventListener('click', handleDemoClear);
  els.copyPreviewBtn.addEventListener('click', handleCopyPreview);

  for (const chip of document.querySelectorAll('[data-sample]')) {
    chip.addEventListener('click', () => {
      loadDemoSample(/** @type {keyof typeof DEMO_SAMPLES} */ (chip.getAttribute('data-sample')));
    });
  }

  // Trong chế độ demo, đổi chuẩn thủ công thì giữ nguyên văn bản đang nhập.
  els.demoInput.addEventListener('keydown', (event) => {
    if ((event.ctrlKey || event.metaKey) && event.key === 'Enter') {
      event.preventDefault();
      els.demoRunBtn.click();
    }
  });
}

/**
 * Chờ Office.js báo host; nếu mở ngoài Word thì sau tối đa 1,8 giây chuyển sang chế độ xem trước.
 */
function detectOfficeHost() {
  return new Promise((resolve) => {
    let settled = false;
    const finish = (info) => {
      if (settled) return;
      settled = true;
      window.clearTimeout(timer);
      resolve(info ?? null);
    };
    const timer = window.setTimeout(() => finish(null), 1800);

    try {
      if (typeof Office !== 'undefined' && typeof Office.onReady === 'function') {
        Promise.resolve(Office.onReady((info) => finish(info))).catch(() => finish(null));
      } else {
        finish(null);
      }
    } catch {
      finish(null);
    }
  });
}

/**
 * @param {{ host?: string | null, platform?: string | null } | null} info
 */
function setupHost(info) {
  let host = info?.host ?? null;
  if (!host && typeof Office !== 'undefined') {
    try {
      host = Office.context?.host ?? null;
    } catch {
      host = null;
    }
  }
  const hostName = String(host ?? '').toLowerCase();

  if (hostName === 'word') {
    state.isWord = true;
    state.host = 'word';
    state.capabilities = getCapabilities();
    els.hostBadge.dataset.state = 'ready';
    els.hostBadgeText.textContent = 'Đã kết nối Word';
    els.wordControls.hidden = false;
    els.demoControls.hidden = true;

    if (!state.capabilities.wordApi13) {
      els.hostBadge.dataset.state = 'error';
      els.hostBadgeText.textContent = 'Word cần cập nhật';
      els.wordCompatibilityNote.hidden = false;
      els.wordCompatibilityNote.textContent =
        'Phiên bản Word này chưa hỗ trợ WordApi 1.3. Vui lòng cập nhật Microsoft Word để dùng Gọt Chữ.';
      showToast('Phiên bản Word này quá cũ để chạy Gọt Chữ. Vui lòng cập nhật Microsoft Word.', 'error');
    } else {
      const notes = [];
      if (!state.capabilities.desktopPageSetup) {
        notes.push('Không hỗ trợ đổi khổ giấy/lề (WordApiDesktop 1.3): vẫn sửa ký tự, dấu câu và định dạng đoạn nhưng bỏ qua trang, lề và số trang.');
      } else if (!state.capabilities.wordApi15) {
        notes.push('Không hỗ trợ chèn trường số trang (WordApi 1.5): vẫn đổi khổ giấy, lề, phông và đoạn nhưng chưa tự thêm số trang.');
      }
      if (notes.length > 0) {
        els.wordCompatibilityNote.hidden = false;
        els.wordCompatibilityNote.textContent = notes.join(' ');
      }
    }
  } else {
    state.isWord = false;
    state.host = hostName || 'browser';
    state.capabilities = null;
    els.wordControls.hidden = true;
    els.demoControls.hidden = false;
    els.hostBadge.dataset.state = 'demo';
    els.hostBadgeText.textContent = hostName && hostName !== 'word' ? 'Chỉ hỗ trợ Word · xem trước' : 'Chế độ xem trước';
    if (hostName && hostName !== 'word') {
      showToast(`Gọt Chữ là add-in cho Microsoft Word; trang này đang chạy chế độ xem trước.`, 'info', 5000);
    }
  }

  updateButtonsEnabled();
}

async function init() {
  bindEvents();
  els.demoInput.value = DEMO_SAMPLES.general.text;
  updateStandardUI();
  updateApplyLabel();
  updateButtonsEnabled();

  const info = await detectOfficeHost();
  setupHost(info);
}

init().catch((error) => {
  showToast(formatError(error), 'error');
});
