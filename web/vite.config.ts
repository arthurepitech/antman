import { fileURLToPath } from "node:url";
import { defineConfig } from "vitest/config";
import { thirdParty } from "./scripts/third-party.ts";

export default defineConfig({
  base: "./",
  plugins: [thirdParty(fileURLToPath(new URL(".", import.meta.url)), fileURLToPath(new URL("../THIRD-PARTY.md", import.meta.url)))],
  // The authorized functions are read from subject/, at the root of the repository.
  server: { fs: { allow: [".", "../subject"] } },
  build: {
    target: "es2022",
    assetsInlineLimit: 0,
    rolldownOptions: { input: { index: "index.html", "third-party": "third-party.html" } },
  },
  test: {
    include: ["tests/unit/**/*.test.ts", "tests/integration/**/*.test.ts"],
    environment: "node",
  },
});
