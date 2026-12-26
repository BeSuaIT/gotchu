#!/usr/bin/env node
/**
 * Tạo bản manifest trỏ về máy chủ HTTPS local để sideload khi phát triển:
 *   dist/manifest.local.xml  (https://localhost:3443/)
 *
 * Yêu cầu: đã chạy `npm run build` và `npx office-addin-dev-certs install`.
 */
import { existsSync } from 'node:fs';
import { mkdir, readFile, writeFile } from 'node:fs/promises';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
const PROD_BASE = 'https://besuait.github.io/gotchu/';
const PROD_ORIGIN = 'https://besuait.github.io';
const LOCAL_ORIGIN = 'https://localhost:3443';

async function main() {
  const manifestPath = path.join(root, 'manifest.xml');
  const original = await readFile(manifestPath, 'utf8');
  const local = original
    .replaceAll(PROD_BASE, `${LOCAL_ORIGIN}/`)
    .replaceAll(PROD_ORIGIN, LOCAL_ORIGIN);

  const distDir = path.join(root, 'dist');
  if (!existsSync(distDir)) {
    await mkdir(distDir, { recursive: true });
  }
  const output = path.join(distDir, 'manifest.local.xml');
  await writeFile(output, local, 'utf8');

  const id = original.match(/<Id>([^<]+)<\/Id>/)?.[1] ?? '<Id>';
  console.log(`Đã tạo ${path.relative(root, output)} trỏ về ${LOCAL_ORIGIN}/`);
  console.log('');
  console.log('Đăng ký với Word trên Windows (đóng Word trước, chạy trong PowerShell):');
  console.log(`  $id = '${id}'`);
  console.log(`  $manifest = (Resolve-Path '.\\dist\\manifest.local.xml').Path`);
  console.log(`  New-Item -Path 'HKCU:\\SOFTWARE\\Microsoft\\Office\\16.0\\Wef\\Developer' -Force | Out-Null`);
  console.log(`  New-ItemProperty -Path 'HKCU:\\SOFTWARE\\Microsoft\\Office\\16.0\\Wef\\Developer' -Name $id -Value $manifest -PropertyType String -Force | Out-Null`);
  console.log('');
  console.log('Gỡ đăng ký sau khi phát triển xong:');
  console.log(`  Remove-ItemProperty -Path 'HKCU:\\SOFTWARE\\Microsoft\\Office\\16.0\\Wef\\Developer' -Name '${id}' -ErrorAction SilentlyContinue`);
}

main().catch((error) => {
  console.error(error instanceof Error ? error.message : error);
  process.exitCode = 1;
});
