#!/usr/bin/env python3
"""目录可见性守卫。

契约分两节，词汇都是源路径 glob（仓库根相对，例如 `src/minimal/...`），
对路径逐段匹配（`*` 一段，`**` 多段）：

  [[include]]   这个路径能 include 什么。判定三步：forbid（含 except）→ allow → 默认拒绝。
  [[token]]     这个路径的源码该登记什么。require 按包（path 里 `~` 的捕获值）合并判，
                forbid 逐文件判，匹配前先剥掉注释。

链接面不在本契约里：链接属性只存在于 target 上，判据写在 cmake/WorkbenchLinkGuard.cmake。

退出码：0 通过；1 有违规；2 声明跳过（本次无源文件改动、或缺 Python 3.11+ 的
tomllib）；3 契约写错（TOML 结构、索引内容不合法）——退回 3 是为了让门禁变红，
配置写错不该被当成跳过。
"""

from __future__ import annotations

import argparse
import fnmatch
import hashlib
import json
import re
import subprocess
import sys
from dataclasses import dataclass
from pathlib import Path
from typing import NoReturn

try:
    import tomllib
except ModuleNotFoundError:  # pragma: no cover
    print("[skip] 环境不满足: 需要 Python 3.11+（标准库 tomllib）", file=sys.stderr)
    raise SystemExit(2) from None

# push 阶段不跑：全量扫描十几秒，CI 的 lint 门禁按全量跑同一份契约。
STAGES = {"develop": "check", "ci": "all"}

ROOT = Path(__file__).resolve().parents[2]
CONTRACT = ROOT / "tools/ci/architecture-visibility.toml"


def match_glob(pattern: str, path: str) -> bool:
    """glob 路径匹配：`*` 匹配一段内任意字符，`**` 匹配零到多段，其余按字面。"""
    pat = [part for part in pattern.strip("/").split("/") if part]
    parts = [part for part in path.strip("/").split("/") if part]
    memo: dict[tuple[int, int], bool] = {}

    def walk(i: int, j: int) -> bool:
        key = (i, j)
        if key in memo:
            return memo[key]
        if i == len(pat):
            result = j == len(parts)
        elif pat[i] == "**":
            result = any(walk(i + 1, k) for k in range(j, len(parts) + 1))
        elif j >= len(parts):
            result = False
        else:
            result = fnmatch.fnmatchcase(parts[j], pat[i]) and walk(i + 1, j + 1)
        memo[key] = result
        return result

    return walk(0, 0)


def bind(pattern: str, path: str) -> str | None:
    """匹配源路径；pattern 里的 `~` 捕获这一段的值，供 allow / forbid / except 复用。

    命中返回捕获值（没有 `~` 时返回空串），不命中返回 None。
    """
    if "~" not in pattern:
        return "" if match_glob(pattern, path) else None
    pattern_parts = [part for part in pattern.strip("/").split("/") if part]
    path_parts = [part for part in path.strip("/").split("/") if part]

    def walk(i: int, j: int, captured: str | None) -> str | None:
        if i == len(pattern_parts):
            return captured if j == len(path_parts) else None
        head = pattern_parts[i]
        if head == "**":
            for k in range(j, len(path_parts) + 1):
                found = walk(i + 1, k, captured)
                if found is not None:
                    return found
            return None
        if j >= len(path_parts):
            return None
        if head == "~":
            return walk(i + 1, j + 1, path_parts[j] if captured is None else captured)
        if not fnmatch.fnmatchcase(path_parts[j], head):
            return None
        return walk(i + 1, j + 1, captured)

    return walk(0, 0, None)


def target_hits(pattern: str, path: str, captured: str) -> bool:
    """目标匹配；pattern 里的 `~` 用源路径捕获到的值展开。"""
    return match_glob(pattern.replace("~", captured), path) if "~" in pattern else match_glob(pattern, path)


SUPPORTED_SCHEMA = 9

# 契约变量引用前缀：[vars] / [vars.layers] 里定义的路径模式，在 path / allow / forbid / except
# 里写作 @名字。展开只做字符串替换，展开后与手写 glob 完全等价，判定逻辑不受影响。
VAR_PREFIX = "@"

ISSUE_RE = re.compile(r"IL[0-9A-Za-z]+")
INCLUDE_RE = re.compile(r'^\s*#\s*include\s*([<"])([^">]+)[">]')


@dataclass(frozen=True)
class Guard:
    """扫描范围等与仓库结构有关的东西，全部来自 TOML 的 [guard]，脚本里不写死。"""

    source_root: str
    source_suffixes: frozenset[str]
    header_suffixes: frozenset[str]
    # 尖括号 include（#include <x.h>）只在这些目录里解析。空集合表示一律按系统头处理，
    # 不做项目内兜底——否则 vendored 代码里的 <assert.h> 会被认成我们自己的同名头。
    angle_roots: frozenset[str] = frozenset()


