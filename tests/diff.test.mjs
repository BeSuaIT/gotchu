import test from 'node:test';
import assert from 'node:assert/strict';

import {
  applyHunksToRuns,
  diffHunks,
  rebuildWithRuns,
} from '../src/core/diff.js';
import { normalizeText } from '../src/core/normalize.js';

/** Kiểm tra tính đúng đắn cơ bản của hunks: ghép lại phải ra newText. */
function assertHunksValid(oldText, newText) {
  const hunks = diffHunks(oldText, newText);

  let rebuilt = '';
  let pos = 0;
  for (const hunk of hunks) {
    assert.ok(hunk.start >= pos, 'hunks phải tăng dần và không chồng nhau');
    assert.ok(hunk.end >= hunk.start, 'end phải >= start');
    rebuilt += oldText.slice(pos, hunk.start) + hunk.text;
    pos = hunk.end;
  }
  rebuilt += oldText.slice(pos);
  assert.equal(rebuilt, newText);
  return hunks;
}

test('diffHunks — chuỗi giống nhau không có hunk', () => {
  assert.deepEqual(diffHunks('xin chào', 'xin chào'), []);
  assert.deepEqual(diffHunks('', ''), []);
});

test('diffHunks — thay một ký tự', () => {
  const hunks = assertHunksValid('xin chao', 'xin chào');
  assert.equal(hunks.length, 1);
  assert.deepEqual(hunks[0], { start: 6, end: 7, text: 'à' });
});

test('diffHunks — nhiều thay đổi rời nhau', () => {
  const oldText = 'A – "B" – C';
  const newText = 'A - “B” - C';
  const hunks = assertHunksValid(oldText, newText);
  assert.equal(hunks.length, 4);
});

test('diffHunks — thêm, xóa, thay thế', () => {
  assertHunksValid('abc', 'abXc');
  assertHunksValid('abXc', 'abc');
  assertHunksValid('abc', 'XYZ');
  assertHunksValid('', 'xin chào');
  assertHunksValid('xin chào', '');
  assertHunksValid('aaaa', 'aa');
  assertHunksValid('aa', 'aaaa');
});

test('diffHunks — chuỗi ngẫu nhiên (kiểm tra ghép lại)', () => {
  let seed = 123456789;
  const rand = () => {
    seed = (seed * 1103515245 + 12345) & 0x7fffffff;
    return seed / 0x7fffffff;
  };
  const alphabet = 'abcde “”"–-&, và';
  const randomString = (maxLen) => {
    const len = Math.floor(rand() * maxLen);
    let out = '';
    for (let i = 0; i < len; i += 1) {
      out += alphabet[Math.floor(rand() * alphabet.length)];
    }
    return out;
  };

  for (let i = 0; i < 250; i += 1) {
    const a = randomString(40);
    const b = randomString(40);
    assertHunksValid(a, b);
  }
});

test('diffHunks — văn bản thật sau khi chuẩn hóa', () => {
  const oldText =
    'Sở Kế hoạch & Đầu tư nói: "Chúng tôi chọn A, B, và C – không phải D".';
  const newText = normalizeText(oldText, 'general').text;
  assertHunksValid(oldText, newText);
});

test('applyHunksToRuns — thay đổi nằm gọn trong một run', () => {
  const runs = ['Xin chào ', 'thế giới'];
  const newText = 'Xin chào thế giới!';
  const hunks = diffHunks(runs.join(''), newText);
  assert.deepEqual(applyHunksToRuns(runs, hunks), ['Xin chào ', 'thế giới!']);
});

test('applyHunksToRuns — thay đổi ký tự trong nhiều run, giữ nguyên run khác', () => {
  const runs = ['Ông nói: "', 'xin chào', '", rồi đi.'];
  const oldText = runs.join('');
  const newText = normalizeText(oldText, 'general').text;
  const hunks = diffHunks(oldText, newText);
  const newRuns = applyHunksToRuns(runs, hunks);

  assert.equal(newRuns.join(''), newText);
  assert.equal(newRuns[0], 'Ông nói: “');
  assert.equal(newRuns[1], 'xin chào');
  assert.equal(newRuns[2], '”, rồi đi.');
});

test('applyHunksToRuns — một hunk trải qua nhiều run', () => {
  // "A, " + "và B" → bỏ dấu phẩy và khoảng trắng, thay bằng một khoảng trắng.
  const runs = ['A', ', ', 'và B'];
  const oldText = runs.join('');
  const newText = 'A và B';
  const hunks = diffHunks(oldText, newText);
  const newRuns = applyHunksToRuns(runs, hunks);
  assert.equal(newRuns.join(''), newText);
});

test('applyHunksToRuns — & thành và có thể nằm giữa hai run', () => {
  const runs = ['Sở Kế hoạch ', '&', ' Đầu tư'];
  const oldText = runs.join('');
  const newText = normalizeText(oldText, 'general').text;
  const hunks = diffHunks(oldText, newText);
  const newRuns = applyHunksToRuns(runs, hunks);
  assert.equal(newRuns.join(''), 'Sở Kế hoạch và Đầu tư');
});

test('applyHunksToRuns — run rỗng và nhiều hunk', () => {
  const runs = ['', 'A – B – C', ''];
  const newText = 'A - B - C';
  const hunks = diffHunks(runs.join(''), newText);
  assert.deepEqual(applyHunksToRuns(runs, hunks), ['', 'A - B - C', '']);
});

test('rebuildWithRuns — không làm mất ký tự', () => {
  const cases = [
    [['Sở Kế hoạch ', '&', ' Đầu tư'], 'Sở Kế hoạch và Đầu tư'],
    [['Anh nói "', 'xin chào', '".'], 'Anh nói “xin chào”.'],
    [['A', ', ', 'và B, và C'], 'A và B và C'],
    [[''], ''],
  ];
  for (const [runs, newText] of cases) {
    assert.equal(rebuildWithRuns(runs, newText), newText);
  }
});
