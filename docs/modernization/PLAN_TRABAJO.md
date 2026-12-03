# Plan de trabajo vigente — OpenFodder

**Versión 2.74 · 2 de noviembre de 2026.** Responsable técnico: asistente. Decisiones y valoración de juego: Miguel. Este es el único plan de ejecución; [alcance completo H0–H10](ALCANCE_H0_H10.md).

## Control operativo — siguiente paso (lectura inicial obligatoria)
**Única autoridad sobre el trabajo inmediato.** Plan2.74 vigente. Rama `modernization/windows-foundation`; PR#1 abierta, borrador y sin fusionar. Nunca modificar master, usar subagentes ni cambiar de modelo sin permiso.

- **Azul oscuro — progreso actual:**267poses/560derivados cualificados e integrados; E3.BLUE.I PASS técnico Windows/Linux8×/12×, replay1546estados/4635publicacionesHD por sistema y lanzador nuevo -Comprobar PASS. Revisión visual/jugable de Miguel PENDIENTE. [Prueba y comando](REVISION_ENEMIGOS_AZULES_P1.md); [evidencia](evidence/enemy-blue-integration-v1.json). Originales y doce lanzadores anteriores intactos.
- **CI azul completa — E3.BLUE.CI.RESUME PASS:**cinco checks de47393af6 SUCCESS(Windows push/PR,Linux push/PR,H6); el anteriorLinux47000073525tambiénSUCCESS. Sin repetir pruebas válidas ni cambiar código/arte.34cancelaciones obsoletas verificadas. Revisión jugando de Miguel PENDIENTE y ahora preparada. [EvidenciaCI](evidence/enemy-blue-ci-complete-v1.json); [comando de prueba](REVISION_ENEMIGOS_AZULES_P1.md).
- **E3.BLUE.WALK.D1 PASS:**43/F0..2, acumulado6poses/12derivados azules; alfa exacto y geometría nativa, máscaras reproducibles y comparación8×/12× con C01 comprobadas. [Evidencia](evidence/enemy-blue-walk-d1.json).
- **E3.BLUE.WALK.D0 PASS:** marcha frontal42/F0..2 cualificada:3poses/6derivados azules, alfa maestro/derivados exacto, regiones protegidas, reproducción y contratos nativos intactos; originales y candidatos anteriores conservados. [Evidencia](evidence/enemy-blue-walk-d0.json).
- **E3.BLUE.SAMPLE PASS técnico:** color azul oscuro aprobado por Miguel («sí, ese color está bien»). Recoloreado selectivo42/F1 con alfa exacto de maestro y derivados8×/12×, regiones protegidas y píxeles fuera de máscara intactos; tres pruebas focalizadas PASS. Versión cualificada local selective-v3, comparación con protagonista congelado y referencia aprobada conservada; sin aceptación jugando. [Evidencia](../../assets/modernization/enemy-blue-sample-42-f1/selective-v3/validation.json).
- **Hito AUTORIZADO — corrección técnica completada; revisión de Miguel pendiente — azul oscuro (Miguel, 02-12-2026):** revisión jugable recibida: los enemigos apenas se distinguen de los protagonistas. Corregir todo el arte enemigo moderno existente y auditado (infantería, lanzacohetes y líder), manteniendo protagonistas congelados. Feedback de corrección, NO aceptación final. Primero una muestra pequeña comparada a escala de juego; después microbloques de una dirección/familia hasta nueva revisión. Sin B ni ampliación de hito.
- **Identidad E01/v2 — decisión vigente:** uniforme enemigo AZUL OSCURO legible, casco coherente, barba corta, pequeño detalle rojo teja y correajes/cuero rojizos; conservar luces y volumen, sin tinte global de piel, cuero o sombras. Inventario anterior:267poses/560derivados; originales y candidatos anteriores conservados. Proyección abajo-derecha e iluminación arriba-izquierda intactas.
- **Avance E01/v2:**267poses/560derivados;51posesPC líder integradas. Candidato jugable preparado y lanzador verificado; aceptación visual/jugable de Miguel PENDIENTE. [Revisión y comando](REVISION_ENEMIGOS_P1.md).
- **Último bloque E3.LEADER.I PASS focal:**51posesPC líder y51no-writeAmiga;679contratos por densidad/plataforma,408exclusiones y102rechazos de persona por densidad. H3/Window/A2/CI y continuidad actuales PASS; revisión de Miguel pendiente. [Evidencia](evidence/enemy-leader-integration-v1.json).
- **Candidatos privados anteriores (identidad gris oliva):** `enemy-leader-complete-technical-v1/8x` y `12x`;473activos,26653184/59969664bytes dentro de64MiB.679contratos:607modernos (601cuerpos/6sombras),2cuerpos4B/F0sinHD,66no-write y4marcadores. Anteriores intactos; copia de revisión en enemy-final-review y PROBAR_ENEMIGOS_P1.cmd verificado, sin aceptación final.
- **Sombras:**58grupos/139poses terrestres y278derivados cualificados (líder integrado yPASS técnico; revisión jugando pendiente); proyección fija aprobada. Suelo de deslizamiento50/51/52 y apuntado0/51; sombra independiente prevalece, altura/recorte/agua/daño conservados.
- **Pruebas focalizadas PASS:**679dibujos por densidad/plataforma,144transiciones de suelo de deslizamiento y432exclusiones/rechazos;288recortes de hundimiento y controles previos de apuntado/caída/anclas. Composición4grupos, catálogos15441/18284. ASan/UBSan Windows; ASan/UBSan/LSan Linux.
- **Código/CI E3.LEADER.RH PASS técnico sobrea192e5c2:**cinco checks completosSUCCESS (Windows push/PR,Linux push/PR,H6), H3 independiente11fases/11361estados por sistema yWindow/A2(301estados)PASS. WindowsCTest2pruebas PASSpor separado, Linux2/2; sin aceptación visual/jugable. [Evidencia](evidence/enemy-leader-runtime-ci-h3-a192e5c2.json).
- **Corrección registrada:** E3.SL2 se publicó inicialmente antes de cualificar; corregido en1db2cc77. Cuerpo11×7/ancla10, pintura existente13 y dos negativas de anchuras ausentes PASS; originales privados conservados. [Evidencia](evidence/enemy-v2-slide-d2.json).
- **Pendientes dentro del hito:**revisión visual/jugable de Miguel y posibles correcciones. Excepción4B/F0(2contratos)clásica conservada; cobertura no equivale al100%artístico. GuardiaDC,36y106no observados enM1P2; sin claves desconocidas. [Entrega](evidence/enemy-review-p1-ready-v1.json).
- **ImageGen:** operativo en poses independientes.4B/F0 mantiene rechazo aislado auditado, sin reintento, cambio de herramienta/modelo ni borrado del registro. Soporte no es requisito para el resto. [Registro](evidence/enemy-generation-blocked-4b-f0.json).
- **E3.LEADER.RC PASS M1P2 Windows/Linux sobrea192:**1546estados intactos y4635publicacionesHD por sistema; infantería5:6524modernas/171keep del marcador vacío7C/F1, cero cuerpos visibles clásicos y cero missing. Métricas iguales al replayanterior; guardiaDC,36y106no observados. [Medición](evidence/enemy-leader-continuity-m1p2-v1.json).
- **E2.T3 comprobado:**75/F0..2,6contratos producidos de5/persona1;36solo declarado. Maestro33 inexistente; referencias propias PC/TheOne y Plus solo para postura, sin igualdad de máscaras. Anclas PC14/Amiga12-13 requieren derivados por formato; sin suelo nuevo inferido ni aceptación global de sombra. [Contrato](evidence/enemy-mode-zero-d3-audit-v1.json).
- **E2.T4 comprobado:**76/F0..2,6contratos de5/persona1; ancla14 en ambos formatos, cajas propias y gesto de cada frame. Sin maestro34 ni alias; Plus solo referencia de postura. Derivados comunes solo si caben/proporción válida, sin suelo nuevo inferido. [Contrato](evidence/enemy-mode-zero-d4-audit-v1.json).
- **E2.T5 comprobado:**77/F0..2,6contratos de5/persona1 y anclas propias por formato verificadas; Plus solo referencia de postura, sin igualdad de máscaras ni maestro inventado. Suelo nuevo no inferido; revisión global pendiente. [Contrato](evidence/enemy-mode-zero-d5-audit-v1.json).
- **E2.MF orientación comprobada:**16filas nativas (32contratosPC/Amiga) equivalen aCF/D0 con dirección=fila>>1 y fase=fila&1. Se detectaron dos ángulos artísticos incorrectos;75/F0 y76/F2ya corregidos, e integrados en candidatos nuevos; los PASS técnicos anteriores no certificaban el ángulo. Candidatos anteriores preservados, sin entrega/revisión final. [Mapa y correcciones](evidence/enemy-mode-zero-native-facing-map-v1.json).
- **E3.MR0 comprobado:**75/F0 corregido a frontal hacia abajo, fase1; originales previos intactos, integración comprobada E3.MRI. [Evidencia](evidence/enemy-mode-zero-facing-correction-75-f0-v1.json).
- **E3.MR1 comprobado:**76/F2 corregido a vista trasera arriba-izquierda, fase0; originales previos intactos, integración comprobada E3.MRI. [Evidencia](evidence/enemy-mode-zero-facing-correction-76-f2-v1.json).
- **E2.T6 comprobado:**78/F0..2,6contratos de5/persona1 y anclas propias por formato verificadas; Plus solo referencia de postura, sin igualdad de máscaras ni maestro inventado. Suelo nuevo no inferido; revisión global pendiente. [Contrato](evidence/enemy-mode-zero-d6-audit-v1.json).
- **E2.T7 comprobado:**79/F0..2,6contratos de5/persona1 y anclas propias por formato verificadas; Plus solo referencia de postura, sin igualdad de máscaras ni maestro inventado. Suelo nuevo no inferido; revisión global pendiente. [Contrato](evidence/enemy-mode-zero-d7-audit-v1.json).
- **E2.REST comprobado:**94contratos restantes:42granada,1guardiaPC y51líderPC. Amiga guardia/líder no-write conservado; solo51/F0,F2 tienen equivalencia exacta con49/F0,F1. [Auditoría](evidence/enemy-remaining-contracts-audit-v1.json).
- **E2.PCF PASS:**cobertura soloPC acotada a52casos guardia/líder con ausencia Amiga firmada;6pruebas por Windows/Linux y exportación positiva/negativa PASS. CI Python3705532d comprobada; CI completa actualb2acffd6 tambiénPASS, sin atribuir cierre completo a ejecuciones antiguas. [Contrato](evidence/enemy-pc-only-format-contract-v1.json).
- **E2.GUARD comprobado:**DC/F0de5/persona1 solo opacoPC; cola oscura inferior auditada, cuerpo/apoyo12 y suelo runtime integrado y validado. Amiga no-write y36declarado conservados; aceptación visual PENDIENTE. [Contrato](evidence/enemy-guard-dc-source-audit-v1.json).
- **E3.GUARD.I cerrado técnicamente:**556modernos/53cuerpos pendientes y66no-write intactos; Source solo amplía elegibilidad de sueloPC. H3/Window/A2, continuidadM1P2 y cinco checksCI actuales PASS. [Cierre](evidence/enemy-guard-runtime-ci-h3-b2acffd6.json).
- **E2.LEADER.D0.AUD comprobado:**D8/F0..2de106/persona2: tres cuerposPC distintos, tres Amiga no-write. Brazos levantados/desarmado frontal; contacto oscuro inferior embebido auditado, apoyo artístico12. Sin cambios Source ni integración. [Contrato](evidence/enemy-leader-d8-d0-source-audit-v1.json).
- **E2.LEADER.D1.AUD comprobado:**D8/F3..5de106/persona2: tres cuerposPC distintos hacia abajo-izquierda y tres Amiga no-write; contacto inferior propio auditado, apoyo artístico12. Sin Source ni integración. [Contrato](evidence/enemy-leader-d8-d1-source-audit-v1.json).
- **E2.LEADER.D2.AUD comprobado:**D8/F6..8de106/persona2, perfil izquierdo; tres PC distintos y tres Amiga no-write. Cajas superiores propias0/1/0, cola inferior auditada y apoyo artístico12. [Contrato](evidence/enemy-leader-d8-d2-source-audit-v1.json).
- **E2.LEADER.D3.AUD comprobado:**D8/F9..11de106/persona2, trasera hacia arriba-izquierda, maestroE01/45; seis firmas/recursos propios PC+Amiga, contacto inferior auditado, sin Source ni integración. [Contrato](evidence/enemy-leader-d8-d3-source-audit-v1.json).
- **E2.LEADER.D4.AUD comprobado:**D8/F12..14de106/persona2, trasera hacia arriba, maestroE01/46; seis firmas/recursos propios PC+Amiga, contacto inferior auditado, sin Source ni integración. [Contrato](evidence/enemy-leader-d8-d4-source-audit-v1.json).
- **E2.LEADER.D5.AUD comprobado:**D8/F15..17de106/persona2, trasera hacia arriba-derecha, maestroE01/47; seis firmas/recursos propios PC+Amiga, contacto inferior auditado, sin Source ni integración. [Contrato](evidence/enemy-leader-d8-d5-source-audit-v1.json).
- **E2.LEADER.D6.AUD comprobado:**D8/F18..20de106/persona2, perfil derecho, maestroE01/48; seis firmas/recursos propios PC+Amiga, contacto inferior auditado, sin Source ni integración. [Contrato](evidence/enemy-leader-d8-d6-source-audit-v1.json).
- **E2.LEADER.D7.AUD comprobado:**D8/F21..23de106/persona2, frontal hacia abajo-derecha, maestroE01/49; seis firmas/recursos propios PC+Amiga, contacto inferior auditado, sin Source ni integración. [Contrato](evidence/enemy-leader-d8-d7-source-audit-v1.json).
- **E2.LEADER.D9.D0.AUD comprobado:**D9/F0..2de106/persona2, frontal hacia abajo, brazos bajos, maestroE01/42; seis firmas/recursos propios PC+Amiga, contacto inferior auditado, sin Source ni integración. [Contrato](evidence/enemy-leader-d9-d0-source-audit-v1.json).
- **E2.LEADER.D9.D1.AUD comprobado:**D9/F3..5de106/persona2, frontal hacia abajo-izquierda con brazos bajos, maestroE01/43; seis firmas/recursos propios PC+Amiga, contacto inferior auditado, sin Source ni integración. [Contrato](evidence/enemy-leader-d9-d1-source-audit-v1.json).
- **E2.LEADER.D9.D2.AUD comprobado:**D9/F6..8de106/persona2, perfil izquierdo con brazos bajos, maestroE01/44; seis firmas/recursos propios PC+Amiga, contacto inferior auditado, sin Source ni integración. [Contrato](evidence/enemy-leader-d9-d2-source-audit-v1.json).
- **E2.LEADER.D9.D3.AUD comprobado:**D9/F9..11de106/persona2, trasera hacia arriba-izquierda con brazos bajos, maestroE01/45; seis firmas/recursos propios PC+Amiga, contacto inferior auditado, sin Source ni integración. [Contrato](evidence/enemy-leader-d9-d3-source-audit-v1.json).
- **E2.LEADER.D9.D4.AUD comprobado:**D9/F12..14de106/persona2, trasera central hacia arriba con brazos bajos, maestroE01/46; seis firmas/recursos propios PC+Amiga, contacto inferior auditado, sin Source ni integración. [Contrato](evidence/enemy-leader-d9-d4-source-audit-v1.json).
- **E2.LEADER.D9.D5.AUD comprobado:**D9/F15..17de106/persona2, trasera hacia arriba-derecha con brazos bajos, maestroE01/47; seis firmas/recursos propios PC+Amiga, contacto inferior auditado, sin Source ni integración. [Contrato](evidence/enemy-leader-d9-d5-source-audit-v1.json).
- **E2.LEADER.D9.D6.AUD comprobado:**D9/F18..20de106/persona2, perfil derecho con brazos bajos, maestroE01/48; seis firmas/recursos propios PC+Amiga, contacto inferior auditado, sin Source ni integración. [Contrato](evidence/enemy-leader-d9-d6-source-audit-v1.json).
- **E2.LEADER.D9.D7.AUD comprobado:**D9/F21..23de106/persona2, frontal diagonal hacia abajo-derecha con brazos bajos, maestroE01/49; seis firmas/recursos propios PC+Amiga, contacto inferior auditado, sin Source ni integración. [Contrato](evidence/enemy-leader-d9-d7-source-audit-v1.json).
- **E2.LEADER.DA.AUD comprobado:**DA/F0..2de106/persona2, reposo frontal, tres miradas izquierda/centro/derecha con cuerpo fijo y brazos bajos; seis firmas/recursos propios PC+Amiga, contacto inferior auditado, sin Source ni integración. [Contrato](evidence/enemy-leader-da-d0-source-audit-v1.json).
- **E3.LEADER.RA comprobado:**51posesPC/51no-writeAmiga de106/persona2 y rutas reales de reposo/movimiento/vehículo/marcador; elegibilidad finita y exclusiones definidas, sin cambio Source. [Contrato](evidence/enemy-leader-runtime-source-audit-v1.json).
- **E3.LEADER.RH cerrado técnicamente:**H3/Window/A2locales y cinco workflowsCI completosPASS sobrea192; continuidad comprobada y revisión de Miguel pendiente. [Cierre](evidence/enemy-leader-runtime-ci-h3-a192e5c2.json).
- **E3.ENEMY.REVIEW.PREP comprobado:**copia Sourcea192 y473activos/457archivosRGBA,59969664bytes; CMD-ComprobarPASS, diez lanzadores previos intactos. Revisión de Miguel pendiente. [Instrucciones](REVISION_ENEMIGOS_P1.md).
- **Siguiente tarea única:** REVISION_MIGUEL_ENEMIGOS_AZULES — revisión visual/jugable del candidato azul267poses/560derivados mediante PROBAR_ENEMIGOS_AZULES_P1.cmd. CI pertinente5/5SUCCESS sobre47393af6; anteriorLinux47000073525tambiénSUCCESS. Valorar diferenciación frente al pelotón, continuidad, sombras/oclusiones/recortes y comunicar registro/capturas. Color aprobado y PASS técnico no equivalen a aceptación final;4B/F0clásico conocido y guardiaDC/36/106no observados enM1P2. Esperar valoración de Miguel; solo corregir defectos comunicados dentro del hito. Sin B, familias/escenarios nuevos, scroll ni16:9.
- **Límites:** sin B, civiles generales/vehículos, escenarios nuevos, scroll ni16:9. Mantener simulación/IA/RNG/colisiones/reloj/dirección/frame, clásico independiente, fallback ante errores reales y64MiB. ZIP ajeno y lanzadores anteriores intactos.