# 尖括号 include 的可解析索引，build_index() 按 [guard].angle_roots 生成。
ANGLE_INDEX: dict[str, list[Path]] = {}


# load() 之后由 main() 赋值的当前配置。
# 运行时全局 guard（load_contract 里赋值；mypy 面以 _GUARD 占位承载）。
_GUARD: Guard | None = None


def guard() -> Guard:
    """当前契约 guard（load_contract 之后调用；未加载即契约错误）。"""
    if _GUARD is None:
        die("guard 未加载（load_contract 未调用）")
    assert _GUARD is not None
    return _GUARD


def die(message: str) -> NoReturn:
    print(f"契约错误: {message}", file=sys.stderr)
    raise SystemExit(3)


@dataclass(frozen=True)
class Rule:
    """一条按「源路径」组织的规则：这个路径能引什么、不能引什么、例外是什么。"""

    paths: tuple[str, ...]
    allows: tuple[str, ...]
    forbids: tuple[str, ...]
    excepts: tuple[str, ...]
    note: str
    issue: str = ""


@dataclass(frozen=True)
class TokenRule:
    """一条登记面规则：这个路径的源码该出现什么 token、不许出现什么。"""

    paths: tuple[str, ...]
    requires: tuple[str, ...]
    forbids: tuple[str, ...]
    excepts: tuple[str, ...]
    note: str


@dataclass(frozen=True)
class Contract:
    guard: Guard
    rules: tuple[Rule, ...]
    debt_budget: int | None
    tokens: tuple[TokenRule, ...] = ()
    vars: tuple[tuple[str, tuple[str, ...]], ...] = ()
    vars_used: frozenset[str] = frozenset()


def rel(path: Path, root: Path) -> str:
    return path.resolve().relative_to(root.resolve()).as_posix()


def as_patterns(value: object, where: str, allow_empty: bool = False) -> tuple[str, ...]:
    """from / to / except 都接受字符串或字符串数组。"""
    items: list[str]
    if isinstance(value, str):
        items = [value]
    elif isinstance(value, list) and all(isinstance(item, str) and item for item in value):
        items = value
    else:
        die(f"{where} 必须是非空 glob 字符串，或 glob 字符串数组")
    if not items and not allow_empty:
        die(f"{where} 不能为空")
    return tuple(items)


def collect_vars(raw: dict) -> dict[str, tuple[str, ...]]:
    """[vars] 与 [vars.layers] 里的路径变量；值只能是字面 glob，不许再引用变量（不做嵌套）。"""
    table: dict[str, tuple[str, ...]] = {}
    section = raw.get("vars", {})
    if not isinstance(section, dict):
        die("[vars] 必须是表")
    entries: list[tuple[str, object, str]] = []
    for name, value in section.items():
        if name != "layers":
            entries.append((name, value, f"[vars].{name}"))
            continue
        if not isinstance(value, dict):
            die("[vars.layers] 必须是表")
        entries.extend((f"layers.{key}", item, f"[vars.layers].{key}") for key, item in value.items())
    for name, value, where in entries:
        if name in table:
            die(f"变量名重复：@{name}")
        patterns = as_patterns(value, where)
        for pattern in patterns:
            if pattern.startswith(VAR_PREFIX):
                die(f"{where} 的值里不能再引用变量（不做嵌套）：{pattern}")
        table[name] = patterns
    return table


def expand_refs(value: object, table: dict[str, tuple[str, ...]], used: set[str], where: str) -> list[str]:
    """把 @名字 替换成它定义的 glob；其余按字面保留。"""
    items = value if isinstance(value, list) else [value]
    out: list[str] = []
    for item in items:
        if not isinstance(item, str) or not item:
            die(f"{where} 必须是非空 glob 字符串，或 glob 字符串数组")
        if not item.startswith(VAR_PREFIX):
            out.append(item)
            continue
        name = item[len(VAR_PREFIX) :]
        if name not in table:
            die(f"{where} 引用了未定义的变量 {item}（变量写在 [vars] 或 [vars.layers] 里）")
        used.add(name)
        out.extend(table[name])
    return out


def patterns_of(
    value: object,
    where: str,
    table: dict[str, tuple[str, ...]],
    used: set[str],
    allow_empty: bool = False,
) -> tuple[str, ...]:
    items = expand_refs(value, table, used, where) if value is not None else []
    if not items and not allow_empty:
        die(f"{where} 不能为空")
    return tuple(items)


