import test from 'node:test';
import assert from 'node:assert/strict';

import {
  emptyCounts,
  normalizeAmpersands,
  normalizeBlock,
  normalizeCommaBeforeVa,
  normalizeDashes,
  normalizeNumericRanges,
  normalizeQuotes,
  normalizeText,
  totalChanges,
} from '../src/core/normalize.js';

test('V01 — gạch dài, en dash, dấu trừ và biến thể Unicode về gạch nối ngắn', () => {
  const result = normalizeDashes('A — B – C − D ‒ E ― F');
  assert.equal(result.text, 'A - B - C - D - E - F');
  assert.equal(result.count, 5);

  assert.equal(normalizeText('2020–2025', 'general').text, '2020-2025');
  assert.equal(normalizeText('2020—2025', 'admin').text, '2020-2025');
  assert.equal(normalizeText('mức −5', 'general').text, 'mức -5');
  assert.equal(normalizeText('A - B', 'general').text, 'A - B');
});

test('V02 — nháy kép thẳng thành nháy kép cong', () => {
  assert.equal(
    normalizeQuotes('Anh ấy nói "xin chào".').text,
    'Anh ấy nói “xin chào”.',
  );
  assert.equal(
    normalizeQuotes('"Đừng đi", anh nói.').text,
    '“Đừng đi”, anh nói.',
  );
  assert.equal(
    normalizeQuotes('Anh ấy nói: "Đừng đi".').text,
    'Anh ấy nói: “Đừng đi”.',
  );
});

test('V05 — trích lồng dùng nháy đơn cong; nháy đơn cấp ngoài thành nháy kép cong', () => {
  assert.equal(
    normalizeQuotes('"Nó bảo \'đi đi\'."').text,
    '“Nó bảo ‘đi đi’.”',
  );
  assert.equal(normalizeQuotes("'Xin chào'").text, '“Xin chào”');
  assert.equal(normalizeQuotes('‘Xin chào’').text, '“Xin chào”');
  assert.equal(
    normalizeQuotes('"Ông ấy nói \'xin chào\', rồi đi."').text,
    '“Ông ấy nói ‘xin chào’, rồi đi.”',
  );
  assert.equal(
    normalizeQuotes('\'Nó bảo "đi đi".\'').text,
    '“Nó bảo ‘đi đi’.”',
  );
});

test('V02/V05 — nháy kép lồng nhau bằng nháy thẳng cũng thành nháy đơn cong', () => {
  assert.equal(
    normalizeQuotes('"outer "inner" outer"').text,
    '“outer ‘inner’ outer”',
  );
});

test('Apostrophe tiếng Anh được giữ nguyên', () => {
  const text = "client's don't students' rock 'n' roll";
  const result = normalizeQuotes(text);
  assert.equal(result.text, text);
  assert.equal(result.count, 0);

  assert.equal(normalizeQuotes('"client\'s file"').text, '“client\'s file”');
  assert.equal(
    normalizeQuotes('"students\' rights"').text,
    '“students\' rights”',
  );
});

test('Nháy cong đã đúng là idempotent', () => {
  const samples = [
    '“Xin chào”',
    '“Nó bảo ‘đi đi’.”',
    '“Ông ấy nói ‘xin chào’, rồi đi.”',
    'Anh ấy nói “xin chào”.',
    '“client\'s file”',
  ];
  for (const sample of samples) {
    const once = normalizeQuotes(sample);
    const twice = normalizeQuotes(once.text);
    assert.equal(twice.text, sample);
    assert.equal(twice.count, 0);
  }
});

test('V03 — thay & bằng "và" trong phần tiếng Việt', () => {
  assert.equal(
    normalizeAmpersands('Sở Kế hoạch & Đầu tư').text,
    'Sở Kế hoạch và Đầu tư',
  );
  assert.equal(
    normalizeAmpersands('Nguyễn Văn A & Trần Thị B').text,
    'Nguyễn Văn A và Trần Thị B',
  );
  assert.equal(
    normalizeAmpersands('Nghiên cứu & phát triển').text,
    'Nghiên cứu và phát triển',
  );
  assert.equal(normalizeAmpersands('Bộ NN & PTNT').text, 'Bộ NN và PTNT');
  assert.equal(normalizeAmpersands('A & B').text, 'A và B');
  assert.equal(normalizeAmpersands('Sở&Đầu tư').text, 'Sở và Đầu tư');
  assert.equal(normalizeAmpersands('& Đầu tư').text, 'Và Đầu tư');
});

