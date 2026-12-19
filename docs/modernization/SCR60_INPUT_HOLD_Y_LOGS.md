# SCR60 — autofire derecho y captura interactiva de scroll

19-12-2026. **Corrector y observador cualificados técnicamente; CI pertinente PASS y
revisión de Miguel reabierta. Copia v2/lanzadores HABILITADOS.** Motor`42b0f264`, procedencia`c618c3fd`,
Source`deaf07e3fc8e6cd88e68d2c29754ec4f0795b0f1`.
[Incidencias y auditoría](SCR60_REVISION_20261219.md).

## Autofire

El token del último evento de ratón caducaba con derecho mantenido sin moverlo;
el adaptador bloqueaba el botón hasta soltar. Era una regresión del control,
aunque las pruebas de replay y selección hubieran pasado.

El corrector toma **una muestra física en el Cycle nativo existente**, en el
hilo SDL, con posición/botones e imagen realmente confirmada. La guarda bajo el
mutex de metadatos de pantalla. Solo una pulsación derecha previamente admitida
en el mundo puede continuar con esas muestras: no se rejuvenece ni modifica el
evento original. Se admite también el inicio sobre una imagen nativa ajustada
antes de disponer de par temporal. La inversa sigue vinculada a la muestra usada.

Una muestra no admite un down rechazado; se comprueban botones sin acorde,
foco, escena, epoch, publicación, vigencia y límites de ventana/mundo. Soltar,
nuevos botones, salir o cambiar de foco invalida la continuidad. No se crean
eventos, toggles, órdenes, ticks ni audio extra. Selección izquierda, apuntado
al suelo, cooldown/disparo nativo, RNG, visibilidad, `mWasDrawn`, frame/dirección
y modo clásico permanecen bajo sus contratos anteriores. Los normalizadores
de equivalencia solo retiran los literales del adaptador comprobado.

Pruebas locales:

- WindowsASan/UBSan y LinuxASan/UBSan/LSan:27.500casos de selección nativa,
  180despachos sucesivos de apuntado derecho iguales a la rama nativa con evento
  original expirado e intacto; ocho rechazos de muestras, pérdida de foco y no
  readmisión de down rechazado. Inicio nativo→temporal comprobado. No es un
  contador de balas ni aceptación de autofire jugando.
- Métodos reales Window/SDL y eventos:544.000coordenadas,864casos de ventana/
  GUI/F11/imagen,40casos evento/token/botón, bandas y ocho condiciones de muestreo
  físico/lifecycle. WindowsASan y LinuxASan/UBSan PASS. Reloj lógico:184.320
  transiciones Linux PASS.118tests Python PASS.
- Binario canónico Windows, audio Amiga activo(dummy):0/1/5/irregular conservan
  exactamente1.899estados de la referencia CD32 M1P1 existente. El replay termina
  al agotar entrada, no con victoria; no se modifica ni crea una referencia.
  Es control de regresión M1P1, no prueba de victoria ni equivalencia de M2P1.
- Canónico en modo nativo y clásico independiente:1.899estados exactos cada
  uno. Observador nativo:1.899estados exactos/1.901presentaciones SDL sin
  consumidor temporal; el analizador distingue esa cobertura. Un primer comando
  con flags incompatibles fue rechazado por el arnés antes de arrancar; no es
  un fallo del juego ni se relajaron sus guardias. Se conservaron esos directorios
  vacíos y se ejecutaron después las combinaciones OFF válidas en rutas nuevas.
- CI inicial`42b0f264`: fallo de catálogo de procedencia, identificado y
  corregido. Diferencias exactas: dos hashes Fodder.cpp/.hpp y línea527→530;
  todas las plataformas/poses/activos y demás contenido idénticos. Generador
  `--check` y ocho tests del catálogo PASS. **No cambiar H3 para obtener verde.**

## Observador interactivo privado

`build_scr60_scroll_probe.py` deriva una copia del proyecto canónico existente;
modifica solo copias privadas de Window, WindowHD, Mouse y MapRuntime, y añade
`scr60_scroll_trace.hpp`. No edita Source ni instala herramientas. El ejecutable
canónico sigue sin hooks; el diagnóstico se selecciona con `-RegistrarScroll`
o `PROBAR_CD32_SCR60_LOG.cmd`. No hay eventos, pausa ni salida programados.

Registra cada retorno SDL_RenderPresent, incluidos los nativos; confirma escena,
epoch/publicación y resultado de SDL. El consumidor añade endpoint/productor/
estado lógico realmente usado, alfa/cámara del compositor, coste total y edad
visual. Se registran duración de stage, reinicios, la causa «ineligible» frente
a solicitud de entrada nativa, y admisión/rechazo de entrada derecha con token
y uso de muestra física nueva. La caducidad se puede correlacionar con la imagen
de origen si sigue cubierta por el buffer. No es seguimiento de disparos.

El cargador observa edición, nombre de mapa y SHA256 del vector decodificado.
Es una observación después de volver del cargador de recursos nativo;
no certifica por sí sola una escena válida ni coincide necesariamente
con el hash del archivo comprimido. No se vuelcan píxeles ni datos comerciales.
Miguel confirmó que vio «Bridge over the River Pie», la M2P1 CD32 prevista;
queda resuelta la duda de fase. La siguiente captura identificará también la
edición y los bytes observados por el cargador.

