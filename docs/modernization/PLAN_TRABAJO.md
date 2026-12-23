# Plan operativo — OpenFodder 3.1
**23-12-2026 · Controles/HUD/pausa/audio de VIEWPORT.16_9.2 aceptados jugando; auditoría de ocupación 16:9 FAIL, sin cierre del viewport.** Rama `modernization/windows-foundation` · PR #1 borrador, sin fusionar. Única autoridad operativa. [Reglas](../../AGENTS.md) · [Alcance H0–H10](ALCANCE_H0_H10.md).

## Control operativo — tarea única
**VIEWPORT.16_9.2: jugabilidad aceptada; ocupación real del 16:9 NO cumple. Revisar la corrección de encuadre antes de ampliar captura/información.** Miguel acepta la información táctica lateral de B y ve bien el scroll; autoriza integrar el viewport 16:9 conservando las garantías. SCROLL.NUEVO permanece aceptado y cerrado.
- VIEWPORT.16_9.1 `1e85cb17` ACEPTADO en información lateral; visor B, binario y comparación A/B conservados. No confundir esta aceptación con la jugabilidad de la nueva integración.
- Candidato .2: un único visor controla el motor aceptado y compone 400×225 nativos sin estirar. HUD 48, reserva 32 y mundo 320; márgenes de mundo +32 izquierda/+16 derecha. Sin nueva decisión artística ni captura/activación de actores adicionales.
- Interacción: HUD original y mundo entre líneas (272 píxeles clásicos). Laterales solo de observación; se rechazan clics allí, sin desplazarlos a otro destino. Coordenadas inversas, cursor, pausa/mapa centrados y DPI ajustados en el visor; no se amplían selección/visibilidad lógica, reglas ni `mWasDrawn`.
- Lanzador `PROBAR_JUEGO_16_9_CD32.cmd`; controles originales, P pausa, F11, Ctrl+Q salir. El piloto termina al cambiar de escena. `PROBAR_JUEGO_CD32.cmd` y `PROBAR_VIEWPORT_16_9.cmd` mantienen sus modos anteriores; fallback clásico íntegro ante fallo real.
- Miguel confirma selección, órdenes, disparo mantenido, HUD, pausa y audio correctos. Solicita auditar que la imagen llene el 16:9 durante toda la partida: FAIL de composición/ocupación, no fallo de controles. No ampliar captura, zonas interactivas, fases, HUD o arte automáticamente.
## Arquitectura y garantías
- Un bucle SDL por visor, renderer en su hilo principal, VSync confirmado sin segundo limitador; alternativa de pacing único. Recursos GPU persistentes, cámara visual interpolada sin extrapolación; cortar saltos, reinicios, pausas, límites y falta de muestras. Las mediciones SDL no son scanout.
- Terreno GPU mutable y operaciones indexadas en orden; paleta/cero/OR/Save/Restore, sombras/anclas/recortes conservados. HUD y cursor nativos. Sin compositor SCR60 ni captura clásica final con HD superpuesto.
- Modo clásico independiente y fallback íntegro. H3 `5e6a4f3834a0a491468ea659f45f8e5f4fb785a8`, referencias/censos/aserciones intocables. Marcha nativa 8 direcciones × 3 claves; sprites clásicos actuales, sin nuevo arte autorizado.
- Objetivo 8 GB RAM/2 GB VRAM; medir, limitar y recuperar ante fallo. Prototipo temprano: build focal, comparación real y prueba de integración; CI/equivalencia adicionales solo al estabilizar cambios que lo requieran. No repetir matrices por documentación o lanzador.

