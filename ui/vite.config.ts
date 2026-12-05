import { defineConfig, type Plugin } from 'vite';

// The built page only ever loads its own files. Inline styles stay allowed for the style attributes the
// interface writes; scripts, frames and connections to anything else are refused. Build only: the dev
// server needs its own websocket and inline module for hot reload.
const contentSecurityPolicy = [
  "default-src 'self'",
  "script-src 'self'",
  "style-src 'self' 'unsafe-inline'",
  "img-src 'self' data:",
  "font-src 'self' data:",
  "connect-src 'self'",
  "object-src 'none'",
  "base-uri 'none'",
  "form-action 'none'",
].join('; ');

const securityPolicy = (): Plugin => ({
  name: 'drumtuna-content-security-policy',
  apply: 'build',
  transformIndexHtml: () => [
    { tag: 'meta', attrs: { 'http-equiv': 'Content-Security-Policy', content: contentSecurityPolicy }, injectTo: 'head-prepend' },
  ],
});

// The plugin serves the built files itself, from a zip inside the binary: relative paths only.
export default defineConfig({
  base: './',
  plugins: [securityPolicy()],
  build: {
    target: 'safari15',
    outDir: 'dist',
    emptyOutDir: true,
  },
  server: {
    port: 5173,
    strictPort: true,
  },
});
