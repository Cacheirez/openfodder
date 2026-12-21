# Plan operativo — OpenFodder 3.1
**21-12-2026 · Miguel acepta visualmente SCROLL.NUEVO.3 en M2P1 y autoriza SCROLL.NUEVO.4: HUD, cursor y controles desde el visor, sin modificar la simulación. Ventana maximizable.** Rama `modernization/windows-foundation` · PR #1 borrador, sin fusionar. Única autoridad operativa. [Reglas](../../AGENTS.md) · [Alcance H0–H10](ALCANCE_H0_H10.md).

## Control operativo — siguiente paso
**Hito activo: SCROLL.NUEVO. Única tarea: SCROLL.NUEVO.4, candidato jugable disponible; PENDIENTE de valoración de Miguel.**
- Fases aceptadas: 1 `023d2c93`, fluida H/V/D; 2 `13c4fcf7`, cámara original fluida M2P1; 3 `ab3ff145`, terreno, actores y sombras fluidos M2P1. Ejecutables y lanzadores anteriores preservados para A/B.
- Fase 4: HUD/cursor originales y eventos nativos desde el visor SDL3 independiente. Entrada ligada a la imagen presentada, inversa de cámara fraccionaria, identidad de selección y renovación del disparo mantenido tras admisión nativa. Sin arte nuevo, familias HD ni cambios de reglas/reloj/hilos lógicos.
- H4 mínimo aceptado `b072bab1`, exe `d3947663…e033`, conservar. **SCR60 anterior congelado, NO aceptado**; shader `ab8a7875`, CPU `161ccc0e`, referencias/lanzadores/datos intactos. [Evidencia histórica](https://github.com/Cacheirez/openfodder/blob/ab8a7875e73531ea60946e23ab587007e2dc2058/docs/modernization/PLAN_TRABAJO.md). No optimizar ni reutilizar su arquitectura de presentación.
- Siguiente: probar `PROBAR_JUEGO_CD32.cmd` en M2P1; selección, órdenes/disparo mantenido, HUD, pausa/mapa, audio y recuperación de foco/resize. Maximización por barra de título, F11 pantalla completa; P pausa nativa, espacio arma, Esc nativo, Ctrl+Q/cierre salir. Detenerse para valoración; fase 5 no autorizada automáticamente.

## Arquitectura objetivo y garantías
- **Presentación:** un bucle SDL por visor, renderer en su hilo principal, reloj monótono y un present por frame. A 60 Hz comprobar VSync; sin doble regulador, IRQ clásica ni presents en `Video_Sleep_Visual`. Sin VSync, un único pacing independiente. Retornos SDL no son scanout. Ventana redimensionable/maximizable, barra accesible.
- **Cámara:** coordenadas 16.16 y timestamps (~50 Hz), separadas de lógica (~16,7 Hz). Interpolar sin redondeo prematuro, extrapolación ni retraso de un paso lógico entero; cortar ante saltos, reinicios, pausas, límites/escenas y muestras ausentes. Buffer 25 ms/cuatro muestras, aceptado en fase 2.
- **Composición:** terreno GPU persistente/mutable; capa de operaciones nativas indexadas de actores/objetos/sombras en orden. Conservar paleta/cero/OR/Save/Restore y oclusión. HUD nativo separado de 48×225; UI no mundial y cursor originales. No transferir toda la salida por frame ni superponer HD a captura clásica final. Sin arte nuevo.
- **Simulación/entrada:** ticks, reglas, RNG, visibilidad, `mWasDrawn`, colisiones, dirección/frame, selección y audio nativos. Publicar HUD antes de su escena coherente; canales acotados, mutex de intercambio con espera cero, ningún draw/VSync bloquea productor. Inversa tras prioridad GUI; rechazar bandas, foco perdido, imagen caducada y escena/época distintas. INPUT.HOLD `edf40376` y selección pura reutilizados, sin compositor SCR60. Modo clásico independiente y restauración ante pérdida real del visor.

## Secuencia y puertas
| Paso | Estado y salida |
|---|---|
| SCROLL.NUEVO.1 | ACEPTADO: GPU persistente, cámara autónoma, H/V/D en 1080p/4K. |
| SCROLL.NUEVO.2 | ACEPTADO: cámara original fluida M2P1, pacing independiente, equivalencia acotada. |
| SCROLL.NUEVO.3 | ACEPTADO: terreno mutable, actores y sombras existentes fluidos M2P1. |
| SCROLL.NUEVO.4 | ACTIVO: candidato HUD/cursor/entrada, pausa, F11, audio y recuperación. A/B y aceptación jugable pendientes. |
| SCROLL.NUEVO.5 | CONDICIONADO a beneficio jugable: CI Windows/Linux pertinente, H3/0/1/N y sanitizadores aplicables; aceptación humana. Decidir retirada SCR60 tras comprobar dependencias, conservando recuperación/historia. |

## Criterios y presupuesto
Regularidad perceptible a 60 Hz, sin tirones sostenidos, pasos visibles ni artefactos/bordes. Medir p50/p95/p99, huecos >33/50 ms, desplazamiento, CPU/GPU/memoria y edad visual; separar arranque/resize/pausa. Objetivo 16,67 ms; PASS técnico no acredita aceptación. Equipo Miguel Ryzen 9800X3D/RTX 5070 Ti; objetivo 8 GB RAM/2 GB VRAM, sin exigir hardware no disponible.
Método eficiente de AGENTS: SDK existentes, build focal, evidencias mínimas y pruebas por riesgo; sin matrices exhaustivas repetidas para prototipos. Sin dependencias nuevas, subagentes ni validadores duplicados. **Fuera de alcance activo:** 16:9 nativo, B, arte/campaña nuevos y H4 global.

## Evidencia y recuperación (único registro del candidato)
- Candidato: commit que contiene esta entrada. Windows/VS2022 Release x64, SDL 3.4.0/Direct3D11. Motor local `build/scroll-play/engine/native_probe.exe` SHA-256 `d432d97e…5c4e`; visor `build/scroll-nuevo/Release/scroll_play.exe` `f6c8b8b2…6864`. Clásicos/fases 1–3, referencias y ZIP ajeno intactos.
- Canal de juego 4,10 MiB: cola 64 eventos, cuatro HUD/UI nativos y última muestra de puntero; copia proporcional al HUD/UI, texturas persistentes. Cursor original separado; metadatos de cámara/selección admitidos tras present, sin rejuvenecer el clic inicial. UI previa a misión usa roster vacío para evitar acceder a soldados sin preparar.
- PASS build incremental y entrada focal: 253 controles Windows (DPI/bandas, inversa, caducidad, identidad, cola y HUD coherente); 49 controles portables ASan/UBSan GCC en Ubuntu existente. Sin instalar herramientas; no confundir estos controles con prueba jugable de autofire.
- PASS equivalencia CD32 M1P1: 1.899 estados iguales al motor fase 3 en off y 0/1/N lecturas (0/3/966 entre tres canales); 1.899 reconstrucciones nativas por ejecución, cero diferencias. Replay acotado termina Phase Failed/input agotado, NO victoria. Comparador existente; `build/scroll-play/equivalence`.
- PASS recuperación de proceso: muerte del peer activa `complete classic window restored`, desconecta entrada remota y mantiene los mismos 1.899 estados; SDL dummy, visibilidad/uso real del fallback pendiente. No prueba todas las pérdidas de dispositivo GPU.
- Sesión M2P1 300 s: 7.721 escenas, 70.240 actores, 1.693 sombras, 330 eventos y 6.859 capturas de cursor. H/V/D p50 ≈16,667 ms, p99 ≤18,779 ms, 7.224 muestras móviles, cero huecos >33,33/50 ms; trabajo previo a present p95 ≤1,282 ms; working set 62,91 MiB; edad p95 19,305 ms más buffer 25 ms. No mide GPU/scanout.
- PASS candidato final M2P1 18 s: 861 reconstrucciones CPU sin diferencias y 2.325.600 píxeles GPU idénticos en extremos nativos, incluidas sombras; cero rechazos, `resizable=1`, motor exit 0. Captura/logs locales ignorados en `build/scroll-play`; audio habilitado sin errores registrados, escucha pendiente.
- PENDIENTE: aceptación fase 4, A/B de selección/órdenes/autofire/HUD/pausa/mapa/audio, maximización y recuperación visibles. Computer Use detectó entrada física durante la sesión: no se enviaron acciones que compitieran con ella. H3 global, CI y cobertura exhaustiva de transiciones/campaña para fase posterior autorizada; no declarar cerrado este candidato.