def read_toml(path: Path) -> dict:
    if not path.is_file():
        die(f"契约文件不存在：{path}")
    try:
        return tomllib.loads(path.read_text(encoding="utf-8"))
    except tomllib.TOMLDecodeError as exc:
        die(f"TOML 解析失败（{path.name}）：{exc}")


def parse_rules(
    raw: dict,
    label: str,
    table: dict[str, tuple[str, ...]],
    used: set[str],
    exceptions_only: bool = False,
) -> list[Rule]:
    if "vars" in raw and exceptions_only:
        die(f"{label} 里不许定义 [vars]：变量只在主契约定义")
    entries = raw.get("include", [])
    if not isinstance(entries, list):
        die(f"{label} 的 [[include]] 必须是数组表")
    rules: list[Rule] = []
    for index, entry in enumerate(entries):
        where = f"{label} [[include]][{index}]"
        if not isinstance(entry, dict):
            die(f"{where} 必须是表")
        excepts = patterns_of(entry.get("except"), f"{where}.except", table, used, allow_empty=True)
        allows = patterns_of(entry.get("allow"), f"{where}.allow", table, used, allow_empty=True)
        forbids = patterns_of(entry.get("forbid"), f"{where}.forbid", table, used, allow_empty=True)
        if exceptions_only and "note" in entry:
            die(f"{where} 例外文件里用 reason，不用 note")
        if not exceptions_only and "reason" in entry:
            die(f"{where} 主契约里用 note，不用 reason（reason 只给例外文件）")
        note = str(entry.get("reason" if exceptions_only else "note", ""))
        if exceptions_only:
            if not excepts:
                die(f"{where} 在例外文件里只能写 except")
            if allows or forbids:
                die(f"{where} 在例外文件里不许写 allow / forbid，结构性规则留在主文件")
            if not note:
                die(f"{where} 写了 except 却没有 reason：例外必须说明为什么，且写清来源")
        paths = patterns_of(entry.get("path"), f"{where}.path", table, used)
        for pattern in paths:
            if pattern.count("~") > 1:
                die(f"{where}.path 里只能有一个 `~`（多个 `~` 的绑定规则不好读，拆成两条）")
        issue = ISSUE_RE.search(note)
        rules.append(
            Rule(
                paths=paths,
                allows=allows,
                forbids=forbids,
                excepts=excepts,
                note=note,
                issue=issue.group(0) if issue else "",
            )
        )
    return rules


def parse_tokens(
    raw: dict,
    label: str,
    table: dict[str, tuple[str, ...]],
    used: set[str],
) -> list[TokenRule]:
    entries = raw.get("token", [])
    if not isinstance(entries, list):
        die(f"{label} 的 [[token]] 必须是数组表")
    rules: list[TokenRule] = []
    for index, entry in enumerate(entries):
        where = f"{label} [[token]][{index}]"
        if not isinstance(entry, dict):
            die(f"{where} 必须是表")
        paths = patterns_of(entry.get("path"), f"{where}.path", table, used)
        for pattern in paths:
            if pattern.count("~") > 1:
                die(f"{where}.path 里只能有一个 `~`（多个 `~` 绑不出包名，拆成两条）")
        requires = as_patterns(entry.get("require"), f"{where}.require", allow_empty=True)
        forbids = as_patterns(entry.get("forbid"), f"{where}.forbid", allow_empty=True)
        if not requires and not forbids:
            die(f"{where} 至少写 require 或 forbid，否则这条规则没有判据")
        excepts = patterns_of(entry.get("except"), f"{where}.except", table, used, allow_empty=True)
        note = str(entry.get("note", ""))
        if not note:
            die(f"{where} 缺 note：登记面规则要写清用途")
        rules.append(TokenRule(paths=paths, requires=requires, forbids=forbids, excepts=excepts, note=note))
    return rules


def strip_comments(text: str) -> str:
    """剥掉 `//` 与 `/* */` 注释，字符串字面量原样保留（避免 URL 里的 // 被吞）。"""
    out: list[str] = []
    index, size = 0, len(text)
    while index < size:
        char = text[index]
        if char in "\"'":
            cursor = index + 1
            while cursor < size and text[cursor] != char:
                cursor += 2 if text[cursor] == "\\" else 1
            out.append(text[index : cursor + 1])
            index = cursor + 1
        elif text.startswith("//", index):
            while index < size and text[index] != "\n":
                index += 1
        elif text.startswith("/*", index):
            end = text.find("*/", index + 2)
            index = size if end < 0 else end + 2
            out.append(" ")
        else:
            out.append(char)
            index += 1
    return "".join(out)


