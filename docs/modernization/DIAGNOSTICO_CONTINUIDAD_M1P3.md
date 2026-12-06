# Continuidad HD al cambiar de escena — diagnóstico acotado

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
