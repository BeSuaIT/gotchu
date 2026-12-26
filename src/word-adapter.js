// @ts-check
/**
 * Cầu nối giữa Gọt Chữ và Microsoft Word (Office.js / Word JavaScript API).
 *
 * Nguyên tắc an toàn:
 *  - Mọi thay đổi được xếp hàng rồi sync một lần ở cuối để Ctrl+Z hoàn tác thuận tiện.
 *  - Văn bản được sửa bằng Word.Range.search + insertText/delete trên đúng đoạn ký tự
 *    cần đổi, nên định dạng xung quanh (in đậm, nghiêng, cỡ chữ…) được giữ nguyên.
 *  - Không đụng tới header/footer nếu chúng đang có nội dung; không đụng tới
 *    trang/header nếu tài liệu có nhiều section.
 *  - Tính năng trang & số trang cần WordApiDesktop 1.3 / WordApi 1.5; nếu host
 *    không hỗ trợ thì bỏ qua và ghi chú rõ.
 */

import { addCounts, emptyCounts, normalizeText } from './core/normalize.js';
import { diffHunks } from './core/diff.js';
import {
  PAGE_LAYOUTS,
  planAdminLayout,
  planApaLayout,
} from './core/format-plan.js';

/** @typedef {import('./core/normalize.js').StandardId} StandardId */
/** @typedef {import('./core/normalize.js').Counts} Counts */
/** @typedef {import('./core/diff.js').Hunk} Hunk */
/** @typedef {import('./core/format-plan.js').ParagraphStyle} ParagraphStyle */
/** @typedef {import('./core/format-plan.js').ParagraphInfo} ParagraphInfo */
/** @typedef {import('./core/format-plan.js').LayoutPlan} LayoutPlan */
/** @typedef {'document' | 'selection'} Scope */

/**
 * @typedef {Object} Capabilities
 * @property {boolean} wordApi13
 * @property {boolean} wordApi15
 * @property {boolean} desktopPageSetup
 */

/** @returns {Capabilities} */
export function getCapabilities() {
  const req = Office.context?.requirements;
  const supported = (/** @type {string} */ name, /** @type {string} */ version) => {
    try {
      return Boolean(req?.isSetSupported?.(name, version));
    } catch {
      return false;
    }
  };
  return {
    wordApi13: supported('WordApi', '1.3'),
    wordApi15: supported('WordApi', '1.5'),
    desktopPageSetup: supported('WordApiDesktop', '1.3'),
  };
}

/**
 * @typedef {Object} ApplyOptions
 * @property {StandardId} standard
 * @property {Scope} scope
 * @property {boolean} applyText
 * @property {boolean} applyLayout
 */

/**
 * @typedef {Object} ApplySummary
 * @property {Counts} counts
 * @property {number} processedParagraphs
 * @property {number} replacements
 * @property {number} changedParagraphs
 * @property {boolean} textApplied
 * @property {boolean} layoutApplied
 * @property {string | null} layoutStandard
 * @property {Record<string, number>} layoutCounts
 * @property {string[]} notes
 */

/**
 * Đọc văn bản thuần của toàn tài liệu hoặc vùng chọn để xem trước / nhận diện.
 * @param {Scope} scope
 * @returns {Promise<{ text: string, paragraphCount: number }>}
 */
export async function readTargetText(scope) {
  return Word.run(async (context) => {
    const target = scope === 'selection' ? context.document.getSelection() : context.document.body;
    target.load('text');
    const paragraphs = target.paragraphs;
    paragraphs.load('items');
    await context.sync();

    const raw = target.text ?? '';
    const text = raw.replace(/\r\n|\r|\u0007/g, '\n');
    return { text, paragraphCount: paragraphs.items.length };
  });
}

/**
 * @param {Word.Alignment | string | null | undefined} value
 * @returns {'left' | 'center' | 'right' | 'justify' | null}
 */
function wordAlignmentToPlan(value) {
  const text = String(value ?? '').toLowerCase();
  if (text === 'left') return 'left';
  if (text === 'centered' || text === 'center') return 'center';
  if (text === 'right') return 'right';
  if (text === 'justified' || text === 'justify') return 'justify';
  return null;
}

/**
 * @param {NonNullable<ParagraphStyle['align']>} plan
 * @returns {Word.Alignment | null}
 */
function planToWordAlignment(plan) {
  switch (plan) {
    case 'left':
      return Word.Alignment.left;
    case 'center':
      return Word.Alignment.centered;
    case 'right':
      return Word.Alignment.right;
    case 'justify':
      return Word.Alignment.justified;
    default:
      return null;
  }
}

/**
 * @param {string} text
 */
function stripParagraphEnd(text) {
  return text.replace(/[\r\n\u0007]+$/u, '');
}

