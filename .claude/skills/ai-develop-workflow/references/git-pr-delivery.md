# Git、分支与 PR 交付

## 分支规则

| 规则 | 内容                                                                                                                             |
| ---- | -------------------------------------------------------------------------------------------------------------------------------- |
| 命名 | `<类型>/<简述>`：`feat/`、`fix/`、`docs/`、`refactor/`、`chore/`（如 `fix/script-panel-overlap`）；功能用 `feat/`、缺陷用 `fix/` |
| 寿命 | 短命：一个分支只承载一个工作单元，合并后即删                                                                                     |
| 起点 | 一律从**最新** `main` 切出；开工前先 fetch + 对齐 `origin/main`                                                                  |
| 禁止 | 直接向 `main` push（保护分支会拒绝）；复用已合并分支；一个分支夹带多个不相关改动                                                 |
| 对应 | 标准流程：分支名/提交信息/PR 描述都要能反查到 issue 编号。简单流程：PR 必须声明 `No-Issue` 理由                                  |

## 提交纪律

- 三阶段：**开发期**（编码与本地验证，不受分支限制）、**提交期**（git commit）、**推送期**（git push）受纪律约束。
- 一个提交一个完整语义单元（编译通过、不破坏测试）；禁止“临时存一版”的废提交。
- 禁止在主干分支上先 `git commit` 再迁移；应先检出特性分支，后提交。
- 作者身份使用**令牌对应用户**的 `name`/`email`（通过 `GET /api/v5/user?access_token=<TOKEN>` 取 `login`、`name`、`email`），用 `git -c user.name=... -c user.email=... commit` 逐次指定，不改全局配置。

### 提交信息格式（Conventional Commits）

