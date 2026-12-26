#!/usr/bin/env node
/**
 * Máy chủ tĩnh nhỏ, không phụ thuộc, để xem thử dist/ ngoài Word.
 *
 *   node scripts/serve.mjs [thư-mục] [cổng] [--https]
 *
 * --https dùng chứng chỉ localhost trong ~/.office-addin-dev-certs/ (tạo bằng
 * `npx office-addin-dev-certs install`) để sideload vào Word.
 */
import { createReadStream, existsSync } from 'node:fs';
import { stat, readFile } from 'node:fs/promises';
import { createServer as createHttpServer } from 'node:http';
import { createServer as createHttpsServer } from 'node:https';
import os from 'node:os';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
const args = process.argv.slice(2);
const useHttps = args.includes('--https') || process.env.HTTPS === '1';
const positional = args.filter((arg) => !arg.startsWith('--'));
const dir = path.resolve(root, positional[0] ?? 'dist');
const port = Number(positional[1] ?? process.env.PORT ?? (useHttps ? 3443 : 4173));
const protocol = useHttps ? 'https' : 'http';

const MIME = {
  '.html': 'text/html; charset=utf-8',
  '.css': 'text/css; charset=utf-8',
  '.js': 'text/javascript; charset=utf-8',
  '.mjs': 'text/javascript; charset=utf-8',
  '.json': 'application/json; charset=utf-8',
  '.xml': 'application/xml; charset=utf-8',
  '.svg': 'image/svg+xml',
  '.png': 'image/png',
  '.jpg': 'image/jpeg',
  '.jpeg': 'image/jpeg',
  '.ico': 'image/x-icon',
  '.txt': 'text/plain; charset=utf-8',
  '.md': 'text/markdown; charset=utf-8',
};

async function handler(req, res) {
  try {
    const url = new URL(req.url ?? '/', `${protocol}://${req.headers.host ?? 'localhost'}`);
    let pathname = decodeURIComponent(url.pathname);
    if (pathname.endsWith('/')) pathname += 'index.html';
    const filePath = path.resolve(dir, `.${pathname}`);
    if (filePath !== dir && !filePath.startsWith(dir + path.sep)) {
      res.writeHead(403, { 'Content-Type': 'text/plain; charset=utf-8' });
      res.end('Forbidden');
      return;
    }
    const info = await stat(filePath);
    if (info.isDirectory()) {
      res.writeHead(302, { Location: `${pathname}/` });
      res.end();
      return;
    }
    const ext = path.extname(filePath).toLowerCase();
    res.writeHead(200, {
      'Content-Type': MIME[ext] ?? 'application/octet-stream',
      'Cache-Control': 'no-store',
      'X-Content-Type-Options': 'nosniff',
    });
    createReadStream(filePath).pipe(res);
  } catch {
    res.writeHead(404, { 'Content-Type': 'text/plain; charset=utf-8' });
    res.end('Not found');
  }
}

async function main() {
  /** @type {import('node:http').ServerOptions} */
  let options = {};
  if (useHttps) {
    const certDir = path.join(os.homedir(), '.office-addin-dev-certs');
    const certPath = path.join(certDir, 'localhost.crt');
    const keyPath = path.join(certDir, 'localhost.key');
    if (!existsSync(certPath) || !existsSync(keyPath)) {
      throw new Error(
        'Chưa có chứng chỉ HTTPS local. Chạy trước: npx office-addin-dev-certs install',
      );
    }
    options = { key: await readFile(keyPath), cert: await readFile(certPath) };
  }

  const server = useHttps ? createHttpsServer(options, handler) : createHttpServer(handler);
  server.listen(port, '127.0.0.1', () => {
    console.log(`Gọt Chữ đang chạy tại ${protocol}://localhost:${port}/ (thư mục: ${dir})`);
  });
}

main().catch((error) => {
  console.error(error instanceof Error ? error.message : error);
  process.exitCode = 1;
});
