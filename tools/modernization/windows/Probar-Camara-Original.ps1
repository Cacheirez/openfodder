param(
    [switch] $Comprobar,
    [switch] $Ventana,
    [switch] $Escena,
    [switch] $Jugar,
    [switch] $Panoramico,
    [switch] $EncuadreCompleto,
    [switch] $Protagonistas,
    [switch] $Enemigos,
    [switch] $Sesion,
    [switch] $Original,
    [switch] $VerificarEscena,
    [string] $Captura,
    [ValidateRange(0,600)][int] $Segundos = 0
)
$ErrorActionPreference = 'Stop'
if($Original) { $Sesion=$true }
if($Sesion) { $Enemigos=$true }
if($Enemigos) { $Protagonistas=$true }
$repo = (Resolve-Path (Join-Path $PSScriptRoot '../../..')).Path
$out = Join-Path $repo 'build/scroll-camera'
$viewer = Join-Path $repo 'build/scroll-nuevo/Release/scroll_camera.exe'
if($Escena) { $out=Join-Path $repo 'build/scroll-scene';$viewer=Join-Path $repo 'build/scroll-nuevo/Release/scroll_scene.exe' }
if($Jugar) { $Escena=$true;$out=Join-Path $repo 'build/scroll-play';$viewer=Join-Path $repo 'build/scroll-nuevo/Release/scroll_play.exe' }
$engine = Join-Path $out 'engine/native_probe.exe'
if($Panoramico) {
    if(!$Jugar) { throw 'El piloto 16:9 requiere -Jugar en M2P1.' }
    $out=Join-Path $repo 'build/viewport-play'
    $viewer=Join-Path $repo 'build/scroll-nuevo/Release/viewport_play.exe'
}
if($EncuadreCompleto) {
    if(!$Panoramico) { throw 'El encuadre completo requiere -Panoramico.' }
    $out=Join-Path $repo 'build/viewport-fit'
    $viewer=Join-Path $repo 'build/scroll-nuevo/Release/viewport_fit.exe'
    $engine=Join-Path $out 'engine/native_probe.exe'
}
$devRoot = [Environment]::GetEnvironmentVariable('OPENFODDER_DEV_ROOT','User')
if (!$devRoot) { throw 'Falta OPENFODDER_DEV_ROOT.' }
# Existing read-only resources only; no SCR60 presentation, catalogs or flags.
$data = Join-Path $devRoot 'private/cd32-scr60-review-v2/data'
if($Protagonistas) {
    if(!$EncuadreCompleto -or !$Jugar) { throw 'El piloto de protagonistas requiere jugar en el encuadre completo M2P1.' }
    $out=Join-Path $repo 'build/art-viewport'
    $engine=Join-Path $out 'engine/native_probe.exe'
    $viewer=Join-Path $repo 'build/scroll-nuevo/Release/viewport_player_art.exe'
    $manifest=Join-Path $repo 'build/art-viewport/candidate-31/12x/candidate-manifest.json'
    if(!(Test-Path -LiteralPath $manifest -PathType Leaf)) { throw 'Falta el paquete cualificado de protagonistas.' }
    if((Get-FileHash -LiteralPath $manifest -Algorithm SHA256).Hash -ne '645145B72B5D715535C8ABAAB7742981DB9C5BE51CBE84F851D34E37FF79BF9D') {
        throw 'El manifiesto de protagonistas no coincide con el candidato cualificado.'
    }
    if($Enemigos) {
        $out=Join-Path $repo 'build/enemy5-viewport'
        $engine=Join-Path $out 'diagnostic-quiet/engine/native_probe.exe'
        $viewer=Join-Path $out 'diagnostic-quiet/viewer/viewport_player_art.exe'
        $manifest=Join-Path $out 'candidate/12x/candidate-manifest.json'
        if(!(Test-Path -LiteralPath $manifest -PathType Leaf) -or (Get-FileHash -LiteralPath $manifest -Algorithm SHA256).Hash -ne '6816C4913AF023BD5AEA8DD3E81EC022DF94D48C38E5F0B630EA0F4BE197D933') {
            throw 'Falta el manifiesto cualificado de enemigos tipo 5 o no coincide.'
        }
    }
}
if($Sesion) {
    $out=Join-Path $repo 'build/session-cd32'
    $viewer=Join-Path $out 'viewer/Release/viewport_session.exe'
}
if($Original) {
    $out=Join-Path $repo 'build/cd32-original-interactive'
    $engine=Join-Path $out 'engine/native_probe.exe'
    $viewer=Join-Path $out 'viewer/Release/viewport_session.exe'
}
foreach ($file in $viewer,$engine,(Join-Path $data 'Campaigns/Cannon Fodder.ofc')) {
    if (!(Test-Path -LiteralPath $file -PathType Leaf)) { throw ('Falta '+[IO.Path]::GetFileName($file)) }
}
if ($Comprobar) { Write-Output 'PASS: visor, motor y datos CD32 disponibles para el modo solicitado.'; exit 0 }
$session = Join-Path $out ('sesion-'+[DateTime]::UtcNow.ToString('yyyyMMdd-HHmmss'))
New-Item -ItemType Directory -Path $session,(Join-Path $session 'profile') | Out-Null
$saved = @{}
Get-ChildItem Env: | Where-Object { $_.Name -like 'OPENFODDER_*' -or $_.Name -like 'SDL_*' -or $_.Name -eq 'USERPROFILE' } | ForEach-Object {
    $saved[$_.Name] = $_.Value
    Remove-Item -LiteralPath ('Env:'+$_.Name)
}
$game = $null; $display = $null
try {
    $env:USERPROFILE = Join-Path $session 'profile'
    $id = [Guid]::NewGuid().ToString('N')
    $argsViewer = @('--camera-feed',$id,'--seconds',"$Segundos")
    if($Panoramico) { $argsViewer+='--wide-play' }
    if($EncuadreCompleto) { $argsViewer+='--wide-fit' }
    if($Escena) { $argsViewer+=@('--scene-feed',$id) }
    if($Jugar) { $argsViewer+=@('--play-feed',$id) }
    if($VerificarEscena) { $argsViewer+='--verify-scene-gpu' }
    if($Captura) { $argsViewer+=@('--screenshot',('"'+[IO.Path]::GetFullPath($Captura)+'"')) }
    if($Protagonistas) { $argsViewer+=@('--player-art',('"'+$manifest+'"')) }
    if($Enemigos) { $argsViewer+='--enemy-type5' };if($Sesion) { $argsViewer+='--session' }
    if($Original) { $argsViewer+=@('--retail-session','--blood-art','--wide-input') }
    if ($Ventana) { $argsViewer += @('--window','--size','1920','1080') }
    $viewLog = Join-Path $session 'visor.log'
    $display = Start-Process -FilePath $viewer -ArgumentList $argsViewer -WorkingDirectory $session -WindowStyle Normal -PassThru -RedirectStandardOutput $viewLog -RedirectStandardError (Join-Path $session 'visor-error.log')
    $displayHandle = $display.Handle
    $ready = $false
    for ($i=0; $i -lt 100; ++$i) {
        if ($display.HasExited) { throw 'El visor se cerro antes de conectar la camara.' }
        if (Test-Path -LiteralPath $viewLog) { $ready = (Get-Content -LiteralPath $viewLog -Raw) -match 'CAMERA_FEED_READY' }
        if ($ready) { break }
        Start-Sleep -Milliseconds 50
    }
    if (!$ready) { throw 'El visor no confirmo su intercambio de camara.' }
    if($Original) { $env:OPENFODDER_SCENE_BLOOD_ART='1';$env:OPENFODDER_SCENE_COMPACT_ART='1' }
    $env:OPENFODDER_CAMERA_FEED = $id
    if($EncuadreCompleto) { $env:OPENFODDER_SCENE_WIDE='1' }
    if($Protagonistas) { $env:OPENFODDER_SCENE_PLAYER_ART=$manifest }
    if($Enemigos) { $env:OPENFODDER_SCENE_ENEMY5_ART='1' }
    if($Jugar) { $env:OPENFODDER_PLAY_FEED=$id }
    if($Escena) {
        $env:OPENFODDER_SCENE_FEED=$id
        if($VerificarEscena) { $env:OPENFODDER_SCENE_VERIFY='1' }
        # Existing classic fit policy: maximise/resize the input window without
        # changing logical viewport size; no SCR60 presentation is enabled.
        $env:OPENFODDER_MISSION_SCREEN_TRANSFORM='1';$env:OPENFODDER_MISSION_SCREEN_FIT='1'
    }
    $argsGame = '--appveyor --window --window-scale 2 --amiga --campaign "Cannon Fodder" --mission 2 --phase 1 --skipbriefing --skipintro --nosound --alternate-mouse'
    if($Jugar) { $argsGame=$argsGame.Replace(' --nosound','') }
    if($Sesion) { $argsGame=$argsGame.Replace(' --skipbriefing','') }
    if($Original) {
        $argsGame='--appveyor --window --window-scale 2 --amiga --campaign "Cannon Fodder" --skipintro=false --skiphill=false --skipbriefing=false --skipservice=false --unit-test=false --alternate-mouse'
    }
    $empty = Join-Path $session 'empty-input.txt'; [IO.File]::WriteAllText($empty,'')
    $style=if($Jugar){'Hidden'}else{'Normal'}
    $game = Start-Process -FilePath $engine -ArgumentList $argsGame -WorkingDirectory $data -WindowStyle $style -PassThru -RedirectStandardInput $empty -RedirectStandardOutput (Join-Path $session 'motor.log') -RedirectStandardError (Join-Path $session 'motor-error.log')
    $gameHandle = $game.Handle
    if($Original) { Write-Output 'Jugar CD32 desde el inicio original. P pausa, espacio arma, Esc nativo, F11 pantalla completa, Ctrl+Q salir. Ventana maximizable.' }
    elseif($Jugar) { Write-Output 'Jugar CD32 M2P1 desde el visor. P pausa, espacio arma, Esc nativo, F11 pantalla completa, Ctrl+Q salir. Ventana maximizable.' }
    elseif($Escena) { Write-Output 'Escena CD32 M2P1 en GPU; entrada en ventana clasica. Ambas ventanas permiten maximizar.' }
    else { Write-Output 'Camara original en vivo sobre terreno sintetico. M2P1 interactiva; entrada solo en ventana clasica.' }
    if(!$Jugar) { Write-Output 'Espacio pausa solo el visor; F11 ventana; Esc cierra. La fase 1 aceptada se conserva.' }
    if($Original) { Write-Output 'CD32 original: intro, reclutamiento, briefing y cierres nativos. Tramo inicial M1P1 a M2P2; validacion jugando pendiente.' }
    elseif($Sesion) { Write-Output 'SESION.CD32.1: M2P1 a M2P2 y reintento por flujo original. Sin victoria artificial; validacion jugando pendiente.' }
    elseif($Panoramico) { Write-Output '16:9: HUD y zona entre lineas interactivos; los margenes laterales son de observacion. Piloto limitado a M2P1.' }
    if($Original) { Write-Output 'Mapas estrechos: vista nativa centrada; mapas amplios: encuadre 16:9 vigente. Escenario 16:9 completo interactivo; HUD y UI nativos.' }
    elseif($EncuadreCompleto) { Write-Output 'Encuadre completo: HUD 48 + escenario 352, sin franja; camara visual ajustada a bordes. UI original sobre el escenario panoramico.' }
    if($Original) { Write-Output 'TAB: A clasico / B protagonistas y enemigos tipo 5 con sombras y sangre vigente. Otros efectos y terreno clasicos.' }
    elseif($Enemigos) { Write-Output 'TAB: A clasico / B protagonistas y enemigos tipo 5 con sombras. Otros actores y terreno clasicos.' }
    elseif($Protagonistas) { Write-Output 'TAB: A clasico / B protagonistas con sombras. Enemigos y terreno clasicos.' }
    if($Sesion) {
        while(!$display.WaitForExit(250) -and !$game.HasExited) {}
        if($game.HasExited -and !$display.HasExited) {
            $null=$display.CloseMainWindow()
            if(!$display.WaitForExit(3000)) { throw 'El visor no termino tras salir el motor.' }
        }
    }else { $display.WaitForExit() }
    $display.Refresh()
    Get-Content -LiteralPath $viewLog
    if($game.HasExited){$game.Refresh();Write-Output ("Motor exit="+$game.ExitCode)}
    if ($display.ExitCode -ne 0) {
        Get-Content (Join-Path $session 'visor-error.log')
        if($Jugar -and !$game.HasExited) { Write-Output 'Visor detenido: continua en la ventana clasica restaurada.';$game.WaitForExit() }
        throw 'El visor termino con error.'
    }
}
finally {
    foreach ($child in $game,$display) {
        if ($child -and !$child.HasExited) {
            $null = $child.CloseMainWindow()
            if (!$child.WaitForExit(2000)) { $child.Kill(); $child.WaitForExit() }
        }
    }
    Get-ChildItem Env: | Where-Object { $_.Name -like 'OPENFODDER_*' -or $_.Name -like 'SDL_*' -or $_.Name -eq 'USERPROFILE' } | ForEach-Object { Remove-Item -LiteralPath ('Env:'+$_.Name) }
    foreach ($name in $saved.Keys) { [Environment]::SetEnvironmentVariable($name,$saved[$name],'Process') }
}
