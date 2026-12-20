"""tools/pack 收口检查：产品二进制探测只有一份实现，打包脚本都走它。"""

from __future__ import annotations

import importlib.util
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
PACK = ROOT / "tools/pack"

# 文件名带连字符，不能直接 import，按路径加载成模块。
_spec = importlib.util.spec_from_file_location("product_bins", PACK / "product-bins.py")
assert _spec and _spec.loader
product_bins = importlib.util.module_from_spec(_spec)
# dataclass 定义期要按 cls.__module__ 回查 sys.modules，必须先注册再执行。
sys.modules[_spec.name] = product_bins
_spec.loader.exec_module(product_bins)


class PackLayoutTest(unittest.TestCase):
    def test_scripts_use_python_probe(self):
        # 需要探测产品二进制的脚本共用同一个 Python 入口；不再 source 已删除的 product-bins.sh。
        for script in sorted(PACK.glob("pack-*.sh")):
            self.assertNotIn("product-bins.sh", script.read_text(encoding="utf-8"), script.name)
        for name in ("pack-linux.sh", "pack-appimage.sh", "pack-macos.sh"):
            text = (PACK / name).read_text(encoding="utf-8")
            self.assertIn("tools/pack/product-bins.py", text, name)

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
