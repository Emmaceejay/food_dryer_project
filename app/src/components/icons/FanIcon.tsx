import type { SVGProps } from 'react';
import styles from './FanIcon.module.css';

interface FanIconProps extends SVGProps<SVGSVGElement> {
  spinning?: boolean;
}

/** A blade-style fan glyph that spins via CSS animation while `spinning`. */
export function FanIcon({ spinning, className, ...props }: FanIconProps) {
  const classes = [styles.icon, spinning ? styles.spinning : '', className].filter(Boolean).join(' ');

  return (
    <svg
      viewBox="0 0 24 24"
      width="1em"
      height="1em"
      fill="none"
      stroke="currentColor"
      strokeWidth={1.6}
      strokeLinecap="round"
      strokeLinejoin="round"
      aria-hidden="true"
      className={classes}
      {...props}
    >
      <path d="M12 12c0-3.5-1.5-7-4-8-2 1.5-2 5 0 7 1 .8 2.5 1.2 4 1Z" />
      <path d="M12 12c3.5 0 7-1.5 8-4-1.5-2-5-2-7 0-.8 1-1.2 2.5-1 4Z" />
      <path d="M12 12c0 3.5 1.5 7 4 8 2-1.5 2-5 0-7-1-.8-2.5-1.2-4-1Z" />
      <path d="M12 12c-3.5 0-7 1.5-8 4 1.5 2 5 2 7 0 .8-1 1.2-2.5 1-4Z" />
      <circle cx="12" cy="12" r="1.6" fill="currentColor" stroke="none" />
    </svg>
  );
}
