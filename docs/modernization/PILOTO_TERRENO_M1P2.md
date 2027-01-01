# Piloto limitado de terreno — Amiga The One M1P2

## Fidelidad al original — criterio de Miguel (06-12-2026)

Miguel: «en la recreación del terreno, intentar imitar o, al menos, interpretar, en hd los terrenos y mapas originales y los elementos que hay en ellos». Es un criterio de producto del piloto y de futuras recreaciones autorizadas; no amplía por sí mismo la producción a nuevas familias o mapas.

La referencia de contenido es el **terreno original de la fase concreta**, sus tiles y su disposición real. C01 define el acabado pintado; no sustituye esa referencia. Conservar la identidad reconocible del bioma, colores dominantes, proporciones, siluetas y transiciones: trazado y anchura de caminos, contorno de orillas, zonas de vegetación y elementos realmente presentes, con su posición, orientación y huella originales. El detalle HD puede interpretar lo ambiguo de los píxeles, sin inventar obstáculos, accidentes, objetos o sombras ni rediseñar el mapa. IDs, coordenadas, colisiones y reglas nativas permanecen intactos.

Antes de producir cada fragmento autorizado, contrastar sus referencias nativas y los tiles vecinos necesarios; después revisar el montaje en su disposición real junto al original, además de repetición y legibilidad con actores HD. Respetar uniones, capas, transparencias, sombras existentes y estados/animaciones donde proceda. Documentar cualquier ambigüedad y someter una interpretación que cambie la lectura del lugar a Miguel antes de extenderla. Referencias comerciales y comparaciones que las incluyan permanecen privadas.

La muestra de hierba0 ya preparada demuestra acabado y contraste estático; **no acredita aún fidelidad de un fragmento completo ni aceptación del mapa**. Su revisión pendiente debe aplicar este criterio; no basta con que una textura genérica resulte agradable. No se regenera arte ni se activa terreno por esta actualización documental.

## Puerta 1: auditoría focalizada (06-12-2026)

**PASS diagnóstico; sin integración HD ni aceptación visual.** Source sigue cualificado en `7c492c98`; no se altera el cargador, la cámara, la simulación ni el viewport. La autorización estratégica de Miguel permite esta auditoría y después una única muestra estilo C para su revisión. No equivale a producción de un escenario completo.

### Fragmento real elegido

Una captura estable del replay público M1P2 contiene 414 órdenes de tile, 89 IDs distintos y un atlas Amiga de 51.072 bytes (399 tiles completos). Banco SHA-256 `93ee8e723700168f3093f480552e432b777769bf2df1f02d9abcedd4a093ad6d`. Se elige **solo el tile 0 de hierba baja**, 16×16 lógicos, presente 41 veces: permite valorar color, detalle, repetición y legibilidad de los soldados sin introducir caminos, agua, árboles ni obstáculos nuevos.

El binario y las imágenes nativas permanecen en la carpeta privada `terrain-pilot-audit-v1`, fuera de GitHub. `build_terrain_native_probe.py` genera una copia diagnóstica de WindowHD; no modifica Source. `inspect_terrain_native.py` decodifica referencias canónicas y la superficie efectiva. `check_terrain_native_snapshot.cpp` compara esta última con **RasterizeTerrain real**: 414 órdenes / 128.128 índices iguales. La primera comprobación del validador era demasiado restrictiva con las columnas extra; se corrigió para comprobar direcciones lineales nativas, sin tocar el motor.

El replay diagnóstico conserva **1.546 estados canónicos de la referencia fijada**. No acredita terreno HD, campaña, CD32 comercial ni rendimiento GPU. No se repite H3 completo/CI de Source intacto.

Reproducción: generar un proyecto nuevo con `build_terrain_native_probe.py --project <privado/proyecto> --headers <headers existentes>`, configurar y compilar con SDL3 y las recetas de DESARROLLO. El proyecto incluye `native_probe` y `terrain_check`. Ejecutar el mismo replay M1P2 con las opciones del piloto A/B, `OPENFODDER_TERRAIN_NATIVE_OUT=<privado/captura>` y paleta estable; la carpeta debe existir. Decodificar con `inspect_terrain_native.py --snapshot <captura/terrain-snapshot.json> --output <privado/decodificacion-nueva>`. Comparar con `terrain_check <captura> <decodificacion/summary.json>`. No subir ninguno de estos originales a GitHub.

### Contrato que condiciona la futura integración

- **H4, geometría:** `PrepareTerrain` conserva IDs, offsets de cámara y filas/columnas extra. Tile Amiga: 4 planos, 128 bytes, 16×16. Ancla nativa de cada orden `(x,y)`, recortes `startX/startY`; sin desplazar geometría lógica ni sustituir IDs del mapa.
- **Recorte Amiga:** la primera fila parcial avanza los planos por las filas consumidas; el destino X conserva `tile.x+x`. Hay columnas extra que cruzan una línea del backing store. Son comportamientos originales comprobados, no errores que corregir para facilitar el arte. La muestra canónica usa un tile entero; por sí sola no acredita esos recortes.
- **H6, orden:** `Graphics_Amiga::MapTiles_Draw` hace clear, registra terreno, rasteriza y Save en su punto original. `MissionLayerSequence` conserva destinos y secuencia; no ordenar por etiquetas. El compositor detecta escrituras de cero/igual color con dos sentinelas y conserva Save/Restore. El futuro suelo HD debe entrar en ese turno, antes de actores/objetos/sombras, con los mismos recortes y recuperación; nunca sobre una captura clásica final.
- **Sombras:** el tile elegido es textura de hierba; no tiene comando independiente, dueño, altura ni sombra de personaje. No añadir una sombra inventada. Las sombras independientes de actores/objetos siguen en sus órdenes nativas; las superficies oscuras de otros IDs pueden contener detalles embebidos y no quedan auditadas por este único tile. La auditoría global de objetos/aéreos permanece pendiente.
- **H5, transformación:** `ScreenTransform` ya describe origen/destino y ratón inverso. No demuestra independencia para 16:9. `Sprite_PrepareLegacyFrame` sigue publicando `mWasDrawn` según visibilidad en el punto lógico original. Futuras presentaciones interpoladas no pueden modificarlo ni alterar RNG, reloj, facing o 0/1/N presentaciones.
- **H7, alcance:** una textura no moderniza todo el mapa. Nuevos bordes, agua animada, obstáculos y transiciones exigen contratos y decisiones posteriores; no deducir cobertura de 89 IDs por haberlos localizado.

