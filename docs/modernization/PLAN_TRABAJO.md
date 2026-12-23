# Plan operativo — OpenFodder 3.1
**22-12-2026 · VIEWPORT.16_9.1 autorizado por Miguel en M2P1; candidato de observación pendiente de valoración.** Rama `modernization/windows-foundation` · PR #1 borrador, sin fusionar. Única autoridad operativa. [Reglas](../../AGENTS.md) · [Alcance H0–H10](ALCANCE_H0_H10.md).

## Control operativo — tarea única
**VIEWPORT.16_9.1: detenerse para revisar con Miguel la información táctica lateral ANTES de integrarla en el juego.** SCROLL.NUEVO está aceptado y cerrado; no reabrir sus matrices válidas.
- Autorización: M2P1, recursos actuales, comparación A/B y garantías conservadas. Sin nuevas familias, campaña ni ampliación automática de H4/H5.
- Candidato: visor B separado, solo observador de los mismos canales del A aceptado. A mantiene la entrada y el encuadre clásico; B nunca publica puntero, eventos, cierre ni identidad de controlador. Source y motor intactos.
- B compone 400×225 nativos (16:9), sin estirar: HUD original 48, leyenda provisional 32, mundo 320. Márgenes fiables del lienzo ya producido: +32 a la izquierda y +16 a la derecha; líneas delimitan los 272 píxeles clásicos. No es el diseño final de HUD/encuadre.
- El dibujo adicional aprovecha operaciones nativas existentes; no activa entidades ni cambia visibilidad/selección lógica, `mWasDrawn`, RNG, reloj, colisiones o audio. Los márgenes no garantizan todos los actores fuera del dibujo clásico; no ampliar su censo antes de la revisión.
- Lanzador `PROBAR_VIEWPORT_16_9.cmd`: A jugable y B de observación en la misma partida M2P1. TAB en B alterna encuadres; F11/ventana maximizable; Esc cierra solo B. UI/pausa originales centradas sin estirar. B termina al cambiar de escena.
- Puerta actual: valorar utilidad/ventaja táctica y decidir encuadre/visibilidad adicional. PENDIENTE Miguel; no integrar controles panorámicos ni ampliar capturas/fases antes de esa decisión.

## Arquitectura y garantías
- Un bucle SDL por visor, renderer en su hilo principal, VSync confirmado sin segundo limitador; alternativa de pacing único. Recursos GPU persistentes, cámara visual interpolada sin extrapolación; cortar saltos, reinicios, pausas, límites y falta de muestras. Las mediciones SDL no son scanout.
- Terreno GPU mutable y operaciones indexadas en orden; paleta/cero/OR/Save/Restore, sombras/anclas/recortes conservados. HUD y cursor nativos. Sin compositor SCR60 ni captura clásica final con HD superpuesto.
- Modo clásico independiente y fallback íntegro. H3 `5e6a4f3834a0a491468ea659f45f8e5f4fb785a8`, referencias/censos/aserciones intocables. Marcha nativa 8 direcciones × 3 claves; sprites clásicos actuales, sin nuevo arte autorizado.
- Objetivo 8 GB RAM/2 GB VRAM; medir, limitar y recuperar ante fallo. Prototipo temprano: build focal, comparación real y prueba de integración; CI/equivalencia adicionales solo al estabilizar cambios que lo requieran. No repetir matrices por documentación o lanzador.

