$ErrorActionPreference = "Stop"
$docsDir = Join-Path $PSScriptRoot "docs"
$port = 8000
# Unique query string: never show a stale page from the browser cache
$url = "http://localhost:$port/?t=$(Get-Date -Format yyyyMMddHHmmss)"

if (-not (Test-Path (Join-Path $docsDir "firmware\fieldbuddy-cores3-merged-v*.bin"))) {
    Write-Host "Hinweis: Firmware-Binary fehlt noch. Bitte zuerst 'pio run' ausfuehren!" -ForegroundColor Yellow
}

Write-Host "Starte lokalen Web-Flasher unter $url" -ForegroundColor Cyan
Write-Host "Zum Beenden Strg+C druecken." -ForegroundColor Gray

Start-Process $url
python -m http.server $port --bind 127.0.0.1 --directory $docsDir
