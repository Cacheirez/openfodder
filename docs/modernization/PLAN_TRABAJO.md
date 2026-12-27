# Plan operativo — OpenFodder 3.1
**ENEMIGOS.SDL3.M2P1: puerta de cobertura FAIL; integración detenida.** Rama `modernization/windows-foundation` · PR #1 borrador, sin fusionar. [Reglas](../../AGENTS.md) · [Alcance](ALCANCE_H0_H10.md).

**Aceptación transversal · 27-12-2026.** [Matriz del manual CD32](ACEPTACION_MANUAL_ORIGINAL.md) obligatoria para producto. Prioridad CD32 sobre disquetes. Verificar equivalencia funcional de los controles Windows. Pendiente de ejecución. En M2P1 revisar los casos aplicables de interfaz, marcha, combate y enemigos junto con las sombras. En SESION.CD32.1 incluir CA02 y SE05–06, distinguiendo rendición de derrota. Registrar las variantes probadas sin anticipar el cierre global de H9. Se mantienen los límites y el bloqueo de la tarea actual.

## Tarea autorizada · enemigos tipo 5 en M2P1
Miguel autoriza comprobar cobertura y, solo si pasa, preparar candidato A/B con pruebas ocultas. Detenerse ante carencias, sin ampliar alcance ni abrir ventanas de juego. Primer resultado/punto de revisión: cobertura coherente del tipo 5; no sustituir solo marcha y alternar arbitrariamente el mismo actor. SESION.CD32.1 pendiente, sin iniciar.
- Alcance: infantería enemiga normal tipo 5, arte vigente azul y sombras verificadas; protagonistas aceptados intactos. Otros tipos/terreno clásicos. A/B clásico completo frente al conjunto modernizado; fallback clásico íntegro. Sin arte nuevo, material descartado, firmas añadidas ni campaña adicional.
- Revisión estática sobre `db968749`, Windows/Python, paquete aceptado `build/art-viewport/candidate-31/12x/candidate-manifest.json` SHA-256 `645145b72b5d715535c8abaab7742981db9c5be51cbe84f851d34e37ff79bf9d`; registros vigentes de arte/sombras y contratos nativos de fuentes actuales. Bancos CD32 0/1 fijados por `audit_cd32_census.BANKS`, tamaño/SHA verificados; consulta sin modificar.
- PASS parcial: `require_cd32_ground_shadows` sobre el manifiesto efectivo. Tipo 5 CD32: 211 entradas, 207 identidades corporales, 79 con vínculo de suelo; las excepciones no requieren todas sombra añadida. Este gate no acredita cobertura de firmas/cuerpos.
- FAIL cobertura conservadora: 24 firmas calculadas desde contratos/bancos aprobados ausentes del catálogo: `10–16/0`, `74/2`, `75–79/0–2`, `DC/0`. No se añaden ni se modifican referencias, recuentos o aserciones. No acredita que todos esos estados se hayan observado en M2P1.
- FAIL asociación corporal: `4B/0` (granada) y `DC/0` (guardia) sin activo CD32 pese al raster visible en el banco consultado. `DC/0` solo admite firma vacía en el catálogo; el registro azul vigente contiene cuerpo PC, no una asociación CD32 cualificada. No se inventa equivalencia ni se recupera arte descartado.
- Decisión: puerta NO PASS, sin implementación, candidato enemigo, cambios de manifiesto ni pruebas de juego/GPU. No repetir CI válida del piloto anterior por esta revisión documental. Source, arte, originales, H3, censos/aserciones, candidatos, SCR60 y ZIP ajeno intactos.
- Siguiente: revisión específica de estas carencias antes de autorizar su resolución; ninguna ampliación automática ni ventanas. No hay candidato enemigo para aceptación jugando.

## Piloto cerrado · protagonistas ARTE.SDL3.M2P1.1
Miguel acepta sombras, A/B y corrección de grupos `3691d6c7`: mantiene sprites modernos con sombras. Cierre `db968749`, limitado a protagonistas M2P1; enemigos clásicos. [Evidencias, CI y límites conservados](https://github.com/Cacheirez/openfodder/blob/db968749b7de2b299e6a8cd5c1833b63f4d63b27/docs/modernization/PLAN_TRABAJO.md).
- Source `b094578ea7106c9d66a60b2d79648b36ff6b0eb4`; motor `e140ad82…105e81a9`, visor `61cb0d05…72ac8c0b` (SHA-256). Único acceso `PROBAR_PROTAGONISTAS_16_9_CD32.cmd`, sin aperturas automáticas. Lanzador habitual y recuperación intactos.
- PASS acotado: 31 firmas cualificadas, 471 archivos de arte idénticos al original; grupos 2+1, 408 sustituciones/0 fallos, 140/140 escenas verificadas; GPU 312 controles. CI `cae1d094`: Windows 64/64, Linux 63/63 Release+ASan, H3 11 fases/11.361 estados, 29 demos y sanitizadores PASS. No acredita recorrido lógico completo M2 ni campaña; granada cubierta por resolvedor, lanzamiento no observado.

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

## Evidencia del viewport aceptado (no del piloto de arte)
- Source `5d839a4d`/presupuesto Windows `1dfd1a72`: [Windows](https://github.com/Cacheirez/openfodder/actions/runs/51409022255) 64/64 CTest y [Linux](https://github.com/Cacheirez/openfodder/actions/runs/51375016938) 63/63 Release+ASan; H3 11 fases/11.361 estados, 29 demos y sanitizadores pertinentes PASS. [Detalle, límites y arte offline](https://github.com/Cacheirez/openfodder/blob/4e2cd99fa2416a171aefe3698241a1f604b1dfcc/docs/modernization/PLAN_TRABAJO.md).
- M2P1 aceptado: 1.013 presentaciones cubiertas/0 fallos, p95 hasta 16,88 ms, pico 67,40 MiB; no scanout. M1P1 acotado: 1.899 estados idénticos off/0/1/N, sin victoria. Linux no cubre íntegramente IPC Win32/GPU. No repetir estas matrices por documentación.

## Recuperación
- Referencias de recuperación de SCROLL.NUEVO y VIEWPORT en el cierre anterior.
- Source/motor del juego aceptado `09d83368`, motor `c6bbbcda…70b2`, visor A `98e65dd2…57cf`. H4 mínimo aceptado `b072bab1`, exe `d3947663…e033`, conservar. Ejecutables/lanzadores anteriores retenidos para A/B.
- **SCR60 congelado, NO aceptado**: shader `ab8a7875`, CPU `161ccc0e`; rutas, referencias, datos y lanzadores preservados. [Evidencia histórica](https://github.com/Cacheirez/openfodder/blob/ab8a7875e73531ea60946e23ab587007e2dc2058/docs/modernization/PLAN_TRABAJO.md). No retirar ni reutilizar su arquitectura. Fuera del alcance actual: arte/campaña nuevos, producción HD, H4 global y interacción panorámica ampliada sin revisión.
