# Plan operativo — OpenFodder 3.1
**23-12-2026 · VIEWPORT.16_9.3 aceptado por Miguel y validado técnicamente. Entrega M2P1 completada; sin siguiente implementación autorizada.** Rama `modernization/windows-foundation` · PR #1 borrador, sin fusionar. Única autoridad operativa. [Reglas](../../AGENTS.md) · [Alcance](ALCANCE_H0_H10.md).

## Control operativo — estado y siguiente paso
**Validaciones pendientes COMPLETADAS para el piloto VIEWPORT.16_9.3. Sin tarea de implementación activa ni ampliación autorizada.** Miguel acepta el 16:9 lleno, bordes, pausa y mapa; selección/órdenes/disparo/HUD/audio y scroll ya aceptados. SCROLL.NUEVO permanece aceptado y cerrado.
- .1 `1e85cb17`: información lateral aceptada; .2 `7f79664e`: controles aceptados pero ocupación FAIL `ad6f6748`; .3 `76315c87`: encuadre ACEPTADO. Consolidación técnica `5d839a4d`; ajuste exclusivo de presupuesto Windows `1dfd1a72`, Source/inputs idénticos al consolidado.
- Composición: 400×225 = HUD 48 + escenario 352, sin reserva ni deformación. Cámara visual limitada al mapa, UI nativa sobre el mundo; HUD y área clásica marcada interactivos, laterales solo observación. Cámaras/selección lógicas independientes.
- Captura opcional 576×492, margen vertical adicional 64. Salto de cámara adelantado a escena: usar la cámara de la escena retenida también para la entrada; cobertura íntegra, sin extrapolar. Mapas insuficientes mantienen el canal clásico, no se inventa terreno.
- `PROBAR_JUEGO_16_9_COMPLETO_CD32.cmd` usa motor/visor consolidados, verificada identidad con los binarios locales probados. Original .3 recuperable en `build/viewport-fit/accepted-76315c87`; candidatos A/B/.2 y Source .3 conservados, además de SCR60 congelado y ZIP ajeno intacto.
- Autorización de procedencia aplicada SOLO a dos huellas Sprite_Core.cpp (vehículos y catálogo) y dos líneas del catálogo 2405→2409/944→948. Verificado: ninguna otra diferencia de contenido, H3, censos o aserciones.
- Siguiente acción: decidir con Miguel el próximo alcance. No iniciar otro hito, ampliar campaña/arte/HUD/zonas interactivas ni declarar H5.10 global cerrado; esta entrega sigue acotada a M2P1.
## Arquitectura y garantías
- Un bucle SDL por visor, renderer en su hilo principal, VSync confirmado sin segundo limitador; alternativa de pacing único. GPU persistente y cámara visual interpolada sin extrapolación; cortar saltos, pausas y falta de muestras. Las mediciones SDL no son scanout.
- Terreno GPU mutable y operaciones indexadas en orden; paleta/cero/OR/Save/Restore, sombras/anclas/recortes conservados. HUD y cursor nativos. Sin compositor SCR60 ni captura clásica final con HD superpuesto.
- Modo clásico independiente y fallback íntegro. H3 `5e6a4f3834a0a491468ea659f45f8e5f4fb785a8`, referencias/censos/aserciones intocables. Marcha nativa 8 direcciones × 3 claves; sprites actuales.
- Objetivo 8 GB RAM/2 GB VRAM; medir, limitar y recuperar ante fallo. Prototipo temprano: build focal, comparación real y prueba de integración; CI/equivalencia adicionales solo al estabilizar cambios que lo requieran. No repetir matrices por documentación o lanzador.

