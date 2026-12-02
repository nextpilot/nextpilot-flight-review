#!/usr/bin/env python3
"""架构契约检查器：直接消费 tools/ci/architecture_contract.py 的唯一数据。

与 cmake/ArchitectureContractGuard.cmake 同源：
  minimal  通用最小工作台，零业务、零 Node/Electron、显式 ADS/SARibbon
  contrib  普通 Workbench Contribution，无 Extension 清单
  toolbox  官方内置 Extension（legacy 时跳过登记判定）
  plugin   第三方 Extension（目录存在且进构建时判定）
"""

from __future__ import annotations

import argparse
import re
import sys
from pathlib import Path

import architecture_contract as contract
from check_runtime import add_common_args, context

STAGES = ("develop", "push", "ci")

ROOT = Path(__file__).resolve().parents[2]
SOURCE_SUFFIXES = {".h", ".hpp", ".hxx", ".cpp", ".cc", ".cxx", ".inl"}
INCLUDE_RE = re.compile(r'#\s*include\s*["<]([^">]+)[">]')
ADD_RE = re.compile(r"add_(?:library|executable)\s*\(\s*([A-Za-z0-9_]+)\s*(.*?)\)", re.S)
LINK_RE = re.compile(r"target_link_libraries\s*\(\s*([A-Za-z0-9_]+)\s*(.*?)\)", re.S)
SOURCE_RE = re.compile(r"[A-Za-z0-9_.$+{}/\\-]+\.(?:cpp|cc|cxx|h|hpp|hxx|inl)")
LINK_TOKEN_RE = re.compile(r"[A-Za-z0-9_:.+-]+")
LINK_KEYWORDS = {"PUBLIC", "PRIVATE", "INTERFACE", "LINK_PRIVATE", "LINK_PUBLIC", "debug", "optimized", "general"}

# 通过计数器：fail() 里赋值，main() 末尾读；模块级必须先初始化，
# 否则「全部通过」这一路径会 NameError（CI 的 mypy 与运行期都会报）。
FAIL = 0


def fail(message: str) -> None:
    global FAIL
    print(f"FAIL: {message}")
    FAIL = 1


def strip_comments(text: str) -> str:
    text = re.sub(r"//[^\n\r]*", "", text)
    return re.sub(r"/\*.*?\*/", "", text, flags=re.S)


def source_files(root: Path) -> list[Path]:
    return sorted(p for p in root.rglob("*") if p.is_file() and p.suffix in SOURCE_SUFFIXES)


def read(path: Path) -> str:
    return path.read_text(encoding="utf-8", errors="replace")


def parse_targets(root: Path) -> dict[str, tuple[Path, list[Path]]]:
    targets: dict[str, tuple[Path, list[Path]]] = {}
    for cmake in sorted((root / "src").rglob("CMakeLists.txt")):
        if "build" in cmake.parts:
            continue
        text = strip_comments(read(cmake))
        for match in ADD_RE.finditer(text):
            name, body = match.group(1), match.group(2)
            files: list[Path] = []
            for raw in SOURCE_RE.findall(body):
                if "$" in raw:
                    continue
                candidate = Path(raw)
                if not candidate.is_absolute():
                    candidate = cmake.parent / candidate
                if candidate.is_file():
                    files.append(candidate)
            targets.setdefault(name, (cmake.parent, files))
    return targets


def parse_links(root: Path) -> dict[str, list[str]]:
    links: dict[str, list[str]] = {}
    for cmake in sorted((root / "src").rglob("CMakeLists.txt")):
        if "build" in cmake.parts or "3rdparty" in cmake.parts:
            continue
        text = strip_comments(read(cmake))
        for match in LINK_RE.finditer(text):
            name = match.group(1)
            for token in LINK_TOKEN_RE.findall(match.group(2)):
                if token in LINK_KEYWORDS or token.startswith("$"):
                    continue
                if token.startswith("/"):
                    continue
                links.setdefault(name, []).append(token)
    return links


def target_links(links: dict[str, list[str]], name: str) -> list[str]:
    return links.get(name, [])


def category_of(target: str, source_dir: Path, root: Path) -> str:
    if target == "plotscope":
        return "product"
    rel = source_dir.relative_to(root).as_posix()
    if rel.startswith("src/contrib"):
        return "contrib"
    if rel.startswith("src/toolbox"):
        return "toolbox"
    if rel.startswith("src/plugin"):
        return "plugin"
    if rel.startswith("src/minimal") or target in {
        "ps_minimal",
        "ps_workbench_browser",
        "ps_workbench_theme",
        "plotscope-minimal",
    }:
        return "minimal"
    return ""


def check_source(path: Path, label: str) -> None:
    for no, line in enumerate(read(path).splitlines(), 1):
        include = INCLUDE_RE.search(line)
        if not include:
            continue
        header = include.group(1)
        if label == "minimal":
            if re.search(contract.MINIMAL_NODE_INCLUDE_REGEX, line):
                fail(f"{path}:{no}: minimal include Node/Electron 头：{header}")
            if re.search(contract.MINIMAL_FORBIDDEN_INCLUDE_REGEX, header):
                if not re.search(contract.MINIMAL_ALLOWED_INCLUDE_REGEX, header):
                    fail(f"{path}:{no}: minimal include 业务目录：{header}")
            if re.search(contract.MINIMAL_BUSINESS_HEADER_REGEX, Path(header).name):
                fail(f"{path}:{no}: minimal include 业务头：{header}")
        elif label == "contrib":
            for prefix in contract.CONTRIB_FORBIDDEN_INCLUDE_PREFIXES:
                if prefix in header:
                    fail(f"{path}:{no}: contrib 反向 include 外壳实现：{header}")


