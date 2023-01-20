import { expect, test, type Locator, type Page } from "@playwright/test";
import { mkdtempSync, writeFileSync } from "node:fs";
import { tmpdir } from "node:os";
import { join } from "node:path";

const result = (page: Page) => page.getByRole("region", { name: "Result", exact: true });
const picker = (page: Page) => page.getByRole("region", { name: "Choose a file", exact: true });
const everySample = (page: Page) => page.getByRole("region", { name: "Every sample, live", exact: true });

async function horizontalOverflow(page: Page): Promise<number> {
  return page.evaluate(() => document.documentElement.scrollWidth - window.innerWidth);
}

/** The alpha of an element's computed background colour: 1 when nothing shows through it. */
async function backgroundAlpha(locator: Locator): Promise<number> {
  return locator.evaluate((element) => {
    const channels = getComputedStyle(element).backgroundColor.match(/[\d.]+/g) ?? [];
    return channels.length === 3 ? 1 : Number(channels[3] ?? 0);
  });
}

test.describe("once loaded", () => {
  test.beforeEach(async ({ page }) => {
    await page.goto("/");
    await expect(result(page)).toContainText("Identical");
  });

  test("compresses the song when the page opens and checks every byte", async ({ page }) => {
    await expect(result(page)).toContainText("antman song.txt 1 > song.txt.ant");
    await expect(result(page)).toContainText("All 1,118 bytes came back, in the same order");
    await expect(result(page)).toContainText("Browser gzip");
    await expect(result(page).getByRole("img", { name: /stretches: \d+ identical$/ })).toBeVisible();
    await expect(page.getByRole("button", { name: "Compress a song antman song.txt 1" })).toHaveAttribute("aria-current", "step");
  });

  test("runs a guided step and shows the image model", async ({ page }) => {
    const step = page.getByRole("button", { name: "Compress a picture antman sunset.ppm 3" });
    await step.click();
    await expect(result(page)).toContainText("antman sunset.ppm 3");
    await expect(result(page)).toContainText("Image model");
    await expect(result(page)).toContainText("All 266,989 bytes came back");
    await expect(step).toHaveAttribute("aria-current", "step");
  });

  test("refuses a damaged compressed file", async ({ page }) => {
    await page.getByRole("button", { name: /^Damage a compressed file/ }).click();
    await expect(result(page)).toContainText("Refused, as it should be");
    await expect(result(page)).toContainText(/giantman: song\.txt\.ant: (corrupted|checksum mismatch)/);
    await expect(result(page)).toContainText("exit 84");
  });

  test("checks every sample, live", async ({ page }) => {
    test.slow();
    await everySample(page).getByRole("button", { name: "Run every sample" }).click();
    await expect(everySample(page)).toContainText("13 of 13 samples identical after the round trip.", { timeout: 60_000 });
    await expect(everySample(page).locator("tbody td.is-ok")).toHaveCount(13);
    await expect(everySample(page).locator("tbody td.is-bad")).toHaveCount(0);
    await expect(everySample(page)).toContainText("Stored as it is");
  });

  test("compresses a sample with the type chosen by hand", async ({ page }) => {
    await picker(page).getByRole("radio", { name: "broken.ppm" }).check();
    await expect(picker(page).getByRole("radio", { name: "3 PPM image" })).toBeChecked();
    await picker(page).getByRole("radio", { name: "1 Text" }).check();
    await picker(page).getByRole("button", { name: "Compress and check" }).click();
    await expect(result(page)).toContainText("antman broken.ppm 1");
    await expect(result(page)).toContainText("General model");
    await expect(result(page)).toContainText("Identical");
  });

  test("compresses a file opened by the visitor, without uploading it", async ({ page }) => {
    const requests: string[] = [];
    page.on("request", (request) => requests.push(request.method()));
    const folder = mkdtempSync(join(tmpdir(), "antman-e2e-"));
    const notes = join(folder, "visitor-notes.txt");
    writeFileSync(notes, "Notes written by the browser test.\n".repeat(20));
    await page.locator('input[type="file"]').setInputFiles(notes);
    await expect(result(page)).toContainText("antman visitor-notes.txt 1");
    await expect(result(page)).toContainText("All 700 bytes came back");
    await expect(picker(page).getByRole("group", { name: "Your files" }).getByRole("radio", { name: "visitor-notes.txt" })).toBeChecked();
    expect(requests.filter((method) => method !== "GET")).toEqual([]);
  });

  test("works from the keyboard", async ({ page }) => {
    await page.getByRole("button", { name: /^Compress a picture/ }).focus();
    await page.keyboard.press("Enter");
    await expect(result(page)).toContainText("Image model");
  });

  test("keeps working when the network drops after loading", async ({ page }) => {
    await page.route("**/*", (route) => route.abort());
    await picker(page).getByRole("radio", { name: "article.html" }).check();
    await picker(page).getByRole("button", { name: "Compress and check" }).click();
    await expect(result(page)).toContainText("antman article.html 2");
    await expect(result(page)).toContainText("All 9,310 bytes came back");
  });

  test("fits the screen without horizontal scrolling", async ({ page }) => {
    expect(await horizontalOverflow(page)).toBeLessThanOrEqual(0);
  });
});

