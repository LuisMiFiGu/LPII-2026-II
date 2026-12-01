Nexus Maze — Modelo A
**Nombre del juego:** Nexus Maze
**Modelo:** Modelo A (Laberinto arcade: un jugador, duelo, serpiente e infinito)
**Integrantes y usuarios de GitHub:**
**Luis Figueroa** — `LuisMiFiGu`
**Luis Torres** — `LT-2008`

**Compatibilidad:** Linux y Windows (consola en C++)
**Link del Vídeo:** https://youtu.be/D_LWzhASIIM?feature=shared

Nexus Maze es un videojuego arcade de consola programado en C++ con una capa de compatibilidad multiplataforma para Linux (`termios` / ANSI) y Windows (`windows.h` / `conio.h`). Cuenta con una pantalla de inicio animada, selección de personajes (por defecto `A` para el Jugador 1 y `2` para el Jugador 2), registro de récords por modo durante la sesión, menú de instrucciones y cuatro modos de juego.

**Modo 1 — Un jugador (10 niveles):** El jugador controla su personaje (`A` por defecto) a través de 10 niveles de laberintos progresivos con paredes (`#`), enemigos móviles (`X`), puertas que alternan entre abiertas y cerradas (`=`) a partir del nivel 6 y un límite de tiempo de 60 segundos en el nivel 10. Se gana al superar los 10 niveles alcanzando la meta (`M`) en cada uno, y se pierde si se agotan las 3 vidas iniciales (al chocar contra enemigos `X`) o si se acaba el tiempo en el nivel 10.

**Modo 2 — Dos jugadores (Duelo):** Dos jugadores compiten en tiempo real sobre mapas seleccionables (*Bastión* o *Espiral*) con una meta (`M`) y un potenciador temporal (`+` de 10 segundos) que vuelve al portador rojo y le permite eliminar al rival al tocarlo. Gana el primer jugador en llegar a `M`, el que elimine al oponente mientras tiene el boost activo, o el que sobreviva si el rival choca contra una pared (`#`) o toca al portador del boost sin tenerlo.

**Modo 3 — Snake (3 niveles):** El jugador guía una serpiente (cabeza configurable y cuerpo `o`) a lo largo de 3 niveles con velocidad creciente, mayor puntaje por fruta y bloques fijos (`###`) a partir del nivel 2. Se gana comiendo 10 frutas (`*`) en cada uno de los 3 niveles sin colisionar, y se pierde si la cabeza choca contra los bordes del mapa, contra su propio cuerpo o contra un bloque `###`.

**Modo 4 — Modo infinito:** En un mapa a elección (*Bastión*, *Espiral* o *Cámara Central*), el jugador recolecta puntos (`*`, +10 pts) mientras cada 30 puntos aparece un nuevo enemigo (`X`, hasta un máximo de 20) y la velocidad de los enemigos aumenta progresivamente. Es un modo de supervivencia sin victoria final: la partida termina cuando un enemigo `X` atrapa al jugador (o cuando el jugador sale con `ESC`, guardando su récord de puntos).


Controles de cada jugador

**Jugador 1 (1P / Duelo / Snake / Infinito)** | `W`, `A`, `S`, `D` o **Flechas** (`↑`, `↓`, `←`, `→`) *(en Duelo usa `WASD`)* | `ESC` para volver al menú durante la partida
**Jugador 2 (Duelo)** | **Flechas** (`↑`, `↓`, `←`, `→`) | `ESC` para volver al menú durante la partida |
**Menús y selección de mapas** | **Flechas** (`↑`, `↓`) o `W` / `S` | Teclas numéricas (`1`–`7` o según opciones) y `ENTER` para confirmar |
**Selección de personajes (opción 6)** | Teclas `1`–`6` (sugeridos) o cualquier carácter ASCII válido (`33`–`126`) | `ENTER` para conservar el símbolo actual |


Cómo compilar y ejecutar

