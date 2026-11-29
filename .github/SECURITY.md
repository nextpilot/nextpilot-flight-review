# 安全策略

## 报告方式

**不要**在公开 issue 里贴漏洞细节（利用步骤、崩溃样本、敏感路径）。请通过仓库属主的
私下渠道报告（Gitee / GitHub 个人主页上的联系方式），并注明受影响版本与复现条件。

我们会在收到后 3 个工作日内确认，修复前不公开细节。

## 范围

本仓是桌面数据分析工具（Qt/C++ + Lua），主要面：

- 解析用户提供的日志文件（CSV / MCAP / ULog / ASC 等）时的内存安全与资源耗尽
- Lua 脚本沙箱的逃逸（`dofile` / `loadfile` / 包加载）
- 安装包与发布产物（AppImage / deb / NSIS / DMG）的完整性与签名
- CI 供应链（第三方 action、依赖下载哈希）

## 不在范围

- 需要本机已被完全控制才可利用的问题
- 上游第三方库（Qt / ADS / saribbon / Lua / SQLite 等）自身的漏洞：请直接报给上游；
  我们按 vendoring 台账跟进升级，见 `THIRD_PARTY_NOTICES.md`
