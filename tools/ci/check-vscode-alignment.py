#!/usr/bin/env python3
"""对位守卫：本仓不得长出基准（VSCode 1.148.0）里不存在的目录、源文件与名字。

minimal 1:1 铁律此前有几道机器契约（arch-guard 的 include 边界、architecture-contract
的依赖矩阵、workbench-guard 的壳行数、doc-drift 的已删类型与文档引用），它们都不校验
「目录与源文件名是否和基准同名同层」「类名与命令 id 是否沿用基准原名」——于是自造目录
（`workbench/browser/dialogs`、`base/browser/ui/themeIcon`）、自造名词（`workbench 里
没有的类名`、`theme.set` 这类命令 id）能静默长出来，事后只能靠人眼看。这道守卫补的就是
这两个洞。

判据（三档，方向相反）：
- FAIL「多出来的」：本仓子树里存在、而基准同层没有同名目录/源文件的路径。这是自造结构，
  必须归位（改成基准的名字与层级）或登记进 tools/ci/vscode-dir-baseline.txt 作为存量。
  方向选这条做阻断，是因为它数量可控、且正是漂移的实际来源。
- FAIL「自造名字」：本仓 src/minimal 下声明的类/结构体名，以及命令 id，必须在基准符号清单
  （tools/ci/vscode-symbols-1.148.0.txt）里找到同名物；找不到就得在
  tools/ci/vscode-symbol-baseline.txt 登记。命令 id 另有一条口径：首段可以是登记过的产品
  自有命名空间（`cmd-namespace`，例如 data / plot / script），此时只校验形状。
- WARN「还没做的」：基准有、本仓还没有。这是迁移进度，不是错误，按目录聚合计数不阻断，
  免得上千条缺失把真问题淹掉。函数名同样走 WARN：C++ 的 getter 与 VSCode 的 TS 函数不可比，
  按名字逐条阻断会把 `path()` 这类实现细节变成噪声；需要收紧时用 --strict-functions。

比对范围：本仓 src/minimal 下每个顶层目录，只要基准有同名 `src/vs/<name>`，就整棵比对
（当前 base / code / editor / platform / workbench）。基准里 sessions、server、根级 d.ts
本仓无对位概念，不比对；本仓自造而基准没有的顶层目录单独 FAIL，不能默默不比对。

基准来源是仓库内置清单 tools/ci/vscode-tree-1.148.0.txt（src/vs 全量路径，14138 条）
与 tools/ci/vscode-symbols-1.148.0.txt（名字与命令 id，不含 VSCode 源码），所以 CI 无需
clone VSCode 即可比对；清单与基线的维护规则见 docs/develop/push-gate.md 与
docs/design/vscode-alignment.md §8。

退出码：0 = 无新增漂移；1 = 有 FAIL；2 = 环境/清单问题。
"""

from __future__ import annotations

import argparse
import re
import sys
from collections import Counter
from pathlib import Path

from check_runtime import add_common_args, context

STAGES = ("develop", "push", "ci")

ROOT = Path(__file__).resolve().parents[2]
TREE_FILE = "tools/ci/vscode-tree-1.148.0.txt"
BASELINE_FILE = "tools/ci/vscode-dir-baseline.txt"
SYMBOLS_FILE = "tools/ci/vscode-symbols-1.148.0.txt"
SYMBOL_BASELINE_FILE = "tools/ci/vscode-symbol-baseline.txt"
ALIGNMENT_DOC = "docs/design/vscode-alignment.md"

MINIMAL_ROOT = "src/minimal"
VSCODE_ROOT = "src/vs"

SOURCE_SUFFIXES = {".h", ".hpp", ".cpp", ".cc", ".cxx", ".inl"}
IGNORED_NAMES = {"CMakeLists.txt", "AGENTS.md", "README.md"}
REPORT_TOP_DIRS = 10
REPORT_TOP_SYMBOLS = 8

