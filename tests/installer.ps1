param([string]$SetupPath = (Join-Path $PSScriptRoot '..\dist\SegmentCrew-Setup-1.3.1.exe'))
$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path $PSScriptRoot -Parent
$testRoot = Join-Path $projectRoot '.installer-smoke'
$applicationDirectory = Join-Path $testRoot 'app'
$uninstallKey = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Uninstall\{D7438E60-B49A-479F-91D4-CCF261F80442}_is1'
$programShortcut = Join-Path ([Environment]::GetFolderPath('Programs')) 'SegmentCrew.lnk'
$startupShortcut = Join-Path ([Environment]::GetFolderPath('Startup')) 'SegmentCrew.lnk'
$desktopShortcut = Join-Path ([Environment]::GetFolderPath('Desktop')) 'SegmentCrew.lnk'
foreach ($existing in @($uninstallKey,$programShortcut,$startupShortcut,$desktopShortcut)) {
    if (Test-Path -LiteralPath $existing) { throw 'An existing installation or shortcut would be affected. Run this test in a clean Windows user profile.' }
}
New-Item -ItemType Directory -Force -Path $testRoot | Out-Null
function Invoke-Setup([string]$Tasks, [string]$LogName) {
    $arguments = @('/VERYSILENT','/SUPPRESSMSGBOXES','/NORESTART','/SP-',('/DIR="'+$applicationDirectory+'"'),('/TASKS="'+$Tasks+'"'),('/LOG="'+(Join-Path $testRoot $LogName)+'"'))
    $process = Start-Process -FilePath $SetupPath -ArgumentList $arguments -WindowStyle Hidden -Wait -PassThru
    if ($process.ExitCode -ne 0) { throw "Setup failed: $($process.ExitCode)" }
}
function Assert-Condition([bool]$Condition,[string]$Message) {
    if (-not $Condition) { throw $Message }
}
Invoke-Setup '' 'install.log'
$installedExe = Join-Path $applicationDirectory 'SegmentCrew.exe'
Assert-Condition (Test-Path -LiteralPath $installedExe) 'Application missing after installation.'
Assert-Condition (Test-Path -LiteralPath $uninstallKey) 'Installed apps entry missing.'
Assert-Condition (Test-Path -LiteralPath $programShortcut) 'Start menu shortcut missing.'
Assert-Condition (-not (Test-Path -LiteralPath $startupShortcut)) 'Startup was unexpectedly enabled.'
Assert-Condition (-not (Test-Path -LiteralPath $desktopShortcut)) 'Desktop shortcut was unexpectedly enabled.'
$running = Start-Process -FilePath $installedExe -ArgumentList '--diagnostic' -WindowStyle Hidden -PassThru
Start-Sleep -Seconds 1
Invoke-Setup 'startup,desktopicon' 'upgrade-options-on.log'
Assert-Condition ($running.HasExited) 'Upgrade did not close the running clock.'
Assert-Condition (Test-Path -LiteralPath $startupShortcut) 'Selected startup shortcut missing.'
Assert-Condition (Test-Path -LiteralPath $desktopShortcut) 'Selected desktop shortcut missing.'
Invoke-Setup '' 'upgrade-options-off.log'
Assert-Condition (-not (Test-Path -LiteralPath $startupShortcut)) 'Deselected startup shortcut was retained.'
Assert-Condition (-not (Test-Path -LiteralPath $desktopShortcut)) 'Deselected desktop shortcut was retained.'
$running = Start-Process -FilePath $installedExe -ArgumentList '--diagnostic' -WindowStyle Hidden -PassThru
Start-Sleep -Seconds 1
$uninstaller = Join-Path $applicationDirectory 'unins000.exe'
$resolvedUninstaller = [IO.Path]::GetFullPath($uninstaller)
Assert-Condition ($resolvedUninstaller.StartsWith([IO.Path]::GetFullPath($testRoot)+[IO.Path]::DirectorySeparatorChar)) 'Uninstaller is outside the test workspace.'
$process = Start-Process -FilePath $resolvedUninstaller -ArgumentList @('/VERYSILENT','/SUPPRESSMSGBOXES','/NORESTART',('/LOG="'+(Join-Path $testRoot 'uninstall.log')+'"')) -WindowStyle Hidden -Wait -PassThru
Assert-Condition ($process.ExitCode -eq 0) 'Uninstaller failed.'
Assert-Condition ($running.HasExited) 'Uninstaller did not close the running clock.'
Assert-Condition (-not (Test-Path -LiteralPath $installedExe)) 'Application remains after uninstall.'
Assert-Condition (-not (Test-Path -LiteralPath $uninstallKey)) 'Installed apps entry remains after uninstall.'
foreach ($shortcut in @($programShortcut,$startupShortcut,$desktopShortcut)) {
    Assert-Condition (-not (Test-Path -LiteralPath $shortcut)) 'An installed shortcut remains after uninstall.'
}
Write-Output 'PASS: per-user installation, Start menu, opt-in shortcuts, running-app upgrade, option removal, running-app uninstall and cleanup.'
