# Plan operativo — OpenFodder 3.1
**22-12-2026 · Información lateral de VIEWPORT.16_9.1 aceptada; integración 16:9 M2P1 autorizada, candidato .2 pendiente de valoración jugable.** Rama `modernization/windows-foundation` · PR #1 borrador, sin fusionar. Única autoridad operativa. [Reglas](../../AGENTS.md) · [Alcance H0–H10](ALCANCE_H0_H10.md).

## Control operativo — tarea única
**VIEWPORT.16_9.2: candidato jugable integrado en M2P1; detenerse para valoración antes de ampliar.** Miguel acepta la información táctica lateral de B y ve bien el scroll; autoriza integrar el viewport 16:9 conservando las garantías. SCROLL.NUEVO permanece aceptado y cerrado.
- VIEWPORT.16_9.1 `1e85cb17` ACEPTADO en información lateral; visor B, binario y comparación A/B conservados. No confundir esta aceptación con la jugabilidad de la nueva integración.
- Candidato .2: un único visor controla el motor aceptado y compone 400×225 nativos sin estirar. HUD 48, reserva 32 y mundo 320; márgenes de mundo +32 izquierda/+16 derecha. Sin nueva decisión artística ni captura/activación de actores adicionales.
- Interacción: HUD original y mundo entre líneas (272 píxeles clásicos). Laterales solo de observación; se rechazan clics allí, sin desplazarlos a otro destino. Coordenadas inversas, cursor, pausa/mapa centrados y DPI ajustados en el visor; no se amplían selección/visibilidad lógica, reglas ni `mWasDrawn`.
- Lanzador `PROBAR_JUEGO_16_9_CD32.cmd`; controles originales, P pausa, F11, Ctrl+Q salir. El piloto termina al cambiar de escena. `PROBAR_JUEGO_CD32.cmd` y `PROBAR_VIEWPORT_16_9.cmd` mantienen sus modos anteriores; fallback clásico íntegro ante fallo real.
- Puerta actual: Miguel prueba selección, órdenes, disparo mantenido, HUD, pausa y audio en el encuadre integrado. PENDIENTE aceptación jugando; no ampliar zonas interactivas, captura, fases, HUD o arte automáticamente.
## Arquitectura y garantías
- Un bucle SDL por visor, renderer en su hilo principal, VSync confirmado sin segundo limitador; alternativa de pacing único. Recursos GPU persistentes, cámara visual interpolada sin extrapolación; cortar saltos, reinicios, pausas, límites y falta de muestras. Las mediciones SDL no son scanout.
- Terreno GPU mutable y operaciones indexadas en orden; paleta/cero/OR/Save/Restore, sombras/anclas/recortes conservados. HUD y cursor nativos. Sin compositor SCR60 ni captura clásica final con HD superpuesto.
- Modo clásico independiente y fallback íntegro. H3 `5e6a4f3834a0a491468ea659f45f8e5f4fb785a8`, referencias/censos/aserciones intocables. Marcha nativa 8 direcciones × 3 claves; sprites clásicos actuales, sin nuevo arte autorizado.
- Objetivo 8 GB RAM/2 GB VRAM; medir, limitar y recuperar ante fallo. Prototipo temprano: build focal, comparación real y prueba de integración; CI/equivalencia adicionales solo al estabilizar cambios que lo requieran. No repetir matrices por documentación o lanzador.

