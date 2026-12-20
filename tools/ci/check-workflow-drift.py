#!/usr/bin/env python3
"""workflow 真源漂移守卫：校验 CI workflow 里手写的构建参数与单一真源逐字一致。

背景：本地 ``psc build`` 从 ``tools/build/configs.py`` 取构建参数；CI 的
``build-and-test.yml`` 里同名字段是手写的 mirror。两者一旦漂移，就会出现
"本地能过、CI 红"（或反过来）——这类差异编译器不报、review 极难发现，
正是 ``configs.py`` 注释里"逐字一致"那句承诺要靠机器守住的东西。

做法：把这类"真源 ↔ 手写 mirror"关系登记为契约表：每条契约指明真源文件里的
常量、workflow 文件、job、以及提取 mirror 值的正则。比对是双向的——任一侧
手改、另一侧没跟上就红。静态读取（AST + 正则），不 import 真源模块、不执行
workflow，因此守卫本身无副作用、不依赖构建工具链。

明确排除 ``sanitizers.yml``：那是 weekly 全量插桩腿，SAN flag 与每次推送的
``test-sanitizers`` 腿本就不同（额外 -g / -fno-sanitize-recover=undefined），
不属于本守卫的对齐对象，不能拿它判漂移。

用法：
    tools/ci/check-workflow-drift.py              # 校验当前仓库根
    tools/ci/check-workflow-drift.py --root <repo> # 指定仓库根
"""

from __future__ import annotations

import argparse
import ast
import re
import sys
from dataclasses import dataclass
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
# tools/ 进 sys.path：检查器模板在 runtime 底座里，脚本方式直跑也能 import。
if __package__ in (None, ""):
    sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from runtime.checker import (  # noqa: E402
    CheckContext,
    CheckerBase,  # noqa: E402
    Result,
    make_failed,
    make_passed,
)
from runtime.env import REPO  # noqa: E402

ROOT = REPO.root


@dataclass(frozen=True)
class Contract:
    """一条真源 ↔ mirror 契约。

    source   configs.py 里的模块级 str 常量名
    workflow .github/workflows 下的文件名
    job      workflow 里的 job key
    pattern  从该 job 段里提取 mirror 值的正则，须含恰好一个捕获组
    label    报告漂移时的可读名
    """

    source: str
    workflow: str
    job: str
    pattern: str
    label: str


CONTRACTS: tuple[Contract, ...] = (
    Contract(
        "SAN_FLAGS",
        "build-and-test.yml",
        "test-sanitizers",
        r"^\s*SAN='([^']*)'",
        "SAN 编译 flag（C/CXX）",
    ),
    Contract(
        "SAN_LINK_FLAGS",
        "build-and-test.yml",
        "test-sanitizers",
        r"-DCMAKE_EXE_LINKER_FLAGS='([^']*)'",
        "SAN 可执行链接 flag",
    ),
    Contract(
        "SAN_LINK_FLAGS",
        "build-and-test.yml",
        "test-sanitizers",
        r"-DCMAKE_SHARED_LINKER_FLAGS='([^']*)'",
        "SAN 共享库链接 flag",
    ),
)

# 顶层 job key 是 2 空格缩进 + 名字 + 冒号 + 行尾，无内联值（有值是 name: 等字段）。
JOB_HEAD = re.compile(r"^  [A-Za-z][\w-]*:\s*$", re.M)


def source_constants(path: Path) -> dict[str, str]:
    """静态读取模块级 str 常量（AST，不 import、无副作用）。"""
    tree = ast.parse(path.read_text(encoding="utf-8"), filename=str(path))
    values: dict[str, str] = {}
    for node in tree.body:
        if not isinstance(node, ast.Assign) or not isinstance(node.value, ast.Constant):
            continue
        if not isinstance(node.value.value, str):
            continue
        for target in node.targets:
            if isinstance(target, ast.Name):
                values[target.id] = node.value.value
    return values


def job_block(text: str, job: str) -> str | None:
    """取一个 job 的正文（从它的 key 到下一个顶层 key 之前）。"""
    head = re.search(rf"^  {re.escape(job)}:\s*$", text, re.M)
    if head is None:
        return None
    rest = text[head.end() :]
    next_head = JOB_HEAD.search(rest)
    return rest[: next_head.start()] if next_head else rest


def verify(root: Path = ROOT) -> Result:
    source_file = root / "tools" / "build" / "configs.py"
    workflows_dir = root / ".github" / "workflows"

    if not source_file.is_file():
        return make_failed(f"真源文件缺失：{source_file}")
    constants = source_constants(source_file)

    problems: list[str] = []
    checked = 0
    for contract in CONTRACTS:
        expected = constants.get(contract.source)
        if expected is None:
            problems.append(f"真源 {source_file.name} 缺常量 {contract.source}（{contract.label}）")
            continue

        wf = workflows_dir / contract.workflow
        if not wf.is_file():
            problems.append(f"workflow 缺失：{wf}")
            continue
        block = job_block(wf.read_text(encoding="utf-8"), contract.job)
        if block is None:
            problems.append(
                f"{contract.workflow} 找不到 job {contract.job!r}（{contract.label}）——job 改名后守卫的契约要同步"
            )
            continue

        match = re.search(contract.pattern, block, re.M)
        if match is None:
            problems.append(
                f"{contract.workflow}:{contract.job} 提取不到{contract.label}"
                f"（模式 {contract.pattern!r}）——workflow 换了写法，守卫契约要同步"
            )
            continue

        actual = match.group(1)
        checked += 1
        if actual != expected:
            problems.append(
                f"{contract.label}漂移：真源 {contract.source}={expected!r}；"
                f"{contract.workflow}:{contract.job}={actual!r}"
            )

    if problems:
        return make_failed(
            f"workflow 真源契约有 {len(problems)} 处漂移（已比对 {checked} 项）",
            tuple(f"  - {item}" for item in problems),
        )
    return make_passed(
        f"workflow 真源契约健康：{checked} 项与 configs.py 逐字一致（weekly sanitizers.yml 为全量腿，不在对齐范围）"
    )


class WorkflowDrift(CheckerBase):
    """workflow 手写镜面与 configs.py 真源逐字比对。"""

    name = "workflow-drift"
    category = "guard"
    description = "校验 workflow 手写构建参数与 configs.py 单一真源逐字一致"
    stages = ("push", "ci")

    def check(self, ctx: CheckContext, args: argparse.Namespace) -> Result:
        # 全仓静态校验，不用选面；--root 显式给了就按它算。
        root = args.root.expanduser().resolve()
        result = verify(root)
        for line in result.details:
            print(line)
        return result


if __name__ == "__main__":
    raise SystemExit(WorkflowDrift().main())
