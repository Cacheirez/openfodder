# Plan operativo — OpenFodder 3.1
**22-12-2026 · Miguel acepta selección, órdenes, disparo mantenido, HUD, pausa y audio de SCROLL.NUEVO.4 en M2P1. Autoriza corregir la desaparición intermitente del terreno antes de decidir sobre SCROLL.NUEVO.5.** Rama `modernization/windows-foundation` · PR #1 borrador, sin fusionar. Única autoridad operativa. [Reglas](../../AGENTS.md) · [Alcance H0–H10](ALCANCE_H0_H10.md).

## Control operativo — siguiente paso
**Hito activo: SCROLL.NUEVO. Única tarea: corregir el terreno de SCROLL.NUEVO.4; valoración de la corrección PENDIENTE. Fase 5 NO autorizada.**
- Fases aceptadas: 1 `023d2c93`, fluida H/V/D; 2 `13c4fcf7`, cámara original fluida M2P1; 3 `ab3ff145`, terreno, actores y sombras fluidos M2P1. Ejecutables y lanzadores anteriores preservados para A/B.
- Fase 4: HUD/cursor originales y eventos nativos desde el visor SDL3 independiente. Entrada ligada a la imagen presentada, inversa de cámara fraccionaria, identidad de selección y renovación del disparo mantenido tras admisión nativa. Sin arte nuevo, familias HD ni cambios de reglas/reloj/hilos lógicos.
- H4 mínimo aceptado `b072bab1`, exe `d3947663…e033`, conservar. **SCR60 anterior congelado, NO aceptado**; shader `ab8a7875`, CPU `161ccc0e`, referencias/lanzadores/datos intactos. [Evidencia histórica](https://github.com/Cacheirez/openfodder/blob/ab8a7875e73531ea60946e23ab587007e2dc2058/docs/modernization/PLAN_TRABAJO.md). No optimizar ni reutilizar su arquitectura de presentación.
- Siguiente: volver a probar `PROBAR_JUEGO_CD32.cmd` en M2P1 y confirmar que el terreno permanece visible durante el recorrido, sin regresiones en los controles aceptados. Maximización por barra de título, F11 pantalla completa; P pausa, espacio arma, Esc nativo, Ctrl+Q/cierre salir. Detenerse para valoración. Sprites clásicos según el alcance vigente, sin ampliar arte.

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
| SCROLL.NUEVO.4 | Jugabilidad ACEPTADA en `62a89f18`; ACTIVA corrección del terreno negro. Confirmación visual de la corrección pendiente. |
| SCROLL.NUEVO.5 | CONDICIONADO a beneficio jugable: CI Windows/Linux pertinente, H3/0/1/N y sanitizadores aplicables; aceptación humana. Decidir retirada SCR60 tras comprobar dependencias, conservando recuperación/historia. |

## Criterios y presupuesto
Regularidad perceptible a 60 Hz, sin tirones sostenidos, pasos visibles ni artefactos/bordes. Medir p50/p95/p99, huecos >33/50 ms, desplazamiento, CPU/GPU/memoria y edad visual; separar arranque/resize/pausa. Objetivo 16,67 ms; PASS técnico no acredita aceptación. Equipo Miguel Ryzen 9800X3D/RTX 5070 Ti; objetivo 8 GB RAM/2 GB VRAM, sin exigir hardware no disponible.
Método eficiente de AGENTS: SDK existentes, build focal, evidencias mínimas y pruebas por riesgo; sin matrices exhaustivas repetidas para prototipos. Sin dependencias nuevas, subagentes ni validadores duplicados. **Fuera de alcance activo:** 16:9 nativo, B, arte/campaña nuevos y H4 global.

## Evidencia y recuperación (único registro del candidato)
- Candidato correctivo: commit que contiene esta entrada. Windows/VS2022 Release x64, SDL 3.4.0/Direct3D11. Motor `build/scroll-play/engine/native_probe.exe` SHA-256 `c6bbbcda…70b2`; visor `build/scroll-nuevo/Release/scroll_play.exe` `98e65dd2…57cf`.
- Original `62a89f18` aceptado jugando por Miguel: selección, órdenes, autofire, HUD, pausa y audio. Motor/visor/DLL conservados en `build/scroll-play/accepted-62a89f18`; fases 1–3, clásicos, SCR60, referencias y ZIP ajeno intactos. Evidencia original en ese commit; no se repiten sus matrices válidas.
- FAIL reproducido antes del cambio: tile del margen clásico tomado como ancla desplaza el mapa entero (`map_base=-768,0`), dejando actores sobre negro. La verificación prolongada M2P1 detectó además negro en el borde inferior por truncar la fuente empaquetada, que incluye cabecera de 96 bytes.
- Diferencia: ancla desde tile completo dentro del mundo visible (64,16); copiar todas las entradas nativas y limitar la caché por su extensión real. Canal de escena v2, 1.295.488 bytes; motor y visor deben ir emparejados. Sin cambios de simulación, reglas, entrada, arte ni referencias; recursos GPU persistentes.
- PASS build incremental y dos controles existentes de escena/escena GPU: 99 posiciones de borde/cruce de fila/cola del mapa y 7.662.288 píxeles idénticos; límites de copia y retención tras pausa. La misma regresión falla con el ancla anterior; no se rebajan aserciones. Verificación GPU optativa ahora también cada 50 escenas.
- PASS M2P1 60 s corregido: 2.946 reconstrucciones CPU sin diferencias; 5.814.000 píxeles GPU idénticos, cero rechazos, motor exit 0. Recorrido con maximización; captura y logs ignorados en `build/scroll-play/terreno-despues.log` y `sesion-20261221-231044`. Ensayo con readbacks, no nueva garantía de pacing ni GPU/scanout.
- PENDIENTE: confirmar jugando que el terreno ya no desaparece y que se mantiene la jugabilidad aceptada. Fallback visible y cobertura exhaustiva de transiciones/campaña siguen pendientes; CI/H3 global/sanitizadores de fase 5 NO iniciados ni autorizados. Detenerse para valoración de Miguel.
