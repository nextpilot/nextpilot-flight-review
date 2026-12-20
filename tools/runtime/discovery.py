"""把 tools 下的脚本 import 一遍，让模板类的 ``__init_subclass__`` 完成注册。

Python 的注册就是 import：类继承模板类的那一刻，模板类就把子类收进注册表。
所以"发现"= 把候选文件 import 一遍，读 ``Command.registry`` / ``CheckerBase.registry``。

为什么不用 ast 读源码：源码形态与运行形态是两套判断，混入、多层继承、装饰器、
动态生成的类都读不出来，守卫和运行时还会各自漂移成两份口径。

文件名带 ``-`` 的脚本（``check-doc-links.py``）不是合法模块名，这里用
``importlib.util.spec_from_file_location`` 按路径加载，模块名由相对路径合成
（``-`` 换成 ``_``），``__init__.py`` / ``__main__.py`` 仍按真实包名登记，
脚本里的相对导入照常工作。
"""

from __future__ import annotations

import importlib.util
import re
import sys
from dataclasses import dataclass
from pathlib import Path
from types import ModuleType


@dataclass(frozen=True)
class LoadProblem:
    """一个加载失败的脚本：注册表缺它的类，门禁要把这件事说出来。"""

    path: Path
    error: str


def module_name(path: Path, root: Path) -> str:
    """相对 ``root`` 的模块名：``tools/ci/check-doc-links.py`` → ``ci.check_doc_links``。"""
    parts = list(path.relative_to(root).with_suffix("").parts)
    if parts and parts[-1] == "__init__":
        parts.pop()
    return ".".join(re.sub(r"[^0-9A-Za-z_]", "_", part) for part in parts)


_LOADED: dict[Path, ModuleType] = {}


def load(path: Path, root: Path) -> ModuleType:
    """按文件 import 一个模块（同一文件已加载过则复用，不论当初用的什么模块名）。

    同一个脚本可能被两处以不同模块名加载（``ci.check_doc_links`` 与 ``check_doc_links``）：
    各自 import 一遍会造出两个类对象，模板类的注册表就会来回覆盖、命令身份对不上。
    身份按文件算，一个文件只执行一次。
    """
    path = path.resolve()
    existing = _LOADED.get(path)
    if existing is not None:
        return existing
    name = module_name(path, root)
    loaded = sys.modules.get(name)
    if loaded is not None and getattr(loaded, "__file__", None):
        if Path(str(loaded.__file__)).resolve() == path:
            _LOADED[path] = loaded
            return loaded
    spec = importlib.util.spec_from_file_location(name, path)
    if spec is None or spec.loader is None:
        raise ImportError(f"无法按文件加载 {path}")
    module = importlib.util.module_from_spec(spec)
    sys.modules[name] = module
    try:
        spec.loader.exec_module(module)
    except BaseException:
        sys.modules.pop(name, None)
        raise
    _LOADED[path] = module
    return module


def load_all(root: Path, pattern: str, skip: set[str]) -> list[LoadProblem]:
    """import ``root`` 下匹配 ``pattern`` 的模块；单个失败只登记，不中断其余模块。"""
    if str(root) not in sys.path:
        sys.path.insert(0, str(root))
    problems: list[LoadProblem] = []
    for path in sorted(root.rglob(pattern)):
        rel = path.relative_to(root)
        if any(part in skip for part in rel.parts):
            continue
        if path.name in skip:
            continue
        try:
            load(path, root)
        except Exception as exc:  # 语法错 / 依赖缺：登记后继续，别让整张表消失
            problems.append(LoadProblem(path, f"{type(exc).__name__}: {exc}"))
        except SystemExit as exc:  # 脚本在 import 期自退（raise SystemExit）：只登记它，不带走整条命令表
            problems.append(LoadProblem(path, f"SystemExit({exc.code})：脚本在 import 期就退出了"))
    return problems


def owner_file(cls: type) -> Path | None:
    """类定义所在文件 —— 注册表据此回填文件名，不用再存一份模块名。"""
    module = sys.modules.get(cls.__module__)
    file = getattr(module, "__file__", None)
    return Path(str(file)).resolve() if file else None
