# mavlink 说明（不在 vendoring 门禁内）

`mavlink/generated/` 是**代码生成产物**，由 `tools/codegen/mavlink-gen.sh` 从消息定义生成，产物已提交、构建不调用生成脚本。

因此本目录不做上游逐字节比对，也不由 `tools/ci/check-3rdparty-vendoring.py` 校验：

- 改了消息定义就重跑生成脚本，不要手改 `generated/` 下的文件；
- 生成脚本与消息定义的版本对应关系由脚本自身记录，不在此台账维护。

需要纳入门禁的库是 `ads`、`lua`、`saribbon`。
