"""Tests of ci/check_subject.py on the built binaries (Linux x86-64, after make).

Usage: python3 -m unittest discover -s tests/ci
"""

from __future__ import annotations

import importlib.util
import platform
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SPEC = importlib.util.spec_from_file_location(
    "check_subject", ROOT / "ci" / "check_subject.py"
)
assert SPEC is not None and SPEC.loader is not None
check_subject = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(check_subject)

ON_LINUX_X86_64 = platform.system() == "Linux" and platform.machine() == "x86_64"
BUILT = all((ROOT / name / name).is_file() for name in ("antman", "giantman"))


@unittest.skipUnless(
    ON_LINUX_X86_64 and BUILT, "needs the binaries built on x86-64 Linux"
)
class CheckSubjectTest(unittest.TestCase):
    def test_reads_the_seven_functions_of_the_subject(self) -> None:
        self.assertEqual(
            sorted(check_subject.allowed_functions()),
            ["close", "free", "malloc", "open", "read", "stat", "write"],
        )

    def test_every_import_is_authorized(self) -> None:
        allowed = check_subject.allowed_functions()
        for name in ("antman", "giantman"):
            binary = check_subject.inspect(name, allowed)
            self.assertTrue(binary["functions"])
            self.assertTrue(all(entry["authorized"] for entry in binary["functions"]))

    def test_refuses_a_function_missing_from_the_list(self) -> None:
        allowed = [name for name in check_subject.allowed_functions() if name != "stat"]
        refused = [
            entry["name"]
            for entry in check_subject.inspect("antman", allowed)["functions"]
            if not entry["authorized"]
        ]
        self.assertEqual(refused, ["stat"])

    def test_lists_the_start_up_symbols_apart(self) -> None:
        binary = check_subject.inspect("giantman", check_subject.allowed_functions())
        self.assertIn("__libc_start_main", binary["startup"])
        names = {entry["name"] for entry in binary["functions"]}
        self.assertFalse(names & check_subject.STARTUP)


if __name__ == "__main__":
    unittest.main()
