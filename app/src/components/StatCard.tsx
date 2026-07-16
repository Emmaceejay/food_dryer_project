import type { ReactNode } from 'react';
import styles from './StatCard.module.css';

interface StatCardProps {
  title: string;
  icon?: ReactNode;
  children: ReactNode;
  footer?: ReactNode;
}

export function StatCard({ title, icon, children, footer }: StatCardProps) {
  return (
    <div className={styles.card}>
      <div className={styles.header}>
        {icon}
        <span className={styles.title}>{title}</span>
      </div>
      <div className={styles.body}>{children}</div>
      {footer && <div className={styles.footer}>{footer}</div>}
    </div>
  );
}
