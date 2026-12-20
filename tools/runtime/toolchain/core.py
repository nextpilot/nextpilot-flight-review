"""组件契约与总表：ToolBase 的六个契约动词（install / uninstall / check / repair /
update / prepare）、声明位、阶段词表与顺序、ToolRegistry（子类即注册表）。

本模块只定义「组件是什么、怎么被发现、按什么顺序跑」；某个工具怎么装不在这里
（``setup/<tool>.py``），怎么被 psc 驱动也不在这里（``director.py``）。
"""

from __future__ import annotations

import argparse
import json
import os
import shutil
import sys
from collections.abc import Iterable
from dataclasses import dataclass
from pathlib import Path
from typing import TYPE_CHECKING

from runtime import env, log
from runtime.env import PLATFORM, REPO, find_command

if TYPE_CHECKING:
    from runtime.command import Command

    from .manifest import DepsManifest

#: 安装阶段序列：从系统包到 SDK，同阶段内按组件名排。
#: 阶段语义是跨组件的顺序约定，组件只声明自己属于哪一段，不写排名。
STAGES = ("system", "vcs", "base", "build", "compiler", "sdk")

#: 体检分组序列：doctor 表的行序，同组按组件名排。
CATEGORIES = ("compiler", "build", "format", "language", "cache", "sdk")


@dataclass(frozen=True)
class DownloadSources:
    """一组下载源声明（kind -> official/mirrors/prefixes）。

    版本、文件名、哈希都不在这里：它们只有 toolchain.json 一处，消费方用
    tool_artifact() 取当前平台那条。类体只声明「从哪下」。
    """

    urls: dict


def in_stage_order(tools: Iterable[ToolBase]) -> list[ToolBase]:
    """参与自动安装的组件：按 ``STAGES`` 排，同阶段按组件名；不适用的平台跳过。"""
    picked = (t for t in tools if t.stage in STAGES and t.is_applicable())
    return sorted(picked, key=lambda t: (STAGES.index(t.stage), t.name))


def in_category_order(tools: Iterable[ToolBase]) -> list[ToolBase]:
    """参与体检的组件：按 ``CATEGORIES`` 排，同组按组件名；category 为空的不体检。"""
    picked = (t for t in tools if t.category in CATEGORIES and t.is_applicable())
    return sorted(picked, key=lambda t: (CATEGORIES.index(t.category), t.name))


def in_report_order(tools: Iterable[ToolBase]) -> list[ToolBase]:
    """体检表的行序：``CATEGORIES`` 分组在前，同组按组件名；只出附加行（``reports_row``）的排最后。"""
    picked = [t for t in tools if t.is_applicable() and (t.category in CATEGORIES or t.reports_row)]
    return sorted(
        picked,
        key=lambda t: (CATEGORIES.index(t.category) if t.category in CATEGORIES else len(CATEGORIES), t.name),
    )


def merge_dicts(base: dict, override: dict) -> dict:
    """深度合并：override 优先，dict 递归合并，其余标量直接覆盖。"""

    out = dict(base)
    for k, v in override.items():
        if isinstance(v, dict) and isinstance(out.get(k), dict):
            out[k] = merge_dicts(out[k], v)
        else:
            out[k] = v
    return out


def collect_sources() -> dict:
    """各组件声明的下载源汇总：同 kind 深度合并，后声明者覆盖前面的同名字段。"""

    sources: dict = {}
    for tool in ToolBase.__subclasses__():
        for kind, cfg in tool.download_sources.urls.items():
            fresh = json.loads(json.dumps(cfg))
            sources[kind] = merge_dicts(sources[kind], fresh) if kind in sources else fresh
    return sources


