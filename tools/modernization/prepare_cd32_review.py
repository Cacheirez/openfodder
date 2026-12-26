"""Prepare a private local CD32 M1P1 review, not a distributable game package."""
import argparse
import hashlib
import json
from pathlib import Path
import shutil

from prepare_ground_shadows import require_cd32_ground_shadows

EXE = '181614177ad717f463d443d68a8272ec0effd1acfd5de9b993a5f8d3869f9f62'
SDL = '167790565d69e62a3ba357a22299cb10a8480452a9f392524fefe127779143c8'


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def launcher_bytes():
    # Isolate built-in Windows modules from a parent PowerShell 7/Codex host.
    # setlocal changes this batch process only; execution policy is untouched.
    return (b'@echo off\r\nsetlocal\r\n'
        b'set "PSModulePath=%SystemRoot%\\System32\\WindowsPowerShell\\v1.0\\Modules"\r\n'
        b'"%SystemRoot%\\System32\\WindowsPowerShell\\v1.0\\powershell.exe" -NoLogo -NoProfile -File "%~dp0Probar-CD32-M1P1.ps1" %*\r\n'
        b'set "pilotExit=%errorlevel%"\r\n'
        b'if not "%pilotExit%"=="0" pause\r\n'
        b'exit /b %pilotExit%\r\n')


