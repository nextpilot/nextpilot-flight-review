"""psc 一级命令注册回归集：命令归各域、注册表按域发现、handler 分发到位。

只测结构不测真实安装：命令模块是否落在所属域的 commands/、registry 的 domain 与
name 映射是否对、handler 是否真的调到该模块的 run、setup 动词改写（doctor→check）
与 install 自举标志是否保持。跑法：
    python3 -m unittest discover -s tools/tests -p 'test_*.py'
"""

from __future__ import annotations

import importlib
import sys
import unittest
from pathlib import Path
from unittest import mock

TOOLS = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(TOOLS))

from psc import registry  # noqa: E402

# 命令 → 贡献它的域。加命令时这里跟着长，注册表本身不用改。
DOMAINS = {
    "install": "setup",
    "uninstall": "setup",
    "doctor": "setup",
    "repair": "setup",
    "update": "setup",
    "prepare": "setup",
    "check": "ci",
    "build": "build",
    "gen": "codegen",
    "pack": "pack",
}


class CommandModuleTest(unittest.TestCase):
    def test_every_command_has_module_with_run(self):
        for name, domain in DOMAINS.items():
            with self.subTest(name=name):
                mod = importlib.import_module(f"{domain}.commands.{name}")
                self.assertTrue(callable(getattr(mod, "run", None)), f"{name}.run 缺失")

    def test_registry_covers_all_commands(self):
        self.assertEqual(set(registry.COMMANDS), set(DOMAINS))

    def test_registry_records_contributing_domain(self):
        for name, domain in DOMAINS.items():
            with self.subTest(name=name):
                self.assertEqual(registry.COMMANDS[name].domain, domain)

    def test_visible_commands_hide_prepare(self):
        names = {c.name for c in registry.visible_commands()}
        self.assertNotIn("prepare", names)
        for name in ("install", "doctor", "check", "build", "gen", "pack"):
            self.assertIn(name, names)

    def test_psc_holds_no_commands(self):
        # 一级命令归各域；psc 自己有 commands/ 就是回退。
        self.assertFalse((TOOLS / "psc" / "commands").exists())


class ParserTest(unittest.TestCase):
    """命令 help 由命令自己的 build_parser 生成，register 不另存一份参数文本。"""

    def test_every_command_renders_help(self):
        for name in registry.COMMANDS:
            with self.subTest(name=name):
                cmd = registry.COMMANDS[name]
                parser = cmd.parser()
                self.assertIsNotNone(parser, f"{name} 没提供 build_parser")
                self.assertEqual(parser.prog, f"psc {name}")
                self.assertIn(f"psc {name}", parser.format_help())

    def test_check_help_lists_its_own_flags(self):
        text = registry.COMMANDS["check"].parser().format_help()
        for flag in ("--stage", "--scope", "--only"):
            self.assertIn(flag, text)

    def test_install_help_comes_from_setup_core(self):
        # 参数定义只有 setup.py 里那一份，命令模块转手暴露，不重写。
        text = registry.COMMANDS["install"].parser().format_help()
        self.assertIn("--dry-run", text)
        self.assertIn("--only", text)

    def test_metadata_has_no_handwritten_help_fields(self):
        # USAGE / DETAIL / FLAGS 已废弃：手写一份 + parser 一份就是两个真源。
        meta = registry.read_metadata(
            registry.TOOLS_DIR / "ci" / "commands" / "check.py",
        )
        self.assertEqual(set(meta) - {"NAME", "SUMMARY", "PHASE", "HIDDEN"}, set())


class HandlerWiringTest(unittest.TestCase):
    def test_handler_dispatches_to_domain_module_run(self):
        for name, domain in DOMAINS.items():
            with self.subTest(name=name):
                mod = importlib.import_module(f"{domain}.commands.{name}")
                handler = registry.COMMANDS[name].handler
                self.assertIsNotNone(handler)
                with mock.patch.object(mod, "run", lambda argv, root: 7):
                    self.assertEqual(handler([], TOOLS.parent), 7, f"{name} handler 没落到 {mod.__name__}.run")

    def test_doctor_maps_to_setup_check(self):
        # psc doctor 必须转调 setup.py 的 check 动词（check 名留给门禁）。
        module = importlib.import_module("setup.commands.doctor")
        src = Path(module.__file__).read_text(encoding="utf-8")
        self.assertIn('run_setup("check"', src)

    def test_install_keeps_bootstrap(self):
        module = importlib.import_module("setup.commands.install")
        src = Path(module.__file__).read_text(encoding="utf-8")
        self.assertIn("bootstrap=True", src)


if __name__ == "__main__":
    unittest.main()
