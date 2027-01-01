# Aceptación funcional de Cannon Fodder 1 · CD32

**Referencia principal** — Manual CD32 de Virgin Interactive aportado por Miguel, `Cannon_Fodder_-_Virgin_Interactive.pdf`, SHA-256 `58a3da264210bb6bea22320850c34020a26b3a7fc9a4a332e4bc972db49a4601`. C indica página del PDF (6–12 equivalen a páginas impresas 1–7). La contraportada identifica capturas de PC y PC-CD. No usarlas como patrón gráfico CD32.

**Referencia complementaria** — D indica líneas de `cannon fodder.md`, SHA-256 `7e8089efe55fb5dba01c625c5deb4f6ee4cc2f42a3d1301044303f2c4e590c46`. Conservar los casos exclusivos de disquetes para contraste. Ante diferencias prevalece el manual CD32. El silencio del PDF sobre terrenos, enemigos u otros detalles requiere comprobar el juego CD32 antes de atribuirle esas reglas. Las pruebas adicionales de robustez son del proyecto.

**Estado inicial** — PENDIENTE en todos los casos. Revisión documental del 27-12-2026 sin ejecución de campaña.

## Cómo decidir la aceptación

- Cada fila obliga a probar cada variante enumerada. Preparar la situación en una fase real, registrar el estado previo, aplicar la acción y comprobar resultado visible y estado lógico, incluido el caso contrario. Repetir con las mismas entradas y estado inicial en clásico y moderno. Una coincidencia entre ambos puede ocultar un error común. Contrastar también con el manual.
- La referencia de edición es el original CD32. Si el juego CD32 contradice su propio manual o la redacción es ambigua, registrar ambas observaciones, edición y reproducción. Mantener PENDIENTE hasta resolver con evidencia y decisión de Miguel. No ajustar la simulación, las referencias ni las expectativas para dar verde.
- En cada cambio ejecutar los casos afectados y sus cruces de riesgo. Reutilizar recorridos y evidencias equivalentes con versión y alcance demostrables. Antes del cierre global cubrir las 72 fases, sus objetivos y todos los casos y condiciones aplicables. Una muestra, un censo o un replay sin comprobación visual no acredita el conjunto.
- PASS exige resultado esperado en todas las variantes aplicables documentadas. FAIL si alguna incumple. PENDIENTE si falta evidencia o ejecución. N/A solo para combinación imposible o soporte ajeno, con motivo y revisión. Una excepción de producto necesita decisión expresa de Miguel y queda diferenciada del cumplimiento. No cerrar con fallos o pendientes aplicables.

## Mandos y adaptación a Windows

Los colores identifican acciones del mando CD32. En Windows conservar los controles admitidos y documentar su correspondencia efectiva por perfil, incluidos ratón y teclado. Probar cada perfil admitido por separado. Registrar dispositivo, pulsación, orden, duración y resultado. P y Esc proceden de D y se comprueban donde estén asignadas. En VE02 y VE07 prevalece C8 sobre D218–257, que asigna el disparo del vehículo a la pulsación izquierda mantenida. No asumir equivalencia física ni exigir un periférico nuevo. Verificar que cambiar foco, pausar o soltar botones no deje órdenes activas.

## Condiciones transversales

Aplicar cada regla en todas las condiciones compatibles. Registrar los cruces efectivamente cubiertos. Una fila puede requerir varias ejecuciones y una ejecución cubrir varias filas.