/**
 * Đếm số lần `needle` xuất hiện (không chồng lấn) trước vị trí `beforeIndex`.
 * @param {string} haystack
 * @param {string} needle
 * @param {number} beforeIndex
 */
function countOccurrencesBefore(haystack, needle, beforeIndex) {
  if (!needle) return 0;
  let count = 0;
  let from = 0;
  while (from < beforeIndex) {
    const found = haystack.indexOf(needle, from);
    if (found === -1 || found >= beforeIndex) break;
    count += 1;
    from = found + needle.length;
  }
  return count;
}

/** Tuỳ chọn tìm kiếm: đúng ký tự, không wildcard, không bỏ qua dấu câu/khoảng trắng. */
const SEARCH_OPTIONS = {
  ignorePunct: false,
  ignoreSpace: false,
  matchCase: true,
  matchPrefix: false,
  matchSuffix: false,
  matchWholeWord: false,
  matchWildcards: false,
};

/**
 * @typedef {Object} SearchTask
 * @property {number} paragraphIndex
 * @property {string} oldSub
 * @property {Word.RangeCollection} collection
 */

/**
 * @typedef {Object} PendingEdit
 * @property {number} paragraphIndex
 * @property {number} start
 * @property {number} end
 * @property {string} text
 * @property {Word.Range} range
 */

/**
 * Áp quy tắc ký tự/dấu câu và (tuỳ chọn) thể thức vào Word.
 * @param {ApplyOptions} options
 * @returns {Promise<ApplySummary>}
 */
