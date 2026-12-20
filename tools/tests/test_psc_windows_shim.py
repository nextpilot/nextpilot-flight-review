"""psc 入口壳跨平台自举回归集：POSIX 装一个 sh 壳，Windows 装 ps1+cmd。

只测自举落盘行为（不真安装、不连 Write-Host）：用临时目录造源文件、mock os.name，
验证装的文件集合、内容一致、执行位与缺源跳过。跑法：
    python3 -m unittest discover -s tools/tests -p 'test_*.py'
"""

from __future__ import annotations

import os
import stat
import sys
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

TOOLS = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(TOOLS))

from setup.commands import common  # noqa: E402


class ShimInstallTest(unittest.TestCase):
    def _make_repo(self, root: Path, names: tuple[str, ...]) -> Path:
        src_dir = root / "tools" / "psc"
        src_dir.mkdir(parents=True, exist_ok=True)
        for name in names:
            (src_dir / name).write_text(f"# stub {name}\n", encoding="utf-8")
        return src_dir

    def test_windows_installs_ps1_and_cmd(self):
        with tempfile.TemporaryDirectory() as td:
            repo = Path(td)
            self._make_repo(repo, ("psc.ps1", "psc.cmd"))
            root = repo / "deps"
            with patch.object(common.os, "name", "nt"):
                common.install_psc_shim(repo, root)
            bindir = root / "bin"
            self.assertTrue((bindir / "psc.ps1").is_file())
            self.assertTrue((bindir / "psc.cmd").is_file())
            self.assertFalse((bindir / "psc").exists())  # POSIX 壳不混进 Windows
            self.assertEqual((bindir / "psc.ps1").read_text(), "# stub psc.ps1\n")

    def test_posix_installs_single_sh_with_exec_bit(self):
        with tempfile.TemporaryDirectory() as td:
            repo = Path(td)
            self._make_repo(repo, ("psc",))
            root = repo / "deps"
            with patch.object(common.os, "name", "posix"):
                common.install_psc_shim(repo, root)
            dst = root / "bin" / "psc"
            self.assertTrue(dst.is_file())
            # 执行位是 POSIX 文件系统的语义。mock os.name 不改变真实文件系统，
            # 在 Windows runner 上 chmod(0o755) 不会设 S_IXUSR，故只在真 POSIX 上断言。
            if os.name == "posix":
                self.assertTrue(dst.stat().st_mode & stat.S_IXUSR)

    def test_missing_source_is_noop(self):
        with tempfile.TemporaryDirectory() as td:
            repo = Path(td)
            self._make_repo(repo, ())  # 源文件全缺
            root = repo / "deps"
            with patch.object(common.os, "name", "nt"):
                common.install_psc_shim(repo, root)
            self.assertFalse((root / "bin").exists())  # 不创建空 bin

    def test_shim_sources_exist_in_repo(self):
        # 自举依赖的源文件必须真实存在，且各平台首要入口齐全。
        shim_dir = TOOLS / "psc"
        for name in ("psc", "psc.ps1", "psc.cmd"):
            with self.subTest(name=name):
                self.assertTrue((shim_dir / name).is_file(), f"缺 {name}")

    def test_windows_shim_locates_repo_by_marker(self):
        # 静态核对：Windows 壳与 POSIX 壳用同一组仓库标记定位。
        ps1 = (TOOLS / "psc" / "psc.ps1").read_text(encoding="utf-8-sig")
        sh = (TOOLS / "psc" / "psc").read_text(encoding="utf-8")
        for marker in ("tools", "psc", "toolchain.json"):
            with self.subTest(marker=marker):
                self.assertIn(marker, ps1)
                self.assertIn(marker, sh)
        self.assertIn("-m psc", ps1)  # Windows 也走模块内核，非重写逻辑


if __name__ == "__main__":
    unittest.main()
