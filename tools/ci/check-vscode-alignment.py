#!/usr/bin/env python3
"""VSCode 对位守卫：一个文件两件事——生成基准索引（`--gen`）、逐文件审计（默认 `--check`）。

判据
====
用逐文件索引（`tools/ci/vscode-alignment-index-1.148.0.json`）把审计粒度压到文件：对本仓的每一个
源文件 `src/minimal/<p>.<h|cpp>`，取对位文件 `src/vs/<p>.ts`，对该文件声明的每个名字判归属，
并算出该文件对基准同名 `.ts` 的覆盖情况。名字按字符串比，不做 C++ 语义解析。

两种模式（同一份代码，靠命令行区分，与 check-3rdparty-vendoring.py 同构）
=====================================================================
- `--gen --tree <VSCode 副本> [--out <json>]`：重算基准索引（目录集 + 逐文件符号）。只在 VSCode 副本里执行，
  CI 与本地日常都不需要副本；生成命令见下。
- 默认（`--check`）：审计。preflight 的 develop/push/ci 阶段都跑这个。

    生成（1.148.0 副本内）：
      git clone --filter=blob:none --no-checkout --depth 1 --branch 1.148.0 \\
          https://github.com/microsoft/vscode.git vs
      git -C vs sparse-checkout init --cone && git -C vs sparse-checkout set src/vs
      git -C vs read-tree -mu HEAD
      python3 tools/ci/check-vscode-alignment.py --gen --tree vs

    审计：
      python3 tools/ci/check-vscode-alignment.py --stage push --scope "origin/main...HEAD"

索引内容（只导出名字与名字所在文件，不含任何 VSCode 源码行；microsoft/vscode 为 MIT）
```json
{
  "schema": 1,
  "baseline": {"commit": "661626d0…", "repo": "microsoft/vscode", "root": "src/vs", "tag": "1.148.0"},
  "counts": {"by_kind": {"class": 10534, "…": 0}, "commands": 4911, "dirs": 1733, "files": 8227, "symbols": 57229},
  "note": "生成物，禁止手工编辑……",
  "dirs": ["src/vs/base", "src/vs/base/browser", "…"],

  "files": {
    "src/vs/workbench/browser/parts/editor/editorPart.ts": {
      "commands": ["workbench.action.…"],
      "symbols": {"class": ["EditorPart"], "enum": ["GroupMergeReason"], "function": […],
                  "interface": […], "namespace": […], "type": […], "const": […]}
    }
  }
}
```
收录口径：模块级 `class/interface/function/enum/namespace/type/const` 声明，export 与非 export 都收；
命令 id 取注册点、`id:` 字段、`command:` 菜单引用、`*_ID` 常量、对象字面量点分 id 与
Commands/Actions 文件名里的点分字面量；排除 `test/`、`*.test.ts`、`*.d.ts`。「名字 → 所在文件」
的反向索引不落盘，审计时现推，避免同一份数据存两遍。

判据
====
结构（索引里的基准目录集 `dirs`）
- FAIL「多出来的」：本仓有、基准同层没有的目录/源文件 = 自造结构。归位或登记台账。
- WARN「还没做的」：基准有、本仓缺，按目录聚合计数，不阻断（迁移进度）。

名字归属（本守卫的主体）
对每个源文件声明的 `class/struct`、`enum`、函数名，在对位 .ts 里判三分类：
- `home`      名字就在对位文件里 —— 通过。
- `elsewhere` 名字在基准里，但住在另一个 .ts —— WARN 并指出基准住在哪：
              · `home` 文件本仓已建 → 「可归位」，是待办清单里的优选；
              · `home` 文件本仓还没建 → 「桥接」，C++ 头文件必须自给自足，就近声明属桥接债，
                home 一建自动变成「可归位」。
              两块都只报线索、不阻断：名字是纯字符串，C++ 又允许同名类型分住不同命名空间
              （基准 `Range` 在 `core/range.ts` 与 `languages.ts` 都有），做成 FAIL 只能靠台账吞噪声。
              `--strict` 把它们升为 FAIL，用于专项归位。
- `absent`    全库都没有这个名字。
    · 公共面（头文件顶格声明）的 class / enum → **FAIL**：自造名词，改名或登记台账。
    · 只活在 .cpp 里或缩进在类内的类型 → WARN：内建工具类型，属实现细节。
    · function → WARN：C++ 的 getter 与 TS 函数不可比，`--strict` 可升 FAIL。
- 不参与对位：`namespace`。C++ 的命名空间是本仓 include 路径的镜像（`nextpilot::plotscope::workbench`），
  与基准文件里 `namespace Foo {}` 的声明不是同一概念；索引里照收（供人工查），但不进判据。

命令 id
- 注册/执行点上的点分 id：在对位 .ts 里 → 通过；在基准别处 → WARN（同 elsewhere 的桥接含义）；
  全库都没有 → **FAIL**（除非首段登记在台账第二段的 `command` 里，此时只校验形状）。

覆盖（只报数，不阻断）
对每个有对位 .ts 的源文件，算基准该 .ts 里的 `class/interface/enum/type` 有多少在本仓文件里出现过，
汇总成总体覆盖率；`--list-files` 出逐文件比例、`--list-gaps` 出逐文件缺哪些名字。
这组数是迁移进度，不是错误——但它是「这个文件还差什么」第一次可被机器回答。

台账 `tools/ci/vscode-alignment-baseline.toml`（TOML，标准库 tomllib 读，无第三方依赖）一个文件两段，
规则相反、不许混写：

第一段 豁免（债务）：登记「已核定、暂时挪不动的存量」，只能缩小不能随手加大

    dir       = ["<仓库相对目录>", …]        自造目录存量
    file      = ["<仓库相对路径去后缀>", …]  自造源文件存量
    class     = ["<类名>", …]               公共面（头文件顶格）类名，基准全库不存在
    enum      = ["<枚举名>", …]             同上，枚举
    function  = ["<函数名>", …]             兜底用；函数默认只 WARN，一般不必登记
    elsewhere = ["<名字>", …]               基准有此名但家在别的文件（可选）

第二段 声明（不是债务）：产品自带、VSCode 永远不会有，长期有效、不适用「只能缩小」

    command   = ["<首段>", …]               产品自有的命令段（`plot.`、`ribbon.` 的首段），
                                            不是 C++/TS 的 namespace 声明

不再命中的条目会报「已登记但当前扫描不再出现」WARN，归位后立刻删条目。
键名、`schema`、`kind` 取值、重复条目、绝对路径或含 `..` 的路径都会被校验，写错直接退 2 并指名位置。
审计模式的附加开关：`--list-files`（逐文件覆盖率）、`--list-gaps`（逐文件缺哪些名字）、
`--list-elsewhere`（全部错位明细）、`--strict`（把错位与函数名升为 FAIL）。

退出码：0 = 无新增漂移；1 = 有 FAIL；2 = 环境问题（缺索引/解释器太老，门禁记为跳过）；
3 = 台账或索引内容不合法（门禁必须红）。
"""

