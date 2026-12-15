#!/usr/bin/env python3
"""目录对位守卫：本仓不得长出基准（VSCode 1.148.0）里不存在的目录与源文件。

minimal 1:1 铁律此前有几道机器契约（arch-guard 的 include 边界、architecture-contract
的依赖矩阵、workbench-guard 的壳行数、doc-drift 的已删类型与文档引用），它们都不校验
「目录与源文件名是否和基准同名同层」——于是自造目录（`workbench/browser/dialogs`、
`base/browser/ui/themeIcon`）能静默长出来，事后只能靠人眼看。这道守卫补的就是这个洞。

判据（两档，方向相反）：
- FAIL「多出来的」：本仓子树里存在、而基准同层没有同名目录/源文件的路径。这是自造结构，
  必须归位（改成基准的名字与层级）或登记进 tools/ci/vscode-dir-baseline.txt 作为存量。
  方向选这条做阻断，是因为它数量可控、且正是漂移的实际来源。
- WARN「还没做的」：基准有、本仓还没有。这是迁移进度，不是错误，按目录聚合计数不阻断，
  免得上千条缺失把真问题淹掉。

比对范围：本仓 src/minimal 下每个顶层目录，只要基准有同名 `src/vs/<name>`，就整棵比对
（当前 base / code / editor / platform / workbench）。基准里 sessions、server、根级 d.ts
本仓无对位概念，不比对；本仓自造而基准没有的顶层目录单独 FAIL，不能默默不比对。

基准来源是仓库内置清单 tools/ci/vscode-tree-1.148.0.txt（src/vs 全量路径，14138 条，
不含 VSCode 源码），所以 CI 无需 clone VSCode 即可比对；清单与基线的维护规则见
docs/develop/push-gate.md 与 docs/design/vscode-alignment.md §19。

退出码：0 = 无新增漂移；1 = 有 FAIL；2 = 环境/清单问题。
"""

from __future__ import annotations

import argparse
import sys
from collections import Counter
from pathlib import Path

from check_runtime import add_common_args, context

STAGES = ("develop", "push", "ci")

ROOT = Path(__file__).resolve().parents[2]
TREE_FILE = "tools/ci/vscode-tree-1.148.0.txt"
BASELINE_FILE = "tools/ci/vscode-dir-baseline.txt"
ALIGNMENT_DOC = "docs/design/vscode-alignment.md"

MINIMAL_ROOT = "src/minimal"
VSCODE_ROOT = "src/vs"

SOURCE_SUFFIXES = {".h", ".hpp", ".cpp", ".cc", ".cxx", ".inl"}
IGNORED_NAMES = {"CMakeLists.txt", "AGENTS.md", "README.md"}
REPORT_TOP_DIRS = 10

FAIL = 0


def fail(message: str) -> None:
    global FAIL
    print(f"FAIL: {message}")
    FAIL = 1


def warn(message: str) -> None:
    print(f"WARN: {message}")


def read_lines(path: Path) -> list[str]:
    return [
        line.strip()
        for line in path.read_text(encoding="utf-8", errors="replace").splitlines()
        if line.strip() and not line.strip().startswith("#")
    ]


def load_tree() -> list[str]:
    """读内置基准清单；缺失即环境问题（fail-closed，不能静默跳过整道守卫）。"""
    path = ROOT / TREE_FILE
    if not path.is_file():
        print(f"ERROR: 缺少基准清单 {TREE_FILE}，生成命令见 {ALIGNMENT_DOC} §19", file=sys.stderr)
        raise SystemExit(2)
    return read_lines(path)


def load_baseline() -> tuple[set[str], set[str]]:
    """读存量漂移基线，返回（已登记目录集合，已登记文件集合）。

    文件以「仓库相对路径去掉源码后缀」为 key，与扫描侧同一口径。
    """
    path = ROOT / BASELINE_FILE
    if not path.is_file():
        return set(), set()
    dirs: set[str] = set()
    files: set[str] = set()
    for line in read_lines(path):
        kind, _, value = line.partition(" ")
        value = value.strip().rstrip("/")
        if not value:
            continue
        if kind == "dir":
            dirs.add(value)
        elif kind == "file":
            files.add(value)
        else:
            print(f"ERROR: {BASELINE_FILE} 行格式须为 `dir <路径>` 或 `file <路径>`：{line}", file=sys.stderr)
            raise SystemExit(2)
    return dirs, files