## Evidencia técnica consolidada — único registro
- Candidato Source `5d839a4d0952c7c959bc2dda6488fe98541e87d2`; Windows/VS2022 Release x64, SDL 3.4.0/Direct3D11/60 Hz local. Motor publicado `f2e8d41f…f995`, visor `2b87a542…cf4d`. PASS disponibilidad del lanzador, hashes y controles finales; no se repiten matrices por este cierre documental.
- PASS [Windows](https://github.com/Cacheirez/openfodder/actions/runs/51409022255) en `1dfd1a72`: 64/64 CTest, 29 demos, H3 11 fases/11.361 estados idénticos a referencia `5e6a4f38`; publicación/pausa, C01, HD 8×/12×, seis claves y paquete completo. Primer [Windows](https://github.com/Cacheirez/openfodder/actions/runs/51375016876) CANCELLED al agotar 60 min durante seis claves, NO PASS; presupuesto 90 sin quitar puertas, único nuevo intento Windows.
- PASS [Linux](https://github.com/Cacheirez/openfodder/actions/runs/51375016938) en `5d839a4d`: 63/63 CTest Release y 63/63 ASan, 29 demos, H3 11 fases/11.361 estados idénticos. ASan/UBSan, LSan, TSan y publicación/pausa instrumentadas completados con gates estrictos/sin hallazgos. No se repitió al cambiar solo presupuesto Windows/PLAN.
- PASS [arte offline](https://github.com/Cacheirez/openfodder/actions/runs/51375016920), 121 tests de auditoría y procedencia autorizada. Normalizador literal reconoce solo los dos bloques exactos de captura aceptados; aserciones originales intactas, mutaciones/repeticiones rechazadas. Visibilidad: 15 usos/9 ficheros, sin cambios.
- PASS focal: entrada/DPI/encuadre 9.281 y canal/composición 16.412; GPU clásico 7.662.288 píxeles, márgenes previos 7.128.000/99 posiciones, captura ampliada 486.000/5 posiciones. Sprite fuera del recorte nativo, crop original, orden/Save/Restore y HUD→UI→HUD sin banda; mapa estrecho conserva límites/canal original.
- Regresiones reales cubiertas: búfer 25 ms a 16 px/muestra excedía los 16 px superiores; ampliado margen de captura. Cámara 448,260 llegó antes que escena 20,4; resincronizar con cámara de esa escena, incluida entrada. Captura corrupta sigue rechazada. Registro inicial `sesion-20261223-013427` recuperó el clásico y NO se cuenta PASS.
- Último recorrido M2P1: 1.013 presentaciones cubiertas/0 fallos, 1 resincronización, 5.248.800 píxeles GPU y 845 verificaciones del motor/0 fallos. Ventana/maximizada, p50 ~16,67 ms/p95 hasta 16,88 ms, trabajo p95 hasta 2,17 ms, pico 67,40 MiB; no acredita scanout. Aceptación humana .3 incluida pausa/mapa recibida.
- CD32 M1P1 acotado: 1.899 estados idénticos al baseline off/0/1/N; nuevas lecturas 0/1 PASS, off/N válidos conservados. Final Phase Failed/entrada agotada, no victoria. No es replay de toda campaña CD32; sanitizadores Linux no instrumentan íntegramente IPC Win32/GPU. WSL local sin disco, no reparado/instalado; se utilizó CI Linux.
- Detalles completos en jobs/artefactos; logs locales ignorados `build/viewport-validation*`. Reglas/RNG/reloj/colisiones/selección/visibilidad/`mWasDrawn`/dirección/frame/audio y referencias intactos. PR #1 sigue en borrador, sin fusionar. Entrega terminada; no ampliar automáticamente.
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
| VIEWPORT.16_9.3 | ACEPTADO `76315c87`; validación técnica completada `5d839a4d`/`1dfd1a72`, piloto M2P1 entregado. |

- Source/motor del juego aceptado `09d83368`, motor `c6bbbcda…70b2`, visor A `98e65dd2…57cf`. H4 mínimo aceptado `b072bab1`, exe `d3947663…e033`, conservar. Ejecutables/lanzadores anteriores retenidos para A/B.
- Evidencia anterior SCROLL.NUEVO.5: [cierre técnico 535e451e](https://github.com/Cacheirez/openfodder/blob/535e451e85e577ec6998d35e9950fbf80bdd5e2f/docs/modernization/PLAN_TRABAJO.md), Windows/Linux/H3/sanitizadores y arte PASS; mantener sus referencias y candidatos.
- PASS previo CD32 M1P1 frente a fase 3: 1.899 estados idénticos off/0/1/N; final Phase Failed/entrada agotada, no victoria. Pérdida real de A restaura el clásico M2P1. Renovaciones autorizadas de huellas/líneas no alteran H3, censos ni aserciones; detalle en `535e451e`.
- **SCR60 congelado, NO aceptado**: shader `ab8a7875`, CPU `161ccc0e`; rutas, referencias, datos y lanzadores preservados. [Evidencia histórica](https://github.com/Cacheirez/openfodder/blob/ab8a7875e73531ea60946e23ab587007e2dc2058/docs/modernization/PLAN_TRABAJO.md). No retirar ni reutilizar su arquitectura. Fuera del alcance actual: arte/campaña nuevos, producción HD, H4 global y interacción panorámica ampliada sin revisión.
