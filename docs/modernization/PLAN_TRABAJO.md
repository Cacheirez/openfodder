# Plan operativo — OpenFodder 3.1
**23-12-2026 · Corrección de encuadre M2P1 autorizada; VIEWPORT.16_9.3 con HUD+escenario completos, pendiente de valoración.** Rama `modernization/windows-foundation` · PR #1 borrador, sin fusionar. Única autoridad operativa. [Reglas](../../AGENTS.md) · [Alcance H0–H10](ALCANCE_H0_H10.md).

## Control operativo — tarea única
**VIEWPORT.16_9.3: corregir el encuadre M2P1 para llenar HUD+escenario en 16:9, sin estirar ni cambiar la simulación. AUTORIZADO por Miguel; detenerse con candidato para valoración.** SCROLL.NUEVO permanece aceptado y cerrado.
- .1 `1e85cb17`: información lateral aceptada; .2 `7f79664e`: selección, órdenes, disparo, HUD, pausa y audio aceptados, pero ocupación FAIL auditada en `ad6f6748`. Candidatos/binarios y comparación A/B conservados.
- .3: lienzo 400×225 = HUD nativo 48 + escenario 352, sin reserva. Cámara exclusivamente visual centrada y limitada al mapa para llenar los bordes; la cámara lógica y sus límites no cambian. UI original centrada sobre el escenario panorámico real, sin deformarla.
- Captura opcional de presentación: geometría original antes del recorte, recursos resueltos ya existentes, orden/Save/Restore y sombras nativas. Canvas 576×364, sin modificar visibilidad lógica, `mWasDrawn`, registros, RNG, reloj, colisiones, dirección/frame ni audio. No reutiliza el compositor SCR60.
- Entrada: inversa ligada a la cámara de la imagen presentada; HUD y área clásica marcada interactivos, laterales solo observación. En bordes se desplaza la marca con el encuadre, sin enviar un clic a otra posición ni ampliar selección lógica.
- Nuevo lanzador `PROBAR_JUEGO_16_9_COMPLETO_CD32.cmd`; motor/visor propios, M2P1, P pausa, F11, Ctrl+Q salir. Arranque oculto hasta escena coherente; comprobación de cobertura en cada presentación visible; error real recupera el clásico. Mapas insuficientes conservan canal clásico, no se inventa terreno. Piloto termina al cambiar de escena.
- Puerta actual: valorar encuadre, bordes, continuidad/oclusiones, cursor, órdenes y pausa/mapa. PENDIENTE Miguel; no ampliar campaña, zonas interactivas, arte o HUD automáticamente. Lanzadores anteriores intactos; no repetir matrices válidas sin motivo.
## Arquitectura y garantías
- Un bucle SDL por visor, renderer en su hilo principal, VSync confirmado sin segundo limitador; alternativa de pacing único. GPU persistente y cámara visual interpolada sin extrapolación; cortar saltos, pausas y falta de muestras. Las mediciones SDL no son scanout.
- Terreno GPU mutable y operaciones indexadas en orden; paleta/cero/OR/Save/Restore, sombras/anclas/recortes conservados. HUD y cursor nativos. Sin compositor SCR60 ni captura clásica final con HD superpuesto.
- Modo clásico independiente y fallback íntegro. H3 `5e6a4f3834a0a491468ea659f45f8e5f4fb785a8`, referencias/censos/aserciones intocables. Marcha nativa 8 direcciones × 3 claves; sprites actuales.
- Objetivo 8 GB RAM/2 GB VRAM; medir, limitar y recuperar ante fallo. Prototipo temprano: build focal, comparación real y prueba de integración; CI/equivalencia adicionales solo al estabilizar cambios que lo requieran. No repetir matrices por documentación o lanzador.