SCRIPT = r'''param(
    [ValidateSet('hibrido','clasico')][string] $Modo = 'hibrido',
    [ValidateSet(8,12)][int] $Densidad = 12,
    [switch] $Comprobar
)
$ErrorActionPreference = 'Stop'
$devRoot = [Environment]::GetEnvironmentVariable('OPENFODDER_DEV_ROOT','User')
if (!$devRoot -or [IO.Path]::GetFullPath($devRoot).TrimEnd('\') -ne $PSScriptRoot.TrimEnd('\')) {
    throw 'La raiz permanente no coincide con OPENFODDER_DEV_ROOT del usuario.'
}
$review = Join-Path $devRoot 'private/cd32-review-v1'
$meta = Get-Content -LiteralPath (Join-Path $review 'prepared-review.json') -Raw | ConvertFrom-Json
$exe = Join-Path $review 'bin/native_probe.exe'
$data = Join-Path $review 'data'
function Check-Hash([string] $Path,[string] $Expected) {
    if (!(Test-Path -LiteralPath $Path -PathType Leaf) -or
        (Get-FileHash -LiteralPath $Path -Algorithm SHA256).Hash -ne $Expected) {
        throw "Archivo ausente o distinto del comprobado: $Path"
    }
}
Check-Hash $exe $meta.executable_sha256
Check-Hash (Join-Path $review 'bin/SDL3.dll') $meta.sdl_sha256
Check-Hash (Join-Path $data 'Campaigns/Cannon Fodder.ofc') $meta.campaign_sha256
$editions = @(Get-ChildItem -LiteralPath (Join-Path $data 'Data') -Directory | Select-Object -ExpandProperty Name)
if ($editions.Count -ne 2 -or 'Amiga_CD' -notin $editions -or 'Plus' -notin $editions) {
    throw 'La copia de revision debe contener solo Amiga_CD y Plus.'
}
$native = Get-Content -LiteralPath (Join-Path $review 'private-data-hashes.json') -Raw | ConvertFrom-Json
foreach ($file in $native.PSObject.Properties) { Check-Hash (Join-Path $data ('Data/Amiga_CD/'+$file.Name)) $file.Value }
$campaign = Get-Content -LiteralPath (Join-Path $data 'Campaigns/Cannon Fodder.ofc') -Raw | ConvertFrom-Json
if ($campaign.Missions[0].Phases[0].MapName -ne 'mapm1') { throw 'Fase original inesperada.' }
$manifest = Join-Path $review "candidate/${Densidad}x/candidate-manifest.json"
if ($Modo -eq 'hibrido') {
    $qualified = $meta.densities.PSObject.Properties[[string]$Densidad].Value
    Check-Hash $manifest $qualified.manifest_sha256
    $registry = Get-Content -LiteralPath $manifest -Raw | ConvertFrom-Json
    if ($registry.version -ne 4 -or $registry.density -ne $Densidad -or $registry.assets.Count -ne 486 -or
        $registry.player_catalog.poses.Count -ne 339 -or $registry.enemy_catalog.poses.Count -ne 679 -or
        $registry.blood_catalog.poses.Count -ne 16 -or $registry.impact_catalog.poses.Count -ne 16) { throw 'Contrato de candidato inesperado.' }
    foreach ($catalog in $registry.player_catalog,$registry.enemy_catalog) {
        foreach ($hash in 'a719cea74bca20ceffe0f7eeac16a2bb24b08f97b689f7d157281477e85bf215','5def56ebf92634cbc2472d4bce87000f48638e9a50d1261df807ec8f9ebe63bb') {
            if (@($catalog.native_resources | Where-Object { $_.sha256 -eq $hash -and $_.format -eq 1 }).Count -ne 1) { throw 'Falta banco CD32 cualificado.' }
        }
    }
    $bytes = 0L
    foreach ($asset in $registry.assets) {
        if ([IO.Path]::GetFileName($asset.file) -ne $asset.file) { throw 'Ruta de activo no permitida.' }
        Check-Hash (Join-Path (Split-Path -Parent $manifest) $asset.file) $asset.sha256
        $bytes += [long]$asset.width * [long]$asset.height * [long]$asset.density * [long]$asset.density * 4L
    }
    if ($bytes -ne $qualified.rgba_bytes -or $bytes -gt 67108864L) { throw 'Presupuesto RGBA inesperado.' }
}
if ($Comprobar) { Write-Output "PASS preflight CD32 M1P1; modo $Modo; densidad $Densidad. Revision jugando pendiente."; exit 0 }
$stamp = [DateTime]::UtcNow.ToString('yyyyMMdd-HHmmss-fff')+'Z'
$session = Join-Path $review ('sessions/'+$stamp+'-'+$Modo)
New-Item -ItemType Directory -Path $session,(Join-Path $session 'traces'),(Join-Path $session 'native'),(Join-Path $session 'profile') | Out-Null
# Change this launcher process only; never rewrite user/global settings here.
Get-ChildItem Env: | Where-Object { $_.Name -like 'OPENFODDER_*' -or $_.Name -like 'SDL_*' } | ForEach-Object { Remove-Item -LiteralPath ('Env:'+$_.Name) }
$env:SDL_RENDER_DRIVER = 'software'
$env:USERPROFILE = Join-Path $session 'profile'
$env:OPENFODDER_TRACE_DIR = Join-Path $session 'traces'
$env:OPENFODDER_SOLDIER_HD = '0'
# Fitted presentation requires absolute mouse input for safe inverse mapping.
# Enable the existing resizable-window path in both hybrid and classic modes.
$env:OPENFODDER_MISSION_SCREEN_TRANSFORM = '1'
$env:OPENFODDER_MISSION_SCREEN_FIT = '1'
if ($Modo -eq 'hibrido') {
    foreach ($flag in 'PLAYER_CATALOG','ENEMY_CATALOG','BLOOD_CATALOG','BLOOD_DIRECTIONS','IMPACT_CATALOG','IMPACT_VARIANTS',
        'PRESENT_MISSION_LAYERS','CAPTURE_SOLDIER','SOLDIER_ORDERED_HYBRID','ORDERED_COVERAGE','ORDERED_KEYS','HD_DIAGNOSTICS',
        'MISSION_SCREEN_TRANSFORM','MISSION_SCREEN_FIT','BLOOD_BIRTH_TRACE','BLOOD_DIRECTION_TRACE','IMPACT_BIRTH_TRACE') {
        [Environment]::SetEnvironmentVariable(('OPENFODDER_'+$flag),'1','Process')
    }
    $env:OPENFODDER_SOLDIER_HD = [string]$Densidad
    $env:OPENFODDER_SOLDIER_ORDERED_CLASSIC_ENEMIES = '0'
    $env:OPENFODDER_SOLDIER_ORDERED_MANIFEST = $manifest
    $env:OPENFODDER_NATIVE_WALK_OUT = Join-Path $session 'native'
}
$arguments = '--appveyor --nosound --window --window-scale 3 --alternate-mouse --amiga --campaign "Cannon Fodder" --mission 1 --phase 1 --skipbriefing'
@{mode=$Modo;density=$Densidad;scope='Original CD32 M1P1/mapm1';executable_sha256=$meta.executable_sha256;
  manifest_sha256=if($Modo -eq 'hibrido'){$qualified.manifest_sha256}else{$null};arguments=$arguments} |
    ConvertTo-Json | Set-Content -LiteralPath (Join-Path $session 'session.json') -Encoding UTF8
Write-Output 'Piloto local CD32 M1P1: terreno clasico, sonido desactivado. Cierra al terminar esta primera fase.'
Write-Output "Modo $Modo; registros: $session"
$game = Start-Process -FilePath $exe -ArgumentList $arguments -WorkingDirectory $data -WindowStyle Normal -PassThru `
    -RedirectStandardOutput (Join-Path $session 'stdout.log') -RedirectStandardError (Join-Path $session 'engine.log') `
    -RedirectStandardInput (Join-Path $review 'empty-input.txt')
# Retain the native handle before waiting: Windows PowerShell may otherwise
# expose a null ExitCode after the child has already closed.
$gameHandle = $game.Handle
$game.WaitForExit()
$game.Refresh()
$gameExit = $game.ExitCode
if ($null -eq $gameExit) {
    'unknown' | Set-Content -LiteralPath (Join-Path $session 'exit-code.txt')
    throw 'No se pudo recuperar el codigo de salida; conservar registros de la sesion.'
}
$gameExit | Set-Content -LiteralPath (Join-Path $session 'exit-code.txt')
Write-Output "Sesion finalizada. Revision visual/jugable pendiente; registros en $session"
exit $gameExit
'''