def check_tokens(contract: Contract, sources: list[Path], root: Path) -> tuple[int, list[str]]:
    """按包判 require、逐文件判 forbid。返回（包数，违规清单）。"""
    fails: list[str] = []
    groups = 0
    for rule in contract.tokens:
        buckets: dict[str, list[Path]] = {}
        for path in sources:
            src = rel(path, root)
            if any(match_glob(pattern, src) for pattern in rule.excepts):
                continue
            for pattern in rule.paths:
                captured = bind(pattern, src)
                if captured is None:
                    continue
                buckets.setdefault(captured, []).append(path)
                break
        for captured, files in sorted(buckets.items()):
            groups += 1
            texts = {path: strip_comments(path.read_text(encoding="utf-8", errors="replace")) for path in files}
            for path, text in texts.items():
                for token in rule.forbids:
                    if token in text:
                        fails.append(f"{rel(path, root)}: 登记面不许出现 {token}（{rule.note}）")
            joined = "".join(texts.values())
            for token in rule.requires:
                if token not in joined:
                    fails.append(f"{captured or rule.paths[0]}: 整包缺少登记 token {token}（{rule.note}）")
    return groups, fails


def load(path: Path, root: Path) -> Contract:
    raw = read_toml(path)
    if raw.get("schema") != SUPPORTED_SCHEMA:
        die(
            f"契约 schema={raw.get('schema')!r}，检查器支持 {SUPPORTED_SCHEMA}；"
            "改过契约格式时两边要一起改，别让旧脚本读新契约"
        )
    table = collect_vars(raw)
    used: set[str] = set()
    rules = parse_rules(raw, "主契约", table, used)
    if not rules:
        die("[[include]] 段必填：每条写一个源路径以及它的 allow / forbid / except")
    tokens = parse_tokens(raw, "主契约", table, used)

    # 例外单独成册：主文件只留结构性规则，债与技术例外放例外文件。
    extra = raw.get("exceptions")
    if extra is not None:
        if not isinstance(extra, str) or not extra:
            die("exceptions 必须是例外文件名（相对契约文件所在目录）")
        extra_path = path.parent / extra
        rules.extend(parse_rules(read_toml(extra_path), extra, table, used, exceptions_only=True))

    guard_raw = raw.get("guard")
    if not isinstance(guard_raw, dict):
        die("[guard] 段必填：写清扫描根目录与源码后缀")
    source_root = guard_raw.get("source_root")
    if not isinstance(source_root, str) or not source_root.strip("/"):
        die("[guard].source_root 必填（例如 'src'）")
    suffixes = guard_raw.get("source_suffixes")
    headers = guard_raw.get("header_suffixes")
    for name, value in (("source_suffixes", suffixes), ("header_suffixes", headers)):
        if not isinstance(value, list) or not value or any(not isinstance(i, str) or not i for i in value):
            die(f"[guard].{name} 必须是非空字符串数组")
    assert isinstance(suffixes, list) and isinstance(headers, list)
    angle_roots = guard_raw.get("angle_roots", [])
    if not isinstance(angle_roots, list) or any(not isinstance(i, str) or not i for i in angle_roots):
        die("[guard].angle_roots 必须是字符串数组（尖括号 include 的解析范围）")
    guard = Guard(
        source_root=source_root.strip("/"),
        source_suffixes=frozenset(suffixes),
        header_suffixes=frozenset(headers),
        angle_roots=frozenset(item.strip("/") for item in angle_roots),
    )

    debt = raw.get("debt")
    budget: int | None = None
    if isinstance(debt, dict) and "budget" in debt:
        budget = debt["budget"]
        if not isinstance(budget, int) or budget < 0:
            die("[debt].budget 必须是非负整数")
    return Contract(
        guard=guard,
        rules=tuple(rules),
        debt_budget=budget,
        tokens=tuple(tokens),
        vars=tuple(table.items()),
        vars_used=frozenset(used),
    )


def build_index(root: Path) -> tuple[dict[str, list[Path]], list[Path]]:
    global ANGLE_INDEX
    index: dict[str, list[Path]] = {}
    angle: dict[str, list[Path]] = {}
    sources: list[Path] = []
    roots = tuple(f"{item}/" for item in guard().angle_roots)
    for path in list_files(root):
        if path.suffix not in guard().source_suffixes:
            continue
        if path.suffix in guard().header_suffixes:
            index.setdefault(path.name, []).append(path)
            if roots and rel(path, root).startswith(roots):
                angle.setdefault(path.name, []).append(path)
        sources.append(path)
    ANGLE_INDEX = angle
    return index, sources


