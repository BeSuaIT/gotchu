import test from 'node:test';
import assert from 'node:assert/strict';

import {
  CM,
  LAYOUT_GUIDES,
  PAGE_LAYOUTS,
  STYLE_KIND_LABELS,
  matchKey,
  planAdminLayout,
  planApaLayout,
} from '../src/core/format-plan.js';

/** @param {string[]} texts */
const adminParagraphs = (texts) =>
  texts.map((text) => ({
    text: `${text}\r`,
    inTable: false,
    isCentered: false,
    isBold: false,
  }));

test('hằng số trang A4 và lề mặc định', () => {
  assert.ok(Math.abs(PAGE_LAYOUTS.admin.pageWidth - 595.28) < 0.1);
  assert.ok(Math.abs(PAGE_LAYOUTS.admin.pageHeight - 841.89) < 0.1);
  assert.ok(Math.abs(PAGE_LAYOUTS.admin.topMargin - 2 * CM) < 0.01);
  assert.ok(Math.abs(PAGE_LAYOUTS.admin.leftMargin - 3 * CM) < 0.01);
  assert.ok(Math.abs(PAGE_LAYOUTS.admin.rightMargin - 1.6 * CM) < 0.01);
  assert.ok(Math.abs(PAGE_LAYOUTS.apa.topMargin - 2.54 * CM) < 0.01);
  assert.equal(PAGE_LAYOUTS.admin.pageNumber.hideFirstPage, true);
  assert.equal(PAGE_LAYOUTS.apa.pageNumber.align, 'right');
});

test('matchKey — bỏ dấu, gộp khoảng trắng, bỏ dấu hai chấm cuối', () => {
  assert.equal(matchKey('  CỘNG HÒA   XÃ HỘI CHỦ NGHĨA VIỆT NAM \r'), 'cong hoa xa hoi chu nghia viet nam');
  assert.equal(matchKey('Nơi nhận:'), 'noi nhan');
  assert.equal(matchKey('Độc lập – Tự do – Hạnh phúc'), 'doc lap - tu do - hanh phuc');
});

test('Nghị định 30 — nhận diện các khối chính', () => {
  const plan = planAdminLayout(
    adminParagraphs([
      'CỘNG HÒA XÃ HỘI CHỦ NGHĨA VIỆT NAM',
      'Độc lập - Tự do - Hạnh phúc',
      'Số: 05/QĐ-UBND',
      'Hà Nội, ngày 05 tháng 01 năm 2026',
      'QUYẾT ĐỊNH',
      'Về việc ban hành Kế hoạch chuyển đổi số',
      'Kính gửi: Ủy ban nhân dân thành phố',
      'Nội dung đoạn thân bài.',
      'TM. ỦY BAN NHÂN DÂN',
      'Nơi nhận:',
      '- Như trên;',
      '- Lưu: VT, VP.',
    ]),
  );

  assert.deepEqual(
    plan.styles.map((style) => style?.kind),
    [
      'quoc-hieu',
      'tieu-ngu',
      'so-ky-hieu',
      'ngay-thang',
      'ten-loai',
      'trich-yeu',
      'kinh-gui',
      'body',
      'quyen-han',
      'noi-nhan',
      'noi-nhan-item',
      'noi-nhan-item',
    ],
  );

  const quocHieu = plan.styles[0];
  assert.equal(quocHieu?.align, 'center');
  assert.deepEqual(quocHieu?.font, { size: 13, bold: true, italic: false });

  const ngay = plan.styles[3];
  assert.equal(ngay?.align, 'center');
  assert.deepEqual(ngay?.font, { size: 14, bold: false, italic: true });

  const body = plan.styles[7];
  assert.equal(body?.align, 'justify');
  assert.ok(Math.abs((body?.firstLineIndent ?? 0) - 1 * CM) < 0.01);
  assert.equal(body?.lineSpacing, 18);
  assert.equal(body?.spaceAfter, 6);
  assert.equal(body?.leftIndent, 0);

  const noiNhan = plan.styles[9];
  assert.deepEqual(noiNhan?.font, { size: 12, bold: true, italic: true });
  const item = plan.styles[10];
  assert.deepEqual(item?.font, { size: 11, bold: false, italic: false });
});

