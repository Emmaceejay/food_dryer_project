// Single source of truth for the brand colors — light, minimalist,
// enterprise — used by the PWA manifest (vite.config.ts) and mirrored in
// styles/tokens.css's --accent/--surface-0 and index.html's
// <meta name="theme-color"> — CSS custom properties and static HTML
// can't import a .ts value, so those two are kept in sync by hand; this
// constant is what vite.config.ts actually imports.
export const ACCENT = '#18181b';
export const BACKGROUND = '#eef1f6';