def explain(target: str, contract: Contract, root: Path) -> int:
    """打印一个文件命中的规则链，以及它每条 include 的判定结果。"""
    source = (root / target).resolve()
    if not source.is_file():
        die(f"--explain 指向的文件不存在：{target}")
    src_text = rel(source, root)
    index, _ = build_index(root)

    print(f"=== 解释 {src_text} ===")
    if contract.vars:
        print("变量表（规则里的 @名字 已按此展开）：")
        for name, patterns in contract.vars:
            print(f"  @{name} = {', '.join(patterns)}")
    hit = [rule for rule in contract.rules if any(bind(item, src_text) is not None for item in rule.paths)]
    print(f"命中规则 {len(hit)} 条（按 except → forbid → allow → 默认拒绝合并判定）：")
    for rule in hit:
        parts = [f"path={item}" for item in rule.paths]
        if rule.allows:
            parts.append(f"allow={list(rule.allows)}")
        if rule.forbids:
            parts.append(f"forbid={list(rule.forbids)}")
        if rule.excepts:
            parts.append(f"except={list(rule.excepts)}")
        note = f"  # {rule.note}" if rule.note else ""
        print(f"  - {' '.join(parts)}{note}")

    checked = 0
    for no, line in enumerate(source.read_text(encoding="utf-8", errors="replace").splitlines(), 1):
        match = INCLUDE_RE.search(line)
        if not match:
            continue
        checked += 1
        dst, state = resolve(match.group(2), source, index, contract, root, angle=match.group(1) == "<")
        if state != "resolved":
            print(f"  {src_text}:{no}  {match.group(2)} → {state}")
            continue
        if dst is None:
            continue
        ok, why, _ = decide(src_text, rel(dst, root), contract)
        verdict = "放行" if ok else "拒绝"
        print(f"  {src_text}:{no}  {match.group(2)} → {rel(dst, root)}：{verdict}{('，' + why) if why else ''}")
    print(f"=== 共 {checked} 条 include ===")
    return 0


def unused_report(contract: Contract, root: Path) -> int:
    """列出从未被任何 include 命中的条目：没用的放行该删，没命中的例外说明债已清。"""
    index, sources = build_index(root)
    used: set[tuple[int, int, str]] = set()
    cases: dict[tuple[int, str], set[tuple[str, str]]] = {}
    for source in sources:
        src_text = rel(source, root)
        caps_by_rule = [
            [cap for cap in (bind(item, src_text) for item in rule.paths) if cap is not None] for rule in contract.rules
        ]
        for line in source.read_text(encoding="utf-8", errors="replace").splitlines():
            match = INCLUDE_RE.search(line)
            if not match:
                continue
            target, state = resolve(match.group(2), source, index, contract, root, angle=match.group(1) == "<")
            if state != "resolved":
                continue
            if target is None:
                continue
            dst_text = rel(target, root)
            for ri, rule in enumerate(contract.rules):
                caps = caps_by_rule[ri]
                if not caps:
                    continue
                for field, patterns in ((0, rule.allows), (1, rule.forbids), (2, rule.excepts)):
                    for pattern in patterns:
                        if any(target_hits(pattern, dst_text, cap) for cap in caps):
                            used.add((ri, field, pattern))
                            if field == 2:
                                cases.setdefault((ri, pattern), set()).add((src_text, dst_text))

    buckets: dict[int, list[str]] = {0: [], 1: [], 2: []}
    for ri, rule in enumerate(contract.rules):
        for field, patterns in ((0, rule.allows), (1, rule.forbids), (2, rule.excepts)):
            for pattern in patterns:
                if (ri, field, pattern) in used:
                    continue
                note = f"  # {rule.note}" if rule.note else ""
                buckets[field].append(f"path={rule.paths[0]} → {pattern}{note}")

    total = sum(1 + len(r.allows) + len(r.forbids) + len(r.excepts) for r in contract.rules)
    unused_vars = sorted(name for name, _ in contract.vars if name not in contract.vars_used)
    print(
        f"=== 未被命中的条目：allow {len(buckets[0])} / forbid {len(buckets[1])} / except {len(buckets[2])}"
        f"，变量 {len(unused_vars)}，共 {total} 条 ==="
    )
    if unused_vars:
        print("-- 变量定义了却没有规则引用，可以删")
        for name in unused_vars:
            print(f"  @{name}")
    for title, field in (("allow 没被用到，放行面可以删", 0), ("except 没被命中，债已清可以删", 2)):
        if buckets[field]:
            print(f"-- {title}")
            for item in buckets[field]:
                print(f"  {item}")
    if buckets[1]:
        print("-- forbid 没被命中是正常状态（命中就等于违规），逐条确认该方向确实不会再出现再删")
        for item in buckets[1]:
            print(f"  {item}")

    redundant: list[str] = []
    for (ri, pattern), where in sorted(cases.items()):
        rule = contract.rules[ri]
        if all(decide(src, dst, contract, frozenset({(ri, pattern)}))[0] for src, dst in where):
            redundant.append(f"path={rule.paths[0]} → {pattern}  # 命中 {len(where)} 处，删掉仍放行")
    if redundant:
        print("-- except 命中了但删掉仍通过：被别的规则兜住了，属于虚占债务，可以删")
        for item in redundant:
            print(f"  {item}")
        alive = sum(1 for rule in contract.rules if rule.issue) - len({item.split(" → ")[0] for item in redundant})
        print(f"   删掉后可把 [debt].budget 下调到 {alive} 条左右")
    return 0


