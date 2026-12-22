# Plan operativo — OpenFodder 3.1
**22-12-2026 · Miguel acepta también la corrección del terreno de SCROLL.NUEVO.4 (`09d83368`) en M2P1 y autoriza SCROLL.NUEVO.5 según el plan.** Rama `modernization/windows-foundation` · PR #1 borrador, sin fusionar. Única autoridad operativa. [Reglas](../../AGENTS.md) · [Alcance H0–H10](ALCANCE_H0_H10.md).

## Control operativo — siguiente paso
**Hito activo: SCROLL.NUEVO. Única tarea: SCROLL.NUEVO.5, validación del candidato estable y decisión sobre SCR60.**
- Fases aceptadas: 1 `023d2c93`, fluida H/V/D; 2 `13c4fcf7`, cámara original fluida M2P1; 3 `ab3ff145`, terreno, actores y sombras fluidos M2P1. Ejecutables y lanzadores anteriores preservados para A/B.
- Fase 4: HUD/cursor originales y eventos nativos desde el visor SDL3 independiente. Entrada ligada a la imagen presentada, inversa de cámara fraccionaria, identidad de selección y renovación del disparo mantenido tras admisión nativa. Sin arte nuevo, familias HD ni cambios de reglas/reloj/hilos lógicos.
- H4 mínimo aceptado `b072bab1`, exe `d3947663…e033`, conservar. **SCR60 anterior congelado, NO aceptado**; shader `ab8a7875`, CPU `161ccc0e`, referencias/lanzadores/datos intactos. [Evidencia histórica](https://github.com/Cacheirez/openfodder/blob/ab8a7875e73531ea60946e23ab587007e2dc2058/docs/modernization/PLAN_TRABAJO.md). No optimizar ni reutilizar su arquitectura de presentación.
- Siguiente: publicar el candidato conjunto y completar un único ciclo CI Windows/Linux con H3 global y sanitizadores. Procedencia del catálogo actualizada con permiso de Miguel (solo tres huellas y ocho líneas); arneses aislados adaptados y preflight realizado. Conservar SCR60 congelado y el candidato jugable aceptado.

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
| SCROLL.NUEVO.4 | ACEPTADO jugando, incluida corrección del terreno `09d83368`; controles y audio aceptados en `62a89f18`. |
| SCROLL.NUEVO.5 | ACTIVO y autorizado: CI Windows/Linux, H3/0/1/N y sanitizadores pertinentes. Jugabilidad fase 4 aceptada; SCR60 conservado congelado tras revisar dependencias. |

## Criterios y presupuesto
Regularidad perceptible a 60 Hz, sin tirones sostenidos, pasos visibles ni artefactos/bordes. Medir p50/p95/p99, huecos >33/50 ms, desplazamiento, CPU/GPU/memoria y edad visual; separar arranque/resize/pausa. Objetivo 16,67 ms; PASS técnico no acredita aceptación. Equipo Miguel Ryzen 9800X3D/RTX 5070 Ti; objetivo 8 GB RAM/2 GB VRAM, sin exigir hardware no disponible.
Método eficiente de AGENTS: SDK existentes, build focal, evidencias mínimas y pruebas por riesgo; sin matrices exhaustivas repetidas para prototipos. Sin dependencias nuevas, subagentes ni validadores duplicados. **Fuera de alcance activo:** 16:9 nativo, B, arte/campaña nuevos y H4 global.

## Evidencia y recuperación (único registro del candidato)
- Candidato SCROLL.NUEVO.5: commit que contiene esta entrada. Jugabilidad y terreno aceptados en `09d83368`; motor `c6bbbcda…70b2`, visor `98e65dd2…57cf`, Windows/VS2022 Release x64 y SDL 3.4.0/Direct3D11. Source, arte y ejecutables aceptados sin cambios.
- Diferencia: solo tres huellas y ocho líneas de procedencia autorizadas en `player-state-catalog-v1.json`; contenido restante idéntico. Arneses clásicos reconocen 30 bloques exactos de las adiciones de presentación/entrada ya aceptadas (f70e4693→09d83368), con conteos y rechazo de mutaciones; aserciones originales intactas. Pruebas reales de eventos/registro conservan el código actual y añaden sus dependencias, sin sustituir productores.
- PASS 121 tests de auditoría. PASS preflight Ubuntu ASan/UBSan: temporizador, sprites/recursos, terreno, HUD, superficies/productores, pausa, paletas, sombras, capas, registro real 0/1/5 PC/Amiga, semántica, poses, eventos y fuentes; controles válidos reutilizados, logs ignorados `build/scroll-play/scroll5-*`.
- C01/HD en WSL sobre checkout Windows: comparación binaria local bloqueada por CRLF; generador C01 produce exactamente el blob LF fijado en Git. Referencias y arte intactos; ensayos completos C01/HD pendientes de CI Linux nativa. No declarar esos ensayos locales PASS.
- CI anterior `c0235fe7`: [Windows](https://github.com/Cacheirez/openfodder/actions/runs/50999648444) 63/64 CTest y [Linux](https://github.com/Cacheirez/openfodder/actions/runs/50999648494) 62/63; compilaciones y visor PASS, único FAIL procedencia del catálogo (corregida). Arte offline PASS. PENDIENTE ciclo conjunto, H3 fijada (11 fases/11.361 estados) y sanitizadores del motor; no acreditar omitidos/cancelados.
- PASS reutilizado: tres controles portables ASan/UBSan/LSan y CD32 M1P1 frente a fase 3, 1.899 estados idénticos off/0/1/N; replay termina Phase Failed/entrada agotada, NO victoria. Pérdida real del visor restaura ventana clásica M2P1 con HUD/terreno/actores visibles; tecla automática no ejecutada al detectar entrada física.
- Decisión SCR60: conservar congelado, sin retirada. Rutas opcionales CPU/shader y recuperación en `Window.cpp`, `WindowHD.cpp`, `Surface.hpp`; quitarlas ampliaría cambio/riesgo. El lanzador nuevo limpia sus flags. Candidatos anteriores, recuperación y ZIP ajeno intactos.
- Límites: prueba humana centrada en M2P1, no toda la campaña ni todas las pérdidas de dispositivo; sin garantía de scanout. SCROLL.NUEVO.5 sigue abierto hasta validar puertas pendientes; PR en borrador, sin fusionar. Ningún siguiente hito autorizado.