En Windows (Dev-C++ o MinGW)
1. Abre `minijuego.cpp` en **Dev-C++**.
2. Presiona **F11** para compilar y ejecutar (o **F9** para compilar y luego ejecutar).
3. Alternativamente, desde consola con `g++`:
   ```bash
   g++ -std=c++11 -Wall -Wextra minijuego.cpp -o nexus_maze.exe
   .\nexus_maze.exe

En Linux (GCC / G++)
Abre una terminal en la carpeta del proyecto.

Compila y ejecuta con:

Bash
g++ -std=c++11 -Wall -Wextra minijuego.cpp -o nexus_maze
./nexus_maze


Tabla de pruebas

1,Menú principal,Presionar 1 o navegar con flechas a opción 1 y pulsar ENTER,Inicia el modo Un Jugador en el Nivel 1 con 3 vidas,Inicia el modo Un Jugador en el Nivel 1 con 3 vidas,Sí

2,Menú principal,"Presionar letras inválidas (z, x) o números fuera de rango (8, 9)",Muestra mensaje de error en rojo sin cerrar el programa ni romper el menú,Muestra mensaje de error en rojo y mantiene el menú activo,Sí

3,Un jugador,Mover el personaje contra el borde exterior o pared #,El personaje no atraviesa la pared ni el borde del mapa,El personaje permanece en su posición válida sin atravesar muros,Sí

4,Un jugador,Alcanzar la meta M en el Nivel 1,Avanza al Nivel 2 y actualiza el récord de nivel,Avanza al Nivel 2 y registra el nivel superado,Sí

5,Un jugador,Completar la meta M en el Nivel 10 antes de que el límite de 60s llegue a 0,Muestra pantalla de Victoria Total y vuelve al menú al pulsar una tecla,Muestra Victoria Total y regresa al menú correctamente,Sí

6,Un jugador,Dejar que el contador LIMITE del Nivel 10 llegue a 0s,Termina la partida con derrota por tiempo agotado,Termina la partida y muestra pantalla de fin de juego,Sí

7,Duelo,J1 recoge + y toca a J2 antes de que pasen 10 segundos,J1 elimina a J2 y gana el duelo,J1 gana el duelo indicando eliminación con BOOST,Sí

8,Duelo,Esperar más de 10 segundos tras recoger +,El efecto del boost termina y el jugador vuelve a su color normal,El contador expira y el portador vuelve a su color original,Sí

9,Duelo,"Presionar teclas sin uso en el duelo (por ejemplo Q, E, SPACE)",Se ignoran sin mover a los jugadores ni bloquear el bucle,Se ignoran y el juego continúa con normalidad,Sí

10,Snake,Comer 10 frutas (*) en el Nivel 1,"Completa el Nivel 1, suma puntos y pasa al Nivel 2 con bloques ###","Completa las 10 frutas, suma puntos y avanza al Nivel 2",Sí

11,Snake,"Chocar la cabeza contra el borde del mapa, bloque ### o propio cuerpo",Finaliza la partida de Snake y guarda el récord de puntos,"Finaliza la partida, muestra Fin de Snake y actualiza récord",Sí

12,Modo infinito,Acumular 30 puntos (* tres veces) en cualquier mapa,Genera un nuevo enemigo X (hasta 20) y acelera el movimiento enemigo,Aparece un enemigo adicional X y aumenta la velocidad,Sí

13,Selección de personajes,"Intentar asignar el mismo carácter a J1 y J2 o usar un carácter prohibido (#, M, +, X, *, o, =)",Rechaza el carácter o conserva los símbolos anteriores mostrando aviso,Rechaza símbolos prohibidos/duplicados y conserva símbolos válidos,Sí


Ideas para escalar el juego

Persistencia de récords en archivo: Guardar los puntajes máximos y niveles alcanzados en un archivo local (records.txt o .dat) para conservarlos entre ejecuciones, junto con una tabla de top puntajes por modo.

Inteligencia artificial en enemigos y modo 1P vs. CPU: Reemplazar o complementar el rebote simple de los enemigos X con búsqueda de caminos (como BFS o A*) para perseguir al jugador en laberintos, y añadir un rival controlado por IA en el modo Duelo.

Más potenciadores y mecánicas: Agregar escudos temporales, ralentización de enemigos, llaves para abrir puertas específicas o teletransportadores en mapas más grandes.

Generación procedural de laberintos y niveles configurables: Implementar algoritmos como Recursive Backtracker o Prim para generar laberintos nuevos en cada partida y cargar mapas/niveles desde archivos externos sin recompilar.

Refactorización modular y red: Separar la lógica del juego, renderizado y entrada en módulos/clases (.h / .cpp) y, a futuro, explorar multijugador en red mediante sockets.