## Ajuste del verde del uniforme — comprobado

Petición expresa de Miguel del 8 de noviembre de 2026: mantiene su conformidad con el diseño de los soldados, pero considera excesiva la diferencia entre el verde nuevo y el clásico. **Objetivo:** un uniforme más oscuro y más verde, conservando estilo C — Pintado moderado, diseños, siluetas, detalles, poses y animaciones. Miguel eligió el verde oliva más oscuro de la opción A el 11 de noviembre. La aceptación jugando y la resolución de la alternancia siguen PENDIENTES.

Trabajo dentro de A, iniciado después de la auditoría del rango. Se conserva el plan 2.74 y sus garantías. B, activación y paquete quedan fuera de alcance. Cada etapa tiene su propio cierre.

1. **Preparar la muestra — COMPROBADA.** C01, marcha 7/0, dos verdes más oscuros a 8×/12×. Comparación estática del clásico, el actual, A y B sobre una captura de PC Format. Maestro original conservado. [Máscara, comprobaciones, hashes y láminas locales](../../assets/modernization/soldier-c01/uniform-sample/README.md).
2. **Validar la muestra con Miguel — COMPROBADA.** Elección visual expresa de la opción A sobre la muestra estática. Las comprobaciones técnicas de dimensiones, alfa, anclaje y regiones de control corresponden a la etapa 1.
3. **Aplicar la opción A al lote y validarla — COMPROBADA.** 80 poses y 160 activos con hashes reproducibles a 8×/12×. Comparativas internas de las cuatro familias y pruebas focalizadas de composición SDL, con recortes, oclusiones, transiciones y rechazos. Geometría, alfa, anclajes y claves nativas comprobados. [Resultados y límites](DEMO_A1_VERDE_A.md).