from __future__ import annotations

import argparse
import json
import re
import sys
from collections import Counter
from dataclasses import dataclass, field
from pathlib import Path
from typing import NoReturn

from check_runtime import add_common_args, context

try:  # 3.11 起是标准库；更早的解释器没有，退化成本守卫的明确报错，而不是 ImportError 栈
    import tomllib
except ModuleNotFoundError:  # pragma: no cover - 只在 Python < 3.11 上走到
    tomllib = None  # type: ignore[assignment]

STAGES = ("develop", "push", "ci")

ROOT = Path(__file__).resolve().parents[2]
INDEX_FILE = "tools/ci/vscode-alignment-index-1.148.0.json"
LEDGER_FILE = "tools/ci/vscode-alignment-baseline.toml"
LEDGER_SCHEMA = 1
LEDGER_KEYS = ("dir", "file", "class", "enum", "function", "elsewhere", "command")
ALIGNMENT_DOC = "docs/design/vscode-alignment.md"

MINIMAL_ROOT = "src/minimal"
VSCODE_ROOT = "src/vs"

SOURCE_SUFFIXES = {".h", ".hpp", ".cpp", ".cc", ".cxx", ".inl"}
IGNORED_NAMES = {"CMakeLists.txt", "AGENTS.md", "README.md"}
# 覆盖率只算「类型类」符号：函数在 C++ 侧是成员方法与 getter，与 TS 自由函数不可比。
COVER_KINDS = ("class", "interface", "enum", "type")
REPORT_TOP_DIRS = 10

# 类/结构体声明兼容同行 template 头（`template <typename T> class IPager`）：
# 基准泛型容器/接口在本仓落模板类，行首是 template 而非 class，旧正则整类漏判，
# 把已完成 1:1 翻译的文件（如 base/common/paging）误报成 0 命中。与 RE_CXX_USING 同款写法。
RE_CXX_TYPE = re.compile(r"^\s*(?:template\s*<.*?>\s*)?(?:class|struct)\s+([A-Za-z_]\w*)\s*(?:final\b|:|\{|$)")
RE_CXX_ENUM = re.compile(
    r"^\s*(?:template\s*<.*?>\s*)?(?:enum\s+class|enum\s+struct|enum)\s+([A-Za-z_]\w*)\s*(?:final\b|:|\{|$)"
)
# using 别名对位基准 `type X = ...`；兼容同行 template 头（`template <typename T> using X = ...`）。
# 锚定行首语句形态，注释里的「using X =」字样不命中。
RE_CXX_USING = re.compile(r"^\s*(?:template\s*<.*?>\s*)?using\s+([A-Za-z_]\w*)\s*=")
RE_CXX_FUNC = re.compile(
    r"^\s*(?:(?:static|virtual|inline|constexpr|explicit|friend)\s+)*"
    r"[A-Za-z_:<>,*&\s]*?[A-Za-z_]\w*(?:<[^;{}]*>)?\s*&\s*([A-Za-z_]\w*)\s*\("
)
RE_STR_LIT = re.compile(r'"([^"\\\n]{3,120})"')
RE_CMD_SHAPE = re.compile(r"^[a-z][A-Za-z0-9-]*(?:\.[A-Za-z0-9-]+)+$")
RE_CMD_NAMESPACE = re.compile(r"^[a-z][A-Za-z0-9-]*$")
RE_CXX_NAME = re.compile(r"^[A-Za-z_]\w*$")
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
STRICT = False


def fail(message: str) -> None:
    global FAIL
    print(f"FAIL: {message}")
    FAIL = 1


def warn(message: str) -> None:
    print(f"WARN: {message}")


def strict_fail(message: str) -> None:
    """WARN 档在 --strict 下升为 FAIL，升格后在日志里标明来源。"""
    if STRICT:
        fail(f"[strict] {message}")
    else:
        warn(message)


# --------------------------------------------------------------------------------------
# 基准：路径清单 + 逐文件符号索引
# --------------------------------------------------------------------------------------


@dataclass
class Index:
    """逐文件符号索引的内存视图；「名字 → 所在文件」不落盘，读的时候现推。"""

    symbols: dict[str, dict[str, set[str]]] = field(default_factory=dict)  # .ts → {kind: names}
    commands: dict[str, set[str]] = field(default_factory=dict)  # .ts → 命令 id
    all_files: set[str] = field(default_factory=set)  # 全部基准 .ts（含零声明文件）
    dirs: set[str] = field(default_factory=set)  # 基准全部目录（结构档判「同层有没有」用）
    name_homes: dict[str, set[str]] = field(default_factory=dict)  # 名字 → 所在 .ts（可多处）
    command_homes: dict[str, set[str]] = field(default_factory=dict)  # 命令 id → 所在 .ts
    kinds: Counter = field(default_factory=Counter)

    def names_of(self, base_path: str) -> set[str]:
        """某基准 .ts 声明的全部名字（不分 kind）。"""
        return set().union(*self.symbols.get(base_path, {}).values()) if base_path in self.symbols else set()

    def typed_names_of(self, base_path: str, kinds: tuple[str, ...]) -> set[str]:
        """某基准 .ts 声明的指定 kind 的名字。"""
        by_kind = self.symbols.get(base_path, {})
        return set().union(*(by_kind.get(kind, set()) for kind in kinds)) if by_kind else set()


