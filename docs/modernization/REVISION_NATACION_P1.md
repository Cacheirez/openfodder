# Revisión jugando — escala de natación

La referencia D2 fue aprobada por Miguel el03-12-2026. Se ha extendido a las
32poses existentes de natación (16aliadas/16enemigas),64derivados a8×/12×.
Los maestros conservan sus píxeles; cambia el encuadre y la exportación para
evitar que las estelas reduzcan al personaje o se deforme su proporción.
Se conserva el apoyo anterior de cada pose. Miguel comprobó y aprobó los tamaños nadando el03-12-2026;
[aceptación y cobertura observada](evidence/swimming-size-acceptance-20261203.json).
No se infiere aceptación del resto del hito.

En PowerShell:

```powershell
& 'C:\Users\migue\.codex\visualizations\2026\11\19\01a1f3ca-14cf-76a1-a9ab-bf2ff6bf17c3\PROBAR_ENEMIGOS_AZULES_NADO_P1.cmd'
```

`-Comprobar` valida los archivos sin abrir partida; `-Modo clasico` permite comparar.
Misma fase existente: Amiga The One, misión1/fase2. El lanzador anterior
`PROBAR_ENEMIGOS_AZULES_P1.cmd` conserva la versión previa para recuperación.

Comprobar al dirigir soldados al agua y cambiar de dirección:

1. Tamaño del casco y torso estable entre direcciones y los dos frames.
2. Continuidad al entrar y salir del agua, manos completas y apoyo del cuerpo.
3. Enemigos azules y aliados verdes coherentes, sin saltos visibles de diseño.

Los registros se llaman `OpenFodder-P1-EnemigosAzulesNado-...`; las capturas,
`enemigos-azules-nado-snapshots-...`. Indicar situación y ruta del registro si se
observa un defecto. No hay un defecto confirmado de muerte en tierra: el registro
anterior resolvía las16poses observadas de daño/caída enHD y Miguel indicó que pudo
equivocarse al verlo. No se ha modificado la muerte por esa sospecha.

## Pruebas y límites

- [Integración y evidencia](evidence/swimming-scale-integration-v1.json): cambian
  solo32descriptores por densidad; los otros441 y ambos catálogos permanecen intactos.
  473activos,59.969.664bytes a12×, dentro de64MiB. Maestros y14archivos de lanzadores
  anteriores comprobados intactos.
- Composición nativa8×/12× WindowsASan/UBSan y LinuxASan/UBSan/LSan PASS;
  104testsPython PASS. Las12poses de manifiesto heredado se reconstruyeron antes
  de corregirlas y sus24RGBA originales se reprodujeron byte a byte.
- ReplayM1P2 Windows/Linux:1546estados lógicos y4635publicacionesHD por sistema,
  iguales a la referencia;339publicaciones de natación enemiga, cero clásicos y
  cero faltantes en esos estados. No se ejercita natación aliada en ese replay automático. La partida manual154124
  posterior sí registra2760presentaciones aliadas y1836enemigas acuáticasHD, sin
  keep/missing acuáticos observados; Miguel aprueba sus tamaños. No se atribuye
  retroactivamente esa cobertura al replay automático.
- El ejecutable es exactamente el anterior, SHA-256
  `e3029320f31aae51259e3acd3709c63ac97edf034d73753d6f42d1304b8b46ab`.
  Source sigue idéntico a`a192e5c2`; se conservan H3completo yCIWindows/Linux del
  mismo código, verificados en47393af6. No se recompiló el motor ni se repitieron
  esas pruebas válidas. Las nuevas ejecuciones automáticas se registran aparte;
  no se les atribuye PASS mientras sigan pendientes.
- 4B/F0PC+Amiga sigue como excepción clásica auditada. GuardiaDC,lanzacohetes36y
  líder106 no aparecen enM1P2; esa limitación no ha cambiado.

Revisión privada dentro del hito vigente. Sin faseB, familias o escenarios nuevos,
scroll ni16:9. Los tamaños de natación están aceptados por Miguel; esta decisión no acredita
los demás aspectos visuales/jugables del hito.
