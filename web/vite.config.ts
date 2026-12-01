import { defineConfig } from "vitest/config";

export default defineConfig({
  base: "./",
  // The authorized functions are read from subject/, at the root of the repository.
  server: { fs: { allow: [".", "../subject"] } },
  build: {
    target: "es2022",
    assetsInlineLimit: 0,
  },
  test: {
    include: ["tests/unit/**/*.test.ts", "tests/integration/**/*.test.ts"],
    environment: "node",
  },
});