test('Nghị định 30 — Số, V/v, ngày tháng, tiêu đề không nhầm với thân bài', () => {
  const plan = planAdminLayout(
    adminParagraphs([
      'Số: 12/UBND-VX',
      'V/v tổ chức hội nghị',
      'Thành phố Hồ Chí Minh, ngày 29 tháng 6 năm 2019',
      'Tờ trình',
      'Về việc xin chủ trương',
      'Nội dung nói về ngày 05 tháng 01 năm 2026 trong câu.',
      'Kết thúc.',
    ]),
  );
  assert.deepEqual(
    plan.styles.map((style) => style?.kind),
    ['so-ky-hieu', 'v-v', 'ngay-thang', 'body', 'body', 'body', 'body'],
  );
});

test('Nghị định 30 — Kính gửi nhiều nơi và Nơi nhận danh sách', () => {
  const plan = planAdminLayout(
    adminParagraphs([
      'Kính gửi:',
      '- Bộ Tài chính;',
      '- Bộ Kế hoạch và Đầu tư.',
      'Nội dung công văn.',
      'Nơi nhận:',
      '- Như trên;',
      '- Lưu: VT, VP.',
    ]),
  );
  assert.deepEqual(
    plan.styles.map((style) => style?.kind),
    ['kinh-gui', 'kinh-gui-item', 'kinh-gui-item', 'body', 'noi-nhan', 'noi-nhan-item', 'noi-nhan-item'],
  );
});

test('Nghị định 30 — phụ lục và ghi chú kèm theo', () => {
  const plan = planAdminLayout(
    adminParagraphs([
      'PHỤ LỤC I',
      'DANH MỤC DỰ ÁN ĐẦU TƯ',
      '(Kèm theo Tờ trình số 05/TTr-UBND ngày 05 tháng 01 năm 2026)',
      'Nội dung phụ lục.',
      'Phụ lục kèm theo hồ sơ gồm nhiều tài liệu.',
      'Phụ lục II',
      '(Kèm theo Tờ trình số 05/TTr-UBND)',
    ]),
  );
  assert.deepEqual(
    plan.styles.map((style) => style?.kind),
    [
      'phu-luc',
      'phu-luc-tieu-de',
      'phu-luc-ghi-chu',
      'body',
      'body',
      'phu-luc',
      'phu-luc-ghi-chu',
    ],
  );
});

test('Nghị định 30 — giữ canh giữa cho đoạn đã canh giữa; bỏ qua bảng', () => {
  const plan = planAdminLayout([
    { text: 'DỰ ÁN ĐẦU TƯ XÂY DỰNG\r', inTable: false, isCentered: true },
    { text: 'Một đoạn trong bảng\r', inTable: true, isCentered: false },
    { text: 'Nội dung thường\r', inTable: false, isCentered: false },
  ]);

  assert.equal(plan.styles[0]?.kind, 'centered');
  assert.equal(plan.styles[0]?.align, 'keep');
  assert.equal(plan.styles[0]?.firstLineIndent, 0);
  assert.equal(plan.styles[1], null);
  assert.equal(plan.styles[2]?.kind, 'body');
  assert.equal(plan.counts.body, 1);
  assert.equal(plan.counts.centered, 1);
  assert.equal(plan.counts['ten-loai'], undefined);
});

test('Nghị định 30 — quyền hạn ký các loại', () => {
  for (const text of ['TM. ỦY BAN NHÂN DÂN', 'KT. CHỦ TỊCH', 'TL. GIÁM ĐỐC', 'TƯQ. GIÁM ĐỐC', 'Q. GIÁM ĐỐC']) {
    const plan = planAdminLayout(adminParagraphs([text]));
    assert.equal(plan.styles[0]?.kind, 'quyen-han', text);
  }
});

test('Nghị định 30 — bỏ qua đoạn rỗng khi nhận diện trích yếu sau tên loại', () => {
  const plan = planAdminLayout(
    adminParagraphs(['TỜ TRÌNH', '', 'Về việc phê duyệt dự án']),
  );
  assert.deepEqual(
    plan.styles.map((style) => style?.kind),
    ['ten-loai', 'body', 'trich-yeu'],
  );
});