export async function applyToWord(options) {
  const { standard, scope, applyText, applyLayout } = options;
  const wantsLayout = applyLayout && (standard === 'admin' || standard === 'apa');
  const capabilities = getCapabilities();

  if (!capabilities.wordApi13) {
    throw new Error(
      'Gọt Chữ cần WordApi 1.3 trở lên (Word 2016/2019/Microsoft 365, Word trên web hoặc Word cho Mac bản mới). Vui lòng cập nhật Microsoft Word.',
    );
  }
  if (!applyText && !wantsLayout) {
    throw new Error('Bạn chưa chọn thao tác nào để áp dụng.');
  }

  return Word.run(async (context) => {
    /** @type {Counts} */
    const counts = emptyCounts();
    const notes = [];
    let processedParagraphs = 0;
    let replacements = 0;
    let changedParagraphs = 0;
    let layoutCounts = {};
    let layoutApplied = false;
    /** @type {string[]} */
    const layoutNotes = [];

    const root = scope === 'selection' ? context.document.getSelection() : context.document.body;
    root.load('text');
    await context.sync();

    if ((root.text ?? '').trim() === '') {
      throw new Error(
        scope === 'selection'
          ? 'Chưa có vùng chọn nào trong tài liệu. Hãy bôi đen đoạn cần Gọt hoặc chọn “Toàn bộ tài liệu”.'
          : 'Tài liệu đang trống, chưa có nội dung để Gọt.',
      );
    }

    // --- Đọc dữ liệu (chỉ đọc) -------------------------------------------------
    const paragraphCollection = root.paragraphs;
    paragraphCollection.load('items');
    await context.sync();

    /** @type {Word.Paragraph[]} */
    const paragraphs = paragraphCollection.items;
    const page = standard === 'apa' ? PAGE_LAYOUTS.apa : PAGE_LAYOUTS.admin;
    const needLayoutLoad = wantsLayout;

    for (const paragraph of paragraphs) {
      paragraph.load('text');
      if (needLayoutLoad) {
        paragraph.load(
          'alignment,tableNestingLevel' + (standard === 'apa' ? ',font/bold' : ''),
        );
      }
    }
    await context.sync();

    // Đọc trước header/footer/section (trước khi ghi bất cứ thứ gì).
    /** @type {Word.Section[]} */
    let sections = [];
    /** @type {{ primaryHeader: Word.Body } | null} */
    let headerBodies = null;
    const needDocumentPageSetup = wantsLayout && scope === 'document';

    if (needDocumentPageSetup) {
      if (!capabilities.desktopPageSetup) {
        layoutNotes.push(
          'Máy chủ Word này không hỗ trợ WordApiDesktop 1.3 nên Gọt Chữ bỏ qua khổ giấy, lề và số trang; văn bản và định dạng đoạn vẫn được áp dụng.',
        );
      } else {
        const sectionCollection = context.document.sections;
        sectionCollection.load('items');
        await context.sync();
        sections = sectionCollection.items;

        if (sections.length === 1 && page.pageNumber.enabled) {
          if (!capabilities.wordApi15) {
            layoutNotes.push(
              'Máy chủ Word này không hỗ trợ WordApi 1.5 nên Gọt Chữ chưa tự thêm số trang.',
            );
          } else {
            const section = sections[0];
            const primaryHeader = section.getHeader(Word.HeaderFooterType.primary);
            const firstHeader = section.getHeader(Word.HeaderFooterType.firstPage);
            const primaryFooter = section.getFooter(Word.HeaderFooterType.primary);
            const firstFooter = section.getFooter(Word.HeaderFooterType.firstPage);
            primaryHeader.load('text');
            firstHeader.load('text');
            primaryFooter.load('text');
            firstFooter.load('text');
            await context.sync();

            const hasContent = [primaryHeader, firstHeader, primaryFooter, firstFooter].some(
              (body) => (body.text ?? '').replace(/\s/g, '') !== '',
            );
            if (hasContent) {
              layoutNotes.push(
                'Header/footer đang có nội dung nên Gọt Chữ giữ nguyên, không tự thêm số trang để tránh trùng hoặc ghi đè.',
              );
            } else {
              headerBodies = { primaryHeader };
            }
          }
        } else if (sections.length > 1) {
          layoutNotes.push(
            'Tài liệu có nhiều section: Gọt Chữ áp dụng khổ giấy/lề cho mọi section nhưng giữ nguyên header/footer hiện có và không tự thêm số trang.',
          );
        }
      }
    }

    // --- Lập kế hoạch văn bản (chưa ghi) --------------------------------------
    /** @type {ParagraphInfo[]} */
    const paragraphInfos = [];
    /** @type {Array<{ paragraphIndex: number, oldText: string, normalizedText: string, hunks: Hunk[], paragraphRange: Word.Range }>} */
    const changed = [];

    paragraphs.forEach((paragraph, paragraphIndex) => {
      const oldText = stripParagraphEnd(paragraph.text ?? '');
      const normalized = applyText
        ? normalizeText(oldText, standard)
        : { text: oldText, counts: emptyCounts() };
      const hunks = applyText && normalized.text !== oldText ? diffHunks(oldText, normalized.text) : [];

      if (hunks.length > 0) {
        addCounts(counts, normalized.counts);
        changedParagraphs += 1;
        const paragraphRange = paragraph.getRange();
        paragraphRange.load('start');
        changed.push({ paragraphIndex, oldText, normalizedText: normalized.text, hunks, paragraphRange });
      }

      paragraphInfos.push({
        text: normalized.text,
        inTable: Boolean(paragraph.tableNestingLevel && paragraph.tableNestingLevel > 0),
        isCentered: wordAlignmentToPlan(paragraph.alignment) === 'center',
        isBold: standard === 'apa' && paragraph.font.bold === true,
      });
    });

    // --- Tìm đúng các đoạn ký tự cần thay trong từng paragraph (chỉ đọc) -------
    /** @type {SearchTask[]} */
    const searchTasks = [];
    for (const item of changed) {
      /** @type {Set<string>} */
      const unique = new Set();
      for (const hunk of item.hunks) {
        if (hunk.start === hunk.end) {
          throw new Error(
            'Không thể xác định vị trí chèn ký tự trong Word. Gọt Chữ chưa thay đổi tài liệu của bạn.',
          );
        }
        unique.add(item.oldText.slice(hunk.start, hunk.end));
      }
      for (const oldSub of unique) {
        const paragraph = paragraphs[item.paragraphIndex];
        const collection = paragraph.search(oldSub, SEARCH_OPTIONS);
        collection.load('items/start,items/end,items/text');
        searchTasks.push({ paragraphIndex: item.paragraphIndex, oldSub, collection });
      }
    }

    if (searchTasks.length > 0) {
      await context.sync();
    }

    /** @type {Map<string, Word.Range[]>} */
    const matchesByKey = new Map();
    for (const task of searchTasks) {
      // Lọc đúng ký tự: Word search có thể không phân biệt một số biến thể dấu nháy/gạch.
      const matches = task.collection.items.filter((range) => range.text === task.oldSub);
      matchesByKey.set(`${task.paragraphIndex}\u0000${task.oldSub}`, matches);
    }

    /** @type {PendingEdit[]} */
    const pendingEdits = [];
    for (const item of changed) {
      for (const hunk of item.hunks) {
        const oldSub = item.oldText.slice(hunk.start, hunk.end);
        const ordinal = countOccurrencesBefore(item.oldText, oldSub, hunk.start);
        const matches = matchesByKey.get(`${item.paragraphIndex}\u0000${oldSub}`) ?? [];
        // Ưu tiên khớp theo vị trí ký tự tuyệt đối; nếu Word trả toạ độ lệch thì lùi về thứ tự xuất hiện.
        const expectedStart = item.paragraphRange.start + hunk.start;
        const range = matches.find((candidate) => candidate.start === expectedStart) ?? matches[ordinal];
        if (!range) {
          throw new Error(
            `Không tìm thấy đoạn ký tự cần sửa trong đoạn văn (${JSON.stringify(oldSub)}). Gọt Chữ chưa thay đổi tài liệu của bạn.`,
          );
        }
        pendingEdits.push({
          paragraphIndex: item.paragraphIndex,
          start: hunk.start,
          end: hunk.end,
          text: hunk.text,
          range,
        });
      }
    }

    // --- Lập kế hoạch thể thức (chưa ghi) --------------------------------------
    /** @type {LayoutPlan | null} */
    let plan = null;
    if (wantsLayout) {
      plan = standard === 'apa' ? planApaLayout(paragraphInfos) : planAdminLayout(paragraphInfos);
      layoutCounts = { ...plan.counts };
      layoutNotes.push(...plan.notes);
    }

    // --- Hàng đợi ghi (một lần sync duy nhất ở cuối) --------------------------
    // Sửa từ cuối tài liệu về đầu để toạ độ các range phía trước không bị xê dịch.
    pendingEdits.sort((a, b) => b.paragraphIndex - a.paragraphIndex || b.start - a.start);
    for (const edit of pendingEdits) {
      if (edit.text === '') {
        edit.range.delete();
      } else {
        edit.range.insertText(edit.text, Word.InsertLocation.replace);
      }
      replacements += 1;
    }
    processedParagraphs = paragraphs.length;

    if (plan) {
      // Phông chữ toàn vùng (giữ in đậm/nghiêng hiện có của thân bài).
      root.font.name = page.fontName;
      root.font.size = page.fontSize;
      root.font.color = page.color;

      paragraphs.forEach((paragraph, index) => {
        const style = plan?.styles[index];
        if (!style) return; // đoạn trong bảng: giữ nguyên bố cục bảng

        const align = style.align ? planToWordAlignment(style.align) : null;
        if (align !== null) paragraph.alignment = align;

        if (style.firstLineIndent !== undefined) paragraph.firstLineIndent = style.firstLineIndent;
        if (style.leftIndent !== undefined) paragraph.leftIndent = style.leftIndent;
        if (style.rightIndent !== undefined) paragraph.rightIndent = style.rightIndent;
        if (style.lineSpacing !== undefined) paragraph.lineSpacing = style.lineSpacing;
        if (style.spaceBefore !== undefined) paragraph.spaceBefore = style.spaceBefore;
        if (style.spaceAfter !== undefined) paragraph.spaceAfter = style.spaceAfter;

        if (style.font) {
          if (style.font.size !== undefined) paragraph.font.size = style.font.size;
          if (style.font.bold !== undefined) paragraph.font.bold = style.font.bold;
          if (style.font.italic !== undefined) paragraph.font.italic = style.font.italic;
        }
      });
      layoutApplied = true;
    }

    if (needDocumentPageSetup && capabilities.desktopPageSetup && sections.length > 0) {
      for (const section of sections) {
        const setup = section.pageSetup;
        setup.pageWidth = page.pageWidth;
        setup.pageHeight = page.pageHeight;
        setup.topMargin = page.topMargin;
        setup.bottomMargin = page.bottomMargin;
        setup.leftMargin = page.leftMargin;
        setup.rightMargin = page.rightMargin;
        setup.headerDistance = page.headerDistance;
        setup.footerDistance = page.footerDistance;
        if (sections.length === 1 && headerBodies) {
          setup.differentFirstPageHeaderFooter = page.pageNumber.hideFirstPage;
        }
      }

      if (headerBodies) {
        const headerParagraph = headerBodies.primaryHeader.paragraphs.getFirst();
        headerParagraph.alignment =
          page.pageNumber.align === 'center' ? Word.Alignment.centered : Word.Alignment.right;
        headerParagraph.firstLineIndent = 0;
        headerParagraph.leftIndent = 0;
        headerParagraph.rightIndent = 0;
        headerParagraph.spaceBefore = 0;
        headerParagraph.spaceAfter = 0;
        headerParagraph.font.name = page.fontName;
        headerParagraph.font.size = page.pageNumber.fontSize;
        headerParagraph.font.color = page.color;
        headerParagraph.font.bold = false;
        headerParagraph.font.italic = false;

        const headerRange = headerParagraph.getRange(Word.RangeLocation.content);
        headerRange.insertField(Word.InsertLocation.end, Word.FieldType.page);
      }
    } else if (wantsLayout && scope === 'selection') {
      layoutNotes.push(
        'Bạn đang áp dụng cho vùng chọn: khổ giấy, lề và số trang không bị thay đổi; chỉ đoạn được chọn được định dạng.',
      );
    }

    await context.sync();

    return {
      counts,
      processedParagraphs,
      replacements,
      changedParagraphs,
      textApplied: applyText,
      layoutApplied,
      layoutStandard: layoutApplied ? standard : null,
      layoutCounts,
      notes: [...notes, ...layoutNotes],
    };
  });
}