# C++ 侧名字提取：与本仓写法对齐（类/结构体声明、自由函数/成员函数、命令 id 字面量）
RE_CXX_TYPE = re.compile(r"^\s*(?:class|struct)\s+([A-Za-z_]\w*)\s*(?:final\b|:|\{)")
RE_CXX_FUNC = re.compile(
    r"^\s*(?:(?:static|virtual|inline|constexpr|explicit|friend)\s+)*"
    r"[A-Za-z_:<>,*&\s]*?[A-Za-z_]\w*(?:<[^;{}]*>)?\s*&\s*([A-Za-z_]\w*)\s*\("
)
RE_STR_LIT = re.compile(r'"([^"\\\n]{3,120})"')
RE_CMD_SHAPE = re.compile(r"^[a-z][A-Za-z0-9-]*(?:\.[A-Za-z0-9-]+)+$")
RE_CMD_NAMESPACE = re.compile(r"^[a-z][A-Za-z0-9-]*$")
RE_COMMAND_CONTEXT = re.compile(
    r"executeCommand|registerCommand|CommandId|commandId|COMMAND_ID|command:|menuId|MenuId|registerAction",
    re.IGNORECASE,
)
# 注册/执行调用点：允许 QStringLiteral( 包裹、允许换行，只取命令位置上的第一个字面量。
RE_CMD_CALL = re.compile(
    r'(?:register|execute)\w*(?:Command|Action|MenuId)\w*\(\s*(?:QStringLiteral\(\s*)?"([^"\\\n]{3,120})"'
)
CXX_KEYWORDS = {
    "if",
    "for",
    "while",
    "switch",
    "return",
    "catch",
    "sizeof",
    "decltype",
    "alignof",
    "static_assert",
    "defined",
    "new",
    "delete",
    "throw",
    "case",
}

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
        print(f"ERROR: 缺少基准清单 {TREE_FILE}，生成命令见 {ALIGNMENT_DOC} §8", file=sys.stderr)
        raise SystemExit(2)
    return read_lines(path)


def load_baseline() -> dict[str, set[str]]:
    """读存量漂移基线，按类别返回已登记项。

    类别：`dir` / `file`（路径存量）、`class` / `function`（名字存量）、`cmd`（逐条命令 id
    存量，带「待归位」含义）、`cmd-namespace`（产品自有命令命名空间，长期有效）。
    路径类以「仓库相对路径去掉源码后缀」为 key，与扫描侧同一口径。
    """
    path = ROOT / BASELINE_FILE
    buckets: dict[str, set[str]] = {
        "dir": set(),
        "file": set(),
        "class": set(),
        "function": set(),
        "cmd": set(),
        "cmd-namespace": set(),
    }
    specs = (
        (BASELINE_FILE, {"dir", "file"}),
        (SYMBOL_BASELINE_FILE, {"class", "function", "cmd", "cmd-namespace"}),
    )
    for name, allowed in specs:
        path = ROOT / name
        if not path.is_file():
            continue
        for line in read_lines(path):
            kind, _, value = line.partition(" ")
            value = value.strip().rstrip("/")
            if not value:
                continue
            if kind not in allowed:
                print(
                    f"ERROR: {name} 的行类别须为 {'/'.join(sorted(allowed))}：{line}",
                    file=sys.stderr,
                )
                raise SystemExit(2)
            buckets[kind].add(value)
    return buckets


def load_symbols() -> tuple[set[str], set[str], Counter]:
    """读内置符号清单，返回（符号名集合，命令 id 集合，按 kind 的名字计数）。"""
    path = ROOT / SYMBOLS_FILE
    if not path.is_file():
        print(f"ERROR: 缺少基准符号清单 {SYMBOLS_FILE}，生成命令见 {ALIGNMENT_DOC} §8", file=sys.stderr)
        raise SystemExit(2)
    names: set[str] = set()
    commands: set[str] = set()
    kinds: Counter = Counter()
    for line in read_lines(path):
        parts = line.split("\t")
        if len(parts) == 3 and parts[0] == "symbol":
            kinds[parts[1]] += 1
            names.add(parts[2])
        elif len(parts) == 2 and parts[0] == "cmd":
            commands.add(parts[1])
    if not names or not commands:
        print(f"ERROR: {SYMBOLS_FILE} 内容不完整（符号 {len(names)}、命令 {len(commands)}）", file=sys.stderr)
        raise SystemExit(2)
    return names, commands, kinds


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