Buffer fijo medido:6.818.856bytes Windows/6.818.816Linux, cota8MiB;65.536eventos
y16observaciones de mapa. No hay I/O por frame. Dos escritores sintéticos:
65.536registros únicos conservados/4.464pérdidas contabilizadas, sin sobrescribir;
WindowsASan y LinuxASan/UBSan/LSan PASS. Al cerrar se vuelcan CSV y resumen de
pérdidas/estado de cierre. Cierre abrupto o saturación significa cobertura
parcial, nunca PASS inventado.

El almacenamiento/mutex viven hasta terminar el proceso: el cierre se ejecuta
una sola vez y rechaza escritores tardíos. No se destruye el registrador mientras
otro hilo pueda entrar en él; esto cubre también un `exit()` originado en el
hilo nativo. Pruebas de cierre con dos escritores todavía activos: WindowsASan
y LinuxASan/UBSan/LSan PASS, sin cambiar ni instalar runtimes. El posible tramo
de apagado posterior al cierre queda explícitamente fuera de cobertura.

Observador Windows real en el control CD32 M1P1:1.899estados exactos,
999presentaciones SDL,6.760registros sin pérdidas y dos observaciones
`Amiga_CD/mapm1`. Buffer/CSV/identidades analizados correctamente. Tiempo interno
medido al añadir registros:637.800ns acumulados/máximo700ns. **Medida parcial y
cuantizada del propio registrador**, no sobrecoste completo ni garantía de
fluidez; no incluye toda preparación, hashing de mapa, inicialización o volcado.
El diagnóstico agrega coste y requiere comparación proporcional jugando.

`analyze_scr60_trace.py` correlaciona todas las presentaciones con consumidor,
reinicios y rechazos sin ocultar huecos en la distribución global. Separa
escena/epoch y contexto mundo/pausa/GUI (esquema2), informa percentiles,
huecos>33,33/>50ms, cámara planeada comparable,
edad visual, costes y entrada. Conserva explícitamente muestras de cámara
desconocidas, pérdida de buffer y ausencia de cobertura. Ocho tests de límites
del analizador nuevo y seis del analizador anterior PASS. Rechaza CSV parcial,
duplicación de publicación, cierre fallido o consumidor sin presentación.

No mide scanout ni click-to-photon; variar cámara no demuestra píxeles distintos;
una pausa de cámara puede ser voluntaria y una correlación no prueba causalidad.
La captura real M2P1 con los tirones observados por Miguel sigue PENDIENTE.

## Copia y puerta de revisión

Copia v2 separada: canónicoSHA
`edce3e523de53b5eb8456582a1ce586cfe052c509447d78e995715eb40d23bfb`;
observadorSHA`8afe5e0acc32bed5584b5e3f6c6139bcf28deff5d08d760b92228b669b9a4099`.
Mismo SDL/arte/datos que v1; perfiles/logs nuevos por sesión. La preparación
elimina acreditaciones antiguas heredadas y deja las puertas cerradas hasta
verificar CI y preflights actuales. Seis preflights PASS: scroll12×/8×,
nativo12×, clásico independiente y observador12×/8×. El lanzador muestra CD32
M2P1/mapm2 y su nombre, y guarda hashes de mapa/sprites en la sesión.

El Source canónico actual conserva H3/referencia clásica, piloto H4 aceptado,
datos/arte/partidas y copiaSCR60v1. PR1 borrador sin fusionar y master intacta.
No B,16:9,nuevas familias ni aceptación visual por métricas. [Guía](REVISION_SCR60_CD32.md).

Siguiente única tras la puerta: **Miguel prueba30–60segundos con el lanzador LOG,
cierra normalmente y avisa para analizar la sesión local**. Determinar entonces
las causas de los tirones y corregirlas dentro del alcance autorizado; no dar
por resuelto el scroll por esta corrección de entrada.

## Puerta final de esta corrección

CIc618: WindowsPR, Linuxpush yH6 PASS completos; Source idéntico al candidato
canónico probado. Windowspush cancelado tras60min, interrumpido en el bloque
Amiga que sí pasó en la PR del mismoSHA/misma configuración; no se relanza ni
se aumenta infraestructura. LinuxPR duplicada todavía EN CURSO en la captura
final, sin atribuir PASS. [Evidencia CI](evidence/scr60-review-ci-c618c3fd-20261219.json).
H3 por sistema11fases/11.361estados, dos pasadas, mutaciones y base fijada PASS;
ASan/UBSan/LSan pertinentes PASS (29demosLSan y publicación/pausa). Diagnósticos
TSan completados, sin certificación global nueva del opt-in.

[Evidencia técnica final](evidence/scr60-review-corrections-20261219.json).
Copia v2 habilitada, tres lanzadores instalados y hashes cotejados; preflight
LOG instalado PASS sin abrir el juego. Lanzadores anteriores respaldados y
piloto H4/v1 intactos. **Detener para la captura y valoración de Miguel.**