| Eje | Variantes que deben conservar el comportamiento |
|---|---|
| Campaña | Todas las misiones y fases donde exista la mecánica, primer y último uso, objetivos simples y combinados, inicio normal, transición, derrota, rendición, reintento, carga y sesión prolongada |
| Actores | Uno y varios, líder y subordinado, aliados y enemigos, herido, muerto, cambio de líder, grupos separados/reunidos, a pie, en agua, embarcado, en vuelo y al aterrizar |
| Mundo | Cinco entornos, obstáculos y coberturas, terreno destruido, oclusión, centro, esquinas y bordes, cámara quieta y desplazándose, acciones simultáneas y límites de inventario |
| Presentación | Clásica, moderna con cada densidad admitida, híbrida y recuperación clásica ante fallo. Verificar identidad, dirección, fotograma, sombra según estado, contacto, orden, HUD, sonido y ausencia de dobles acciones. Ningún cambio en tiempos lógicos, RNG, impactos, visibilidad o selección |
| Windows | Matriz vigente [H5 y H9](ALCANCE_H0_H10.md), 4:3 y 16:9, resoluciones, DPI y FPS admitidos, ventana y pantalla completa, cambio de tamaño/monitor, pausa, mapa, pérdida y recuperación del foco. Distinguir perfiles. Piloto .3 con laterales de observación sin órdenes. Modo original con `--wide-input` en mapa amplio, comprobar órdenes en ambos extremos del mundo de 352 columnas y prioridad del HUD de 48. En M1 compacta las bandas negras no admiten órdenes. Mantener en todos los casos las reglas de alcance y visibilidad |

Registrar en la evidencia existente una línea por resultado homogéneo. Campos mínimos `ID · versión y ruta · misión/fase · condiciones · estado y acción · esperado/observado · resultado · evidencia`. Desglosar variantes con resultados distintos. No publicar datos privados. Para el piloto M2P1 priorizar interfaz, marcha, combate, sombras y controles disponibles. Para continuidad añadir transición, derrota, pausa y rendición. Estos focos no autorizan trabajo nuevo.

## Entrada, campaña y mando