def scan_symbols() -> tuple[dict[str, list[str]], list[tuple[str, str]]]:
    """扫本仓 src/minimal 的 C++ 源，返回（名字→出现文件，命令 id→出现文件）。

    键为 `class:<名字>` / `function:<名字>`，值为仓库相对路径（只记前 3 处，够报错定位）。
    """
    root = ROOT / MINIMAL_ROOT
    names: dict[str, list[str]] = {}
    commands: list[tuple[str, str]] = []

    def remember(key: str, rel: str) -> None:
        bucket = names.setdefault(key, [])
        if rel not in bucket and len(bucket) < 3:
            bucket.append(rel)

    if not root.is_dir():
        return names, commands
    for path in sorted(root.rglob("*")):
        if not path.is_file() or path.suffix.lower() not in SOURCE_SUFFIXES:
            continue
        rel = path.relative_to(ROOT).as_posix()
        text = path.read_text(encoding="utf-8", errors="replace")
        for line in text.splitlines():
            match = RE_CXX_TYPE.match(line)
            if match:
                remember(f"class:{match.group(1)}", rel)
            else:
                match = RE_CXX_FUNC.match(line)
                if match and match.group(1) not in CXX_KEYWORDS:
                    remember(f"function:{match.group(1)}", rel)
            if RE_COMMAND_CONTEXT.search(line):
                for literal in RE_STR_LIT.finditer(line):
                    value = literal.group(1)
                    if RE_CMD_SHAPE.match(value):
                        commands.append((value, rel))
        # 注册点会把 id 折到下一行（registerCommand( 换行后写 id），逐行扫会漏；
        # 整文本只认「调用括号后的第一个字面量」，不会把同行后面的 provider 串当成命令。
        for match in RE_CMD_CALL.finditer(text):
            value = match.group(1)
            if RE_CMD_SHAPE.match(value):
                commands.append((value, rel))
    return names, commands


def check_symbols(
    base_names: set[str],
    base_commands: set[str],
    local_names: dict[str, list[str]],
    local_commands: list[tuple[str, str]],
    baseline: dict[str, set[str]],
    strict_functions: bool,
    list_symbols: bool,
) -> tuple[int, int]:
    """FAIL/WARN 档：名字与命令 id 对位。返回（命中基准的命令数，函数 WARN 数）。"""
    seen: set[str] = set()
    seen_cmd: set[str] = set()

    for key in sorted(local_names):
        kind, _, name = key.partition(":")
        where = "、".join(local_names[key])
        seen.add(key)
        if kind == "function" and not strict_functions:
            continue
        if name in base_names or name in baseline[kind]:
            continue
        if kind == "class":
            fail(
                f"{where}: 类名 {name} 在基准里不存在；应改用基准原名，或登记 `class {name}` 到 {SYMBOL_BASELINE_FILE}"
            )
        else:
            fail(
                f"{where}: 函数名 {name} 在基准里不存在；应改用基准原名，或登记 `function {name}` 到 {SYMBOL_BASELINE_FILE}"
            )

    functions: list[str] = []
    for key in sorted(local_names):
        if not key.startswith("function:"):
            continue
        name = key.split(":", 1)[1]
        if name in base_names or name in baseline["function"] or strict_functions:
            continue
        functions.append(f"{name}（{'、'.join(local_names[key])}）")

    commands_ok = 0
    for command, where in sorted(set(local_commands)):
        seen_cmd.add(command)
        if command in base_commands or command in baseline["cmd"]:
            commands_ok += 1
            continue
        namespace = command.split(".", 1)[0]
        if namespace in baseline["cmd-namespace"] and RE_CMD_NAMESPACE.match(namespace):
            commands_ok += 1
            continue
        fail(
            f"{where}: 命令 id `{command}` 不在基准命令集里；应改用基准同名命令，"
            f"或登记 `cmd {command}` / 产品自有命名空间 `cmd-namespace {namespace}`"
        )

    for name in sorted(baseline["class"]):
        if f"class:{name}" not in local_names:
            warn(f"{SYMBOL_BASELINE_FILE} 的 `class {name}` 已登记但当前扫描不再出现，请删掉该行")
    for name in sorted(baseline["function"]):
        if f"function:{name}" not in local_names:
            warn(f"{SYMBOL_BASELINE_FILE} 的 `function {name}` 已登记但当前扫描不再出现，请删掉该行")
    for command in sorted(baseline["cmd"]):
        if command not in seen_cmd:
            warn(f"{SYMBOL_BASELINE_FILE} 的 `cmd {command}` 已登记但当前扫描不再出现，请删掉该行")

    if functions:
        detail = "、".join(functions[:REPORT_TOP_SYMBOLS])
        rest = len(functions) - REPORT_TOP_SYMBOLS
        tail = f"，其余 {rest} 个" if rest > 0 else ""
        warn(
            f"{MINIMAL_ROOT}: 基准里没有的 C++ 函数名 {len(functions)} 个（不阻断，--strict-functions 可升为阻断）："
            f"{detail}{tail}"
        )
        if list_symbols:
            for item in functions:
                print(f"  EXTRA-FUNCTION {item}")
    return commands_ok, len(functions)


