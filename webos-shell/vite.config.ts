import { defineConfig } from 'vitest/config';
import react from '@vitejs/plugin-react';
import { existsSync } from 'node:fs';
import { fileURLToPath, URL } from 'node:url';

const hasLinuxImage = existsSync(new URL('./public/vm/alpine-state.bin.zst', import.meta.url))
  && existsSync(new URL('./public/vm/alpine-fs.json', import.meta.url));

export default defineConfig({
  plugins: [react()],
  define: { 'import.meta.env.WEBOS_LINUX_IMAGE': JSON.stringify(hasLinuxImage) },
  resolve: {
    alias: { '@': fileURLToPath(new URL('./src', import.meta.url)) },
  },
  server: {
    host: '127.0.0.1',
    port: 4320,
    strictPort: true,
    hmr: process.env.WEBOS_HMR === 'off' ? false : undefined, /** WEBOS_HMR=off: edits only show on a manual reload (no automatic reboots while files change in bulk). */
  },
  preview: { host: '127.0.0.1', port: 4320, strictPort: true },
  test: {
    environment: 'jsdom',
  },
});
