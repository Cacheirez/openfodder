# Revisión jugable — Cannon Fodder original CD32 M1P1

**Actualización 13 de diciembre de 2026: cualificación técnica acotada PASS y valoración favorable de Miguel del piloto probado.**
Campaña original «Cannon Fodder», misión 1/fase 1, `mapm1`, «IT'S A JUNGLE OUT THERE».
Personajes y efectos existentes; terreno clásico. No es fase B ni paquete distribuible.

**Corrección13-12:**los CMD usan el Windows PowerShell del sistema, sin depender
de rutas versionadas de Codex ni modificar la política de ejecución. Preflight
híbrido/clásico PASS y ventana híbrida M1P1 abierta realmente; Miguel la cerró
accidentalmente antes de la captura. La revisión jugando sigue pendiente.
[Diagnóstico y pruebas del lanzador](evidence/cd32-launcher-fix-v1.json).

## Cómo probar

En la raíz permanente configurada por `OPENFODDER_DEV_ROOT`:

- Doble clic en `PROBAR_CD32_M1P1.cmd`: híbrido, 12×.
- Doble clic en `PROBAR_CD32_M1P1_CLASICO.cmd`: control clásico independiente.
- Desde esa carpeta, `PROBAR_CD32_M1P1.cmd -Densidad 8` permite comparar 8×.
- `PROBAR_CD32_M1P1.cmd -Comprobar` comprueba archivos y configuración sin abrir el juego.

Cerrar al terminar **la primera fase**; las siguientes fases de la campaña no están
cualificadas por este piloto. Se conserva la campaña original completa, sin
rediseñar el mapa ni cambiar las reglas para limitarla. Sonido desactivado, como
en el ejecutable experimental cualificado. No se han tocado las instalaciones
originales, partidas ni lanzadores anteriores que siguen disponibles.

## Tamaño de ventana

Los dos modos permiten redimensionar y usar el botón cuadrado de **maximizar**
de la barra de título (también doble clic en esa barra). Volver a abrir con el
mismo CMD para aplicar la opción. Se conserva la proporción mediante bandas;
no se amplía el campo lógico ni se activa un viewport 16:9. El ajuste utiliza
la posición absoluta del ratón y la transformación inversa ya existente.

[Pruebas del ajuste](evidence/cd32-resizable-launcher-v1.json). La confirmación
de maximización y la revisión jugando de Miguel siguen pendientes.

## Qué valorar jugando

Proporciones y legibilidad de aliados/enemigos azules sobre el CD32 real; escala
al moverse y disparar; continuidad del mismo actor al cambiar dirección/frame;
orden con árboles, casas, objetos, otros soldados, recortes y sombras. Registrar
si aparece un retorno clásico, un cambio de aspecto o un problema de ratón/HUD.
Cambiar de datos no demuestra por sí mismo que la deuda visual de nieve The One
esté resuelta.

El tamaño de las sombras independientes se prueba por composición sintética;
no se observaron todavía en los controles jugables acotados. Tampoco se infiere
cobertura completa de daño, agua, vuelo, vehículos, CC o guardia CD32. Si aparece
un estado no cualificado, conservar su evidencia y la recuperación segura; no
ampliar firmas para ocultarlo. No se declara aceptación visual global.

## Evidencia técnica y límites

486 activos existentes por densidad, 26.874.368/60.467.328 bytes RGBA en 8×/12×,
dentro del preflight de 64 MiB. Se reconstruyeron desde Git los recursos del
candidato privado perdido, incluyendo azul, tamaños de nado, sombras y efectos;
se omitieron tres descriptores legacy sin referencias activas. No se generó arte.

El contrato CD32 contiene 92 casos acotados: 52 cuerpos, 18 asociados clásicos,
seis sombras independientes sintéticas y 16 efectos. Por densidad/configuración:
554 composiciones y diez rechazos PASS. Windows ASan de MSVC y UBSan de Clang
por separado; Linux ASan/UBSan/LSan. No se afirma sanitización de un juego completo.

Ocho controles de motor conservan exactamente los 1.899 estados lógicos del
clásico privado. Por sistema, 8× y 12× con una presentación publican 1.897
transacciones/9.485 comandos HD; cinco presentaciones publican 9.485/47.425.
Cero presentaciones no publica HD. Los cuerpos aliados/enemigos observados
siempre usan HD: cero keep/missing ni comandos sin resolver. Hay un intervalo
inicial vacío verificado (cinco con N=5), además de los motivos iniciales de
paleta/auditoría registrados. No se ocultan como si toda presentación fuera HD.

Los fixtures terminan por agotamiento de entradas: **no hay PASS de victoria**.
Source, CMake, workflows, referencias H3 y originales permanecen intactos; se
reutiliza la cualificación previa del Source idéntico, sin afirmar una CI nueva.
El preflight de ambos CMD, híbrido 8×/12× y clásico, pasa; la ventana real y la
experiencia visual quedan para Miguel.

[Contratos](evidence/cd32-pilot-contract-v1.json),
[motor y preparación de revisión](evidence/cd32-pilot-runtime-v1.json),
[entorno permanente](evidence/cd32-permanent-environment-v1.json).

## Recuperación y siguiente tarea

Rutas de máquina en la configuración privada de la raíz permanente, fuera de Git.
`private/cd32-review-v1` contiene datos aislados, candidatos y binarios comprobados.
Cada sesión guarda `session.json`, trazas, registros y diagnóstico nativo en
`private/cd32-review-v1/sessions`. Las capturas nativas/JSON **no son screenshots**.
Los constructores y recetas de recuperación permanecen en `environment`; el
censo y sus controles están conservados en `private`.

**Siguiente única: CD32.M1P1.PILOT.REVIEW, valoración de Miguel.** Corregir defectos
reales dentro del alcance si aparecen. Tras esa puerta visual, el fragmento mínimo
de terreno HD fiel a la misma fase ya está autorizado; no solicitar otra vez el
alcance, ni iniciar campaña, familias nuevas, B, scroll o 16:9 por este cierre.

## Valoración recibida el 13 de diciembre

Miguel: «ya lo he probado y funciona todo bien, ¿cómo continuamos?». La puerta
del piloto probado queda satisfecha para continuar con el fragmento mínimo de
terreno ya autorizado; no es aceptación global de campaña/estados no vistos.
La tarea vigente pasa a `CD32.M1P1.TERRAIN.CONTRACT`, según el control operativo.
[Registro](evidence/cd32-pilot-user-review-20261213.json).
