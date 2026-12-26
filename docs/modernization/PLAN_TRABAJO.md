# Plan operativo — OpenFodder 3.1
**ARTE.SDL3.M2P1.1 aceptado visualmente; validación técnica en curso.** Rama `modernization/windows-foundation` · PR #1 borrador, sin fusionar. [Reglas](../../AGENTS.md) · [Alcance](ALCANCE_H0_H10.md).

## Tarea única autorizada para Codex · ARTE.SDL3.M2P1
**Miguel acepta el piloto de protagonistas en M2P1: sombras y A/B correctos. Validación técnica autorizada, sin ampliar alcance ni abrir ventanas de juego.** División del pelotón comunicada: contrastar su secuencia; prueba oculta estándar de HUD logra 2+1 sin modificar código. SESION.CD32.1 pendiente; [encargo conservado](https://github.com/Cacheirez/openfodder/blob/a0e14c79c9ccd0265eba7e863d85d926d7fdd250/docs/modernization/PLAN_TRABAJO.md).
- Alcance: protagonistas CD32 M2P1 con el conjunto aceptado cuerpo+sombra; sombra nativa independiente sin duplicar, elegibilidad/ancla/orden/recortes originales. Enemigos y terreno clásicos; recursos HD enemigos conservados. Reglas, RNG, reloj, colisiones, selección/visibilidad, `mWasDrawn`, marcha 8×3, dirección/frame y audio intactos; clásico/fallback íntegros.
- Primer resultado: A/B SDL3 separado, TAB alterna en la misma sesión, sin enviar TAB al motor. Texturas persistentes; capas nativas intercaladas, cero/OR/Save/Restore y fundidos conservados. Árbol Source `b094578ea7106c9d66a60b2d79648b36ff6b0eb4`; motor `e140ad82…105e81a9`, visor `61cb0d05…72ac8c0b` (SHA-256).
- **Preferencia explícita de Miguel: no abrir/reabrir ventanas de juego automáticamente.** Entregar un único acceso `PROBAR_PROTAGONISTAS_16_9_CD32.cmd`; foco técnico con ventanas ocultas/dummy. Lanzador habitual, candidatos anteriores, SCR60 y ZIP ajeno intactos.
- PASS Windows/VS2022 Release x64/SDL3 3.4.0: build focal y disponibilidad del lanzador. GPU oculta: 24 vínculos de marcha con sombra, ancla/crop/orden, transparencia, oclusión de sombra por escrituras posteriores, deduplicación del propietario nativo y fundido/recuperación. 312 controles exactos GPU; 16.421 de escena/capas. 158 cuerpos + 7 sombras existentes cargados una vez (20.506.752 bytes de activos GPU).
- PASS procedencia: solo las dos huellas autorizadas de Sprite_Core.cpp y el literal exacto de la única llamada renovados; censos/aserciones/H3 sin cambios. Catálogos de protagonistas/vehículos y tres pruebas del normalizador PASS; referencias/arte originales intactos.
- PASS equivalencia focal del paquete corregido: CD32 M1P1, 1.899 estados idénticos al baseline off en 0/1/N; final por entrada agotada, no victoria. No acredita HD activo en M2P1 ni toda campaña. El arnés de M2 no arrancó juego ni produjo estados: NO PASS, sin alterar juego/inputs para forzarlo.
- PASS `require_cd32_ground_shadows` sobre el manifiesto efectivo completo: vínculos obligatorios vigentes de ambos bandos. La entrega activa sigue limitada a protagonistas; enemigos clásicos previstos, sin activar su catálogo HD.
- Siguiente: CI de PR Windows/Linux/H3/sanitizadores pertinentes para este Source; validación estable PENDIENTE, sin repetir matrices ajenas. Incidencia de grupos pendiente de contrastar con Miguel; no declarar cierre global ni extender arte/campaña. Pruebas y logs locales ignorados `build/art-viewport*`.


## Referencia aceptada · VIEWPORT.16_9.3
Miguel aceptó M2P1 y SCROLL.NUEVO. [Cierre anterior, candidatos y evidencias completas](https://github.com/Cacheirez/openfodder/blob/4e2cd99fa2416a171aefe3698241a1f604b1dfcc/docs/modernization/PLAN_TRABAJO.md). Las pruebas siguientes corresponden al viewport aceptado, no a ARTE.SDL3.M2P1 ni a SESION.CD32.1.
- Composición: 400×225 = HUD 48 + escenario 352, sin reserva ni deformación. Cámara visual limitada al mapa, UI nativa sobre el mundo; HUD y área clásica marcada interactivos, laterales solo observación. Cámaras/selección lógicas independientes.
- Captura opcional 576×492, margen vertical adicional 64. Salto de cámara adelantado a escena: usar la cámara de la escena retenida también para la entrada; cobertura íntegra, sin extrapolar. Mapas insuficientes mantienen el canal clásico, no se inventa terreno.
- `PROBAR_JUEGO_16_9_COMPLETO_CD32.cmd` usa motor/visor consolidados, verificada identidad con los binarios locales probados. Original .3 recuperable en `build/viewport-fit/accepted-76315c87`; candidatos A/B/.2 y Source .3 conservados, además de SCR60 congelado y ZIP ajeno intacto.
- Autorización de procedencia aplicada SOLO a dos huellas Sprite_Core.cpp (vehículos y catálogo) y dos líneas del catálogo 2405→2409/944→948. Verificado: ninguna otra diferencia de contenido, H3, censos o aserciones.

## Arquitectura y garantías
- Un bucle SDL por visor, renderer en su hilo principal, VSync confirmado sin segundo limitador; alternativa de pacing único. GPU persistente y cámara visual interpolada sin extrapolación; cortar saltos, pausas y falta de muestras. Las mediciones SDL no son scanout.
- Terreno GPU mutable y operaciones indexadas en orden; paleta/cero/OR/Save/Restore, sombras/anclas/recortes conservados. HUD y cursor nativos. Sin compositor SCR60 ni captura clásica final con HD superpuesto.
- Modo clásico independiente y fallback íntegro. H3 `5e6a4f3834a0a491468ea659f45f8e5f4fb785a8`, referencias/censos/aserciones intocables. Marcha nativa 8 direcciones × 3 claves; sprites actuales.
- Objetivo 8 GB RAM/2 GB VRAM; medir, limitar y recuperar ante fallo. Prototipo temprano: build focal, comparación real y prueba de integración; CI/equivalencia adicionales solo al estabilizar cambios que lo requieran. No repetir matrices por documentación o lanzador.

## Evidencia del piloto M2P1
- Candidato Source `5d839a4d0952c7c959bc2dda6488fe98541e87d2`; Windows/VS2022 Release x64, SDL 3.4.0/Direct3D11/60 Hz local. Motor publicado `f2e8d41f…f995`, visor `2b87a542…cf4d`. PASS disponibilidad del lanzador, hashes y controles finales; no se repiten matrices por este cierre documental.
- PASS [Windows](https://github.com/Cacheirez/openfodder/actions/runs/51409022255) en `1dfd1a72`: 64/64 CTest, 29 demos, H3 11 fases/11.361 estados idénticos a referencia `5e6a4f38`; publicación/pausa, C01, HD 8×/12×, seis claves y paquete completo. Primer [Windows](https://github.com/Cacheirez/openfodder/actions/runs/51375016876) CANCELLED al agotar 60 min durante seis claves, NO PASS; presupuesto 90 sin quitar puertas, único nuevo intento Windows.
- PASS [Linux](https://github.com/Cacheirez/openfodder/actions/runs/51375016938) en `5d839a4d`: 63/63 CTest Release y 63/63 ASan, 29 demos, H3 11 fases/11.361 estados idénticos. ASan/UBSan, LSan, TSan y publicación/pausa instrumentadas completados con gates estrictos/sin hallazgos. No se repitió al cambiar solo presupuesto Windows/PLAN.
- Cubiertos desplazamiento rápido y desfase cámara/escena. Se sigue rechazando la captura corrupta.
- Último recorrido M2P1: 1.013 presentaciones cubiertas/0 fallos, 1 resincronización, 5.248.800 píxeles GPU y 845 verificaciones del motor/0 fallos. Ventana/maximizada, p50 ~16,67 ms/p95 hasta 16,88 ms, trabajo p95 hasta 2,17 ms, pico 67,40 MiB; no acredita scanout. Aceptación humana .3 incluida pausa/mapa recibida.
- M1P1 CD32, 1.899 estados idénticos off/0/1/N. Entrada agotada, sin victoria. Linux no cubre íntegramente IPC Win32/GPU.

## Recuperación
- Referencias de recuperación de SCROLL.NUEVO y VIEWPORT en el cierre anterior.
- Source/motor del juego aceptado `09d83368`, motor `c6bbbcda…70b2`, visor A `98e65dd2…57cf`. H4 mínimo aceptado `b072bab1`, exe `d3947663…e033`, conservar. Ejecutables/lanzadores anteriores retenidos para A/B.
- **SCR60 congelado, NO aceptado**: shader `ab8a7875`, CPU `161ccc0e`; rutas, referencias, datos y lanzadores preservados. [Evidencia histórica](https://github.com/Cacheirez/openfodder/blob/ab8a7875e73531ea60946e23ab587007e2dc2058/docs/modernization/PLAN_TRABAJO.md). No retirar ni reutilizar su arquitectura. Fuera del alcance actual: arte/campaña nuevos, producción HD, H4 global y interacción panorámica ampliada sin revisión.
