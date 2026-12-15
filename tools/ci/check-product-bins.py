#!/usr/bin/env python3
"""产品二进制探测：完整产品 plotscope 优先，工作台模式回退 plotscope-minimal。

用法：
    tools/ci/check-product-bins.py detect --build-dir <dir>
    tools/ci/check-product-bins.py detect --build-dir <dir> --format json

sh 输出供打包脚本 eval；json 输出供测试与调试。
"""

from __future__ import annotations

import argparse
import json
import shlex
import sys
from dataclasses import asdict, dataclass
from pathlib import Path


@dataclass(frozen=True)
class ProductBins:
    mode: str
    gui_bin: str
    cli_bin: str
    gui_name: str = "plotscope-gui"
    cli_name: str = "plotscope"
    headless_arg: str = ""


def _existing(path: Path) -> str | None:
    if path.is_file():
        return str(path)
    if path.with_suffix(".exe").is_file():
        return str(path.with_suffix(".exe"))
    return None


_CANDIDATES = (
    # (mode, 相对构建目录的路径, gui_name, cli_name)
    # full 优先：与 pack-dryrun.yml 的 Detect product targets 判定顺序一致。
    ("full", "src/plotscope", "plotscope", "plotscope"),
    ("minimal", "src/minimal/code/plotscope-minimal", "plotscope-minimal", "plotscope-minimal"),
)


def detect(build_dir: Path) -> ProductBins:
    root = build_dir.expanduser().resolve()
    for mode, rel, gui_name, cli_name in _CANDIDATES:
        exe = _existing(root / rel)
        if exe:
            return ProductBins(mode, exe, exe, gui_name=gui_name, cli_name=cli_name, headless_arg="--contributions")
    tried = "、".join(rel for _, rel, _, _ in _CANDIDATES)
    raise FileNotFoundError(f"未找到产品二进制：{root}（已查 {tried}）")


def shell_exports(bins: ProductBins) -> str:
    values = {
        "PRODUCT_MODE": bins.mode,
        "GUI_BIN": bins.gui_bin,
        "CLI_BIN": bins.cli_bin,
        "GUI_NAME": bins.gui_name,
        "CLI_NAME": bins.cli_name,
        "HEADLESS_ARG": bins.headless_arg,
    }
    return "\n".join(f"export {key}={shlex.quote(value)}" for key, value in values.items())


def main() -> int:
    parser = argparse.ArgumentParser(add_help=True)
    sub = parser.add_subparsers(dest="command", required=True)
    discover = sub.add_parser("detect", help="探测构建目录里的产品二进制")
    discover.add_argument("--build-dir", type=Path, required=True, help="构建目录")
    discover.add_argument("--format", choices=("sh", "json"), default="sh", help="输出格式，默认 sh")
    args = parser.parse_args()

    try:
        bins = detect(args.build_dir)
    except FileNotFoundError as exc:
        print(f"[product-bins] {exc}", file=sys.stderr)
        return 1

    if args.format == "json":
        print(json.dumps(asdict(bins), ensure_ascii=False))
    else:
        print(shell_exports(bins))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
