# Einmal: gh auth login  (im Terminal)
# Dann:  powershell -ExecutionPolicy Bypass -File release\PUBLISH_RELEASE.ps1

$ErrorActionPreference = 'Stop'
$zip = Join-Path $PSScriptRoot 'PizzaConn2-MOD_v1.0.0.zip'
$notes = Join-Path $PSScriptRoot 'GITHUB_RELEASE_v1.0.0.md'
if (-not (Test-Path $zip)) { throw "ZIP fehlt: $zip" }

gh release create v1.0.0 $zip `
  --repo Spielhecksler/pc2-train-mod `
  --title 'PizzaConn2-MOD v1.0.0' `
  --notes-file $notes

Write-Host 'Fertig:' (gh release view v1.0.0 --repo Spielhecksler/pc2-train-mod --json url -q .url)