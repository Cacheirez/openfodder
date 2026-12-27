# Plan operativo — OpenFodder 3.1
**ENEMIGOS.SDL3.M2P1: imagen/A-B aceptados; continuidad al dividir FAIL, cierre técnico bloqueado.** Rama `modernization/windows-foundation` · PR #1 borrador, sin fusionar. [Reglas](../../AGENTS.md) · [Alcance](ALCANCE_H0_H10.md).

**Aceptación transversal.** [Manual CD32](ACEPTACION_MANUAL_ORIGINAL.md) obligatorio, prevalece sobre disquetes; verificar controles Windows e ID aplicables sin ampliar tarea. SESION.CD32.1 incluirá CA02/SE05–06; no anticipar H9.

## Tarea autorizada · enemigos tipo 5 en M2P1
Miguel acepta imagen/A-B de `14fa28b1`; informa error al dividir y retorno clásico. Autoriza validación técnica sin ampliación ni ventanas. Prioridad: reproducir/corregir antes de estabilizar. SESION.CD32.1 pendiente.
- Alcance: infantería enemiga normal tipo 5, arte azul/natación vigente y sombras verificadas; protagonistas aceptados intactos. Otros tipos/terreno clásicos. TAB A clásico completo / B protagonistas + tipo 5 HD, sin entrada al motor; fallback clásico íntegro. Sin arte nuevo/descartado ni ampliación de campaña.
- Paquete separado `build/enemy5-viewport/candidate/12x/candidate-manifest.json`, SHA-256 `6816c4913af023bd5aea8dd3e81ec022df94d48c38e5f0b630ea0f4be197d933`. `qualify_cd32_enemy5_pilot.py`: 24 firmas + dos asociaciones, resto idéntico. Original `645145b7…79bf9d` y 471 archivos idénticos; bancos, referencias/H3, recuentos/aserciones y protagonistas sin modificar.
- Cobertura resuelta: `10–16/0`, `74/2`, `75–79/0–2`, `DC/0`; 24 rasters exactos al mismo estado PC, desde bancos CD32 0/1 aprobados. DC reutiliza guardia PC+sombra, conserva variante vacía. 4B/0 repite 4B/1+sombra, sin equivalencia nativa. [Bloqueo previo](https://github.com/Cacheirez/openfodder/blob/0d72e38e/docs/modernization/PLAN_TRABAJO.md).
- PASS arte vigente: 208 cuerpos únicos activos contrastados con registros azul/natación; `require_cd32_ground_shadows` sobre manifiesto completo. Resolver existente, identidades tipo/hoja/frame, orden nativo y texturas persistentes; sin compositor adicional. Propietario/generación y excepciones de altura conservados.
- PASS Windows/VS2022 Release x64/SDL3 3.4.0: build incremental, disponibilidad de acceso separado `PROBAR_ENEMIGOS_16_9_CD32.cmd`; motor/visor en `build/enemy5-viewport`. Protagonistas aceptados, candidatos, SCR60 y ZIP ajeno intactos. SHA-256 motor `46e0b78b…8f609a58`, visor `fa6f0a20…606e24`.
- PASS resolvedor C++ real: 211 entradas tipo 5, 209 cuerpos y 2 sin escritura; asociaciones, altura, opt-in y rechazos de banco alterado/persona inválida/otro tipo. Catálogo original incompleto rechazado; `complete_art` global no se falsea.
- PASS focal GPU de `14fa28b1`: 312 controles de oclusión/sombra, 24 vínculos de marcha y A/B; regresión protagonistas/escena nativa PASS. Evidencia completa en ese commit; no repetir sin invalidación.
- FAIL observado por Miguel, sesión `sesion-20261227-154155`: visor «escena panorámica no válida»; motor 0 fallos de cualificación, fallback activado. Causa sin determinar; no es evidencia de firma ausente. PASS previos de `14fa28b1` no cubren esta incidencia.
- Reproducción oculta con motor diagnóstico (solo log de invalidez): división tras 18 s, 1.352 escenas/0 fallos; tres grupos 1+1+1, movimiento y selección Snake/Eagle/Panther, 1.205 escenas/0 fallos. NO reproducido, no refuta el FAIL de usuario. Diagnóstico/binarios locales separados, candidato y acceso activos sin sustituir.
- Manual · `14fa28b1`/Windows ratón alternativo/M2P1: GR01 FAIL de usuario, subcasos ocultos PASS parciales. IN02–03/UI01–03/AR03/EN01/TE02 PENDIENTES, sin granada observada ni todos los perfiles/variantes. Imagen/A-B aceptados, no cierre funcional completo. CI/H3/sanitizadores nuevos PENDIENTES hasta aislar defecto; gates conservados, CI anterior no valida estos cambios.
- Siguiente: obtener secuencia exacta de clics solicitada a Miguel (segundo/tercer grupo o selección; quieto/movimiento/combate). Dos casos sin reproducción: esperar evidencia; después corregir y retomar gates de M2P1, sin ventanas ni ampliación.

## Piloto cerrado · protagonistas ARTE.SDL3.M2P1.1
Miguel acepta sombras, A/B y corrección de grupos `3691d6c7`: mantiene sprites modernos con sombras. Cierre `db968749`, limitado a protagonistas M2P1; enemigos clásicos. [Evidencias, CI y límites conservados](https://github.com/Cacheirez/openfodder/blob/db968749b7de2b299e6a8cd5c1833b63f4d63b27/docs/modernization/PLAN_TRABAJO.md).
- Source `b094578ea7106c9d66a60b2d79648b36ff6b0eb4`; motor `e140ad82…105e81a9`, visor `61cb0d05…72ac8c0b` (SHA-256). Único acceso `PROBAR_PROTAGONISTAS_16_9_CD32.cmd`, sin aperturas automáticas. Lanzador habitual y recuperación intactos.
- PASS acotado del piloto anterior: firmas, GPU, H3 y CI con límites en el cierre enlazado; no acredita el candidato enemigo ni toda campaña.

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
