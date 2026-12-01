import { existsSync, readFileSync } from "node:fs";
import { join } from "node:path";
import type { Plugin } from "vite";

/** A component the page ships that we did not write. */
export interface Component {
  name: string;
  version: string;
  license: string;
  url: string;
  /** Where it ends up on the page. */
  shippedIn: string;
  /** The licence text the page must carry, or a note when none is required. */
  text: string;
}

interface BuiltComponent {
  name: string;
  version: string;
  license: string;
  url: string;
  shippedIn: string;
  licenseFile: string;
}

interface LockEntry {
  version?: string;
  license?: string;
}

/** Vite and Rolldown add helpers of their own to the bundle, under virtual module ids. */
const VIRTUAL_OWNERS: [RegExp, string][] = [
  [/^vite\//, "vite"],
  [/^__vite-browser-external/, "vite"],
  [/^rolldown\//, "rolldown"],
];

/** The npm package a bundled module or asset comes from, null for our own files. */
export function packageOf(id: string): string | null {
  const clean = id.replace(/^\0/, "").split("?")[0] ?? "";
  const inModules = clean.lastIndexOf("node_modules/");
  if (inModules >= 0) {
    const [scope, name] = clean.slice(inModules + "node_modules/".length).split("/");
    if (scope === undefined || scope === "") return null;
    return scope.startsWith("@") && name !== undefined ? `${scope}/${name}` : scope;
  }
  for (const [pattern, owner] of VIRTUAL_OWNERS) if (pattern.test(clean)) return owner;
  if (clean.startsWith("/") || clean.startsWith("src/") || clean.endsWith(".html") || clean.endsWith(".json")) return null;
  throw new Error(`third-party: cannot tell where the bundled module ${JSON.stringify(id)} comes from`);
}

/** The rows of the npm table of THIRD-PARTY.md: "| name | version | ...". */
export function listedPackages(markdown: string): Map<string, string> {
  const section = markdown.split(/^## /m).find((part) => part.startsWith("Bundled npm packages")) ?? "";
  const rows = new Map<string, string>();
  for (const line of section.split("\n")) {
    const cells = line.split("|").map((cell) => cell.trim().replace(/^`|`$/g, ""));
    const [, name, version] = cells;
    if (name !== undefined && version !== undefined && /^\d/.test(version)) rows.set(name, version);
  }
  return rows;
}

/** Vite's LICENSE also holds the licences of its Node side dependencies, none of which reach the page. */
export function ownLicense(name: string, text: string): string {
  return name === "vite" ? (text.split(/^# Licenses of bundled dependencies/m)[0] ?? text).trim() : text.trim();
}

function escapeHtml(text: string): string {
  return text.replace(/&/g, "&amp;").replace(/</g, "&lt;").replace(/>/g, "&gt;").replace(/"/g, "&quot;");
}

function licenseText(directory: string): string {
  const file = ["LICENSE", "LICENSE.md", "LICENSE.txt", "LICENCE", "OFL.txt"].map((name) => join(directory, name)).find((path) => existsSync(path));
  if (file === undefined) throw new Error(`third-party: no licence file in ${directory}`);
  return readFileSync(file, "utf8");
}

function upstreamOf(directory: string): string {
  const manifest = JSON.parse(readFileSync(join(directory, "package.json"), "utf8")) as { homepage?: string; repository?: string | { url?: string } };
  const repository = typeof manifest.repository === "string" ? manifest.repository : manifest.repository?.url;
  return (manifest.homepage ?? repository ?? "").replace(/^git\+/, "").replace(/\.git$/, "");
}

/** Each bundled npm package, with its version and licence from the lockfile and its licence text. */
export function npmComponents(root: string, packages: Iterable<string>): Component[] {
  const lock = JSON.parse(readFileSync(join(root, "package-lock.json"), "utf8")) as { packages: Record<string, LockEntry> };
  return [...new Set(packages)].sort().map((name) => {
    const entry = lock.packages[`node_modules/${name}`];
    if (entry?.version === undefined || entry.license === undefined) throw new Error(`third-party: ${name} is not in package-lock.json with a licence`);
    const directory = join(root, "node_modules", name);
    return {
      name,
      version: entry.version,
      license: entry.license,
      url: upstreamOf(directory),
      shippedIn: name.startsWith("@fontsource") ? "the fonts of the page" : "helpers in the JavaScript of the page",
      text: ownLicense(name, licenseText(directory)),
    };
  });
}

function builtComponents(root: string): Component[] {
  const listed = JSON.parse(readFileSync(join(root, "third-party", "components.json"), "utf8")) as BuiltComponent[];
  return listed.map(({ licenseFile, ...component }) => ({ ...component, text: readFileSync(join(root, "third-party", licenseFile), "utf8").trim() }));
}

export function renderPage(components: Component[], stylesheet: string): string {
  const rows = components
    .map((c) => `<tr><th scope="row">${escapeHtml(c.name)}</th><td>${escapeHtml(c.version)}</td><td>${escapeHtml(c.license)}</td><td>${escapeHtml(c.shippedIn)}</td><td><a href="${escapeHtml(c.url)}">${escapeHtml(c.url.replace(/^https:\/\//, ""))}</a></td></tr>`)
    .join("\n");
  const texts = components.map((c) => `<section class="notice"><h2>${escapeHtml(c.name)} ${escapeHtml(c.version)}</h2><pre tabindex="0">${escapeHtml(c.text)}</pre></section>`).join("\n");
  return `<!doctype html>
<html lang="en">
  <head>
    <meta charset="utf-8" />
    <meta name="viewport" content="width=device-width, initial-scale=1" />
    <title>Third-party software · antman &amp; giantman</title>
    <meta name="color-scheme" content="dark" />
    <link rel="icon" href="./favicon.svg" type="image/svg+xml" />
    <link rel="stylesheet" href="./${escapeHtml(stylesheet)}" />
  </head>
  <body>
    <div class="page third-party">
      <main>
        <p class="eyebrow"><a href="./">antman &amp; giantman</a></p>
        <h1 class="third-party__title">Third-party software</h1>
        <p class="lede">What this page ships that the project did not write, with the licence texts those components require. The list of npm packages is made from the lockfile at each build.</p>
        <div class="third-party__scroll" tabindex="0" role="region" aria-label="Components">
          <table class="all__table">
            <thead><tr><th scope="col">Component</th><th scope="col">Version</th><th scope="col">Licence</th><th scope="col">Shipped in</th><th scope="col">Upstream</th></tr></thead>
            <tbody>
${rows}
            </tbody>
          </table>
        </div>
${texts}
      </main>
    </div>
  </body>
</html>
`;
}

/**
 * Writes third-party.html next to the page, from the modules and assets that really are in the
 * bundle, and fails the build when THIRD-PARTY.md does not list a bundled npm package at its
 * version: the notice cannot drift from what is shipped.
 */
export function thirdParty(root: string, markdownPath: string): Plugin {
  return {
    name: "antman-third-party",
    apply: "build",
    generateBundle(_options, bundle) {
      const packages: string[] = [];
      let stylesheet = "";
      for (const item of Object.values(bundle)) {
        const ids = item.type === "chunk" ? Object.keys(item.modules) : item.originalFileNames;
        for (const id of ids) {
          const owner = packageOf(id);
          if (owner !== null) packages.push(owner);
        }
        if (item.type === "asset" && item.fileName.endsWith(".css")) stylesheet = item.fileName;
      }
      const npm = npmComponents(root, packages);
      const listed = listedPackages(readFileSync(markdownPath, "utf8"));
      for (const component of npm)
        if (listed.get(component.name) !== component.version)
          this.error(`THIRD-PARTY.md must list ${component.name} ${component.version}, which the page bundles (it lists ${listed.get(component.name) ?? "nothing"})`);
      for (const name of listed.keys())
        if (!npm.some((component) => component.name === name)) this.error(`THIRD-PARTY.md lists ${name}, which the page no longer bundles`);
      this.emitFile({ type: "asset", fileName: "third-party.html", source: renderPage([...builtComponents(root), ...npm], stylesheet) });
    },
  };
}