def decide(
    src_text: str, dst_text: str, contract: Contract, skip: frozenset[tuple[int, str]] = frozenset()
) -> tuple[bool, str, tuple[int, str] | None]:
    """except（最高）→ forbid → allow → 默认拒绝；命中多条规则时按同一顺序合并判定。

    skip 里的 (规则序号, except 模式) 视为不存在，用来试算「删掉这条例外还通不通」。
    used 回报是哪条 except 放行的，None 表示不是靠例外放行。
    """
    hit: list[tuple[int, Rule, str]] = []
    for ri, rule in enumerate(contract.rules):
        for pattern in rule.paths:
            captured = bind(pattern, src_text)
            if captured is not None:
                hit.append((ri, rule, captured))
                break
    for ri, rule, captured in hit:
        for item in rule.excepts:
            if (ri, item) in skip:
                continue
            if target_hits(item, dst_text, captured):
                note = f"（{rule.note}）" if rule.note else ""
                return True, f"except 放行{note}", (ri, item)
    for _, rule, captured in hit:
        for item in rule.forbids:
            if target_hits(item, dst_text, captured):
                note = f"（{rule.note}）" if rule.note else ""
                return False, f"forbid 命中{note}：{rule.paths[0]} → {item}", None
    for _, rule, captured in hit:
        if any(target_hits(item, dst_text, captured) for item in rule.allows):
            return True, "", None
    return False, "默认拒绝：没有 allow 规则覆盖这条引用", None


def list_files(root: Path) -> list[Path]:
    """用 git 索引列 src 下的文件（含未跟踪），比 rglob 快一个数量级。"""
    names: list[str] = []
    for extra in ((), ("-o", "--exclude-standard")):
        try:
            raw = subprocess.run(
                ["git", "ls-files", *extra, "-z", "--", guard().source_root],
                cwd=root,
                capture_output=True,
                text=True,
                check=True,
            ).stdout
        except (OSError, subprocess.CalledProcessError):
            return []
        names.extend(name for name in raw.split("\0") if name)
    return [root / name for name in dict.fromkeys(names)]


def changed_paths(root: Path, scope: str) -> set[Path] | None:
    """取本次改动的源文件。

    `scope` 是门禁传下来的 diff 参数串（如 `<base>...HEAD`、`--cached`），给了就按它取；
    没给（configure 期、手工直跑）才退回工作区状态。工作区状态不能顶替 scope：push 门禁
    跑的时候改动已经提交，工作区是干净的，那会得出「没有改动」而误报通过。
    """
    paths: set[Path] = set()
    if scope:
        cmd = ["git", "diff", "--name-only", "--diff-filter=ACMR", *scope.split()]
        try:
            raw = subprocess.run(cmd, cwd=root, capture_output=True, text=True, check=True).stdout
        except (OSError, subprocess.CalledProcessError):
            return None
        entries = [line.strip().strip('"') for line in raw.splitlines()]
    else:
        cmd = ["git", "status", "--porcelain", "-uall"]
        try:
            raw = subprocess.run(cmd, cwd=root, capture_output=True, text=True, check=True).stdout
        except (OSError, subprocess.CalledProcessError):
            return None
        entries = []
        for line in raw.splitlines():
            text = line[3:].strip().strip('"')
            entries.append(text.split(" -> ", 1)[1] if " -> " in text else text)
    for text in entries:
        path = (root / text).resolve()
        if path.suffix in guard().source_suffixes and path.is_file():
            paths.add(path)
    return paths


