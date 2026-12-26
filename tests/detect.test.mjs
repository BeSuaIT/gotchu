import test from 'node:test';
import assert from 'node:assert/strict';

import { detectStandard, foldVietnamese } from '../src/core/detect.js';

const ADMIN_DOC = `CỘNG HÒA XÃ HỘI CHỦ NGHĨA VIỆT NAM
Độc lập - Tự do - Hạnh phúc

Số: 05/QĐ-UBND
Hà Nội, ngày 05 tháng 01 năm 2026

QUYẾT ĐỊNH
Về việc ban hành Kế hoạch chuyển đổi số

ỦY BAN NHÂN DÂN THÀNH PHỐ HÀ NỘI
Căn cứ Luật Tổ chức chính quyền địa phương;
QUYẾT ĐỊNH:

Điều 1. Ban hành kèm theo Quyết định này Kế hoạch chuyển đổi số.
Nơi nhận:
- Như trên;
- Lưu: VT, VP.`;

const ACADEMIC_DOC = `TÀI LIỆU THAM KHẢO

Nguyễn, V. A. (2020). Nghiên cứu về ngôn ngữ học. Nhà xuất bản Giáo dục.

Smith, J., & Jones, M. (2021). A study of writing. Journal of Writing, 12(3), 45–67.
https://doi.org/10.1234/abcd

Trong nghiên cứu gần đây (Nguyễn, 2020; Smith & Jones, 2021), các tác giả cho thấy...`;

const GENERAL_DOC = `Ghi chú họp nhóm

Minh nói: "Tuần này mình làm phần giao diện – còn phần kiểm thử để sau".
Mọi người đồng ý, và chốt lịch vào thứ Sáu.`;

test('foldVietnamese — bỏ dấu và đ → d', () => {
  assert.equal(foldVietnamese('ĐỘC LẬP - Tự do'), 'doc lap - tu do');
  assert.equal(foldVietnamese('Nguyễn Văn Ánh'), 'nguyen van anh');
});

test('nhận diện văn bản hành chính', () => {
  const result = detectStandard(ADMIN_DOC);
  assert.equal(result.standard, 'admin');
  assert.notEqual(result.confidence, 'low');
  assert.ok(result.reasons.admin.includes('Quốc hiệu Việt Nam'));
  assert.ok(result.scores.admin >= 8);
});

test('nhận diện văn bản học thuật theo Tài liệu tham khảo và trích dẫn', () => {
  const result = detectStandard(ACADEMIC_DOC);
  assert.equal(result.standard, 'apa');
  assert.notEqual(result.confidence, 'low');
  assert.ok(result.reasons.academic.some((label) => label.includes('Tài liệu tham khảo')));
  assert.ok(result.scores.academic >= 7);
});

test('nhận diện References tiếng Anh + DOI', () => {
  const text = `References

Smith, J. (2020). Writing well. https://doi.org/10.1000/xyz
Brown, A. (2019). Another source.`;
  assert.equal(detectStandard(text).standard, 'apa');
});

test('văn bản thông thường → quy định chung', () => {
  const result = detectStandard(GENERAL_DOC);
  assert.equal(result.standard, 'general');
  assert.equal(result.confidence, 'low');
});

test('văn bản rỗng → quy định chung', () => {
  assert.equal(detectStandard('').standard, 'general');
  assert.equal(detectStandard('   ').standard, 'general');
});

test('hồ sơ dự án có Quốc hiệu/Kính gửi → hành chính', () => {
  const text = `CỘNG HÒA XÃ HỘI CHỦ NGHĨA VIỆT NAM
Độc lập - Tự do - Hạnh phúc

TỜ TRÌNH
Về việc phê duyệt chủ trương đầu tư dự án

Kính gửi: Ủy ban nhân dân tỉnh

Nội dung tờ trình...`;
  assert.equal(detectStandard(text).standard, 'admin');
});

test('bản trích hành chính không có Quốc hiệu nhưng có Số + Kính gửi', () => {
  const text = `Số: 12/UBND-VX
V/v tổ chức họp

Kính gửi: Sở Tài chính`;
  assert.equal(detectStandard(text).standard, 'admin');
});

test('bài học thuật có dấu hiệu hành chính nhẹ vẫn ưu tiên học thuật khi điểm cao hơn', () => {
  const text = `Đề tài: Nghiên cứu khoa học

Tài liệu tham khảo
Nguyễn, A. (2020). Tác phẩm. https://doi.org/10.1/abc
Trần, B. (2021). Tác phẩm khác.
Trích dẫn (Nguyễn, 2020) và (Trần, 2021).`;
  assert.equal(detectStandard(text).standard, 'apa');
});