class ToolBase:
    """组件契约。子类只覆写需要的那几个方法，六个契约动词是必须能跑的：

    ``install`` / ``uninstall`` / ``check`` / ``repair`` / ``update`` / ``prepare``
    —— 由 ``psc install`` 等六个一级命令按 stage 顺序逐个调用，工具自己不需要认识 psc。
    体检结论统一由 ``check()`` 组装，不各写一套判定。
    uninstall 红线：只删 $PS_DEPS_ROOT/toolchain 与 <root>/bin 下自己的链接，
    绝不碰 env.sh / profile 挂载 / 系统组件。"""

    name = ""  # 注册表键 + 探测命令名（python 按平台覆盖 detect_name）
    download_sources = DownloadSources(urls={})  # 每个子类声明自己的下载源
    detect_name = ""  # 探测/判源用的命令名，默认取 name；python 按平台区分（Windows 只有 python.exe）
    #: 体检表的行名；默认与组件名一致（git 报的是 hooks，覆盖成 git-hook）。
    row_key: str = ""
    #: 安装阶段，取 ``STAGES`` 之一（见本模块顶部词表）；空表示不参与自动安装。
    #: 阶段顺序是跨组件的约定，组件只说"我属于哪一段"，不在自己类里写排名。
    stage: str = ""
    #: 体检分组，取 ``CATEGORIES`` 之一（见本模块顶部词表）；空表示不体检（系统组件、git）。
    category: str = ""
    #: 本组件要给门面加的全局开关：(flag, help, 环境变量名)。环境变量名空表示只走命令行。
    #: 门面不写任何工具私有的开关名，谁需要谁声明。
    cli_flags: tuple[tuple[str, str, str], ...] = ()
    #: prepare 结论里的键名；空则用 ``name``。``prepare`` 返回 None 的不进结论。
    prepare_key: str = ""
    #: ``prepare`` 的兜底形状：结论要稳定成 JSON 契约，键少一个 CMake 就 string(JSON) 失败。
    prepare_default: dict = {}
    #: 本组件的 prepare 结论是否参与整体 ok 判定（Qt 缺了就没法 configure，ccache 缺了照样编）。
    prepare_gate: bool = False
    #: 扫描命中（source=scan）时，是否把可执行文件所在目录前置到 PATH；Qt 是 SDK 前缀，不是可执行目录。
    scan_on_path: bool = True
    #: 是否有体检行（git 报的是 hooks 而非版本，故需要显式声明"我也出一行"）。
    reports_row: bool = False
    #: 是否支持只补一部分（pip 包这类）；支持的话 ``install_partial`` 要能用。
    partial: bool = False
    #: 是否出现在 ``psc install`` / ``psc doctor`` 的可选组件清单里；挂载类组件不露面。
    visible: bool = True

    def __init__(self, m: DepsManifest, root: Path):
        self.m = m
        self.root = root
        #: 本组件的家：``<root>/toolchain/<name>``。特殊布局（venv / 多版本 / 子目录）
        #: 由组件自己往 home 下派生，地基不持有任何具体工具的目录。
        self.home = root / "toolchain" / self.name
        #: 受管入口目录：所有组件共用的唯一落点，env 只把这一处无条件前置到 PATH。
        self.bin = root / "bin"
        #: 平台可执行后缀（``.exe`` / 空），拼文件名用。
        self.exe = PLATFORM.exe_suffix

    def find_candidates(self) -> list[Path]:
        """PATH 之外、本机已装好的常见落点（Windows 为主：VS 自带工具多半不在 PATH）。
        默认不扫；各工具按自己的生态覆盖。"""
        return []

    def find_executable(self) -> tuple[str | None, str]:
        """先 PATH（受管入口已在最前），再扫已知安装根；返回 (路径, 来源)。

        Windows 上 VS 自带的 cmake/ninja、scoop/choco 的 ccache 常常没进 PATH，
        用户机器上明明有、门禁却判"缺"并下载一份，纯属浪费——所以扫一遍再判。
        """
        name = self.detect_name or self.name
        found = find_command(name)
        if found:
            return found, env.detect_source(name, self.root)
        for cand in self.find_candidates():
            if cand.is_file():
                return str(cand), "scan"
        return None, "none"

    def detect_version(self, root: Path | None = None) -> str | None:
        """探测版本；root 可覆盖探测根（cmake 探系统版本时传 Path("/")）。"""
        raise NotImplementedError

    def is_applicable(self) -> bool:
        """该组件在当前平台是否有意义：不适用则不体检、也不参与整体 ok 判定。"""
        return True

    def check(self) -> dict:
        """契约动词 ``check``：一条体检记录，字段即 --json 输出。"""
        expr = self.m.get_tool_version(self.name)
        v = self.detect_version()
        ok = self.m.is_version_match(v, expr)
        _, src = self.find_executable() if v else (None, "none")
        return {"tool": self.get_row_key(), "require": expr, "actual": v or "缺", "source": src, "ok": ok}

    def get_row_key(self) -> str:
        """体检行名：``row_key`` 未声明就用组件名。"""
        return self.row_key or self.name

    def get_resolved_path(self) -> str | None:
        """该组件在磁盘上的落点：命令类工具给 find_command/扫描命中的入口，前缀类工具（qt）覆盖本方法。"""
        return self.find_executable()[0]

    def resolve(self, override: str = "") -> dict:
        """一条解析记录 = 体检记录 + 落盘路径。check 子命令 / CMake 门禁共用同一份发现。

        override 是外部显式指定（目前只有 rust 的 RUSTUP_TOOLCHAIN 会用），其余组件忽略；
        谁需要响应覆盖，谁自己覆写本方法，排序不替它改判定。
        """
        rec = self.check()
        rec["path"] = self.get_resolved_path() or ""
        return rec

    def get_env_entries(self, row: dict | None = None) -> dict[str, str]:
        """该组件要往 configure 期环境里加的变量；默认不加，谁有谁覆盖。

        row 是体检记录（check / prepare 用）；装完写注册表时没有 row，传 None 由组件现探测。
        """
        return {}

    # ---------- 注册表：装完写自己那条，接线层只读表 ----------

    def get_artifact_path(self) -> str:
        """落点：可执行文件或前缀目录；只用于注册表展示与排查，不参与判定。"""
        return self.get_resolved_path() or ""

    def path_entries(self) -> list[Path]:
        """要前置到 PATH 的受管目录；系统自带的已在 PATH 上，默认不给。"""
        return []

    def get_env_prepend(self, row: dict | None = None) -> dict[str, list[str]]:
        """要前置到已有变量的片段（CMAKE_PREFIX_PATH / LD_LIBRARY_PATH）；默认没有。

        与 ``get_env_entries`` 的区别：那里是直接赋值，这里是「我的片段 + 用户原来的值」。
        """
        return {}

    def env_pre_script(self) -> str:
        """注入前要先 source 的环境脚本（Windows 编译器要 vcvars）；默认没有。"""
        return ""

    def config_files(self) -> list[Path]:
        """本组件维护的配置文件；卸载只删仍是模板产物的那些。"""
        return []

    def describe(self) -> dict:
        """本组件写进注册表的那一条：落点 + 要注入的变量 + 维护的文件。"""
        row = self.resolve()
        return {
            "source": row.get("source") or "managed",
            "stage": self.stage,
            "artifact": self.get_artifact_path(),
            "path": [str(d) for d in self.path_entries()],
            "env": self.get_env_entries(row),
            "env_prepend": self.get_env_prepend(row),
            "env_pre_script": self.env_pre_script(),
            "config": [str(f) for f in self.config_files()],
        }

    def register(self) -> None:
        """装完/修完写进注册表；没有任何可注入项的组件不必留痕。"""
        from .registry import Registry

        entry = self.describe()
        if not any(entry[k] for k in ("artifact", "path", "env", "env_prepend", "env_pre_script", "config")):
            log.info(f"{self.name}：没有可登记的落点，跳过注册表")
            return
        Registry(self.root).write(self.name, entry)

    def unregister(self) -> None:
        """卸完把自己那条删掉：实体删成功后才调用，表与现场方向一致。"""
        from .registry import Registry

        Registry(self.root).drop(self.name)

    def install_and_register(self) -> None:
        """装 + 登记 + 收尾：装的分支再多（下载 / 沿用本机已有），登记与修复只有这一处。"""
        self.install()
        self.register()
        self.repair()

    def uninstall_and_unregister(self) -> None:
        """卸 + 注销：实体删成功才删条目，宁可多留一条也不留表里没有的孤岛。"""
        self.uninstall()
        self.unregister()

    def verify(self) -> list[str]:
        """本组件产物是否与清单一致；返回不一致项，空表示一致（repair --check 用）。"""
        return []

    def mount(self) -> None:
        """挂载动作：把自己的入口写进用户配置（终端 / 编辑器 / shell 启动文件）。"""
        return None

    def install_hint(self) -> str:
        """缺了怎么补：默认就是本内核的 install 子命令，特殊工具覆盖。"""
        return f"psc install {self.name}"

    def install(self) -> None:
        """契约动词 ``install``：子类实现安装；系统组件（gcc）不支持自动装。"""
        raise NotImplementedError(f"{self.name} 无自动安装")

    def repair(self) -> None:
        """契约动词 ``repair``：重新接线（写配置、挂 hooks、重生成入口壳）；默认没有。

        重写了本方法的组件会进 ``psc repair`` 的收尾表，也随 ``install`` 立即执行一次。
        """
        return None

    def update(self) -> None:
        """契约动词 ``update``：把本组件升到清单版本；默认就是重装一遍。

        需要保留现场数据（python 的 site-packages、qt 的 Kit）的组件自己覆写。
        """
        self.install_and_register()

    def install_partial(self, items: list[str]) -> None:
        """只补一部分（``partial`` 为真的组件才被问）；其余组件不支持。"""
        raise RuntimeError(f"{self.name} 不支持只补部分")

    def prepare(self, row: dict, args: argparse.Namespace, messages: list[str], warnings: list[str]) -> dict | None:
        """契约动词 ``prepare``：configure 期本组件自己那一段结论（形状由本组件定）；默认没有。"""
        return None

    def render_rows(self, row: dict) -> list[str]:
        """``check`` 文本版里本组件的附加明细行；默认没有。"""
        return []

    def uninstall(self) -> None:
        """删本组件装出来的东西；默认删 ``self.home``，落点在别处（bin 入口等）的组件覆盖。"""
        self._remove([self.home])

    def _remove(self, paths: list[Path]) -> None:
        """校验所有路径都在环境根内再删，防软链逃逸误删系统文件。"""
        root = Path(os.path.abspath(self.root))
        for p in paths:
            # 用 abspath（不解析软链）：bin/ 下指向系统工具的软链删除本身安全；
            # 若 toolchain 子目录被换成逃逸软链，rmtree 会拒绝符号链接，同样安全。
            if not Path(os.path.abspath(p)).is_relative_to(root):
                raise RuntimeError(f"卸载拒绝：{p} 不在环境根 {root} 下（红线）")
        for p in paths:
            if p.is_symlink() or p.is_file():
                p.unlink(missing_ok=True)
                log.info(f"已删除 {p}")
            elif p.is_dir():
                shutil.rmtree(p, ignore_errors=True)
                log.info(f"已删除 {p}/")

    # ---------- 按契约就能跑：单文件入口与私有开关 ----------

    @classmethod
    def get_all_flags(cls) -> list[tuple[str, str, str]]:
        """全体组件自述的私有开关（flag / 说明 / 写入的环境变量）。

        命令类的 ``configure`` 用它挂参数：组件声明了就能在 ``psc … --help`` 里查到，
        新组件的私有开关不必改任何命令类，也不必改本方法。
        """
        seen: dict[str, tuple[str, str, str]] = {}
        for sub in cls.__subclasses__():
            for flag, text, envar in getattr(sub, "cli_flags", ()):
                seen.setdefault(flag, (flag, text, envar))
        return list(seen.values())

    @classmethod
    def get_verb_commands(cls) -> dict[str, type[Command]]:
        """契约动词 → 命令类：命令类自己声明 ``verb``，这里只做反查，不维护动词表。"""
        from runtime.command import Command

        found: dict[str, type[Command]] = {}
        for command in Command.registry.values():
            verb = getattr(command, "verb", "")
            if isinstance(verb, str) and verb:
                found[verb] = command
        return found

    @classmethod
    def help_text(cls, commands: dict[str, type[Command]] | None = None) -> str:
        """单文件直跑的三段 help：组件声明 / 每个契约动词对应哪条命令 / 本组件私有参数。"""
        commands = cls.get_verb_commands() if commands is None else commands
        lines = [f"{cls.name} —— 组件（stage={cls.stage or '无'}，category={cls.category or '无'}）", "", "契约动词："]
        for verb, command in commands.items():
            where = (
                f"等价 psc {command.name} {cls.name}"
                if getattr(command, "scoped", False)
                else f"全局，等价 psc {command.name}"
            )
            lines.append(f"  {verb:<10} {where}")
        lines += ["", "本组件私有参数（psc 各命令的 --help 里同样查得到）："]
        lines += [f"  {flag:<14} {text}" for flag, text, _env in cls.cli_flags] or ["  （无）"]
        return "\n".join(lines)

    @classmethod
    def main(cls, argv: list[str] | None = None) -> int:
        """单文件入口：``get_python tools/setup/<组件>.py <动词> [参数]``。

        与 ``psc <命令>`` 是同一份实现——按动词反查出同一个命令类，把组件名代进去，
        参数与行为只有那一份；不给动词或 ``--help`` 打三段 help。
        """
        env.apply_utf8_streams()  # Windows 控制台先切 UTF-8，否则中文 help 直接报错
        argv = list(sys.argv[1:] if argv is None else argv)
        cls._load_commands()
        commands = cls.get_verb_commands()
        if not argv or argv[0] in ("-h", "--help"):
            print(cls.help_text(commands))
            return 0 if argv else 2
        verb, rest = argv[0], argv[1:]
        command = commands.get(verb)
        if command is None:
            print(f"[psc] 未知动词 {verb}；可用：{' / '.join(commands)}（--help 看说明）", file=sys.stderr)
            return 2
        payload = [cls.name, *rest] if getattr(command, "scoped", False) else rest
        return int(command().run(payload, REPO.root))

    @classmethod
    def _load_commands(cls) -> None:
        """单文件直跑时 import 一次契约动词：六个命令类随 import 进 ``Command.registry``。

        契约动词住在 ``runtime.toolchain.commands``（契约层，不进 psc 的目录扫描面），
        单跑组件时同样要显式 import 一次才能反查到命令类。
        """
        import importlib

        importlib.import_module("runtime.toolchain.commands")


class ToolRegistry:
    """全体组件的注册表：装配实例、按目录发现组件。单个组件只管自己的事，不在这里。"""

    #: 发现时跳过的骨架文件：它们是域自己的骨架，不是组件。
    SKIP = frozenset({"__init__.py"})

    @staticmethod
    def load(directory: Path) -> list:
        """按模板发现：把目录下的 py import 一遍，继承 ``ToolBase`` 的类自动进表。

        判据就是"按模板写"：一个文件定义一个 ``ToolBase`` 子类即可被发现，
        不维护名单、不改门面，和 ci 域「继承 CheckerBase 即被门禁发现」同一套机制。
        """
        from runtime.discovery import load_all

        return load_all(directory.parent, f"{directory.name}/*.py", set(ToolRegistry.SKIP))

    @staticmethod
    def get_tools(m: DepsManifest, root: Path) -> dict[str, ToolBase]:
        """全部直接子类即注册表：新增组件只写一个 class，不必再维护名单。"""
        return {t.name: t(m, root) for t in ToolBase.__subclasses__()}