def touched_paths(root: Path, scope: str) -> set[Path] | None:
    """本次改动的全部文件（不过滤后缀）：判断契约本体有没有被改过。"""
    if scope:
        cmd = ["git", "diff", "--name-only", "--diff-filter=ACMR", *scope.split()]
        try:
            raw = subprocess.run(cmd, cwd=root, capture_output=True, text=True, check=True).stdout
        except (OSError, subprocess.CalledProcessError):
            return None
        entries = [line.strip().strip('"') for line in raw.splitlines()]
    else:
        try:
            raw = subprocess.run(
                ["git", "status", "--porcelain", "-uall"], cwd=root, capture_output=True, text=True, check=True
            ).stdout
        except (OSError, subprocess.CalledProcessError):
            return None
        entries = []
        for line in raw.splitlines():
            text = line[3:].strip().strip('"')
            entries.append(text.split(" -> ", 1)[1] if " -> " in text else text)
    return {(root / text).resolve() for text in entries if text}


def contract_files(contract_path: Path) -> list[Path]:
    """契约本体 + 例外文件；两者任意改动都要让缓存失效。"""
    files = [contract_path]
    try:
        extra = tomllib.loads(contract_path.read_text(encoding="utf-8")).get("exceptions")
    except tomllib.TOMLDecodeError:
        return files
    if isinstance(extra, str) and extra:
        files.append(contract_path.parent / extra)
    return files


def fingerprint(root: Path, contract_path: Path) -> str:
    digest = hashlib.sha256()
    for item in contract_files(contract_path):
        if item.is_file():
            digest.update(item.name.encode())
            digest.update(item.read_bytes())
    for path in sorted((root / guard().source_root).rglob("*")):
        if not path.is_file() or path.suffix not in guard().source_suffixes:
            continue
        for line in path.read_text(encoding="utf-8", errors="replace").splitlines():
            if INCLUDE_RE.search(line):
                digest.update(f"{rel(path, root)}|{line.strip()}\n".encode())
    return digest.hexdigest()


def cache_read(path: Path) -> dict:
    try:
        return json.loads(path.read_text(encoding="utf-8"))
    except (OSError, ValueError):
        return {}


def cache_write(path: Path, digest: str, ok: bool, summary: str) -> None:
    try:
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(
            json.dumps({"fingerprint": digest, "ok": ok, "summary": summary}, ensure_ascii=False),
            encoding="utf-8",
        )
    except OSError:
        pass


def shared_segments(left: str, right: str) -> int:
    """两段路径从头开始的公共目录段数，用于给同名头挑最靠近的候选。"""
    count = 0
    for a, b in zip(left.split("/"), right.split("/"), strict=False):
        if a != b:
            break
        count += 1
    return count