test.describe("on a 360 px wide phone", () => {
  test.use({ viewport: { width: 360, height: 780 } });

  test("never scrolls sideways: the wide table scrolls inside its frame", async ({ page }) => {
    test.slow();
    await page.goto("/");
    await expect(result(page)).toContainText("Identical");
    expect(await horizontalOverflow(page)).toBeLessThanOrEqual(0);
    await page.getByRole("button", { name: /^Check every sample/ }).click();
    await expect(everySample(page)).toContainText("13 of 13 samples identical", { timeout: 60_000 });
    expect(await horizontalOverflow(page)).toBeLessThanOrEqual(0);
    const table = everySample(page).getByRole("region", { name: "Results for every sample" });
    const size = await table.evaluate((element) => ({ scroll: element.scrollWidth, visible: element.clientWidth }));
    expect(size.scroll).toBeGreaterThan(size.visible);
  });
});

test.describe("on a 360 px wide phone, whatever the fonts", () => {
  test.use({ viewport: { width: 360, height: 780 } });

  // Fonts render wider on some systems: without the web fonts, the fallback must fit too.
  test("never scrolls sideways with the fallback fonts", async ({ page }) => {
    await page.route("**/*.woff2", (route) => route.abort());
    await page.goto("/");
    await expect(result(page)).toContainText("Identical");
    expect(await horizontalOverflow(page)).toBeLessThanOrEqual(0);
    for (const link of await page.getByRole("list", { name: "Elsewhere" }).first().getByRole("link").all()) {
      const box = await link.boundingBox();
      expect(box?.width).toBeGreaterThanOrEqual(44);
      expect(box?.height).toBeGreaterThanOrEqual(44);
    }
  });
});

test.describe("while loading", () => {
  test("says what to do when the programs cannot be downloaded", async ({ page }) => {
    await page.route("**/*.wasm", (route) => route.abort());
    await page.goto("/");
    await expect(page.getByRole("alert")).toContainText("The demo could not start in this browser.");
    await expect(page.getByRole("alert")).toContainText("Check your connection, then reload the page.");
  });
});

test("turns transitions off for visitors who ask for reduced motion", async ({ page }) => {
  await page.emulateMedia({ reducedMotion: "reduce" });
  await page.goto("/");
  const duration = await page.getByRole("link", { name: "Try it now" }).evaluate((element) => getComputedStyle(element).transitionDuration);
  expect(duration).toBe("0s");
});

const SUBJECT_URL = "https://github.com/Studio-17/Epitech-Subjects/blob/main/Semester-1/B-CPE-110/Antman/Antman/Antman.pdf";