def check_minimal(root: Path, links: dict[str, list[str]]) -> None:
    files = source_files(root / contract.CATEGORY_DIRS["minimal"])
    if not files:
        fail("minimal 源码扫描覆盖为 0")
        return
    for path in files:
        check_source(path, "minimal")

    # 业务 id / op 只查工作台 browser 层，产品配置里的默认 spec 不算。
    browser = root / "src/minimal/workbench/browser"
    for path in source_files(browser):
        for no, line in enumerate(strip_comments(read(path)).splitlines(), 1):
            if re.search(contract.BUSINESS_MODULE_ID_REGEX, line) or re.search(contract.BUSINESS_OP_REGEX, line):
                fail(f"{path}:{no}: 工作台重新出现业务 id / op 分派：{line.strip()}")

    minimal_links = target_links(links, "ps_minimal")
    for required in contract.MINIMAL_REQUIRED_LINKS:
        if required not in minimal_links:
            fail(f"ps_minimal 未显式导出 {required}：ADS 与 SARibbon 必须明确引入")
    targets = parse_targets(root)
    for name, (source_dir, _files) in targets.items():
        if not name.startswith("ps_") and not name.startswith("plotscope-minimal"):
            continue
        if category_of(name, source_dir, root) != "minimal":
            continue
        for link in target_links(links, name):
            if any(link.startswith(prefix) for prefix in contract.BUSINESS_TARGET_PREFIXES):
                fail(f"{name} (minimal) 链了业务包 {link}")
            for pattern in contract.MINIMAL_FORBIDDEN_LINK_PATTERNS:
                if re.search(pattern, link):
                    fail(f"{name} (minimal) 链了禁止的运行时 {link}")


def check_contrib(root: Path, targets: dict[str, tuple[Path, list[Path]]], links: dict[str, list[str]]) -> None:
    for name in contract.CONTRIB_ACTIVE_TARGETS:
        if name not in targets:
            fail(f"contrib 生产 target {name} 不存在")
            continue
        source_dir, files = targets[name]
        if not files:
            fail(f"{name} 无可扫描源码")
            continue
        for path in files:
            check_source(path, "contrib")
            text = strip_comments(read(path))
            for token in contract.CONTRIB_FORBIDDEN_TOKENS:
                if token in text:
                    fail(f"{path}: Workbench Contribution 出现禁止 token {token}")
        text = "".join(strip_comments(read(path)) for path in files)
        for token in contract.CONTRIB_REQUIRED_TOKENS:
            if token not in text:
                fail(f"{name}: 缺少 Workbench Contribution 登记 token {token}")
        for link in target_links(links, name):
            if link.startswith("ps_") and link not in contract.L4_ALLOWED_INTERNAL_LINKS:
                fail(f"{name} (contrib) 直接链了骨架内部 {link}")

    for name in contract.CONTRIB_EXAMPLE_TARGETS:
        if name not in targets:
            fail(f"教学示例 target {name} 不存在")


def check_toolbox_plugin(root: Path, targets: dict[str, tuple[Path, list[Path]]]) -> None:
    for name, (source_dir, files) in targets.items():
        category = category_of(name, source_dir, root)
        if category == "toolbox":
            if contract.TOOLBOX_LEGACY:
                continue
            text = "".join(strip_comments(read(path)) for path in files)
            for token in contract.TOOLBOX_REQUIRED_TOKENS:
                if token not in text:
                    fail(f"{name} (toolbox): 缺少内置 Extension token {token}")
            for token in contract.TOOLBOX_FORBIDDEN_TOKENS:
                if token in text:
                    fail(f"{name} (toolbox): 出现禁止 token {token}")
        elif category == "plugin":
            text = "".join(strip_comments(read(path)) for path in files)
            for token in contract.PLUGIN_REQUIRED_TOKENS:
                if token not in text:
                    fail(f"{name} (plugin): 缺少第三方 Extension token {token}")
            for token in contract.PLUGIN_FORBIDDEN_TOKENS:
                if token in text:
                    fail(f"{name} (plugin): 出现禁止 token {token}")


def check_legacy(root: Path) -> None:
    for rel in contract.LEGACY_ROOTS:
        for path in source_files(root / rel):
            text = strip_comments(read(path))
            for token in contract.LEGACY_CONTRACTS:
                if token in text:
                    fail(f"{path}: 旧装配契约残留 {token}")


def main() -> int:
    global ROOT, FAIL
    FAIL = 0
    parser = argparse.ArgumentParser(add_help=True)
    add_common_args(parser)
    args = parser.parse_args()
    ROOT = context(args).root

    print("=== 架构契约（tools/ci/architecture_contract.py）===")
    targets = parse_targets(ROOT)
    links = parse_links(ROOT)
    check_minimal(ROOT, links)
    check_contrib(ROOT, targets, links)
    check_toolbox_plugin(ROOT, targets)
    check_legacy(ROOT)

    if FAIL:
        print("=== 架构契约未通过 ===")
        return 1
    print("=== 架构契约通过：minimal / contrib / toolbox / plugin 无违规 ===")
    return 0


if __name__ == "__main__":
    sys.exit(main())