## Evidencia del candidato VIEWPORT.16_9.2 (este commit)
- Windows/VS2022 Release x64, SDL 3.4.0/Direct3D11, monitor 3840×2160/60 Hz. PASS build focal `viewport_play`, `test_native_play` y prueba GPU existente. Sin cambios en Source ni configuración lógica; motor `c6bbbcda…70b2`, visor A `98e65dd2…57cf` y B `c42fd71c…caa0` intactos.
- PASS 1.983 comprobaciones de entrada: inversa nativa, HUD, bandas, UI centrada, frescura, identidad de selección, cola, DPI 100/125/150/175/200/300 %, ventana/salida hasta UHD. Corregido redondeo numérico en límites con DPI fraccionario; aserciones originales conservadas.
- PASS composición GPU: 7.662.288 píxeles clásicos y 7.128.000 ampliados/99 posiciones; OR/cero/orden, Save/Restore, paleta y mutación de tesela intactos. Se conserva el control de dos lectores y aislamiento de B.
- PASS integración M2P1: 806 escenas/6.850 actores acumulados, 3.312.000 píxeles verificados, 0 rechazos; motor 866 verificaciones/0 fallos, controlador conectado. Ventana 1920×1080 y maximizada 3840×2093; captura del cursor/HUD/mundo inspeccionada. No se inyectaron entradas durante esta prueba.
- Retornos de present: p50 ~16,66 ms, p95 hasta 17,94 ms; 0 huecos >33/50 ms en 735 muestras móviles; trabajo p95 hasta 1,32 ms, pico working set 163,20 MiB. No acredita scanout ni aceptación humana. Último ajuste elimina la leyenda de diagnóstico de B en el modo integrado; build incremental PASS, sin repetir matrices.
- Equivalencia: mismo motor aceptado, entradas convertidas a coordenadas clásicas y márgenes sin entrada. CI/H3/0/1/N anteriores se conservan; no se repiten ni se declaran nueva CI/equivalencia ejecutadas para este candidato temprano de presentación.
- PENDIENTE recorrido humano del candidato integrado, especialmente selección/órdenes/disparo, entrar/salir de márgenes, pausa y audio. No acredita H5.10 completo, campaña ni interacción panorámica ampliada.
- Logs/capturas locales ignorados `build/viewport-play*`; original/candidatos, SCR60 y ZIP ajeno intactos. Próximo paso: valoración de Miguel, sin ampliar alcance antes de recibirla.
## Hitos aceptados y recuperación
| Paso | Estado y referencia |
|---|---|
| SCROLL.NUEVO.1 | ACEPTADO `023d2c93`: GPU persistente, cámara autónoma H/V/D. |
| SCROLL.NUEVO.2 | ACEPTADO `13c4fcf7`: cámara original fluida M2P1. |
| SCROLL.NUEVO.3 | ACEPTADO `ab3ff145`: terreno mutable, actores y sombras. |
| SCROLL.NUEVO.4 | ACEPTADO `62a89f18`: HUD/controles/audio; corrección de terreno aceptada `09d83368`. |
| SCROLL.NUEVO.5 | ACEPTADO y CERRADO, técnico `535e451e85e577ec6998d35e9950fbf80bdd5e2f`; aceptación documentada `4acaef60`. |
| VIEWPORT.16_9.1 | ACEPTADA información táctica lateral de B `1e85cb17`; scroll valorado bien por Miguel. |
| VIEWPORT.16_9.2 | Integración M2P1 AUTORIZADA; candidato jugable PENDIENTE de valoración. |

- Source/motor del juego aceptado `09d83368`, motor `c6bbbcda…70b2`, visor A `98e65dd2…57cf`. H4 mínimo aceptado `b072bab1`, exe `d3947663…e033`, conservar. Ejecutables/lanzadores anteriores retenidos para A/B.
- PASS previo [Windows](https://github.com/Cacheirez/openfodder/actions/runs/51011441124): 64/64 CTest, 29 demos; [Linux](https://github.com/Cacheirez/openfodder/actions/runs/51011441038): 63/63 CTest Release y ASan, 29 demos; H3 11 fases/11.361 estados idénticos en ambos. [Arte offline](https://github.com/Cacheirez/openfodder/actions/runs/51011441135) y 121 tests PASS; ASan/UBSan/LSan/TSan pertinentes completos sin hallazgos. No cubre todo IPC Win32/GPU/campaña CD32.
- PASS previo CD32 M1P1 frente a fase 3: 1.899 estados idénticos off/0/1/N; final Phase Failed/entrada agotada, no victoria. Pérdida real de A restaura el clásico M2P1. Renovaciones autorizadas de huellas/líneas no alteran H3, censos ni aserciones; detalle en `535e451e`.
- **SCR60 congelado, NO aceptado**: shader `ab8a7875`, CPU `161ccc0e`; rutas, referencias, datos y lanzadores preservados. [Evidencia histórica](https://github.com/Cacheirez/openfodder/blob/ab8a7875e73531ea60946e23ab587007e2dc2058/docs/modernization/PLAN_TRABAJO.md). No retirar ni reutilizar su arquitectura. Fuera del alcance actual: arte/campaña nuevos, producción HD, H4 global y interacción panorámica ampliada sin revisión.
