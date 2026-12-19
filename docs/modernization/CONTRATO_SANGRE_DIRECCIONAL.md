# Prototipo autorizado — dos direcciones de sangre

Miguel autoriza05-12 el alcance propuesto: derecha actual e izquierda nueva, variante visual fija por emisión y origen común. El piloto V2 permanece intacto. Este primer contrato es un modelo aislado en `tools/modernization`; **todavía no está conectado al motor ni al compositor**.

## Nacimiento y duración

La elección se realiza una sola vez tras una creación nativa satisfactoria de tipo23/hoja96. Sus entradas son valores lógicos de nacimiento: tick, slot del emisor, slot del efecto y coordenadas nativas. Una mezcla entera fija selecciona derecha/izquierda sin llamadas al RNG del juego, reloj SDL, cámara, densidad, frame o cantidad de repintados. La variante se conserva durante F0..3 y se invalida al reciclar el slot.

`mPresentationGeneration` sirve para comprobar identidad, **su valor no selecciona la dirección**: comparte contador con intervalos y diagnósticos de presentación. La futura integración debe copiar un registro exclusivamente visual y no reutilizar campos lógicos como `mDirection`, `mFaceDirection`, propietario, IA o temporizadores. Tampoco se inferirá el emisor buscando el soldado más próximo.

El nacimiento no cambia las operaciones nativas, incluidos ajustes de XY que algunos llamadores realizan después de crear la sangre. En cada dibujo, el origen se deriva del comando nativo preparado y de su altura nativa actual; no se congela la caída ni se sigue al padre vivo. Se conservan las emisiones, los cuatro frames y sus contadores originales.

## Ancla y espacio de pintura

Cada imagen sigue midiendo16×6unidades. El punto nominal de salida derecho es(3,6). La izquierda se pinta expresamente con raíz(13,6), luz coherente y desplazamientoHD(-10,0). Son coordenadas de presentación relativas al origen nativo sin redondeo del recorte, no nuevos valores de simulación.

| Dirección | Imagen | Raíz local | Desplazamiento HD | Raíz resultante |
| --- | --- | --- | --- | --- |
| Derecha | 16×6 | (3,6) | (0,0) | (3,6) |
| Izquierda | 16×6 | (13,6) | (−10,0) | (3,6) |

La caja pintada derecha V2 ocupa como máximo x3..15,y0..6; la izquierda propuesta x1..13,y0..6 antes del desplazamiento, equivalente a x−9..3,y0..6 en pantalla. El tamaño del chorro queda comparable a ambos lados. Los maestros se conservan; no se refleja ni gira el arte para fabricar la dirección nueva.

## Integración pendiente

El compositor actual exige que el RGBA coincida con la geometría nativa y no ofrece este desplazamiento de cuerpo. La futura extensión debe validar primero recurso/procedencia/raster nativos completos; después aplicar el desplazamiento solo al efecto23 opt-in. Mantendrá elegibilidad nativa, turno de dibujo, transparencia, oclusiones en ambos sentidos, escrituras de cero/igual color, Save/Restore y límites de memoria. El dibujo HD se recorta al backing/viewport con coordenadas con signo y sin ampliar el campo visible lógico. No se reutiliza el componente de sombra para pintar sangre.

El modelo numérico comprueba raíz común a8×/12×, posiciones negativas/extremas, cámara/altura, bordes y metadatos inválidos. WindowsASan/UBSan y LinuxASan/UBSan/LSan:7384comprobaciones por sistema PASS;128nacimientos de ejemplo producen71derecha/57izquierda. **Esto no acredita aún captura del motor, oclusión real, Save/Restore, recuperación SDL ni H3 del futuro cambio.**

Tras aprobar la referencia izquierda F0 se completarán sus frames y se integrará el prototipo. Entonces serán obligatorias pruebas reales de estabilidad por emisión/cadencia, reciclado, múltiples efectos, anclaje, bordes, oclusión, Save/Restore, presupuesto y fallback, más H3/CIWindows-Linux y sanitizadores pertinentes. La aceptación visual/jugable corresponde a Miguel.

Fuera de alcance: física de partículas/proyectiles, trayectoria según impacto, herida anatómica, impactos de bala tipo6/96, otras familias y faseB. La izquierda F0 y el comportamiento en juego son puntos de revisión; no se genera toda la dirección antes de valorar su referencia.