test.describe("the subject", () => {
  test("is linked first in the header, in a new tab", async ({ page }) => {
    await page.goto("/");
    const links = page.getByRole("list", { name: "Elsewhere" }).first().getByRole("link");
    const subject = links.first();
    await expect(subject).toHaveAccessibleName("The Epitech subject: PDF in Studio-17/Epitech-Subjects on GitHub");
    await expect(subject).toHaveAttribute("href", SUBJECT_URL);
    await expect(subject).toHaveAttribute("target", "_blank");
    await expect(subject).toHaveAttribute("rel", "noopener noreferrer");
    const box = await subject.boundingBox();
    expect(box?.height).toBeGreaterThanOrEqual(44);
    await expect(links.nth(1)).toHaveAccessibleName(/Source code on GitHub/);
  });

  test("shows its rules before the demo, with the check of this build", async ({ page }) => {
    await page.goto("/");
    const sections = page.locator("main > section.section");
    await expect(sections.first()).toHaveAttribute("id", "rules");
    const rules = page.getByRole("region", { name: "The subject's rules" });
    await expect(rules.getByRole("list", { name: "Functions the subject authorizes" }).getByRole("listitem")).toHaveText(["open", "read", "write", "close", "malloc", "free", "stat"]);
    await expect(rules.getByRole("link", { name: "Read the subject" })).toHaveAttribute("href", SUBJECT_URL);
    const check = rules.locator(".check");
    if (process.env.EXPECT_FUNCTIONS === "1") {
      await expect(check).toHaveAttribute("data-state", "verified");
      await expect(check).toContainText("7 functions imported, all authorized by the subject");
      await expect(check).toContainText("debian:13-slim");
      await expect(check.getByRole("list", { name: "Makefile rules" }).getByRole("listitem")).not.toHaveCount(0);
      await expect(check.locator(".fn--refused")).toHaveCount(0);
    } else {
      await expect(check).not.toHaveAttribute("data-state", "verified");
      await expect(check).not.toContainText("Verified");
    }
  });
});

test.describe("on a phone under 480 px", () => {
  test.use({ viewport: { width: 360, height: 780 } });

  test("keeps only the icon of the subject button", async ({ page }) => {
    await page.goto("/");
    const label = page.locator(".subject-link__label");
    const box = await label.boundingBox();
    expect(box?.width ?? 0).toBeLessThanOrEqual(1);
    await expect(page.getByRole("link", { name: /The Epitech subject/ })).toBeVisible();
  });
});

