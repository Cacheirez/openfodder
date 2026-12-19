# Revisión SCR60 — CD32 M2P1

**Habilitado 19-12-2026; SCR60.3–4 completados técnicamente. Valoración de Miguel pendiente.** CI pertinente Windows/Linux/H6, H3 y sanitizadores aplicables PASS; el push Linux duplicado sigue en curso, sin PASS atribuido. La copia independiente y sus preflights pasan. El piloto H4 mínimo anterior sigue disponible.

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

Cada ejecución usa perfil y registros propios dentro de la copia privada. Datos y partidas anteriores permanecen separados. El audio Amiga nativo está habilitado; la aceptación de la salida audible corresponde a Miguel.

## Qué valorar

1. En M2P1/mapm2, mover el ratón por el mundo para recorrer cámara horizontal, vertical y diagonal; ordenar una marcha corta, seleccionar soldados, detener e invertir el movimiento. Valorar fluidez, latencia, continuidad del mismo actor, anclajes/sombras y oclusión. Los fotogramas, direcciones y reglas siguen nativos; estados incompatibles conservan representación discreta.
2. Probar pausa `P`, reanudar, alternar `F11` y cambiar tamaño de ventana. Panel y cursor deben permanecer fijos en su espacio, los bordes no deben generar órdenes y el clic debe corresponder a la imagen mostrada. Una pulsación rechazada por ambigüedad o caducidad requiere soltar antes de reintentar. Valorar expresamente el fuego mantenido con cursor quieto: la protección puede bloquear la pulsación cuando su token pierde vigencia.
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

Su ejecutable conserva SHA`d3947663…e033`; el nuevo es`00886441…c7f5`, Source`12b0f415…8f316`. Los recursos y el SDL se han cotejado, y los tres modos pasan preflight. El clásico independiente de esta misma copia también está disponible.

[Informe técnico y límites](SCR60_4_CUALIFICACION.md) · [Evidencia local](evidence/scr60-4-local-20261219.json).

**Única siguiente tarea al cerrar la puerta técnica: valoración visual/jugable/audible de Miguel.** Corregir observaciones o proponer el siguiente hito dependerá de esa valoración; esta guía no autoriza B, arte, familias, viewport16:9 ni H4 global.
