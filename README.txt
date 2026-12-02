# 🏥 Emergency Tycoon

Tycoon de gestión de una sala de emergencias escrito en C++17. Incluye un backend jugable por terminal y una primera interfaz SFML de estilo pixel art; ambos modos usan la misma simulación.

## Estado actual

- Ciclo de turno: planificación, resolución y resumen.
- Eventos aleatorios reproducibles: accidentes múltiples, peleas universitarias, violencia de pareja, intentos de homicidio, redadas con heridos, altercados en partidos y brotes epidémicos.
- Llegadas y triaje automático en un heap binario por lesión, edad vulnerable y espera.
- Doctores autónomos que consultan el heap y usan un árbol de comportamiento para comprobar personal, equipo e insumos.
- Gestión de insumos, compras, fondos, reputación, médicos y enfermeros.
- Economía con reembolsos de aseguradoras y subsidio estatal por reputación.
- Precios por insumo, recetas de tratamiento y almacén con capacidad limitada.
- Contratación de doctores junior, experimentados y expertos; el equipo atiende automáticamente.
- Mejoras pagadas para rayos X, respirador y analizador de sangre.
- Dos turnos por día; fatiga acumulada al trabajar y recuperación al descansar.
- Menú gráfico animado y sala de juego con pasillo, consulta, salida y morgue.
- Prueba en vivo sin controles de gestión: los turnos avanzan en tiempo real y los pacientes recorren espera, consulta y salida.
- Música ambiental original, sintetizada al iniciar, con acordes suaves en bucle.
- Gestión gráfica de contratación, insumos y mejoras de equipo.
- Continuación persistente entre ejecuciones mediante un guardado por turno.
- Doctores en azul con detalles azul oscuro; enfermería en azul cielo.
- Semilla opcional para repetir una partida.

## Compilar y ejecutar

Requisitos: un compilador compatible con C++17 y GNU Make. Para la interfaz gráfica, instala SFML 3:

```bash
sudo apt install libsfml-dev
```

El Makefile activa SFML automáticamente cuando encuentra sus cabeceras. También puedes seleccionarlo explícitamente:

```bash
make WITH_SFML=1
./out/emergency_tycoon
```

La música ambiental se sintetiza y reproduce cuando está disponible el módulo SFML Audio; el modo gráfico sigue compilando sin ese módulo.

El menú principal tiene una sola opción de partida, **JUGAR**, que abre tres ranuras: cargar, iniciar en una vacía o borrar una anterior (con confirmación). Los archivos son `out/emergency_tycoon.save`, `out/emergency_tycoon_slot_2.save` y `out/emergency_tycoon_slot_3.save`. El historial por ranura se guarda en `out/hospital_records*.log`. Las otras opciones permiten ver estadísticas, configurar resoluciones pixel-perfect (960×540, 1280×720, 1600×900 y 1920×1080), alternar pantalla completa y salir. Toda partida abre la misma preparación: contrata personal, entrena al equipo, programa descansos, instala/mejora equipos y compra insumos antes de iniciar el día con **Enter** o **Iniciar**. Las compras descuentan fondos y llegan inmediatamente al almacén. Cada visita consume como máximo una unidad de cada producto compatible, aunque el paciente tenga varias lesiones del mismo tipo. Después el hospital simula los turnos automáticamente a **0,5×, 1× o 2×**; pausa con **Enter**, **Espacio** o el botón **Pausa**. Los doctores muestran su fatiga y explican la prioridad, disponibilidad de personal y recursos (incluida la sangre para fracturas graves). Los pacientes de severidad 3 llegan en ambulancia. Al inicio de cada día aparece una tarjeta temática del evento. Al cierre del segundo turno, cada caso crítico que no haya sido atendido puede fallecer; los demás pendientes se rechazan, así que no queda cola para el siguiente día. El resumen tipo factura permanece abierto hasta que continúes. Desde **Equipo** puedes revisar nombres, rangos, XP, fatiga y decidir quién trabaja o descansa. Las altas muestran un “1” verde flotante. El mapa tiene admisión a la izquierda, habitaciones al centro, sala verde de altas y morgue abajo a la derecha. La ventana se centra al abrirse.

Si SFML no está instalada, el backend de terminal sigue disponible. También puedes seleccionarlo explícitamente:

```bash
make WITH_SFML=0
./out/emergency_tycoon --terminal 42
```

La semilla es opcional y permite repetir una partida.

## Comandos durante la planificación

- `b TIPO CANTIDAD`: comprar insumos (`big`, `basic`, `bandage`, `burn`, `blood`, `antibiotic`, `painkiller`, `oxygen`, `alcohol`).
- `machine xray|respirator|analyzer`: mejorar una máquina con dinero. Cada mejora cuesta más que la anterior.
- `hire d [junior|senior|expert]`: contratar un doctor. El rango determina nivel inicial, límite de progreso, capacidad y salario.
- `tutorial`: repetir el tutorial; `go` deja que el equipo resuelva el turno; `help` muestra los comandos y `q` sale.

