// Firebase project connection — fixed at build time via VITE_FIREBASE_* in
// app/.env (see app/.env.example), same pattern as the MQTT broker config.
// Firestore is a write-only mirror of what MQTT already delivers live: the
// app still reads/controls the dryer over MQTT exclusively — Firestore just
// gets a copy of telemetry/runs/alerts as they arrive, for cross-device
// history and off-device backup. Nothing in the app reads from Firestore.
//
// Optional by design: if no project is configured (fresh clone, no
// app/.env yet), firebaseEnabled is false and every mirror call silently
// no-ops rather than crashing — see firebase/cloudMirror.ts.

import { initializeApp, type FirebaseApp } from 'firebase/app';
import { getFirestore, type Firestore } from 'firebase/firestore';
import { envString } from './envVar';

const firebaseConfig = {
  apiKey: envString('VITE_FIREBASE_API_KEY'),
  authDomain: envString('VITE_FIREBASE_AUTH_DOMAIN'),
  projectId: envString('VITE_FIREBASE_PROJECT_ID'),
  storageBucket: envString('VITE_FIREBASE_STORAGE_BUCKET'),
  messagingSenderId: envString('VITE_FIREBASE_MESSAGING_SENDER_ID'),
  appId: envString('VITE_FIREBASE_APP_ID'),
};

export const firebaseEnabled = Boolean(firebaseConfig.apiKey && firebaseConfig.projectId);

let firestore: Firestore | undefined;

if (firebaseEnabled) {
  const app: FirebaseApp = initializeApp(firebaseConfig);
  firestore = getFirestore(app);
}

export { firestore };