def load_index() -> Index:
    """读逐文件索引 JSON，并推出「名字 → 所在文件」的反向表。"""
    path = ROOT / INDEX_FILE
    if not path.is_file():
        print(f"ERROR: 缺少基准逐文件索引 {INDEX_FILE}，生成命令见 {ALIGNMENT_DOC}", file=sys.stderr)
        raise SystemExit(2)
    try:
        payload = json.loads(path.read_text(encoding="utf-8"))
    except json.JSONDecodeError as exc:
        print(f"ERROR: {INDEX_FILE} 不是合法 JSON：{exc}", file=sys.stderr)
        raise SystemExit(3) from None

    index = Index()
    for rel, body in payload.get("files", {}).items():
        index.all_files.add(rel)
        by_kind = {kind: set(names) for kind, names in body.get("symbols", {}).items()}
        if by_kind:
            index.symbols[rel] = by_kind
        commands = set(body.get("commands", []))
        if commands:
            index.commands[rel] = commands
        for kind, names in by_kind.items():
            index.kinds[kind] += len(names)
            for name in names:
                index.name_homes.setdefault(name, set()).add(rel)
        for command in commands:
            index.command_homes.setdefault(command, set()).add(rel)
    index.dirs = {entry for entry in payload.get("dirs", []) if entry}
    if not index.all_files or not index.name_homes or not index.dirs:
        print(
            f"ERROR: {INDEX_FILE} 内容不完整（.ts {len(index.all_files)}、名字 {len(index.name_homes)}、"
            f"目录 {len(index.dirs)}）；结构与覆盖都靠它，按文档串里的命令重新生成",
            file=sys.stderr,
        )
        raise SystemExit(3)
    return index


# --------------------------------------------------------------------------------------
# 基准索引生成（--gen）：从 VSCode 副本重算 JSON。只在升级基准时执行，审计路径不碰这些正则。
# --------------------------------------------------------------------------------------

INDEX_SCHEMA = 1
BASELINE_REPO = "microsoft/vscode"
BASELINE_COMMIT = "661626d0e72f97806550790a98fb87116c9db825"
BASELINE_VERSION = "1.148.0"
BASELINE_ROOT = VSCODE_ROOT

RE_TS_DECL = (
    ("class", re.compile(r"^(?:export\s+)?(?:declare\s+)?(?:abstract\s+)?class\s+([A-Za-z_$][\w$]*)")),
    ("interface", re.compile(r"^(?:export\s+)?interface\s+([A-Za-z_$][\w$]*)")),
    ("function", re.compile(r"^(?:export\s+)?(?:async\s+)?function\s+([A-Za-z_$][\w$]*)")),
    ("enum", re.compile(r"^(?:export\s+)?(?:const\s+)?enum\s+([A-Za-z_$][\w$]*)")),
    ("namespace", re.compile(r"^(?:export\s+)?(?:const\s+)?namespace\s+([A-Za-z_$][\w$]*)")),
    ("type", re.compile(r"^(?:export\s+)?(?:const\s+)?type\s+([A-Za-z_$][\w$]*)\s*=")),
    ("const", re.compile(r"^(?:export\s+)?const\s+([A-Za-z_$][\w$]*)")),
)
RE_TS_CMD_REGISTER = re.compile(r"register\w*(?:Command|Action)\w*\(\s*['\"]([^'\"]+)['\"]")
RE_TS_CMD_ID_FIELD = re.compile(r"\bid:\s*['\"]([a-z][\w-]*(?:\.[\w-]+)+)['\"]")
RE_TS_CMD_CONST = re.compile(
    r"^\s*(?:export\s+)?const\s+[\w$]*(?:ID|ID_\w*|COMMAND\w*|CMD\w*|CommandI[Dd])\s*(?::[^=]+)?=\s*['\"]([a-z][\w-]*(?:\.[\w-]+)+)['\"]"
)
RE_TS_CMD_MENU_REF = re.compile(r"\bcommand:\s*['\"]([a-z][\w-]*(?:\.[\w-]+)+)['\"]")
# 对象字面量里“名字: '点分 id'”的写法，VSCode 常用来列命令 id（如 FIND_IDS）。
RE_TS_CMD_OBJ_PROP = re.compile(r"^\s*(?:readonly\s+)?[\w$]+\s*:\s*['\"]([a-z][\w-]*(?:\.[\w-]+)+)['\"]\s*,?\s*$")
RE_TS_ANY_DOTTED = re.compile(r"['\"]([a-z][\w-]*(?:\.[\w-]+)+)['\"]")
COMMANDISH_FILE = re.compile(r"(?:Commands|Actions|Action)\.ts$")


def iter_ts_sources(vsroot: Path):
    for path in sorted(vsroot.rglob("*.ts")):
        rel = path.relative_to(vsroot).as_posix()
        if "/test/" in f"/{rel}" or rel.endswith(".test.ts") or rel.endswith(".d.ts"):
            continue
        yield path, rel


def scan_ts_file(path: Path, rel: str) -> tuple[dict[str, list[str]], list[str]]:
    """扫一个基准 .ts，返回（按 kind 的声明名，命令 id）。"""
    text = path.read_text(encoding="utf-8", errors="replace")
    has_action2 = "Action2" in text or "Command" in text
    commandish = bool(COMMANDISH_FILE.search(rel)) and "contribution" not in rel.lower()
    symbols: dict[str, set[str]] = {}
    commands: set[str] = set()
    for line in text.splitlines():
        for kind, regex in RE_TS_DECL:
            match = regex.match(line)
            if match:
                symbols.setdefault(kind, set()).add(match.group(1))
        for regex in (RE_TS_CMD_REGISTER, RE_TS_CMD_CONST, RE_TS_CMD_MENU_REF, RE_TS_CMD_OBJ_PROP):
            for match in regex.finditer(line):
                commands.add(match.group(1))
        if commandish:
            for match in RE_TS_ANY_DOTTED.finditer(line):
                commands.add(match.group(1))
        if has_action2:
            for match in RE_TS_CMD_ID_FIELD.finditer(line):
                commands.add(match.group(1))
    return {kind: sorted(names) for kind, names in symbols.items()}, sorted(commands)


