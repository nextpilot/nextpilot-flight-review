"""build 域纯逻辑回归集：配置真源、参数生成、CI 对齐、目录分类。

只测不真编译的部分：configs 矩阵、engine 参数拼装、psc build 门面转调，
以及 check-build 已迁出 tools/ci、gen 门面指向 codegen 的分类约定。跑法：
    python3 -m unittest discover -s tools/tests -p 'test_*.py'
"""

from __future__ import annotations

import sys
import unittest
from pathlib import Path

TOOLS = Path(__file__).resolve().parent.parent
ROOT = TOOLS.parent
sys.path.insert(0, str(TOOLS))

from build.configs import CONFIGS, DEFAULT_CONFIG, SAN_FLAGS, SAN_LINK_FLAGS, get, names  # noqa: E402
from build.engine import build_args, build_dir, cmake_args, ctest_args  # noqa: E402


class ConfigMatrixTest(unittest.TestCase):
    def test_names_and_default(self):
        self.assertEqual(names(), ("release", "debug", "workbench", "clang", "asan"))
        self.assertEqual(DEFAULT_CONFIG, "release")
        self.assertEqual(get(None).name, "release")

    def test_unknown_config_fails_loud(self):
        with self.assertRaises(ValueError):
            get("bogus")

    def test_build_types(self):
        self.assertEqual(get("release").build_type, "Release")
        self.assertEqual(get("debug").build_type, "Debug")
        self.assertEqual(get("workbench").build_type, "Debug")

    def test_asan_flags_match_ci_source(self):
        # asan 的 flag 必须与 build-and-test.yml sanitizer 腿逐字一致，否则本地与 CI 漂移。
        c = get("asan")
        joined = " ".join(c.defines)
        self.assertIn(f"-DCMAKE_C_FLAGS={SAN_FLAGS}", joined)
        self.assertIn(f"-DCMAKE_CXX_FLAGS={SAN_FLAGS}", joined)
        self.assertIn(f"-DCMAKE_EXE_LINKER_FLAGS={SAN_LINK_FLAGS}", joined)
        self.assertIn(f"-DCMAKE_SHARED_LINKER_FLAGS={SAN_LINK_FLAGS}", joined)
        self.assertEqual(SAN_FLAGS, "-fsanitize=address,undefined -fno-sanitize=vptr -fno-omit-frame-pointer")

    def test_workbench_toggle(self):
        self.assertIn("-DPS_WORKBENCH_ONLY=ON", get("workbench").defines)

    def test_no_duplicate_build_tests_define(self):
        # engine 的 tests 参数统一注入 PS_BUILD_TESTS，config defines 不得重复。
        for cfg in CONFIGS.values():
            self.assertNotIn("-DPS_BUILD_TESTS=ON", cfg.defines, cfg.name)


class EngineArgsTest(unittest.TestCase):
    def setUp(self):
        self.root = Path("/repo")

    def test_cmake_args_common(self):
        args = cmake_args(self.root, get("release"), tests=True)
        self.assertEqual(args[0], "cmake")
        self.assertIn("-G", args)
        self.assertIn("-DCMAKE_BUILD_TYPE=Release", args)
        self.assertIn("-DPS_BUILD_TESTS=ON", args)
        self.assertEqual(args.count("-DPS_BUILD_TESTS=ON"), 1)

    def test_cmake_args_no_tests(self):
        args = cmake_args(self.root, get("release"), tests=False)
        self.assertNotIn("-DPS_BUILD_TESTS=ON", args)

    def test_build_and_ctest_target_same_dir(self):
        cfg = get("debug")
        self.assertIn(str(build_dir(self.root, cfg)), " ".join(build_args(self.root, cfg)))
        self.assertIn(str(build_dir(self.root, cfg)), " ".join(ctest_args(self.root, cfg)))

    def test_asan_has_sanitize_flags(self):
        args = cmake_args(self.root, get("asan"), tests=True)
        self.assertTrue(any("-fsanitize=address,undefined" in a for a in args))

    def test_clang_uses_env(self):
        self.assertEqual(get("clang").env, {"CC": "clang", "CXX": "clang++"})


class LayoutTest(unittest.TestCase):
    def test_check_build_removed_from_ci(self):
        self.assertFalse((TOOLS / "ci" / "check-build.py").exists())
        self.assertTrue((TOOLS / "ci" / "check-build-deps.py").exists())

    def test_build_domain_files_exist(self):
        for name in ("__init__.py", "__main__.py", "configs.py", "engine.py"):
            self.assertTrue((TOOLS / "build" / name).is_file(), name)

    def test_gen_scripts_stay_in_codegen(self):
        # 分类约定：gen 的脚本在 codegen，不新建 tools/gen、不与 build 混放。
        self.assertTrue((TOOLS / "codegen" / "gen-seed-flights.py").is_file())
        self.assertFalse((TOOLS / "build" / "gen-seed-flights.py").exists())


if __name__ == "__main__":
    unittest.main()
