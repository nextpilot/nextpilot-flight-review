#!/usr/bin/env python3
"""ci 注册表守卫：检查器的元数据完整性 + 类别去向契约。

这是 Phase 2 的「新增检查器自动进本地和 GitHub」落地点：
新放一个 check-*.py 却忘了声明 CATEGORY / DESCRIPTION，或类别写错、阶段名写错，
本守卫红；守卫本身是第一个用 check(ctx) -> Result 新协议写的检查器，
preflight 与 lint 都能直接跑它。

校验三件事：
1. 头部元数据完整（复用 ci_registry.issues）；
2. NAME 短名唯一（两个脚本抢一个短名会让 psc check --list 混淆）；
3. guard / format / shell 三类必须有 CI 去向：要么在 lint.yml 的 job 里被调用，
   要么在本地 preflight 的 STAGES 里登记——防止「加了脚本但哪边都不跑」。

用法：
    tools/ci/check-ci-registry.py                    # 全量校验
    tools/ci/check-ci-registry.py --root <repo>      # 指定仓库根
"""

from __future__ import annotations

import argparse
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

from check_runtime import add_common_args  # noqa: E402
from ci_protocol import Result, failed, passed  # noqa: E402
from ci_registry import discover, issues  # noqa: E402

NAME = "ci-registry"
CATEGORY = "guard"
STAGES = ("push", "ci")
DESCRIPTION = "校验 ci 检查器元数据完整、短名唯一、类别有 CI 去向"

ROOT = Path(__file__).resolve().parents[2]
LINT_YML = ROOT / ".github" / "workflows" / "lint.yml"

# 这些类别属 lint 快速并行 job / 本地 preflight；必须有去向声明。
CI_BOUND_CATEGORIES = frozenset({"guard", "format", "shell"})


def check(root: Path = ROOT) -> Result:
    metas = discover(root / "tools" / "ci")
    problems = issues(metas)

    # 短名唯一。
    seen: dict[str, str] = {}
    for meta in metas:
        if meta.name in seen:
            problems.append(f"短名冲突：{seen[meta.name]} 与 {meta.file} 都叫 {meta.name!r}")
        else:
            seen[meta.name] = meta.file

    # 类别去向：guard/format/shell 要进 CI（lint.yml）或至少登记在 STAGES。
    lint_text = LINT_YML.read_text(encoding="utf-8") if LINT_YML.is_file() else ""
    for meta in metas:
        if meta.category not in CI_BOUND_CATEGORIES:
            continue
        in_lint = meta.file in lint_text or meta.name in lint_text
        declared_stage = bool(meta.stages)
        if not in_lint and not declared_stage:
            problems.append(f"{meta.file}: {meta.category} 类但既不在 lint.yml 也无 STAGES 去向")

    if problems:
        return failed(
            f"ci 注册表有 {len(problems)} 处问题",
            tuple(f"  - {item}" for item in problems),
        )
    return passed(f"ci 注册表健康：{len(metas)} 个检查器，元数据/短名/去向齐全")


def main() -> int:
    parser = argparse.ArgumentParser(description=DESCRIPTION)
    # 接收 preflight 透传的公共参数（--root/--scope/--work/--stage/--action/--include/--ignore/--env）。
    # 本守卫是全仓静态校验，不用选面，但必须认这些参数，否则会被门禁判「参数不被接受」。
    add_common_args(parser)
    args = parser.parse_args()

    result = check(args.root.expanduser().resolve())
    print(result.message)
    for line in result.details:
        print(line)
    return 0 if result.passed else 1


if __name__ == "__main__":
    raise SystemExit(main())
