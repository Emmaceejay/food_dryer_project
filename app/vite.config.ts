import { defineConfig } from 'vite';
import react from '@vitejs/plugin-react';
import { VitePWA } from 'vite-plugin-pwa';
import { BACKGROUND } from './src/theme.ts';

// https://vite.dev/config/
export default defineConfig({
  plugins: [
    react(),
    VitePWA({
      registerType: 'autoUpdate',
      includeAssets: ['favicon.svg'],
      manifest: {
        name: 'Food Dryer Control',
        short_name: 'Dryer',
        description: 'Control panel and drying-progress dashboard for the solar-powered food dryer',
        theme_color: BACKGROUND,
        background_color: BACKGROUND,
        display: 'standalone',
        start_url: '/',
        icons: [
          { src: 'icons/icon-192.png', sizes: '192x192', type: 'image/png' },
          { src: 'icons/icon-512.png', sizes: '512x512', type: 'image/png' },
          { src: 'icons/icon-maskable-512.png', sizes: '512x512', type: 'image/png', purpose: 'maskable' },
        ],
      },
      workbox: {
        // No HTTP API to cache — MQTT runs over a persistent WebSocket that
        // fetch-interception never touches, so live data is never at risk of
        // being cached/replayed. Only the app shell is precached.
        globPatterns: ['**/*.{js,css,html,svg,png,ico,woff2}'],
        navigateFallback: '/index.html',
      },
    }),
  ],
});
