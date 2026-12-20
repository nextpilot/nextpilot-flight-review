"""git：可执行文件定位与仓库 hooks 接线（core.hooksPath）。"""

from __future__ import annotations

import argparse
import os
import sys
from pathlib import Path

# tools/ 进 sys.path：脚本方式直跑与 psc 按包名加载都能 import 底座。
if __package__ in (None, ""):
    sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from runtime import log, proc  # noqa: E402
from runtime.env import (  # noqa: E402
    PLATFORM,  # noqa: E402
    REPO,  # noqa: E402
    find_command,  # noqa: E402
)
from runtime.git import git  # noqa: E402
from runtime.toolchain import (  # noqa: E402
    DownloadSources,  # noqa: E402
    ToolBase,  # noqa: E402
)


class GitTool(ToolBase):
    """git：二进制 + 仓库 hooks 配置，git 的知识只在这一个类里。

    排在 ``vcs`` 阶段（全量 install 的第一段：hooks 与后续下载都靠它），
    不体检（category 留空）：缺 git 时直接给指引，而不是让整轮体检红掉。
    """

    name = "git"
    stage = "vcs"  # 全量 install 的第一段：缺它后面什么都干不了
    download_sources = DownloadSources(urls={})

    #: PATH 之外 git 的常见落点，按平台分（``${VAR}`` 由 ``os.path.expandvars`` 展开，
    #: 缺变量就跳过）。Windows 装完默认不进当前 shell 的 PATH；POSIX 只用标准前缀兜底。
    HOMES_WINDOWS = (
        "${ProgramFiles}/Git/cmd",
        "${ProgramFiles}/Git/bin",
        "${ProgramFiles(x86)}/Git/cmd",
        "${LocalAppData}/Programs/Git/cmd",
        "${UserProfile}/scoop/apps/git/current/cmd",
    )
    HOMES_POSIX = ("/usr/bin", "/usr/local/bin", "/opt/homebrew/bin")

    @classmethod
    def candidate_dirs(cls) -> list[Path]:
        """展开后的候选目录：变量不存在的条目直接跳过，不留下 ``${...}/git`` 这种假路径。"""
        homes = cls.HOMES_WINDOWS if PLATFORM.is_windows else cls.HOMES_POSIX
        out: list[Path] = []
        for raw in homes:
            expanded = os.path.expandvars(raw)
            if "${" in expanded or "%" in expanded:
                continue
            out.append(Path(expanded))
        return out

    def find_candidates(self) -> list[Path]:
        """PATH 之外本机已装好的 git（Windows 最常见的一类）。"""
        name = f"git{PLATFORM.exe_suffix}"
        return [base / name for base in self.candidate_dirs()]

    def path_entries(self) -> list[Path]:
        """扫到的 git 目录登记进注册表：``env.sh`` 与 ``runtime.git.exe()`` 都从这里取。

        已在 PATH 上的系统安装不登记——那种情况下 ``find_executable`` 的来源是 system，
        不需要再往 PATH 前面塞一条。
        """
        found, source = self.find_executable()
        return [Path(found).parent] if found and source == "scan" else []

    def repair(self) -> None:
        """装完把仓库 core.hooksPath 指到 .githooks（幂等，非工作树自动跳过）。"""
        GitTool.mount_hooks()

    def detect_version(self, root: Path | None = None) -> str | None:
        exe, _ = self.find_executable()
        return proc.parse_version_output([exe, "--version"], r"git version (\S+)") if exe else None

    @staticmethod
    def is_hooks_installed() -> tuple[bool, str]:
        """core.hooksPath 指向本仓库 .githooks 且 hook 可执行。"""
        inside = git(REPO.root, "rev-parse", "--is-inside-work-tree").stdout.strip() == "true"
        if not inside or not REPO.githooks.is_dir():
            return True, "skipped"  # 非工作树跳过（不报错），对齐 bash
        cur = git(REPO.root, "config", "--get", "core.hooksPath").stdout.strip()
        if not cur:
            return False, "未设置"
        cur_abs = Path(os.path.abspath(os.path.join(REPO.root, cur) if not os.path.isabs(cur) else cur))
        want = REPO.githooks.resolve()
        ok = (
            cur_abs.resolve() == want
            and (REPO.githooks / "pre-commit").is_file()
            and (REPO.githooks / "pre-push").is_file()
        )
        return ok, cur

    @staticmethod
    def is_worktree() -> bool:
        """判断仓库根是否在 git 工作树内（挂载 hooks 的前置条件）。"""
        return git(REPO.root, "rev-parse", "--is-inside-work-tree").stdout.strip() == "true"

    @staticmethod
    def mount_hooks() -> bool:
        """把 core.hooksPath 指向仓库 .githooks，并保证 hook 可执行。"""
        if not REPO.git.exists() and not GitTool.is_worktree():
            log.info("非 Git 工作树，跳过 Git hooks 安装")
            return True
        if not REPO.githooks.is_dir():
            log.info("未发现 .githooks（独立环境安装），跳过 Git hooks 安装")
            return True
        for h in ("pre-commit", "pre-push"):
            if not (REPO.githooks / h).is_file():
                raise RuntimeError(f"缺 hook 文件：{REPO.githooks / h}")
        r = git(REPO.root, "config", "--local", "core.hooksPath", ".githooks")
        if r.returncode != 0:
            raise RuntimeError(f"git config core.hooksPath 设置失败：{r.stderr.strip()}")
        (REPO.githooks / "pre-commit").chmod(0o755)
        (REPO.githooks / "pre-push").chmod(0o755)
        log.info("已注册 Git hooks：core.hooksPath=.githooks")
        return True

    def install(self) -> None:
        """缺 git 时按平台给安装指引；仅 Linux 有免密 sudo 时才代装。"""
        if find_command("git"):
            return
        if PLATFORM.is_windows:
            raise RuntimeError(
                "缺 git：winget install --id Git.Git 安装后重跑，或 https://git-scm.com/download/win 手动下载"
            )
        if not find_command("sudo") or proc.run(["sudo", "-n", "true"]).returncode != 0:
            raise RuntimeError("缺 git 且无免密 sudo，先执行后重跑：sudo apt-get install -y git")
        r = proc.run(["sudo", "-n", "apt-get", "install", "-y", "-qq", "git"])
        if r.returncode != 0:
            raise RuntimeError("git 安装失败，请手动执行：sudo apt-get install -y git")

    def check(self) -> dict:
        """git-hook 这一行：hooks 是否指向本仓库 .githooks。字段形状只在本类定义。"""
        ok, cur = self.is_hooks_installed()
        return {"tool": self.get_row_key(), "require": ".githooks", "actual": cur, "source": "local", "ok": ok}

    def resolve(self, override: str = "") -> dict:
        """git-hook 的解析记录：没有落点路径，其余与体检行一致（hook 无覆盖概念）。"""
        rec = self.check()
        rec["path"] = ""
        return rec

    @staticmethod
    def ensure_hooks(messages: list[str]) -> tuple[bool, str, str]:
        """Git hooks 必须在位：缺就挂一次，再复查；仍缺只记消息，不改变整体结论。"""
        ok, cur = GitTool.is_hooks_installed()
        action = "already"
        if not ok:
            try:
                GitTool.mount_hooks()
                action = "mounted"
            except Exception as e:
                messages.append(f"Git hooks 挂载失败：{e}")
            ok, cur = GitTool.is_hooks_installed()
        if not ok:
            messages.append("Git hooks 仍未就位（psc repair）")
        return ok, cur, action

    #: git 的体检行是 hooks 而不是版本，所以要显式声明"我也出一行"，行名也叫 git-hook。
    reports_row = True
    row_key = "git-hook"
    prepare_key = "git_hook"
    prepare_default = {"ok": False, "actual": "", "action": ""}
    prepare_gate = True
    #: git 在 PATH 上是前提，扫到的其它 git 不该顶掉用户的（也不该被前置）。
    scan_on_path = False

    def prepare(self, row: dict, args: argparse.Namespace, messages: list[str], warnings: list[str]) -> dict:
        """configure 期的 hooks 结论：缺就挂一次，挂不上只记消息。"""
        ok, cur, action = self.ensure_hooks(messages)
        return {"ok": ok, "actual": cur, "action": action}


if __name__ == "__main__":
    raise SystemExit(GitTool.main())
