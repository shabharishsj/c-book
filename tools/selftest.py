#!/usr/bin/env python3
"""Prove that the scripts work. Run this after every change to tools/ or ui-kit/.

  python3 tools/selftest.py
"""
import io
import json
import re
import shutil
import subprocess
import sys
import tempfile
import threading
import time
import unittest
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from unittest import mock

import booklib as lib

GOOD = lib.SAMPLE / "00-01-kit-sample.md"
FAULTS = lib.SAMPLE / "00-02-planted-faults.md"

# Each planted fault, and what the check script must say about it. SPEC.md asks for the first 4.
EXPECTED = {
    "wrong-output.c": "chapter has '5', the program printed '4'",
    "warning.c": "compiler warning at -O0",
    "endless.c": "endless loop?",
    "undefined.c": "signed integer overflow",
    "endless-print.c": "endless loop?",
    "uninitialised.c": "Valgrind: .*uninitialised",
    "leak.c": "LeakSanitizer",
    "wrong-status.c": "exit status is 3, expected 0",
    "blank.c": "blank",
    "not-shown.c": "no output block",
    "silent-broken.c": "reports something the chapter does not show",
    "compiles.c": "should not compile, but it does",
    "race.c": "data race",
    "steps.c": "a is 3, chapter has '9'",
    "console": "chapter has 'goodbye'",
    "ex1-starter.c": "already passes",
}


def script(name, *args):
    res = subprocess.run([sys.executable, str(lib.ROOT / "tools" / name), *map(str, args)],
                         capture_output=True, text=True, cwd=lib.ROOT)
    return res.returncode, res.stdout + res.stderr


