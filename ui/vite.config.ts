import { defineConfig, loadEnv, type HtmlTagDescriptor, type Plugin } from 'vite';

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

// Only for the live demo on GitHub Pages, whose workflow sets DRUMTUNA_PAGES_URL: a description and a
// card for links shared on social networks and in chats. The plugin's own build gets neither.
const shareTags = (pagesUrl: string | undefined): Plugin => ({
  name: 'drumtuna-share-tags',
  apply: 'build',
  transformIndexHtml: () => {
    if (!pagesUrl) return [];
    const title = 'DrumTuna, a tuner that understands drums';
    const description =
      'Try DrumTuna in your browser on simulated strikes: the free drum tuner plugin for macOS that reads note and cents, evens out every lug and plans your tom intervals.';
    const meta = (attrs: Record<string, string>): HtmlTagDescriptor => ({ tag: 'meta', attrs, injectTo: 'head' });
    return [
      meta({ name: 'description', content: description }),
      meta({ property: 'og:type', content: 'website' }),
      meta({ property: 'og:title', content: title }),
      meta({ property: 'og:description', content: description }),
      meta({ property: 'og:url', content: pagesUrl }),
      meta({ property: 'og:image', content: new URL('social-preview.png', pagesUrl).href }),
      meta({ property: 'og:image:width', content: '1280' }),
      meta({ property: 'og:image:height', content: '640' }),
      meta({ name: 'twitter:card', content: 'summary_large_image' }),
    ];
  },
});

// The plugin serves the built files itself, from a zip inside the binary: relative paths only.
export default defineConfig(({ mode }) => ({
  base: './',
  plugins: [securityPolicy(), shareTags(loadEnv(mode, '.', 'DRUMTUNA_').DRUMTUNA_PAGES_URL)],
  build: {
    target: 'safari15',
    outDir: 'dist',
    emptyOutDir: true,
  },
  server: {
    port: 5173,
    strictPort: true,
  },
}));
