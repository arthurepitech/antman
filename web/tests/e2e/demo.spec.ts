import { expect, test, type Page } from "@playwright/test";
import { mkdtempSync, writeFileSync } from "node:fs";
import { tmpdir } from "node:os";
import { join } from "node:path";

const result = (page: Page) => page.getByRole("region", { name: "Result", exact: true });
const picker = (page: Page) => page.getByRole("region", { name: "Choose a file", exact: true });
const everySample = (page: Page) => page.getByRole("region", { name: "Every sample, live", exact: true });

async function horizontalOverflow(page: Page): Promise<number> {
  return page.evaluate(() => document.documentElement.scrollWidth - window.innerWidth);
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
