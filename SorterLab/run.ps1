param([string]$Zig = "zig")
$ErrorActionPreference = "Stop"
Push-Location $PSScriptRoot
try {
    $src = "../SQLiteCoverage/sqlite-amalgamation-3540100"
    $b = Join-Path $env:TEMP ("sorter-" + [guid]::NewGuid())
    New-Item -ItemType Directory $b | Out-Null
    Write-Output "Build directory $b"
    py -3 make.py "$src/sqlite3.c" "$b/candidate.c"
    if ($LASTEXITCODE) { throw "Patch generation failed" }
    foreach ($v in "base","candidate") {
        $file = if ($v -eq "base") { "$src/sqlite3.c" } else { "$b/candidate.c" }
        & $Zig cc -O2 -DNDEBUG -c $file -o "$b/$v.o"
        if ($LASTEXITCODE) { throw "Compilation failed" }
        & $Zig cc -I $src -O2 bench.c "$b/$v.o" -o "$b/$v.exe"
        if ($LASTEXITCODE) { throw "Link failed" }
    }
    py -3 compare.py $b
    if ($LASTEXITCODE) { throw "Comparison failed" }
} finally {
    Pop-Location
}
