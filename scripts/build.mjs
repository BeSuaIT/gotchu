#!/usr/bin/env node
/**
 * Dựng thư mục dist/ tĩnh để triển khai GitHub Pages.
 * Không cần bundler: trình duyệt tải trực tiếp ES module.
 */
import { cp, mkdir, readFile, rm, writeFile } from 'node:fs/promises';
import { existsSync } from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
const src = path.join(root, 'src');
const dist = path.join(root, 'dist');
const assets = path.join(root, 'assets');
const manifestPath = path.join(root, 'manifest.xml');

const SITE_BASE = 'https://besuait.github.io/gotchu/';

async function main() {
  await rm(dist, { recursive: true, force: true });
  await mkdir(dist, { recursive: true });

  // Trang, CSS, JS của task pane + function file.
  for (const file of [
    'index.html',
    'commands.html',
    'taskpane.css',
    'taskpane.js',
    'commands.js',
    'word-adapter.js',
  ]) {
    await cp(path.join(src, file), path.join(dist, file));
  }

  // Bộ quy tắc thuần (dùng chung với kiểm thử).
  await cp(path.join(src, 'core'), path.join(dist, 'core'), { recursive: true });

  // Biểu tượng và tài nguyên tĩnh.
  await cp(assets, path.join(dist, 'assets'), { recursive: true });

  // Manifest để người dùng tải trực tiếp từ GitHub Pages.
  const manifest = await readFile(manifestPath, 'utf8');
  await cp(manifestPath, path.join(dist, 'manifest.xml'));

  // GitHub Pages không chạy Jekyll cho thư mục có file bắt đầu bằng "_".
  await writeFile(path.join(dist, '.nojekyll'), '');

  // --- Kiểm tra các tài nguyên manifest trỏ tới đã có trong dist ------------
  const manifestUrls = [...manifest.matchAll(/https:\/\/besuait\.github\.io\/gotchu\/([^"<\s]+)/g)].map(
    (match) => match[1],
  );
  const missing = [];
  for (const rel of new Set(manifestUrls)) {
    if (rel === '' || rel === 'manifest.xml') continue;
    if (!existsSync(path.join(dist, rel))) missing.push(rel);
  }
  if (missing.length > 0) {
    throw new Error(`Manifest trỏ tới tệp chưa được dựng trong dist/: ${missing.join(', ')}`);
  }

  // --- Kiểm tra nhanh các tham chiếu nội bộ trong index.html ----------------
  const html = await readFile(path.join(dist, 'index.html'), 'utf8');
  const localRefs = [...html.matchAll(/(?:href|src)="\.\/([^"#?]+)"/g)].map((match) => match[1]);
  for (const rel of new Set(localRefs)) {
    if (!existsSync(path.join(dist, rel))) {
      throw new Error(`index.html trỏ tới tệp chưa có trong dist/: ${rel}`);
    }
  }

  console.log('Đã dựng dist/:');
  console.log(`  - ${manifestUrls.length} URL manifest đã kiểm tra (nền tảng ${SITE_BASE})`);
  console.log(`  - ${localRefs.length} tham chiếu nội bộ trong index.html đã kiểm tra`);
  console.log('  - Sẵn sàng: npm run serve, hoặc push lên nhánh main để GitHub Pages tự triển khai.');
}

main().catch((error) => {
  console.error(error instanceof Error ? error.message : error);
  process.exitCode = 1;
});
