"""tools/ci 收口检查：只放门禁检查器，没有 shell，也不留孤儿脚本。"""

from __future__ import annotations

import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
CI = ROOT / "tools/ci"
sys.path.insert(0, str(ROOT / "tools"))

from runtime.checker import find_orphans  # noqa: E402


class ToolsLayoutTest(unittest.TestCase):
    def test_ci_has_no_shell(self):
        # 门禁启动不再由 tools/ci 里的 shell 承担：git hook 直接调 tools/psc/psc。
        shells = sorted(path.name for path in CI.glob("*.sh"))
        self.assertEqual(shells, [])

    def test_legacy_shells_absent(self):
        legacy = {
            "arch-guard.sh",
            "check-licenses.sh",
            "check-vendoring.sh",
            "format.sh",
            "local-preflight.sh",
            "product-bins.sh",
            "ps-env.sh",
            "workbench-guard.sh",
        }
        self.assertFalse(legacy & {path.name for path in CI.glob("*.sh")})

    def test_every_check_script_registers(self):
        # 门禁调度只认 CheckerBase 子类：ci/ 里放一个"看着像检查器却没注册"的脚本要当场红。
        self.assertTrue(list(CI.glob("check-*.py")))
        self.assertEqual(find_orphans(CI), [])


if __name__ == "__main__":
    unittest.main()