def dump_index(payload: dict, files: dict[str, dict]) -> str:
    """按「一个基准文件一行」输出：JSON 合法，同时保持逐文件可读、可 diff。"""
    lines = ["{"]
    for key in ("schema", "baseline", "counts", "note"):
        lines.append(f"  {json.dumps(key)}: {json.dumps(payload[key], ensure_ascii=False, sort_keys=True)},")
    lines.append('  "dirs": [')
    entries_dirs = payload["dirs"]
    for index, item in enumerate(entries_dirs):
        tail = "" if index == len(entries_dirs) - 1 else ","
        lines.append(f"    {json.dumps(item, ensure_ascii=False)}{tail}")
    lines.append("  ],")
    lines.append('  "files": {')
    entries = list(files.items())
    for index, (rel, body) in enumerate(entries):
        tail = "" if index == len(entries) - 1 else ","
        lines.append(
            f"    {json.dumps(rel, ensure_ascii=False)}: {json.dumps(body, ensure_ascii=False, sort_keys=True)}{tail}"
        )
    lines.append("  }")
    lines.append("}")
    return "\n".join(lines) + "\n"


def run_gen(tree: str, out: str) -> int:
    """从 VSCode 副本重算逐文件索引 JSON；基准目录不存在即环境问题（退 2）。"""
    vsroot = Path(tree) / BASELINE_ROOT
    if not vsroot.is_dir():
        print(f"ERROR: 找不到 {vsroot}（--tree 应指向含 {BASELINE_ROOT} 的 VSCode 副本根目录）", file=sys.stderr)
        return 2

    files: dict[str, dict] = {}
    all_names: set[str] = set()
    all_commands: set[str] = set()
    kinds: Counter = Counter()
    for path, rel in iter_ts_sources(vsroot):
        symbols, commands = scan_ts_file(path, rel)
        body: dict[str, object] = {}
        if commands:
            body["commands"] = commands
        if symbols:
            body["symbols"] = symbols
        files[f"{BASELINE_ROOT}/{rel}"] = body
        for kind, names in symbols.items():
            all_names.update(names)
            kinds[kind] += len(names)
        all_commands.update(commands)

    dirs = sorted(
        {f"{BASELINE_ROOT}/{path.relative_to(vsroot).as_posix()}" for path in vsroot.rglob("*") if path.is_dir()}
    )

    payload = {
        "schema": INDEX_SCHEMA,
        "baseline": {
            "commit": BASELINE_COMMIT,
            "repo": BASELINE_REPO,
            "root": BASELINE_ROOT,
            "tag": BASELINE_VERSION,
        },
        "counts": {
            "by_kind": {kind: kinds[kind] for kind in sorted(kinds)},
            "commands": len(all_commands),
            "dirs": len(dirs),
            "files": len(files),
            "symbols": len(all_names),
        },
        "dirs": dirs,
        "note": (
            "生成物，禁止手工编辑：重生成命令见 tools/ci/check-vscode-alignment.py 文档串与 "
            "docs/develop/push-gate.md。内容仅目录、名字与名字所在文件，不含 VSCode 源码行"
            "（microsoft/vscode 为 MIT）。"
        ),
    }

    target = Path(out)
    target.parent.mkdir(parents=True, exist_ok=True)
    target.write_text(dump_index(payload, files), encoding="utf-8", newline="\n")
    print(
        f"基准目录 {len(dirs)} 个、.ts {len(files)} 个、名字 {len(all_names)} 条（"
        + "、".join(f"{kind} {kinds[kind]}" for kind in sorted(kinds))
        + f"）、命令 id {len(all_commands)} 条 → {target}"
    )

    return 0


# --------------------------------------------------------------------------------------
# 台账
# --------------------------------------------------------------------------------------


@dataclass
class Ledger:
    dirs: set[str] = field(default_factory=set)
    files: set[str] = field(default_factory=set)
    absent: dict[str, set[str]] = field(default_factory=lambda: {"class": set(), "enum": set(), "function": set()})
    elsewhere: set[str] = field(default_factory=set)
    command_namespaces: set[str] = field(default_factory=set)

    def total(self) -> int:
        """债务条目数。命令命名空间不在此列——它是长期有效的声明，不适用「只能缩小」。"""
        return (
            len(self.dirs) + len(self.files) + sum(len(names) for names in self.absent.values()) + len(self.elsewhere)
        )

    def covers_path(self, stem: str) -> bool:
        """stem 是否被登记为存量自造文件（或其某级父目录被登记为存量自造目录）。"""
        return stem in self.files or any(stem.startswith(directory + "/") for directory in self.dirs)


def die(message: str) -> NoReturn:
    """台账/索引写错 = 豁免失效或判据失真，退 3，不猜。

    3 与 2 分开是因为 preflight 把 2 记成「自报跳过」（环境没装基准清单那类），
    而配置写错必须让门禁红：台账里一条重复登记就足以让整道守卫静默失效。
    """
    print(f"ERROR: {message}", file=sys.stderr)
    raise SystemExit(3)


def read_toml(path: Path) -> dict:
    if tomllib is None:
        print(
            "ERROR: 读 TOML 台账需要 Python 3.11+（标准库 tomllib）；请用 tools/setup 装的 venv 解释器运行本守卫",
            file=sys.stderr,
        )
        raise SystemExit(2)
    try:
        return tomllib.loads(path.read_text(encoding="utf-8"))
    except tomllib.TOMLDecodeError as exc:
        die(f"{path.relative_to(ROOT)} 不是合法 TOML：{exc}")


def check_keys(where: str, data: dict, allowed: set[str]) -> None:
    unknown = sorted(set(data) - allowed)
    if unknown:
        die(f"{where} 有未知键 {'、'.join(unknown)}；只认 {' / '.join(sorted(allowed))}")


def ledger_list(data: dict, path: Path, key: str) -> list[str]:
    """取台账里的一个字符串数组；类型不对直接退 3。"""
    value = data.get(key, [])
    if not isinstance(value, list) or not all(isinstance(item, str) for item in value):
        die(f"{path.relative_to(ROOT)} 的 {key} 必须是字符串数组")
    return value


def add_unique(target: set[str], value: str, where: str) -> None:
    if value in target:
        die(f"{where} 重复登记 {value}")
    target.add(value)


