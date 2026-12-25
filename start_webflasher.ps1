$ErrorActionPreference = "Stop"
$docsDir = Join-Path $PSScriptRoot "docs"
$port = 8000
$url = "http://localhost:$port/"

if (-not (Test-Path (Join-Path $docsDir "firmware\fieldbuddy-cores3-merged.bin"))) {
    Write-Host "Hinweis: Firmware-Binary fehlt noch. Bitte zuerst 'pio run' ausfuehren!" -ForegroundColor Yellow
}

Write-Host "Starte lokalen Web-Flasher unter $url" -ForegroundColor Cyan
Write-Host "Zum Beenden Strg+C druecken." -ForegroundColor Gray

Start-Process $url
Set-Location $docsDir
python -m http.server $port --bind 127.0.0.1
