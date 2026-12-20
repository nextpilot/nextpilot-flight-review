"""proc 契约：子进程环境拼装 + 起不来时的退出码归一。

纯 stdlib unittest，随 tools/tests 一起被 build-and-test.yml 的
`python -m unittest discover -s tools/tests` 收走。
"""

from __future__ import annotations

import os
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))

from runtime import proc  # noqa: E402

MISSING = "ps-definitely-not-a-command"


class ChildEnvTest(unittest.TestCase):
    def test_extra_goes_in_and_empty_value_is_dropped(self):
        env = proc.make_child_env(extra={"PS_PROBE": "1", "PS_EMPTY": ""}, base={})
        self.assertEqual(env["PS_PROBE"], "1")
        self.assertNotIn("PS_EMPTY", env)

    def test_prepend_wins_over_inherited_path(self):
        first = Path(tempfile.gettempdir()) / "ps-proc-first"
        second = Path(tempfile.gettempdir()) / "ps-proc-second"
        env = proc.make_child_env(prepend=[second], base={"PATH": os.pathsep.join([str(first), str(second)])})
        entries = env["PATH"].split(os.pathsep)
        # 要的目录排在继承来的 PATH 前面，且只出现一次（受管 bin 还会更靠前）。
        self.assertEqual(entries.count(str(second)), 1)
        self.assertLess(entries.index(str(second)), entries.index(str(first)))

    def test_base_is_not_mutated(self):
        base = {"PATH": "/nowhere"}
        proc.make_child_env(extra={"PS_PROBE": "1"}, base=base)
        self.assertEqual(base, {"PATH": "/nowhere"})


class NormalizeTest(unittest.TestCase):
    def test_missing_command_is_127(self):
        result = proc.run([MISSING], capture_output=True, text=True)
        self.assertEqual(result.returncode, 127)
        self.assertEqual(result.stdout, "")
        self.assertIn(MISSING, result.stderr)

    def test_timeout_is_124(self):
        if os.name == "nt":
            cmd = [os.environ.get("ComSpec", "cmd.exe"), "/d", "/c", "ping -n 10 127.0.0.1 >nul"]
        else:
            cmd = ["sleep", "10"]
        result = proc.run(cmd, timeout=1, capture_output=True, text=True)
        self.assertEqual(result.returncode, 124)

    def test_dry_run_does_not_spawn(self):
        result = proc.run([MISSING], dry_run=True)
        self.assertEqual(result.returncode, 0)

    def test_probe_returns_none_for_missing_command(self):
        self.assertIsNone(proc.probe([MISSING]))


if __name__ == "__main__":
    unittest.main()