| ID | Fuente | Prueba y resultado esperado |
|---|---|---|
| IN01 | D1–54 | Revisar que el aviso sobre destellos sea accesible antes de jugar, incluidos riesgos, precauciones y cuándo interrumpir. Revisar la documentación y el canal de ayuda vigente. Las direcciones históricas, contenido de la caja y protección física de disquetes son contexto de edición. |
| IN02 | D55–95 | Arrancar por la vía normal con ratón, un jugador, título y carga completa. Simular recurso ausente o incorrecto en una copia aislada, comprobar diagnóstico y recuperación al restaurarlo. Puertos, apagado, cambios físicos de disco y devoluciones postales solo corresponden al equipo original. |
| IN03 | C6 · D96–106 | En fases con los elementos presentes comprobar campo principal, panel superior izquierdo, mapa inferior izquierdo, puntero, tropas, instalaciones, vehículos, hierba y aves. Evitar recortes y desplazamientos del área clicable. |
| CA01 | C6 · D107–120 | Seguir la reserva aproximada de 360 en Boot Hill, hasta 15 voluntarios por misión más supervivientes. Comprobar bajas, paso a misión siguiente y reserva escasa o agotada sin duplicaciones. |
| CA02 | C6,9 · D107–120, 305–309 | Recorrer 24 misiones, máximo seis fases por misión según manual. Conciliar las 72 fases del [censo CD32](CD32_CENSO_SPRITES.md) con orden, terreno y objetivos. Completar fases intermedias, últimas y final de campaña por flujo normal. |
| CA03 | C6,11–12 · D121–137, 546–561 | Comenzar como soldado raso. Seguir un superviviente por fase, acumular mérito y aplicar ascenso al completar misión. Comparar reclutas antes y después de cada bloque de tres misiones. Contrastar grado sobre el líder, orden, relevo y lápida según rango en Boot Hill. |
| CA04 | C11–12 · D546–561 | Verificar los 16 grados en orden y la correspondencia visual de sus insignias con la lámina de C12, incluidos extremos y empates frente al original. Private → Corporal → Sergeant → Staff Sergeant → Sergeant First Class → Master Sergeant → Sergeant Major → Specialist 4 → Specialist 6 → Warrant Officer → Chief Warrant Officer → Captain → Major → Colonel → Brigadier General → General. |
| UI01 | C7 · D144–181 | Cambiar de grupo y vehículo. Comprobar emblema, resaltado del activo, a pie/embarcado, nombres por jerarquía con líder primero, grados y contadores tras cada cambio. |
| UI02 | C7–8 · D182–204, 218–257 | Mover el puntero con el mando entre terreno, blanco, vehículo vacío, ocupado y helicóptero en vuelo. Verificar destino, mira, entrada, salida y aterrizaje. El punto activo coincide con la acción al cambiar de estado. |
| UI03 | C7–8 · D121–130, 194–204 | Explorar el entorno con el puntero. Pulsar rojo en un destino transitable. El líder va a la punta y el resto sigue en formación. Comparar rodeos y destinos inaccesibles con el original. |
| UI04 | C9 · D299–304 | Seleccionar el mapa y verificar la vista general y los indicadores adicionales que muestre el original. Volver sin perder grupo activo ni emitir una orden a través de la interfaz. |
| AR01 | C7 · D144–171 | Inicio sin granadas ni bazucas. Recoger caja y barril por separado, sumar cuatro del tipo correcto y verificar su destrucción antes de recogerlos. Comprobar consumo, última unidad e intento sin munición. |
| AR02 | C7 · D144–171 | Verificar fase anterior, inicial y posterior a cada umbral. Desde «Pier Pressure», dos granadas por soldado. Desde «My Beautiful Skidoo», una bazuca por soldado. Confirmar equivalencia de nombres en CD32 y separar dotación de recogidas. |
| AR03 | C8 · D205–217 | Azul apunta y dispara al centro de la mira. Mantener azul y pulsar rojo para granada o bazuca del líder. Probar cada arma, ambas disponibles y ninguna. Contrastar prioridad y evitar movimiento espurio. |
| AR04 | C6,12 · D137–143, 562–585 | Comparar balas propias sobre aliado sano y herido en el suelo. Solo el herido puede morir por ellas. Probar otras armas sobre ambos bandos respetando inmunidades específicas. Verificar reacción del cadáver al recibir más impactos. |
| GR01 | C8–9 · D258–275 | Desde Snake marcar nombres, comprobar resaltado y logo dividido, confirmar con logo y crear Eagle y Panther. Comprobar integrantes, falta de efectivos y límite de tres grupos. Dentro del vehículo solo desembarca el grupo resaltado. |
| GR02 | C9 · D276–291 | Al dividir, elegir por separado granadas y bazucas. Contorno continuo reparte todo al nuevo grupo, punteado la mitad y ausente nada. Probar cero, uno, pares e impares. Contrastar redondeo y conservar el total. |
| GR03 | C9 · D292–298 | Acercar a pie grupos separados hasta coincidir. Verificar reunión automática, efectivos, líder, munición y panel. Mientras estén separados deben seguir siendo controlables por separado. |

## Continuidad, persistencia y puntuación

| ID | Fuente | Prueba y resultado esperado |
|---|---|---|
| SE01 | C9 · D305–335 | Intentar guardar en fase intermedia y tras misión completa. Solo al completar misión se habilita el guardado. En Boot Hill comprobar icono superior derecho y apertura de la pantalla de guardado con el mando. Verificar salida y retorno. |
| SE02 | D310–325 | Solo edición de disquetes. Probar soporte válido e incorrecto. Introducir nombres alfanuméricos de 1 y 8 caracteres, 9, espacios y símbolos. Admitir hasta ocho letras o cifras sin espacios. Confirmar con Intro, salir y comprobar persistencia. |
| SE03 | D322–327 | Solo edición de disquetes. En soporte desechable simulado verificar aviso previo a borrar, cancelar sin cambios y confirmar preparación. Nunca formatear discos reales. Si CD32/Windows carece de formato físico, documentar equivalencia, protección y errores de escritura. |
| SE04 | C9 · D328–335 | En Boot Hill seleccionar con el mando el icono superior izquierdo y comprobar apertura de la pantalla de carga. Guardar y recuperar una partida válida. Solo D exige desplazarse por la lista con más de cinco nombres. Reiniciar y comparar misión, supervivientes, rangos, puntos y reserva con el estado persistido original. |
| SE05 | C9 · D336–344 | Pulsar Pause en plena acción. Movimiento, proyectiles y reloj lógico quedan congelados. Otra pulsación de Pause reanuda sin salto ni entradas duplicadas. |
| SE06 | C9 · D345–354 | Con supervivientes y munición escasa comprobar que verde o amarillo por separado no provocan rendición. Pulsar verde y amarillo simultáneamente. Rendirse y repetir la misma fase con supervivientes disponibles. Comparar por separado derrota total y reintento con reserva. Ningún reinicio externo ni avance de fase indebido. |
| SE07 | C10 · D355–364 | Una baja enemiga suma un punto personal al autor. Granadas, bazucas y armas de vehículo acreditan al líder. Comparar autor y líder distintos, bajas múltiples y muerte por encima y por debajo del umbral de la tabla de héroes. |

