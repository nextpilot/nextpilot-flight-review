"""workflow 真源漂移守卫的单元测试。

纯 stdlib unittest，随 tools/tests 一起被 build-and-test.yml 的
`python -m unittest discover -s tools/tests` 收走。用临时目录复制真源与
workflow，验证守卫能抓到三类真实漂移，且注释里的同款 flag 不误报。
"""

from __future__ import annotations

import importlib.util
import shutil
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
CI = ROOT / "tools" / "ci"

# 文件名带连字符，常规 import 拿不到，用 importlib 按路径加载并先登记模块
# （dataclass 依赖 sys.modules 里的模块字典）。
_spec = importlib.util.spec_from_file_location("workflow_drift", CI / "check-workflow-drift.py")
assert _spec is not None and _spec.loader is not None, "找不到 check-workflow-drift.py"
drift = importlib.util.module_from_spec(_spec)
sys.modules["workflow_drift"] = drift
_spec.loader.exec_module(drift)


class DriftGuardTest(unittest.TestCase):
    def setUp(self) -> None:
        self._tmp = tempfile.TemporaryDirectory()
        self.root = Path(self._tmp.name)
        (self.root / "tools" / "build").mkdir(parents=True)
        (self.root / ".github" / "workflows").mkdir(parents=True)
        shutil.copy(ROOT / "tools" / "build" / "configs.py", self.root / "tools" / "build" / "configs.py")
        shutil.copy(
            ROOT / ".github" / "workflows" / "build-and-test.yml",
            self.root / ".github" / "workflows" / "build-and-test.yml",
        )

    def tearDown(self) -> None:
        self._tmp.cleanup()

    @property
    def wf(self) -> Path:
        return self.root / ".github" / "workflows" / "build-and-test.yml"

    @property
    def src(self) -> Path:
        return self.root / "tools" / "build" / "configs.py"

    def test_real_repo_healthy(self):
        # 真仓当前状态必须一致——守卫接入 CI 后若这条红，就是真漂移。
        self.assertTrue(drift.verify(ROOT).passed)

    def test_identical_copies_pass(self):
        self.assertTrue(drift.verify(self.root).passed)

    def test_catches_mirror_edit(self):
        # 手改 workflow 的 SAN='...' 定义行（真源没动）→ 红。
        old = "SAN='-fsanitize=address,undefined -fno-sanitize=vptr -fno-omit-frame-pointer'"
        self.assertIn(old, self.wf.read_text(encoding="utf-8"))
        self.wf.write_text(
            self.wf.read_text(encoding="utf-8").replace(old, old.replace("-fno-omit-frame-pointer", "-O2"), 1),
            encoding="utf-8",
        )
        result = drift.verify(self.root)
        self.assertTrue(result.failed)
        self.assertTrue(any("漂移" in line for line in result.details))

    def test_comment_does_not_trigger(self):
        # 第 311 行注释里也有 -fno-sanitize=vptr，但不在 SAN='...' 定义行，
        # 守卫靠 job 段 + 精确正则避开它——只改注释不该红。
        text = self.wf.read_text(encoding="utf-8")
        self.assertIn("# -fno-sanitize=vptr is deliberate", text)
        self.wf.write_text(
            text.replace("# -fno-sanitize=vptr is deliberate", "# -fno-sanitize=vptr CHANGED comment", 1),
            encoding="utf-8",
        )
        self.assertTrue(drift.verify(self.root).passed)

    def test_catches_source_edit(self):
        # 改真源（workflow 没跟上）→ 红。
        old = "-fsanitize=address,undefined -fno-sanitize=vptr"
        self.assertIn(old, self.src.read_text(encoding="utf-8"))
        self.src.write_text(
            self.src.read_text(encoding="utf-8").replace(old, "-fsanitize=thread,undefined -fno-sanitize=vptr", 1),
            encoding="utf-8",
        )
        result = drift.verify(self.root)
        self.assertTrue(result.failed)
        self.assertTrue(any("SAN_FLAGS" in line for line in result.details))

    def test_catches_job_rename(self):
        self.wf.write_text(
            self.wf.read_text(encoding="utf-8").replace("  test-sanitizers:\n", "  test-san-renamed:\n", 1),
            encoding="utf-8",
        )
        result = drift.verify(self.root)
        self.assertTrue(result.failed)
        self.assertTrue(any("找不到 job" in line for line in result.details))

    def test_catches_missing_source(self):
        self.src.unlink()
        result = drift.verify(self.root)
        self.assertTrue(result.failed)
        self.assertIn("缺失", result.message)


if __name__ == "__main__":
    unittest.main()
