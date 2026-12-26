# Continuidad HD al cambiar de escena — diagnóstico acotado

**Estado posterior07-12:**candidato nuevo cualificado y piloto separado preparado; [revisión y comando](REVISION_CONTINUIDAD_M1P3.md), [pruebas](evidence/m1p3-continuity-integration-v1.json). M1P3:5127publicaciones/0pendientes frente a5127interrupciones/70.249pendientes del control anterior,1710estados originales intactos; revisión deMiguel PENDIENTE. Source/arte/ejecutable anteriores intactos. El diagnóstico histórico siguiente explica el origen y no representa el estado del candidato nuevo.

## Actualización 07-12 — inventario autorizado completado

Miguel autorizó «Sí, continuidad HD deM1P3» y, tras la muestra de terreno y su criterio de fidelidad, «ok, continúa». Se activa este bloque acotado, sin arte nuevo ni cambios de simulación. La muestra de terreno queda como referencia estática; no equivale a aceptación de un mapa integrado.

El diagnóstico inicial de un banco era insuficiente para un candidato: el censo antes del primer rechazo encuentra **229 metadatos de comandos y dos bancos Amiga**, segmento0 `3e0bf6247b71ccbbf9ab4a48104a8d680db60b1ff001227a624a39f99166e7c9` (53.760bytes/layout336) y segmento1 `8e20d6f4c1135341a8215fa7fbcb0709ab9a614d4673bd51033ea4d905f62476` (40.960bytes/layout256). Son recursos retenidos por el motor del replay público de M1P3, con SHA y extensiones nativas completos comprobados. Ninguno está admitido por el candidato actual. No extrapolar a otras fases o versiones comerciales.

Observados:61metadatos de protagonista,63enemigos,2sombras propias,6sombras enemigas y97asociados/efectos clásicos. No son cantidades de actores distintos ni garantía de todas las posibilidades de la fase. Cero discrepancias entre geometría/segmento/offset/paleta/rol capturados y sus contratos fuente. Se examinan510slots de los catálogos existentes sobre esos bancos:170protagonista/asociados y340enemigos/sombras,441firmas nuevas,69ya conocidas. No cambia la clasificación vacía/no-write de los slots con arte/contratos de invisibilidad.

Los patrones nativos no son idénticos: hay137máscaras distintas en el segmento0 de protagonistas y241en enemigos. No tratarlo como un mero cambio de color ni deducir intercambiabilidad a partir del hash. La futura reutilización mantiene las identidades de estado/dirección/frame elegidas por las mismas tablas fuente, sus dimensiones y anclas, con comprobación semántica y de composición; no cambia el arte para perseguir píxeles de cada banco. Las representaciones nativas conservadas para inspección permanecen privadas.

**PASS de inventario y origen**, no de continuidadHD: replay1710estados canónicos idénticos a referencia; resolver/candidato originales siguen rechazando los recursos. [Evidencia](evidence/m1p3-scene-inventory-v1.json). `build_scene_native_probe.py` instrumenta una copia privada antes de la resolución individual, de modo que un rechazo temprano no oculte el resto de la escena. `audit_m1p3_scene.py` comprueba hashes, contratos y firmas, sin modificar catálogos ni publicar rasters/paletas.

Siguiente tarea única autorizada: candidato privado aislado con recursos/firmas explícitos y arte existente; después composición, rechazo/corrupción y replays pertinentes Windows/Linux, conservando el candidato anterior. Solo se entregará piloto tras cualificación técnica; aceptación jugando de Miguel pendiente. Las secciones siguientes conservan el diagnóstico histórico previo a la autorización.

Miguel valora favorablemente A/B («está bien, sigue como consideres») y entrega la sesión `impactos-variantes-snapshots-20261206-154031`. El efecto cumple su revisión en el alcance observado:43impactos,25A/18B,516presentacionesHD y ningún cambio de variante dentro de un impacto. Esto no acredita una sesión completa sin recuperación:9186composiciones publicadas,148interrumpidas y981comandos pendientes de resolver.

