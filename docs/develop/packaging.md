# 发布包制作

当前产品是两个 minimal 可执行文件：

| 用途         | 目标                    | 产物                                                   |
| ------------ | ----------------------- | ------------------------------------------------------ |
| GUI 工作台   | `plotscope-minimal`     | `build-minimal/src/minimal/code/plotscope-minimal`     |
| headless CLI | `plotscope-minimal-cli` | `build-minimal/src/minimal/code/plotscope-minimal-cli` |

先构建：

```bash
cmake --build build-minimal --target plotscope-minimal plotscope-minimal-cli
```

## 当前缺口

`tools/pack/*`、`packaging/linux/plotscope.desktop`、`packaging/windows/installer.nsi` 仍按旧的 `plotscope-gui` / `plotscope` 双目标命名，尚未切到 minimal 产物。发布工程化 R2（`#IKXSGQ`）完成前，这些脚本不能作为当前 minimal 的可用发行路径。切换清单：

- [ ] `tools/pack/*` 改用 `plotscope-minimal` / `plotscope-minimal-cli`。
- [ ] Linux desktop、Windows installer、macOS 包配置改用新可执行名。
- [ ] `pack-release.yml` 的构建目标、包内冒烟与产物名同步。

在脚本切换前，验证只做本地构建与冒烟：

```bash
QT_QPA_PLATFORM=offscreen ./build-minimal/src/minimal/code/plotscope-minimal --smoke
./build-minimal/src/minimal/code/plotscope-minimal-cli --help
```

发布脚本切换时需要同步：

1. 目标名与产物路径；
2. Linux desktop 的 `Exec` / `StartupWMClass`；
3. Windows 安装器的可执行名、快捷方式与卸载项；
4. macOS `Info.plist` 与包内可执行名；
5. CI 的构建目标、包内冒烟与 deb `Depends`。

旧 `plotscope-gui` / `plotscope` 不再作为当前产品名出现。