## Evidencia del candidato y revisión VIEWPORT.16_9.2
- Candidato `7f79664edfcc5d0c6736ccf6c60ce58abeb99d09`, Windows/VS2022 Release x64, SDL 3.4.0/Direct3D11/60 Hz. Source/motor sin cambios; visor A `98e65dd2…57cf`, motor `c6bbbcda…70b2` y B `c42fd71c…caa0` conservados. Esta revisión solo modifica documentación.
- PASS técnico previo: build focal; 1.983 controles de coordenadas/DPI/bandas/UI/entrada, composición GPU 7.662.288 píxeles clásicos y 7.128.000 ampliados/99 posiciones. Integración M2P1: 3.312.000 píxeles/0 rechazos, controlador conectado. Referencias y aserciones intactas; CI/H3/0/1/N anteriores conservados, no repetidos ni declarados nuevos.
- PASS humano recibido: selección, órdenes, disparo mantenido, HUD, pausa y audio. Registro jugado `build/viewport-play/sesion-20261223-002105`: 6.713 escenas del visor, 203 eventos, 0 desconexiones; 5.788 muestras móviles a 1920×1080, p95 hasta 18,60 ms, 0 huecos >33/50 ms; pico 66,71 MiB. No hubo verificación de píxeles en esa partida.
- FAIL ocupación: solo el contenedor 400×225 es 16:9. HUD 48 + reserva negra 32 + mundo 320; el mundo es 320×225 (1,4222:1), no 16:9. La reserva ocupa el 8 % del ancho y el HUD+escenario suman como máximo el 92 %, sin formar una imagen continua por la franja intermedia.
- FAIL bordes: el visor mantiene cámara clásica menos 32 y recorta al mapa. En los extremos alcanzados x=16/448, el dibujo de mundo se reduce a 288/304×225 y deja otros 32/16 píxeles negros. La cámara visual no se adapta para mantener toda la anchura del encuadre.
- UI no mundial: se centra a 320×225 con márgenes de 40 por lado; tampoco llena el contenedor. El registro indica una publicación UI, sin marcas temporales que permitan localizarla o reconstruir todos los fotogramas.
- Corroboración sobre captura técnica previa `build/viewport-play.png` (no vídeo de la partida): 3840×2093, lienzo calculado ~3721×2093; 311.364/311.364 píxeles del interior de la reserva son negros. Auditoría del cálculo de composición y límites confirma las causas, sin cambiar ni volver a ejecutar el juego.
- Límite de evidencia: no hay vídeo ni geometría por frame de la sesión guardados; el log agrega movimiento/salida, no ocupación, pausa/resize ni extensión dibujada en cada instante. NO permite certificar «en todo momento»; pruebas de igualdad de píxeles tampoco acreditaban ocupación 16:9. Queda rectificada esa interpretación del candidato.
- Próximo paso propuesto, sin iniciar: llenar el lienzo con HUD+escenario, eliminar la reserva y resolver cámara visual/bordes y cobertura lateral de actores sin tocar visibilidad lógica/`mWasDrawn`. Requiere revisar el encuadre/información adicional antes de ampliar captura. No estirar ni ocultar huecos para declarar PASS. Candidatos, SCR60 y ZIP ajeno intactos.
## Hitos aceptados y recuperación
| Paso | Estado y referencia |
|---|---|
| SCROLL.NUEVO.1 | ACEPTADO `023d2c93`: GPU persistente, cámara autónoma H/V/D. |
| SCROLL.NUEVO.2 | ACEPTADO `13c4fcf7`: cámara original fluida M2P1. |
| SCROLL.NUEVO.3 | ACEPTADO `ab3ff145`: terreno mutable, actores y sombras. |
| SCROLL.NUEVO.4 | ACEPTADO `62a89f18`: HUD/controles/audio; corrección de terreno aceptada `09d83368`. |
| SCROLL.NUEVO.5 | ACEPTADO y CERRADO, técnico `535e451e85e577ec6998d35e9950fbf80bdd5e2f`; aceptación documentada `4acaef60`. |
| VIEWPORT.16_9.1 | ACEPTADA información táctica lateral de B `1e85cb17`; scroll valorado bien por Miguel. |
| VIEWPORT.16_9.2 | Controles/HUD/pausa/audio ACEPTADOS; ocupación 16:9 FAIL, pendiente corregir/revisar encuadre. |

- Source/motor del juego aceptado `09d83368`, motor `c6bbbcda…70b2`, visor A `98e65dd2…57cf`. H4 mínimo aceptado `b072bab1`, exe `d3947663…e033`, conservar. Ejecutables/lanzadores anteriores retenidos para A/B.
- PASS previo [Windows](https://github.com/Cacheirez/openfodder/actions/runs/51011441124): 64/64 CTest, 29 demos; [Linux](https://github.com/Cacheirez/openfodder/actions/runs/51011441038): 63/63 CTest Release y ASan, 29 demos; H3 11 fases/11.361 estados idénticos en ambos. [Arte offline](https://github.com/Cacheirez/openfodder/actions/runs/51011441135) y 121 tests PASS; ASan/UBSan/LSan/TSan pertinentes completos sin hallazgos. No cubre todo IPC Win32/GPU/campaña CD32.
- PASS previo CD32 M1P1 frente a fase 3: 1.899 estados idénticos off/0/1/N; final Phase Failed/entrada agotada, no victoria. Pérdida real de A restaura el clásico M2P1. Renovaciones autorizadas de huellas/líneas no alteran H3, censos ni aserciones; detalle en `535e451e`.
- **SCR60 congelado, NO aceptado**: shader `ab8a7875`, CPU `161ccc0e`; rutas, referencias, datos y lanzadores preservados. [Evidencia histórica](https://github.com/Cacheirez/openfodder/blob/ab8a7875e73531ea60946e23ab587007e2dc2058/docs/modernization/PLAN_TRABAJO.md). No retirar ni reutilizar su arquitectura. Fuera del alcance actual: arte/campaña nuevos, producción HD, H4 global y interacción panorámica ampliada sin revisión.
