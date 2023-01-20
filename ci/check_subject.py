#!/usr/bin/env python3
"""Checks the delivered binaries against the subject's rules and writes functions.json.

Usage: ci/check_subject.py OUTPUT.json

- builds antman and giantman with the project's Makefiles, rule by rule: the root Makefile
  must build both programs, the one in antman/ and the one in giantman/ their own program, and
  re, clean and fclean must do what they say, in every folder;
- nm -u: every function a binary imports must be in subject/allowed-functions.txt (open,
  read, write, close, malloc, free, stat); the symbols of the compiler and of the C start-up
  code are listed apart.

Runs on x86-64 Linux, where the binaries are delivered: CI runs it inside the pinned Debian
image of ci/subject.Dockerfile (ci/check_in_debian.sh), whose name it records. The exit status
is 1 on any violation, so CI fails; the JSON says what was seen, for the site.
"""

from __future__ import annotations

import json
import os
import platform
import re
import subprocess
import sys
from pathlib import Path
from typing import TypedDict

ROOT = Path(__file__).resolve().parent.parent
BINARIES = ("antman", "giantman")
STARTUP = {
    "__libc_start_main",
    "__gmon_start__",
    "__cxa_finalize",
    "__stack_chk_fail",
    "_ITM_deregisterTMCloneTable",
    "_ITM_registerTMCloneTable",
}
VERSIONED = re.compile(r"^(?P<name>[^@\s]+)(?:@+(?P<version>\S+))?$")
LIBRARY_OF_VERSION = {"GLIBC": "libc.so.6"}


class Function(TypedDict):
    name: str
    library: str
    authorized: bool


class Binary(TypedDict):
    binary: str
    libraries: list[str]
    functions: list[Function]
    startup: list[str]


def run(command: list[str]) -> str:
    return subprocess.run(
        command, cwd=ROOT, capture_output=True, text=True, check=True
    ).stdout


def allowed_functions() -> list[str]:
    lines = (ROOT / "subject" / "allowed-functions.txt").read_text().splitlines()
    return [line.strip() for line in lines if line.strip() and not line.startswith("#")]


def path_of(name: str) -> Path:
    return ROOT / name / name


def make(*arguments: str, expected: tuple[str, ...]) -> bool:
    """Runs one rule and tells whether exactly the expected binaries exist afterwards."""
    done = subprocess.run(
        ["make", *arguments], cwd=ROOT, capture_output=True, check=False
    )
    present = {name for name in BINARIES if path_of(name).is_file()}
    return done.returncode == 0 and present == set(expected)


def check_makefiles() -> dict[str, bool]:
    both = BINARIES
    antman, giantman = BINARIES
    rules = {"make fclean": make("fclean", expected=())}
    rules["make -C antman"] = make("-C", "antman", expected=(antman,))
    rules["make -C giantman"] = make("-C", "giantman", expected=both)
    rules["make -C antman clean"] = make("-C", "antman", "clean", expected=both)
    rules["make -C antman fclean"] = make(
        "-C", "antman", "fclean", expected=(giantman,)
    )
    rules["make -C antman re"] = make("-C", "antman", "re", expected=both)
    rules["make -C giantman clean"] = make("-C", "giantman", "clean", expected=both)
    rules["make -C giantman fclean"] = make(
        "-C", "giantman", "fclean", expected=(antman,)
    )
    rules["make -C giantman re"] = make("-C", "giantman", "re", expected=both)
    rules["make clean"] = make("clean", expected=both)
    rules["make fclean"] = rules["make fclean"] and make("fclean", expected=())
    rules["make"] = make(expected=both)
    rules["make re"] = make("re", expected=both)
    return rules


def needed(binary: Path) -> list[str]:
    return re.findall(
        r"\(NEEDED\)\s+Shared library: \[([^\]]+)\]",
        run(["readelf", "-d", str(binary)]),
    )


def imports(binary: Path) -> list[tuple[str, str]]:
    found = []
    for line in run(["nm", "-u", "--with-symbol-versions", str(binary)]).splitlines():
        parts = line.split()
        match = VERSIONED.match(parts[-1]) if parts else None
        if match is not None:
            version = match.group("version") or ""
            library = LIBRARY_OF_VERSION.get(version.split("_")[0], "")
            found.append((match.group("name"), library))
    return sorted(set(found))


def inspect(name: str, allowed: list[str]) -> Binary:
    binary = path_of(name)
    functions: list[Function] = []
    startup = []
    for symbol, library in imports(binary):
        if symbol in STARTUP:
            startup.append(symbol)
            continue
        functions.append(
            {"name": symbol, "library": library, "authorized": symbol in allowed}
        )
    return {
        "binary": name,
        "libraries": needed(binary),
        "functions": functions,
        "startup": startup,
    }


def main() -> None:
    if len(sys.argv) != 2:
        sys.exit("usage: check_subject.py OUTPUT.json")
    if platform.system() != "Linux" or platform.machine() != "x86_64":
        sys.exit(
            "check_subject.py: the binaries are delivered for x86-64 Linux, run it there"
        )
    output = Path(sys.argv[1])
    compiler = os.environ.get("CC", "cc")
    rules = check_makefiles()
    allowed = allowed_functions()
    binaries = [inspect(name, allowed) for name in BINARIES]
    failures = [f"Makefile rule {rule}" for rule, works in rules.items() if not works]
    failures += [
        f"{binary['binary']}: function {function['name']}"
        for binary in binaries
        for function in binary["functions"]
        if not function["authorized"]
    ]
    report = {
        "commit": os.environ.get("GITHUB_SHA")
        or run(["git", "rev-parse", "HEAD"]).strip(),
        "runner": f"{platform.system()} {platform.machine()}, "
        f"{platform.freedesktop_os_release().get('PRETTY_NAME', '')}",
        "compiler": run([compiler, "--version"]).splitlines()[0],
        "image": os.environ.get("CHECK_IMAGE", ""),
        "allowed": allowed,
        "makefile": rules,
        "binaries": binaries,
        "passed": not failures,
    }
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_text(json.dumps(report, indent=2) + "\n")
    for binary in binaries:
        names = [function["name"] for function in binary["functions"]]
        print(f"{binary['binary']}: {len(names)} functions imported: {' '.join(names)}")
    for failure in failures:
        print(f"NOT ALLOWED BY THE SUBJECT: {failure}")
    sys.exit(1 if failures else 0)


if __name__ == "__main__":
    main()
