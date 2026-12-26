# Revisión SCR60 — CD32 M2P1

**19-12-2026: revisión reabierta por tirones, autofire perdido y duda sobre el mapa.** Corrección del autofire en`42b0f264`, procedencia actualizada en`c618c3fd`, Source`deaf07e3…95b0f1`. Copia v2 y observador independiente HABILITADOS. CI pertinente PASS WindowsPR/Linuxpush/H6; Windowspush cancelado tras60min cubierto por PR del mismoSHA, LinuxPR duplicada aún en curso, sin PASS atribuido. [Auditoría](SCR60_REVISION_20261219.md), [corrección y registros](SCR60_INPUT_HOLD_Y_LOGS.md). La valoración visual/jugable sigue pendiente y el piloto H4 anterior permanece disponible.

## Abrir la copia independiente

Ejecutar desde una consola normal de Windows PowerShell:

```powershell
$raiz = [Environment]::GetEnvironmentVariable('OPENFODDER_DEV_ROOT','User')
& (Join-Path $raiz 'Probar-CD32-SCR60.ps1')
```

También se instala `PROBAR_CD32_SCR60.cmd` junto al nuevo PowerShell. No requiere instalar herramientas ni cambiar políticas. El [lanzador público](../../tools/modernization/windows/Probar-CD32-SCR60.ps1) resuelve la raíz persistente configurada por el usuario y coteja binario, SDL, datos, campaña y arte antes de abrir.

| Opción | Resultado |
|---|---|
| Sin opciones | Scroll/interpolación provisional, arte12× y terreno clásico de M2P1 |
| `-Densidad 8` | Mismo alcance con arte8× |
| `-Modo nativo` | Mismo ejecutable y arte, presentación H4 nativa sin consumidor temporal |
| `-Modo clasico` | Productor clásico independiente, sin arte HD ni retención temporal |
| `-Comprobar` | Preflight de hashes/presupuesto; no abre el juego |
| `-RegistrarScroll` | Copia diagnóstica separada con buffer de presentación, cámara, entrada y mapa; volcado al cerrar |

Cada ejecución usa perfil y registros propios dentro de la copia privada. Datos y partidas anteriores permanecen separados. El audio Amiga nativo está habilitado; la aceptación de la salida audible corresponde a Miguel.

## Prueba breve con logs de scroll

Abrir **`PROBAR_CD32_SCR60_LOG.cmd`**, o añadir `-RegistrarScroll` al PowerShell.
Probar30–60segundos de recorrido horizontal/vertical/diagonal, detener e invertir
la cámara y mantener derecho con el puntero quieto. Cerrar normalmente: el
observador no inyecta eventos ni fuerza la salida. Esta prueba usa el mismo
Source del corrector, con instrumentación privada que agrega coste.

Se guarda `scroll-trace/scroll.csv`, `maps.csv` y `trace-summary.json` dentro de
la sesión. No hace falta enviar capturas ni subir datos: el asistente puede
leerlos localmente cuando Miguel indique que ha terminado. `maps.csv` identifica
la edición, el nombre del mapa y la huella de los bytes decodificados observados
después del cargador de recursos; no equivale por sí mismo a cargar con éxito toda la misión.

La copia se configura para **CD32 M2P1/mapm2, «Bridge over the River Pie»**.
El piloto H4 anterior abría **CD32 M1P1/mapm1, «It's a Jungle Out There»**.
Los archivos del mapa actual coinciden con los originales CD32 y con la copia
anterior; no se ha demostrado una sustitución por archivos de demo. El lanzador
muestra la configuración y guarda las huellas; la traza permite contrastar la
edición/mapa efectivamente observados en ejecución.
Miguel ya confirmó que vio «Bridge over the River Pie»: corresponde a la M2P1
prevista. Se conserva esa fase para comparar el scroll.

El buffer está acotado a menos de8MiB y solo se vuelca al cerrar. Si se satura,
registra pérdidas; una salida abrupta puede perder la captura. El análisis
separa los intervalos por escena/epoch y conserva también la distribución
global y los huecos correlacionados con resets/rechazos. No infiere suavidad
aceptada, píxeles distintos ni scanout del monitor a partir de esos contadores.

```powershell
python tools/modernization/analyze_scr60_trace.py --trace <sesion/scroll-trace> --out <informe-nuevo.json>
```

## Qué valorar

1. En M2P1/mapm2, mover el ratón por el mundo para recorrer cámara horizontal, vertical y diagonal; ordenar una marcha corta, seleccionar soldados, detener e invertir el movimiento. Valorar fluidez, latencia, continuidad del mismo actor, anclajes/sombras y oclusión. Los fotogramas, direcciones y reglas siguen nativos; estados incompatibles conservan representación discreta.
2. Probar pausa `P`, reanudar, alternar `F11` y cambiar tamaño de ventana. Panel y cursor deben permanecer fijos en su espacio, los bordes no deben generar órdenes y el clic debe corresponder a la imagen mostrada. **Una pulsación derecha admitida debe mantener el fuego aunque caduque el evento inicial:** el corrector usa muestras físicas nuevas con su imagen confirmada. El clic inicial caducado o un gesto invalidado por foco/banda/escena sigue rechazado y puede requerir soltar antes de reintentar. La cadencia de disparo sigue nativa; valoración jugando pendiente.
3. Cerrar y comparar con `-Modo nativo` y, si ayuda, con `-Modo clasico`. Comprobar música y efectos. **Cerrar al terminar M2P1:** no se cualifica automáticamente la siguiente fase/campaña. No hace falta ganar la misión para valorar el recorrido observado.

El objetivo técnico es presentar hasta60Hz; las medidas muestran cadencia variable, no60Hz constantes. La imagen temporal se retrasa aproximadamente un paso lógico; en el control Windows se observa edad visual p95≈74ms. Esa compensación entre fluidez y latencia queda expresamente para valoración humana. El terreno del recorrido sigue clásico; no hay viewport16:9 nativo ni arte nuevo.

## Si hay un defecto

Conservar la carpeta de la sesión indicada al abrir. Anotar modo/densidad, qué se hizo y si hubo pausa, resize, cambio de fase, pulsación retenida, salto de cámara, cambio de aspecto del actor o retorno clásico. Un retorno por datos/SDL/memoria no se considera ausencia de arte y no debe ocultarse. No se declaran aceptación global H4/H7/H8 ni campaña ganada por CI o por los replays acotados.

## Recuperación inmediata

Cerrar esta copia y volver al piloto anterior:

```powershell
$raiz = [Environment]::GetEnvironmentVariable('OPENFODDER_DEV_ROOT','User')
& (Join-Path $raiz 'Probar-CD32-H4-Minimo.ps1')
```

El piloto conserva SHA`d3947663…e033`. La copia SCR60v1 observada por Miguel conserva `00886441…c7f5` y permanece separada. El corrector v2 es`edce3e52…d23bfb`; el observador opcional es`8afe5e0a…b9a4099`, ambos Source`deaf07e3…95b0f1`. Datos/arte/SDL se conservan; preflights scroll12×/8×, nativo, clásico y observador12×/8× PASS. El clásico independiente también está disponible. V2 habilitada tras la CI pertinente; no mezclar sus binarios/metadatos con v1.

[Informe técnico y límites](SCR60_4_CUALIFICACION.md) · [Evidencia local](evidence/scr60-4-local-20261219.json).

**Única siguiente tarea al cerrar la puerta técnica: valoración visual/jugable/audible de Miguel.** Corregir observaciones o proponer el siguiente hito dependerá de esa valoración; esta guía no autoriza B, arte, familias, viewport16:9 ni H4 global.
