"""结论怎么呈现：体检记录的判定、文本表、``--json`` 与失败项的修法。

判定口径就是组件自己的 ``resolve()``（与 ``psc doctor`` 同一份），这里只负责摆格式；
修法由组件 ``install_hint()`` 回答，本模块不写任何工具私有的提示。
"""

from __future__ import annotations

from pathlib import Path

from .core import ToolRegistry, in_report_order
from .manifest import DepsManifest

# ---------- doctor：逐项 resolve、渲染、判定 ----------


def check_rows(m: DepsManifest, root: Path, only: str | None = None) -> tuple[list[dict], bool]:
    """逐项体检，返回 (records, all_ok)。record 的字段就是 --json 的输出（含落点 path）。"""
    tools = ToolRegistry.get_tools(m, root)
    picks = in_report_order(tools.values())
    if only:
        if only in tools:
            picks = [t for t in picks if t is tools[only]]
        else:
            names = {t.get_row_key() for t in picks}
            if only not in names:
                raise RuntimeError(f"未知组件 {only}（可选：{'/'.join(tools)} 或 {'/'.join(sorted(names))}）")
            picks = [t for t in picks if t.get_row_key() == only]
    rows = [t.resolve() for t in picks]
    return rows, all(r["ok"] for r in rows)


def render_table(rows: list[dict]) -> str:
    """把体检记录渲染成对齐文本表。"""
    lines = ["  {:<8} {:<10} {:<12} {:<10} {}".format("工具", "实测", "要求", "来源", "结果")]
    for r in rows:
        lines.append(
            "  {:<8} {:<10} {:<12} {:<10} {}".format(
                r["tool"], r["actual"], r["require"], r["source"], "✓" if r["ok"] else "✗"
            )
        )
    return "\n".join(lines)


def render_detail(m: DepsManifest, root: Path, rows: list[dict]) -> str:
    """doctor 的文本版：一张表 + 各组件自己的明细块 + 落点 + 失败项的修法。

    修法由组件自己的 ``install_hint()`` 回答，这里只负责摆位置。
    """
    tools = ToolRegistry.get_tools(m, root)
    lines = [render_table(rows), ""]
    for t in in_report_order(tools.values()):
        row = next((r for r in rows if r["tool"] == t.get_row_key()), None)
        if row:
            lines += t.render_rows(row)
    if lines[-1] != "":
        lines.append("")
    lines.append("  落点：")
    for r in rows:
        fallback = "（未找到）" if not r["ok"] else "（不适用）"
        lines.append("    {:<8} {:<10} {}".format(r["tool"], f"({r['source']})", r["path"] or fallback))
    bad = [r for r in rows if not r["ok"]]
    if bad:
        lines += ["", "  修法："]
        for r in bad:
            name = r["tool"]
            lines.append(f"    {name:<8} {tools[name].install_hint() if name in tools else f'psc install {name}'}")
    return "\n".join(lines)


def report(m: DepsManifest, root: Path) -> None:
    """打印体检表；有红项就抛错（安装收尾的最后一道）。"""
    rows, ok = check_rows(m, root)
    print(render_table(rows))
    if not ok:
        raise RuntimeError("体检未过：按上方提示补齐后重跑 install")


def get_error_hint(msg: str) -> str:
    """按错误类别给下一步动作；匹配不上就不加戏。"""
    hints = (
        ("缺版本清单", "检查仓库根 toolchain.json 是否被删或未检出"),
        ("sha256 不符", "包内容与清单不符：先确认镜像是否被替换；自己升级过版本就加 --write 重建哈希"),
        ("下载失败", "所有镜像与直连都不可用：检查网络/代理，或按提示手动下载后重跑"),
        ("另一个 psc", "等它结束；确认无进程后删 <root>/.ps-setup.lock"),
    )
    for key, hint in hints:
        if key in msg:
            return hint
    return ""
