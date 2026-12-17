# GitHub 平台操作（镜像仓与 CI）

只在需要查 GitHub Actions 结果、或核对镜像仓状态时读本文。**Issue 与 PR 一律在 Gitee**，GitHub 侧只有代码镜像与 CI。

## 仓库关系

- Gitee 主仓：`https://gitee.com/nextpilot/nextpilot-advance-plotscope.git`，本地 `origin`。
- GitHub 镜像：`https://github.com/ComerLater/nextpilot-advance-plotscope`（注意账号是 `ComerLater`）。Gitee 单向推代码到 GitHub，**CI 只在 GitHub 侧跑**；本地没有 GitHub remote，查 CI 走 API 或网页。
- workflow 名单：`tidy`、`build-and-test`、`lint`、`vendoring`、`pack-dryrun`、`sanitizers`、`workbench-only`。

## 查 CI 结果

不需要 token（公开仓库）：

```bash
curl -s "https://api.github.com/repos/ComerLater/nextpilot-advance-plotscope/commits/<sha>/check-runs"
curl -s "https://api.github.com/repos/ComerLater/nextpilot-advance-plotscope/actions/runs/<run_id>/jobs"
curl -s "https://api.github.com/repos/ComerLater/nextpilot-advance-plotscope/check-runs/<check_run_id>/annotations"
```

- check-run 的 `output.summary` / `output.text` 对 Actions 恒为 `null`，别指望从这里读失败原因。
- job 日志正文需要 admin 权限，匿名读 `/actions/jobs/<id>/logs` 会 403。有 token 时该端点返回 302 到签名 blob URL：

```bash
curl -s -H "Authorization: token $TK" -L -o /tmp/x "$URL"          # 沙箱代理对大响应可能 502
curl -s -H "Range: bytes=-80000" "$LOC"                            # 取日志尾部，ctest 失败摘要在尾部
```

签名 URL 有效期约 10 分钟，拿到就立刻下载；`gh auth login --with-token` 会因 token 缺 `read:org` 失败，直接用 `curl` 即可。

## CI 失败的处置口径

- **先看历史横跳**：同一 job 在相同代码上 success/failed 交替即为 flaky，不要按"既有平台问题"放过，也不要凭代码审查猜敏感点。
- **只修日志证实的那一处**：拿不到日志就先拿日志（失败测试名一般写在日志尾部或被 workflow 写进 `$GITHUB_STEP_SUMMARY`）；改等待机制、不改断言、不删测试。
- 本地"绿"不等于 CI 绿：`tidy` 的判定口径与本地脚本不完全一致，复现按 `.github/workflows/tidy.yml` 的步骤逐文件跑，再交给 gate 汇总。
