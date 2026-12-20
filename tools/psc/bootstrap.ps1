# bootstrap.ps1 — 裸机自举：下载受管 Python 后交给 psc，由 python.py 渲染，勿手改。
# 改 Python 版本后重跑：python3 -m psc repair
$ErrorActionPreference = "Stop"
$Root = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$DepsRoot = if ($env:PS_DEPS_ROOT) { $env:PS_DEPS_ROOT } else { "$env:USERPROFILE\.ps-deps" }
$PbsDst = Join-Path $DepsRoot "toolchain\python\pbs"
$PbsPy = Join-Path $PbsDst "python\python.exe"
$File = "cpython-3.12.12+20251014-x86_64-pc-windows-msvc-install_only.tar.gz"
$Sha = "2d670beb3b930d30e3a13cc909923a001dbdfcb5537692d5da40b6b41643ce1c"
$Tag = "20251014"

function Write-Log($msg) { Write-Host "[psc] $msg" }

if (-not (Test-Path $PbsPy)) {
    # 下载 pbs 解释器并解压；Win10 1803+ 自带 tar.exe，不用装第三方工具
    $Rel = "$Tag/$File"
    $Tmp = Join-Path $env:TEMP $File
    $Got = $false
    foreach ($M in ("https://registry.npmmirror.com/-/binary/python-build-standalone", "https://python-standalone.org/mirror/astral-sh/python-build-standalone", "https://gh-proxy.com/https://github.com/astral-sh/python-build-standalone/releases/download", "https://ghfast.top/https://github.com/astral-sh/python-build-standalone/releases/download", "https://github.com/astral-sh/python-build-standalone/releases/download")) {
        $Url = $M.TrimEnd("/") + "/" + $Rel
        Write-Log "尝试 Python 源：$([uri]$Url | Select-Object -ExpandProperty Host)"
        try {
            Invoke-WebRequest -Uri $Url -OutFile $Tmp -UseBasicParsing -TimeoutSec 600
            $hash = (Get-FileHash $Tmp -Algorithm SHA256).Hash.ToLower()
            if ($hash -ne $Sha) { Write-Log "  sha256 不符，换下一源"; continue }
            $Got = $true
            break
        } catch { Write-Log "  失败：$($_.Exception.Message)" }
    }
    if (-not $Got) {
        Write-Log "受管 Python 下载失败（$File，期望 sha256=$Sha）"
        Write-Log "可手动下载 $Rel 解压到 $PbsDst"
        exit 1
    }
    New-Item -ItemType Directory -Force -Path $PbsDst | Out-Null
    tar -xf $Tmp -C $PbsDst        # pbs 顶层自带 python/ 目录
    Remove-Item $Tmp -Force
    if (-not (Test-Path $PbsPy)) { Write-Log "Python 解压后不可执行，检查 $PbsDst"; exit 1 }
    Write-Log "受管 Python 已就位：$PbsPy（sha256 校验通过）"
}

$toolsDir = Join-Path $Root "tools"
if ($env:PYTHONPATH) { $env:PYTHONPATH = "$toolsDir;$env:PYTHONPATH" } else { $env:PYTHONPATH = $toolsDir }
& $PbsPy -m psc @args
exit $LASTEXITCODE