## Evidencia del candidato VIEWPORT.16_9.1 (este commit)
- Windows/VS2022 Release x64, SDL 3.4.0/Direct3D11, pantalla 3840×2160/60 Hz, ventanas 1280×720. Build focal `viewport_preview` y `test_native_scene_sdl` PASS; binarios aceptados conservan sus SHA256.
- PASS control GPU existente: 7.662.288 píxeles clásicos, OR/cero/orden, Save/Restore, paleta y mutación de una tesela. PASS margen ampliado: 7.128.000 píxeles en 99 posiciones de borde/cabecera/cola; dos lectores de la misma escena. PASS aislamiento: B no modifica puntero ni cola/cierre del controlador.
- PASS integración M2P1 A/B simultánea: B 783 escenas, 6.379 actores y 90 sombras acumulados, 3.816.000 píxeles verificados, 0 rechazos, 0 eventos de B. Publicador nativo: 792 verificaciones/0 fallos; controlador A conectado. Captura B inspeccionada, lienzo completo sin estirar.
- B: intervalos p50 ~16,66 ms; p95 H/V/D 17,34/18,53/17,24 ms; 1 hueco >33 ms y 0 >50 ms en 432 muestras móviles; trabajo p95 hasta 1,98 ms, pico working set 65,40 MiB. No acredita scanout ni regularidad final.
- Equivalencia por construcción: mismo proceso de simulación y canales A/B; ningún fichero Source ni configuración lógica cambiado. H3/0/1/N y CI válidos del cierre anterior se conservan; no se han vuelto a ejecutar ni se declara nueva CI PASS.
- PENDIENTE valoración humana del encuadre y ventaja táctica, TAB/cierre independiente en uso y selección de política lateral. La inyección de TAB se detuvo al detectar entrada física; no competir con Miguel. No se acredita H5.10 completo ni juego panorámico integrado.
- Capturas/logs locales ignorados en `build/viewport*`; no publicar datos privados. Candidatos anteriores, SCR60 y ZIP ajeno intactos. Próximo paso exclusivamente tras valoración de Miguel.

## Hitos aceptados y recuperación
| Paso | Estado y referencia |
|---|---|
| SCROLL.NUEVO.1 | ACEPTADO `023d2c93`: GPU persistente, cámara autónoma H/V/D. |
| SCROLL.NUEVO.2 | ACEPTADO `13c4fcf7`: cámara original fluida M2P1. |
| SCROLL.NUEVO.3 | ACEPTADO `ab3ff145`: terreno mutable, actores y sombras. |
| SCROLL.NUEVO.4 | ACEPTADO `62a89f18`: HUD/controles/audio; corrección de terreno aceptada `09d83368`. |
| SCROLL.NUEVO.5 | ACEPTADO y CERRADO, técnico `535e451e85e577ec6998d35e9950fbf80bdd5e2f`; aceptación documentada `4acaef60`. |
| VIEWPORT.16_9.1 | AUTORIZADO, prototipo B de observación; PENDIENTE valoración antes de integrar información adicional. |

- Source/motor del juego aceptado `09d83368`, motor `c6bbbcda…70b2`, visor A `98e65dd2…57cf`. H4 mínimo aceptado `b072bab1`, exe `d3947663…e033`, conservar. Ejecutables/lanzadores anteriores retenidos para A/B.
- PASS previo [Windows](https://github.com/Cacheirez/openfodder/actions/runs/51011441124): 64/64 CTest, 29 demos; [Linux](https://github.com/Cacheirez/openfodder/actions/runs/51011441038): 63/63 CTest Release y ASan, 29 demos; H3 11 fases/11.361 estados idénticos en ambos. [Arte offline](https://github.com/Cacheirez/openfodder/actions/runs/51011441135) y 121 tests PASS; ASan/UBSan/LSan/TSan pertinentes completos sin hallazgos. No cubre todo IPC Win32/GPU/campaña CD32.
- PASS previo CD32 M1P1 frente a fase 3: 1.899 estados idénticos off/0/1/N; final Phase Failed/entrada agotada, no victoria. Pérdida real de A restaura el clásico M2P1. Renovaciones autorizadas de huellas/líneas no alteran H3, censos ni aserciones; detalle en `535e451e`.
- **SCR60 congelado, NO aceptado**: shader `ab8a7875`, CPU `161ccc0e`; rutas, referencias, datos y lanzadores preservados. [Evidencia histórica](https://github.com/Cacheirez/openfodder/blob/ab8a7875e73531ea60946e23ab587007e2dc2058/docs/modernization/PLAN_TRABAJO.md). No retirar ni reutilizar su arquitectura. Fuera del alcance actual: arte/campaña nuevos, producción HD, H4 global y juego panorámico integrado sin revisión.
