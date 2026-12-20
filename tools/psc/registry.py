"""一级命令注册表 —— psc help 与分发的唯一真源。

新增一个一级命令 = 在这里加一条 Command；``psc --help`` 自动多一项，
顶层 parser 也自动认这个动词。命令的真实动作放在 commands/ 下，
注册表只持名字、说明、用法、目标阶段与实现入口的引用。

对齐 git 的接口哲学：一级即动词、模式用 flag、help 一处生成。
命令名不做深层嵌套；``check`` 占门禁、``doctor`` 占工具链体检（避开重名）。
"""

from __future__ import annotations

from collections.abc import Callable
from dataclasses import dataclass, field


@dataclass(frozen=True)
class Command:
    """一条一级命令的元数据。

    name       动词名，用户敲的词
    summary    一行说明，进 ``psc --help``
    usage      带参数的用法示例，进 ``psc help <name>``
    detail     命令级 help 正文（多行）
    handler    实现入口 ``(argv: list[str], repo_root: Path) -> int``
    hidden     True 时不进 ``psc --help``（内部接口，如 prepare）
    phase      实现阶段：1 = 本 Phase 已可用；3/4 = 后续期，调用给出提示
    flags      该命令支持的 flag 摘要，进命令级 help
    """

    name: str
    summary: str
    usage: str
    detail: str
    handler: Callable[..., int] | None = None
    hidden: bool = False
    phase: int = 1
    flags: tuple[str, ...] = field(default_factory=tuple)


def _build() -> dict[str, Command]:
    # 延迟 import：commands 模块在注册时才定型，避免包 import 环。
    # 每个一级命令直接指向自己的门面模块（每命令一文件，无集中映射中间层）。
    from .commands import (
        build as build_cmd,
    )
    from .commands import (
        check as check_cmd,
    )
    from .commands import (
        doctor as doctor_cmd,
    )
    from .commands import (
        gen as gen_cmd,
    )
    from .commands import (
        install as install_cmd,
    )
    from .commands import (
        pack as pack_cmd,
    )
    from .commands import (
        prepare as prepare_cmd,
    )
    from .commands import (
        repair as repair_cmd,
    )
    from .commands import (
        uninstall as uninstall_cmd,
    )
    from .commands import (
        update as update_cmd,
    )

    return {
        c.name: c
        for c in (
            Command(
                name="install",
                summary="装工具链组件（不给组件就全量装）",
                usage="psc install [组件…] [--dry-run] [--only 包…]",
                detail=(
                    "装工具链到 ~/.ps-deps。组件：cmake / ninja / ccache / python / rust / "
                    "qt / msvc / git / actionlint / prettier。\n"
                    "不给组件=全量；--dry-run 只列动作不改磁盘。"
                ),
                handler=lambda a, r: install_cmd.run(a, r),
                flags=("--dry-run", "--only 包…", "--skip-system", "--root", "--qt-dir"),
            ),
            Command(
                name="uninstall",
                summary="卸受管组件（all=全部）",
                usage="psc uninstall <组件|all> [--dry-run] [--force]",
                detail="卸 ~/.ps-deps 里的受管组件；不动系统工具与 env 挂载。",
                handler=lambda a, r: uninstall_cmd.run(a, r),
                flags=("--dry-run", "--force", "--root"),
            ),
            Command(
                name="doctor",
                summary="工具链体检：实测 / 要求 / 来源 / 落点 / 修法",
                usage="psc doctor [组件] [--json]",
                detail=(
                    "体检当前工具链（原 setup.py check）。不给组件=全查；--json 机器可读。\n"
                    "注意：门禁体检请用 ``psc check``，本命令只查工具链安装状态。"
                ),
                handler=lambda a, r: doctor_cmd.run(a, r),
                flags=("--json", "--root"),
            ),
            Command(
                name="repair",
                summary="修接线：env 文件 / 薄壳 / git hooks / 终端入口",
                usage="psc repair [--check]",
                detail="重新挂载 env / 薄壳 / hooks / 入口；--check 只比对薄壳不改盘。",
                handler=lambda a, r: repair_cmd.run(a, r),
                flags=("--check", "--root"),
            ),
            Command(
                name="update",
                summary="版本清单：列版本；--update-hashes 重算 sha256",
                usage="psc update [组件…] [--json] [--update-hashes] [--write]",
                detail="读 toolchain.json 列版本；--update-hashes 重算产物 sha256，--write 回写。",
                handler=lambda a, r: update_cmd.run(a, r),
                flags=("--json", "--update-hashes", "--write"),
            ),
            Command(
                name="check",
                summary="门禁：按阶段跑静态守卫 / 格式 / 构建检查",
                usage="psc check [--stage push|ci] [--scope 文件…] [--only 检查器名…] [-- 检查器参数…]",
                detail=(
                    "跑 preflight 门禁（原 preflightcheck.py）。默认全阶段；\n"
                    "--stage push 推前快检，--stage ci 全量；--scope 限定改动文件；\n"
                    "--only 只跑指定检查器（全名 check-xxx 或短名 xxx，可多次）；\n"
                    "单跑时 -- 之后的参数原样透传给该检查器，与直调它等价。"
                ),
                handler=lambda a, r: check_cmd.run(a, r),
                flags=("--stage push|ci", "--scope 文件…", "--only 检查器名…", "-- 检查器参数…"),
            ),
            Command(
                name="build",
                summary="本地统一编译入口（release / debug / clang / asan / workbench）",
                usage="psc build [--config release|debug|clang|asan|workbench]",
                detail=(
                    "按配置跑 configure → build → ctest。配置是单一真源 tools/build/configs.py，\n"
                    "与 CI build-and-test.yml 同名配置参数一一对应。--list 列全部配置。"
                ),
                handler=lambda a, r: build_cmd.run(a, r),
                flags=("--config release|debug|clang|asan|workbench", "--list", "--no-tests", "--root"),
            ),
            Command(
                name="gen",
                summary="代码生成（seed-flights / metadata 等）",
                usage="psc gen <target> [--kind …]",
                detail=(
                    "按目标生成代码或元数据；生成脚本已在 tools/codegen/（seed-flights、\n"
                    "nmea/ubx/mavlink-metadata），统一入口待这些脚本协议一致后接入。"
                ),
                handler=lambda a, r: gen_cmd.run(a, r),
                phase=3,
                flags=("--kind …",),
            ),
            Command(
                name="pack",
                summary="打包（linux / deb / appimage / macos / windows）",
                usage="psc pack [--target linux|deb|appimage|macos|windows]",
                detail="按目标平台打包；不给 --target 用当前平台。脚本在 tools/ 根（pack-*.sh / pack-windows.ps1），统一入口待接入。",
                handler=lambda a, r: pack_cmd.run(a, r),
                phase=4,
                flags=("--target …",),
            ),
            Command(
                name="prepare",
                summary="configure 一次算完（内部接口，configure 门禁调用）",
                usage="psc prepare [--cc CC] [--out DIR] [--no-install]",
                detail="CMake configure 时自动调用的门禁；手工也能跑。",
                handler=lambda a, r: prepare_cmd.run(a, r),
                hidden=True,
                flags=("--cc", "--out", "--no-install"),
            ),
        )
    }


COMMANDS: dict[str, Command] = _build()


def visible_commands() -> list[Command]:
    """``psc --help`` 里列出的命令（隐藏内部接口）。"""
    return [c for c in COMMANDS.values() if not c.hidden]


def get(name: str) -> Command | None:
    return COMMANDS.get(name)
