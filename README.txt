# 🏥 Emergency Tycoon

Tycoon de gestión de una sala de emergencias escrito en C++17. Incluye un backend jugable por terminal y una primera interfaz SFML de estilo pixel art; ambos modos usan la misma simulación.

## Estado actual

- Ciclo de turno: planificación, resolución y resumen.
- Eventos aleatorios reproducibles: accidentes múltiples, peleas universitarias, violencia de pareja, intentos de homicidio, redadas con heridos, altercados en partidos y brotes epidémicos.
- Llegadas y treap de triaje por gravedad, color clínico y tiempo de espera.
- Decisiones híbridas: priorizar pacientes manualmente, dejar que el algoritmo ordene el resto o rechazar pacientes.
- Gestión de insumos, compras, fondos, reputación, médicos y enfermeros.
- Economía con reembolsos de aseguradoras y subsidio estatal por reputación.
- Precios por insumo, recetas de tratamiento y almacén con capacidad limitada.
- Contratación, turnos de trabajo, experiencia y mejoras de nivel del personal.
- Dos turnos por día; fatiga acumulada al trabajar y recuperación al descansar.
- Menú gráfico con nueva partida, continuar, ajustes de pantalla y salida.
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

El menú permite empezar o continuar una partida, cambiar entre resoluciones pixel-perfect (960×540, 1280×720 y 1600×900), alternar pantalla completa y salir. El título se mantiene en las pantallas. La opción **Continuar** carga el guardado `out/emergency_tycoon.save`; se actualiza al cerrar cada turno. Los ajustes se guardan en `out/settings.cfg`.

Si SFML no está instalada, el backend de terminal sigue disponible. También puedes seleccionarlo explícitamente:

```bash
make WITH_SFML=0
./out/emergency_tycoon --terminal 42
```

La semilla es opcional y permite repetir una partida.

## Comandos durante la planificación

- `t ID`: dar prioridad manual a un paciente. Los demás se ordenan automáticamente por triaje y espera.
- `r ID`: rechazar a un paciente; reduce la reputación.
- `b TIPO CANTIDAD`: comprar insumos (`big`, `basic`, `bandage`, `burn`, `blood`, `antibiotic`, `painkiller`, `oxygen`, `alcohol`).
- `d ID`: poner o quitar a un empleado del turno.
- `hire d|n [junior|senior|expert]`: contratar personal. El rango determina nivel inicial, límite de progreso, capacidad y salario.
- `up ID`: mejorar el nivel de un empleado.
- `tutorial`: repetir el tutorial; `go` resuelve el turno; `help` muestra los comandos y `q` sale.

Cada día tiene dos turnos. Los colores de triaje son amarillo (prioridad 1), naranja (2), rojo (3) y negro para pacientes fallecidos. El personal que trabaja gana experiencia por el turno y por paciente atendido; el cansancio sube al trabajar y baja al descansar. La carga de cada caso se calcula con la cantidad y gravedad de las lesiones: más unidades de trabajo disponibles permiten atender casos más rápido y en mayor número durante el turno. Con 50% de cansancio pierde niveles efectivos, lo que reduce sus unidades y la calidad de atención; con 75% o más puede afectar la reputación. El rango junior empieza en nivel 1 y tiene tope 3; senior empieza en 3 y llega a 5; expert empieza en 5 y llega a 7. Así, mejorar ayuda, pero contratar personal de mayor rango aumenta antes la capacidad del hospital. Los valores iniciales están centralizados en `src/core/Staff.cpp` y `src/simulation/Simulation.cpp` para facilitar su balance junto con la comunidad.

Los incidentes especiales se sortean **una vez por día**: la probabilidad total inicial es del 10% (aproximadamente un día especial cada diez). Si ocurre uno, el mismo evento continúa en ambos turnos y sus pacientes extra se reparten entre ellos; en un día normal solo llega la demanda habitual. El porcentaje y la distribución de incidentes están centralizados en `Simulation::generateEvent()`.

### Economía inicial

- La reputación (0–100) estima el porcentaje de pacientes que llega con cobertura de seguro.
- Cada paciente asegurado que se atiende genera un reembolso de **$45**; rechazarlo o dejarlo sin atención no lo genera.
- Al final del segundo turno del día, el estado paga **$2 por cada punto de reputación** (hasta $200 diarios).
- Los ingresos por atención, reembolsos y subsidio, así como compras y salarios, aparecen separados en el informe del turno. También se muestra el número y valor de reposición de los insumos usados; se reporta aparte para no contarlos dos veces como gasto de caja.
- El almacén admite **80 unidades**. Cada lesión consume una receta de insumos; los casos graves pueden exigir sangre u oxígeno y las fracturas requieren rayos X.
- Precios unitarios iniciales: botiquín avanzado $55, básico $25, vendaje $12, kit para quemaduras $35, sangre $45, antibiótico $30, analgésico $8, oxígeno $20 y alcohol $5.

El tutorial de terminal se muestra al iniciar y puede repetirse con el comando `tutorial`.

En la interfaz gráfica, selecciona pacientes con el ratón; `T` los prioriza, `R` los rechaza, `Enter` resuelve el turno y `Esc` vuelve al menú sin borrar la sesión.

## Pruebas

```bash
make test
make sanitize
```

Cada caso de prueba imprime `[PASS]` o `[FAIL]` con su nombre. `make sanitize` ejecuta las mismas pruebas con AddressSanitizer, UndefinedBehaviorSanitizer y comprobaciones adicionales de la biblioteca estándar. La suite cubre reproducibilidad, frecuencia y persistencia de eventos, recetas y límites de inventario, contabilidad financiera, pagos de seguros, subsidios, deterioro de pacientes, experiencia, límites y fatiga, colores, tabla hash y orden del treap comparado con una referencia sobre 1.500 casos.

## Algoritmos de C++ que se muestran

- Treap de triaje con árbol binario de búsqueda y prioridades aleatorias de heap; ordena por prioridad, gravedad, espera e ID.
- Tabla hash propia con encadenamiento y redimensionamiento para el historial médico de pacientes.
- Generación pseudoaleatoria con `std::mt19937` y semilla controlable.

El treap de triaje y el historial médico están separados de la interfaz para probarse y reutilizarse desde el modo gráfico o el terminal.

## Próximos pasos

- Balancear economía, eventos, capacidad y progresión con partidas de prueba.
- Añadir escenarios de diagnóstico y tratamientos más variados.
- Ampliar la pantalla de partida con gestión gráfica de compras, personal e instalaciones.
- Preparar licencia, capturas, guía de contribución y empaquetado para publicación.

## Equipo

- Leonardo Arellano — Programación
- Jorge Carrero — Programación