class Tools(unittest.TestCase):
    def test_good_sample_passes(self):
        status, text = script("check.py", GOOD)
        self.assertEqual(status, 0, text)
        self.assertIn("SKIPPED 00-01", text)
        self.assertIn("NOT TESTED 00-01", text)

    def test_every_planted_fault_is_reported(self):
        status, text = script("check.py", FAULTS)
        self.assertEqual(status, 1)
        for name, message in EXPECTED.items():
            with self.subTest(name):
                self.assertRegex(text, rf"(?m)^FAIL 00-02 line \d+ {re.escape(name)}: .*{message}")
        self.assertIn(f"{text.count('FAIL 00-02 line')} problems", text)

    def test_fill_restores_a_blanked_sample(self):
        """Blank every output, fill it again, and check the result."""
        with tempfile.TemporaryDirectory() as tmp:
            copy = Path(tmp) / "00-03-fill.md"     # its own name, so tests can run together
            text = re.sub(r"(?ms)^(```output [^\n]*\n).*?^```$", r"\1```", GOOD.read_text())
            copy.write_text(text)
            self.assertEqual(script("check.py", copy)[0], 1)
            status, said = script("check.py", copy, "--fill")
            self.assertEqual(status, 0, said)
            self.assertIn("filled 00-03", said)
            status, said = script("check.py", copy)
            self.assertEqual(status, 0, said)

    def test_site_and_reader_view(self):
        status, text = script("build.py", "--sample")
        self.assertEqual(status, 0, text)
        page = (lib.TMP / "html/00-01-kit-sample.html").read_text()
        self.assertIn("Hello, &lt;C&gt; &amp; &quot;you&quot;!", page)
        self.assertIn("c || d", page)
        for name in ("description", "og:title", "og:description", "og:image"):
            self.assertRegex(page, rf'="{name}" content="[^"]+"')
        for name in ("icon.svg", "touch-icon.png", "preview.png"):
            self.assertTrue((lib.TMP / "html" / name).is_file(), name)
        # Nothing is loaded from the internet. Only the preview of a link has full addresses.
        self.assertNotRegex(re.sub(r"<meta [^>]*>", "", page), r"https?://|\{\{|<script type=.module")
        self.assertEqual(page.count('class="node ask"'), 3)
        self.assertEqual(page.count('class="node bad"'), 2)
        for area in ("stack grows", "free", "heap grows", "static"):
            self.assertIn(f'class="area {area}"', page)
        ids = re.findall(r'\sid="([^"]+)"', page)
        self.assertEqual(len(ids), len(set(ids)))
        search = json.loads((lib.TMP / "html/search.js").read_text()[len("window.SEARCH = "):].rstrip(";\n"))
        self.assertIn("00-01-kit-sample", [slug for slug, *_ in search["pages"]])
        for slug, _, found in search["pages"]:
            text = (lib.TMP / f"html/{slug}.html").read_text()
            for anchor, *_ in found:
                self.assertIn(f'id="{anchor}"', text)
        for font in re.findall(r'url\("([^"]+)"\)', (lib.KIT / "style.css").read_text()):
            self.assertTrue((lib.TMP / "html" / font).is_file(), font)
        self.assertEqual(script("build.py", "--reader-view", "00-01")[0], 0)
        view = (lib.TMP / "reader-view.md").read_text()
        for secret in ("[x]", "why:", "i <= n", "line 13:", "file=ex1.c"):
            self.assertNotIn(secret, view)
        self.assertIn("(Predict the output of this program.)", view)

    def test_no_program_starts_during_a_copy(self):
        """Otherwise, about 1 start in 7000 failed with "Text file busy" (see booklib.py)."""
        events, copying = [], threading.Event()

        def slow_copy(source, target):
            copying.set()
            time.sleep(0.3)
            events.append("copied")

        def start():
            copying.wait()
            lib.run_plain(["true"], "/", lib.clean_env("/"))
            events.append("started")
        fake = mock.Mock(copytree=slow_copy)            # only for booklib: tests run side by side
        with mock.patch.object(lib, "shutil", fake), ThreadPoolExecutor(2) as pool:
            jobs = [pool.submit(lib.copy_folder, "a", "b"), pool.submit(start)]
            for job in jobs:
                job.result()
        self.assertEqual(events, ["copied", "started"])

    def test_try_script(self):
        """Use a copy of the book, so that my-work/ is never touched."""
        solution = lib.Chapter(GOOD).files()["ex2.c"].text
        with tempfile.TemporaryDirectory() as tmp:
            for folder in ("tools", "content"):
                (Path(tmp) / folder).mkdir()
            for file in (lib.ROOT / "tools").glob("*.py"):
                shutil.copy(file, Path(tmp) / "tools")
            shutil.copytree(lib.SAMPLE, Path(tmp) / "tools/sample")
            work = Path(tmp) / "my-work/00-01"
            work.mkdir(parents=True)

            def attempt(source):
                if source:
                    (work / "ex2.c").write_text(source)
                res = subprocess.run([sys.executable, f"{tmp}/tools/try.py", "00-01", "2"],
                                     capture_output=True, text=True)
                return res.stdout + res.stderr
            self.assertIn("Save your answer as my-work/00-01/ex2.c", attempt(None))
            self.assertIn("PASSED", attempt(solution))
            self.assertIn("output is different", attempt(solution.replace("<=", "<")))
            self.assertIn("does not compile", attempt(solution.replace("return 0;", "return 0")))
            self.assertIn("endless loop?", attempt(solution.replace("i++", "i += 0")
                                                   .replace("sum += i", "sum = i")))


if __name__ == "__main__":
    # The tests only wait for other programs, so run them side by side.
    def run(name):
        return unittest.TextTestRunner(verbosity=0, stream=io.StringIO()).run(Tools(name))
    names = unittest.TestLoader().getTestCaseNames(Tools)
    with ThreadPoolExecutor(len(names)) as pool:
        results = list(pool.map(run, names))
    problems = [p for r in results for p in r.failures + r.errors]
    for test, text in problems:
        print(f"FAIL {test}\n{text}")
    print(f"{'FAIL' if problems else 'OK'} {len(names)} tests, {len(problems)} problems")
    sys.exit(bool(problems))
