"""psc 门面薄拆包回归集：每命令一模块、注册表直连、setup 动词映射不变。

只测结构不测真实安装：命令模块是否齐全、registry handler 是否直连模块 run、
setup 域动词改写（doctor→check）与 install 自举标志是否保持。跑法：
    python3 -m unittest discover -s tools/tests -p 'test_*.py'
"""

from __future__ import annotations

import sys
import unittest
from pathlib import Path

TOOLS = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(TOOLS))

from psc import registry  # noqa: E402
from psc.commands import (  # noqa: E402
    build,
    check,
    doctor,
    gen,
    install,
    pack,
    prepare,
    repair,
    uninstall,
    update,
)


class CommandModuleTest(unittest.TestCase):
    def test_every_command_has_module_with_run(self):
        modules = {
            "install": install,
            "uninstall": uninstall,
            "doctor": doctor,
            "repair": repair,
            "update": update,
            "prepare": prepare,
            "check": check,
            "build": build,
            "gen": gen,
            "pack": pack,
        }
        for name, mod in modules.items():
            with self.subTest(name=name):
                self.assertTrue(callable(getattr(mod, "run", None)), f"{name}.run 缺失")

    def test_registry_covers_all_commands(self):
        expected = {
            "install",
            "uninstall",
            "doctor",
            "repair",
            "update",
            "prepare",
            "check",
            "build",
            "gen",
            "pack",
        }
        self.assertEqual(set(registry.COMMANDS), expected)

    def test_visible_commands_hide_prepare(self):
        names = {c.name for c in registry.visible_commands()}
        self.assertNotIn("prepare", names)
        for name in ("install", "doctor", "check", "build", "gen", "pack"):
            self.assertIn(name, names)


class HandlerWiringTest(unittest.TestCase):
    def test_handlers_point_to_module_run(self):
        # 薄拆包后 registry 的 handler 应直接指向各命令模块的 run，不再走集中 handle。
        # handler 是 lambda a,r: <mod>.run(a,r)，闭包捕获的是对应命令模块。
        modules = {
            "install": install,
            "uninstall": uninstall,
            "doctor": doctor,
            "repair": repair,
            "update": update,
            "prepare": prepare,
            "check": check,
            "build": build,
            "gen": gen,
            "pack": pack,
        }
        for name, mod in modules.items():
            with self.subTest(name=name):
                handler = registry.COMMANDS[name].handler
                self.assertIsNotNone(handler)
                closes = handler.__closure__ or ()
                captured = [cell.cell_contents for cell in closes]
                self.assertIn(mod, captured, f"{name} handler 未直连 {mod.__name__}")
                self.assertTrue(callable(mod.run))

    def test_doctor_maps_to_setup_check(self):
        # psc doctor 必须转调 setup.py 的 check 动词（check 名留给门禁）。
        import inspect

        src = inspect.getsource(doctor)
        self.assertIn('run_setup("check"', src)

    def test_install_keeps_bootstrap(self):
        import inspect

        src = inspect.getsource(install)
        self.assertIn("bootstrap=True", src)

    def test_legacy_handle_still_importable(self):
        # 兼容垫片：旧入口经 commands.handle 转调仍可用。
        from psc.commands import handle

        self.assertTrue(callable(handle))


if __name__ == "__main__":
    unittest.main()