test('V03 — giữ & trong tên riêng, từ viết tắt và token tiếng Anh', () => {
  for (const sample of [
    'Johnson & Johnson',
    'Apple & Google',
    'Research & Development',
    'R&D',
    'AT&T',
    'P&G',
    'M&A',
    'Q&A',
    'A&B',
    'https://example.com/?a=1&b=2',
    'Samsung & LG',
  ]) {
    const result = normalizeAmpersands(sample);
    assert.equal(result.text, sample, sample);
    assert.equal(result.count, 0, sample);
  }
});

test('V04 — bỏ dấu phẩy trước "và"', () => {
  assert.equal(normalizeCommaBeforeVa('A, B, và C').text, 'A, B và C');
  assert.equal(normalizeCommaBeforeVa('A, B,và C').text, 'A, B và C');
  assert.equal(normalizeCommaBeforeVa('A,   Và B').text, 'A và B');
  assert.equal(normalizeCommaBeforeVa('A, vàng B').text, 'A, vàng B');
  assert.equal(normalizeCommaBeforeVa('A, và B, và C').text, 'A và B và C');
  assert.equal(normalizeCommaBeforeVa('A, B và C').text, 'A, B và C');
});

test('Quy định chung — phối hợp V01–V05', () => {
  const input =
    'Sở Kế hoạch & Đầu tư nói: "Chúng tôi chọn A, B, và C – không phải D".';
  const result = normalizeText(input, 'general');
  assert.equal(
    result.text,
    'Sở Kế hoạch và Đầu tư nói: “Chúng tôi chọn A, B và C - không phải D”.',
  );
  assert.deepEqual(result.counts, {
    dash: 1,
    quote: 2,
    ampersand: 1,
    commaBeforeVa: 1,
    pageRange: 0,
  });
  assert.equal(totalChanges(result.counts), 5);
  // Chạy lại không đổi gì.
  const again = normalizeText(result.text, 'general');
  assert.equal(again.text, result.text);
  assert.deepEqual(again.counts, emptyCounts());
});

test('Hành chính — dùng cùng quy tắc ký tự, dấu câu với Quy định chung', () => {
  const input = 'Công văn số 05/UBND-VP & "Kính gửi: A, B, và C" — năm 2025.';
  const result = normalizeText(input, 'admin');
  assert.equal(
    result.text,
    'Công văn số 05/UBND-VP và “Kính gửi: A, B và C” - năm 2025.',
  );
  assert.equal(result.counts.ampersand, 1);
});

test('APA 7 — giữ &, không bỏ phẩy trước và, đổi khoảng số sang en dash', () => {
  const input =
    'Tỷ lệ (Nguyễn & Trần, 2020) đạt 45-67% trong giai đoạn 2020 - 2025; Sở Kế hoạch & Đầu tư, A, B, và C.';
  const result = normalizeText(input, 'apa');
  assert.equal(
    result.text,
    'Tỷ lệ (Nguyễn & Trần, 2020) đạt 45–67% trong giai đoạn 2020–2025; Sở Kế hoạch & Đầu tư, A, B, và C.',
  );
  assert.deepEqual(result.counts, {
    dash: 0,
    quote: 0,
    ampersand: 0,
    commaBeforeVa: 0,
    pageRange: 2,
  });
});

test('APA 7 — nháy cong, trích lồng, giữ apostrophe; không đụng số điện thoại', () => {
  const input =
    'Tác giả viết "kết quả \'rất tốt\'" (client\'s view), liên hệ 0901-234-567, trang 45–67.';
  const result = normalizeText(input, 'apa');
  assert.equal(
    result.text,
    'Tác giả viết “kết quả ‘rất tốt’” (client\'s view), liên hệ 0901-234-567, trang 45–67.',
  );
  assert.equal(result.counts.quote, 4);
  assert.equal(result.counts.pageRange, 0);
});

