"""psc 一级命令的模板类 —— 继承 + 声明 name/summary + 实现 parser/run 即被 psc 发现。

和 Django 的 ``BaseCommand``、setuptools 的 ``Command`` 同一个思路：命令是一个类，
**继承即注册**。注册发生在 import 那一刻（``__init_subclass__``），psc 只把各域模块
import 一遍就能读到 ``Command.registry``，不需要扫描源码，也不要求命令类长成某个形态。

约定（守卫 ``tools/ci/check-psc-registry.py`` 拦）：
- 类属性 ``name`` 必填且全局唯一，``summary`` 必填，``hidden`` 可选；
- ``parser(prog)`` 给 psc 渲染 ``-h``：默认走 ``configure``，特殊命令可整体 override
  （如借下游已有 parser 的命令）；
- ``run(argv, repo_root)`` 必填，签名为原始参数列表 —— psc 不替命令解析参数，
  参数真源在命令自己手里，透传保序不打散。

单动词命令直接在自己的脚本里继承；一个域要出多个命令时，可以共用一个域内基类
（如门禁检查器的 ``CheckerBase``）。没有"每个命令一个中间文件"这回事。
"""

from __future__ import annotations

import argparse
import sys
from pathlib import Path
from typing import ClassVar


def _owner(cls: type) -> tuple[str, str]:
    """类的身份 = 定义它的文件 + 类名。

    同一个文件可能以 ``ci.check_doc_links`` 与 ``check_doc_links`` 两个模块名被加载
    （包方式 / 按路径方式），模块名不能当身份，否则同一份实现会被判成重名。
    """
    module = sys.modules.get(cls.__module__)
    path = getattr(module, "__file__", "") or cls.__module__
    return (str(Path(path).resolve()) if path else "", cls.__qualname__)


class Command:
    """psc 一级命令模板。"""

    #: 已注册的命令类：动词名 → 类。import 时由 ``__init_subclass__`` 填入。
    registry: ClassVar[dict[str, type[Command]]] = {}
    #: 重名登记：``(动词名, 先注册的类, 后注册的类)``。重名是错误，交给守卫报。
    conflicts: ClassVar[list[tuple[str, type[Command], type[Command]]]] = []

    #: 动词名，用户敲的词（`psc <name>`）
    name: str = ""
    #: 一行说明，进 `psc --help`
    summary: str = ""
    #: True 时不进 `psc --help`（内部接口）
    hidden: bool = False

    @classmethod
    def get_command_name(cls) -> str:
        """进 ``Command.registry`` 的名字，默认就是 ``name``。

        域给命令统一加前缀时覆写本方法（检查器 → ``check-<name>``），类体只声明自己的短名。
        """
        return cls.name if isinstance(cls.name, str) else ""

    def __init_subclass__(cls, **kwargs: object) -> None:
        """子类定义即注册：只有自己声明了名字的类才算一级命令。"""
        super().__init_subclass__(**kwargs)
        name = cls.get_command_name()
        if not isinstance(name, str) or not name:
            return
        registered = Command.registry.get(name)
        same = registered is not None and _owner(registered) == _owner(cls)
        if registered is None or same:
            # 同一个类被重新 import（同一文件换了模块名加载）时覆盖，不算重名。
            Command.registry[name] = cls
        else:
            Command.conflicts.append((name, registered, cls))

    def configure(self, parser: argparse.ArgumentParser) -> None:
        """往 parser 里加本命令的参数（参数说明的唯一定义处）。"""
        raise NotImplementedError(f"{type(self).__name__}.configure 未实现")

    def parser(self, prog: str | None = None) -> argparse.ArgumentParser:
        """本命令的参数 parser。默认走 configure；借下游 parser 的命令可整体 override。"""
        ap = argparse.ArgumentParser(prog=prog or f"psc {self.name}")
        self.configure(ap)
        return ap

    def run(self, argv: list[str], repo_root: Path) -> int:
        """执行命令：收到原始参数列表与仓库根，返回退出码。"""
        raise NotImplementedError(f"{type(self).__name__}.run 未实现")
