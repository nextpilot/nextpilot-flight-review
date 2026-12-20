"""tools/ci 收口检查：只保留 Git hook 门面，产品探测走 Python。"""

from __future__ import annotations

import importlib.util
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
CI = ROOT / "tools/ci"
sys.path.insert(0, str(CI))

# 文件名带连字符（check-* 命名），不能直接 import，按路径加载成模块。
_spec = importlib.util.spec_from_file_location("check_product_bins", CI / "check-product-bins.py")
assert _spec and _spec.loader
product_bins = importlib.util.module_from_spec(_spec)
# dataclass 定义期要按 cls.__module__ 回查 sys.modules，必须先注册再执行。
sys.modules[_spec.name] = product_bins
_spec.loader.exec_module(product_bins)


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

    def test_detect_ignores_removed_full_assembly(self):
        with tempfile.TemporaryDirectory() as tmp:
            build = Path(tmp)
            gui = build / "src/product/assembly/plotscope-gui"
            cli = build / "src/product/plotscope"
            gui.parent.mkdir(parents=True)
            cli.parent.mkdir(parents=True, exist_ok=True)
            gui.touch()
            cli.touch()
            with self.assertRaises(FileNotFoundError):
                product_bins.detect(build)

    def test_detect_minimal_product(self):
        with tempfile.TemporaryDirectory() as tmp:
            build = Path(tmp)
            minimal = build / "src/minimal/code/plotscope-minimal"
            minimal.parent.mkdir(parents=True)
            minimal.touch()
            bins = product_bins.detect(build)
            self.assertEqual(bins.mode, "minimal")
            self.assertEqual(bins.gui_bin, bins.cli_bin)
            self.assertEqual(bins.headless_arg, "--contributions")

    def test_detect_rejects_empty_build_dir(self):
        with tempfile.TemporaryDirectory() as tmp:
            with self.assertRaises(FileNotFoundError):
                product_bins.detect(Path(tmp))

    def test_shell_exports(self):
        bins = product_bins.ProductBins("minimal", "/tmp/a b", "/tmp/a b")
        out = product_bins.shell_exports(bins)
        self.assertIn("export GUI_BIN='/tmp/a b'", out)


if __name__ == "__main__":
    unittest.main()