def prepare(root):
    config = root/'environment/local-config.json'
    assert config.is_file()
    out = root/'private/cd32-review-v1'
    assert not out.exists(), 'Preserve every previous review'
    old = root/'private/cd32-active-census'
    assert sha(old/'classic/native_probe.exe') == EXE and sha(old/'classic/SDL3.dll') == SDL
    densities = {}
    for density in (8,12):
        base = root/f'private/cd32-pilot-candidate-v2/{density}x'
        summary = json.loads((base/'cd32-preparation.json').read_text())
        manifest = json.loads((base/'candidate-manifest.json').read_text())
        assert sha(base/'candidate-manifest.json') == summary['manifest_sha256']
        assert manifest['density'] == density and len(manifest['assets']) == 486
        require_cd32_ground_shadows(manifest)
        for asset in manifest['assets']:
            assert Path(asset['file']).name == asset['file'] and sha(base/asset['file']) == asset['sha256']
        densities[str(density)] = dict(manifest_sha256=summary['manifest_sha256'],rgba_bytes=summary['rgba_bytes'])
    (out/'bin').mkdir(parents=True)
    for name in ('native_probe.exe','SDL3.dll'):
        shutil.copyfile(old/'classic'/name,out/'bin'/name)
    for folder in ('Data','Campaigns','Scripts'):
        shutil.copytree(old/'data'/folder,out/'data'/folder)
    for density in (8,12):
        base = root/f'private/cd32-pilot-candidate-v2/{density}x'
        target = out/f'candidate/{density}x';target.mkdir(parents=True)
        manifest = json.loads((base/'candidate-manifest.json').read_text())
        for asset in manifest['assets']:
            shutil.copyfile(base/asset['file'],target/asset['file'])
        shutil.copyfile(base/'candidate-manifest.json',target/'candidate-manifest.json')
    native = {p.name:sha(p) for p in (out/'data/Data/Amiga_CD').iterdir() if p.is_file()}
    assert len(native) == 277
    (out/'private-data-hashes.json').write_text(json.dumps(native,indent=2)+'\n')
    (out/'empty-input.txt').write_bytes(b'')
    result = dict(schema=1,scope='Original Cannon Fodder CD32 M1P1/mapm1, local review only',
        executable_sha256=EXE,sdl_sha256=SDL,densities=densities,
        campaign_sha256=sha(out/'data/Campaigns/Cannon Fodder.ofc'),
        limitations=['No automated visual/gameplay acceptance','No sound, matching the qualified experimental binary',
                     'Close after first phase; subsequent campaign phases outside this pilot'])
    (out/'prepared-review.json').write_text(json.dumps(result,indent=2)+'\n')
    ps1 = root/'Probar-CD32-M1P1.ps1'
    cmd = root/'PROBAR_CD32_M1P1.cmd'
    classic = root/'PROBAR_CD32_M1P1_CLASICO.cmd'
    assert not ps1.exists() and not cmd.exists() and not classic.exists()
    ps1.write_text(SCRIPT,encoding='utf-8')
    # Do not freeze a versioned Codex dependency returned by PATH discovery.
    # The script supports the Windows PowerShell 5.1 installed with Windows.
    cmd.write_bytes(launcher_bytes())
    classic.write_bytes(
        b'@echo off\r\ncall "%~dp0PROBAR_CD32_M1P1.cmd" -Modo clasico %*\r\n')
    print('Prepared independent local CD32 review; run hybrid/classic -Comprobar before delivery')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--dev-root',type=Path,required=True)
    prepare(parser.parse_args().dev_root.resolve())
