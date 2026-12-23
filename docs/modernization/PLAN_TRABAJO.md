# Plan operativo — OpenFodder 3.1
**23-12-2026 · Miguel acepta VIEWPORT.16_9.3 (encuadre, bordes, pausa y mapa). Validaciones técnicas autorizadas y activas; Linux PASS; Windows cancelado por presupuesto, pendiente ejecución con 90 min.** Rama `modernization/windows-foundation` · PR #1 borrador, sin fusionar. Única autoridad operativa. [Reglas](../../AGENTS.md) · [Alcance](ALCANCE_H0_H10.md).

## Control operativo — tarea única
**Completar las validaciones técnicas de VIEWPORT.16_9.3 aceptado, sin ampliar el piloto M2P1.** Miguel confirma ocupación 16:9, bordes, pausa y mapa correctos; autoriza continuar las validaciones manteniendo garantías. SCROLL.NUEVO aceptado y cerrado.
- .1 `1e85cb17`: información lateral aceptada; .2 `7f79664e`: controles aceptados pero ocupación FAIL auditada `ad6f6748`; .3 `76315c87`: encuadre/controles/pausa/mapa ACEPTADOS. Fuente y ejecutables de recuperación conservados, incluida reconstrucción del visor .3 desde su commit en `build/viewport-fit/accepted-76315c87`.
- Composición: lienzo 400×225 = HUD 48 + escenario 352, sin reserva ni deformación. Cámara visual limitada al mapa, UI nativa sobre el mundo; HUD y área clásica marcada interactivos, laterales solo observación. Cámaras y selección lógicas independientes.
- Consolidación técnica: captura opcional 576×492 (margen vertical adicional de 64), orden/Save/Restore y recursos nativos. Ante salto de cámara adelantado a su escena, presentar la escena retenida con su propia cámara, también para la entrada. No extrapolar ni rebajar el control de cobertura; mapas insuficientes mantienen el canal clásico.
- Lanzador `PROBAR_JUEGO_16_9_COMPLETO_CD32.cmd`; arranque oculto hasta escena coherente, cobertura comprobada por presentación, error real recupera el clásico. Motor/visor de validación separados; publicar los ejecutables consolidados tras PASS. Candidatos anteriores, SCR60 y ZIP ajeno intactos.
- Miguel autoriza SOLO renovar Sprite_Core.cpp en `cd32-vehicle-capabilities.json` y `player-state-catalog-v1.json`, más líneas 2405→2409 y 944→948 de este último. Aplicado y verificado: ninguna otra diferencia de contenido, H3, censo o aserción.
- Puerta actual: CI Windows/Linux, H3 y sanitizadores pertinentes; registrar evidencia mínima y detenerse al completar. No iniciar otro hito, ampliar campaña/arte/HUD/zonas interactivas ni declarar H5.10 global cerrado.
## Arquitectura y garantías
- Un bucle SDL por visor, renderer en su hilo principal, VSync confirmado sin segundo limitador; alternativa de pacing único. GPU persistente y cámara visual interpolada sin extrapolación; cortar saltos, pausas y falta de muestras. Las mediciones SDL no son scanout.
- Terreno GPU mutable y operaciones indexadas en orden; paleta/cero/OR/Save/Restore, sombras/anclas/recortes conservados. HUD y cursor nativos. Sin compositor SCR60 ni captura clásica final con HD superpuesto.
- Modo clásico independiente y fallback íntegro. H3 `5e6a4f3834a0a491468ea659f45f8e5f4fb785a8`, referencias/censos/aserciones intocables. Marcha nativa 8 direcciones × 3 claves; sprites actuales.
- Objetivo 8 GB RAM/2 GB VRAM; medir, limitar y recuperar ante fallo. Prototipo temprano: build focal, comparación real y prueba de integración; CI/equivalencia adicionales solo al estabilizar cambios que lo requieran. No repetir matrices por documentación o lanzador.