def check_stem(value: str, where: str) -> str:
    stem = value.strip().rstrip("/")
    if not stem:
        die(f"{where} 不能是空字符串")
    if stem.startswith("/") or ".." in stem.split("/"):
        die(f"{where} 必须是仓库相对路径（当前 {stem}）")
    return stem


def check_name(value: str, where: str) -> str:
    if not RE_CXX_NAME.match(value):
        die(f"{where} 必须是合法标识符（当前 {value!r}）")
    return value


def load_ledger() -> Ledger:
    """读存量台账（TOML）。键名、类型、重复条目、非法路径任一不对就退 2——台账写错等于豁免失效。"""
    ledger = Ledger()
    path = ROOT / LEDGER_FILE
    if not path.is_file():
        return ledger
    data = read_toml(path)
    check_keys(LEDGER_FILE, data, {"schema", *LEDGER_KEYS})
    if data.get("schema") != LEDGER_SCHEMA:
        die(f"{LEDGER_FILE} 的 schema 必须是 {LEDGER_SCHEMA}（当前 {data.get('schema')!r}）")

    for index, value in enumerate(ledger_list(data, path, "dir")):
        add_unique(ledger.dirs, check_stem(value, f"dir[{index}]"), f"dir[{index}]")
    for index, value in enumerate(ledger_list(data, path, "file")):
        add_unique(ledger.files, check_stem(value, f"file[{index}]"), f"file[{index}]")
    for kind in ("class", "enum", "function"):
        for index, value in enumerate(ledger_list(data, path, kind)):
            add_unique(ledger.absent[kind], check_name(value, f"{kind}[{index}]"), f"{kind}[{index}]")
    for index, value in enumerate(ledger_list(data, path, "elsewhere")):
        add_unique(ledger.elsewhere, check_name(value, f"elsewhere[{index}]"), f"elsewhere[{index}]")
    # 第二段：产品自有命令段（声明，不是债务，不因「只能缩小」被删）
    for index, value in enumerate(ledger_list(data, path, "command")):
        if not RE_CMD_NAMESPACE.match(value):
            die(f"{LEDGER_FILE} command[{index}] 必须是小写首段（当前 {value!r}）")
        add_unique(ledger.command_namespaces, value, f"command[{index}]")
    return ledger


# --------------------------------------------------------------------------------------
# 本仓扫描
# --------------------------------------------------------------------------------------


@dataclass
class LocalFile:
    """一个源文件（.h 与 .cpp 视作一份）的对位视图。"""

    stem: str  # src/minimal/... 去后缀，结构对位的 key
    base_path: str  # 对位基准 .ts（src/vs/...），可能不存在
    names: dict[str, str] = field(default_factory=dict)  # 名字 → class/enum/function
    surface: set[str] = field(default_factory=set)  # 出现在头文件里的名字 = 公共面，逐条严格判
    commands: list[str] = field(default_factory=list)


def counterpart_of(base_path: str) -> str:
    """基准 .ts → 本仓源文件主干（src/vs → src/minimal，去 .ts）。"""
    return base_path.replace(f"{VSCODE_ROOT}/", f"{MINIMAL_ROOT}/", 1)[:-3]


def base_of(stem: str) -> str:
    """本仓源文件主干 → 对位基准 .ts。"""
    return stem.replace(f"{MINIMAL_ROOT}/", f"{VSCODE_ROOT}/", 1) + ".ts"


def scan_structure() -> tuple[dict[str, set[str]], dict[str, set[tuple[str, str]]], dict[str, list[Path]]]:
    """扫 src/minimal：顶层子树 → 相对目录集合、相对（目录, 文件名去后缀）集合，以及按主干归并的文件。"""
    root = ROOT / MINIMAL_ROOT
    dirs: dict[str, set[str]] = {}
    keys: dict[str, set[tuple[str, str]]] = {}
    by_stem: dict[str, list[Path]] = {}
    if not root.is_dir():
        return dirs, keys, by_stem
    for path in root.rglob("*"):
        rel = path.relative_to(root).as_posix()
        top, _, inner = rel.partition("/")
        if path.is_dir():
            if inner:
                dirs.setdefault(top, set()).add(inner)
            continue
        if path.name in IGNORED_NAMES or path.suffix.lower() not in SOURCE_SUFFIXES:
            continue
        parent = inner.rpartition("/")[0]  # 去掉文件名，得到相对顶层子树的目录
        keys.setdefault(top, set()).add((parent, path.stem))
        by_stem.setdefault(f"{MINIMAL_ROOT}/{path.with_suffix('').relative_to(root).as_posix()}", []).append(path)
    return dirs, keys, by_stem


def scan_names(paths: list[Path], stem: str) -> LocalFile:
    """扫一个源文件的全部实现（.h + .cpp），收集声明的名字与命令 id。"""
    local = LocalFile(stem=stem, base_path=base_of(stem))
    for path in paths:
        # 公共面 = 头文件里顶格写的声明。本仓风格是「命名空间块内顶格、类内嵌套缩进」，
        # 于是「顶格」就能区分对外概念与就地实现细节（匿名命名空间、类内嵌套类型都是缩进的），
        # 不必为此写一个 C++ 解析器。
        header = path.suffix.lower() in {".h", ".hpp", ".inl"}
        text = path.read_text(encoding="utf-8", errors="replace")
        for line in text.splitlines():
            public = header and not line[:1].isspace()
            match = RE_CXX_TYPE.match(line)
            if match:
                local.names.setdefault(match.group(1), "class")
                # 模板类是基准泛型类型在 C++ 的承载形态（Deferred↔Promise、AsyncReference、
                # UriDto 等）：计入 coverage 让 1:1 翻译正确命中，但不算公共契约面，
                # 否则基准全库无同名时会把语言差异的承载 helper 误判成自造名 FAIL。
                templated = bool(re.match(r"^\s*template\s*<", line))
                if public and not templated:
                    local.surface.add(match.group(1))
                continue
            match = RE_CXX_ENUM.match(line)
            if match:
                local.names.setdefault(match.group(1), "enum")
                templated = bool(re.match(r"^\s*template\s*<", line))
                if public and not templated:
                    local.surface.add(match.group(1))
                continue
            match = RE_CXX_USING.match(line)
            if match:
                # using 别名是基准 type 别名（COVER_KINDS 含 type）的 C++ 形态。
                # 缺席只计 WARN（见 check_names）：别名多为 std::function/variant 等
                # 载体薄层，与函数名同属实现面；自造具名类/枚举才走 FAIL + 台账。
                local.names.setdefault(match.group(1), "type")
                if public:
                    local.surface.add(match.group(1))
                continue
            match = RE_CXX_FUNC.match(line)
            if match and match.group(1) not in CXX_KEYWORDS:
                local.names.setdefault(match.group(1), "function")
                if public:
                    local.surface.add(match.group(1))
            if RE_COMMAND_CONTEXT.search(line):
                for literal in RE_STR_LIT.finditer(line):
                    value = literal.group(1)
                    if RE_CMD_SHAPE.match(value):
                        local.commands.append(value)
        # 注册点会把 id 折到下一行（registerCommand( 换行后写 id），逐行扫会漏；
        # 整文本只认「调用括号后的第一个字面量」，不会把同行后面的 provider 串当成命令。
        for match in RE_CMD_CALL.finditer(text):
            value = match.group(1)
            if RE_CMD_SHAPE.match(value):
                local.commands.append(value)
    return local


