param([string[]]$BinaryPaths = @('dist\SegmentCrew.exe','dist\SegmentCrew-Setup-1.3.0.exe'))
$ErrorActionPreference = 'Stop'
Push-Location (Split-Path $PSScriptRoot -Parent)
try {
    $patterns = @('(?i)[a-z]:\\Users\\[^\\\s]+', 'gh[pousr]_[A-Za-z0-9_]{20,}', 'github_pat_[A-Za-z0-9_]{20,}', '-----BEGIN (RSA |EC |OPENSSH )?PRIVATE KEY-----')
    if ($env:USERNAME.Length -ge 5) { $patterns += [regex]::Escape($env:USERNAME) }
    $files = @(git ls-files)
    if ($LASTEXITCODE -ne 0 -or $files.Count -eq 0) { throw 'Stage the release source files before scanning.' }
    $failures = @()
    foreach ($file in $files) {
        $content = Get-Content -LiteralPath $file -Raw
        foreach ($pattern in $patterns) {
            if ($content -match $pattern) { $failures += $file; break }
        }
    }
    foreach ($file in $BinaryPaths) {
        $bytes = [IO.File]::ReadAllBytes((Join-Path $PWD $file))
        $strings = [Text.Encoding]::ASCII.GetString($bytes) + [Text.Encoding]::Unicode.GetString($bytes)
        foreach ($pattern in $patterns) {
            if ($strings -match $pattern) { $failures += $file; break }
        }
    }
    if ($failures.Count) { throw ('Privacy scan found sensitive-looking content in: ' + (($failures | Select-Object -Unique) -join ', ')) }
    Write-Output 'PASS: tracked files and release binaries contain no detected personal profile paths, current user name, common GitHub token formats or private-key headers.'
} finally {
    Pop-Location
}
