"""py / sh 双实现对照：同一仓库、同一参数、同一 cwd，比较返回码与可读输出。

Shell 侧优先用 Git Bash（Windows 的 WSL 环境变量与 Git Bash 不同，不用于对拍）；
不存在 bash 时跳过。旧 .sh 是临时回退，删除后本测试应一并删除。
"""

from __future__ import annotations

import os
import re
import shlex
import shutil
import subprocess
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
CI = ROOT / "tools/ci"
ANSI = re.compile(r"\x1b\[[0-9;]*m")
sys.path.insert(0, str(CI))
import check_runtime as env  # noqa: E402


def git_bash() -> str | None:
    if os.name != "nt":
        return shutil.which("bash")
    candidates = [
        os.environ.get("GIT_BASH", ""),
        r"C:\Program Files\Git\bin\bash.exe",
        r"C:\Program Files\Git\usr\bin\bash.exe",
    ]
    for candidate in candidates:
        if candidate and Path(candidate).is_file():
            return candidate
    return None


def clean(text: str) -> str:
    lines = []
    for line in text.splitlines():
        line = ANSI.sub("", line).rstrip()
        if line.startswith("wsl:"):
            continue
        if line:
            lines.append(line)
    return "\n".join(lines)


def norm_path(value: str) -> str:
    value = value.replace("\\", "/").lower()
    if value.startswith("/c/"):
        value = "c:/" + value[3:]
    return value.removesuffix(".exe")


def format_tools_available() -> bool:
    return bool(shutil.which("ruff") and (shutil.which("prettier") or shutil.which("npx")))


def base_ref() -> str | None:
    for ref in (os.environ.get("GITHUB_BASE_SHA", ""), "origin/main", "HEAD~1"):
        if not ref:
            continue
        probe = subprocess.run(
            ["git", "rev-parse", "--verify", "--quiet", f"{ref}^{{commit}}"],
            cwd=ROOT,
            capture_output=True,
            text=True,
            encoding="utf-8",
            errors="replace",
            check=False,
        )
        if probe.returncode == 0:
            return ref
    return None


def run(cmd: list[str], bash: str | None = None) -> subprocess.CompletedProcess:
    if bash:
        cmd = [bash, "-lc", " ".join(shlex.quote(item) for item in cmd)]
    env = os.environ.copy()
    env.setdefault("PYTHONUTF8", "1")
    env.setdefault("PYTHONIOENCODING", "utf-8")
    return subprocess.run(
        cmd,
        cwd=ROOT,
        capture_output=True,
        text=True,
        encoding="utf-8",
        errors="replace",
        env=env,
        check=False,
    )


class ParityTest(unittest.TestCase):
    bash: str = ""

    @classmethod
    def setUpClass(cls):
        bash = git_bash()
        if not bash:
            raise unittest.SkipTest("找不到 Git Bash / bash，跳过 sh 对拍")
        cls.bash = bash
        if not (CI / "check-licenses.sh").is_file():
            raise unittest.SkipTest("旧 .sh 已删除，对拍集随之失效")

    def assert_same(self, py_args: list[str], sh_args: list[str]):
        py = run([sys.executable, *py_args])
        sh = run([self.bash, *sh_args])
        self.assertEqual(
            py.returncode,
            sh.returncode,
            f"返回码不同\npy:\n{clean(py.stdout + py.stderr)}\nsh:\n{clean(sh.stdout + sh.stderr)}",
        )
        self.assertEqual(clean(py.stdout + py.stderr), clean(sh.stdout + sh.stderr))

    def test_check_licenses(self):
        self.assert_same([str(CI / "check-licenses.py")], ["tools/ci/check-licenses.sh"])

    def test_workbench_guard(self):
        self.assert_same([str(CI / "check-workbench-guard.py")], ["tools/ci/workbench-guard.sh"])

    def test_vendoring_lua(self):
        self.assert_same(
            [str(CI / "check-vendoring.py"), "--check", "--lib", "lua"],
            ["tools/ci/check-vendoring.sh", "--check", "--lib", "lua"],
        )

    def test_format_python_check(self):
        if not format_tools_available():
            self.skipTest("ruff / prettier 未安装，跳过格式对拍")
        base = base_ref()
        if not base:
            self.skipTest("仓库没有可用的上一提交，跳过格式对拍")
        py = run([sys.executable, str(CI / "check-format.py"), "--check", base, "--only", "py"])
        sh = run([self.bash, "tools/ci/format.sh", "--check", base, "--only", "py"])
        self.assertEqual(py.returncode, sh.returncode)
        self.assertEqual(clean(py.stdout + py.stderr), clean(sh.stdout + sh.stderr))

    def test_local_preflight_summary(self):
        if not format_tools_available():
            self.skipTest("ruff / prettier 未安装，跳过 preflight 对拍")
        base = base_ref()
        if not base:
            self.skipTest("仓库没有可用的上一提交，跳过 preflight 对拍")
        py = run([sys.executable, str(CI / "preflightcheck.py"), "--scope", base])
        sh = run([self.bash, "tools/ci/local-preflight.sh", "--base", base])
        self.assertEqual(py.returncode, sh.returncode)
        self.assertIn("FAIL=0", clean(py.stdout + py.stderr))
        self.assertIn("FAIL=0", clean(sh.stdout + sh.stderr))

    def test_env_values(self):
        script = (
            ". tools/ci/ps-env.sh; "
            "printf 'platform=%s\\n' \"$(ps_platform)\"; "
            "printf 'deps_root=%s\\n' \"$(ps_deps_root)\"; "
            "printf 'jobs=%s\\n' \"$(ps_jobs)\"; "
            "printf 'python=%s\\n' \"$(ps_python || true)\"; "
            "printf 'ruff=%s\\n' \"$(ps_ruff || true)\"; "
            "printf 'clang_format=%s\\n' \"$(ps_clang_format || true)\"; "
            "printf 'git_clang_format=%s\\n' \"$(ps_git_clang_format || true)\"; "
            "printf 'shellcheck=%s\\n' \"$(ps_shellcheck || true)\""
        )
        out = subprocess.run(
            [self.bash, "-lc", script],
            cwd=ROOT,
            capture_output=True,
            text=True,
            encoding="utf-8",
            errors="replace",
            check=False,
        ).stdout
        shell = dict(line.split("=", 1) for line in out.splitlines() if "=" in line)
        expected = {
            "platform": env.platform(),
            "deps_root": str(env.deps_root()),
            "jobs": str(env.jobs()),
            "python": env.python() or "",
        }
        for key, value in expected.items():
            self.assertEqual(norm_path(shell[key]), norm_path(value), key)


if __name__ == "__main__":
    unittest.main()
