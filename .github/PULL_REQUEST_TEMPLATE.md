<!-- markdownlint-disable MD041 -->

## 做了什么

<!-- 一句话说明这个 PR 解决哪一件事。一个 PR 只做一件；多件事请拆 PR。 -->

## 对应卡片

<!-- 必填：Refs: #IKxxxxx。合并前卡片保持 open，合并后由作者回填完成记录并显式关单。 -->

Refs: #

## 改动清单

<!-- 精确到路径，便于 review 对照。 -->

-

## 验证

<!-- 贴命令与实际输出，不写「应该没问题」。至少包含： -->

- [ ] `python3 tools/ci/preflightcheck.py --stage push`（改 C++ 或全量用 `--stage ci`）`FAIL=0`
- [ ] 受影响的门禁本地跑过（format / markdown / python / shell / workflows / vendoring / tidy 之一）
- [ ] CI 上相关 workflow 绿

## 风险与回滚

<!-- 有无兼容性/发布面影响？回滚方式是 revert 还是需要数据修复？ -->

-
