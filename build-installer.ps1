param([string]$CompilerPath)
$ErrorActionPreference = 'Stop'
Push-Location $PSScriptRoot
try {
    if (-not (Test-Path -LiteralPath 'dist\SegmentCrew.exe')) {
        throw 'Build the application with build.cmd before packaging.'
    }
    if (-not $CompilerPath) {
        $candidates = @(
            (Join-Path $PSScriptRoot '.tools\InnoSetup\ISCC.exe'),
            (Join-Path ${env:ProgramFiles(x86)} 'Inno Setup 6\ISCC.exe'),
            (Join-Path $env:ProgramFiles 'Inno Setup 7\ISCC.exe')
        )
        $CompilerPath = $candidates | Where-Object { Test-Path -LiteralPath $_ } | Select-Object -First 1
    }
    if (-not $CompilerPath) { throw 'Inno Setup compiler not found. Pass -CompilerPath with the full path to ISCC.exe.' }
    & $CompilerPath 'installer\SegmentCrew.iss'
    if ($LASTEXITCODE -ne 0) { throw "Installer compiler failed: $LASTEXITCODE" }
    Get-FileHash -LiteralPath 'dist\SegmentCrew-Setup-1.1.1.exe' -Algorithm SHA256
} finally {
    Pop-Location
}