## Evidencia VIEWPORT.16_9.3 (este commit)
- Windows/VS2022 Release x64, SDL 3.4.0/Direct3D11/60 Hz. PASS build focal de motor, `viewport_fit` y controles existentes; Source añade captura de presentación opcional, con motor separado `build/viewport-fit/engine`. Binarios aceptados A/B/.2 y motor anterior conservan SHA256; H3/censos/referencias/aserciones sin renovar ni modificar.
- PASS 9.281 controles de entrada/DPI/encuadre, 16.412 del canal/composición nativa y auditoría de visibilidad (15 usos/9 ficheros). Cámara visual comprobada en todo el rango y fracciones, HUD/escenario sin reserva; clics se mantienen en coordenadas/selección clásicas, UI centrada sin estirar.
- PASS GPU: controles clásicos 7.662.288 píxeles, márgenes anteriores 7.128.000/99 posiciones, nueva captura 486.000/5 posiciones, sprite fuera del recorte nativo y conservación del crop original/Save/Restore. Transición HUD→UI sobre mundo→HUD verificada con lectura GPU: laterales y antigua franja cubiertos; recuperación de mapa estrecho comprobada.
- PASS M2P1 real: 1.022 presentaciones cubiertas, 0 huecos/rechazos, 5.248.800 píxeles GPU verificados; motor 851 verificaciones clásicas y del crop ampliado/0 fallos. Captura `build/viewport-fit.png` inspeccionada: HUD pegado al escenario, sin zoom, estiramiento ni reserva. UI real aún no ejercitada en ese recorrido.
- Registro prolongado posterior: 11.166 presentaciones cubiertas/0 fallos, 6.502 muestras móviles, p50 ~16,67 ms/p95 hasta 18,75 ms, 2 huecos >50 ms, trabajo p95 hasta 1,87 ms, pico 65,49 MiB. No acredita scanout ni aceptación jugable; espera inicial oculta separada.
- Equivalencia acotada M1P1 frente al baseline conservado: 1.899 estados idénticos off/N (RNG/dirección/`mWasDrawn` incluidos), final Phase Failed/entrada agotada, no victoria. Su mapa solo tiene 272 píxeles útiles: ampliar allí produjo discrepancia con el wrap clásico; causa corregida conservando canal/límites originales cuando no caben 400 píxeles. No equivale a replay lógico completo de M2P1 ni de campaña.
- PENDIENTE aceptación humana del encuadre corregido y UI/oclusiones laterales. Control de Windows: fallo al recuperar foco, sin tecla inyectada ni prueba de pausa acreditada. CI pertinente/H3 completo y controles de procedencia del Source nuevo se revisarán al estabilizar; no se atribuyen los PASS históricos a este motor nuevo ni se renuevan huellas sin revisión.
- Logs/capturas locales ignorados `build/viewport-fit*`; conservar candidatos, SCR60 y ZIP ajeno. Próximo paso exclusivamente valoración de Miguel; no cerrar H5.10 por los PASS técnicos de este piloto.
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
| VIEWPORT.16_9.3 | Corrección autorizada: HUD 48 + escenario 352 sin reserva, PENDIENTE valoración. |

- Source/motor del juego aceptado `09d83368`, motor `c6bbbcda…70b2`, visor A `98e65dd2…57cf`. H4 mínimo aceptado `b072bab1`, exe `d3947663…e033`, conservar. Ejecutables/lanzadores anteriores retenidos para A/B.
- PASS previo [Windows](https://github.com/Cacheirez/openfodder/actions/runs/51011441124): 64/64 CTest, 29 demos; [Linux](https://github.com/Cacheirez/openfodder/actions/runs/51011441038): 63/63 CTest Release y ASan, 29 demos; H3 11 fases/11.361 estados idénticos en ambos. [Arte offline](https://github.com/Cacheirez/openfodder/actions/runs/51011441135) y 121 tests PASS; ASan/UBSan/LSan/TSan pertinentes completos sin hallazgos. No cubre todo IPC Win32/GPU/campaña CD32.
- PASS previo CD32 M1P1 frente a fase 3: 1.899 estados idénticos off/0/1/N; final Phase Failed/entrada agotada, no victoria. Pérdida real de A restaura el clásico M2P1. Renovaciones autorizadas de huellas/líneas no alteran H3, censos ni aserciones; detalle en `535e451e`.
- **SCR60 congelado, NO aceptado**: shader `ab8a7875`, CPU `161ccc0e`; rutas, referencias, datos y lanzadores preservados. [Evidencia histórica](https://github.com/Cacheirez/openfodder/blob/ab8a7875e73531ea60946e23ab587007e2dc2058/docs/modernization/PLAN_TRABAJO.md). No retirar ni reutilizar su arquitectura. Fuera del alcance actual: arte/campaña nuevos, producción HD, H4 global y interacción panorámica ampliada sin revisión.
