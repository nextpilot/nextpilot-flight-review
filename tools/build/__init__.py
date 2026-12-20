"""build 域：本地统一构建执行器。

与 ci/setup/psc 平级的独立域。构建配置矩阵在 configs.py（唯一真源），
执行在 engine.py。psc build 门面与 ``python3 -m build`` 都走这里，
不再有 tools/ci/check-build.py 那份重复实现。
"""