test.describe("third-party software", () => {
  const headerLinks = (page: Page) =>
    page.getByRole("list", { name: "Elsewhere" }).getByRole("link").evaluateAll((links) => links.map((link) => [link.getAttribute("href"), link.getAttribute("aria-label")]));

  test("the footer links to what the page ships, with the licence texts", async ({ page }) => {
    await page.goto("/");
    await page.getByRole("contentinfo").getByRole("link", { name: "Third-party software" }).click();
    await expect(page).toHaveURL(/third-party\.html$/);
    await expect(page.getByRole("heading", { level: 1 })).toHaveText("Third-party software");
    for (const name of ["Emscripten runtime", "musl libc", "dlmalloc", "@fontsource-variable/inter", "@fontsource/jetbrains-mono", "rolldown", "vite"])
      await expect(page.getByRole("main").getByRole("link", { name, exact: true })).toBeVisible();
    await expect(page.locator("#emscripten-runtime pre")).toContainText("Permission is hereby granted");
    await expect(page.locator("#musl-libc pre")).toContainText("Rich Felker");
    await expect(page.locator("#dlmalloc")).toContainText("public domain");
    await expect(page.locator("#fontsource-jetbrains-mono pre")).toContainText("SIL OPEN FONT LICENSE");
  });

  test("renders the header with the home page's fonts, without a script", async ({ page }) => {
    const header = async (path: string) => {
      await page.goto(path);
      await page.evaluate(() => document.fonts.ready);
      return page.locator(".brand__name").evaluate((name) => {
        const style = getComputedStyle(name);
        const loaded = [...document.fonts].filter((face) => face.status === "loaded").map((face) => face.family.replace(/"/g, ""));
        return { family: style.fontFamily, size: style.fontSize, weight: style.fontWeight, width: name.getBoundingClientRect().width, inter: loaded.includes("Inter Variable") };
      });
    };
    const home = await header("/");
    expect(home.inter).toBe(true);
    expect(await header("/third-party.html")).toEqual(home);
    await page.evaluate(() => document.fonts.ready);
    expect(await page.evaluate(() => [...document.fonts].some((face) => face.family.replace(/"/g, "") === "JetBrains Mono" && face.status === "loaded"))).toBe(true);
    await expect(page.locator("script")).toHaveCount(0);
  });

  test("keeps the full header, and the back row under it at the left of the content", async ({ page }) => {
    await page.goto("/");
    const home = await headerLinks(page);
    await page.goto("/third-party.html");
    expect(await headerLinks(page)).toEqual(home);
    const back = page.getByRole("link", { name: "Back to the demo" });
    await expect(page.locator(".page > *").first()).toHaveClass("back-row");
    const [header, button, content] = await Promise.all([page.locator(".topbar").boundingBox(), back.boundingBox(), page.getByRole("main").boundingBox()]);
    expect(button?.x).toBe(content?.x);
    expect(button?.y).toBeGreaterThan((header?.y ?? 0) + (header?.height ?? 0));
    expect(button?.y).toBeLessThan(content?.y ?? 0);
    expect(button?.height).toBe(44);
    await back.click();
    await expect(page.getByRole("heading", { level: 1 })).toContainText("antman");
  });
});

test.describe("third-party software on small screens", () => {
  for (const width of [360, 320]) {
    test.describe(`${width} px wide`, () => {
      test.use({ viewport: { width, height: 740 } });

      test("shows the header, the back row, and no sideways scrolling", async ({ page }) => {
        await page.goto("/third-party.html");
        for (const name of [/The Epitech subject/, /Source code on GitHub/, /on LinkedIn/]) await expect(page.getByRole("link", { name })).toBeVisible();
        const back = page.getByRole("link", { name: "Back to the demo" });
        await expect(back).toBeVisible();
        const box = await back.boundingBox();
        expect(box?.height).toBe(44);
        // Under 360 px only the icon shows, in a 44 px square; the name stays.
        if (width < 360) expect(box?.width).toBe(44);
        else await expect(back.getByText("Back", { exact: true })).toBeVisible();
        expect(await horizontalOverflow(page)).toBeLessThanOrEqual(0);
      });
    });
  }
});

test.describe("nothing shows through what covers the page", () => {
  for (const path of ["/", "/third-party.html"]) {
    test(`the header, over the content scrolling under it on ${path}`, async ({ page }) => {
      await page.goto(path);
      const header = page.locator(".topbar");
      await page.evaluate(() => window.scrollTo(0, document.documentElement.scrollHeight / 2));
      await expect.poll(() => page.evaluate(() => window.scrollY)).toBeGreaterThan(0);
      expect((await header.boundingBox())?.y).toBe(0);
      expect(await backgroundAlpha(header)).toBe(1);
    });
  }

  test("the overlay shown while a file is dragged over the page", async ({ page }) => {
    await page.goto("/");
    await page.evaluate(() => window.scrollTo(0, document.documentElement.scrollHeight / 2));
    await page.locator("body").dispatchEvent("dragover");
    const overlay = page.locator(".drop-overlay");
    await expect(overlay).toHaveCSS("opacity", "1");
    expect(await backgroundAlpha(overlay)).toBe(1);
    await page.locator("body").dispatchEvent("drop");
    await expect(overlay).toHaveCSS("opacity", "0");
  });
});

test("the header links to the source code and to LinkedIn, in a new tab", async ({ page }) => {
  await page.goto("/");
  const github = page.getByRole("link", { name: /Source code on GitHub/ });
  const linkedin = page.getByRole("link", { name: /on LinkedIn/ });
  await expect(github).toHaveAttribute("href", "https://github.com/arthurepitech/antman");
  await expect(linkedin).toHaveAttribute("href", "https://www.linkedin.com/in/arthur-dossantos-tech/");
  for (const link of [github, linkedin]) {
    await expect(link).toHaveAttribute("target", "_blank");
    await expect(link).toHaveAttribute("rel", "noopener noreferrer");
    await expect(link).toHaveAttribute("aria-label", /\(opens in a new tab\)$/);
    const box = await link.boundingBox();
    expect(box?.width).toBeGreaterThanOrEqual(44);
    expect(box?.height).toBeGreaterThanOrEqual(44);
  }
});
