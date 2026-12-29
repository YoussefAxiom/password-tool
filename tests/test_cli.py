import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
BINARY = Path(tempfile.mkdtemp()) / "program"


def build():
    """Compile main.cpp once with the warnings the project claims to keep clean."""
    return subprocess.run(
        ["g++", "-std=c++17", "-Wall", "-Wextra", "-Werror", "-O2", "-o", str(BINARY), str(ROOT / "main.cpp")],
        capture_output=True, text=True,
    )


def run(stdin_text: str):
    return subprocess.run([str(BINARY)], input=stdin_text, capture_output=True, text=True, cwd=ROOT, timeout=30)


class ProgramTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        result = build()
        if result.returncode != 0:
            raise AssertionError(f"build failed:\n{result.stderr}")

    def test_it_builds_without_warnings(self):
        self.assertTrue(BINARY.exists())

    def test_exit_option_leaves_the_program(self):
        result = run("0\n")
        self.assertEqual(result.returncode, 0)
        self.assertIn("0) Exit", result.stdout)

    def test_a_generated_password_has_the_requested_length(self):
        result = run("1\n16\ny\ny\ny\ny\n0\n")
        self.assertEqual(result.returncode, 0)
        generated = [line.split("Password:", 1)[1].strip()
                     for line in result.stdout.splitlines() if "Password:" in line]
        self.assertTrue(generated, f"no password line in output:\n{result.stdout}")
        self.assertEqual(len(generated[0]), 16)

    def test_a_short_password_scores_lower_than_a_long_one(self):
        weak = run("2\npassword\n0\n")
        strong = run("2\nT7#vLq2!mZx9Rw4\n0\n")
        self.assertIn("weak", weak.stdout.lower())
        self.assertIn("strong", strong.stdout.lower())


if __name__ == "__main__":
    unittest.main()
