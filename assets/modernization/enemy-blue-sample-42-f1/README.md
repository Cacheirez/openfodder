# Muestra azul oscuro E01/v2 — 42/F1

Decisión de Miguel de 2 de diciembre de 2026: uniforme enemigo azul oscuro,
con protagonistas congelados. Esta muestra NO está integrada ni cualificada.

`source.png` conserva la salida original de ImageGen. Los originales grises
siguen intactos en `enemy-identity-v2` y `demo-a1-enemy-v2-walk-42-f1`.
`generation.json` registra el prompt. `validation.json` contiene la comparación.

La propuesta mantiene visualmente luces, volumen, barba y detalles rojizos,
pero ImageGen cambia 80.753 píxeles de alfa y pequeñas regiones de piel,
cuero y arma. No satisface una corrección limitada exactamente a ropa/casco.
No se han modificado el registro activo, candidatos ni lanzadores.

`preview-export` contiene derivados 8×/12× construidos con los exportadores
C++ existentes, recorte anterior (103,174,833,1466), caja (4,0,8,14) y
contratos PC/Amiga verificados. Su PASS de exportación no cualifica el arte.
Abrir `comparacion.html` para comparar protagonista, enemigo anterior y azul
a sus tamaños de píxel 128×112 y 192×168, sin ampliación CSS.

Pendiente: elección explícita del método para preservar alfa y zonas
protegidas; se ha propuesto el recoloreado selectivo con máscaras del flujo
previo de C01. No hay aceptación visual/jugable ni entrega azul para jugar.

## Recoloreado selectivo cualificado

Miguel aprobó el tono: «sí, ese color está bien». `selective-v3` conserva
el alfa exacto del maestro y los dos derivados, caja/ancla y regiones
protegidas. Tres pruebas de invariantes PASS; comparación en
`selective-v3/comparison.png`. `selective-v1/v2` son iteraciones descartadas
por solapamientos de máscara, conservadas para trazabilidad. Solo v3 está
cualificada internamente; sigue pendiente la revisión jugando.
