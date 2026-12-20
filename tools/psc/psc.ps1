# psc.ps1 — psc 的 Windows 入口壳。
# 职责与 POSIX 壳 tools/psc/psc 一致，仅一件事：从 cwd 向上定位仓库根，
# 把命令转交给该仓库的 tools/psc。不含版本逻辑、不写死任何仓库路径——
# 多版本 checkout 各自被识别。cmd 下用同目录 psc.cmd 调起（绕 ExecutionPolicy）。
$ErrorActionPreference = "Stop"

function Find-Repo {
    $cur = (Get-Location).Path
    while ($true) {
        if ((Test-Path -LiteralPath (Join-Path $cur "tools\psc") -PathType Container) -and
            (Test-Path -LiteralPath (Join-Path $cur "toolchain.json") -PathType Leaf)) {
            return $cur
        }
        $parent = Split-Path -Parent $cur
        if ([string]::IsNullOrEmpty($parent) -or $parent -eq $cur) { break }
        $cur = $parent
    }
    return $null
}

$root = Find-Repo
if (-not $root) {
    Write-Host "[psc] 当前目录不在 PlotScope 仓库内：从 $(Get-Location) 向上未找到 tools\psc + toolchain.json。"
    Write-Host "[psc] 请 cd 到仓库内再执行。"
    exit 2
}

# 解释器优先级（与 POSIX 壳、受管环境布局一致）：
#   PS_PYTHON → 受管 venv → 受管 pbs → python → py -3
$depsRoot = if ($env:PS_DEPS_ROOT) { $env:PS_DEPS_ROOT } else { Join-Path $env:USERPROFILE ".ps-deps" }
$candidates = @(
    $env:PS_PYTHON,
    (Join-Path $depsRoot "toolchain\python\venv\Scripts\python.exe"),
    (Join-Path $depsRoot "toolchain\python\pbs\python\python.exe"),
    "python",
    "py"
) | Where-Object { $_ }

$py = $null
foreach ($c in $candidates) {
    if ((Test-Path -LiteralPath $c -PathType Leaf) -or (Get-Command $c -ErrorAction SilentlyContinue)) { $py = $c; break }
}
if (-not $py) {
    # 裸机：交给自举壳下受管 Python 再 exec 回 -m psc（自举壳由 python 组件生成）。
    $boot = Join-Path $root "tools\psc\bootstrap.ps1"
    if (Test-Path -LiteralPath $boot -PathType Leaf) {
        & $boot @args
        exit $LASTEXITCODE
    }
    Write-Host "[psc] 找不到 Python 解释器，且自举壳缺失（tools\psc\bootstrap.ps1）。"
    exit 127
}

# 让仓库内 tools 进 PYTHONPATH，直接以模块方式调内核。
$toolsDir = Join-Path $root "tools"
if ($env:PYTHONPATH) { $env:PYTHONPATH = "$toolsDir;$env:PYTHONPATH" }
else { $env:PYTHONPATH = $toolsDir }

if ($py -eq "py") { & py -3 -m psc @args } else { & $py -m psc @args }
exit $LASTEXITCODE
