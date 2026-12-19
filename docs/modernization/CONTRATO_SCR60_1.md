# SCR60.1 — contrato temporal, entrada y fixture

16-12-2026. Alcance [SCR60.1–4 autorizado](PROPUESTA_SCROLL_VISUAL_60HZ.md).
Base auditada: `2f272100`, árbol Source `a212c48a00dc08b989a2079b423d6c74c7121d91`.
Este bloque fija dependencias; no activa interpolación ni modifica el piloto aceptado.

## Relojes, puntos y propiedad

| Dominio comprobado | Fuente y comportamiento | Contrato SCR60 |
| --- | --- | --- |
| Principal/escritorio | `Start.cpp::start` prepara ventana/renderer y crea solo el trabajador `Interrupt_Sim`; el principal ejecuta `Start`/tests, `Video_Sleep`, conversión, RenderAt/FrameEnd y bombeo SDL | SDL y publicación siguen en el principal; ningún consumidor llama productores ni APIs SDL desde el trabajador |
| Interrupción | `Fodder.cpp::Interrupt_Sim`, `Interrupt_Redraw`: cadencia atómica, mutex de superficie, espera `mVideo_Done`; `Phase_Loop_Interrupt` incrementa contadores, lee entrada, mueve cámara, ejecuta entrada/sonidos y captura productores | Conservar cadencia/handshake. Las presentaciones extra no llaman a ninguna de estas funciones; no sostener el mutex durante su composición/subida |
| Paso de misión | `Phase_Cycle`: fuera de replay espera tres interrupciones y después incrementa `mMission_EngineTicks`; este contador corto no identifica una publicación | Serial lógico propio de 64 bits en ese punto, sin cambiar el contador nativo; varias publicaciones no incrementan el serial |
| Replay | `GetVideoTick` decide si hay ciclo; `DemoRecorded.Tick` avanza en la interrupción. `UnitTesting::RunTests` usa delta cero para acelerar | El replay verifica orden/estados, nunca la frecuencia de escritorio ni la latencia. No derivar tiempos visuales del tiempo acelerado |
| Pausa | `Phase_Paused` conserva su bucle nativo de fade/captura, presentación, Cycle y eventsProcess | Vaciar historial al entrar/salir; no interpolar durante pausa/overview/callback/fade/transición |
| Presentación | Intervalo de auditoría en `Surface.hpp`, sellado tardío y consumidor `WindowHD.cpp` | Identidad de entrada, paso de misión, interrupción y número de presentación son campos separados |

El delta inicial es 20 ms (`Parameters.hpp`). La espera de tres interrupciones da
una cadencia nominal de misión de unos 60 ms; cámara/entrada pueden cambiar cada
20 ms. Esto **no mide** su frecuencia efectiva: handshake, coste y SO la afectan.
Control nativo observado en CD32 M2P1, Linux WSL2/SDL dummy-software: 160
interrupciones y 53 pasos, mediana 20,053/59,890 ms (p95 20,237/60,792 ms),
siempre tres interrupciones por paso. Presentación nativa: mediana 20,185 ms.
Durante 207 observaciones del bucle de pausa no cambió ninguno de los dos
contadores. El trabajador puede esperar `mVideo_Done` durante la pausa: una
reanudación no puede depender de que llegue otra interrupción. El controlador
envía P/reanudación por SDL con temporizador independiente y finaliza con QUIT.
[Evidencia de relojes](evidence/scr60-1-native-clocks-20261216.json).

La medición utiliza copias diagnósticas de dos unidades, observadores monótonos
y objetos del motor ya disponibles; Source/piloto permanecen intactos. Separa
la pausa de las estadísticas activas y no acredita latencia ni display real.
El replay CD32 aceptado previo contiene 1.899 estados con incremento observado
de un demo tick entre estados, bajo el scheduler acelerado de tests: no sirve
como reloj de la ruta nativa de tres interrupciones. No se repite ese replay.
SCR60.3–4 medirán después la opción visual, backend real y densidades 8×/12×.
Emscripten tiene adaptador propio y queda fuera de esta prueba de escritorio.

## Identidad y tiempo visual

