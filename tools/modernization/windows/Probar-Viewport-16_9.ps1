param(
    [switch] $Comprobar,
    [switch] $Ventana,
    [switch] $VerificarEscena,
    [string] $Captura,
    [ValidateRange(0,600)][int] $Segundos = 0
)
$ErrorActionPreference = 'Stop'
$repo = (Resolve-Path (Join-Path $PSScriptRoot '../../..')).Path
$viewer = Join-Path $repo 'build/scroll-nuevo/Release/scroll_play.exe'
$engine = Join-Path $repo 'build/scroll-play/engine/native_probe.exe'
$out = Join-Path $repo 'build/viewport'
$preview = Join-Path $repo 'build/scroll-nuevo/Release/viewport_preview.exe'
$devRoot = [Environment]::GetEnvironmentVariable('OPENFODDER_DEV_ROOT','User')
if (!$devRoot) { throw 'Falta OPENFODDER_DEV_ROOT.' }
# Existing read-only resources only; no SCR60 presentation, catalogs or flags.
$data = Join-Path $devRoot 'private/cd32-scr60-review-v2/data'
foreach ($file in $preview,$viewer,$engine,(Join-Path $data 'Campaigns/Cannon Fodder.ofc')) {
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
$game = $null; $display = $null; $observer = $null
try {
    $env:USERPROFILE = Join-Path $session 'profile'
    $id = [Guid]::NewGuid().ToString('N')
    $argsViewer = @('--camera-feed',$id,'--seconds',"$Segundos")
    $argsViewer+=@('--scene-feed',$id,'--play-feed',$id)

    if($VerificarEscena) { $argsViewer+='--verify-scene-gpu' }

    if ($Ventana) { $argsViewer += @('--window','--size','1280','720') }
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
    $observerArgs = @('--wide-preview','--camera-feed',$id,'--scene-feed',$id,'--play-feed',$id,'--window','--size','1280','720','--seconds',"$Segundos")
    if($VerificarEscena) { $observerArgs+='--verify-scene-gpu' }
    if($Captura) { $observerArgs+=@('--screenshot',('"'+[IO.Path]::GetFullPath($Captura)+'"')) }
    $observer = Start-Process -FilePath $preview -ArgumentList $observerArgs -WorkingDirectory $session -WindowStyle Normal -PassThru -RedirectStandardOutput (Join-Path $session 'preview.log') -RedirectStandardError (Join-Path $session 'preview-error.log')
    $observerHandle = $observer.Handle
    $observerLog = Join-Path $session 'preview.log'
    $observerReady = $false
    for($i=0; $i -lt 100; ++$i) {
        if($observer.HasExited) { throw 'El visor B se cerro antes de conectar.' }
        if(Test-Path -LiteralPath $observerLog) { $observerReady=(Get-Content -LiteralPath $observerLog -Raw) -match 'CAMERA_FEED_READY' }
        if($observerReady) { break }
        Start-Sleep -Milliseconds 50
    }
    if(!$observerReady) { throw 'El visor B no confirmo su conexion de solo lectura.' }
    Write-Output 'B: SOLO VER. TAB alterna encuadre clasico/16:9; F11 maximiza; Esc cierra B. Controles en A. Margenes +32 izquierda/+16 derecha; lineas indican el encuadre clasico.'
    $env:OPENFODDER_CAMERA_FEED = $id
    $env:OPENFODDER_PLAY_FEED=$id
    $env:OPENFODDER_SCENE_FEED=$id
    if($VerificarEscena) { $env:OPENFODDER_SCENE_VERIFY='1' }
    # Original logical viewport and input fit; SCR60 stays disabled.
    $env:OPENFODDER_MISSION_SCREEN_TRANSFORM='1';$env:OPENFODDER_MISSION_SCREEN_FIT='1'
    $argsGame = '--appveyor --window --window-scale 2 --amiga --campaign "Cannon Fodder" --mission 2 --phase 1 --skipbriefing --skipintro --alternate-mouse'

    $empty = Join-Path $session 'empty-input.txt'; [IO.File]::WriteAllText($empty,'')
    $style='Hidden'
    $game = Start-Process -FilePath $engine -ArgumentList $argsGame -WorkingDirectory $data -WindowStyle $style -PassThru -RedirectStandardInput $empty -RedirectStandardOutput (Join-Path $session 'motor.log') -RedirectStandardError (Join-Path $session 'motor-error.log')
    $gameHandle = $game.Handle
    Write-Output 'A: controles originales y audio. P pausa, F11 pantalla completa, Ctrl+Q salir.'
    $display.WaitForExit(); $display.Refresh()
    if($Segundos -gt 0 -and !$observer.HasExited) { $null=$observer.WaitForExit(3000) }
    Get-Content -LiteralPath $viewLog
    if($game.HasExited){$game.Refresh();Write-Output ("Motor exit="+$game.ExitCode)}
    if ($display.ExitCode -ne 0) {
        Get-Content (Join-Path $session 'visor-error.log')
        if(!$game.HasExited) { Write-Output 'Visor detenido: continua en la ventana clasica restaurada.';$game.WaitForExit() }
        throw 'El visor termino con error.'
    }
}
finally {
    foreach ($child in $observer,$game,$display) {
        if ($child -and !$child.HasExited) {
            $null = $child.CloseMainWindow()
            if (!$child.WaitForExit(2000)) { $child.Kill(); $child.WaitForExit() }
        }
    }
    Get-ChildItem Env: | Where-Object { $_.Name -like 'OPENFODDER_*' -or $_.Name -like 'SDL_*' -or $_.Name -eq 'USERPROFILE' } | ForEach-Object { Remove-Item -LiteralPath ('Env:'+$_.Name) }
    foreach ($name in $saved.Keys) { [Environment]::SetEnvironmentVariable($name,$saved[$name],'Process') }
}
