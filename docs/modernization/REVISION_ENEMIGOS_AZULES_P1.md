# Revisión jugando — enemigos azul oscuro

> Versión anterior de escala, conservada para recuperación. Revisión vigente: [natación corregida](REVISION_NATACION_P1.md).

> CI pertinente completada:5/5checks de47393af6 SUCCESS(Windows push/PR,Linux push/PR,H6); el anteriorLinux47000073525tambiénSUCCESS. Candidato preparado para revisión jugando de Miguel, sin aceptación final. [Evidencia](evidence/enemy-blue-ci-complete-v1.json).

La corrección del inventario existente está preparada: 267 poses y 560 derivados,
con el color aprobado por Miguel. **Aceptación visual/jugable pendiente.**
Se conservan el protagonista, sombras, simulación y candidatos anteriores.

Abrir el nuevo lanzador:

```powershell
& 'C:\Users\migue\.codex\visualizations\2026\11\19\01a1f3ca-14cf-76a1-a9ab-bf2ff6bf17c3\PROBAR_ENEMIGOS_AZULES_P1.cmd'
```

Acepta `-Comprobar` para verificar sin abrir partida y `-Modo clasico` para comparar.
Mantiene la fase de prueba existente: Amiga The One, misión 1/fase 2.
El candidato privado es `enemy-blue-review-v1/candidate`; el lanzador comprueba
el binario, SDL, manifiesto y los 473 descriptores antes de ejecutarlo.
Los doce lanzadores anteriores mantienen sus hashes.

Comprobar jugando:

1. Distinguir a los enemigos azul oscuro del pelotón verde a escala de juego.
2. Continuidad del mismo actor al caminar, apuntar, lanzar granadas, recibir daño,
   caer, deslizarse y entrar o salir del agua, cuando esos estados aparezcan.
3. Sombras, pies apoyados, recortes, bordes y oclusiones con varios soldados.
4. Cualquier cambio de comportamiento respecto al clásico. Indicar la situación
   y la ruta del registro o de las capturas que imprime el lanzador.

Los registros nuevos se llaman `OpenFodder-P1-EnemigosAzules-...`; las capturas
privadas, `enemigos-azules-snapshots-...`. Si falla la integridad, conservar el
mensaje y recuperar la prueba anterior con `PROBAR_ENEMIGOS_P1.cmd`.

## Evidencia y límites

- [Integración y pruebas](evidence/enemy-blue-integration-v1.json): alfa exacto,
  contratos y catálogos intactos, 155 contactos de suelo por densidad comprobados.
  Los 16 descriptores de dueño36 por densidad conservan su vínculo de sombra propio
  y comparten los bytes azules cualificados, sin fusionar identidades.
- Windows ASan/UBSan y Linux ASan/UBSan/LSan: 679 contratos por densidad a 8×/12×;
  líder: 51 contactos PC, 51 vacíos Amiga, 408 exclusiones y 102 rechazos de persona.
- Replay M1P2 Windows/Linux: 1.546 estados lógicos intactos, 4.635 publicaciones HD
  y 6.524 apariciones modernas de infantería por sistema; 171 conservaciones del
  marcador vacío 7C/F1, cero cuerpos enemigos clásicos visibles y cero faltantes.
- GuardiaDC, lanzacohetes36 y líder106 no aparecen en ese replay. Su cualificación
  técnica de composición no acredita su aceptación jugando.
- 4B/F0 PC+Amiga sigue clásico por la excepción auditada; no se ha reintentado.
- Candidato 12×: 59.969.664 bytes dentro de 64 MiB. Los cuatro descriptores enemigos
  antiguos de la base congelada siguen sin referencias activas en los catálogos.
- Source y el validador nativo siguen idénticos a `a192e5c2`; se reutilizan sus
  binarios verificados y su H3 completo anterior (11 fases/11.361 estados por
  sistema), Window/A2 y CI. La nueva ejecución M1P2 usa el candidato azul.

El siguiente paso es la valoración de Miguel. El PASS técnico y la aprobación
del color no implican aceptación visual/jugable final. Sin autorización de B,
familias o escenarios nuevos, scroll ni 16:9.
