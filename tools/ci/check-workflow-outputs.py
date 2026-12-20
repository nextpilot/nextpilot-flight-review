#!/usr/bin/env python3
"""校验 workflow 里 `steps.<id>.outputs.<key>` 的输出契约是否成立。

GitHub Actions 不校验这件事：id 写错、key 拼错，都不会报错，运行时只拿到空串。
空串继续往下传，往往变成「命令参数缺失」——比如 base 变空后就是
`git diff ""...HEAD`（非法 ref），而失败点离真正原因隔着几十行。

更隐蔽的是加 `if:` 的门：条件不满足时整段步骤被跳过，通道坏了也显示绿。
所以这里做一次静态对齐：**引用了哪个 step 的哪个 output，那个 step 就必须真的写出过它。**

顺带查重复键：GitHub 对同一映射里的重复键是**硬失败**，但报的是「workflow file issue」、
run 名显示成文件路径、一个 job 都不建，PyYAML 却会静默取后一个值——本地 YAML 解析
能过、CI 直接废掉一个 workflow（改名时把 job 的 `name:` 插重了就是这么炸的）。

用法：
    tools/ci/check-workflow-outputs.py .github/workflows          # 目录
    tools/ci/check-workflow-outputs.py .github/workflows/build-and-test.yml   # 单文件

退出码：0 = 全部一致；1 = 存在未声明的引用；2 = 参数/文件问题。
"""

from __future__ import annotations

import argparse
import re
import sys
from pathlib import Path

# tools/ 进 sys.path：检查器模板在 runtime 底座里，脚本方式直跑也能 import。
if __package__ in (None, ""):
    sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from runtime.checker import (  # noqa: E402
    CheckContext,
    CheckerBase,  # noqa: E402
    Result,
    make_failed,
    make_passed,
    make_skipped,
    select,
)

# job 头：2 空格缩进的 `name:`（jobs: 的直接子键）
JOB_RE = re.compile(r"^  ([A-Za-z0-9_-]+):\s*$")
# step 头：6 空格缩进的 `- `
STEP_RE = re.compile(r"^      - ")
STEP_ID_RE = re.compile(r"^\s*id:\s*([A-Za-z0-9_-]+)")
# 写 outputs 的两种写法：echo "key=..." / printf 'key=%s\n' ...
OUT_WRITE_RE = re.compile(r"""^\s*(?:echo|printf)\s+["']?([A-Za-z_][A-Za-z0-9_-]*)=""")
GITHUB_OUTPUT_RE = re.compile(r'>>\s*"?\$GITHUB_OUTPUT"?')
# 引用
REF_RE = re.compile(r"steps\.([A-Za-z0-9_-]+)\.outputs\.([A-Za-z0-9_-]+)")


