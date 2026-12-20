"""psc 一级命令注册回归集：命令归各域、继承即注册、门面只做发现与分发。

只测结构不测真实安装：命令类是否落在所属域的脚本里、``Command.registry`` 覆盖
了全部一级命令、``psc`` 自己不持有命令、每个命令的 ``-h`` 由自己的 parser 渲染。
跑法：
    python3 -m unittest discover -s tools/tests -p 'test_*.py'
"""

from __future__ import annotations

import sys
import unittest
from pathlib import Path

TOOLS = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(TOOLS))

from psc import registry  # noqa: E402
from runtime.checker import CheckerBase  # noqa: E402
from runtime.command import Command  # noqa: E402

# 命令 → 贡献它的模块第一段。加命令时这里跟着长，注册表本身不用改。
# 六个工具链动词与 check 门禁导演是 runtime 契约层的命令（装 / 卸 / 体检 / 修 / 版本 /
# prepare 是工具契约，check 是按 stage 挑选检查器的导演，都不属于任何域的业务），
# 其余命令住在各自域。都不在 psc 自身。
DOMAINS = {
    "install": "runtime",
    "uninstall": "runtime",
    "doctor": "runtime",
    "repair": "runtime",
    "update": "runtime",
    "prepare": "runtime",
    "check": "runtime",
    "build": "build",
    "gen": "codegen",
    "pack": "pack",
}


def checker_commands() -> dict[str, str]:
    """检查器贡献的命令：一个文件一条 ``check-<短名>``，模块第一段是 ``ci``。"""
    return {
        cls.get_command_name(): cls.__module__.split(".")[0]
        for cls in Command.registry.values()
        if issubclass(cls, CheckerBase)
    }


def expected_commands() -> dict[str, str]:
    return {**DOMAINS, **checker_commands()}


class CommandRegistryTest(unittest.TestCase):
    def test_registry_covers_all_commands(self):
        self.assertEqual(set(registry.COMMANDS), set(expected_commands()))

    def test_every_checker_is_a_first_level_command(self):
        # 检查器自己就是 psc 一级命令：不起 check-<名字> 就说明它没接进门面。
        checkers = [cls for cls in Command.registry.values() if issubclass(cls, CheckerBase)]
        self.assertTrue(checkers, "没发现任何检查器")
        for name in checker_commands():
            with self.subTest(name=name):
                self.assertIn(name, registry.COMMANDS)

    def test_registry_is_the_runtime_table(self):
        # 注册表不是另存的一份清单：它就是模板类在 import 时收到的子类。
        for name in expected_commands():
            with self.subTest(name=name):
                self.assertIs(registry.COMMANDS[name].cls, Command.registry[name])
                self.assertTrue(issubclass(Command.registry[name], Command))

    def test_command_class_lives_in_its_domain(self):
        for name, domain in expected_commands().items():
            with self.subTest(name=name):
                self.assertEqual(registry.COMMANDS[name].cls.__module__.split(".")[0], domain)

    def test_visible_commands_hide_prepare(self):
        names = {c.name for c in registry.visible_commands()}
        self.assertNotIn("prepare", names)
        for name in ("install", "doctor", "check", "build", "gen", "pack"):
            self.assertIn(name, names)

    def test_psc_holds_no_commands(self):
        # 一级命令归各域；psc 自己有 commands/ 就是回退。
        self.assertFalse((TOOLS / "psc" / "commands").exists())

    def test_no_discovery_problems(self):
        # 命令发现是 import 一遍各域脚本：有加载失败说明某个域的脚本坏了。
        self.assertEqual([f"{p.path.name}: {p.error}" for p in registry.PROBLEMS], [])


class ParserTest(unittest.TestCase):
    """命令 help 由命令自己的 parser 生成，注册表不另存一份参数文本。"""

    def test_every_command_renders_help(self):
        for name in registry.COMMANDS:
            with self.subTest(name=name):
                parser = registry.COMMANDS[name].parser()
                self.assertIsNotNone(parser, f"{name} 没提供 parser")
                self.assertEqual(parser.prog, f"psc {name}")
                self.assertIn(f"psc {name}", parser.format_help())

    def test_check_help_lists_its_own_flags(self):
        text = registry.COMMANDS["check"].parser().format_help()
        for flag in ("--stage", "--scope", "--only"):
            self.assertIn(flag, text)

    def test_install_help_comes_from_the_verb_command(self):
        # 参数定义只有动词命令里那一份，单跑组件走它自己的 parser，不外挂第二套。
        text = registry.COMMANDS["install"].parser().format_help()
        self.assertIn("--dry-run", text)
        self.assertIn("--only", text)

    def test_metadata_has_no_handwritten_help_fields(self):
        # USAGE / DETAIL / FLAGS 已废弃：手写一份 + parser 一份就是两个真源。
        for name, cls in Command.registry.items():
            with self.subTest(name=name):
                for field in ("USAGE", "DETAIL", "FLAGS"):
                    self.assertNotIn(field, cls.__dict__)


class ConflictTest(unittest.TestCase):
    def test_duplicate_name_records_conflict_and_keeps_first(self):
        saved_registry = dict(Command.registry)
        saved_conflicts = list(Command.conflicts)
        try:
            first = type("FirstDup", (Command,), {"name": "dup-test", "summary": "a"})
            self.assertIs(Command.registry["dup-test"], first)
            second = type("SecondDup", (Command,), {"name": "dup-test", "summary": "b"})
            # 先注册的胜出，后来的进冲突表 —— 由 check-psc-registry 报出来。
            self.assertIs(Command.registry["dup-test"], first)
            self.assertIn(("dup-test", first, second), Command.conflicts)
        finally:
            Command.registry.clear()
            Command.registry.update(saved_registry)
            Command.conflicts[:] = saved_conflicts


if __name__ == "__main__":
    unittest.main()