test('APA 7 — thân bài, tiêu đề giữ canh lề, mục tài liệu tham khảo thụt treo', () => {
  const plan = planApaLayout([
    { text: 'Tên đề tài\r', isCentered: true, isBold: true },
    { text: 'Đoạn mở đầu.\r', isCentered: false, isBold: false, inTable: false },
    { text: 'Đoạn trong bảng.\r', isCentered: false, isBold: false, inTable: true },
    { text: 'Tiêu đề cấp 2\r', isCentered: false, isBold: true, inTable: false },
    { text: 'TÀI LIỆU THAM KHẢO\r', isCentered: false, isBold: false, inTable: false },
    { text: 'Nguyễn, V. A. (2020). Tên sách. Nhà xuất bản.\r', isCentered: false, isBold: false, inTable: false },
    { text: 'Smith, J. (2021). Article title. Journal, 12(3), 45–67.\r', isCentered: false, isBold: false, inTable: false },
    { text: 'PHỤ LỤC\r', isCentered: false, isBold: false, inTable: false },
    { text: 'Nội dung sau phụ lục.\r', isCentered: false, isBold: false, inTable: false },
  ]);

  assert.deepEqual(
    plan.styles.map((style) => (style ? style.kind : null)),
    [
      'apa-heading',
      'apa-body',
      null,
      'apa-heading',
      'apa-ref-heading',
      'apa-ref-entry',
      'apa-ref-entry',
      'apa-heading',
      'apa-body',
    ],
  );

  const body = plan.styles[1];
  assert.equal(body?.align, 'left');
  assert.ok(Math.abs((body?.firstLineIndent ?? 0) - 36) < 0.01);
  assert.equal(body?.lineSpacing, 24);
  assert.equal(body?.spaceAfter, 0);

  const heading = plan.styles[0];
  assert.equal(heading?.align, 'keep');
  assert.equal(heading?.firstLineIndent, undefined);

  const refHeading = plan.styles[4];
  assert.equal(refHeading?.align, 'center');
  assert.deepEqual(refHeading?.font, { bold: true, italic: false });

  const refEntry = plan.styles[5];
  assert.equal(refEntry?.align, 'left');
  assert.equal(refEntry?.firstLineIndent, -36);
  assert.equal(refEntry?.leftIndent, 36);
  assert.equal(refEntry?.lineSpacing, 24);
});

test('APA 7 — các biến thể tên mục tài liệu tham khảo', () => {
  for (const heading of [
    'Tài liệu tham khảo',
    'DANH MỤC TÀI LIỆU THAM KHẢO',
    'Danh mục tham khảo',
    'References',
    'REFERENCE LIST',
  ]) {
    const plan = planApaLayout([
      { text: `${heading}\r`, inTable: false },
      { text: 'Một mục tham khảo.\r', inTable: false },
    ]);
    assert.equal(plan.styles[0]?.kind, 'apa-ref-heading', heading);
    assert.equal(plan.styles[1]?.kind, 'apa-ref-entry', heading);
  }
});

test('nhãn hiển thị cho mọi kind được tạo ra', () => {
  const admin = planAdminLayout(
    adminParagraphs([
      'CỘNG HÒA XÃ HỘI CHỦ NGHĨA VIỆT NAM',
      'Độc lập - Tự do - Hạnh phúc',
      'Số: 01/QĐ-UBND',
      'Hà Nội, ngày 01 tháng 01 năm 2026',
      'V/v thông báo',
      'QUYẾT ĐỊNH',
      'Về việc thông báo',
      'Kính gửi: Các đơn vị',
      '- Đơn vị A;',
      'Nội dung',
      'TM. ỦY BAN NHÂN DÂN',
      'Nơi nhận:',
      '- Như trên;',
      'PHỤ LỤC I',
      'TÊN PHỤ LỤC',
      '(Kèm theo văn bản)',
    ]),
  );
  const apa = planApaLayout([
    { text: 'Tiêu đề', isCentered: true },
    { text: 'Nội dung' },
    { text: 'TÀI LIỆU THAM KHẢO' },
    { text: 'Một mục' },
  ]);

  for (const style of [...admin.styles, ...apa.styles]) {
    if (!style) continue;
    assert.ok(STYLE_KIND_LABELS[style.kind], `Thiếu nhãn cho ${style.kind}`);
  }
});

test('LAYOUT_GUIDES có mô tả cho cả hai chuẩn', () => {
  assert.ok(LAYOUT_GUIDES.admin.bullets.length >= 4);
  assert.ok(LAYOUT_GUIDES.apa.bullets.length >= 4);
  assert.match(LAYOUT_GUIDES.admin.short, /Times New Roman 14/);
  assert.match(LAYOUT_GUIDES.apa.short, /Times New Roman 12/);
});
