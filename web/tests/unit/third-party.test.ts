import { readFileSync } from "node:fs";
import { fileURLToPath } from "node:url";
import { describe, expect, it } from "vitest";
import { listedPackages, npmComponents, ownLicense, packageOf, renderPage } from "../../build/third-party";

const WEB = fileURLToPath(new URL("../../", import.meta.url));

describe("packageOf", () => {
  it("names the npm package of a bundled file", () => {
    expect(packageOf("/repo/web/node_modules/@fontsource/jetbrains-mono/files/a.woff2")).toBe("@fontsource/jetbrains-mono");
    expect(packageOf("/repo/web/node_modules/vite/dist/client/env.mjs")).toBe("vite");
    expect(packageOf("/repo/node_modules/a/node_modules/b/index.js?v=1")).toBe("b");
  });

  it("knows the helpers Vite and Rolldown add under virtual ids", () => {
    expect(packageOf("\0vite/modulepreload-polyfill.js")).toBe("vite");
    expect(packageOf("__vite-browser-external")).toBe("vite");
    expect(packageOf("\0rolldown/runtime.js")).toBe("rolldown");
  });

  it("leaves our own files out, and refuses a module it cannot place", () => {
    expect(packageOf("/repo/web/src/main.ts")).toBeNull();
    expect(packageOf("src/wasm/antman.wasm")).toBeNull();
    expect(packageOf("index.html")).toBeNull();
    expect(() => packageOf("\0some-plugin/helper.js")).toThrow(/cannot tell where/);
  });
});

describe("listedPackages", () => {
  it("reads the npm table of THIRD-PARTY.md only", () => {
    const markdown = "## Compiled\n\n| musl | 1.2.5 | MIT |\n\n## Bundled npm packages\n\n| Package | Version |\n|---|---|\n| `vite` | 8.4.0 | MIT |\n| `rolldown` | 1.0.0 | MIT |\n";
    expect([...listedPackages(markdown)]).toEqual([
      ["vite", "8.4.0"],
      ["rolldown", "1.0.0"],
    ]);
  });

  it("matches the repository's THIRD-PARTY.md with the lockfile", () => {
    const listed = listedPackages(readFileSync(new URL("../../../THIRD-PARTY.md", import.meta.url), "utf8"));
    const components = npmComponents(WEB, listed.keys());
    for (const component of components) expect(listed.get(component.name)).toBe(component.version);
    expect(components.map((component) => component.name)).toEqual(expect.arrayContaining(["@fontsource-variable/inter", "@fontsource/jetbrains-mono", "vite"]));
  });
});

describe("npmComponents", () => {
  it("takes the version and licence from the lockfile, and the licence text from the package", () => {
    const [inter] = npmComponents(WEB, ["@fontsource-variable/inter"]);
    expect(inter).toMatchObject({ name: "@fontsource-variable/inter", license: "OFL-1.1", shippedIn: "the fonts of the page" });
    expect(inter?.text).toMatch(/SIL OPEN FONT LICENSE/i);
  });

  it("keeps only Vite's own licence, not those of its Node side dependencies", () => {
    expect(ownLicense("vite", "MIT License\nVite\n\n# Licenses of bundled dependencies\nother")).toBe("MIT License\nVite");
    expect(ownLicense("rolldown", " MIT \n")).toBe("MIT");
  });
});

describe("renderPage", () => {
  it("escapes the texts it shows", () => {
    const page = renderPage([{ name: "a <b>", version: "1", license: "MIT", url: "https://example.org/x", shippedIn: "here", text: "Copyright <me> & co" }], "assets/index.css");
    expect(page).toContain("a &lt;b&gt;");
    expect(page).toContain("Copyright &lt;me&gt; &amp; co");
    expect(page).toContain('href="./assets/index.css"');
    expect(page).not.toContain("<script");
  });
});
