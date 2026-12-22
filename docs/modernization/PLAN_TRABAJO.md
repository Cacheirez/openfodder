# Plan operativo — OpenFodder 3.1
**22-12-2026 · Miguel acepta SCROLL.NUEVO.5 y el cierre del hito SCROLL.NUEVO. Fases 1–5 aceptadas; siguiente paso únicamente propuesto, sin autorización para iniciarlo.** Rama `modernization/windows-foundation` · PR #1 borrador, sin fusionar. Única autoridad operativa. [Reglas](../../AGENTS.md) · [Alcance H0–H10](ALCANCE_H0_H10.md).

## Control operativo — siguiente paso
**SCROLL.NUEVO CERRADO Y ACEPTADO por Miguel. Sin tarea de implementación activa; pendiente decidir y autorizar el siguiente hito.**
- Fases aceptadas: 1 `023d2c93`, fluida H/V/D; 2 `13c4fcf7`, cámara original fluida M2P1; 3 `ab3ff145`, terreno, actores y sombras fluidos M2P1. Ejecutables y lanzadores anteriores preservados para A/B.
- Fase 4: HUD/cursor originales y eventos nativos desde el visor SDL3 independiente. Entrada ligada a la imagen presentada, inversa de cámara fraccionaria, identidad de selección y renovación del disparo mantenido tras admisión nativa. Sin arte nuevo, familias HD ni cambios de reglas/reloj/hilos lógicos.
- H4 mínimo aceptado `b072bab1`, exe `d3947663…e033`, conservar. **SCR60 anterior congelado, NO aceptado**; shader `ab8a7875`, CPU `161ccc0e`, referencias/lanzadores/datos intactos. [Evidencia histórica](https://github.com/Cacheirez/openfodder/blob/ab8a7875e73531ea60946e23ab587007e2dc2058/docs/modernization/PLAN_TRABAJO.md). No optimizar ni reutilizar su arquitectura de presentación.
- Siguiente propuesto: VIEWPORT.16_9.1, viabilidad y primer candidato 16:9 nativo acotado a M2P1, según H5.10. NO AUTORIZADO, NO INICIADO. CI PASS `535e451e` se conserva; este registro de aceptación es solo documental.

## Propuesta siguiente — NO AUTORIZADA, NO INICIADA
- **VIEWPORT.16_9.1:** A/B de M2P1 con composición 16:9 nativa, sin estirar la imagen clásica y con los recursos vigentes. Antes de ampliar el dibujo, separar visibilidad visual/lógica y presentar a Miguel la decisión sobre información táctica lateral.
- **Garantías:** reglas, RNG, reloj, colisiones, selección/visibilidad clásica, `mWasDrawn`, orden/recortes/sombras y audio conservados; modo clásico y recuperación íntegros. HUD, cursor e inversa de entrada coherentes con la imagen presentada.
- **Puerta de aceptación:** primer candidato visible y medible a 60 Hz en M2P1, comparación A/B y equivalencia lógica focal; detenerse para valoración antes de ampliar. Sin nuevas familias de arte, campaña, retirada de SCR60 ni cambio jugable. Esta propuesta no autoriza investigación de implementación, código, prototipo ni pruebas.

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
| SCROLL.NUEVO.5 | ACEPTADO por Miguel, hito CERRADO. CI Windows/Linux, H3/0/1/N y sanitizadores PASS `535e451e`; SCR60 conservado congelado. |

## Criterios y presupuesto
Regularidad perceptible a 60 Hz, sin tirones sostenidos, pasos visibles ni artefactos/bordes. Medir p50/p95/p99, huecos >33/50 ms, desplazamiento, CPU/GPU/memoria y edad visual; separar arranque/resize/pausa. Objetivo 16,67 ms; PASS técnico no acredita aceptación. Equipo Miguel Ryzen 9800X3D/RTX 5070 Ti; objetivo 8 GB RAM/2 GB VRAM, sin exigir hardware no disponible.
Método eficiente de AGENTS: SDK existentes, build focal, evidencias mínimas y pruebas por riesgo; sin matrices exhaustivas repetidas para prototipos. Sin dependencias nuevas, subagentes ni validadores duplicados. **Fuera de alcance activo:** 16:9 nativo, B, arte/campaña nuevos y H4 global.

## Evidencia y recuperación (único registro del candidato)
- Candidato técnico `535e451e85e577ec6998d35e9950fbf80bdd5e2f`. Source idéntico al juego aceptado `09d83368`; motor local `c6bbbcda…70b2`, visor `98e65dd2…57cf`, Windows/VS2022 Release x64 y SDL 3.4.0/Direct3D11. Este cierre modifica solo PLAN, sin invalidar las pruebas del candidato.
- Diferencia: procedencia autorizada renovada (dos huellas de revisión de vehículos; tres huellas y ocho líneas del catálogo, sin cambiar su contenido). Arneses clásicos reconocen exclusivamente las adiciones exactas aceptadas del visor; aserciones originales intactas, mutaciones/conteos rechazados y pruebas reales ejecutadas con dependencias completas. H3 y censos intactos.
- PASS [CI Windows](https://github.com/Cacheirez/openfodder/actions/runs/51011441124): 64/64 CTest y 29 demos. PASS [CI Linux](https://github.com/Cacheirez/openfodder/actions/runs/51011441038): 63/63 CTest Release y ASan, 29 demos; compilaciones, visor, C01/HD, pausa y publicación pertinentes completas. Referencias y arte intactos.
- PASS H3 Windows/Linux: 11 fases y 11.361 estados canónicos idénticos a referencia fijada `5e6a4f38`. PASS [revisión offline](https://github.com/Cacheirez/openfodder/actions/runs/51011441135) y 121 tests de auditoría. Evidencia completa en los jobs/artefactos; no duplicar informes ni relanzar éxitos.
- PASS Linux ASan/UBSan, LSan y TSan: motor completo con demos públicas y publicación/pausa activas; puertas estrictas superadas y sin hallazgos registrados. No equivale a instrumentar el IPC Win32 ni todas las pérdidas de GPU.
- PASS reutilizado CD32 M1P1 frente a fase 3: 1.899 estados idénticos off/0/1/N; replay termina Phase Failed/entrada agotada, NO victoria. Pérdida real del visor restaura ventana clásica M2P1 con HUD/terreno/actores visibles; tecla automática no ejecutada al detectar entrada física. Logs locales ignorados `build/scroll-play/scroll5-*`.
- Decisión SCR60: conservar congelado, sin retirada. Rutas opcionales CPU/shader y recuperación en `Window.cpp`, `WindowHD.cpp`, `Surface.hpp`; quitarlas ampliaría cambio/riesgo. El lanzador nuevo limpia sus flags. Candidatos anteriores, recuperación y ZIP ajeno intactos.
- ACEPTACIÓN final y cierre del hito recibidos de Miguel. Prueba humana centrada en M2P1; H3 pública no cubre toda la campaña CD32 ni acredita scanout. PR #1 permanece borrador, sin fusionar. Siguiente propuesta pendiente de autorización, sin iniciar.
