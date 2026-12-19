# Dos ciclos de impacto — contrato provisional autorizado

Miguel autoriza06-12 conservar A y añadir B, cuatro frames por ciclo. Estado: contrato aislado; aún sin conexión al juego.

La variante se elige una sola vez cuando la bala entra realmente en tipo6/0x96/F0, después de que la colocación nativa supere sus comprobaciones. Se guardan metadatos visuales independientes y se copian al comando retenido. La elección se conserva durante F0–F3 y se limpia al reciclar el sprite. Debe capturarse también sin presentación HD para que cero/una/cinco presentaciones no cambien los resultados.

Se propone una función determinista de tick lógico de nacimiento, ranuras lógicas de emisor/efecto y posición nativa de impacto. No utiliza RNG del juego, direcciones/frame actuales, punteros, cámara, densidad, FPS ni serial global de presentación. Produce variedad A/B; **no garantiza alternancia estricta A-B-A-B entre los impactos visibles**, porque son eventos distintos y algunos quedan fuera de pantalla. No se añade un contador global ni nuevas reglas de simulación para forzar esa secuencia.

A conserva todos sus recursos. B necesita cuatro maestros propios, sin reflejar A. Ambos usan lienzo16×6 y pinturaHD(3,0,12,6), mismo origen/altura nativos y sin desplazamientoHD ni sombra nueva. El recorte de autoría de B se mantiene en el marco de A(481,111,1424,717) cuando el maestro lo permita; no se escala cada frame de forma independiente.

El futuro catálogo mantiene el esquema actual para A y la compatibilidad con el piloto anterior. El modo de variantes debe exigir metadatos válidos, ranura propia coherente y ciclo completo; selección visual o recursos corruptos son errores reales, no ausencia de arte. Se mantienen procedencia nativa, hashes, presupuesto64MiB, orden, oclusiones, recortes, Save/Restore y recuperación clásica segura. Sangre23, otras hojas de tipo6 y reloj F0–F3 no cambian.

El contrato aislado prueba selección fija, ambos ciclos en un corpus reproducible, límites enteros, limpieza/rechazo de metadatos y equivalencia0/1/5. No acredita captura real, catálogo, compositor, equivalencia H3 ni aceptación visual. Antes de entregar el piloto se requieren esas pruebas y sanitizadores/CI pertinentes. La muestra B.F0 requiere valoración artística antes de producir B.F1–F3.
