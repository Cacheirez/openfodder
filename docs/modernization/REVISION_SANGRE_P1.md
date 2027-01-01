# Revisión del sangrado — primera escena

Efecto independiente CF1 tipo23/hoja96, cuatro frames modernos a8×/12×; referencia F0 aprobada provisionalmente por Miguel, pendiente de verla jugando. Se conserva la emisión nativa, posición, altura, orden y reloj lógico. No crea charco persistente ni sombra propia. Los cuerpos heridos ya estaban modernizados.

**Listo para revisión: PASS técnico y CI pertinente Windows/Linux/H6 sobre60680918.** Los cinco checks del código60680918 están aprobados: Windows push/PR, Linux push/PR y H6. No confundir las comprobaciones automáticas con aceptación visual/jugable. [Estado y resultados](evidence/blood-integration-v1.json).

## Prueba local preparada

El lanzador nuevo conserva los enemigos azules y la natación con tamaños aceptados; los lanzadores anteriores permanecen intactos. Recursos privados y ejecutable fuera de GitHub. Este piloto reproduce Amiga The One M1P2; no acredita todavía la versión comercial CD32 ni todos los escenarios.

```powershell
& 'C:\Users\migue\.codex\visualizations\2026\11\19\01a1f3ca-14cf-76a1-a9ab-bf2ff6bf17c3\PROBAR_SANGRE_P1.cmd'
```

Solo verificación de binario, manifiesto, SDL y477activos:

```powershell
& 'C:\Users\migue\.codex\visualizations\2026\11\19\01a1f3ca-14cf-76a1-a9ab-bf2ff6bf17c3\Probar-P1-Sangre.ps1' -Comprobar
```

Comparación clásica: mismo script con `-Modo clasico`. Sin activación opt-in `OPENFODDER_BLOOD_CATALOG=1`, el motor conserva el efecto clásico validado. Recursos inválidos siguen provocando rechazo y recuperación clásica segura; no se reclasifican como ausencia de arte.

## Qué observar

- Agonía del soldado: alternancia del cuerpo y emisiones periódicas de pequeñas gotas; mismo acabado durante los cuatro frames.
- Tamaño y rojo al ritmo real del juego, junto al protagonista y al enemigo azul. Los maestros ampliados no representan el tamaño de pantalla.
- Suelo, recortes, oclusiones y efectos simultáneos. Comprobar también altura en caída si ocurre de forma natural; no alterar la simulación para provocarlo.

El registro nuevo queda en `%TEMP%\OpenFodder-P1-Sangre-*.log`; las referencias nativas, en `sangre-snapshots-*` junto al lanzador. Esas carpetas contienen datos privados y no se publican. El tipo6/bala puede usar la misma hoja nativa: es otro actor, permanece clásico y queda fuera de esta incorporación del sangrado23.

## Cobertura comprobada y límite de campaña

M1P2 pasa en Windows/Linux:1546estados lógicos originales,4635publicacionesHD completas,1791presentaciones de sangre con los cuatro frames y cero keep/missing/recuperaciones de escena. Contratos y composición:8slots y56escenas por densidad/sistema, incluidos altura, recortes y dos efectos simultáneos. WindowsASan/UBSan y LinuxASan/UBSan/LSan PASS.

Las11fases completas mantienen los11361estados de H3 y registran10154presentacionesHD de sangre. La prueba estricta de publicación continua de campaña completa **FAIL**:9116transacciones interrumpidas por recurso inválido y5sin cuerpo. El control con el ejecutable anterior intacto reproduce exactamente esas mismas interrupciones: las líneas de cada transacción tienen SHA idéntico antes/después en Windows y en el nuevo Linux. Es una limitación previa, no resuelta ni reclasificada como falta de arte; la causa concreta dentro de recurso inválido queda sin determinar. Este piloto sigue acotado a la escena de revisión cualificada y no acredita modernización continua de toda la campaña.

## Reproducir la preparación

`audit_blood_contract.py` comprueba ocho contratos y extrae referencias a carpeta privada. `export_blood_art.py` conserva maestros y exporta F1..3 mediante los constructores C++ existentes. `prepare_blood_candidate.py` añade las cuatro poses al candidato anterior; `validate_blood_candidate.cpp` verifica bancos, arte y composición ordenada a ambas densidades. `check_blood_replay.py --first-phase` contrasta M1P2 con la referencia lógica independiente y exige publicación íntegra; la ejecución completa conserva por separado cualquier interrupción. `prepare_blood_review.py` crea este lanzador sin sobrescribir anteriores.