# --------------------------------------------------------------------------------------
# 判据
# --------------------------------------------------------------------------------------


def base_index(index: Index, base_root: str) -> tuple[set[str], set[tuple[str, str]]]:
    """从索引切出某棵基准子树，返回（相对目录集合，相对（目录, 文件名去后缀）集合）。

    基准的 `test/` 目录与 `*.test.ts` 不参与：本仓测试在仓库根 `tests/`、按 ctest 组织，
    不镜像 VSCode 的测试树。把它们算进缺失只会让 WARN 虚高，掩盖真实缺口。
    """
    dirs: set[str] = set()
    keys: set[tuple[str, str]] = set()
    prefix = base_root + "/"
    for full in index.dirs:
        if not full.startswith(prefix):
            continue
        parts = full[len(prefix) :].split("/")
        if "test" in parts:
            continue
        dirs.add("/".join(parts))
    for full in index.all_files:
        if not full.startswith(prefix):
            continue
        parts = full[len(prefix) :].split("/")
        if "test" in parts[:-1] or parts[-1].endswith(".test.ts"):
            continue
        keys.add(("/".join(parts[:-1]), Path(parts[-1]).stem))
    return dirs, keys


def suggest_dir(leaf: str, base_dirs: set[str]) -> str:
    """给自造目录找基准里的同名目录，作为归位建议；找不到就不猜。"""
    hits = sorted(directory for directory in base_dirs if directory.split("/")[-1] == leaf)
    return hits[0] if len(hits) == 1 else ""


def check_structure(
    index: Index,
    dirs: dict[str, set[str]],
    keys: dict[str, set[tuple[str, str]]],
    ledger: Ledger,
) -> tuple[dict[str, int], set[str], set[str]]:
    """结构档：本仓有、基准同层没有的目录与源文件。返回（统计，已消费的台账行）。"""
    stats = {"dirs": 0, "files": 0, "extra_dirs": 0, "extra_files": 0, "missing": 0}
    used_dirs: set[str] = set()
    used_files: set[str] = set()

    for top in sorted(keys):
        base_root = f"{VSCODE_ROOT}/{top}"
        base_dirs, base_keys = base_index(index, base_root)
        stats["dirs"] += len(dirs.get(top, set()))
        stats["files"] += len(keys[top])
        stats["missing"] += len(base_keys - keys[top])

        for rel in sorted(dirs.get(top, set()) - base_dirs):
            tag = f"{MINIMAL_ROOT}/{top}/{rel}"
            used_dirs.add(tag)
            stats["extra_dirs"] += 1
            if tag in ledger.dirs:
                continue
            hint = suggest_dir(rel.split("/")[-1], base_dirs)
            where = f"，基准同名目录在 {hint}（应归位）" if hint else ""
            fail(f"{tag}/: 基准无此目录{where}；确属承载差异请登记 {LEDGER_FILE}")

        for parent, stem in sorted(keys[top] - base_keys):
            rel = f"{parent}/{stem}" if parent else stem
            tag = f"{MINIMAL_ROOT}/{top}/{rel}"
            used_files.add(tag)
            stats["extra_files"] += 1
            if tag in ledger.files:
                continue
            fail(f"{tag}: 基准无同名源文件；应归位到基准同名文件，或登记 {LEDGER_FILE}")

        missing = sorted(base_keys - keys[top])
        if missing:
            buckets = Counter(rel.split("/")[0] if "/" in rel else "<root>" for rel, _ in missing)
            detail = "、".join(f"{name} {count}" for name, count in buckets.most_common(REPORT_TOP_DIRS))
            rest = len(buckets) - REPORT_TOP_DIRS
            tail = f"，其余 {rest} 个目录" if rest > 0 else ""
            warn(f"{MINIMAL_ROOT}/{top}: 基准有、本仓缺 {len(missing)} 个源文件（迁移未完成，不阻断）：{detail}{tail}")

    for tag in sorted((ledger.dirs | ledger.files) - (used_dirs | used_files)):
        warn(f"{tag}: 台账已登记但当前扫描不再产生（多半已归位），请删掉该行")
    return stats, used_dirs, used_files


@dataclass
class NameStats:
    home: int = 0
    elsewhere_home_exists: int = 0
    elsewhere_bridge: int = 0
    elsewhere_ledger: int = 0
    absent_fail: int = 0
    absent_warn: int = 0
    absent_ledger: int = 0
    cmd_home: int = 0
    cmd_elsewhere: int = 0
    cmd_invented: int = 0
    files_with_base: int = 0
    files_legacy: int = 0
    files_unresolved: int = 0
    cover_hit: int = 0
    cover_total: int = 0


def has_counterpart_source(base_path: str) -> bool:
    """基准 .ts 在本仓是否已有对位源文件（.h/.hpp/.cpp/.cc/.cxx/.inl 任一）。"""
    stem = str(ROOT / counterpart_of(base_path))
    # 不能用 Path.with_suffix：对位主干含点（如 preferences.contribution）时它会把
    # ".contribution" 当后缀替换掉，漏判带点的对位文件。直接拼接后缀。
    return any(Path(stem + suffix).is_file() for suffix in SOURCE_SUFFIXES)


