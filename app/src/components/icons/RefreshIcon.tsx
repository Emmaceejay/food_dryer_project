import type { SVGProps } from 'react';
import styles from './RefreshIcon.module.css';

interface RefreshIconProps extends SVGProps<SVGSVGElement> {
  spinning?: boolean;
}

/** A circular-arrows glyph that spins briefly via CSS animation while `spinning`. */
export function RefreshIcon({ spinning, className, ...props }: RefreshIconProps) {
  const classes = [styles.icon, spinning ? styles.spinning : '', className].filter(Boolean).join(' ');

  return (
    <svg
      viewBox="0 0 24 24"
      width="1em"
      height="1em"
      fill="none"
      stroke="currentColor"
      strokeWidth={2}
      strokeLinecap="round"
      strokeLinejoin="round"
      aria-hidden="true"
      className={classes}
      {...props}
    >
      <path d="M20 11a8 8 0 0 0-14.93-3.36M4 4v4.5h4.5" />
      <path d="M4 13a8 8 0 0 0 14.93 3.36M20 20v-4.5h-4.5" />
    </svg>
  );
}
