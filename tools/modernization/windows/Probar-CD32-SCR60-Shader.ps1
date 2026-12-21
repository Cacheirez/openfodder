param(
    [Parameter(Mandatory=$true)][string] $Exe,
    [ValidateSet('shader','control')][string] $Modo = 'shader',
    [switch] $Comprobar
)
$ErrorActionPreference='Stop'
$Exe=(Resolve-Path -LiteralPath $Exe).Path
$devRoot=[Environment]::GetEnvironmentVariable('OPENFODDER_DEV_ROOT','User')
if (!$devRoot) { throw 'Falta OPENFODDER_DEV_ROOT.' }
# Reuse the qualified private data/art checks; never overwrite that pilot.
& pwsh -NoProfile -File (Join-Path $PSScriptRoot 'Probar-CD32-SCR60.ps1') -Comprobar -RegistrarScroll
if ($LASTEXITCODE -ne 0) { throw 'Fallo del preflight de datos y recursos.' }
$review=Join-Path $devRoot 'private/cd32-scr60-review-v2'
$meta=Get-Content -LiteralPath (Join-Path $review 'prepared-review.json') -Raw | ConvertFrom-Json
if ((Get-FileHash (Join-Path (Split-Path $Exe) 'SDL3.dll') -Algorithm SHA256).Hash -ne $meta.sdl_sha256) {
    throw 'SDL distinto al entorno cualificado.'
}
if ($Comprobar) { Write-Output "PASS preflight prototipo GPU ($Modo); aceptacion jugando pendiente."; exit 0 }
$repo=(Resolve-Path (Join-Path $PSScriptRoot '../../..')).Path
$session=Join-Path $repo ('build/scr60/shader-interactive-'+[DateTime]::UtcNow.ToString('yyyyMMdd-HHmmss-fff'))
New-Item -ItemType Directory -Path $session,(Join-Path $session 'profile'),(Join-Path $session 'traces'),(Join-Path $session 'scroll-trace') | Out-Null
Get-ChildItem Env: | Where-Object { $_.Name -like 'OPENFODDER_*' -or $_.Name -like 'SDL_*' } | ForEach-Object { Remove-Item -LiteralPath ('Env:'+$_.Name) }
$env:USERPROFILE=Join-Path $session 'profile'
$env:OPENFODDER_TRACE_DIR=Join-Path $session 'traces'
$env:SCR60_SCROLL_TRACE_DIR=Join-Path $session 'scroll-trace'
foreach ($flag in 'MISSION_SCREEN_TRANSFORM','MISSION_SCREEN_FIT','PLAYER_CATALOG','ENEMY_CATALOG','BLOOD_CATALOG','BLOOD_DIRECTIONS','IMPACT_CATALOG','IMPACT_VARIANTS','PRESENT_MISSION_LAYERS','CAPTURE_SOLDIER','SOLDIER_ORDERED_HYBRID','ORDERED_COVERAGE','HD_DIAGNOSTICS','SCR60_RETAIN','SCR60_VALIDATE','SCR60_VISUAL') {
    [Environment]::SetEnvironmentVariable(('OPENFODDER_'+$flag),'1','Process')
}
$env:OPENFODDER_SOLDIER_HD='12'
$env:OPENFODDER_SOLDIER_ORDERED_MANIFEST=Join-Path $review 'candidate/12x/candidate-manifest.json'
$env:OPENFODDER_SCR60_SHADER=if ($Modo -eq 'shader') {'1'} else {'control'}
$arguments='--appveyor --window --window-scale 3 --alternate-mouse --amiga --campaign "Cannon Fodder" --mission 2 --phase 1 --skipbriefing --skipintro'
@{prototype=$true;mode=$Modo;candidate_commit=(& git -C $repo rev-parse HEAD);executable_sha256=(Get-FileHash $Exe -Algorithm SHA256).Hash;arguments=$arguments} | ConvertTo-Json | Set-Content (Join-Path $session 'session.json')
Write-Output "Prototipo GPU $Modo; CD32 M2P1, 12x, escala 3. No candidato estable. Sesion: $session"
$game=Start-Process -FilePath $Exe -ArgumentList $arguments -WorkingDirectory (Join-Path $review 'data') -WindowStyle Normal -PassThru -RedirectStandardOutput (Join-Path $session 'stdout.log') -RedirectStandardError (Join-Path $session 'engine.log') -RedirectStandardInput (Join-Path $review 'empty-input.txt')
$gameHandle=$game.Handle
$game.WaitForExit();$game.Refresh();$game.ExitCode | Set-Content (Join-Path $session 'exit-code.txt')
