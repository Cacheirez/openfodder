# Continuidad HD de M1P3 — revisión jugable

**Prioridad posterior07-12, sesión184800:**Miguel sí observaHD en nieve, pero lo considera muy delgado/distinto, especialmente enemigos: **NO aceptado visualmente**. Se confirma publicaciónHD y mismo arte porpose; causa visual pendiente de identificar. Miguel pide centrar el esfuerzo en referencias similares aCD32. Se difiere más trabajo específico de esta demo y se sustituye la petición rutinaria de repetirM1P3 por selección/comparación de referenciaCD32; ruta de datos solicitada. [Prioridad y análisis](PRIORIDAD_REFERENCIA_CD32.md). Las instrucciones siguientes se conservan para reproducción/recuperación, no son la tarea activa.

**Aclaración tras sesión07-12/183223:** este piloto mantiene los diseñosHD existentes enM1P3; no añade un cambio artístico visible ni terrenoHD. Las capturas recibidas solo contienen el banco7a44deM1P2 y el registro conserva una escena; no se acredita haber entrado enM1P3. Se recomienda **abrir directamenteM1P3 con el comando siguiente, sin `-Fase 2`**. Basta comprobar que los soldados y efectosHD siguen presentes al caminar, combatir y recibir daño; comparar con `-Modo clasico` es opcional. El paso2→3 es una comprobación posterior opcional, no un requisito para volver a jugar primeroM1P2. [Sesión y límites](evidence/m1p3-review-20261207-183223.json). No se declara aceptación jugable por «no notar diferencia» fuera de la fase afectada.

**PASS técnico; valoración jugando de Miguel pendiente.** El candidato nuevo admite los dos bancos de la fase pública Amiga The One M1P3 y sus firmas de pose verificadas. Reutiliza exactamente los489activos aprobados, incluidos enemigos azules, sombras, sangre bidireccional e impactos A/B. No hay arte nuevo ni cambios de simulación, Source, presupuesto, terreno o viewport.

La misma fase que antes interrumpía5127composiciones y dejaba70.249comandos pendientes publica ahora **5127composiciones, cero pendientes**, con1710estados canónicos originales intactos. Esto corresponde al replay controlado; no acredita toda la campaña ni reemplaza la revisión interactiva. Entre los soldados observados, solo quedan clásicos los marcadores invisibles7C/F1; el resto de objetos/efectos fuera del alcanceHD conserva su dibujo nativo válido.

## Ejecutar

Acceso directo a M1P3 desde PowerShell:

```powershell
& 'C:\Users\migue\.codex\visualizations\2026\11\19\01a1f3ca-14cf-76a1-a9ab-bf2ff6bf17c3\PROBAR_CONTINUIDAD_M1P3_P1.cmd'
```

Para empezar en M1P2 y revisar el cambio a M1P3 al completar la fase:

```powershell
& 'C:\Users\migue\.codex\visualizations\2026\11\19\01a1f3ca-14cf-76a1-a9ab-bf2ff6bf17c3\Probar-P1-ContinuidadM1P3.ps1' -Fase 2
```

El mismo script admite `-Modo clasico` y `-Comprobar` (comprueba sin abrir el juego). Las comprobaciones de híbrido/fase3 y clásico/fase2 pasan: ejecutable, SDL, manifiesto,489activos,339contratos protagonistas,679enemigos y seis recursos admitidos por catálogo. Se conserva la excepción artística4B/F0 del candidato anterior; no se ha convertido una ausencia de arte en un PASS ficticio.

Revisar continuidad de aliados/enemigos al cambiar de fase, caminar/apuntar/disparar, daño/muerte, sombras, bordes y oclusiones. Confirmar que sangre e impactos mantienen sus aspectos aprobados. No esperar terrenoHD de este piloto. Si se avanza a otras fases, pueden aparecer recursos aún no cualificados y recuperación clásica segura; no es una entrega de campaña completa.

Registros: `%TEMP%\OpenFodder-Continuidad-M1P3-*.log`. Capturas nativas privadas: `continuidad-m1p3-snapshots-*` junto al lanzador. No publicar esas capturas ni datos comerciales. Todos los lanzadores/candidatos anteriores están intactos; se puede volver al piloto A/B anterior sin modificar datos o partidas.

## Cualificación y recuperación

[Inventario](evidence/m1p3-scene-inventory-v1.json), [integración y pruebas](evidence/m1p3-continuity-integration-v1.json), [origen del problema](DIAGNOSTICO_CONTINUIDAD_M1P3.md).