test('APA 7 — khoảng số có sẵn en dash và khoảng trắng', () => {
  assert.equal(normalizeNumericRanges('tr. 45 – 67').text, 'tr. 45–67');
  assert.equal(normalizeNumericRanges('tr. 45–67').text, 'tr. 45–67');
  assert.equal(normalizeNumericRanges('tr. 45 - 67').text, 'tr. 45–67');
  assert.equal(normalizeNumericRanges('(2019-2024)').text, '(2019–2024)');
  assert.equal(normalizeNumericRanges('COVID-19').text, 'COVID-19');
  assert.equal(normalizeNumericRanges('-12').text, '-12');
  assert.equal(
    normalizeNumericRanges('ĐT: 024-3123-4567').text,
    'ĐT: 024-3123-4567',
  );
});

test('normalizeBlock — mỗi dòng độc lập, trạng thái nháy không rò sang dòng sau', () => {
  const input = 'Anh nói "a".\r\nChị nói "b".\n';
  const result = normalizeBlock(input, 'general');
  assert.equal(result.text, 'Anh nói “a”.\nChị nói “b”.\n');
  assert.equal(result.counts.quote, 4);
});

test('V02/V05 — nháy đơn cấp ngoài và trích lồng trong câu tiếng Việt', () => {
  assert.equal(
    normalizeQuotes("Anh ấy nói 'Đừng đi'.").text,
    'Anh ấy nói “Đừng đi”.',
  );
  assert.equal(
    normalizeQuotes('"Anh ấy nói: \'Đừng đi\'."').text,
    '“Anh ấy nói: ‘Đừng đi’.”',
  );
  assert.equal(
    normalizeQuotes('Ông ấy viết "client\'s file" trong báo cáo.').text,
    'Ông ấy viết “client\'s file” trong báo cáo.',
  );
});

test('V01 — gạch nối trong từ ghép và khoảng không có khoảng trắng', () => {
  assert.equal(normalizeText('A–B', 'general').text, 'A-B');
  assert.equal(normalizeText('2020–2025', 'apa').text, '2020–2025');
  assert.equal(normalizeText('A-B', 'general').text, 'A-B');
});

test('V03 — tên riêng tiếng Anh và viết tắt trong câu tiếng Việt', () => {
  assert.equal(
    normalizeAmpersands('Đối tác Johnson & Johnson và R&D hợp tác với Sở & Ban.').text,
    'Đối tác Johnson & Johnson và R&D hợp tác với Sở và Ban.',
  );
  assert.equal(normalizeAmpersands('UBND & CP').text, 'UBND và CP');
  assert.equal(
    normalizeAmpersands('Nhóm Research & Development').text,
    'Nhóm Research & Development',
  );
});

test('V03 + V04 — kết hợp khi & đứng sau dấu phẩy', () => {
  const result = normalizeText('A, & B', 'general');
  assert.equal(result.text, 'A và B');
  assert.equal(result.counts.ampersand, 1);
  assert.equal(result.counts.commaBeforeVa, 1);
});

test('APA 7 — idempotent trên văn bản trộn tiếng Việt và tiếng Anh', () => {
  const input =
    'Smith & Jones (2021) viết "feedback \'cụ thể\'" (tr. 45-67); xem thêm 2018 - 2023 và 2020–2025.';
  const once = normalizeText(input, 'apa');
  assert.equal(
    once.text,
    'Smith & Jones (2021) viết “feedback ‘cụ thể’” (tr. 45–67); xem thêm 2018–2023 và 2020–2025.',
  );
  const twice = normalizeText(once.text, 'apa');
  assert.equal(twice.text, once.text);
  assert.deepEqual(twice.counts, emptyCounts());
});

test('normalizeBlock — giữ dòng trống, không thêm/xóa dòng', () => {
  assert.equal(normalizeBlock('', 'general').text, '');
  assert.equal(normalizeBlock('a\n\nb', 'general').text, 'a\n\nb');
  assert.equal(normalizeBlock('\n', 'general').text, '\n');
  assert.equal(normalizeBlock('a\n', 'general').text, 'a\n');
});
