param(
    [ValidateSet('scroll','nativo','clasico')][string] $Modo = 'scroll',
    [ValidateSet(8,12)][int] $Densidad = 12,
    [switch] $Comprobar
)
$ErrorActionPreference = 'Stop'
$devRoot = [Environment]::GetEnvironmentVariable('OPENFODDER_DEV_ROOT','User')
if (!$devRoot) { throw 'Falta la raiz persistente OPENFODDER_DEV_ROOT del usuario.' }
$review = Join-Path $devRoot 'private/cd32-scr60-review-v1'
$meta = Get-Content -LiteralPath (Join-Path $review 'prepared-review.json') -Raw | ConvertFrom-Json
if (!$Comprobar -and (!$meta.technical_qualified -or !$meta.launch_ready)) { throw 'SCR60 pendiente de cualificacion; conservar el piloto anterior.' }
$exe = Join-Path $review 'bin/native_probe.exe'
$data = Join-Path $review 'data'
function Check-Hash([string] $Path,[string] $Expected) {
    if (!(Test-Path -LiteralPath $Path -PathType Leaf) -or
        (Get-FileHash -LiteralPath $Path -Algorithm SHA256).Hash -ne $Expected) { throw ('Archivo ausente o distinto: '+[IO.Path]::GetFileName($Path)) }
}
Check-Hash $exe $meta.executable_sha256
Check-Hash (Join-Path $review 'bin/SDL3.dll') $meta.sdl_sha256
Check-Hash (Join-Path $data 'Campaigns/Cannon Fodder.ofc') $meta.campaign_sha256
$native = Get-Content -LiteralPath (Join-Path $review 'private-data-hashes.json') -Raw | ConvertFrom-Json
foreach ($file in $native.PSObject.Properties) {
    if ([IO.Path]::GetFileName($file.Name) -ne $file.Name) { throw 'Ruta nativa no permitida.' }
    Check-Hash (Join-Path $data ('Data/Amiga_CD/'+$file.Name)) $file.Value
}
$campaign = Get-Content -LiteralPath (Join-Path $data 'Campaigns/Cannon Fodder.ofc') -Raw | ConvertFrom-Json
if ($campaign.Missions[1].Phases[0].MapName -ne 'mapm2') { throw 'La revision requiere la M2P1 original (mapm2).' }
$manifest = Join-Path $review "candidate/${Densidad}x/candidate-manifest.json"
if ($Modo -ne 'clasico') {
    $qualified = $meta.densities.PSObject.Properties[[string]$Densidad].Value
    Check-Hash $manifest $qualified.manifest_sha256
    $registry = Get-Content -LiteralPath $manifest -Raw | ConvertFrom-Json
    if ($registry.version -ne 4 -or $registry.density -ne $Densidad -or $registry.assets.Count -ne 487) { throw 'Contrato de recursos inesperado.' }
    $bytes = 0L
    foreach ($asset in $registry.assets) {
        if ([IO.Path]::GetFileName($asset.file) -ne $asset.file -and $asset.file -ne "terrain/grass-000-${Densidad}x.rgba") { throw 'Ruta de activo no permitida.' }
        Check-Hash (Join-Path (Split-Path -Parent $manifest) $asset.file) $asset.sha256
        $bytes += [long]$asset.width * [long]$asset.height * [long]$asset.density * [long]$asset.density * 4L
    }
    if ($bytes -ne $qualified.rgba_bytes -or $bytes -gt 67108864L) { throw 'Presupuesto RGBA inesperado.' }
}
if ($Comprobar) { Write-Output "PASS preflight SCR60 CD32 M2P1; modo $Modo; densidad $Densidad. Valoracion jugando pendiente."; exit 0 }
$stamp = [DateTime]::UtcNow.ToString('yyyyMMdd-HHmmss-fff')+'Z'
$session = Join-Path $review ('sessions/'+$stamp+'-'+$Modo)
New-Item -ItemType Directory -Path $session,(Join-Path $session 'traces'),(Join-Path $session 'profile') | Out-Null
# Process environment only; original pilot, data, settings and saves stay separate.
Get-ChildItem Env: | Where-Object { $_.Name -like 'OPENFODDER_*' -or $_.Name -like 'SDL_*' } | ForEach-Object { Remove-Item -LiteralPath ('Env:'+$_.Name) }
$env:USERPROFILE = Join-Path $session 'profile'
$env:OPENFODDER_TRACE_DIR = Join-Path $session 'traces'
$env:OPENFODDER_SOLDIER_HD = '0'
$env:OPENFODDER_MISSION_SCREEN_TRANSFORM = '1'
$env:OPENFODDER_MISSION_SCREEN_FIT = '1'
if ($Modo -ne 'clasico') {
    foreach ($flag in 'PLAYER_CATALOG','ENEMY_CATALOG','BLOOD_CATALOG','BLOOD_DIRECTIONS','IMPACT_CATALOG','IMPACT_VARIANTS',
        'PRESENT_MISSION_LAYERS','CAPTURE_SOLDIER','SOLDIER_ORDERED_HYBRID','ORDERED_COVERAGE','HD_DIAGNOSTICS') {
        [Environment]::SetEnvironmentVariable(('OPENFODDER_'+$flag),'1','Process')
    }
    $env:OPENFODDER_SOLDIER_HD = [string]$Densidad
    $env:OPENFODDER_SOLDIER_ORDERED_MANIFEST = $manifest
}
if ($Modo -eq 'scroll') {
    $env:OPENFODDER_SCR60_RETAIN = '1'
    $env:OPENFODDER_SCR60_VALIDATE = '1'
    $env:OPENFODDER_SCR60_VISUAL = '1'
}
$arguments = '--appveyor --window --window-scale 3 --alternate-mouse --amiga --campaign "Cannon Fodder" --mission 2 --phase 1 --skipbriefing --skipintro'
@{mode=$Modo;density=$Densidad;scope='Original CD32 M2P1/mapm2; native logical viewport, classic terrain';executable_sha256=$meta.executable_sha256;
  source_tree=$meta.source_tree;arguments=$arguments} | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $session 'session.json') -Encoding UTF8
Write-Output 'Revision SCR60 M2P1. Comparar scroll/nativo/clasico, pausa P, F11, raton y audio. Cerrar al terminar esta fase.'
Write-Output "Modo $Modo; registros: $session"
$game = Start-Process -FilePath $exe -ArgumentList $arguments -WorkingDirectory $data -WindowStyle Normal -PassThru `
    -RedirectStandardOutput (Join-Path $session 'stdout.log') -RedirectStandardError (Join-Path $session 'engine.log') `
    -RedirectStandardInput (Join-Path $review 'empty-input.txt')
$gameHandle = $game.Handle
$game.WaitForExit();$game.Refresh();$gameExit=$game.ExitCode
if ($null -eq $gameExit) { throw 'Codigo de salida no disponible; conservar registros de la sesion.' }
$gameExit | Set-Content -LiteralPath (Join-Path $session 'exit-code.txt')
Write-Output "Sesion finalizada. Valoracion visual/jugable pendiente; registros en $session"
exit $gameExit
