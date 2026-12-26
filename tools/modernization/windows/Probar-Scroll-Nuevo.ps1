param(
    [switch] $Comprobar,
    [switch] $Ventana,
    [ValidateRange(640,7680)][int] $Ancho = 1280,
    [ValidateRange(450,4320)][int] $Alto = 900,
    [ValidateRange(0,3600)][int] $Segundos = 0,
    [switch] $SinVSync
)
$ErrorActionPreference = 'Stop'
$repo = (Resolve-Path (Join-Path $PSScriptRoot '../../..')).Path
$out = Join-Path $repo 'build/scroll-nuevo'
$devRoot = [Environment]::GetEnvironmentVariable('OPENFODDER_DEV_ROOT','User')
if (!$devRoot) { throw 'Falta OPENFODDER_DEV_ROOT: se necesita el SDL 3.4 ya instalado.' }
$sdl = Join-Path $devRoot 'deps/SDL3-3.4.0/cmake'
if (!(Test-Path -LiteralPath (Join-Path $sdl 'SDL3Config.cmake'))) { throw 'No se encuentra el SDK SDL 3.4 existente.' }
$cmake = Get-Command cmake -ErrorAction SilentlyContinue | Select-Object -ExpandProperty Source -First 1
if (!$cmake) {
    $vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio/Installer/vswhere.exe'
    if (!(Test-Path -LiteralPath $vswhere)) { throw 'No se encuentra CMake ni vswhere.' }
    $vs = & $vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    if (!$vs) { throw 'No se encuentra el Visual Studio C++ existente.' }
    $cmake = Join-Path $vs 'Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin/cmake.exe'
}
New-Item -ItemType Directory -Force -Path $out | Out-Null
$buildLog = Join-Path $out 'build.log'
& $cmake -S (Join-Path $repo 'tools/modernization/scroll_new') -B $out -G 'Visual Studio 17 2022' -A x64 "-DSDL3_DIR=$sdl" *> $buildLog
if ($LASTEXITCODE -ne 0) { Get-Content $buildLog -Tail 25; throw 'Fallo al configurar el prototipo.' }
& $cmake --build $out --config Release --parallel 2 *>> $buildLog
if ($LASTEXITCODE -ne 0) { Get-Content $buildLog -Tail 25; throw 'Fallo al compilar el prototipo.' }
$exe = Join-Path $out 'Release/scroll_nuevo.exe'
if ($Comprobar) { Write-Output 'PASS: prototipo SDL 3 independiente compilado; pendiente valoracion visual.'; exit 0 }
$arguments = @('--size', "$Ancho", "$Alto", '--seconds', "$Segundos")
if ($Ventana) { $arguments += '--window' }
if ($SinVSync) { $arguments += '--no-vsync' }
Write-Output 'Prototipo independiente. TAB auto; 1/2/3 H/V/D; flechas/WASD; espacio pausa; F11 ventana; Esc salir.'
Write-Output 'Al cerrar se muestran las medidas; el ultimo ensayo queda en build/scroll-nuevo/ultimo-ensayo.log.'
$stdout = Join-Path $out 'ultimo-ensayo.log'
$stderr = Join-Path $out 'ultimo-error.log'
$process = Start-Process -FilePath $exe -ArgumentList $arguments -WorkingDirectory $out -WindowStyle Normal -PassThru -RedirectStandardOutput $stdout -RedirectStandardError $stderr
$processHandle = $process.Handle
$process.WaitForExit(); $process.Refresh()
Get-Content -LiteralPath $stdout
if ($process.ExitCode -ne 0) { Get-Content -LiteralPath $stderr; throw "El prototipo termino con error $($process.ExitCode)." }
