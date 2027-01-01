# Prioridad de referencia CD32 — revisión de nieve 07-12-2026

**Decisión posterior deMiguel07-12:**«sí, autorizo a todo» respecto a los3pasos propuestos, y pide hilo nuevo. Piloto limitadoCD32M1P1con arte existente/terreno clásico, revisión jugable tras cualificación y fragmento mínimo de terrenoHD posterior quedan AUTORIZADOS, sin aceptación visual anticipada ni ampliación a campaña/familias/B/scroll/16:9. La decisión solicitada en las notas anteriores queda satisfecha; no pedirla otra vez. Plan/continuidad sincronizados; [relevo completo](RELEVO_CD32_M1P1.txt). Primera tarea:CD32.M1P1.PILOT.CENSUS en el nuevo hilo.

**Auditoría de referencia/reutilización completada07-12:**dos copiasCD32 verificadas; elegidaM1P1original. Comparación de recursos con decodificadores reales/sanitizadores:hierba0 y paleta compartidas,270/285posiciones del mapa con tileidéntico; enemigos marcha24/24firmas conocidas, protagonista marcha24firmas nuevas con igual geometría. Existen5poses antes vacías con contenido y56cambios no-write enemigos; no activar catálogo completo. [Resultado y propuesta concreta](AUDITORIA_REUTILIZACION_CD32_M1P1.md), [evidencia](evidence/cd32-reuse-audit-v1.json). **Siguiente propuesto:pilotoCD32M1P1 con arte existente, sin terreno nuevo**, con censo/control clásico y cualificación propia antes de revisar jugando. Este bloque de lectura/comparación no entrega ni activa un piloto; esperar decisión sobre ese alcance. Las notas siguientes registran la selección y la prioridad anteriores.

## Referencia seleccionada tras recibir las rutas

**CD32.REFERENCE.SELECT PASS07-12.** Las dos carpetas facilitadas por Miguel (`OpenFodder-base-H2/Data/Amiga_CD` y `prueba-windows-01/Data/Amiga_CD`) son idénticas:277archivos,266exigidos por `mAmigaCD32Files`, cero ausencias/discrepanciasMD5;11extras iguales, que no se convierten en requisitos del juego. Se utiliza la primera como referencia de lectura, conservando ambas intactas. No se publica ningún archivo comercial.

Se elige **Cannon Fodder, misión1/fase1: IT'S A JUNGLE OUT THERE**, mapa `mapm1`,19×15tiles (304×240píxeles lógicos), `junbase.blk`+`junsub0.blk`. La identificación procede de la campaña original y el mapaCD32 reales, no de la numeración deTheOne. Es una referencia pequeña y directa de selva para contrastar recursos existentes. [Verificación reproducible](evidence/cd32-reference-selection-v1.json), `tools/modernization/verify_cd32_reference.py`.

Esto comprueba distribución/identidad y selecciona fase; no acredita aún rasters decodificados, sustituciónHD ni aceptación jugando. Siguiente tarea única autorizada: **CD32.REUSE.AUD**, comparación acotada de hojas/poses, anclas/sombras y tiles de ese mapa con el trabajo aprobado. Sin ampliar producción artística ni cambiar Source, simulación, datos o lanzadores. La espera por la ubicación queda resuelta; las notas de espera siguientes se conservan como historial.

Miguel observa en la fase de nieve soldadosHD muy distintos/delgados, especialmente enemigos, y pide concentrar el esfuerzo en fases similares a AmigaCD32. Se aplica esa prioridad: **no dedicar más producción ni correcciones cosméticas a variantes particulares de demos sin comprobar primero su utilidad paraCD32**. No se interpreta el feedback como aceptación de nieve ni como autorización de nuevas familias/escenarios.

## Qué acredita la sesión184800

85metadatos y un banco nativo3e0bf624…99166e7c9, verificado porSHA, corresponden a la faseM1P3 cualificada.7759transacciones publicadas, cero comandos pendientes;42.114presentacionesHD de comandos, con29.527de protagonista y10.118de enemigo. Los JSON son exportaciones nativas, no screenshots del resultado final. El feedback visual de Miguel prevalece sobre el PASS técnico: **aspecto de nieve NO aceptado**.

