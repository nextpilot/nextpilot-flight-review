"""构建配置矩阵 —— 本地 ``psc build`` 与 CI 构建参数的唯一真源。

每个 config 是一组 CMake/Ninja 参数。本地 psc build 从这里取，CI 的
build-and-test.yml 里同名字段的取值与这里一一对应（见每行注明的 workflow 出处）；
改构建参数只动这一处，避免"本地能过、CI 红"的参数漂移。

对齐真源（不是发明参数）：
- Release / Debug：build-and-test.yml 的 matrix.build_type 与 -DCMAKE_BUILD_TYPE
- workbench：PS_WORKBENCH_ONLY=ON（CMakeLists.txt 的 option 定义）
- clang：CMAKE compiler 切 clang，构建类型 Release
- asan：复刻 build-and-test.yml test-sanitizers 腿的 SAN flag 组合

语言说明：纯 Python + stdlib dataclasses，无 C++ 对位概念、无三方底座，
故无需豁免注释。
"""

from __future__ import annotations

from dataclasses import dataclass, field

# 与 build-and-test.yml test-sanitizers 腿的 SAN 变量逐字一致。
SAN_FLAGS = "-fsanitize=address,undefined -fno-sanitize=vptr -fno-omit-frame-pointer"
SAN_LINK_FLAGS = "-fsanitize=address,undefined"

DEFAULT_CONFIG = "release"


@dataclass(frozen=True)
class BuildConfig:
    """一个构建配置对应的完整参数。

    build_type   传给 -DCMAKE_BUILD_TYPE
    defines      额外的 -D 定义（不含 CMAKE_BUILD_TYPE）
    env          注入的环境变量（如 clang 的 CC/CXX）
    note         一句话说明，进 ``psc build --list``
    """

    name: str
    build_type: str
    defines: tuple[str, ...] = field(default_factory=tuple)
    env: dict[str, str] = field(default_factory=dict)
    note: str = ""


def _configs() -> dict[str, BuildConfig]:
    return {
        c.name: c
        for c in (
            BuildConfig(
                name="release",
                build_type="Release",
                note="默认；对应 CI matrix.build_type=Release",
            ),
            BuildConfig(
                name="debug",
                build_type="Debug",
                note="对应 CI matrix.build_type=Debug",
            ),
            BuildConfig(
                name="workbench",
                build_type="Debug",
                defines=("-DPS_WORKBENCH_ONLY=ON",),
                note="只编工作台最小闭包；对应 CI workbench-only 腿",
            ),
            BuildConfig(
                name="clang",
                build_type="Release",
                env={"CC": "clang", "CXX": "clang++"},
                note="切 clang 编译器；对应 CI macOS/Windows 跨编译器 gates 的意图",
            ),
            BuildConfig(
                name="asan",
                build_type="Release",
                defines=(
                    # PS_BUILD_TESTS 由 engine 的 tests 参数统一注入，此处不重复。
                    f"-DCMAKE_C_FLAGS={SAN_FLAGS}",
                    f"-DCMAKE_CXX_FLAGS={SAN_FLAGS}",
                    f"-DCMAKE_EXE_LINKER_FLAGS={SAN_LINK_FLAGS}",
                    f"-DCMAKE_SHARED_LINKER_FLAGS={SAN_LINK_FLAGS}",
                ),
                note="ASan+UBSan；逐字复刻 CI test-sanitizers 腿的 SAN flag",
            ),
        )
    }


CONFIGS: dict[str, BuildConfig] = _configs()


def get(name: str | None) -> BuildConfig:
    """按名字取配置；None/空取默认，未知名报错（fail loud，不猜）。"""
    key = (name or DEFAULT_CONFIG).strip().lower()
    if key not in CONFIGS:
        raise ValueError(f"未知构建配置 {name!r}；可选：{' / '.join(CONFIGS)}")
    return CONFIGS[key]


def names() -> tuple[str, ...]:
    return tuple(CONFIGS)
