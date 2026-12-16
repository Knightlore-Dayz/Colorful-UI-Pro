@echo off
setlocal
set "WLG_TOOLS=%~dp0"
powershell -NoProfile -ExecutionPolicy Bypass -Command "iex ([string]::Join([char]10,((Get-Content -LiteralPath '%~f0') | Select-Object -Skip 7)))"
echo.
pause
exit /b
# ===================== WLG Loading Screen — build =====================
# Packs Colorful-UI.pbo + WLG_LoadingScreen.pbo into one mod folder:
#     <repo>\.build\@WLG_LoadingScreen\Addons\
# Load that folder with -mod= on your test client/server, or upload it to the Workshop.
$ErrorActionPreference = 'Stop'
$RepoRoot = (Resolve-Path (Join-Path $env:WLG_TOOLS '..')).Path
$OutMod   = Join-Path $RepoRoot '.build\@WLG_LoadingScreen'
$Addons   = @('Colorful-UI', 'WLG_LoadingScreen')

function Ok  ($m) { Write-Host "  [OK]   $m" -ForegroundColor Green }
function Info($m) { Write-Host "  [..]   $m" -ForegroundColor Gray }
function Die ($m) { Write-Host "  [FAIL] $m" -ForegroundColor Red; exit 1 }

function DayZTools {
    if ($env:DAYZ_TOOLS_PATH -and (Test-Path (Join-Path $env:DAYZ_TOOLS_PATH 'Bin\AddonBuilder\AddonBuilder.exe'))) { return $env:DAYZ_TOOLS_PATH }
    foreach ($k in @('HKLM:\SOFTWARE\WOW6432Node\Bohemia Interactive\DayZ Tools',
                     'HKLM:\SOFTWARE\Bohemia Interactive\DayZ Tools',
                     'HKCU:\SOFTWARE\Bohemia Interactive\DayZ Tools')) {
        $p = (Get-ItemProperty -Path $k -Name 'Path' -ErrorAction SilentlyContinue).Path
        if ($p -and (Test-Path (Join-Path $p 'Bin\AddonBuilder\AddonBuilder.exe'))) { return $p }
    }
    return $null
}

# P:\<Addon> must point at this repo's folder so the PBO prefix is right.
function EnsureLink ($name) {
    $src  = Join-Path $RepoRoot $name
    $link = "P:\$name"
    if (Test-Path $link) {
        $item = Get-Item $link -Force
        $target = $item.Target
        if ($target -is [array]) { $target = $target[0] }
        if ($target -and ((Resolve-Path $target).Path -ne (Resolve-Path $src).Path)) {
            Die "$link already points to $target, not this repo. Delete that link (not the folder it points to) and run this again."
        }
        Ok "$link -> this repo"
        return
    }
    New-Item -ItemType Junction -Path $link -Target $src | Out-Null
    Ok "Linked $link -> $src"
}

if (-not (Test-Path 'P:\')) { Die 'P:\ is not mounted. Open DayZ Tools and mount the work drive, then run this again.' }
$tools = DayZTools
if (-not $tools) { Die 'DayZ Tools not found. Install it from Steam (free).' }
$ab = Join-Path $tools 'Bin\AddonBuilder\AddonBuilder.exe'

$target = Join-Path $OutMod 'Addons'
New-Item -ItemType Directory -Force -Path $target | Out-Null

$inc = Join-Path $env:TEMP "wlg_inc_$PID.lst"
Set-Content -Path $inc -Value '*.c;*.h;*.hpp;*.cpp;*.bin;*.xml;*.json;*.layout;*.styles;*.paa;*.edds;*.ogg;*.csv;*.fnt;*.imageset;*.mov' -Encoding ascii

foreach ($name in $Addons) {
    EnsureLink $name
    $temp = "P:\temp\$name"
    New-Item -ItemType Directory -Force -Path $temp | Out-Null
    Info "Building $name ..."
    $p = Start-Process $ab -ArgumentList "P:\$name", $target, "-prefix=$name", "-temp=$temp", "-include=$inc" -Wait -NoNewWindow -PassThru
    if ($p.ExitCode -ne 0) { Die "AddonBuilder failed on $name (code $($p.ExitCode))." }
    $pbo = Join-Path $target "$name.pbo"
    if (-not (Test-Path $pbo)) { Die "No PBO was produced for $name." }
    Ok ("Built $name ({0:N0} bytes)" -f (Get-Item $pbo).Length)
    try { Remove-Item $temp -Recurse -Force } catch {}
}
Remove-Item $inc -Force -ErrorAction SilentlyContinue

Ok "Done: $OutMod"