Tras cambiar de escena aparece `ordered-invalid-resource`. Las exportaciones contienen un segundo atlas Amiga segmento0, SHA256 `3e0bf6247b71ccbbf9ab4a48104a8d680db60b1ff001227a624a39f99166e7c9`, que no está en la lista de recursos del candidato. Mide53.760bytes, formato Amiga4planos/layout336. Su hash y sus bytes coinciden con referencias nativas antiguas de marcha, apuntado y granadas; no es una creación de A/B.

El catálogo actual no admite ese banco ni sus24poses capturadas. Al comparar el segmento0 completo del catálogo de protagonistas se obtienen158firmas diferentes y5iguales, sin errores de límites. Por tanto **añadir solo el hash no sería una corrección suficiente ni segura**. La validación también exige firmas de cada pose y semántica correcta; deben conservarse ambas barreras.

## Reproducción y control

Se ejecuta M1P3 con el piloto actualA/B (Source7c492c98) y el anterior de soloA (Source0488194d), sin tocar sus candidatos, usando el mismo paquete público `replay-data`, SDLdummy/software, catálogo/híbrido12× y `OPENFODDER_TEST_FIRST_PHASE=1`. Argumentos:

```text
--appveyor --unit-test --nosound --window --alternate-mouse --campaign "Amiga The One" --mission 1 --phase 3 --skipbriefing
```

Cada ejecución conserva sus propios logs, snapshots y trazas en la carpeta privada `continuity-bank-audit-v1/current` o `previous`. Las opciones de captura/composición son las del lanzador correspondiente; únicamente se cambia misión/fase, se activa el modo de prueba y se fija SDLdummy. El control previo mantiene variantes apagadas.

Resultados de ambos controles:

- El único banco de marcha retenido es exactamente3e0bf624…99166e7c9.
-5127composiciones interrumpidas y70.249comandos sin resolver; ningún resultadoHD publicado en esta fase.
- Los5127registros de resultado son idénticos al excluir únicamente el contador local de intento.
-1710estados canónicos de M1P3 coinciden con la referencia clásica en ambos ejecutables.

Esto demuestra un límite gráfico heredado, anterior a A/B. El log interactivo no etiqueta explícitamente la nueva fase: la coincidencia del atlas con el controlM1P3 apoya esa atribución, pero se conserva esa limitación de contexto. Las protecciones llevan a la ruta clásica; no se han relajado para mantener HD.

La herramienta `audit_scene_bank.py` reproduce la comparación estática y de los controles ya conservados mediante `--snapshots`, `--candidate`, `--controls` y `--out`. No escribe bancos, paletas ni imágenes originales en el informe público. [Evidencia](evidence/continuity-bank-audit-v1.json).

## Bloque siguiente propuesto

Extender de forma explícita la continuidad cualificada a M1P3, solo para actores y efectos ya modernizados. Primero inventariar todos los bancos/comandos implicados y verificar procedencia, límites, firmas, estados, sombras y compatibilidad semántica con el arte existente. Después preparar un candidato nuevo, conservando el anterior y sin admitir recursos desconocidos por semejanza. Validar composición real, corrupción/rechazo, oclusiones/recortes, variantes y equivalencia lógica antes de entregar un piloto nuevo.

Resultado esperado:eliminar las recuperaciones por recursos no cualificados de esa fase, manteniendo el dibujo clásico válido de elementos aún fuera del alcanceHD y la recuperación segura ante errores reales. No supone modernizar todas las entidades de M1P3 ni toda la campaña.

No se ha aplicado una corrección de producción. La ampliación de cobertura requiere decisión expresa en el control operativo. No se autoriza por este diagnóstico arte nuevo, familias nuevas, faseB, scroll ni16:9. El piloto A/B y todos los recursos anteriores permanecen intactos.
