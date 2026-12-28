param([switch]$InteractiveDesktop)
$ErrorActionPreference = 'Stop'
Push-Location $PSScriptRoot
try {
    if (Get-Process SegmentCrew -ErrorAction SilentlyContinue) {
        throw 'Exit SegmentCrew from its notification-area menu before running the test suite.'
    }
    $settingsPath = Join-Path $env:LOCALAPPDATA 'SegmentCrew\settings.ini'
    $settingsHash = if (Test-Path -LiteralPath $settingsPath) { (Get-FileHash -LiteralPath $settingsPath).Hash } else { $null }
    & '.\build.cmd'
    if ($LASTEXITCODE -ne 0) { throw 'Build or model/resource/display checks failed.' }
    foreach ($test in @('editor-tests.exe','window-tests.exe','smoke-tests.exe')) {
        & (Join-Path 'dist' $test)
        if ($LASTEXITCODE -ne 0) { throw "$test failed with exit code $LASTEXITCODE." }
    }
    if ($InteractiveDesktop) {
        & '.\tests\physical-drag.ps1'
        if ([ClockInputTest]::GetSystemMetrics(80) -gt 1) { & '.\tests\physical-drag.ps1' -Secondary }
    }
    $settingsAfter = if (Test-Path -LiteralPath $settingsPath) { (Get-FileHash -LiteralPath $settingsPath).Hash } else { $null }
    if ($settingsHash -ne $settingsAfter) { throw 'Diagnostics changed the saved user settings.' }
    Write-Output 'PASS: diagnostics preserved the saved user settings.'
    Write-Output 'PASS: complete local test suite.'
} finally {
    Pop-Location
}