def resolve(
    header: str,
    source: Path,
    index: dict[str, list[Path]],
    contract: Contract,
    root: Path,
    angle: bool = False,
) -> tuple[Path | None, str]:
    src_text = rel(source, root)
    if angle:
        # 尖括号 include 只认 [guard].angle_roots 里的头（vendored 代码自带的那份），
        # 其余按系统头处理，避免 vendored 的 <assert.h> 被认成我们自己 src 下的同名头。
        index = ANGLE_INDEX
    else:
        for candidate in (root / header, source.parent / header, root / guard().source_root / header):
            if candidate.is_file():
                return candidate, "resolved"
    if "/" in header:
        suffix = "/" + header
        hits = [path for path in index.get(Path(header).name, []) if ("/" + rel(path, root)).endswith(suffix)]
        if len(hits) == 1:
            return hits[0], "resolved"
        allowed = [hit for hit in hits if decide(src_text, rel(hit, root), contract)[0]]
        if allowed:
            return allowed[0], "resolved"
        return (hits[0], "resolved") if hits else (None, "external")
    hits = index.get(Path(header).name, [])
    if not hits:
        return None, "external"
    if len(hits) == 1:
        return hits[0], "resolved"
    # 同名头：先按「与引用方公共目录段最多」收敛，再按规则能放行的候选收敛，仍多解才算歧义。
    scored = {hit: shared_segments(src_text, rel(hit, root)) for hit in hits}
    best = max(scored.values())
    pool = [hit for hit in hits if scored[hit] == best]
    if len(pool) == 1:
        return pool[0], "resolved"
    allowed = [hit for hit in pool if decide(src_text, rel(hit, root), contract)[0]]
    if allowed:
        return allowed[0], "resolved"
    if len(pool) == 1:
        return pool[0], "resolved"
    return None, "ambiguous"


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--root", type=Path, default=ROOT)
    parser.add_argument(
        "--cache", type=Path, default=None, help="结果缓存，默认 <root>/build/architecture-visibility.cache"
    )
    parser.add_argument("--no-cache", action="store_true")
    parser.add_argument("--all", action="store_true", help="全量；默认只查本次改动文件")
    parser.add_argument("--explain", metavar="FILE", help="打印该文件命中的规则与每条 include 的判定")
    parser.add_argument("--unused", action="store_true", help="列出从未被命中的 allow / forbid / except 条目")
    # 门禁按统一参数集调用每个检查器，这里照单全收：--scope 是改动范围，其余由门禁解释。
    parser.add_argument("--scope", default="", help="git diff 参数串，如 <base>...HEAD、--cached")
    parser.add_argument("--work", type=Path, default=None, help="门禁的临时目录（此处不用）")
    parser.add_argument("--stage", default="", help="门禁阶段（此处不用）")
    parser.add_argument("--action", default="check", help="动作：check 按改动查，all 全量查")
    parser.add_argument("--include", action="append", default=[], help="门禁追加的包含规则（此处不用）")
    parser.add_argument("--ignore", action="append", default=[], help="门禁追加的忽略规则（此处不用）")
    parser.add_argument("--env", action="append", default=[], help="门禁追加的环境覆盖（此处不用）")
    args = parser.parse_args()
    root = args.root.resolve()
    if args.action == "all":
        args.all = True

    contract = load(CONTRACT, root)
    global _GUARD
    _GUARD = contract.guard
    cache_path: Path = args.cache or (root / "build" / "architecture-visibility.cache")
    digest = None
    if args.all and not args.no_cache:
        digest = fingerprint(root, CONTRACT)
        cached = cache_read(cache_path)
        if cached.get("fingerprint") == digest:
            print("=== 目录可见性：缓存命中，跳过全量扫描（--no-cache 强制重扫） ===")
            print(cached.get("summary", ""))
            return 0 if cached.get("ok") else 1

    if args.explain:
        return explain(args.explain, contract, root)
    if args.unused:
        return unused_report(contract, root)

    only: set[Path] | None = None
    if not args.all:
        # 改了契约本身却只查改动文件，等于新规则一条都没跑过：契约动了就跑全量。
        touched = touched_paths(root, args.scope)
        if touched is not None and any(path in touched for path in contract_files(CONTRACT)):
            print("=== 目录可见性：契约文件有改动，本次跑全量 ===")
            args.all = True
        else:
            only = changed_paths(root, args.scope)
            if only is None:
                print("=== 目录可见性：git 信息不可用，退回全量扫描 ===")
            elif not only:
                print("[skip] 目录可见性：本次无源文件改动")
                return 2

    index, sources = build_index(root)

    fails: list[str] = []
    checked = resolved = passed = 0
    debt_hits = 0
    debt_samples: list[str] = []
    for path in sorted(sources):
        if only is not None and path.resolve() not in only:
            continue
        src_text = rel(path, root)
        for no, line in enumerate(path.read_text(encoding="utf-8", errors="replace").splitlines(), 1):
            match = INCLUDE_RE.search(line)
            if not match:
                continue
            checked += 1
            target, state = resolve(match.group(2), path, index, contract, root, angle=match.group(1) == "<")
            if state == "external":
                continue
            if state == "ambiguous":
                fails.append(f"{src_text}:{no}: include 歧义 {match.group(2)}（多处同名头，写全路径）")
                continue
            if target is None:
                continue
            resolved += 1
            ok, why, _ = decide(src_text, rel(target, root), contract)
            if ok:
                passed += 1
                if why.startswith("except 放行") and "IL" in why:
                    debt_hits += 1
                    if len(debt_samples) < 5:
                        debt_samples.append(f"{src_text} → {match.group(2)}：{why}")
            else:
                fails.append(f"{src_text}:{no}: {why} → {match.group(2)}")

    summary = f"=== 目录可见性：扫描 {checked} 条 include，解析 {resolved} 条，allow 放行 {passed} 条 ==="
    token_groups, token_fails = check_tokens(contract, sources, root)
    fails.extend(token_fails)
    if contract.tokens:
        summary += f"，登记面 {token_groups} 个包，违规 {len(token_fails)} 处"
    debt_entries = sum(1 for rule in contract.rules if rule.issue)
    over_budget = contract.debt_budget is not None and debt_entries > contract.debt_budget
    if args.all:
        cap = "" if contract.debt_budget is None else f"（预算 {contract.debt_budget}）"
        summary += f"，债务 {debt_entries} 条例外{cap}，命中 {debt_hits} 处"
    if args.all and over_budget:
        fails.append(
            f"债务超出预算：{debt_entries} 条例外 > {contract.debt_budget} 条。"
            "债务只许减不许增，清理后把 [debt].budget 调低"
        )
    print(summary)
    for item in fails:
        print(f"FAIL: {item}")
    if args.all and over_budget:
        for sample in debt_samples:
            print(f"DEBT: {sample}")
    ok = not fails
    if digest:
        cache_write(cache_path, digest, ok, summary)
    print("=== 目录可见性通过 ===" if ok else "=== 目录可见性未通过 ===")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