- Dos bancos retenidos y verificados: segmento0 `3e0bf624…99166e7c9`, segmento1 `8e20d6f4…05f62476`.510slots finitos existentes más16entradas direccionales/de variante de efectos. Las identidades de actor/estado/dirección/frame proceden de las mismas tablas fuente; geometría y anclas originales. La inspección privada de ejemplos nativos fija ambos bancos porSHA. No se ha supuesto equivalencia de rasters ni un simple cambio de color.
- WindowsASan/UBSan y LinuxASan/UBSan/LSan: **526entradas,455modernas/71clásicas válidas o vacías,3185composiciones y5rechazos por densidad/sistema**. Incluye firmas C++ independientes, límites nativos, altura/recortes/bordes, banco corrupto y prueba de que cada catálogo rechaza una firma ausente aunque el banco esté admitido. Se corrigió el fixture que situaba sombras cortas fuera del viewport; no el código del juego. En Windows se corrigió la ruta al runtime23 existente, sin descargar/modificar herramientas ni desactivar controles. No se atribuye LSan a Windows.
- Ocho replays focalizados: M1P3a8×/12× y regresiónM1P2a12× en ambos sistemas; M1P3con0/5presentaciones en Windows. Todos coinciden con referencias fijadas. M1P2conserva exactamente el JSON completo de cobertura del candidato A/B anterior en ambos sistemas.
- M1P3normal:5127publicaciones/20.271presentacionesHD de comandos; sangre1488e impactos264, ambos ciclos estables. Cinco:25.635publicaciones/101.355presentacionesHD, sangre7440e impactos1320. Cero:no dibuja. Los22nacimientos de impacto y70de sangre, y sus hashes, son idénticos entre sistemas/densidades y0/5. No se modifica RNG ni reloj lógico.
- Candidatos privados `m1p3-continuity-candidate-v1/8x` y `12x`:27.046.400/60.854.400bytesRGBA, dentro del preflight64MiB actual. Manifiestos SHA-256:8× `919ce4f1b1225d27e0776756a1fc54dae15ef280ea2f334590a4c3c290930d20`;12× `33e20b90b4ae7f39d3f812bc303ed7f65bd329f412d09d11b3b231f11cbdac1b`.

La revisión usa `m1p3-continuity-review-v1`, con copia del manifiesto12× y únicamente sus activos registrados. **Ejecutable idéntico al cualificado de Source7c492c98**:SHA-256 `181614177ad717f463d443d68a8272ec0effd1acfd5de9b993a5f8d3869f9f62`; SDL `167790565d69e62a3ba357a22299cb10a8480452a9f392524fefe127779143c8`. No se entrega un build de motor nuevo. Source/CMake/workflows son idénticos a esa cualificación:CI5/5 finalizada y H3completo11fases/11.361estados por sistema, [evidencia previa](evidence/impact-variants-ci-v1.json). Se hereda ese resultado del código idéntico; no se afirma CI completada de los nuevos commits de herramientas/documentación ni se repiten sus pruebas largas sin cambio pertinente.

Reproducción: `prepare_m1p3_continuity_candidate.py` con cada base A/B y los snapshots privados; conserva anteriores, recalcula firmas, valida los dos bancos fijados y rechaza cualquier cambio de clasificación vacía con arte. Compilar `validate_m1p3_continuity.cpp` con Source/headers existentes y los sanitizadores de DESARROLLO; recibe candidato y snapshots. `check_continuity_replay.py` recibe ejecutable/data/candidato/out, fase2/3, densidad8/12 y presentaciones0/5 opcionales. `prepare_m1p3_continuity_review.py --workspace <carpeta privada>` reutiliza el lanzador anterior fijado porSHA y crea el nuevo sin sobrescribirlo. Evidencias privadas: `m1p3-continuity-validation-v1`, `m1p3-continuity-replay-v1` y `m1p3-scene-inventory-v1` bajo la carpeta de visualizaciones existente.

## Próxima decisión

1. **E3.CONTINUITY.M1P3.REVIEW — AUTORIZADO/PENDIENTE humano:** probar el nuevo piloto, especialmente la transición2→3. Resultado esperado: confirmar continuidad visual/jugable dentro de esta fase.
2. **Correcciones de continuidad — CONDICIONADAS al resultado:** resolver defectos concretos dentro del hito; arte nuevo o nuevas fases requieren decisión de alcance.
3. **Retomar piloto limitado de terreno — PROPUESTO:** comparación de un fragmento real original/HD, usando la hierba aceptada como referencia de acabado y respetando formas y elementos originales. Concretar siguiente microbloque en el plan tras la revisión; no producción masiva.
4. **Contrato de cámara/visibilidad y después scroll/16:9 — CONDICIONADOS a sus puertas:** no activados por este cierre ni por la hoja de ruta. FaseBsin autorización.

Siguiente acción única: revisión jugando de Miguel. No hace falta otra autorización para el alcanceM1P3 ya aprobado. No hay bloqueo técnico; sin aceptación jugable ni mapaHD integrado. Escalado:NO; nuevo hilo:no necesario mientras esta revisión siga abierta.
