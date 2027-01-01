# Revisión del fragmento de terreno CD32 M1P1

**PASS técnico y valoración visual favorable acotada de Miguel (14-12-2026).** CI 5/5 del commit `23e7208d`, Source `5fb52c2f6fe3069c4480928b150c919c6430f071`; H3 Windows/Linux y ocho controles CD32 pasan. La valoración favorable del piloto de personajes con suelo clásico permite este fragmento mínimo ya autorizado. La aceptación de esta casilla procede del comentario de Miguel; las pruebas técnicas no la sustituyen.

Se reutiliza la hierba existente a 8×/12× en **una única casilla del mapa original**, coordenadas (10, 2), de 16×16 lógicos. Está en la parte superior del claro, por encima de la vegetación central. Conserva su posición y sus vecinos; no sustituye todas las apariciones del tile 0. Personajes y efectos usan el candidato CD32 ya probado.

El lanzador previsto es `PROBAR_CD32_TERRENO_M1P1.cmd`, en la raíz permanente indicada por `OPENFODDER_DEV_ROOT`. Está preparado por separado; preflight híbrido 8×/12× y clásico PASS. El piloto anterior `PROBAR_CD32_M1P1.cmd` conserva personajes HD y terreno clásico para comparar; el control completamente clásico sigue disponible. Ventana maximizable y sonido desactivado, como en la revisión anterior.

## Valoración de Miguel y variedad futura

Miguel ha visto la casilla junto al terreno clásico y la considera adecuada como **hierba baja y poco frondosa**, con aspecto liso de césped cuidado, siempre que exista variedad. La superficie futura debe combinar densidades y alturas aparentes de vegetación distintas, según lo que represente cada zona original. Esta muestra no define el acabado de todo el terreno.

Conservar las posiciones, proporciones, transiciones y lectura del mapa original. La vegetación más alta o densa no se añade aleatoriamente ni se convierte en nuevos obstáculos, sombras o cambios de colisión; las operaciones independientes de vegetación conservan su orden y oclusión. Este criterio no abre producción de variantes ni exige rehacer la casilla aceptada.

Se cierra el hito mínimo autorizado. La respuesta no detalla cada caso de movimiento, pausa, sombra u oclusión de la lista siguiente: no declararlos comprobados individualmente ni extrapolar a una misión completa. [Comentario y alcance](evidence/cd32-terrain-user-review-20261214.json).

## Casos de prueba y límites de observación

1. Abrir el nuevo lanzador y maximizar. Comparar color, detalle y unión de la casilla de hierba con el suelo original y sus vecinos.
2. Pasar por esa zona con los dos soldados; comprobar legibilidad, sombras y que la vegetación u otros dibujos los tapen en su orden correcto.
3. Moverse, disparar, pausar y volver al juego. Comunicar cualquier salto, borde, desplazamiento o recuperación clásica inesperada, junto con lo que ocurría.
4. Cerrar al terminar **esta primera fase**. La campaña original se conserva completa y no existe una barrera automática que impida avanzar: fases posteriores siguen fuera de esta revisión.

Solicitar solo una valoración concreta: fidelidad de la hierba al original, unión con sus vecinos y lectura con los actores en movimiento. No hace falta aprobar más terreno ni nuevos recursos para probar este fragmento.

## Garantías y límites

La composición procesa clear, tiles y escrituras OR en sus turnos nativos; conserva Save/Restore y la oclusión por escrituras posteriores, incluso de cero o igual color. La identidad incluye edición, campaña, fase, mapa, atlas y casilla. Los fallos de recurso, geometría, presupuesto o SDL mantienen el rechazo y recuperación clásica; no se amplían los límites de memoria ni cambia la simulación.

La primera fila parcialmente recortada del tile tiene un recorrido nativo de planos distinto: en ese caso se mantiene el dibujo clásico válido de esa casilla. Un mapa modificado cuya identidad no esté cualificada provoca recuperación segura; no se atribuye cobertura a variantes de destrucción no probadas. Los intervalos iniciales sin cuerpos siguen clásicos. Estas limitaciones deben distinguirse de un defecto nuevo.

Evidencia: [contrato real](evidence/cd32-terrain-contract-v1.json), [cualificación local](evidence/cd32-terrain-local-qualification-v1.json), [CI 5/5](evidence/cd32-terrain-ci-v1.json) y [preflight](evidence/cd32-terrain-review-v1.json). El PASS técnico se mantiene separado de la valoración favorable acotada de Miguel.

## Reproducción técnica y recuperación

Usar la raíz permanente y los compiladores de [DESARROLLO](DESARROLLO.md#entorno-local-persistente-y-recuperación). `extend_cd32_terrain_probe.py` añade la captura única a una copia diagnóstica existente; `prepare_cd32_terrain_contract.py` fija la casilla desde esa captura real. El binario anterior debe conservarse antes de recompilar. Atlas, mapa y comparaciones nativas permanecen privados.

`prepare_cd32_terrain_candidate.py --base <candidato-actores/8x-o-12x> --art assets/modernization/terrain-grass-000-v1 --out <copia-nueva>` verifica y copia los recursos existentes sin alterar el candidato de personajes. Compilar `validate_cd32_terrain.cpp` con includes de `Source` y los headers de arte ya generados, siguiendo las variantes de sanitizadores documentadas; ejecutar con `<candidato> <captura-terreno>`. Su tercer argumento opcional exporta una comparación privada PPM del compositor y los vecinos inmediatos; es un diagnóstico sin actores, no una captura jugable.

Ejecutar `check_cd32_pilot_runtime.py` con `--terrain-fragment --alternate-mouse` y los mismos datos, fixture y referencia CD32 privados del piloto: 8×N1, 12×N0/N1/N5 por plataforma. Deben conservarse los resultados anteriores; los abortos por agotamiento de entrada siguen sin victoria de misión. Mantener H3 y referencias fijadas sin cambios.

`prepare_cd32_terrain_review.py --dev-root <raíz-permanente> --ci-evidence <evidencia-CI>` requiere los ocho controles y cinco ejecuciones CI satisfactorias antes de crear su copia independiente. Después comprobar modos híbrido 8×/12× y clásico con `-Comprobar`. El piloto anterior y su recuperación permanecen disponibles; no sobrescribirlos al corregir el nuevo.