La captura llevará `{scene, destination, producerSerial, logicSerial,
interruptSerial, interval, captureMonotonicNs, configurationEpoch}`. Retener además
los contadores nativos como observaciones, sin usarlos para deducir continuidad
por resta de `int16_t`. Los seriales propios crecen en sus puntos reales, no al
sellar o consumir; un salto, reinicio o desbordamiento invalida la pareja.

Dos pistas evitan confundir el movimiento de cámara con un paso de misión:

- Cámara: extremos consecutivos del productor nativo, aunque compartan serial
  lógico. Se interpola solo cámara compatible; no se inventa otro estado lógico.
- Actores: identidad escena/slot/generación y traslaciones de pasos lógicos
  consecutivos comprobados. Publicaciones del mismo paso no forman otro paso de
  animación. La traslación de actores queda desactivada hasta probar su entrada.

El tiempo visual se retrasa un intervalo observado de la pista correspondiente;
`alpha=clamp((visualTime-t0)/(t1-t0),0,1)`. Sin pareja, tiempo no positivo o captura
omitida: entrada nativa válida y reinicio, sin extrapolación. No existe promesa
de latencia fija de 16,67 ms; se medirán retrasos de cámara y actores por separado.
Audio y simulación mantienen sus relojes. No mezclar poses, recursos ni paletas:
el interior usa las operaciones discretas del extremo anterior; `alpha=1` usa el
extremo siguiente completo. Cambios de pose/ancla/altura/agua/propietario no
compatibles conservan estado nativo y reinician el emparejamiento afectado.

`MissionFrameCurrent` sigue protegiendo la ruta nativa. Una publicación temporal
tendrá una capacidad distinta, validada contra escena/destino/época vivos y
linaje exacto de ambos extremos, con caducidad e invalidación explícitas. Nunca
cambiar el intervalo de una entrada antigua para hacerla pasar por actual.
Máximo dos extremos y una captura transitoria, incluidos consumidores activos;
no bloquear simulación para esperar espacio ni mantener colas crecientes.

## Coordenadas, actores y sombras

`Camera.cpp` trabaja con cámara 16.16. `Sprite_Core.cpp` empaqueta entero de
posición y palabra fraccional: reconstruir en 64 bits como
`integer*65536 + uint16_t(fraction)`, también para valores fraccionales cuyo
almacenamiento `int16_t` sea negativo. No desplazar enteros negativos en C++.

`SpriteDrawInput` conserva spriteX/Y, altura, rowsToSkip, modX/Y, mapX/Y y sesgo
X=64 en juego. `PrepareSpriteDraw` aplica ancla y recorte Amiga. La cámara lógica
**no sustituye** a mapX/Y: `MapTile_Update_X/Y` puede conservar la posición dibujada
al invertir dirección. Retener ambas y sus fracciones antes del recorte; comprobar
los extremos con sus valores nativos exactos, incluidos estos periodos de espera.
No escribir `mCameraX/Y`, `mWasDrawn`, dirección/frame ni lista/orden de dibujo.

El descriptor temporal añade identidad y geometría anterior al recorte para cada
operación potencial pertinente, capturada en su punto original; la captura actual
`CaptureSoldierSemantic` solo acepta `prepared.draw.visible` y no basta para una
banda nueva. El recurso debe estar resuelto y ser propio/constante. No reconstruir
el propietario desde sprites vivos al consumir. Las sombras independientes
mantienen operación, ancla y orden propios; no se emparejan por cercanía. Si no se
prueba el vínculo cuerpo/sombra o cambia altura/agua/vuelo, ambos quedan discretos.

## Entrada ligada a la imagen publicada

`Window.cpp::FrameEnd` confirma la transformación tras `SDL_RenderPresent`.
`MapMissionMouse` invierte ventana/canvas, aplica X−32/Y+4 y comprueba dimensiones,
foco y escena; todavía no contiene cámara temporal. `Cycle/EventCheck` bombea SDL;
`eventsProcess` consume eventos y `Mouse_ReadInputs` los usa en la interrupción.
Presentar más no autoriza a ejecutar más consumos, toggles, ticks ni sonidos.

