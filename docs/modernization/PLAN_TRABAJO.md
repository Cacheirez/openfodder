# Plan operativo — OpenFodder 3.1
**ENEMIGOS.SDL3.M2P1: imagen/A-B y tres grupos aceptados jugando; CI técnica EN CURSO.** Rama `modernization/windows-foundation` · PR #1 borrador, sin fusionar. [Reglas](../../AGENTS.md) · [Alcance](ALCANCE_H0_H10.md).

**Aceptación transversal.** [Manual CD32](ACEPTACION_MANUAL_ORIGINAL.md) obligatorio, prevalece sobre disquetes; verificar controles Windows e ID aplicables sin ampliar tarea. SESION.CD32.1 incluirá CA02/SE05–06; no anticipar H9.

## Tarea autorizada · enemigos tipo 5 en M2P1
Miguel confirma `e40ac745`: tres grupos sin fallos, imagen/A-B aceptados. Gates técnicos autorizados, sin ventanas ni ampliación. Incidencia anterior sin causa identificada, no declarada corregida. SESION.CD32.1 pendiente.
- Alcance: infantería enemiga normal tipo 5, arte azul/natación vigente y sombras verificadas; protagonistas aceptados intactos. Otros tipos/terreno clásicos. TAB A clásico completo / B protagonistas + tipo 5 HD, sin entrada al motor; fallback clásico íntegro. Sin arte nuevo/descartado ni ampliación de campaña.
- Paquete separado `build/enemy5-viewport/candidate/12x/candidate-manifest.json`, SHA-256 `6816c4913af023bd5aea8dd3e81ec022df94d48c38e5f0b630ea0f4be197d933`. `qualify_cd32_enemy5_pilot.py`: 24 firmas + dos asociaciones, resto idéntico. Original `645145b7…79bf9d` y 471 archivos idénticos; bancos, referencias/H3, recuentos/aserciones y protagonistas sin modificar.
- Cobertura resuelta: `10–16/0`, `74/2`, `75–79/0–2`, `DC/0`; 24 rasters exactos al mismo estado PC, desde bancos CD32 0/1 aprobados. DC: guardia PC+sombra y variante vacía; 4B/0 repite 4B/1+sombra, sin equivalencia nativa. [Bloqueo previo](https://github.com/Cacheirez/openfodder/blob/0d72e38e/docs/modernization/PLAN_TRABAJO.md).
- PASS arte vigente: 208 cuerpos únicos activos contrastados con registros azul/natación; `require_cd32_ground_shadows` sobre manifiesto completo. Resolver existente, identidades tipo/hoja/frame, orden nativo y texturas persistentes; sin compositor adicional. Propietario/generación y excepciones de altura conservados.
- Diagnóstico: causa de invalidez en motor y estado escena/UI en visor; rechazos intactos. Acceso `PROBAR_ENEMIGOS_16_9_CD32.cmd` apunta a `build/enemy5-viewport/diagnostic-quiet`, sin abrirlo. SHA-256 motor `f3315143…6d870c1`, visor `19593595…ae3287f`; base `14fa28b1` en Git y motor previo `46e0b78b…8f609a58` conservado.
- PASS resolvedor C++ real: 211 entradas tipo 5, 209 cuerpos y 2 sin escritura; asociaciones, altura, opt-in y rechazos de banco alterado/persona inválida/otro tipo. Catálogo original incompleto rechazado; `complete_art` global no se falsea.
- PASS diagnóstico Windows/VS2022 Release x64/SDL3 3.4.0: build/preflight; `test_native_scene_failure` rechaza límites inválidos y verifica captura/oráculo posterior. Regresión escena 16.421 controles PASS, sin rebajar gates. GPU/arte de `14fa28b1` sin invalidación; no repetir matrices.
- Incidencia histórica `14fa28b1`, sesión `sesion-20261227-154155`: escena inválida y fallback, 0 fallos de cualificación. Causa sin determinar, conservada para seguimiento; sin atribuir a firmas ni declarar corrección.
- PASS manual · `e40ac745`/Windows ratón alternativo/M2P1, `sesion-20261228-000032`: Miguel confirma tres grupos sin fallos. Motor/visor exit=0, 27.599 sustituciones/0 fallos, 5.625 escenas publicadas; 0 rechazos GPU/cobertura y 0 desconexiones. Sin oráculo activado en esta partida. GR01 parcial PASS a pie; no acredita vehículos, reparto de armas, reunión ni todos los perfiles/variantes.
- CI única del código `e40ac745` EN CURSO: [Windows](https://github.com/Cacheirez/openfodder/actions/runs/52192214125) y [Linux](https://github.com/Cacheirez/openfodder/actions/runs/52192214249), ejecución manual sin duplicar push/PR. H3/censos/aserciones intactos; PASS solo al completar. Arte offline previo reutilizado: rutas cubiertas sin cambios.
- Siguiente: recoger CI y resolver solo gates invalidados/fallidos, después cierre acotado. IN02–03/UI01–03/AR03/EN01/TE02 conservan cobertura parcial, sin campaña/recorrido lógico M2 completos. Incidencia previa abierta como causa no identificada; no investigar a ciegas ni abrir ventanas.

## Piloto cerrado · protagonistas ARTE.SDL3.M2P1.1
Miguel acepta sombras, A/B y corrección de grupos `3691d6c7`: mantiene sprites modernos con sombras. Cierre `db968749`, limitado a protagonistas M2P1; enemigos clásicos. [Evidencias, CI y límites conservados](https://github.com/Cacheirez/openfodder/blob/db968749b7de2b299e6a8cd5c1833b63f4d63b27/docs/modernization/PLAN_TRABAJO.md).
- Source `b094578e`; motor `e140ad82…105e81a9`, visor `61cb0d05…72ac8c0b` (SHA-256). Único acceso `PROBAR_PROTAGONISTAS_16_9_CD32.cmd`, sin aperturas automáticas. Lanzador habitual y recuperación intactos.
- Evidencia anterior enlazada; no valida el candidato enemigo ni toda campaña.

## Referencia aceptada · VIEWPORT.16_9.3
M2P1 y SCROLL.NUEVO aceptados. [Cierre y evidencias](https://github.com/Cacheirez/openfodder/blob/4e2cd99fa2416a171aefe3698241a1f604b1dfcc/docs/modernization/PLAN_TRABAJO.md). Evidencia exclusiva del viewport aceptado.
- Composición 400×225: HUD 48 + escenario 352, sin deformación; laterales solo observación. Cámara/selección lógicas independientes.
- Captura 576×492/margen vertical 64; cámara retenida también para entrada. Cobertura íntegra sin extrapolar; mapas insuficientes conservan clásico.
- `PROBAR_JUEGO_16_9_COMPLETO_CD32.cmd` usa motor/visor consolidados, verificada identidad con los binarios locales probados. Original .3 en `build/viewport-fit/accepted-76315c87`; A/B/.2 y Source .3 conservados.
- Procedencia anterior: dos huellas Sprite_Core.cpp y dos líneas autorizadas; H3/censos/aserciones intactos, detalle en cierre enlazado.

## Arquitectura y garantías
- Un bucle SDL, renderer en hilo principal, VSync sin segundo limitador; pacing alternativo único. GPU persistente, cámara interpolada sin extrapolar; cortar saltos/pausas/falta de muestras. SDL no es scanout.
- Terreno GPU mutable y operaciones indexadas en orden; paleta/cero/OR/Save/Restore, sombras/anclas/recortes conservados. HUD y cursor nativos. Sin compositor SCR60 ni captura clásica final con HD superpuesto.
- Modo clásico independiente y fallback íntegro. H3 `5e6a4f3834a0a491468ea659f45f8e5f4fb785a8`, referencias/censos/aserciones intocables. Marcha nativa 8 direcciones × 3 claves; sprites actuales.
- Objetivo 8 GB RAM/2 GB VRAM; medir, limitar y recuperar ante fallo. Candidato temprano: build focal, A/B e integración; CI/equivalencia al estabilizar. No repetir matrices por documentación/lanzador.

## Evidencia del viewport aceptado (no del piloto de arte)
- Source `5d839a4d`/presupuesto Windows `1dfd1a72`: [Windows](https://github.com/Cacheirez/openfodder/actions/runs/51409022255) 64/64 CTest y [Linux](https://github.com/Cacheirez/openfodder/actions/runs/51375016938) 63/63 Release+ASan; H3 11 fases/11.361 estados, 29 demos y sanitizadores pertinentes PASS. [Detalle, límites y arte offline](https://github.com/Cacheirez/openfodder/blob/4e2cd99fa2416a171aefe3698241a1f604b1dfcc/docs/modernization/PLAN_TRABAJO.md).
- M2P1 aceptado: 1.013 presentaciones cubiertas/0 fallos, p95 hasta 16,88 ms, pico 67,40 MiB; no scanout. M1P1: 1.899 estados idénticos off/0/1/N, sin victoria. Linux no cubre íntegramente IPC Win32/GPU.

## Recuperación
- Referencias de recuperación de SCROLL.NUEVO y VIEWPORT en el cierre anterior.
- Source/motor del juego aceptado `09d83368`, motor `c6bbbcda…70b2`, visor A `98e65dd2…57cf`. H4 mínimo aceptado `b072bab1`, exe `d3947663…e033`, conservar. Ejecutables/lanzadores anteriores retenidos para A/B.
- **SCR60 congelado, NO aceptado**: shader `ab8a7875`, CPU `161ccc0e`; rutas, referencias, datos y lanzadores preservados. [Evidencia histórica](https://github.com/Cacheirez/openfodder/blob/ab8a7875e73531ea60946e23ab587007e2dc2058/docs/modernization/PLAN_TRABAJO.md). No retirar ni reutilizar su arquitectura. Fuera del alcance actual: arte/campaña nuevos, producción HD, H4 global y interacción panorámica ampliada sin revisión.