## Objetivos de fase

C10 · D365–397. En cada objetivo dejar primero un requisito pendiente, luego cumplirlo. En combinaciones alternar el orden. No conceder victoria hasta cumplirlos todos. Comparar fracaso inmediato o diferido con CD32.

| ID | Objetivo | Prueba y resultado esperado |
|---|---|---|
| OB01 | Eliminar enemigos | Dejar como último objetivo sucesivamente infantería, Biggunz, vehículo y otros enemigos computables. Deben contar todos los exigidos por la fase. |
| OB02 | Destruir edificios | Destruir los edificios con puertas de donde salen enemigos. Comprobar que destruir decoración no los sustituye. |
| OB03 | Destruir fábrica | Distinguir fábrica u ordenador objetivo de otras estructuras y comprobar su destrucción. |
| OB04 | Rescatar rehenes | Probar de uno a cuatro según fase. Eliminar captor, acercarse para establecer seguimiento y escoltar a cada rehén al puesto sanitario aliado MASH más cercano. Liberar sin entregar no basta. |
| OB05 | Capturar líder | Distinguir al líder disfrazado de rehén. Entregarlo vivo en el puesto aliado más cercano. Matarlo no cumple. |
| OB06 | Proteger civiles | Comparar todos vivos con una sola baja civil. Cualquier muerte impide cumplir la protección. |
| OB07 | Devolver civiles | Destruir barricada, verificar liberación y llegada con vida a casa. Probar un civil rezagado y una baja. |

## Entornos y peligros

En preguntas, bromas o efectos sin definir, observar primero la edición de referencia y registrar el resultado concreto antes de comparar.

| ID | Fuente | Prueba y resultado esperado |
|---|---|---|
| TE01 | D398–422 | Selva. Probar cobertura con y sin árboles y plantas, variantes destruibles, arenas movedizas y reacción de aves a disparos. Contrastar el efecto de estas dos últimas con el original. |
| TE02 | D415–422 | Cruzar de tierra a agua somera, profunda y de vuelta. En profundidad nadar e impedir uso de armas. Verificar cambio de postura, órdenes, munición, sombra y recuperación al salir, también con el grupo parcialmente sumergido. |
| TE03 | D423–432 | Ártico. Examinar ocupantes de iglús y contenido de muñecos de nieve. Comparar arranque, giro y frenada en hielo frente a nieve. |
| TE04 | D433–445 | Desierto. Probar borde de sima y caída, cobertura del hangar ante fuego y colisión o destrucción de cactus según referencia. |
| TE05 | D446–457 | Páramos. Contrastar ocupación y resistencia de casas, cruce e interacción con puentes de piedra y navegación por la red de carreteras. |
| TE06 | D458–473 | Base subterránea. Comprobar paso antes y después de destruir puertas y barreras. Seguir conexiones de taquillas, vestuarios y alcantarillas frente al original. |
| TE07 | C12 · D562–585 | Comparar rutas normales y zonas secretas, recogida de equipo oculto, detección y efectos de minas y trampas. Consejos tácticos y cierre narrativo son contexto, no órdenes automáticas. |

## Vehículos y adversarios

