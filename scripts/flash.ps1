<# Pico-Sloptooth lite - windows powershell flash utility
   Run flash script and follow instructions.
   Your Pico board will be detected and flashed automagically: RPI-RP2 = Pico W, RP2350 = Pico 2W. #>
$ErrorActionPreference = 'Stop'
$dir = Join-Path $PSScriptRoot '..\firmware\prebuilt'

Write-Host '[*] Connect Pico USB while holding BOOTSEL. Waiting for connection...'
for ($i = 0; $i -lt 120; $i++) {
  $v = Get-Volume -ErrorAction SilentlyContinue |
       Where-Object { $_.FileSystemLabel -match '^(RPI-RP2|RP2350)$' } |
       Select-Object -First 1
  if ($v) {
    $uf2 = if ($v.FileSystemLabel -eq 'RP2350') { 'picolink-lite-pico2_w.uf2' } else { 'picolink-lite-pico_w.uf2' }
    $src = Join-Path $dir $uf2
    if (-not (Test-Path $src)) { throw "UF2 not found: $src" }
    Write-Host ("[*] {0} board on {1}: — flashing {2}" -f $v.FileSystemLabel, $v.DriveLetter, $uf2)
    Copy-Item $src "$($v.DriveLetter):\" -Force
    Write-Host '[OK] Flash Completed - Rebooting' -ForegroundColor Green
    exit 0
  }
  Start-Sleep 1
}
throw 'TIMED OUT: No boot device found.'