Cada imagen temporal confirmada conserva un token de presentación con cámara
dibujada, recorte, inversa, escena/época e identidades/hotspots mostrados. Un evento
se liga a ese token al recibirse; resize, cambio de modo/foco/captura o escena
invalidan tokens. El principal puede bombear eventos en las esperas, pero entrega
la intención una sola vez en el punto lógico nativo y en orden. No reasignar un
evento ya recibido a una imagen posterior. Probarlo antes de activar la opción.

HUD/sidebar/cursor usan espacio de pantalla y sus ajustes nativos, nunca cámara
del mundo. Un destino de suelo se transforma primero al mundo de la imagen y
luego al dominio del ratón de la cámara lógica, sin cambiar elegibilidad/alcance
ni abrir órdenes a una banda visual. El panning conserva su cursor nativo de
pantalla; no introducir la reproyección de órdenes en `Camera_Handle`.

Para selección, `Squad_Member_Click_Check` recorre soldados asignados en orden:
resta X=15/Y=3 al punto de mundo y compara el rectángulo inclusivo
`[posX+4,posX+10] × [posY-height-13,posY-height]`, antes de aplicar reglas de
escuadra/unión. Retener estos hotspots y su prioridad en el extremo mostrado;
no usar el contorno del arte HD como nueva regla. Con actor interpolado, localizar
la identidad mostrada, comprobar escena/generación y elegibilidad actuales y
reproyectar el desplazamiento dentro de ese hotspot a su ancla actual. Una prueba
sin efectos laterales de la ruta nativa debe elegir la misma identidad y acción.
Si otra identidad ganaría por solape, falta el actor o cambian las reglas, no
convertir ese clic en suelo ni elegir otro actor: invalidar pareja y volver a
imagen nativa antes de admitir nueva entrada. Este caso requiere prueba de entrada
y transición visible; si supone cambiar reglas, detener y consultar a Miguel.
La cámara puede cualificarse primero; actores suavizados requieren esta puerta.

## Inventario y cobertura de bordes

| Operación existente | Datos que conservar/añadir en SCR60.2 | Comprobación obligatoria |
| --- | --- | --- |
| Terrain/Clear | Mapa original verificado y versión de sus cambios; atlas base+sub descomprimidos en orden nativo; origen, casillas/fracciones, destino y paleta | `Tile_Prepare_Gfx` concatena base+sub; raster Amiga limpia índices y conserva su peculiar paso de planos/recorte. Nunca desplazar una captura final |
| Soldier | Input anterior al recorte, recurso propio, identidad, altura, ancla y turno; correspondencia de sombra capturada en origen | Renderizar por turno, conservar ceros/igual color/oclusiones; extremos exactos y recorte Amiga, sin tocar visibilidad lógica |
| Pixels | Procedencia, recurso/geometría sin recortar y espacio; las escrituras planas retenidas actuales no recuperan píxeles descartados | Clasificar cursor/efecto/otro productor antes de transformar; operación desconocida invalida la pareja, no se presume transformable |
| Sidebar | Datos y recorte nativos, coordenadas de pantalla | No desplazar con cámara; conservar escritura/orden |
| Save/Restore | Fondo propio de cada destino y versiones de buffer guardado | Reejecutar sobre composición privada en el orden original; no restaurar actores de la imagen anterior |
| Conversión/paleta/destino | Paleta tardía, índices/backing y relación de destinos | Misma salida nativa en extremos, sin inferir transparencia por diferencias de color |

La región requerida es la unión de los rectángulos de ambos extremos más las
extensiones reales de cada descriptor anterior al recorte y la guarda del kernel
Amiga. Calcular el margen por lado y validar lecturas/escrituras antes de rasterizar;
redondear las casillas necesarias hacia fuera. No fijar «16 píxeles bastan».
Limitar al mapa/recursos válidos y al presupuesto vigente, sin ampliar culling ni
`mWasDrawn`. Si falta una operación/fondo/banda, usar entrada nativa y registrar
causa temporal; recurso corrupto o fallo SDL/memoria mantiene rechazo real y
recuperación clásica completa. SCR60.2 no pasa solo con terreno sin actores.

## Fixture único y control