**Criterio de cierre de este ajuste:** tono elegido y autorizado para todo el lote por Miguel, aplicación trazable a las 80 poses y verificaciones técnicas y visuales internas registradas. Mantener recuperación de los originales. La cobertura global, la continuidad jugable y la aceptación de la alternancia tienen sus propios criterios.

Los microbloques del verde pueden avanzar con la aceptación jugando pendiente. La prueba en juego sigue siendo necesaria para la aceptación global del piloto.

## Situación histórica anterior — 5 de noviembre (no operativa)

Estado base contrastado con `b617168`, ampliado por el bloque de reposo/apuntado descrito abajo, el **5 de noviembre de 2026**. Se conserva la versión 2.74: esta revisión actualiza avance y criterios operativos, sin cambiar alcance ni orden.

**Estamos desarrollando A3, con A1/A2 implementados parcialmente y pendientes de cobertura completa.** El piloto `PROBAR_SOLDADO_ANIMADO.cmd` sigue activando el lote antiguo de seis claves; no activa el manifiesto de marcha de 24 poses. La alternancia observada por Miguel continúa sin aceptación ni solución entregada como producto.

| Bloque | Implementado y comprobado | Falta para cerrarlo |
|---|---|---|
| A1 | Catálogo estático PC/Amiga, captura de todos los slots, claves por recurso/paleta y censo transaccional de publicación. | Variantes/rutas y escenarios completos, incluidas dos claves ordinarias Amiga no observadas y transiciones. |
| A2 | Compositor ordenado de múltiples cuerpos, recortes/oclusiones, publicación SDL y recuperación de la vista completa; integración por manifiesto en `WindowHD`. | Cobertura normal sin retornos por arte ausente, transiciones y validación GPU/escenas reales. |
| **A3 — bloque de desarrollo actual** | 24 poses de marcha, ocho de apuntado bajo, 24 de granada y tres de cohete (dirección 7); 118 activos 8×/12× y 234 vinculaciones. Posturas y disparo normal verificados en los selectores originales; transiciones aisladas probadas. | Lanzacohetes, agua, daño/muerte, enemigos/variantes, cobertura de campaña y aceptación artística. Modo 0 interno auditado, sin activación normal localizada. No equivale a soldados completos. |
| A4 | H3 previo y pruebas focalizadas de los lotes. Compilación/CTests del arreglo de referencia clásica verificados por commit. | Cobertura global, paquete nuevo y recorrido continuo aceptado por Miguel. CI completa de `8d09a28` PASS; no cierra A4. |
| B/C/D | Hay infraestructura previa documentada en H0–H10. | No se inicia un nuevo bloque de escenario, interpolación o extensión como sustituto del cierre de soldados. |

