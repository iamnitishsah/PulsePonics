/// <reference types="vite/client" />

interface ImportMetaEnv {
  /** Backend origin, Empty = same origin (Vite dev proxy). */
  readonly VITE_API_URL?: string
}

interface ImportMeta {
  readonly env: ImportMetaEnv
}
