import { readFileSync } from "node:fs";
import { describe, expect, it } from "vitest";
import { imageLabel, parseNames, parseRecording, shortSha, subjectCheck, summary } from "../../src/subject/recording";

const COMMIT = "0123456789abcdef0123456789abcdef01234567";
const SEVEN = ["close", "free", "malloc", "open", "read", "stat", "write"];

/** A recording as ci/check_subject.py writes it, with optional changes. */
function recording(changes: Record<string, unknown> = {}): Record<string, unknown> {
  return {
    commit: COMMIT,
    runner: "Linux x86_64, Ubuntu 24.04.3 LTS",
    compiler: "cc (Ubuntu 13.3.0-6ubuntu2~24.04) 13.3.0",
    allowed: SEVEN,
    makefile: { "make fclean": true, "make -C antman": true, "make -C giantman": true, make: true, "make re": true },
    binaries: ["antman", "giantman"].map((binary) => ({
      binary,
      libraries: ["libc.so.6"],
      functions: SEVEN.map((name) => ({ name, library: "libc.so.6", authorized: true })),
      startup: ["__libc_start_main", "__gmon_start__"],
    })),
    passed: true,
    ...changes,
  };
}

describe("subjectCheck", () => {
  it("verifies only a passing recording of the commit the site is built from", () => {
    expect(subjectCheck(recording(), COMMIT).state).toBe("verified");
  });

  it("says so when the recording comes from another commit", () => {
    const check = subjectCheck(recording(), "fedcba9876543210fedcba9876543210fedcba98");
    expect(check).toMatchObject({ state: "other-commit", buildCommit: "fedcba9876543210fedcba9876543210fedcba98" });
  });

  it("cannot verify a site built outside CI, which does not know its commit", () => {
    expect(subjectCheck(recording(), undefined).state).toBe("unknown-build");
    expect(subjectCheck(recording(), "").state).toBe("unknown-build");
  });

  it("reports a failure the passed flag would hide", () => {
    const refused = recording({
      binaries: [{ binary: "antman", libraries: [], functions: [{ name: "memcpy", library: "libc.so.6", authorized: false }], startup: [] }],
    });
    expect(subjectCheck(refused, COMMIT).state).toBe("failed");
    expect(subjectCheck(recording({ passed: false }), COMMIT).state).toBe("failed");
    expect(subjectCheck(recording({ makefile: { "make -C antman": false, make: true } }), COMMIT).state).toBe("failed");
  });

  it("treats a missing or malformed recording as no recording", () => {
    for (const raw of [undefined, null, "{}", [], {}, recording({ commit: 42 }), recording({ binaries: [] }), recording({ passed: "yes" })])
      expect(subjectCheck(raw, COMMIT).state).toBe("missing");
    const noVerdict = recording({ binaries: [{ binary: "antman", libraries: [], functions: [{ name: "read" }], startup: [] }] });
    expect(subjectCheck(noVerdict, COMMIT).state).toBe("missing");
  });
});

describe("parseRecording", () => {
  it("merges the two binaries: each function once, with the binaries that import it", () => {
    const parsed = parseRecording(recording());
    expect(parsed?.functions.map((entry) => entry.name)).toEqual(SEVEN);
    expect(parsed?.functions[0]).toEqual({ name: "close", authorized: true, binaries: ["antman", "giantman"] });
    expect(parsed?.startup).toEqual(["__gmon_start__", "__libc_start_main"]);
    expect(parsed?.makefile).toContainEqual({ rule: "make -C antman", works: true });
  });

  it("marks a function refused when one binary is refused it", () => {
    const parsed = parseRecording(
      recording({
        binaries: [
          { binary: "antman", libraries: [], functions: [{ name: "strerror", library: "", authorized: true }], startup: [] },
          { binary: "giantman", libraries: [], functions: [{ name: "strerror", library: "", authorized: false }], startup: [] },
        ],
      }),
    );
    expect(parsed?.functions).toEqual([{ name: "strerror", authorized: false, binaries: ["antman", "giantman"] }]);
  });
});

describe("summary", () => {
  it("counts the imported functions and says whether all are authorized", () => {
    const parsed = parseRecording(recording());
    expect(parsed && summary(parsed)).toBe("7 functions imported, all authorized by the subject");
    const refused = parseRecording(recording({ binaries: [{ binary: "antman", libraries: [], functions: [{ name: "fprintf", library: "", authorized: false }], startup: [] }] }));
    expect(refused && summary(refused)).toBe("1 function imported, 1 not authorized by the subject");
  });

  it("shortens a commit like git does", () => {
    expect(shortSha(COMMIT)).toBe("0123456");
  });

  it("names the image of the build, with the start of its digest", () => {
    const image = "debian:13-slim@sha256:8aa5a7bf5a1955bddbe7d74fcdd0b91ab30e74362a8b73af672b0481b35b44a0";
    expect(parseRecording(recording({ image }))?.image).toBe(image);
    expect(parseRecording(recording())?.image).toBe("");
    expect(imageLabel(image)).toBe("debian:13-slim (sha256:8aa5a7bf5a19)");
    expect(imageLabel("debian:13-slim")).toBe("debian:13-slim");
    expect(imageLabel("")).toBe("");
  });
});

describe("parseNames", () => {
  it("skips comments and blank lines", () => {
    expect(parseNames("# rule\nopen\n\n  read  \n# end\n")).toEqual(["open", "read"]);
  });

  it("reads the list the CI check uses: the seven functions of the subject", () => {
    const text = readFileSync(new URL("../../../subject/allowed-functions.txt", import.meta.url), "utf8");
    expect([...parseNames(text)].sort()).toEqual(SEVEN);
  });
});