[Diagnóstico, catálogo y criterios de salida](SOLDADOS_COBERTURA_COMPLETA.md). La ruta ordenada rechaza todo el intervalo si falta una clave: tener el arte de marcha no elimina los retornos de campaña mientras falten otros estados/entidades. El último H3 local conserva 11.361 estados originales, pero no publicó HD ordenado de campaña.

CI completa de implementación `8d09a28`: Windows [42034593717](https://github.com/Cacheirez/openfodder/actions/runs/42034593717), Linux [42034593370](https://github.com/Cacheirez/openfodder/actions/runs/42034593370) y revisión de densidades [42034593520](https://github.com/Cacheirez/openfodder/actions/runs/42034593520), todas PASS. El fallo de referencia clásica ausente está resuelto. [Estado y límites del relevo](CONTINUIDAD.md), [comprobación remota](evidence/handoff-20261105.json).

## Avance A3: reposo/apuntado y transición — 5 de noviembre

Implementado el lote bajo de apuntado en ocho direcciones y su derivación reproducible, conservando los 48 derivados de marcha exactos. [Fuentes y reproducción](../../assets/modernization/soldier-aim/README.md), [evidencia](evidence/soldier-aim-validation.json).

Corregida la interpretación previa de la selección: `0x30` es la familia baja `Prone` (hojas `0x10–0x17`, frame 0) seleccionada por objetivo/condiciones; la quietud normal puede conservar frames de marcha. `0x40` pertenece a una ruta especial de caída y no se promueve a reposo normal. Las tres funciones selectoras permanecen idénticas a la base clásica. El modo de escuadrón 0 selecciona otra familia; la auditoría posterior descrita abajo no localiza activación normal CF1, por lo que no se promueve arte para esa rama interna.

Prueba de 152 aserciones/80 muestras originales, más transición con dos soldados independientes y oclusión en WindowHD/SDL: 640 intervalos controlados y 600 con recursos reales, 8×/12×. Las claves bajas son 32 reconstrucciones desde tablas/bytes verificados: 11 coinciden con el censo previo, 21 no se atribuyen a observación de replay. No hay aceptación visual de Miguel ni publicación HD completa de campaña. No se cambia el lanzador ni se entrega ZIP.

## Avance A3: posturas normales y granadas — 5 de noviembre

El modo de escuadrón 0 queda auditado y probado como rama interna: solo se localizan cinco escrituras de inicialización a 2, sin un cambio normal a 0. No se generan ni se promueven como posturas normales las hojas comentadas `Death-3` sin una ruta efectiva. Es una conclusión de revisión de fuentes, no una garantía sobre estados manipulados externamente. [Auditoría](evidence/soldier-normal-postures-audit.json).

Marcha, quietud y disparo normal reutilizan las familias anteriores, conservando frame/cooldown. Granadas añade 24 poses (ocho direcciones × tres), 48 derivados y 96 claves reconstruidas desde bytes reales; 34 coinciden con el censo previo y 62 no se atribuyen a observación de replay. El combinado tiene 112 activos/222 claves. Los 64 activos anteriores siguen exactos. [Contrato, selección y reproducción](../../assets/modernization/soldier-grenade/README.md), [evidencia](evidence/soldier-grenade-validation.json).

Las funciones originales mantienen la secuencia de lanzamiento 0,0,1,1,2,2 y su retorno nativo; 272 aserciones y 168 muestras. La prueba WindowHD/SDL usa dos soldados independientes y oclusión a 8×/12×: 1.344 intervalos controlados y 1.260 con recursos reales. El proyectil queda separado. No acredita campaña HD completa ni aceptación visual; A3 sigue abierto.

El arreglo `1e1f021` trae la referencia clásica antes de compilar; queda verificado por la CI completa de `8d09a28` indicada arriba.

## Siguiente bloque verificable — histórico de noviembre, sustituido por el control operativo

**A3: lanzamiento de cohetes del jugador.** Selección en offset `0x38` y retorno ya contrastados: entrada directa en frame 0; los llamadores con restauración conservan 0/1/2. [Contrato y evidencia](ROCKET_SELECTION.md). Dirección 7 ya preparada (tres poses), con transición en WindowHD/SDL a 8×/12× y dos soldados/oclusiones. [Fuentes y pruebas](../../assets/modernization/soldier-rocket/README.md). Ampliar ahora las siete direcciones restantes sin rehacer las familias previas. La cuarta entrada de una dirección no se selecciona en las rutas normales probadas, sin afirmar inalcanzabilidad universal. Después, agua, daño/muerte y enemigos. Reutilizar marcha, apuntado, granadas y diagnóstico sin regenerarlos salvo regresión. Mantener pendientes las variantes Amiga no observadas, transiciones, GPU/CD32 y cobertura continua; clasificar por separado proyectiles y otros elementos asociados.

## Orden de trabajo original — referencia histórica, no secuencia operativa vigente

| Paso | Trabajo | Cierre |
|---|---|---|
| **A1 — abierto** | Matriz completa de soldados: todas las claves originales, entidades, estados, recursos/paletas y escenarios. Diagnóstico por entidad/estado y motivo. Casos para oclusiones, agua, bordes y transiciones. | Inventario trazable y puerta que detecte cualquier cuerpo clásico no previsto; no basta publicar una clave una vez. |
| **A2** | Captura de todos los soldados y composición de múltiples cuerpos en el orden original, con recorte/oclusiones correctos. | Casos normales soportados sin volver al clásico; referencia clásica y simulación conservadas. No desactivar guards para saltarse el problema. |
| **A3 — activo** | Ciclo de marcha completo de 24 claves del jugador; después todos los demás estados, enemigos y variantes del catálogo. Derivados/manifiestos reproducibles. Puede avanzar junto con A2 cuando los contratos estén fijados. | Poses coherentes y selección exacta del frame original; todas las familias del alcance cubiertas. Las 24 claves son un paso interno, no soldado completo. |
| **A4** | H3, pruebas de render, CI Windows/Linux, paquete y recorrido continuo a velocidad normal. | Ningún cuerpo clásico intercalado en condiciones normales dentro del alcance; validación visual de Miguel. Recuperación segura y coherente ante errores reales. |
| **B** | Escena coherente: terreno, vegetación, edificios/objetos/efectos, interfaz y cursor completo con punto activo conservado. | Recursos del recorrido cubiertos, composición y legibilidad comprobadas. |
| **C** | Interpolación de cámara/entidades, discontinuidades, ratón e independencia 0/1/N; completar la fase. | Misión completa con presentación nueva y suave; objetivo 60 Hz sujeto a medición real. Cierre H7 solo con su definición completa. |
| **D** | Extensión a CF1/CD32, variantes, pantallas y vehículos; matriz Windows, pulido y entrega. | H8–H10 completos según el alcance final. |

## Avance de ejecución A1/A2 — sin cambiar el plan 2.74

Captura ampliada a todos los slots visibles, con tipo, persona, dirección de apuntado, vehículo/destrucción y recursos propios. Matriz de 637 claves y plantilla exacta de las 24 de marcha por bando/formato en `evidence/soldier-coverage-matrix.json`. Traza opcional `OPENFODDER_SOLDIER_COVERAGE=1` después del contraste clásico; su analizador mantiene `PENDING` porque observar no demuestra publicación HD.

`OrderedSoldierArt.hpp` es un compositor CPU interno de múltiples cuerpos: mantiene orden y celdas HD disjuntas, aplica agua/recortes, oclusiones incluso de igual color y Save/Restore/Clear. Pruebas sintéticas PC/Amiga a 1×/8×/12×. **A1/A2 siguen abiertos**: faltan variantes/rutas dinámicas, transiciones y arte completo; la integración SDL por manifiesto ya está implementada. No se entrega otro piloto parcial ni se cierra A/H7.

El contrato de activos externos v2 está implementado como paso A3 junto a A2: geometría variable, SHA-256, derivados RGBA 8×/12× y vinculaciones explícitas sin compilar cada pose. Una prueba sintética recorre las 24 claves PC/Amiga en 128 intervalos SDL; no son 24 imágenes artísticas terminadas. [Estado y siguiente bloque de arte](CONTINUIDAD.md).

Contraste nativo del 5 de noviembre: 24 claves ordinarias por plataforma recuperadas de recursos reales; 13 vinculaciones diagonales verificadas sin reasignación sintética (12 de marcha y una Slide1 separada), 34 intervalos SDL/68 cuerpos y H3 original completo PASS. [Reproducción y límites](NATIVE_WALK_REVIEW.md). Las otras 21 claves artísticas se prepararon en el lote posterior descrito a continuación; siguen pendientes los demás estados y A3 no se cierra por estas pruebas.

Lote artístico posterior: las **24 claves de marcha del jugador están preparadas y revisadas internamente** (18 maestros nuevos, tres anteriores reutilizados en su diagonal y ciclo C01 conservado). [Fuentes, visor y límites](../../assets/modernization/soldier-walk24/README.md). Publicación SDL probada con las 94 claves ordinarias realmente observadas; dos variantes Amiga no observadas quedan explícitas. Pendientes aceptación artística, otros estados/enemigos y cobertura completa. No cierra A3 ni corrige todavía el lanzador como producto.

## Reglas de implementación

- Preservar reglas, RNG, tiempos lógicos, colisiones, orden y campo visible. No cambiar huellas H3 para ocultar divergencias ni acelerar la simulación para animar arte.
- La dirección visual y el frame los decide el motor, no un reloj nuevo ni la lectura directa del joystick. Mantener apuntado independiente de desplazamiento.
- Estilo C — Pintado moderado y maestro C01 conservados. El lote de cinco poses sigue provisional; no suponer que la aprobación de C01 acepta toda la animación.
- 12× es variante provisional de trabajo, con 8× disponible; densidad final y rendimiento GPU pendientes. No bloquear la corrección de cobertura con otra cadena de estudios de densidad.
- Clásico disponible por elección y recuperación ante errores. En funcionamiento normal, la ausencia de arte o una oclusión normal no cuentan como soldado moderno terminado.
- No producir cientos de imágenes antes de verificar una secuencia completa y su composición. Agrupar cambios útiles, pruebas y evidencia por entrega.
- Datos comerciales y partidas privadas fuera de GitHub. Demos públicas para el trabajo inicial; CD32 se valida por separado cuando la tarea concreta requiera sus datos.
- PR #1 abierto, borrador y sin fusionar. No delegar a subagentes salvo autorización expresa.

## Validación y eficiencia

Documentación: coherencia/enlaces. Catálogos: reproducibilidad, fuentes y longitudes reales. Implementación: tests focalizados de rutas afectadas, H3 y sanitizadores pertinentes; antes de entregar ejecutable, CI completa Windows/Linux, informes ligados al hash y ZIP verificado. Registrar pruebas no ejecutadas como pendientes.

Medir contadores de cobertura y coste por bloque en la ruta real. Optimizar un cuello demostrado, sin encadenar estudios que sustituyan al avance visual. La reducción de duplicados y caché de dependencias en CI sigue pendiente; no eliminar pruebas para acelerar un verde.

Conservar evidencia útil y maestros en Git; los binarios de Actions caducan. Actualizar [CONTINUIDAD.md](CONTINUIDAD.md) y la evidencia afectada, sin copiar el mismo estado a cada informe histórico. [Índice documental](README.md).
