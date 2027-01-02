# Run all executables start with "bench_" (including subdirectories)
Get-ChildItem -Path . -Filter "bench_*.exe" -File -Recurse | ForEach-Object {
    $exe = $_.FullName
    Write-Host "Running benchmark: $exe"
    & $exe
}