def tree_pairs(tree_paths: list[str]) -> tuple[list[tuple[str, str]], list[str]]:
    """本仓 src/minimal 顶层子树 ↔ 基准同名子树。

    两边都有的才比对；本仓自造、基准没有的顶层目录单独拿出来报错——
    悄悄跳过就等于给新顶层开无门槛通道。
    """
    base_tops = {p.split("/")[2] for p in tree_paths if p.count("/") >= 2}
    pairs: list[tuple[str, str]] = []
    unknown: list[str] = []
    for child in sorted((ROOT / MINIMAL_ROOT).iterdir()):
        if not child.is_dir():
            continue
        if child.name in base_tops:
            pairs.append((f"{MINIMAL_ROOT}/{child.name}", f"{VSCODE_ROOT}/{child.name}"))
        else:
            unknown.append(child.name)
    return pairs, unknown


def base_index(tree_paths: list[str], base_root: str) -> tuple[set[str], set[tuple[str, str]]]:
    """从基准清单切出某棵子树，返回（相对目录集合，相对（目录, 文件名去后缀）集合）。

    基准的 `test/` 目录与 `*.test.ts` 不参与：本仓测试在仓库根 `tests/`、按 ctest 组织，
    不镜像 VSCode 的测试树。把它们算进缺失只会让 WARN 虚高，掩盖真实缺口。
    """
    dirs: set[str] = set()
    keys: set[tuple[str, str]] = set()
    prefix = base_root + "/"
    for full in tree_paths:
        if not full.startswith(prefix):
            continue
        rel = full[len(prefix) :]
        parts = rel.split("/")
        if "test" in parts[:-1] or parts[-1].endswith(".test.ts"):
            continue
        # 目录：所有祖先路径前缀都算存在（清单里不一定列出目录条目）
        for i in range(1, len(parts)):
            dirs.add("/".join(parts[:i]))
        if parts[-1].endswith(".ts"):
            keys.add(("/".join(parts[:-1]), Path(parts[-1]).stem))
    return dirs, keys


def scan_local(local_root: str) -> tuple[set[str], set[tuple[str, str]]]:
    """扫本仓子树，返回（相对目录集合，相对（目录, 文件名去后缀）集合）。"""
    root = ROOT / local_root
    dirs: set[str] = set()
    keys: set[tuple[str, str]] = set()
    if not root.is_dir():
        return dirs, keys
    for path in root.rglob("*"):
        if path.is_dir():
            dirs.add(path.relative_to(root).as_posix())
            continue
        if path.name in IGNORED_NAMES or path.suffix.lower() not in SOURCE_SUFFIXES:
            continue
        parent = path.parent.relative_to(root).as_posix()
        keys.add(("" if parent == "." else parent, path.stem))
    return dirs, keys


def suggest_dir(leaf: str, base_dirs: set[str]) -> str:
    """给自造目录找基准里的同名目录，作为归位建议；找不到就不猜。"""
    hits = sorted(d for d in base_dirs if d.split("/")[-1] == leaf)
    if len(hits) == 1:
        return hits[0]
    return ""


def check_extra(
    local_root: str,
    base_dirs: set[str],
    base_keys: set[tuple[str, str]],
    local_dirs: set[str],
    local_keys: set[tuple[str, str]],
    base: set[str],
    baseline_files: set[str],
    seen: set[str],
) -> None:
    """FAIL 档：本仓有、基准同层没有的目录与源文件。"""
    for rel in sorted(local_dirs - base_dirs):
        tag = f"{local_root}/{rel}"
        seen.add(tag)
        if tag in base:
            continue
        hint = suggest_dir(rel.split("/")[-1], base_dirs)
        where = f"，基准同名目录在 {hint}（应归位）" if hint else ""
        fail(f"{tag}/: 基准无此目录{where}；确属承载差异请登记 {BASELINE_FILE}")

    for parent, stem in sorted(local_keys - base_keys):
        rel = f"{parent}/{stem}" if parent else stem
        tag = f"{local_root}/{rel}"
        seen.add(tag)
        if tag in baseline_files:
            continue
        fail(f"{tag}: 基准无同名源文件；应归位到基准同名文件，或登记 {BASELINE_FILE}")


