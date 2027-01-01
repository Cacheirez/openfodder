# SCR60 — incidencias de la valoración de Miguel, 19-12-2026

Miguel observa tirones de scroll, pérdida de autofire derecho y un mapa que
identifica como demo. **La revisión no está aceptada.** Se reabre el trabajo de
corrección dentro de SCR60, sin nuevo hito, arte, 16:9 ni ampliación de campaña.
Motor observado `5493f8f7`, Source `12b0f41581d1f54632a3d05d712b1961e6c8f316`.
La CI5/5 y H3 anteriores conservan su resultado técnico; no prueban estos
comportamientos interactivos ni la suavidad percibida.

**Confirmación posterior de Miguel:** «sí, era el mapa Bridge Over the river
pie». Era la M2P1 prevista; la duda sobre la fase queda resuelta. Los archivos
inspeccionados son los originales CD32. Se mantiene M2P1 y se hace explícita su
identidad en el lanzador y en la traza; no cambiar de mapa por esta incidencia.
[Corrector de autofire y observador](SCR60_INPUT_HOLD_Y_LOGS.md).

## Resultado de la auditoría

- **Autofire: defecto identificado.** `Mouse_Cursor_Handle` pasa a
  `MapMissionMouse` el token del último evento; con botón quieto ese evento no se
  renueva. Al caducar, el adaptador bloquea la pulsación hasta soltar. Además,
  `ReprojectMissionVisualMouse` rechaza el token caducado y puede solicitar
  recuperación nativa. El bloqueo interrumpe el fuego mantenido nativo. Haberlo
  documentado como límite no lo hace aceptable para el producto.
- **Tirones: observación humana registrada, causa todavía no demostrada.** La
  sesión cerrada a las15:54 locales contiene53vidas del consumidor,
  3.105observaciones/3.576publicaciones visuales,992extras y cero fallos o
  indisponibilidades contabilizados. Una reconstrucción del consumidor no se
  cuenta necesariamente como fallo; cero fallos no demuestra continuidad.
  No hay marcas temporales por publicación ni motivos de reset: no se pueden
  reconstruir FPS, congelaciones o correlación con entrada desde este registro.
- **Mapa: los datos inspeccionados son CD32.** Solo hay `Amiga_CD` y `Plus`
  (dependencia ya usada por el piloto). La campaña es `Cannon Fodder`, argumentos
  M2P1, `mapm2`, «Bridge over the River Pie». Ambos archivos coinciden byte a byte
  con el piloto CD32 anterior y con las identidades nativas de retail del motor:
  MD5map`BFD5C98299D6BCAD35C05EDCC21E2B6A`,
  sprites`85E5488C763E1F27F03BA5222EA6B0ED`; diferentes de las demos.
  El piloto anterior arrancaba M1P1/`mapm1`, «It's a Jungle Out There».
  Esto verifica datos/configuración, **no una traza de apertura efectiva del
  mapa en ejecución**. Confirmación del mapa que vio Miguel pendiente; no
  desestimar su observación ni cambiar de mapa a ciegas.

## Análisis reproducible de logs

`tools/modernization/analyze_scr60_scroll.py` analiza fuera del juego un
`engine.log` normal y/o `cost.csv`+`events.csv` del observador privado existente.
No arranca el juego, no instala herramientas ni modifica Source/datos/partidas.
No sobrescribe evidencias; emite solo métricas y hashes, sin rutas privadas.

```powershell
python tools/modernization/analyze_scr60_scroll.py --engine-log <engine.log> --out <informe-nuevo.json>
python tools/modernization/analyze_scr60_scroll.py --probe <directorio-observador> --out <informe-nuevo.json>
```

Separa intervalos temporales de los que atraviesan pausa o cambio de epoch;
informa p50/p95/p99/máximo, huecos>33,33/>50ms, cámara planeada igual/distinta y
coste de captura/composición/raster/SDL/presentación/edad visual. No confunde
publicaciones temporales con todas las llamadas de presentación. Rechaza tiempo
invertido, filas inválidas/no finitas y publicaciones sin epoch correlacionado.

Control Windows12×v5 ya existente:265publicaciones,259intervalos activos,
p50=16,7127ms/p95=19,98874ms/p99=20,649612ms/máximo20,7865ms;
5intervalos de ciclo de vida aparte, máximo515,5499ms;132cambios de cámara
planeada/127iguales. **Es una ejecución diagnóstica anterior, no la sesión de
Miguel.** Ningún resultado acredita suavidad aceptada, FPS de monitor ni píxeles
distintos. El observador agrega coste y el log antiguo no distingue escenas.

Validación del analizador:6tests de límites de evidencia PASS y lectura del
control real anterior PASS. Registro de Miguel: huella
`af5ea8c41cdaa0639cfa35f54b574004f2faba0709db43622b3a451ebe07a7d5`.
Informes completos/raw privados en `build/scr60/review-feedback-20261219-*`.

## Captura necesaria para evaluar scroll jugando

La siguiente captura debe ser **interactiva**, sin inyectar eventos, pausa,
órdenes ni salida programada. Reutilizar la instrumentación y SDK disponibles;
no ampliar infraestructura. Registrar con reloj monótono por publicación:

1. Identidad de binario/configuración/renderer, edición y mapa efectivamente
   cargados con huellas; escena, epoch, productor, endpoints y razón de reset.
2. Inicio/fin de presentación, deadline, cámara lógica y realmente usada en
   raster, alfa, desplazamiento cuantizado y edad del estado mostrado; incluir
   presentación nativa para no llamar congelación a un retorno legítimo.
3. Coste de stage/composición/raster/subida/draw/present, pausas, resize/F11 y
   fallos/recuperación; entrada derecha down/hold/up/admit/reject con motivo,
   token y edad. No registrar pulsaciones de otras aplicaciones.

Preferir un buffer acotado y volcado al cerrar, contar pérdidas/saturación y
medir su sobrecoste; no hacer flush de varias líneas por frame en el camino
crítico. El retorno de SDL no mide scanout. Comparar scroll/nativo a igual
mapa, escala/densidad/renderer y recorrido, separando inicio/pausa/resize de
movimiento estable. No declarar PASS visual mediante umbrales automáticos.

## Orden de corrección

1. **SCR60.INPUT.HOLD — AUTORIZADO:** restaurar fuego mantenido mediante una
   muestra física nueva vinculada a la imagen realmente presentada, solo para
   una pulsación derecha previamente admitida. No rejuvenecer el clic inicial,
   autoapuntar, sintetizar botones/órdenes ni cambiar la cadencia nativa.
   Conservar rechazo de clic inicial caducado, bandas, foco, escena/epoch y
   pulsaciones ambiguas. Verificar sostener quieto/moviendo cámara, soltar,
   pausa/F11, acordes y equivalencia nativa pertinente antes de entregar.
2. **SCR60.SCROLL.TRACE — AUTORIZADO dentro de la corrección:** implementar la
   captura interactiva anterior y cualificar su coste; analizar una nueva sesión
   comparable. El analizador entregado es el primer componente, no una captura
   retroactiva ni el diagnóstico completo del tirón.
3. **SCR60.REVIEW.MIGUEL — AUTORIZADO tras puertas técnicas:** nueva copia
   independiente CD32 inequívoca y revisión de scroll/autofire/mapa/audio.
   Hitos posteriores, B, 16:9 y arte nuevo siguen sin autorización.

La siguiente tarea única es **SCR60.INPUT.HOLD**. El piloto H4 anterior permanece
como recuperación. No entregar el candidato actual como corrección aceptada.