### Muestra siguiente y memoria

Una única textura opaca y repetible de hierba, estilo **C — Pintado moderado**, mismo carácter verde oliva del terreno y lectura coherente con C01. Sin relieve geométrico, objetos ni sombras nuevas. Maestro conservado; derivados previstos 128×128 (8×) y 192×192 (12×), origen (0,0), cobertura completa. La comprobación de contraste utilizará soldados ya aprobados, sin generar personajes nuevos. Revisión **estática de arte**, no una captura del juego ni aceptación jugable. Miguel debe aprobarla antes de ampliar terreno/integrar.

Coste RGBA calculado de un tile: **65.536 bytes a8× / 147.456 bytes a12×**; cuatro tiles distintos a12× serían589.824bytes. Son cálculos de activos, no medidas de RAM total ni VRAM. Los489activos actuales requieren60.854.400bytes a12×; este primer tile no justifica elevar el preflight actual de64MiB de personajes ni mezclar ambos contadores.

Para la futura integración, atlas indexado por banco/ID y densidad, reutilizado por escena/bioma; sin duplicar textura por aparición del tile ni precargar campaña. Evaluar base densa/atlas frente al coste de celdas HD dispersas y copias Save/Restore, sin diseñar ahora un sistema general. Medir RAM total, transitorios/decodificación, texturas SDL y GPU por separado, picos, carga y p95/p99. Objetivos exploratorios aprobados: compatibilidad8GB/2GB, hasta1GiB de activos CPU/~512MiB GPU; alto2GiB/~1GiB. No reservas ni garantías. Mantener opciones bajas, preflight seguro y recuperación clásica; no basta subir una constante.

## Orden operativo

1. `PILOTO.TERRENO.M1P2.AUD`: **COMPLETADO técnico**, evidencia adjunta.
2. `PILOTO.TERRENO.M1P2.SAMPLE`: **AUTORIZADO**, una muestra y contraste; detener para valoración artística de Miguel.
3. `E3.CONTINUITY.M1P3`: **AUTORIZADO expresamente por Miguel** al responder la consulta previa, usando actores/efectos existentes, sin arte nuevo, simulación ni relajar validaciones. Pendiente de activar como tarea única tras llevar la muestra a revisión; no se ejecuta en paralelo. Se parte del diagnóstico publicado, no de admitir solo un hash.
4. Integración de terreno y contrato/medidas de cámara: **PROPUESTO / condicionado** a aprobación de muestra y a las puertas del plan. Scroll60Hz y16:9 siguen sin activación automática.

## Puerta 2: muestra preparada (06-12-2026)

Una generación ImageGen, sin correcciones posteriores del maestro:1254×1254RGB, SHA-256 `980726284e08c95ad200896703a7f783c207f776618d5825a615642c7e3bf5bb`. Referencia de estilo:C01, sin imagen nativa comercial como entrada. [Muestra y prompt](../../assets/modernization/terrain-grass-000-v1/README.md); [manifiesto](../../assets/modernization/terrain-grass-000-v1/manifest.json).

**PASS técnico**: dos derivados opacos128×128/192×192,65.536/147.456bytes RGBA; PNG decodificado idéntico aRGBA por exportador independiente. Maestro íntegro, sin recorte/espejado/corrección de bordes. SHA-256 RGBA8× `42389e17e46513ea9c46ecb20211973587643032a1120e88cfdc49276c54fd56`,12× `d55fc0cc310f62c4367d19a8927ad4ac3644ad178307caae43f1abc4d1b3cb44`. La reproducción del exportador C++ contra los mismos maestros produjo bytes idénticos. No se repiten pruebas de juego de Source intacto.

La lámina muestra repetición3×3 a12× y contraste con dos cuerpos y sombras existentes, verificados por hash; no es captura de motor ni prueba de oclusión. MAE RGB de uniones12×:2,319horizontal/3,314vertical; vecinos internos2,813/2,854. Métrica descriptiva, sin umbral de aceptación artística. La repetición y color deben valorarse visualmente.

**PENDIENTE: revisión de Miguel.** No hay bindings, suelo HD efectivo, ejecutable o cambiosSource/CMake/presupuesto. Siguiente tarea única `PILOTO.TERRENO.M1P2.SAMPLE.REVIEW`: valorar la muestra antes de integrar/ampliar. `E3.CONTINUITY.M1P3` está autorizado y en cola, sin trabajo paralelo; no necesita una segunda autorización. Después se podrá activar como bloque único usando el diagnóstico ya publicado. Scroll/16:9 mantienen sus puertas de independencia lógica y medición. Fase B y producción masiva siguen sin autorización.
