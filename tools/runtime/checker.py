"""门禁检查器的模板类 —— 继承 + 声明 name/stages + 实现 check(ctx) 即被门禁发现。

和 ``Command`` 同一思路：检查器是一个类，**继承即注册**（``__init_subclass__``）。
门禁（``tools/ci``）把 ``tools/ci/check-*.py`` import 一遍，按阶段从
``Checker.registry`` 里选检查器；跑的时候同进程实例化调用 ``check(ctx)``。

约定（守卫 ``tools/ci/check-ci-registry.py`` 拦）：
- 类属性 ``name`` 必填，与文件名一致（``check-foo.py`` ↔ ``name = "foo"``）；
- ``stages`` 决定哪些阶段跑（``("push", "ci")`` 或 ``{"commit": "write", ...}``）；
- ``category`` / ``description`` 进门禁 help 与分组；
- ``configure(parser)`` 加私有参数（可选）；``check(ctx)`` 返回 ``Result``（必填）；
- ``main(argv)`` 给脚本独立执行（``if __name__ == "__main__": raise SystemExit(...)``）。
"""

from __future__ import annotations

import argparse
from typing import ClassVar

from .result import Result
from .scope import Context, add_common_args, context


class Checker:
    """门禁检查器模板。"""

    #: 已注册的检查器类：短名 → 类。import 时由 ``__init_subclass__`` 填入。
    registry: ClassVar[dict[str, type["Checker"]]] = {}

    #: 检查器短名（不带 check- 前缀），与文件名一致
    name: str = ""
    #: 分组：guard / format / build / license / vendor 等
    category: str = "guard"
    #: 一行说明，进门禁清单与 help
    description: str = ""
    #: 参与哪些阶段；dict 形态可给每个阶段指定 action（check / write）
    stages: tuple[str, ...] | dict[str, str] = ()

    def __init_subclass__(cls, **kwargs: object) -> None:
        """子类定义即注册：只有自己声明了 ``name`` 的类才算门禁检查器。"""
        super().__init_subclass__(**kwargs)
        name = cls.__dict__.get("name", "")
        if isinstance(name, str) and name:
            Checker.registry[name] = cls

    def configure(self, parser: argparse.ArgumentParser) -> None:
        """加本检查器的私有参数（公共参数由模板统一加）。"""
        return None

    def check(self, ctx: Context, args: argparse.Namespace) -> Result:
        """跑检查：``ctx`` 是门禁的选面上下文，``args`` 是本检查器的全量参数。"""
        raise NotImplementedError(f"{type(self).__name__}.check 未实现")

    def build_parser(self, prog: str | None = None) -> argparse.ArgumentParser:
        ap = argparse.ArgumentParser(prog=prog, add_help=True, description=self.description)
        add_common_args(ap)
        self.configure(ap)
        return ap

    def main(self, argv: list[str] | None = None) -> int:
        """脚本独立执行：解析公共参数 + 私有参数，跑检查，返回退出码。"""
        args = self.build_parser().parse_args(argv)
        result = self.check(context(args), args)
        if result.message:
            print(f"[{self.name}] {result.message}")
        return result.exit_code