def check_names(
    index: Index,
    locals_: list[LocalFile],
    ledger: Ledger,
    list_files: bool,
    list_gaps: bool,
    list_elsewhere: bool,
) -> NameStats:
    """逐文件名字归属：home / elsewhere / absent 三分类，外加逐文件覆盖率与命令 id 归属。"""
    stats = NameStats()
    declared_by_kind: dict[str, set[str]] = {"class": set(), "enum": set(), "function": set(), "type": set()}
    seen_elsewhere: set[str] = set()
    gaps: list[tuple[str, int, int, list[str]]] = []
    elsewhere: list[str] = []
    elsewhere_cmd: list[str] = []

    for local in sorted(locals_, key=lambda item: item.stem):
        base = local.base_path
        has_base = base in index.all_files
        if has_base:
            stats.files_with_base += 1
        elif ledger.covers_path(local.stem):
            stats.files_legacy += 1  # 存量自造文件：退回「全库有没有这个名字」
        else:
            stats.files_unresolved += 1  # 结构档已经 FAIL，这里不重复报
            continue

        for name, kind in local.names.items():
            declared_by_kind.setdefault(kind, set()).add(name)

        own = index.names_of(base)
        declared = set(local.names)
        if has_base:
            coverable = index.typed_names_of(base, COVER_KINDS)
            covered = coverable & declared
            stats.cover_hit += len(covered)
            stats.cover_total += len(coverable)
            missing = sorted(coverable - declared)
            if list_files:
                print(f"  FILE {local.stem}: {len(covered)}/{len(coverable)}")
            if missing and len(missing) >= 3:
                gaps.append((local.stem, len(covered), len(coverable), missing))

        for name in sorted(declared):
            kind = local.names[name]
            # 公共面 = 头文件里出现的名字，逐条严格判；只活在 .cpp 里的 struct/enum 是内建工具，
            # 台账撑不住也不该撑——与函数名同属实现细节，只计入 WARN。
            public = kind != "function" and name in local.surface
            if name in own:
                stats.home += 1
                continue
            homes = index.name_homes.get(name)
            if not homes:
                if not public:
                    stats.absent_warn += 1
                    continue
                if kind == "type":
                    # using 别名（基准 type 载体）：缺席与函数同档，只计 WARN（见 scan_names 注释）。
                    stats.absent_warn += 1
                    continue
                if name in ledger.absent[kind]:
                    stats.absent_ledger += 1
                    continue
                stats.absent_fail += 1
                fail(
                    f"{local.stem}: {kind} 名 {name} 在基准里不存在；"
                    f"应改用基准原名，或把 {name} 登记到 {LEDGER_FILE} 的 `{kind}` 列表"
                )
                continue
            seen_elsewhere.add(name)
            if name in ledger.elsewhere:
                stats.elsewhere_ledger += 1
                continue
            # 函数名跨文件重名是常态（C++ 的局部 helper 与 TS 的自由函数本就不是同一概念），
            # 只计入桥接债；类名与枚举名住错文件才是真错位，按 home 文件是否已建分流。
            # 归属判据只给线索、不阻断：名字是纯字符串，C++ 又允许同名类型分住不同命名空间，
            # 把它做成 FAIL 只能靠台账吞掉噪声。真正阻断的是「基准全库没有这个名字」。
            live = sorted(home for home in homes if has_counterpart_source(home)) if public else []
            where = (
                f"基准家在 {live[0]}，本仓该文件已建（可归位）"
                if live
                else f"基准家在 {sorted(homes)[0]}（本仓该文件未建）"
            )
            if live:
                stats.elsewhere_home_exists += 1
            else:
                stats.elsewhere_bridge += 1
            if public:
                elsewhere.append(f"{local.stem}: {kind} {name} → {where}")

        for command in sorted(set(local.commands)):
            if command in index.commands.get(base, set()):
                stats.cmd_home += 1
                continue
            homes = index.command_homes.get(command)
            if homes:
                stats.cmd_elsewhere += 1
                # 一个命令 id 在基准里既有注册/定义点、也有大量菜单/常量引用点，索引不区分二者。
                # 排序取第一个会把纯引用文件（如 gutterIndicatorMenu.ts）误报成家；优先取
                # 本仓已有对位源文件的基准家（通常是 *.contribution.ts 注册点），与名字档同范式。
                live = sorted(h for h in homes if has_counterpart_source(h))
                # 有对位的候选里，注册点通常在 *.contribution.ts（VSCode 命令注册惯例），
                # 其余多为 watermark/menu 等纯引用；优先 contribution 再取排序第一个。
                registered = [h for h in live if "contribution" in h.rsplit("/", 1)[-1].lower()]
                where_home = (registered or live or sorted(homes))[0]
                elsewhere_cmd.append(f"{local.stem}: {command} → 基准家在 {where_home}")
                continue
            namespace = command.split(".", 1)[0]
            if namespace in ledger.command_namespaces and RE_CMD_NAMESPACE.match(namespace):
                stats.cmd_home += 1
                continue
            stats.cmd_invented += 1
            fail(
                f"{local.stem}: 命令 id `{command}` 不在基准命令集里；应改用基准同名命令，"
                f'或确认是产品自有命名空间后登记 `namespaces = ["{namespace}"]` 到 {LEDGER_FILE} 第二段'
            )

    for kind, names in sorted(ledger.absent.items()):
        for name in sorted(names - declared_by_kind.get(kind, set())):
            warn(f"{LEDGER_FILE} 的 `{kind}` 列表里 {name} 已登记但当前扫描不再出现，请删掉该条")
    for name in sorted(ledger.elsewhere - seen_elsewhere):
        warn(f"{LEDGER_FILE} 的 `elsewhere` 列表里 {name} 已登记但当前扫描不再出现，请删掉该条")

    for label, items in (("名字错位", elsewhere), ("命令 id 对位文件外", elsewhere_cmd)):
        if not items:
            continue
        if STRICT:
            fail(f"{label} {len(items)} 条（--strict）：" + "；".join(items[:10]) + ("…" if len(items) > 10 else ""))
            continue
        warn(f"{label} {len(items)} 条（不阻断；--strict 可升为 FAIL，--list-elsewhere 查明细）")
        if list_elsewhere:
            for item in items:
                print(f"  ELSEWHERE {item}")

    if gaps:
        # 缺口是全仓普遍状态（1701 条基准类型类符号只命中一成），默认不逐文件刷屏；
        # 需要「这个文件还差哪些」时用 --list-gaps，需要逐文件比例时用 --list-files。
        gaps.sort(key=lambda item: (-(item[2] - item[1]), item[0]))
        if list_gaps:
            for stem, hit, total, missing in gaps:
                print(f"  GAP {stem}: {hit}/{total} 缺 " + "、".join(missing))
    return stats


