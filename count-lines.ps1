# Source list comes from the console build. No headers or tests.
$ErrorActionPreference = 'Stop'
$spec = Get-Content -LiteralPath (Join-Path $PSScriptRoot 'build.rsp') -Raw -Encoding utf8
$files = ($spec -split '\s+') | Where-Object { $_ -match '\.cpp$' }
$rows = foreach ($file in $files) {
    $body = Get-Content -LiteralPath (Join-Path $PSScriptRoot $file) -Raw -Encoding utf8
    $body = $body -replace '(?s)/\*.*?\*/',''
    $lines = $body.TrimEnd() -split '\r?\n'
    $code = $lines | ForEach-Object { ($_ -replace '//.*$','').Trim() } |
        Where-Object { $_ -and $_ -notmatch '^#' -and $_ -notmatch '^[{}();,]+$' }
    [pscustomobject]@{ File = $file; Lines = $lines.Count; Code = @($code).Count }
}
$rows | Format-Table -AutoSize
$total = ($rows | Measure-Object -Property Code -Sum).Sum
Write-Output "Console C++ physical lines: $(($rows | Measure-Object -Property Lines -Sum).Sum)"
Write-Output "Console C++ source lines (strict): $total"
if ($total -le 1500) { throw 'Below course target' }