Usar los [escenarios CD32](CD32_CAPACIDADES_VEHICULOS.md) como puntos de partida, por ejemplo M12P6 para plataformas y M24P6 para helicópteros. Confirmar aparición efectiva. Distinguir variantes aliadas y enemigas por sus luces rojas intermitentes en las enemigas.

| ID | Fuente | Prueba y resultado esperado |
|---|---|---|
| VE01 | C8 · D218–257 | En cada variante abordable apuntar al vehículo vacío y pulsar rojo para entrar. Probar uno, ocho y exceso de ocupantes cuando sea posible. Máximo ocho según manual. Apuntar al ocupado y pulsar rojo para salir. Verificar tripulación y panel. |
| VE02 | C8 | Pulsar azul para disparar el arma instalada, parado y en marcha. Sin arma no hay disparo. A bordo impedir granadas y bazucas personales y su consumo. Comprobar disponibilidad al bajar. |
| VE03 | C8,10 · D244–257, 474–485 | Sobrevolar árboles. Comparar Transporta desarmado y Killa con bombas, cohetes o misiles guiados. Verificar vulnerabilidad mayor en tierra. En vuelo apuntar al helicóptero y pulsar rojo cuando aparezca el símbolo H de aterrizaje. Solo tras aterrizar seleccionar de nuevo para salir. |
| VE04 | C10 · D474–499 | Tanque lento con proyectiles de cañón. Comparar inmunidad a balas, granadas y demás armas con vulnerabilidad a cohetes, misiles guiados y proyectiles de cañón. |
| VE05 | C10–11 · D474–499 | Jeep de transporte y armado con ametralladora frontal. Comparar variantes de moto de nieve y desplazamiento sobre nieve y hielo. |
| VE06 | C10–11 · D474–499 | Biggunz es una torreta fija. Probar cohetes y proyectiles de cañón, resistencia por terreno y ausencia de desplazamiento. No asumir que admite pasajeros. |
| VE07 | C8 | Con el puntero en un destino libre, mantener rojo para avanzar hacia él. Comparar pulsación breve y prolongada con el mismo vehículo, terreno y partida desde reposo. La velocidad aumenta con la duración hasta su límite. Medir desplazamiento por intervalo lógico, no distancia acumulada. Rojo solo no dispara. |
| VE08 | C10 | En vuelo solo cohetes y misiles guiados por calor pueden derribar al helicóptero. Probar ambos con impactos suficientes y controles negativos con balas, granadas y proyectiles de tanque. Repetir en tierra y contrastar la mayor vulnerabilidad con el original. |
| EN01 | D500–521 | Infantería con ametralladora y variantes con granadas. Contrastar ataques del francotirador oculto en vegetación con bazuca. |
| EN02 | D500–521 | Artilleros en torretas y tanques, ingenieros en jeeps y motos de nieve armados o desarmados. Verificar conducción, ataque y transición de estado según original. |
| EN03 | D500–521 | Fuerza aérea. Seguir aproximación, aterrizaje y desembarco de infantería enemiga en la zona del jugador. Verificar que se incorpora al combate y al cómputo que corresponda. |

## Bonificaciones doradas

C11 · D522–545. Registrar beneficiario, inventario, rango y protección antes y después de recoger cada objeto, al cambiar de grupo y al pasar de fase. Comparar duración con el original cuando no se especifique.

| ID | Recogida | Resultado esperado |
|---|---|---|
| BO01 | Misiles | Dotación de 50 misiles guiados. Comprobar seguimiento, consumo y agotamiento. |
| BO02 | Chaleco | El beneficiario resiste balas y bombas durante esa fase. Comparar con compañero sin chaleco y comprobar caducidad en la siguiente. |
| BO03 | Rango | Ascenso inmediato a general. Verificar mando por jerarquía, incluido empate con otro general. |
| BO04 | Soldado | El receptor obtiene conjuntamente misiles, chaleco y grado. Los demás no reciben el conjunto individual. |
| BO05 | Grupo | Todo el grupo recibe el conjunto completo. Comprobar cada miembro y contrastar con otro grupo separado. |