`SCR60-CD32-MAPM2-CAMERA-v1`: fixture diagnóstico privado construido con el mapa
original `mapm2` (M2P1, BRIDGE OVER THE RIVER PIE), 46×36 casillas. No es una nueva
misión cualificada ni supone admitir sus estados/firmas al catálogo. Los 266
recursos CD32 se contrastan con `Versions_Files.hpp`; mapa, SPT, bancos y campaña
quedan identificados en [evidencia](evidence/scr60-1-fixture-20261216.json).

Cámara nativa 288×225; límites X=16..432/Y=0..351; inicio (16,0). El recorrido
publicado cubre ambos ejes, diagonales, 15→16, 31→32, parada, inversión y cuatro
bordes. Sus segmentos largos son controles de discontinuidad: SCR60.2 los
subdivide para parejas pequeñas compatibles, sin modificar esos puntos de control.
El probe usa la asignación interna diagnóstica 352×364 de los controles retenidos;
no acredita un recorte SDL ni que una cámara viva recorra esos puntos sin sus
pausas nativas. La fase pequeña M1P1 sigue siendo regresión del piloto aceptado.

Control nativo: `validate_scr60_native.cpp`, `PrepareTerrain/RasterizeTerrain`,
mapa intercambiado a little endian como `loadCF1Map`, atlas RNC acotado y
concatenación nativa base+sub; 17 posiciones, dos rellenos iniciales distintos,
salidas idénticas. No exporta píxeles ni datos. El script
`check_scr60_fixture.py --data <CD32 verificada> --out <informe fuera de datos>`
reproduce identidades/ruta. Compilar el probe C++14 con `-ISource` y
`Source/Amiga/dernc_bounded.cpp Source/Amiga/dernc.cpp`; ejecutarlo con el mismo
directorio CD32 verificado. Windows MSVC ASan y Linux Clang21
ASan/UBSan/LSan: PASS, misma huella FNV64 `17886301863103188677`.
Hash de código/salida y resultado en la evidencia. La primera llamada Linux
mediante shell perdió la ruta con espacios; la ejecución directa con argv
correcto pasó. No fue un fallo de datos ni de WSL.

`measure_scr60_clocks.py --build <Ninja existente> --data <raíz privada de juego>
--out <directorio nuevo>` reproduce el control de relojes sin editar Source ni
configuración global, con perfil/configuración de ejecución separado. Reutiliza
el enlace existente y recompila solo copias Fodder/Start. No se distribuye ni se
instala ese ejecutable diagnóstico. El primer controlador agotó 45 s esperando
reanudar desde la propia interrupción detenida; se conserva en `build/scr60/clock-native-v1`.
La corrección comprobada usa un evento independiente a los 400 ms (`clock-native-v2`).

El control de cámara no instancia soldados ni nuevos estados de M2P1. SCR60.2
complementará con los controles ordenados ya existentes de varios actores,
sombras, escrituras, oclusiones y Save/Restore y recursos ya cualificados. No
trasladar la casilla HD de mapm1 ni desactivar su hash. Para pruebas jugables se
usarán únicamente recursos originales válidos y arte ya cualificado; cualquier
ampliación de familia/firmas mantiene su puerta.

## Puerta y límites de la evidencia

SCR60.1 requiere contrato, identidad/ruta y control nativo reproducible,
sin cambio de Source/arte/datos/piloto. No acredita todavía bordes completos,
pareja temporal, imágenes intermedias, entrada reproyectada, 60 Hz ni aceptación
de Miguel. **Estado: SCR60.1 COMPLETADO TÉCNICO.** Miguel comprobó WSL y autorizó
expresamente su ejecución puntual con permisos ampliados, sin políticas ni
configuración global; `WSL_OK` y el control Linux pasan. El rechazo inicial queda
como antecedente, no bloqueo actual. [Evidencia y recuperación](evidence/scr60-1-progress-20261216.json).
Las fórmulas/prioridades de entrada y captura de actores están fijadas arriba;
su implementación/prueba pertenece a SCR60.2–3 y no se da por ejecutada.
La siguiente tarea única AUTORIZADA es SCR60.2: capturar región/operaciones
completas y demostrar extremos exactos y rechazos sin mundo vivo, antes de tocar
planificación visual. H3/CI del piloto se reutilizan solo para su Source intacto.
