# Plan operativo — OpenFodder 3.1
**ENEMIGOS.SDL3.M2P1 cerrado/PASS; SESION.CD32.1 pendiente de recorrido real.** Rama `modernization/windows-foundation` · PR #1 borrador, sin fusionar. [Reglas](../../AGENTS.md) · [Alcance](ALCANCE_H0_H10.md).

**Aceptación transversal.** [Manual CD32](ACEPTACION_MANUAL_ORIGINAL.md) obligatorio, prevalece sobre disquetes; verificar controles Windows e ID aplicables sin ampliar tarea. SESION.CD32.1 incluirá CA02/SE05–06; no anticipar H9.

## Preparación artística previa al siguiente hito · 28-12-2026
[Plan artístico CD32 e índice de las 72 fases](PLAN_ARTISTICO_CD32.md) preparado sobre el 16:9 cerrado. Prioridad propuesta para revisión de producto antes de producir en serie: suelo variado de M2P1 con los soldados aceptados y después vegetación y objetos por familia. Quedan por localizar las teselas, estados dinámicos y variantes efectivas en datos privados. Sin generación ni integración de arte autorizada por este inventario.

## SESION.CD32.1 · en espera del recorrido de Miguel
Miguel autoriza avanzar pendientes hasta requerir validación de producto. Retomar [encargo existente](https://github.com/Cacheirez/openfodder/blob/a0e14c79/docs/modernization/PLAN_TRABAJO.md), sin más arte ni campaña global. Candidato separado; pilotos aceptados recuperables.
- Pareja comprobada en campaña/datos CD32: M2P1→M2P2, mapas `mapm2`/`mapm3`, junbase compartido, 46×36 y 46×34 teselas (lector original, cabecera 0x54). Primer resultado: completar fase por flujo normal y recuperar control siguiente sin relanzar; derrota/rendición y reintento separados (CA02/SE05–06).
- Presupuesto: dos iteraciones cambio/comprobación hasta primera demostración, incluidos auxiliares; no fabricar victoria, modificar partidas/datos, simulación o referencias. Revisar salida por cambio de escena, entradas obsoletas, recursos por mapa y procesos. Pruebas ocultas primero; recorrido real requiere Miguel, sin abrir ventanas automáticamente.
- Candidato separado `PROBAR_SESION_CD32.cmd`, sin ejecutarlo: `--session` conserva los pilotos por defecto, no sale al cambiar M2P1→M2P2; UI intermedia nativa centrada sin mundo obsoleto. Invalida entradas al cortar escena, exige mundo/cámara coherentes y renueva recursos existentes. Se detiene fuera de la pareja activa; briefings originales habilitados. Motor aceptado reutilizado; visor `529c9ff1…8011943` (SHA-256).
- Procesos: espera terminación de visor/motor y pide cierre normal del visor si sale el motor. Contador de todos los intervalos entre presentaciones, también UI/transición, independiente del reinicio de métricas de juego activo. Cierre/recuperación reales PENDIENTES.
- PASS focal Windows/SDL3: build/preflight, 16.421 controles de escena y GPU nativa/99 bordes. Fixture sintética oculta: 1 cambio de escena, 362 presentaciones (286 mundo/76 UI), intervalo máximo 18,602 ms, 0 rechazos/cobertura; mapa/paleta sustituidos. Control sin sesión falla en transición. Captura activa inválida + UI sigue rechazada (exit=1); salida fuera de pareja exit=0. Inputs locales `build/session-cd32/fixture`; NO es victoria ni tránsito real de campaña.
- Dos iteraciones consumidas. Siguiente requiere producto: Miguel completa M2P1 por flujo normal, recupera control en M2P2 y comprueba por separado pausa, rendición y derrota/reintento (CA02/SE05–06), foco/audio/HUD/órdenes y salida. No usar saltos artificiales ni dos arranques como prueba. Recorrido/aceptación PENDIENTES; no abrir ventanas automáticamente. CI nueva al estabilizar; sin cierre global H4/H5/H9.


## Piloto cerrado · enemigos tipo 5 en M2P1
Miguel acepta imagen/A-B y tres grupos de `e40ac745`; cierre técnico `e0e6ec1e`. [Evidencia completa y recuperación](https://github.com/Cacheirez/openfodder/blob/e0e6ec1e/docs/modernization/PLAN_TRABAJO.md). Solo protagonistas + infantería tipo 5; demás actores/terreno clásicos. Clásico/fallback íntegros.
- Manifiesto `build/enemy5-viewport/candidate/12x/candidate-manifest.json`, SHA-256 `6816c4913af023bd5aea8dd3e81ec022df94d48c38e5f0b630ea0f4be197d933`: 24 firmas + dos asociaciones autorizadas, 4B/0 repite 4B/1; DC conserva variante vacía. Original y 471 archivos idénticos; arte/sombras vigentes, referencias/H3/recuentos/aserciones intactos. Resolvedor 211 entradas/209 cuerpos/2 sin escritura PASS.
- CI única `e40ac745` PASS: [Windows](https://github.com/Cacheirez/openfodder/actions/runs/52192214125) 65/65 CTest y 122 Python; [Linux](https://github.com/Cacheirez/openfodder/actions/runs/52192214249) 63/63 Release y 63/63 ASan. H3 11 fases/11.361 estados, 29 demos, ASan/UBSan/LSan/TSan, publicación/pausa, C01, HD8/12 y seis claves PASS. Solo Discord omitido (no gate); arte offline previo reutilizado sin invalidación.
- PASS manual M2P1/Windows ratón alternativo, `sesion-20261228-000032`: tres grupos, motor/visor exit=0, 27.599 sustituciones/0 fallos, 5.625 escenas publicadas; 0 rechazos GPU/cobertura/desconexiones. Sin oráculo en esa partida. GR01 parcial a pie; IN02–03/UI01–03/AR03/EN01/TE02 parciales; no acredita toda campaña ni todas las variantes.
- **Incidencia conservada:** `14fa28b1`, `sesion-20261227-154155`, escena inválida y fallback al dividir; 0 fallos de cualificación. Causa sin determinar, no declarada corregida por ausencia posterior. Diagnóstico preparado y candidatos conservados; no investigar a ciegas ni abrir ventanas.

## Referencias cerradas · protagonistas y VIEWPORT.16_9.3
Protagonistas aceptados en `3691d6c7`/cierre `db968749`; [evidencias](https://github.com/Cacheirez/openfodder/blob/db968749/docs/modernization/PLAN_TRABAJO.md). Acceso `PROBAR_PROTAGONISTAS_16_9_CD32.cmd` y binarios recuperables, sin aperturas automáticas.
- VIEWPORT y SCROLL.NUEVO aceptados: [cierre, candidatos y límites](https://github.com/Cacheirez/openfodder/blob/4e2cd99fa2416a171aefe3698241a1f604b1dfcc/docs/modernization/PLAN_TRABAJO.md). 400×225 = HUD48 + mundo352; laterales solo observación. Captura576×492/margen64, cámara retenida también para entrada; mapas insuficientes conservan clásico. `PROBAR_JUEGO_16_9_COMPLETO_CD32.cmd`; original .3 en `build/viewport-fit/accepted-76315c87`, A/B/.2 conservados.

## Arquitectura y garantías
- Un bucle SDL, renderer en hilo principal, VSync sin segundo limitador; pacing alternativo único. GPU persistente, cámara interpolada sin extrapolar; cortar saltos/pausas/falta de muestras. SDL no es scanout.
- Terreno GPU mutable y operaciones indexadas en orden; paleta/cero/OR/Save/Restore, sombras/anclas/recortes conservados. HUD y cursor nativos. Sin compositor SCR60 ni captura clásica final con HD superpuesto.
- Modo clásico independiente y fallback íntegro. H3 `5e6a4f3834a0a491468ea659f45f8e5f4fb785a8`, referencias/censos/aserciones intocables. Marcha nativa 8 direcciones × 3 claves; sprites actuales.
- Objetivo 8 GB RAM/2 GB VRAM; medir, limitar y recuperar ante fallo. Candidato temprano: build focal, A/B e integración; CI/equivalencia al estabilizar. No repetir matrices por documentación/lanzador.

## Recuperación
- Referencias de recuperación de SCROLL.NUEVO y VIEWPORT en el cierre anterior.
- Source/motor del juego aceptado `09d83368`, motor `c6bbbcda…70b2`, visor A `98e65dd2…57cf`. H4 mínimo aceptado `b072bab1`, exe `d3947663…e033`, conservar. Ejecutables/lanzadores anteriores retenidos para A/B.
- **SCR60 congelado, NO aceptado**: shader `ab8a7875`, CPU `161ccc0e`; rutas, referencias, datos y lanzadores preservados. [Evidencia histórica](https://github.com/Cacheirez/openfodder/blob/ab8a7875e73531ea60946e23ab587007e2dc2058/docs/modernization/PLAN_TRABAJO.md). No retirar ni reutilizar su arquitectura. Fuera del alcance actual: arte/campaña nuevos, producción HD, H4 global y interacción panorámica ampliada sin revisión.