## Evidencia del candidato técnico (este commit)
- Base aceptada `76315c87274bacbde3152f462e512014b0d07805`; Windows/VS2022 Release x64, SDL 3.4.0/Direct3D11/60 Hz. PASS builds focales de motor/visor/GPU. Originales A/B/.2 y motor .3 conservados; no cambia ninguna referencia H3 ni censo.
- PASS 121 tests de auditoría, procedencia autorizada y controles del normalizador literal: reconoce solo los dos bloques exactos de captura aceptados, conserva aserciones originales y rechaza mutaciones/repeticiones. Auditoría de visibilidad: 15 usos/9 ficheros, sin cambios. PASS entrada/DPI/encuadre 9.281 y canal/composición nativa 16.412, reutilizados donde no cambió el Source probado.
- PASS GPU: controles clásicos 7.662.288 píxeles y anteriores márgenes 7.128.000/99 posiciones; captura ampliada 486.000/5 posiciones, sprite fuera del recorte nativo, crop original y Save/Restore; HUD→UI→HUD sin banda. Añadidas regresiones reales: 25 ms de búfer a 16 px/muestra y cámara 448,260 adelantada a la escena 20,4. Cobertura corrupta sigue rechazada.
- Último recorrido M2P1: 1.013 presentaciones cubiertas, 0 huecos/rechazos, 1 resincronización de cámara; 5.248.800 píxeles GPU, 845 verificaciones del motor/0 fallos. Ventana y maximizada; p50 ~16,67 ms/p95 hasta 16,88 ms, trabajo p95 hasta 2,17 ms, pico 67,40 MiB. No acredita scanout.
- El registro inicial `sesion-20261223-013427` terminó por cobertura insuficiente y recuperó el clásico; no se declara PASS. Diagnóstico posterior capturó salto de cámara anterior a escena y el caso de desplazamiento rápido excedió los 16 px superiores. Ambos corregidos con datos retenidos y comprobados; sin modificar reloj, RNG, visibilidad lógica, `mWasDrawn`, selección, dirección/frame ni audio.
- Equivalencia acotada M1P1 frente a baseline conservado: 1.899 estados idénticos off/N (final Phase Failed/entrada agotada, no victoria); mapa estrecho conserva canal/límites originales. Prueba real M2P1 con oráculo de píxeles, sin replay lógico de toda campaña. Aceptación humana de .3 incluida pausa/mapa recibida.
- PASS Linux y arte offline `5d839a4d`; Windows pasó CTest/H3/HD pero agotó 60 min durante seis claves y omitió empaquetado: CANCELLED, NO PASS. Presupuesto Windows ampliado a 90 min sin cambiar pruebas; ejecución manual solo Windows, Linux/arte válidos no se repiten. WSL local ausente, sin repararlo.
- Logs locales `build/viewport-validation*`; artefactos en CI. Próximo paso: completar Windows (primer job no válido por límite), publicar ejecutables consolidados y registrar cierre técnico; no ampliar alcance.
## Hitos aceptados y recuperación
| Paso | Estado y referencia |
|---|---|
| SCROLL.NUEVO.1 | ACEPTADO `023d2c93`: GPU persistente, cámara autónoma H/V/D. |
| SCROLL.NUEVO.2 | ACEPTADO `13c4fcf7`: cámara original fluida M2P1. |
| SCROLL.NUEVO.3 | ACEPTADO `ab3ff145`: terreno mutable, actores y sombras. |
| SCROLL.NUEVO.4 | ACEPTADO `62a89f18`: HUD/controles/audio; corrección de terreno aceptada `09d83368`. |
| SCROLL.NUEVO.5 | ACEPTADO y CERRADO, técnico `535e451e85e577ec6998d35e9950fbf80bdd5e2f`; aceptación documentada `4acaef60`. |
| VIEWPORT.16_9.1 | ACEPTADA información táctica lateral de B `1e85cb17`; scroll valorado bien por Miguel. |
| VIEWPORT.16_9.2 | Controles/HUD/pausa/audio ACEPTADOS; ocupación FAIL `ad6f6748`, candidato anterior conservado. |
| VIEWPORT.16_9.3 | ACEPTADO `76315c87`; consolidación y validaciones técnicas en curso. |

- Source/motor del juego aceptado `09d83368`, motor `c6bbbcda…70b2`, visor A `98e65dd2…57cf`. H4 mínimo aceptado `b072bab1`, exe `d3947663…e033`, conservar. Ejecutables/lanzadores anteriores retenidos para A/B.
- PASS previo [Windows](https://github.com/Cacheirez/openfodder/actions/runs/51011441124): 64/64 CTest, 29 demos; [Linux](https://github.com/Cacheirez/openfodder/actions/runs/51011441038): 63/63 CTest Release y ASan, 29 demos; H3 11 fases/11.361 estados idénticos en ambos. [Arte offline](https://github.com/Cacheirez/openfodder/actions/runs/51011441135) y 121 tests PASS; ASan/UBSan/LSan/TSan pertinentes completos sin hallazgos. No cubre todo IPC Win32/GPU/campaña CD32.
- PASS previo CD32 M1P1 frente a fase 3: 1.899 estados idénticos off/0/1/N; final Phase Failed/entrada agotada, no victoria. Pérdida real de A restaura el clásico M2P1. Renovaciones autorizadas de huellas/líneas no alteran H3, censos ni aserciones; detalle en `535e451e`.
- **SCR60 congelado, NO aceptado**: shader `ab8a7875`, CPU `161ccc0e`; rutas, referencias, datos y lanzadores preservados. [Evidencia histórica](https://github.com/Cacheirez/openfodder/blob/ab8a7875e73531ea60946e23ab587007e2dc2058/docs/modernization/PLAN_TRABAJO.md). No retirar ni reutilizar su arquitectura. Fuera del alcance actual: arte/campaña nuevos, producción HD, H4 global y interacción panorámica ampliada sin revisión.