def check_file(path: Path) -> list[str]:
    """返回该文件里所有契约不成立的引用描述。"""
    lines = path.read_text(encoding="utf-8").splitlines()
    problems: list[str] = []

    job: str | None = None
    step_id: str | None = None
    seen_keys: dict[str, dict[str, int]] = {}
    # (job, step_id) -> 已写出的 output keys
    writes: dict[tuple[str, str], set[str]] = {}
    # (job, step_id) -> 定义所在行号（用于区分「id 不存在」与「key 没写」）
    defined: dict[tuple[str, str], int] = {}
    # job -> {step_id: 首次定义行号}
    job_steps: dict[str, dict[str, int]] = {}
    refs: list[tuple[str | None, int, str, str]] = []

    for no, line in enumerate(lines, start=1):
        m = JOB_RE.match(line)
        if m:
            job = m.group(1)
            step_id = None
            job_steps.setdefault(job, {})
            continue

        # 同一 job 里 4 空格缩进的键不能重复（name / runs-on / steps ...）。
        mk = re.match(r"^    ([A-Za-z0-9_-]+):", line)
        if mk and job:
            key = mk.group(1)
            bucket = seen_keys.setdefault(job, {})
            if key in bucket:
                problems.append(
                    f"job {job} 里键 {key!r} 重复（第 {no} 行，首次在第 {bucket[key]} 行）："
                    "GitHub 会整份 workflow 判为无效，本地 YAML 解析却不会报"
                )
            else:
                bucket[key] = no

        if STEP_RE.match(line):
            step_id = None
            continue

        m = STEP_ID_RE.match(line)
        if m and job is not None:
            step_id = m.group(1)
            defined[(job, step_id)] = no
            job_steps[job].setdefault(step_id, no)
            writes.setdefault((job, step_id), set())
            continue

        # 同一 step 内的 output 写入（job 为 None 的行不在任何 job 内，前面已过滤掉 id 绑定）
        if job is not None and step_id is not None and GITHUB_OUTPUT_RE.search(line):
            m = OUT_WRITE_RE.match(line)
            if m:
                writes.setdefault((job, step_id), set()).add(m.group(1).rstrip("="))

        for m in REF_RE.finditer(line):
            refs.append((job, no, m.group(1), m.group(2)))

    for job, no, ref_id, ref_key in refs:
        if job is None:
            problems.append(f"{path}:{no}: 引用 steps.{ref_id}.outputs.{ref_key}，但不在任何 job 内")
            continue
        if ref_id not in job_steps.get(job, {}):
            problems.append(
                f"{path}:{no}: job `{job}` 里引用了 steps.{ref_id}.outputs.{ref_key}，但没有 id: {ref_id} 的 step"
            )
            continue
        if ref_key not in writes.get((job, ref_id), set()):
            have = sorted(writes.get((job, ref_id), set())) or ["（无）"]
            problems.append(
                f"{path}:{no}: job `{job}` 引用 steps.{ref_id}.outputs.{ref_key}，"
                f"但该 step（第 {defined[(job, ref_id)]} 行）只写出过 {', '.join(have)}"
            )
    return problems


class WorkflowOutputs(CheckerBase):
    """workflow 里 `steps.<id>.outputs.<key>` 的引用必须有对应声明。"""

    name = "workflow-outputs"
    category = "guard"
    description = "校验 workflow steps.<id>.outputs.<key> 输出契约"
    stages = ("push", "ci")

    def configure(self, parser: argparse.ArgumentParser) -> None:
        parser.add_argument("targets", nargs="*", default=(), help="workflow 文件或目录")

    def check(self, ctx: CheckContext, args: argparse.Namespace) -> Result:
        targets_arg = args.targets or (".github/workflows",)

        targets: list[Path] = []
        for a in targets_arg:
            p = Path(a)
            if not p.is_absolute():
                p = ctx.root / p
            found = [p]
            if any(ch in a for ch in "*?["):
                found = [item for item in ctx.root.glob(a)]
            if not found:
                return make_failed(f"找不到路径：{a}")
            for item in found:
                if item.is_dir():
                    targets.extend(sorted(item.glob("*.yml")) + sorted(item.glob("*.yaml")))
                elif item.is_file():
                    targets.append(item)

        def get_rel_to_root(path: Path) -> str:
            try:
                return path.resolve().relative_to(ctx.root.resolve()).as_posix()
            except ValueError:
                return path.resolve().as_posix()

        # 位置参数点了名就按点名的查；没点名才由选面决定范围（未显式给 --scope 时按全仓）。
        if not args.targets:
            candidates = set(select(ctx, "*.yml", "*.yaml", fallback_all=True))
            targets = [t for t in targets if get_rel_to_root(t) in candidates]

        if not targets:
            return make_skipped("没有可检查的 workflow 文件")

        all_problems: list[str] = []
        for t in targets:
            all_problems.extend(check_file(t))

        if all_problems:
            print(f"[outputs] 发现 {len(all_problems)} 处输出契约不成立：")
            for msg in all_problems:
                print(f"  {msg}")
            print(
                '[outputs] 修法：要么给对应 step 补 `echo "key=value" >> "$GITHUB_OUTPUT"`，'
                "要么改引用点的 step id / key。"
            )
            return make_failed(f"{len(all_problems)} 处输出契约不成立")

        return make_passed(f"{len(targets)} 个 workflow，steps.x.outputs.y 引用全部有对应声明")


if __name__ == "__main__":
    raise SystemExit(WorkflowOutputs().main())