Los489activos registrados y sus hashesRGBA siguen siendo exactamente los del pilotoA/B anterior; también la asignación poractor/estado/dirección/frame. Las capturas de marcha tienen la misma geometría nativa16×14. Por tanto no hay evidencia de que se haya cargado otra colecciónHD. Esto no descarta un problema de pose, recorte, composición o presentación: no se ha identificado la causa de la delgadez con una captura visual. Como comprobación descriptiva, la anchura pintada media de las poses enemigas de marcha ponderada por sus usos es7,725píxeles lógicos en la sesión183223 y7,582en184800; esa pequeña diferencia de distribución **no explica por sí sola** el cambio apreciado ni invalida la observación de Miguel. No modificar anatomía, escalas o físicas a ciegas.

## Motor, recursos y demo

`Source/Versions.cpp::sGameVersion::GetGraphics` selecciona `cGraphics_Amiga` para CF1Amiga, incluyendo retailCD32 y TheOne. El rendererAmiga2 corresponde aCF2, no a otra fase/bioma de esta demo. `Graphics_Amiga.cpp::Map_Load_Resources` carga las hojasArmy/Copt correspondientes al mapa. `SetActiveSpriteSheet` usa tablas específicas para la ediciónTheOne. **En esta ruta no se cambia a otro motor gráfico al pasar de selva a nieve**; sí hay recursos y particularidades de edición que deben auditarse.

El manifiesto conocidoCD32 contiene `icearmy.lbm`, `icebase.blk` y otros recursos de nieve, además de selva/desierto/etc. No excluir un bioma solo por su aspecto nevado ni asumir que una fase de selva de demo equivale aCD32.

Comparación estática de `Versions_Files.hpp`:40nombres compartidos entreTheOne yCD32, solo3con identidad de archivo declarada igual. En ambos biomas coinciden las paletas base declaradas; difieren los archivosArmy/Copt, bloques base y los tres primeros mapas. **Son identidades de archivo declaradas, no una comparación de rasters decodificados**: un contenedor diferente puede tener gráficos comunes. No demuestra motores distintos ni que esos gráficos sean incompatibles.

Para escoger una referencia, contrastar datosCD32 reales cuando estén disponibles: procedencia/hash, hojas y geometría, mapas/tiles, anclas, sombras, paletas y lectura reconocible del fragmento. Los datos comerciales y comparaciones que los incluyan permanecen privados. No se desactivan whitelist, firmas, límites o fallback para queCD32 publiqueHD sin cualificación. Las referenciasH3 públicas permanecen intocadas; una referencia comercial necesitaría su evidencia separada.

## Orden operativo revisado

1. **CD32.REFERENCE.SELECT — AUTORIZADO, pendiente de información:** localizar la carpeta de datosCD32 de Miguel y elegir una sola fase/fragmento representativo, con comparación de recursos. Se ha solicitado la ruta; el paquete `replay-data` actual contiene demos, sin `Amiga_CD` localizado. No buscar/descargar datos comerciales automáticamente.
2. **CD32.REUSE.AUD — AUTORIZADO dentro de esa selección:** comprobar qué contratos, actores y terreno ya aprobados sirven para la referencia elegida; distinguir equivalencia demostrada de semejanza visual. Sin arte nuevo ni cambios del motor.
3. **Piloto mínimo de terreno sobre referencia elegida — PROPUESTO:** concretar un fragmento fiel al original y revisar su montajeHD; la hierba actual sigue como referencia de acabado. No autorizar por esta nota la producción de todos los tiles o un escenario completo.
4. **Delgadez de nieve — DIFERIDA por prioridad de Miguel:** conservar el fallo visual y su reproducción; retomarlo si afecta a la referenciaCD32 o al compositor común. No cerrar como aceptado ni seguir pidiendo jugar esa demo por rutina.

Siguiente acción única: obtener la rutaCD32 para seleccionar referencia. No hace falta otra aprobación para la lectura/comparación acotada; falta información de ubicación. Source, arte, candidatos y lanzadores intactos; recuperación mediante pilotos anteriores. Escalado:NO. Nuevo hilo:no necesario. Scroll/16:9 y faseB mantienen sus puertas/autorizaciones; esta priorización no las activa.

[Evidencia de sesión y comparación](evidence/m1p3-review-20261207-184800-cd32-scope.json).