采用 [Conventional Commits 1.0.0](https://www.conventionalcommits.org/zh-hans/v1.0.0/)，footer 承载追溯字段：

```text
<type>(<scope>)!: <摘要>

<正文：为什么改 / 改了什么 / 影响面>

Refs: <issue-id>
PR: #<n>
BREAKING CHANGE: <影响与迁移方式>
```

| 部分    | 规则                                                                                                                                                                                                                                                 |
| ------- | ---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| `type`  | 必填，与分支前缀一致：`feat` 新增功能 / `fix` 缺陷修复 / `docs` 文档 / `style` 仅格式 / `refactor` 重构 / `perf` 性能 / `test` 测试 / `build` 构建依赖 / `ci` 流水线 / `chore` 杂务 / `revert` 回滚。分支前缀不在表内（如 `legacy/`）取最贴近的 type |
| `scope` | 可选，模块名（`gui`、`registry`、`workflow`）；跨模块或全局改动省略括号                                                                                                                                                                              |
| `!`     | 破坏性变更标记：`feat(api)!: 移除 v1 接口`，同时必须在 footer 写 `BREAKING CHANGE:`                                                                                                                                                                  |
| 摘要    | ≤72 字符，动宾短语，不带句号；禁止 `update`/`fix` 这类无信息量表述                                                                                                                                                                                   |
| 正文    | 与标题空一行；每行 ≤72 字符；写为什么、改了什么、影响面                                                                                                                                                                                              |
| footer  | 与正文空一行，每行一条 `Token: value`。`Refs:` **必填**（标准流程填 issue 编号 `IKX79J`，简单流程填 `Refs: none`）；`PR:` 可选；`BREAKING CHANGE:` 按需                                                                                              |

- type 表达改动性质而非分支归属：`fix/` 分支上顺手补的文档用 `docs`，不硬写成 `fix`。
- `Refs:` 开工前就已确定，所以能强制；`PR:` 提交时不可预知，**禁止为补它而 amend 已推送提交或强推**。
- PR ↔ 提交的完整映射由 PR 描述的「提交清单」承担，不靠 commit 单点承载；issue ↔ PR 由 `Closes #IKxxxxx` 关联，形成三方可回溯。squash 合并后 commit footer 不留在 main 上，追溯只能靠 PR 描述与 issue 评论。
- 本规范只约束之后的提交；历史提交不回改（改写历史禁止）。

推送前格式自查：

```bash
# ① 标题行：type 在白名单内，摘要非空
git log origin/main..HEAD --format='%h %s' \
  | grep -vE '[0-9a-f]{7,} (feat|fix|docs|style|refactor|perf|test|build|ci|chore|revert)(\([a-z0-9._-]+\))?!?: .' \
  || echo "标题行全部合规"

# ② 追溯字段：每个提交必须有 Refs
for c in $(git rev-list origin/main..HEAD); do
  git log -1 --format=%B "$c" | grep -q '^Refs: ' \
    || echo "缺 Refs: $(git log -1 --format='%h %s' "$c")"
done

# ③ 破坏性变更：标题带 ! 的必须有 BREAKING CHANGE footer
for c in $(git rev-list origin/main..HEAD); do
  if git log -1 --format=%s "$c" | grep -qE '^[a-z]+(\([^)]+\))?!: '; then
    git log -1 --format=%B "$c" | grep -q '^BREAKING CHANGE: ' \
      || echo "缺 BREAKING CHANGE: $(git log -1 --format='%h %s' "$c")"
  fi
done
```

## 判定与检出

```bash
git branch --show-current
```

- 当前为特性分支 → 转“提交与本地测试”。
- 当前为主干分支且有 feature 改动 → 从最新 `main` 检出特性分支：

```bash
git fetch origin
git checkout main && git reset --hard origin/main
git checkout -b <类型>/<简述>
```

未提交改动随检出自动携带，无需 stash；主干上未推送的本地 feature 提交随分支一并携带，主干回退至远端原点。

- HEAD 游离或仓库无提交 → 先与用户确认再操作。

## 提交与本地测试

1. `git add` 相关文件后提交（遵循"提交纪律"，作者用 `git -c` 指定）。
2. 推之前过门禁，不靠"我记得跑过测试"：

```bash
python3 tools/ci/preflightcheck.py --stage push --scope branch:origin/main   # 推前：格式 / 脚本 / workflow / mypy / 重排
python3 tools/ci/preflightcheck.py --stage ci                               # 全量：构建 + ctest + tidy + arch-guard
```

失败先修，不许 `SKIP_PREFLIGHT=1` 蒙过去；确需绕过必须在 PR 写明失败项与本 PR 无关。
3. 相互独立的改动拆成多个提交，禁止合并为单一提交。

## rebase 后推送

```bash
git fetch origin
git rebase origin/main
git push origin <特性分支>
```

推送前再跑一次 `python3 tools/ci/preflightcheck.py --stage push --scope branch:origin/main`；改过 C++ 用 `python3 tools/ci/preflightcheck.py --stage ci`，失败不推。

- rebase 冲突逐个解决后 `git rebase --continue`；无法解决则 `git rebase --abort` 回滚并报告。禁止为绕过冲突改用 merge 提交或强推。
- 推送被拒（远端有新提交）→ 重新执行本步骤；禁止 `--force`。
- `--force`、`--no-verify` 仅在用户明确要求时使用；hook 失败表明真实问题，应修根因。
- 推送前自检：待推 ref 非主干；`git log origin/main..HEAD` 仅含本次 feature 提交；测试全绿；已 rebase 至远端最新；提交信息通过“提交信息格式”的两项自查。
- PR 已存在时，推送成功后立即按新提交刷新 PR 描述（见“PR 描述随提交同步更新”）。

## PR 规则

1. 推送特性分支后建 PR：`base: main ← compare: 特性分支`。建 PR 必须显式传 `close_related_issue: 0`，平台便不在合并时自动关闭任何 issue；建 PR 后回读 PR 详情确认该字段为 `0`。
2. **标准流程 PR** 描述必含：
   - 首行 `Closes #<issue-id>`；
   - issue 链接；
   - 做什么、为什么；
   - 验证方式与结果（测试数字）；
   - 提交清单（多提交逐条列出，见下节）；
   - 与 issue 的偏差（无则写 none）。
   - 描述里可正常引用其他 issue 编号用于说明来源与关系，不因连带关闭风险而删减。
3. **简单流程 PR** 描述必含：
   - `No-Issue: <理由>`；
   - `Change-Type: ...`；
   - 验证方式与结果；
   - 提交清单（多提交逐条列出）。
4. 合并门槛（全部满足才能合）：
   - 全量编译无 error；ctest 全绿（口径见 `docs/develop/testing.md`）；
   - 无越层依赖（分层守卫随 configure 强制）；
   - 涉及架构/契约/文档的改动已同步对应文档；
   - PR 内每个提交符合 Conventional Commits 且 footer 含 `Refs:`（自查见“提交信息格式”）；
   - PR 描述与实际提交一致（多提交逐条列出）；
   - Gitee 侧 review 已通过、CI 门禁已过（操作见 `references/gitee-operations.md`）。
5. 一般要求一个 issue 对应一个 PR。合并方式按 PR 内提交内容判断，原则是**尽量保留提交信息，不让平台对多提交 PR 做自动 squash**：
   - **多个提交，但都是针对同一个简单问题的修复**：先在本地把这组提交压成一个提交，压的时候把“做了什么、为什么、验证结果、Refs”写进提交正文；重新 push 后用 `merge_method=rebase` 合并，避免平台二次 squash 把刚写好的正文丢掉。
   - **各提交内容有较大区别**（不同模块、不同目的、需要保留各自边界）：不压提交，直接用 `merge_method=rebase` 合并，保留各提交及其 `Refs:` footer。
   - `merge_method=squash` 只用于 PR 最终只有一个提交、且该提交正文不需要完整保留的场景；多提交 PR 不使用自动 squash。
   - squash 会把各提交的 `Refs:` footer 吃掉；rebase 保留各提交的 footer。
6. 合并由 PM 或用户执行；Dev 不自行合并。
7. 合并后按 `references/gitee-operations.md` 关闭目标 issue、校验源分支是否已删，缺失项才手动兜底；本地分支始终手动删。

### 多提交 PR 的处理

一个 PR 一般只承载一个 issue 的工作（免 issue 的简单流程除外）。PR 里已有多个提交时，按内容判断：

- **同一简单问题的多个修复提交**：本地压成一个再推，保持 PR 最终只有一个提交，且提交正文完整。
  1. `git rebase -i origin/main`，把本次 PR 的提交压成一个；
  2. 提交正文写清做了什么、为什么、验证结果和 `Refs:`；
  3. 经用户确认后，用 `git push --force-with-lease origin <特性分支>` 更新远端（只允许本次特性分支，不碰 `main`）；
  4. 刷新 PR 描述，提交清单只保留压缩后的这一条；
  5. 走完三道门禁后用 `merge_method=rebase` 合并，避免平台再次 squash。
- **各提交内容差异较大**（不同模块、不同目的，需要保留各自边界）：不要压提交，直接走 `merge_method=rebase` 合并，保留各提交及其 `Refs:` footer。
- `merge_method=squash` 只用于最终只有一个提交、且不需要保留提交正文的场景；不要用它处理多提交 PR。
- 判断不清时按“保留信息”处理，先问用户，不擅自压提交或改合并方式。

## 审核循环

1. PR 建好后，开发持续跟踪 Gitee AI 评审与 CI；有阻断项或红灯就在同一分支追加提交修复，不另开 PR。
2. AI 阻断清零、CI 全绿后，开发在原 issue 发 `review-request`，管理在 PR 内审核。
3. 管理把审核意见写在 PR review comment，逐条标注 `blocking` / `non-blocking`；issue 只回写结论和链接。
4. 开发按意见修改、追加提交、刷新 PR 描述；重跑 preflight、AI、CI，全绿后再次 `review-request`。
5. 管理只在验收标准满足、无阻断项、CI 绿、review/testers/test 三道门禁通过后合并；非阻断建议另开 follow-up issue。
6. PR 合并后平台自动关闭 PR，不手动 close；收尾只确认 `merged`、关闭目标 issue、删除特性分支。

## PR 描述随提交同步更新

PR 描述不是一次性产物。分支上每新增一个提交（review 修复、补测、追加改动），都要立即刷新描述，保持「描述 = 分支实际内容」。

```bash
# 先读现有描述，在原文上增量更新，不要凭空重写
curl -s "https://gitee.com/api/v5/repos/nextpilot/nextpilot-advance-plotscope/pulls/<n>?access_token=<TOKEN>"

# 再整段替换
curl -s -X PATCH "https://gitee.com/api/v5/repos/nextpilot/nextpilot-advance-plotscope/pulls/<n>" \
  -H "Content-Type: application/json" \
  -d '{"access_token":"<TOKEN>","body":"<更新后的完整描述>"}'
```

- **多提交必须全列**：描述末尾「提交清单」逐条写 `<短哈希> <type>: <摘要>`，与 `git log origin/main..HEAD` 一致。禁止只写首个提交，禁止沿用它只有一个提交时的旧描述。
- **摘要与测试结果按最新状态重写**：测试数字取最新一次全量回归；已修好的问题从待处理中移除，不把过期结论留在描述里。
- **PATCH 是整段替换**：先 `GET` 再改，保留 review 讨论中引用过的段落结构和他人补充。
- **纪律**：新提交推送后未更新描述即视为 PR 未就绪；描述与分支提交不一致的 PR 不合并。
