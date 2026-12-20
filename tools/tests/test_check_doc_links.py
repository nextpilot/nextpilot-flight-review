"""check-doc-links.py 的回归集：断链要抓，代码里的 `](...)` 与往返回上游文档不能抓。

临时目录里造最小文件树，直接调 check()/excluded()，不依赖 git 与真实仓库：
    python3 -m unittest discover -s tools/tests -p 'test_*.py'
"""

from __future__ import annotations

import importlib.util
import sys
import tempfile
import unittest
from pathlib import Path

TOOLS = Path(__file__).resolve().parent.parent
CI = TOOLS / "ci"
sys.path.insert(0, str(CI))


def load_module(name: str, filename: str):
    spec = importlib.util.spec_from_file_location(name, CI / filename)
    assert spec and spec.loader
    mod = importlib.util.module_from_spec(spec)
    sys.modules[name] = mod
    spec.loader.exec_module(mod)
    return mod


dl = load_module("check_doc_links", "check-doc-links.py")


class CheckTest(unittest.TestCase):
    def setUp(self):
        self._tmp = tempfile.TemporaryDirectory()
        self.root = Path(self._tmp.name)
        (self.root / "docs" / "develop").mkdir(parents=True)
        (self.root / "docs" / "guide.md").write_text("# guide\n", encoding="utf-8")
        (self.root / "docs" / "my file.md").write_text("# spaced\n", encoding="utf-8")

    def tearDown(self):
        self._tmp.cleanup()

    def check(self, body: str) -> list[str]:
        p = self.root / "docs" / "develop" / "page.md"
        p.write_text(body, encoding="utf-8")
        return dl.scan_file(p, self.root)

    def test_valid_links(self):
        body = "[a](../guide.md) [b](../my%20file.md) [c](./) [d](../guide.md#x)\n"
        self.assertEqual(self.check(body), [])

    def test_broken_link_reports_file_and_line(self):
        problems = self.check("ok\n\n[gone](../missing.md)\n")
        self.assertEqual(len(problems), 1)
        self.assertEqual(problems[0], "docs/develop/page.md:3: ../missing.md")

    def test_inline_code_is_ignored(self):
        # 这行在真实仓库里触发过误报：代码签名被当成链接目标
        body = "调用 `[self](const QJsonObject &doc)` 不是链接\n"
        self.assertEqual(self.check(body), [])

    def test_fenced_block_is_ignored(self):
        body = "```cpp\n// [x](../nope.md)\n```\n"
        self.assertEqual(self.check(body), [])

    def test_fence_keeps_line_numbers(self):
        # 围栏整段删掉会让后面的行号前移，报出来的位置就是错的；这里钉死行号。
        body = "```\ncode\nmore\n```\n\n[gone](../missing.md)\n"
        problems = self.check(body)
        self.assertEqual(problems, ["docs/develop/page.md:6: ../missing.md"])

    def test_custom_scheme_is_skipped(self):
        self.assertEqual(self.check("[p](plotscope://node/a) [d](data:text/plain,x)\n"), [])

    def test_windows_drive_path_is_still_resolved(self):
        # 盘符形似 scheme，但它是路径：不该被 URI 白名单吞掉
        problems = self.check("[w](C:/nope/x.md)\n")
        self.assertEqual(len(problems), 1)

    def test_external_and_anchor_are_skipped(self):
        body = "[h](https://example.com/a) [m](mailto:a@b) [t](tel:1) [s](#局部)\n"
        self.assertEqual(self.check(body), [])

    def test_image_link_is_checked(self):
        problems = self.check("![logo](../missing.png)\n")
        self.assertEqual(len(problems), 1)

    def test_angle_bracket_destination(self):
        self.assertEqual(self.check("[a](<../guide.md>)\n"), [])


class ExcludedTest(unittest.TestCase):
    def test_vendored_is_excluded(self):
        self.assertTrue(dl.excluded("src/3rdparty/ads/README.md"))
        self.assertTrue(dl.excluded("src/3rdparty/saribbon/readme-cn.md"))

    def test_first_party_is_not_excluded(self):
        self.assertFalse(dl.excluded("src/libs/AGENTS.md"))
        self.assertFalse(dl.excluded("docs/develop/persistence.md"))


if __name__ == "__main__":
    unittest.main()
