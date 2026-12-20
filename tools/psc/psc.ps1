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

# 解释器优先级：PS_PYTHON（CI/自定义）→ python。
$py = if ($env:PS_PYTHON) { $env:PS_PYTHON } else { "python" }
if (-not (Get-Command $py -ErrorAction SilentlyContinue)) {
    Write-Host "[psc] 找不到 Python 解释器（tried: $py）。"
    exit 2
}

# 让仓库内 tools 进 PYTHONPATH，直接以模块方式调内核。
$toolsDir = Join-Path $root "tools"
if ($env:PYTHONPATH) { $env:PYTHONPATH = "$toolsDir;$env:PYTHONPATH" }
else { $env:PYTHONPATH = $toolsDir }

& $py -m psc @args
exit $LASTEXITCODE
