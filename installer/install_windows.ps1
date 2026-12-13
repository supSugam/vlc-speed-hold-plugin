# Installation script for Windows (PowerShell)
# Usage: Run in PowerShell as Administrator

param(
    [string]$Version = "latest"
)

$ErrorActionPreference = "Stop"

function Test-Administrator {
    $user = [Security.Principal.WindowsIdentity]::GetCurrent()
    return (New-Object Security.Principal.WindowsPrincipal $user).IsInRole([Security.Principal.WindowsBuiltinRole]::Administrator)
}

if (-not (Test-Administrator)) {
    Write-Error "This script requires Administrator privileges to write to the VLC installation directory. Please run PowerShell as Administrator."
    exit 1
}

$Repo = "supSugam/vlc-speed-hold-plugin"
$PluginName = "libspeed_hold_plugin.dll"

$Vlc64Path = "C:\Program Files\VideoLAN\VLC"
$Vlc32Path = "C:\Program Files (x86)\VideoLAN\VLC"
$TargetDir = $null
$ArchTag = "x64"

if (Test-Path $Vlc64Path) {
    Write-Host "Detected 64-bit VLC installation at $Vlc64Path"
    $TargetDir = "$Vlc64Path\plugins\video_filter"
    $ArchTag = "x64"
} elseif (Test-Path $Vlc32Path) {
    Write-Host "Detected 32-bit VLC installation at $Vlc32Path"
    $TargetDir = "$Vlc32Path\plugins\video_filter"
    $ArchTag = "x86"
} else {
    Write-Error "VLC installation not found in standard locations. Please install the plugin manually."
    exit 1
}

$AssetName = "libspeed_hold_plugin-windows-$ArchTag.dll"
if ($Version -eq "latest") {
    $DownloadUrl = "https://github.com/$Repo/releases/latest/download/$AssetName"
} else {
    $DownloadUrl = "https://github.com/$Repo/releases/download/$Version/$AssetName"
}

Write-Host "Installing $PluginName ($ArchTag) from $DownloadUrl"
if (-not (Test-Path $TargetDir)) {
    New-Item -ItemType Directory -Force -Path $TargetDir | Out-Null
}

$OutputFile = Join-Path $TargetDir $PluginName
try {
    Invoke-WebRequest -Uri $DownloadUrl -OutFile $OutputFile
    Write-Host "Success! Plugin installed to $OutputFile"
    Write-Host "Restart VLC and enable 'Pause/Speed Hold' in Preferences -> All -> Interface -> Control interfaces & Video -> Filters."
} catch {
    Write-Error "Failed to download plugin: $_"
    exit 1
}