Cada día tiene dos turnos. Los colores de triaje son amarillo (prioridad 1), naranja (2), rojo (3) y negro para pacientes fallecidos. Un heap binario ordena los pacientes primero por prioridad y severidad de las lesiones, después por edad vulnerable y tiempo de espera. El árbol de comportamiento del doctor solo inicia la atención si hay doctor, apoyo de enfermería y recursos/equipo adecuados. El personal gana experiencia por el turno y por paciente atendido; el cansancio sube al trabajar y baja al descansar. La carga de cada caso se calcula con la cantidad y gravedad de las lesiones: más unidades de trabajo disponibles permiten atender casos más rápido y en mayor número durante el turno. Con 50% de cansancio pierde niveles efectivos, lo que reduce sus unidades y la calidad de atención; con 75% o más puede afectar la reputación. El rango junior empieza en nivel 1 y tiene tope 3; experimentado empieza en 3 y llega a 5; experto empieza en 5 y llega a 7.

Los incidentes especiales se sortean **una vez por día**: la probabilidad total inicial es del 10% (aproximadamente un día especial cada diez). Si ocurre uno, el mismo evento continúa en ambos turnos y sus pacientes extra se reparten entre ellos; en un día normal solo llega la demanda habitual. El porcentaje y la distribución de incidentes están centralizados en `Simulation::generateEvent()`.

### Economía inicial

- La reputación (0–100) estima el porcentaje de pacientes que llega con cobertura de seguro.
- Cada paciente asegurado que se atiende genera un reembolso de **$45**; rechazarlo o dejarlo sin atención no lo genera.
- Al final del segundo turno del día, el estado paga **$2 por cada punto de reputación** (hasta $200 diarios).
- Los ingresos por atención, reembolsos y subsidio, así como compras y salarios, aparecen separados en el informe del turno. También se muestra el número y valor de reposición de los insumos usados; se reporta aparte para no contarlos dos veces como gasto de caja.
- El almacén admite **80 unidades**. Cada lesión consume una receta de insumos; los casos graves pueden exigir sangre u oxígeno, las fracturas requieren rayos X, las quemaduras graves respirador y la fiebre analizador de sangre. El hospital empieza con el equipo básico de las tres máquinas para que ninguna lesión quede bloqueada desde el inicio; mejorarlas reduce el esfuerzo de los casos que dependen de ellas.
- Cada turno sin atender baja la salud en `6 + 3 × gravedad máxima`; el trauma de severidad 3 baja 55 puntos y puede ser mortal tras dos turnos consecutivos sin atención. Si la salud llega a cero, se registra una defunción y se pierden 12 puntos de reputación. Al cierre del turno 2, los supervivientes no atendidos se rechazan (−3 de reputación cada uno), sin dejar una cola para el día siguiente.
- Precios unitarios iniciales: botiquín avanzado $55, básico $25, vendaje $12, kit para quemaduras $35, sangre $45, antibiótico $30, analgésico $8, oxígeno $20 y alcohol $5.

El tutorial de terminal se muestra al iniciar y puede repetirse con el comando `tutorial`.

En la interfaz gráfica se ven los pacientes entrando por el pasillo, en consulta y saliendo atendidos o hacia la morgue. La contratación de doctores, la compra de suplementos/insumos y las mejoras de máquinas se hacen desde los botones de gestión.

## Pruebas

```bash
make test
make sanitize
```

Cada caso de prueba imprime `[PASS]` o `[FAIL]` con su nombre. `make sanitize` ejecuta las mismas pruebas con AddressSanitizer, UndefinedBehaviorSanitizer y comprobaciones adicionales de la biblioteca estándar. La suite cubre reproducibilidad, frecuencia y persistencia de eventos, recetas y límites de inventario, contabilidad financiera, pagos de seguros, subsidios, deterioro de pacientes, experiencia, límites y fatiga, colores, tabla hash, árbol de comportamiento y el orden del heap comparado con una referencia sobre 1.500 casos.

## Algoritmos de C++ que se muestran

- Heap binario de triaje almacenado en un vector; ordena por prioridad, gravedad de lesión, edad vulnerable, espera e ID.
- Árbol de comportamiento secuencial para que el equipo decida automáticamente si puede iniciar un tratamiento.
- Tabla hash propia con encadenamiento y redimensionamiento para el historial médico de pacientes.
- Generación pseudoaleatoria con `std::mt19937` y semilla controlable.

El heap de triaje y el historial médico están separados de la interfaz para probarse y reutilizarse desde el modo gráfico o el terminal.

## Próximos pasos

- Añadir escenarios de diagnóstico y tratamientos más variados.
- Balancear la economía y la capacidad de las mejoras de máquinas con partidas de prueba.
- Preparar licencia, capturas, guía de contribución y empaquetado para publicación.

## Equipo

- Leonardo Arellano — Programación
- Jorge Carrero — Programación