def report_missing(local_root: str, base_root: str, base_keys: set[tuple[str, str]], local_keys, verbose: bool) -> int:
    """WARN 档：基准有、本仓没有——迁移进度，聚合报，不阻断。"""
    missing = sorted(base_keys - local_keys)
    if not missing:
        return 0
    buckets = Counter(rel.split("/")[0] if "/" in rel else "<root>" for rel, _ in missing)
    detail = "、".join(f"{name} {count}" for name, count in buckets.most_common(REPORT_TOP_DIRS))
    rest = len(buckets) - REPORT_TOP_DIRS
    tail = f"，其余 {rest} 个目录" if rest > 0 else ""
    warn(f"{local_root}: 基准有、本仓缺 {len(missing)} 个源文件（迁移未完成，不阻断）：{detail}{tail}")
    if verbose:
        for parent, stem in missing:
            rel = f"{parent}/{stem}.ts" if parent else f"{stem}.ts"
            print(f"  MISSING {base_root}/{rel}")
    return len(missing)


def main() -> int:
    global FAIL
    FAIL = 0
    parser = argparse.ArgumentParser(add_help=True)
    add_common_args(parser)
    parser.add_argument("--list-missing", action="store_true", help="列出基准有、本仓缺的全部源文件")
    args = parser.parse_args()
    context(args)  # 公共环境（PS_*）；本守卫是结构比对，不使用 diff scope

    tree_paths = load_tree()
    base_dirs_flat, base_files_flat = load_baseline()

    print("=== 目录对位守卫（check-vscode-alignment）===")
    print(f"基准：VSCode 1.148.0（{TREE_FILE}，src/vs 全量 {len(tree_paths)} 条路径）")

    pairs, unknown_tops = tree_pairs(tree_paths)
    for name in unknown_tops:
        fail(
            f"{MINIMAL_ROOT}/{name}/: 基准无此顶层子树（VSCode 无 {VSCODE_ROOT}/{name}）；"
            f"要么并回已对位子树，要么登记 {BASELINE_FILE}"
        )
    print(f"比对子树 {len(pairs)} 棵：{'、'.join(local for local, _ in pairs)}")

    local_total = 0
    missing_total = 0
    seen: set[str] = set()
    for local_root, base_root in pairs:
        base_dirs, base_keys = base_index(tree_paths, base_root)
        local_dirs, local_keys = scan_local(local_root)
        local_total += len(local_keys)
        check_extra(local_root, base_dirs, base_keys, local_dirs, local_keys, base_dirs_flat, base_files_flat, seen)
        missing_total += report_missing(local_root, base_root, base_keys, local_keys, args.list_missing)

    stale = sorted((base_dirs_flat | base_files_flat) - seen)
    for tag in stale:
        warn(f"{tag}: 基线已登记但当前扫描不再产生（多半已归位），请删掉该行")

    registered = len(base_dirs_flat) + len(base_files_flat)
    if not args.list_missing:
        print(f"本仓已对位源文件 {local_total} 个；存量漂移登记 {registered} 条（{BASELINE_FILE}）")
        print(f"基准缺 {missing_total} 个源文件（不阻断）")

    if FAIL:
        print("=== 目录对位守卫未通过：出现基准里不存在的目录或源文件 ===")
        print(f"处置：改成基准的名字与层级，或按文件头注释登记到 {BASELINE_FILE} 并同步 {ALIGNMENT_DOC} §19")
        return 1
    print("=== 目录对位守卫通过：无新增自造目录/文件 ===")
    return 0


if __name__ == "__main__":
    sys.exit(main())