def main() -> int:
    global FAIL
    FAIL = 0
    parser = argparse.ArgumentParser(add_help=True)
    add_common_args(parser)
    parser.add_argument("--list-missing", action="store_true", help="列出基准有、本仓缺的全部源文件")
    parser.add_argument("--list-symbols", action="store_true", help="列出基准里没有的本仓函数名")
    parser.add_argument("--strict-functions", action="store_true", help="把函数名不匹配从 WARN 升为 FAIL")
    args = parser.parse_args()
    context(args)  # 公共环境（PS_*）；本守卫是结构比对，不使用 diff scope

    tree_paths = load_tree()
    base_names, base_commands, base_kinds = load_symbols()
    baseline = load_baseline()
    base_dirs_flat = baseline["dir"]
    base_files_flat = baseline["file"]

    print("=== 对位守卫（check-vscode-alignment）===")
    print(f"基准：VSCode 1.148.0（{TREE_FILE}，src/vs 全量 {len(tree_paths)} 条路径）")
    print(
        f"      {SYMBOLS_FILE}：名字 {len(base_names)} 条（"
        + "、".join(f"{kind} {count}" for kind, count in sorted(base_kinds.items()))
        + f"）、命令 id {len(base_commands)} 条"
    )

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

    local_names, local_commands = scan_symbols()
    commands_ok, functions_warn = check_symbols(
        base_names, base_commands, local_names, local_commands, baseline, args.strict_functions, args.list_symbols
    )

    stale = sorted((base_dirs_flat | base_files_flat) - seen)
    for tag in stale:
        warn(f"{tag}: 基线已登记但当前扫描不再产生（多半已归位），请删掉该行")

    registered = len(base_dirs_flat) + len(base_files_flat)
    symbol_registered = len(baseline["class"]) + len(baseline["function"]) + len(baseline["cmd"])
    if not args.list_missing:
        print(f"本仓已对位源文件 {local_total} 个；存量漂移登记 {registered} 条（{BASELINE_FILE}）")
        print(
            f"本仓已声明名字 {len(local_names)} 个、命令 id {len(set(local_commands))} 条；"
            f"命中基准命令 {commands_ok} 条；名字存量登记 {symbol_registered} 条（{SYMBOL_BASELINE_FILE}）"
        )
        print(f"基准缺 {missing_total} 个源文件（不阻断）；函数名缺口 {functions_warn} 个（不阻断）")

    if FAIL:
        print("=== 对位守卫未通过：出现基准里不存在的目录、源文件或名字 ===")
        print(
            f"处置：改成基准的名字与层级，或登记到 {BASELINE_FILE} / {SYMBOL_BASELINE_FILE}，并同步 {ALIGNMENT_DOC} §8.3 / §8.4"
        )
        return 1
    print("=== 对位守卫通过：无新增自造目录/文件/名字 ===")
    return 0


if __name__ == "__main__":
    sys.exit(main())
