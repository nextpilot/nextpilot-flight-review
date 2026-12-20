"""构建契约：``psc build`` 这类"一次 configure → build → ctest"的命令继承它。

契约只管所有构建命令都一样的部分：命令身份（``Command``）、仓库根由门面给定
（命令不必再猜 cwd）、执行体由域实现。构建配置表、编译参数、测试开关都在域里
（``tools/build/``），这里不认识任何配置名。
"""

from __future__ import annotations

from pathlib import Path

from .command import Command


class BuildBase(Command):
    """构建命令模板：子类只实现 ``perform(argv, repo_root)``。"""

    def perform(self, argv: list[str], repo_root: Path) -> int:
        """执行一次构建，返回退出码（0 表示 configure / build / ctest 全过）。"""
        raise NotImplementedError(f"{type(self).__name__}.perform 未实现")

    def run(self, argv: list[str], repo_root: Path) -> int:
        """把门面定好的仓库根补进参数：``--root`` 是构建域的参数，写一次就够。"""
        rest = list(argv)
        if "--root" not in rest:
            rest += ["--root", str(repo_root)]
        return int(self.perform(rest, repo_root))


__all__ = ["BuildBase"]