def main() -> int:
    global FAIL, STRICT
    FAIL = 0
    parser = argparse.ArgumentParser(add_help=True)
    add_common_args(parser)
    parser.add_argument("--check", action="store_true", help="审计模式（默认；preflight 走这条）")
    parser.add_argument("--gen", action="store_true", help="重算基准逐文件索引（需 --tree）")
    parser.add_argument("--tree", help="VSCode 工作副本根目录（含 src/vs），仅 --gen 使用")
    parser.add_argument("--out", default=INDEX_FILE, help=f"索引输出路径，仅 --gen 使用（默认 {INDEX_FILE}）")
    parser.add_argument("--list-files", action="store_true", help="列出每个源文件的类型类符号覆盖")
    parser.add_argument("--list-gaps", action="store_true", help="列出每个源文件缺哪些基准符号")
    parser.add_argument("--list-elsewhere", action="store_true", help="列出全部错位名字与命令 id")
    parser.add_argument("--strict", action="store_true", help="把 WARN 档（函数名/桥接错位/命令错位）升为 FAIL")
    args = parser.parse_args()

    if args.gen:
        if not args.tree:
            parser.error("--gen 需要 --tree <VSCode 副本根目录>")
        return run_gen(args.tree, args.out)
    if args.tree or args.out != INDEX_FILE:
        parser.error("--tree / --out 只用于 --gen；审计模式不接受这两个参数")

    STRICT = bool(args.strict)
    context(args)  # 公共环境（PS_*）；本守卫是结构比对，不使用 diff scope

    index = load_index()
    ledger = load_ledger()

    print("=== 对位守卫（check-vscode-alignment）===")
    print(f"基准：VSCode 1.148.0（{INDEX_FILE}）")
    print(
        f"      目录 {len(index.dirs)} 个、.ts {len(index.all_files)} 个、名字 "
        + "、".join(f"{kind} {count}" for kind, count in sorted(index.kinds.items()))
        + f" 共 {len(index.name_homes)} 条、命令 id {len(index.command_homes)} 条"
    )

    dirs, keys, by_stem = scan_structure()
    base_tops = {
        full.split("/")[2] for full in index.dirs if full.startswith(f"{VSCODE_ROOT}/") and full.count("/") == 2
    }
    unknown = sorted({stem.split("/")[2] for stem in by_stem} - base_tops)
    for top in unknown:
        fail(
            f"{MINIMAL_ROOT}/{top}/: 基准无此顶层子树（VSCode 无 {VSCODE_ROOT}/{top}）；"
            f"要么并回已对位子树，要么登记 {LEDGER_FILE}"
        )
        dirs.pop(top, None)
        keys.pop(top, None)
        by_stem = {stem: paths for stem, paths in by_stem.items() if not stem.startswith(f"{MINIMAL_ROOT}/{top}/")}

    struct_stats, _, _ = check_structure(index, dirs, keys, ledger)
    print(f"比对子树 {len(keys)} 棵：{'、'.join(f'{MINIMAL_ROOT}/{top}' for top in sorted(keys))}")
    print(
        f"结构：目录 {struct_stats['dirs']} 个（自造 {struct_stats['extra_dirs']}）、"
        f"源文件 {struct_stats['files']} 个（自造 {struct_stats['extra_files']}）、"
        f"基准缺 {struct_stats['missing']} 个（不阻断）"
    )

    locals_ = [scan_names(paths, stem) for stem, paths in sorted(by_stem.items())]
    stats = check_names(index, locals_, ledger, args.list_files, args.list_gaps, args.list_elsewhere)
    print(
        f"逐文件审计：源文件 {len(locals_)} 个 = 同名 .ts 在位 {stats.files_with_base} + "
        f"存量登记 {stats.files_legacy} + 未对位 {stats.files_unresolved}（未对位已由结构档报错）"
    )
    print(
        f"名字归属：home {stats.home}、错位 {stats.elsewhere_home_exists}（home 已建，可归位）/ "
        f"{stats.elsewhere_bridge}（桥接，home 未建）/ {stats.elsewhere_ledger}（台账）、全库无 "
        f"{stats.absent_fail + stats.absent_warn + stats.absent_ledger}"
        f"（class/enum FAIL {stats.absent_fail}、台账 {stats.absent_ledger}、实现面与函数 WARN {stats.absent_warn}）"
    )
    print(
        f"命令 id：home {stats.cmd_home}、对位文件外 {stats.cmd_elsewhere}（WARN）、自造 {stats.cmd_invented}（FAIL）"
    )
    if stats.cover_total:
        ratio = 100.0 * stats.cover_hit / stats.cover_total
        print(
            f"覆盖：基准同名 .ts 的类型类符号 {stats.cover_total} 条，本仓命中 {stats.cover_hit} 条"
            f"（{ratio:.0f}%）；`--list-files` 全表、`--list-gaps` 逐文件缺口"
        )
    print(f"台账：豁免 {ledger.total()} 条 + 声明 {len(ledger.command_namespaces)} 个自有命令段（{LEDGER_FILE}）")

    if FAIL:
        print("=== 对位守卫未通过：出现基准里不存在的结构、名字，或 --strict 下的错位 ===")
        print(f"处置：改成基准的名字与层级，或登记到 {LEDGER_FILE}，并同步 {ALIGNMENT_DOC}")
        return 1
    print("=== 对位守卫通过：无新增自造结构、自造名词与新增错位 ===")
    return 0


if __name__ == "__main__":
    sys.exit(main())
