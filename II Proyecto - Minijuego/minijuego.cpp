/*
 * Juego: Nexus Maze
 * Modelo: A (Laberinto arcade: un jugador, duelo, serpiente e infinito)
 * Integrantes: Luis Figueroa - Luis Torres
 * Compatible con Linux y Windows
 */
#include <iostream>
#include <iomanip>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <cstring>
#include <limits>
#include <cstdio>

#ifdef _WIN32
#include <windows.h>
#include <conio.h>
#else
#include <unistd.h>
#include <termios.h>
#include <fcntl.h>
#include <sys/select.h>
#endif

using namespace std;

// Constantes globales permitidas
const int ANCHO_MAPA = 56;
const int ALTO_MAPA = 20;
const int OFFSET_X = 2;
const int OFFSET_Y = 2;
const int MAX_SEGMENTOS = 30;
const int MAX_OBSTACULOS = 8;
const int MAX_SNAKE = 120;
const int MAX_ENEMIGOS_INF = 20;
const int PUNTOS_POR_ENEMIGO = 30;

#ifdef _WIN32
const int BLOQUE_AZUL = BACKGROUND_BLUE | BACKGROUND_INTENSITY;
const int BLOQUE_MORADO = BACKGROUND_RED | BACKGROUND_BLUE | BACKGROUND_INTENSITY;
const int BLOQUE_CIAN = BACKGROUND_GREEN | BACKGROUND_BLUE;
const int BLOQUE_AMARILLO = BACKGROUND_RED | BACKGROUND_GREEN | BACKGROUND_INTENSITY;
const int BLOQUE_VERDE = BACKGROUND_GREEN;
#else
const int BLOQUE_AZUL = 104;
const int BLOQUE_MORADO = 105;
const int BLOQUE_CIAN = 46;
const int BLOQUE_AMARILLO = 103;
const int BLOQUE_VERDE = 42;
#endif

// ============================================================================
// CAPA DE COMPATIBILIDAD DE CONSOLA (LINUX / WINDOWS)
// ============================================================================

void pausaMs(int ms) {
	#ifdef _WIN32
	Sleep(static_cast<DWORD>(ms));
	#else
	usleep(static_cast<useconds_t>(ms) * 1000);
	#endif
}

void limpiarPantalla() {
	#ifdef _WIN32
	system("cls");
	#else
	cout << "\033[0m\033[2J\033[H" << flush;
	#endif
}

void gotoxy(int x, int y) {
	#ifdef _WIN32
	COORD posicion;
	posicion.X = static_cast<SHORT>(x);
	posicion.Y = static_cast<SHORT>(y);
	SetConsoleCursorPosition(GetStdHandle(STD_OUTPUT_HANDLE), posicion);
	#else
	cout << "\033[" << (y + 1) << ";" << (x + 1) << "H" << flush;
	#endif
}

void color(int c) {
	#ifdef _WIN32
	SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), static_cast<WORD>(c));
	#else
	switch (c) {
		case 7:   cout << "\033[0;37m"; break;
		case 8:   cout << "\033[1;30m"; break;
		case 10:  cout << "\033[1;32m"; break;
		case 11:  cout << "\033[1;36m"; break;
		case 12:  cout << "\033[1;31m"; break;
		case 13:  cout << "\033[1;35m"; break;
		case 14:  cout << "\033[1;33m"; break;
		case 15:  cout << "\033[1;37m"; break;
		case 42:  cout << "\033[42m";   break;
		case 46:  cout << "\033[46m";   break;
		case 103: cout << "\033[103m";  break;
		case 104: cout << "\033[104m";  break;
		case 105: cout << "\033[105m";  break;
		default:  cout << "\033[0m";    break;
	}
	cout << flush;
	#endif
}

void configurarCursor(bool visible) {
	#ifdef _WIN32
	HANDLE consola = GetStdHandle(STD_OUTPUT_HANDLE);
	CONSOLE_CURSOR_INFO info;
	info.dwSize = 20;
	info.bVisible = visible ? TRUE : FALSE;
	SetConsoleCursorInfo(consola, &info);
	#else
	if (visible) {
		cout << "\033[?25h" << flush;
	} else {
		cout << "\033[?25l" << flush;
	}
	#endif
}

#ifndef _WIN32
static struct termios termiosOriginal;
static bool terminalModoRaw = false;

void restaurarTerminalLinux() {
	if (terminalModoRaw) {
		tcsetattr(STDIN_FILENO, TCSANOW, &termiosOriginal);
		terminalModoRaw = false;
	}
	cout << "\033[0m\033[?25h" << flush;
}

void activarModoRawLinux() {
	if (!terminalModoRaw) {
		tcgetattr(STDIN_FILENO, &termiosOriginal);
		atexit(restaurarTerminalLinux);
		struct termios raw = termiosOriginal;
		raw.c_lflag &= static_cast<tcflag_t>(~(ICANON | ECHO));
		raw.c_cc[VMIN] = 0;
		raw.c_cc[VTIME] = 0;
		tcsetattr(STDIN_FILENO, TCSANOW, &raw);
		terminalModoRaw = true;
	}
}

int teclaDisponible() {
	activarModoRawLinux();
	struct timeval tv;
	tv.tv_sec = 0;
	tv.tv_usec = 0;
	fd_set fds;
	FD_ZERO(&fds);
	FD_SET(STDIN_FILENO, &fds);
	return select(STDIN_FILENO + 1, &fds, NULL, NULL, &tv) > 0;
}

static int teclaPendiente = -1;

int leerTecla() {
	if (teclaPendiente != -1) {
		int t = teclaPendiente;
		teclaPendiente = -1;
		return t;
	}
	
	activarModoRawLinux();
	unsigned char ch = 0;
	while (read(STDIN_FILENO, &ch, 1) <= 0) {
		usleep(5000);
	}
	
	if (ch == 27) {
		struct timeval tv;
		tv.tv_sec = 0;
		tv.tv_usec = 15000;
		fd_set fds;
		FD_ZERO(&fds);
		FD_SET(STDIN_FILENO, &fds);
		
		if (select(STDIN_FILENO + 1, &fds, NULL, NULL, &tv) > 0) {
			unsigned char seq1 = 0;
			if (read(STDIN_FILENO, &seq1, 1) > 0 && (seq1 == '[' || seq1 == 'O')) {
				unsigned char seq2 = 0;
				if (read(STDIN_FILENO, &seq2, 1) > 0) {
					if (seq2 == 'A') { teclaPendiente = 72; return 224; }
					if (seq2 == 'B') { teclaPendiente = 80; return 224; }
					if (seq2 == 'C') { teclaPendiente = 77; return 224; }
					if (seq2 == 'D') { teclaPendiente = 75; return 224; }
				}
			}
		}
		return 27;
	}
	
	if (ch == 10 || ch == 13) return 13;
	return static_cast<int>(ch);
}
#else
int teclaDisponible() {
	return kbhit();
}

int leerTecla() {
	return getch();
}
#endif

// ============================================================================
// UTILIDADES DE INTERFAZ Y NAVEGACION POR NUMEROS Y FLECHAS
// ============================================================================

int calcularCentroX(int x1, int x2, const char texto[]) {
	int anchoInterior = (x2 - x1) - 1;
	int largo = static_cast<int>(strlen(texto));
	if (largo >= anchoInterior) return x1 + 1;
	return x1 + 1 + (anchoInterior - largo) / 2;
}

void dibujarMarcoBloques(int x1, int y1, int x2, int y2, int colorBloque) {
	color(colorBloque);
	for (int x = x1; x <= x2; x++) {
		gotoxy(x, y1);
		cout << " ";
		gotoxy(x, y2);
		cout << " ";
	}
	for (int y = y1 + 1; y < y2; y++) {
		gotoxy(x1, y);
		cout << " ";
		gotoxy(x2, y);
		cout << " ";
	}
	color(7);
}

void limpiarLineaError(int posX, int filaError) {
	if (filaError >= 0) {
		gotoxy(posX, filaError);
		cout << "                                                        ";
	}
}

void mostrarErrorMenu(int posX, int filaError, int tecla, int numOpciones) {
	if (filaError < 0) return;
	limpiarLineaError(posX, filaError);
	color(12);
	gotoxy(posX, filaError);
	if (tecla >= '0' && tecla <= '9') {
		cout << "Error: '" << static_cast<char>(tecla) << "' fuera de rango. Elija entre 1 y " << numOpciones << ".";
	} else if (tecla >= 32 && tecla <= 126) {
		cout << "Error: '" << static_cast<char>(tecla) << "' no es valida. Use 1-" << numOpciones << " o flechas.";
	} else {
		cout << "Error: tecla no valida. Use 1-" << numOpciones << " o flechas + ENTER.";
	}
	color(7);
}

// Permite elegir presionando el numero (1..numOpciones) directamente, o moverse con flechas/WASD y ENTER
// Retorna: indice elegido basado en 1 (1..numOpciones)
int seleccionarOpcionFlechas(const char* const opciones[], int numOpciones, int posX, int filaInicio, int colorActivo, int filaError = -1) {
	int seleccion = 0;
	configurarCursor(false);
	
	while (true) {
		for (int i = 0; i < numOpciones; i++) {
			gotoxy(posX, filaInicio + i);
			if (i == seleccion) {
				color(colorActivo);
				cout << "> " << opciones[i] << "   ";
			} else {
				color(7);
				cout << "  " << opciones[i] << "   ";
			}
		}
		color(7);
		
		while (!teclaDisponible()) {
			pausaMs(25);
		}
		
		int tecla = leerTecla();
		if (tecla == 0 || tecla == 224) {
			int flecha = leerTecla();
			if (flecha == 72) { // Arriba
				seleccion = (seleccion - 1 + numOpciones) % numOpciones;
				limpiarLineaError(posX, filaError);
			} else if (flecha == 80) { // Abajo
				seleccion = (seleccion + 1) % numOpciones;
				limpiarLineaError(posX, filaError);
			} else {
				mostrarErrorMenu(posX, filaError, flecha, numOpciones);
			}
		} else if (tecla == 'w' || tecla == 'W') {
			seleccion = (seleccion - 1 + numOpciones) % numOpciones;
			limpiarLineaError(posX, filaError);
		} else if (tecla == 's' || tecla == 'S') {
			seleccion = (seleccion + 1) % numOpciones;
			limpiarLineaError(posX, filaError);
		} else if (tecla >= '1' && tecla < '1' + numOpciones) {
			int elegido = tecla - '1';
			seleccion = elegido;
			limpiarLineaError(posX, filaError);
			for (int i = 0; i < numOpciones; i++) {
				gotoxy(posX, filaInicio + i);
				if (i == seleccion) {
					color(colorActivo);
					cout << "> " << opciones[i] << "   ";
				} else {
					color(7);
					cout << "  " << opciones[i] << "   ";
				}
			}
			color(7);
			pausaMs(120);
			return elegido + 1;
		} else if (tecla == 13) { // ENTER
			limpiarLineaError(posX, filaError);
			return seleccion + 1;
		} else {
			mostrarErrorMenu(posX, filaError, tecla, numOpciones);
		}
	}
}

void pantallaInicioGameBoy() {
	limpiarPantalla();
	dibujarMarcoBloques(12, 2, 67, 21, BLOQUE_VERDE);
	dibujarMarcoBloques(15, 4, 64, 19, BLOQUE_CIAN);
	
	const char subtitulo[] = "G A M E   C H I L D";
	const char titulo[] = "N E X U S   M A Z E";
	const char prompt[] = "Toca una tecla para ir al menu";
	
	color(10);
	gotoxy(calcularCentroX(15, 64, subtitulo), 6);
	cout << subtitulo;
	
	int tituloX = calcularCentroX(15, 64, titulo);
	for (int fila = 7; fila <= 10; fila++) {
		if (fila > 7) {
			gotoxy(tituloX, fila - 1);
			cout << "                   ";
		}
		color(14);
		gotoxy(tituloX, fila);
		cout << titulo;
		pausaMs(140);
	}
	
	color(8);
	gotoxy(25, 12);
	cout << "Desarrolladores:";
	color(15);
	gotoxy(25, 13);
	cout << "Luis Figueroa";
	gotoxy(25, 14);
	cout << "Luis Torres";
	
	color(10);
	gotoxy(calcularCentroX(15, 64, prompt), 17);
	cout << prompt;
	color(7);
	
	while (!teclaDisponible()) {
		pausaMs(50);
	}
	int tecla = leerTecla();
	if (tecla == 0 || tecla == 224) {
		leerTecla();
	}
}

bool esCaracterJugadorValido(char c, char otroJugadorChar) {
	if (c < 33 || c > 126) return false;
	if (c == '#' || c == 'M' || c == '+' || c == 'X' || c == '*' || c == 'o' || c == '=') return false;
	if (c == otroJugadorChar) return false;
	return true;
}

void elegirPersonajesJugadores(char &charJ1, char &charJ2) {
	const char sugeridos[6] = { 'A', '@', 'P', 'K', 'Z', '&' };
	char nuevoJ1 = charJ1;
	char nuevoJ2 = charJ2;
	
	for (int jugador = 1; jugador <= 2; jugador++) {
		while (true) {
			limpiarPantalla();
			dibujarMarcoBloques(10, 2, 68, 20, BLOQUE_AZUL);
			
			color(14);
			gotoxy(21, 4);
			cout << "=== ELEGIR PERSONAJE JUGADOR " << jugador << " ===";
			
			char actual = (jugador == 1) ? nuevoJ1 : nuevoJ2;
			color(15);
			gotoxy(14, 7);
			cout << "Simbolo actual de J" << jugador << ": ";
			color(jugador == 1 ? 10 : 11);
			cout << actual;
			color(7);
			
			gotoxy(14, 9);
			cout << "Sugeridos (pulsa 1-6):";
			for (int i = 0; i < 6; i++) {
				gotoxy(14 + i * 8, 11);
				color(14);
				cout << (i + 1) << ":" << sugeridos[i];
			}
			
			color(15);
			gotoxy(14, 13);
			cout << "Pulsa otro caracter o [ENTER] para conservar:";
			color(8);
			gotoxy(14, 15);
			cout << "Prohibidos: # M + X * o =  |  J1 != J2";
			color(10);
			gotoxy(14, 17);
			cout << "Presione una tecla para elegir...";
			color(7);
			
			int tecla = leerTecla();
			if (tecla == 0 || tecla == 224) {
				leerTecla();
				color(12);
				gotoxy(14, 18);
				cout << "Error: tecla especial no valida como simbolo.   ";
				color(7);
				pausaMs(900);
				continue;
			}
			
			if (tecla == 13) {
				break;
			}
			
			char elegido = 0;
			if (tecla >= '1' && tecla <= '6') {
				elegido = sugeridos[tecla - '1'];
			} else {
				elegido = static_cast<char>(tecla);
			}
			
			if (!esCaracterJugadorValido(elegido, '\0')) {
				color(12);
				gotoxy(14, 18);
				cout << "Error: simbolo no valido o reservado. Intente otro.";
				color(7);
				pausaMs(900);
				continue;
			}
			
			if (jugador == 1) {
				nuevoJ1 = elegido;
			} else {
				nuevoJ2 = elegido;
			}
			
			color(10);
			gotoxy(14, 18);
			cout << "Jugador " << jugador << " ahora usa el caracter '" << elegido << "'!   ";
			color(7);
			pausaMs(700);
			break;
		}
	}
	
	if (nuevoJ1 == nuevoJ2) {
		limpiarPantalla();
		dibujarMarcoBloques(10, 6, 68, 15, BLOQUE_AZUL);
		color(12);
		gotoxy(13, 9);
		cout << "J1 y J2 no pueden usar el mismo simbolo ('" << nuevoJ1 << "').";
		color(15);
		gotoxy(13, 11);
		cout << "Se conservaron los simbolos anteriores.";
		color(7);
		pausaMs(1300);
		return;
	}
	
	charJ1 = nuevoJ1;
	charJ2 = nuevoJ2;
}

void pantallaFinal(const char titulo[], const char detalle[], int colorTitulo) {
	limpiarPantalla();
	dibujarMarcoBloques(10, 6, 68, 16, BLOQUE_CIAN);
	
	const char pie[] = "Presione cualquier tecla para volver al menu...";
	color(colorTitulo);
	gotoxy(calcularCentroX(10, 68, titulo), 9);
	cout << titulo;
	color(15);
	gotoxy(calcularCentroX(10, 68, detalle), 11);
	cout << detalle;
	color(8);
	gotoxy(calcularCentroX(10, 68, pie), 14);
	cout << pie;
	color(7);
	
	int t = leerTecla();
	if (t == 0 || t == 224) leerTecla();
}

bool esParedSegmento(int x, int y, const int tipo[], const int fijo[], const int inicio[], const int fin[], int totalSeg) {
	if (x <= 0 || x >= ANCHO_MAPA - 1 || y <= 0 || y >= ALTO_MAPA - 1) {
		return true;
	}
	for (int i = 0; i < totalSeg; i++) {
		if (tipo[i] == 0) {
			if (y == fijo[i] && x >= inicio[i] && x <= fin[i]) return true;
		} else {
			if (x == fijo[i] && y >= inicio[i] && y <= fin[i]) return true;
		}
	}
	return false;
}

void dibujarMapaSegmentos(const int tipo[], const int fijo[], const int inicio[], const int fin[], int totalSeg) {
	dibujarMarcoBloques(OFFSET_X, OFFSET_Y, OFFSET_X + ANCHO_MAPA - 1, OFFSET_Y + ALTO_MAPA - 1, BLOQUE_AZUL);
	
	color(15);
	for (int i = 0; i < totalSeg; i++) {
		if (tipo[i] == 0) {
			for (int x = inicio[i]; x <= fin[i]; x++) {
				gotoxy(OFFSET_X + x, OFFSET_Y + fijo[i]);
				cout << "#";
			}
		} else {
			for (int y = inicio[i]; y <= fin[i]; y++) {
				gotoxy(OFFSET_X + fijo[i], OFFSET_Y + y);
				cout << "#";
			}
		}
	}
	color(7);
}

int cargarNivelUnJugador(int nivel, int tipo[], int fijo[], int inicio[], int fin[], int &totalSeg,
						 int obsX[], int obsY[], int obsDir[], int obsMin[], int obsMax[], int obsEje[], int &totalObs,
						 bool &tienePuerta, int &puertaX, int &puertaY1, int &puertaY2) {
	totalSeg = 0;
	totalObs = 0;
	tienePuerta = false;
	puertaX = 48;
	puertaY1 = 15;
	puertaY2 = 18;
	
	if (nivel >= 1) {
		tipo[totalSeg] = 1; fijo[totalSeg] = 10; inicio[totalSeg] = 1;  fin[totalSeg] = 12; totalSeg++;
		tipo[totalSeg] = 1; fijo[totalSeg] = 22; inicio[totalSeg] = 6;  fin[totalSeg] = 18; totalSeg++;
		tipo[totalSeg] = 0; fijo[totalSeg] = 5;  inicio[totalSeg] = 28; fin[totalSeg] = 48; totalSeg++;
		tipo[totalSeg] = 1; fijo[totalSeg] = 36; inicio[totalSeg] = 9;  fin[totalSeg] = 18; totalSeg++;
	}
	if (nivel >= 2) {
		tipo[totalSeg] = 0; fijo[totalSeg] = 14; inicio[totalSeg] = 4;  fin[totalSeg] = 18; totalSeg++;
		tipo[totalSeg] = 0; fijo[totalSeg] = 11; inicio[totalSeg] = 40; fin[totalSeg] = 54; totalSeg++;
	}
	if (nivel >= 4) {
		tipo[totalSeg] = 0; fijo[totalSeg] = 3;  inicio[totalSeg] = 14; fin[totalSeg] = 24; totalSeg++;
		tipo[totalSeg] = 1; fijo[totalSeg] = 14; inicio[totalSeg] = 3;  fin[totalSeg] = 10; totalSeg++;
		tipo[totalSeg] = 0; fijo[totalSeg] = 15; inicio[totalSeg] = 25; fin[totalSeg] = 33; totalSeg++;
	}
	if (nivel >= 6) {
		tipo[totalSeg] = 1; fijo[totalSeg] = 45; inicio[totalSeg] = 1;  fin[totalSeg] = 8;  totalSeg++;
		tipo[totalSeg] = 0; fijo[totalSeg] = 14; inicio[totalSeg] = 45; fin[totalSeg] = 54; totalSeg++;
		tienePuerta = true;
	}
	if (nivel >= 8) {
		tipo[totalSeg] = 0; fijo[totalSeg] = 8;  inicio[totalSeg] = 25; fin[totalSeg] = 33; totalSeg++;
		tipo[totalSeg] = 1; fijo[totalSeg] = 30; inicio[totalSeg] = 11; fin[totalSeg] = 16; totalSeg++;
		tipo[totalSeg] = 0; fijo[totalSeg] = 17; inicio[totalSeg] = 6;  fin[totalSeg] = 19; totalSeg++;
	}
	
	int velocidadMs = 300;
	if (nivel == 1) {
		totalObs = 0;
		velocidadMs = 300;
	} else if (nivel <= 3) {
		totalObs = (nivel == 2) ? 1 : 2;
		velocidadMs = 300;
		obsX[0] = 12; obsY[0] = 8;  obsDir[0] = 1; obsMin[0] = 12; obsMax[0] = 20; obsEje[0] = 0;
		obsX[1] = 26; obsY[1] = 12; obsDir[1] = 1; obsMin[1] = 24; obsMax[1] = 34; obsEje[1] = 0;
	} else if (nivel <= 5) {
		totalObs = (nivel == 4) ? 2 : 3;
		velocidadMs = 200;
		obsX[0] = 12; obsY[0] = 8;  obsDir[0] = 1; obsMin[0] = 12; obsMax[0] = 20; obsEje[0] = 0;
		obsX[1] = 26; obsY[1] = 7;  obsDir[1] = 1; obsMin[1] = 7;  obsMax[1] = 13; obsEje[1] = 1;
		obsX[2] = 38; obsY[2] = 15; obsDir[2] = 1; obsMin[2] = 38; obsMax[2] = 52; obsEje[2] = 0;
	} else if (nivel <= 7) {
		totalObs = (nivel == 6) ? 3 : 4;
		velocidadMs = 150;
		obsX[0] = 12; obsY[0] = 8;  obsDir[0] = 1; obsMin[0] = 12; obsMax[0] = 20; obsEje[0] = 0;
		obsX[1] = 26; obsY[1] = 7;  obsDir[1] = 1; obsMin[1] = 7;  obsMax[1] = 13; obsEje[1] = 1;
		obsX[2] = 38; obsY[2] = 16; obsDir[2] = 1; obsMin[2] = 38; obsMax[2] = 46; obsEje[2] = 0;
		obsX[3] = 42; obsY[3] = 2;  obsDir[3] = 1; obsMin[3] = 2;  obsMax[3] = 9;  obsEje[3] = 1;
	} else if (nivel <= 9) {
		totalObs = (nivel == 8) ? 4 : 5;
		velocidadMs = 100;
		obsX[0] = 12; obsY[0] = 11; obsDir[0] = 1; obsMin[0] = 12; obsMax[0] = 20; obsEje[0] = 0;
		obsX[1] = 24; obsY[1] = 7;  obsDir[1] = 1; obsMin[1] = 7;  obsMax[1] = 14; obsEje[1] = 1;
		obsX[2] = 38; obsY[2] = 16; obsDir[2] = 1; obsMin[2] = 38; obsMax[2] = 46; obsEje[2] = 0;
		obsX[3] = 42; obsY[3] = 2;  obsDir[3] = 1; obsMin[3] = 2;  obsMax[3] = 9;  obsEje[3] = 1;
		obsX[4] = 3;  obsY[4] = 15; obsDir[4] = 1; obsMin[4] = 3;  obsMax[4] = 19; obsEje[4] = 0;
	} else {
		totalObs = 6;
		velocidadMs = 70;
		obsX[0] = 12; obsY[0] = 11; obsDir[0] = 1; obsMin[0] = 12; obsMax[0] = 20; obsEje[0] = 0;
		obsX[1] = 24; obsY[1] = 7;  obsDir[1] = 1; obsMin[1] = 7;  obsMax[1] = 14; obsEje[1] = 1;
		obsX[2] = 38; obsY[2] = 16; obsDir[2] = 1; obsMin[2] = 38; obsMax[2] = 46; obsEje[2] = 0;
		obsX[3] = 42; obsY[3] = 2;  obsDir[3] = 1; obsMin[3] = 2;  obsMax[3] = 9;  obsEje[3] = 1;
		obsX[4] = 3;  obsY[4] = 15; obsDir[4] = 1; obsMin[4] = 3;  obsMax[4] = 19; obsEje[4] = 0;
		obsX[5] = 48; obsY[5] = 7;  obsDir[5] = 1; obsMin[5] = 47; obsMax[5] = 54; obsEje[5] = 0;
	}
	
	return velocidadMs;
						 }
						 
						 void moverObstaculos(int obsX[], int obsY[], int obsDir[], const int obsMin[], const int obsMax[], const int obsEje[], int totalObs) {
							 for (int i = 0; i < totalObs; i++) {
								 gotoxy(OFFSET_X + obsX[i], OFFSET_Y + obsY[i]);
								 cout << " ";
								 
								 if (obsEje[i] == 0) {
									 obsX[i] += obsDir[i];
									 if (obsX[i] >= obsMax[i] || obsX[i] <= obsMin[i]) {
										 obsDir[i] = -obsDir[i];
									 }
								 } else {
									 obsY[i] += obsDir[i];
									 if (obsY[i] >= obsMax[i] || obsY[i] <= obsMin[i]) {
										 obsDir[i] = -obsDir[i];
									 }
								 }
								 
								 color(12);
								 gotoxy(OFFSET_X + obsX[i], OFFSET_Y + obsY[i]);
								 cout << "X";
								 color(7);
							 }
						 }
						 
						 bool jugarNivel(int nivel, char charJ1, int &vidas, bool &escPresionado) {
							 int tipo[MAX_SEGMENTOS], fijo[MAX_SEGMENTOS], inicio[MAX_SEGMENTOS], fin[MAX_SEGMENTOS];
							 int totalSeg = 0;
							 int obsX[MAX_OBSTACULOS], obsY[MAX_OBSTACULOS], obsDir[MAX_OBSTACULOS];
							 int obsMin[MAX_OBSTACULOS], obsMax[MAX_OBSTACULOS], obsEje[MAX_OBSTACULOS];
							 int totalObs = 0;
							 bool tienePuerta = false;
							 int puertaX = 0, puertaY1 = 0, puertaY2 = 0;
							 
							 int velocidadObsMs = cargarNivelUnJugador(nivel, tipo, fijo, inicio, fin, totalSeg,
																	   obsX, obsY, obsDir, obsMin, obsMax, obsEje, totalObs,
												  tienePuerta, puertaX, puertaY1, puertaY2);
							 
							 const int iniX = 2, iniY = 2;
							 const int metaX = ANCHO_MAPA - 3, metaY = ALTO_MAPA - 3;
							 int px = iniX, py = iniY;
							 bool puertaCerrada = false;
							 time_t inicioTiempo = time(0);
							 int acumuladoObsMs = 0;
							 int acumuladoPuertaMs = 0;
							 
							 limpiarPantalla();
							 dibujarMapaSegmentos(tipo, fijo, inicio, fin, totalSeg);
							 
							 color(14);
							 gotoxy(OFFSET_X + metaX, OFFSET_Y + metaY);
							 cout << "M";
							 
							 color(10);
							 gotoxy(OFFSET_X + px, OFFSET_Y + py);
							 cout << charJ1;
							 
							 for (int i = 0; i < totalObs; i++) {
								 color(12);
								 gotoxy(OFFSET_X + obsX[i], OFFSET_Y + obsY[i]);
								 cout << "X";
							 }
							 color(7);
							 
							 gotoxy(OFFSET_X, OFFSET_Y + ALTO_MAPA + 1);
							 cout << "Llegue a M (" << charJ1 << ") | WASD/Flechas | X=Enemigo | ==Puerta";
							 
							 while (true) {
								 int segTranscurridos = static_cast<int>(time(0) - inicioTiempo);
								 color(15);
								 gotoxy(OFFSET_X, 0);
								 if (nivel == 10) {
									 int restante = 60 - segTranscurridos;
									 if (restante < 0) restante = 0;
									 cout << "NIVEL " << nivel << "/10  VIDAS: " << vidas << "  LIMITE: " << restante << "s  [ESC] Menu   ";
									 if (restante == 0) {
										 vidas = 0;
										 return false;
									 }
								 } else {
									 cout << "NIVEL " << nivel << "/10  VIDAS: " << vidas << "  TIEMPO: " << segTranscurridos << "s  [ESC] Menu   ";
								 }
								 color(7);
								 
								 if (teclaDisponible()) {
									 int tecla = leerTecla();
									 int nx = px, ny = py;
									 if (tecla == 0 || tecla == 224) {
										 tecla = leerTecla();
										 if (tecla == 72) ny--;
										 else if (tecla == 80) ny++;
										 else if (tecla == 75) nx--;
										 else if (tecla == 77) nx++;
									 } else if (tecla == 27) {
										 escPresionado = true;
										 return false;
									 } else {
										 if (tecla == 'w' || tecla == 'W') ny--;
										 else if (tecla == 's' || tecla == 'S') ny++;
										 else if (tecla == 'a' || tecla == 'A') nx--;
										 else if (tecla == 'd' || tecla == 'D') nx++;
									 }
									 
									 bool bloqueadoPuerta = (tienePuerta && puertaCerrada && nx == puertaX && ny >= puertaY1 && ny <= puertaY2);
									 if (!esParedSegmento(nx, ny, tipo, fijo, inicio, fin, totalSeg) && !bloqueadoPuerta) {
										 gotoxy(OFFSET_X + px, OFFSET_Y + py);
										 cout << " ";
										 px = nx;
										 py = ny;
										 color(10);
										 gotoxy(OFFSET_X + px, OFFSET_Y + py);
										 cout << charJ1;
										 color(7);
									 }
								 }
								 
								 if (tienePuerta) {
									 acumuladoPuertaMs += 25;
									 if (acumuladoPuertaMs >= 2000) {
										 acumuladoPuertaMs = 0;
										 puertaCerrada = !puertaCerrada;
										 for (int y = puertaY1; y <= puertaY2; y++) {
											 gotoxy(OFFSET_X + puertaX, OFFSET_Y + y);
											 if (puertaCerrada) {
												 color(14);
												 cout << "=";
											 } else {
												 cout << " ";
											 }
										 }
										 color(7);
									 }
								 }
								 
								 acumuladoObsMs += 25;
								 if (acumuladoObsMs >= velocidadObsMs) {
									 acumuladoObsMs = 0;
									 moverObstaculos(obsX, obsY, obsDir, obsMin, obsMax, obsEje, totalObs);
									 
									 if (tienePuerta && puertaCerrada) {
										 color(14);
										 for (int y = puertaY1; y <= puertaY2; y++) {
											 gotoxy(OFFSET_X + puertaX, OFFSET_Y + y);
											 cout << "=";
										 }
										 color(7);
									 }
								 }
								 
								 for (int i = 0; i < totalObs; i++) {
									 if (px == obsX[i] && py == obsY[i]) {
										 vidas--;
										 if (vidas <= 0) {
											 return false;
										 }
										 gotoxy(OFFSET_X + px, OFFSET_Y + py);
										 color(12);
										 cout << "X";
										 px = iniX;
										 py = iniY;
										 color(10);
										 gotoxy(OFFSET_X + px, OFFSET_Y + py);
										 cout << charJ1;
										 color(7);
										 pausaMs(350);
										 break;
									 }
								 }
								 
								 if (px == metaX && py == metaY) {
									 color(10);
									 gotoxy(OFFSET_X, OFFSET_Y + ALTO_MAPA + 1);
									 cout << "Nivel " << nivel << " completado! Avanzando...                  ";
									 color(7);
									 pausaMs(900);
									 return true;
								 }
								 
								 pausaMs(25);
							 }
						 }
						 
						 void ejecutarModoUnJugador(char charJ1, int &recordNivel) {
							 int vidas = 3;
							 int nivel = 1;
							 bool escPresionado = false;
							 
							 while (nivel <= 10 && vidas > 0 && !escPresionado) {
								 bool superado = jugarNivel(nivel, charJ1, vidas, escPresionado);
								 if (superado) {
									 if (nivel > recordNivel) recordNivel = nivel;
									 nivel++;
								 }
							 }
							 
							 if (escPresionado) {
								 return;
							 } else if (nivel > 10) {
								 pantallaFinal("=== VICTORIA TOTAL ===", "Superaste los 10 niveles del laberinto!", 10);
							 } else {
								 pantallaFinal("=== FIN DEL JUEGO ===", "Te quedaste sin vidas en el laberinto.", 12);
							 }
						 }
						 
						 bool boostActivo(time_t inicioBoost) {
							 return (time(0) - inicioBoost) < 10;
						 }
						 
						 void cargarMapaDuelo(int mapa, int tipo[], int fijo[], int inicio[], int fin[], int &totalSeg) {
							 totalSeg = 0;
							 if (mapa == 1) {
								 tipo[totalSeg] = 0; fijo[totalSeg] = 4;  inicio[totalSeg] = 8;  fin[totalSeg] = 22; totalSeg++;
								 tipo[totalSeg] = 0; fijo[totalSeg] = 4;  inicio[totalSeg] = 33; fin[totalSeg] = 47; totalSeg++;
								 tipo[totalSeg] = 0; fijo[totalSeg] = 15; inicio[totalSeg] = 8;  fin[totalSeg] = 22; totalSeg++;
								 tipo[totalSeg] = 0; fijo[totalSeg] = 15; inicio[totalSeg] = 33; fin[totalSeg] = 47; totalSeg++;
								 tipo[totalSeg] = 1; fijo[totalSeg] = 14; inicio[totalSeg] = 7;  fin[totalSeg] = 12; totalSeg++;
								 tipo[totalSeg] = 1; fijo[totalSeg] = 41; inicio[totalSeg] = 7;  fin[totalSeg] = 12; totalSeg++;
							 } else if (mapa == 2) {
								 tipo[totalSeg] = 0; fijo[totalSeg] = 4;  inicio[totalSeg] = 6;  fin[totalSeg] = 48; totalSeg++;
								 tipo[totalSeg] = 1; fijo[totalSeg] = 48; inicio[totalSeg] = 4;  fin[totalSeg] = 14; totalSeg++;
								 tipo[totalSeg] = 0; fijo[totalSeg] = 15; inicio[totalSeg] = 10; fin[totalSeg] = 48; totalSeg++;
								 tipo[totalSeg] = 1; fijo[totalSeg] = 10; inicio[totalSeg] = 8;  fin[totalSeg] = 15; totalSeg++;
								 tipo[totalSeg] = 0; fijo[totalSeg] = 8;  inicio[totalSeg] = 10; fin[totalSeg] = 36; totalSeg++;
							 } else {
								 tipo[totalSeg] = 1; fijo[totalSeg] = 18; inicio[totalSeg] = 2;  fin[totalSeg] = 7;  totalSeg++;
								 tipo[totalSeg] = 1; fijo[totalSeg] = 18; inicio[totalSeg] = 12; fin[totalSeg] = 17; totalSeg++;
								 tipo[totalSeg] = 1; fijo[totalSeg] = 37; inicio[totalSeg] = 2;  fin[totalSeg] = 7;  totalSeg++;
								 tipo[totalSeg] = 1; fijo[totalSeg] = 37; inicio[totalSeg] = 12; fin[totalSeg] = 17; totalSeg++;
								 tipo[totalSeg] = 0; fijo[totalSeg] = 6;  inicio[totalSeg] = 22; fin[totalSeg] = 33; totalSeg++;
								 tipo[totalSeg] = 0; fijo[totalSeg] = 13; inicio[totalSeg] = 22; fin[totalSeg] = 33; totalSeg++;
							 }
						 }
						 
						 void generarPuntoAleatorio(int &px, int &py, int jx, int jy,
													const int ex[], const int ey[], int totalEnemigos,
								  const int tipo[], const int fijo[], const int inicio[], const int fin[], int totalSeg) {
							 bool valido = false;
							 int intentos = 0;
							 while (!valido && intentos < 500) {
								 intentos++;
								 px = 1 + rand() % (ANCHO_MAPA - 2);
								 py = 1 + rand() % (ALTO_MAPA - 2);
								 
								 if (esParedSegmento(px, py, tipo, fijo, inicio, fin, totalSeg)) continue;
								 if (px == jx && py == jy) continue;
								 
								 bool chocaEnemigo = false;
								 for (int i = 0; i < totalEnemigos; i++) {
									 if (px == ex[i] && py == ey[i]) {
										 chocaEnemigo = true;
										 break;
									 }
								 }
								 if (!chocaEnemigo) valido = true;
							 }
								  }
								  
								  bool generarEnemigoInfinito(int ex[], int ey[], int edx[], int edy[], int &totalEnemigos,
															  int jx, int jy,
									  const int tipo[], const int fijo[], const int inicio[], const int fin[], int totalSeg) {
									  if (totalEnemigos >= MAX_ENEMIGOS_INF) return false;
									  
									  int nx = 0, ny = 0;
									  bool valido = false;
									  for (int intento = 0; intento < 300; intento++) {
										  nx = 1 + rand() % (ANCHO_MAPA - 2);
										  ny = 1 + rand() % (ALTO_MAPA - 2);
										  
										  if (esParedSegmento(nx, ny, tipo, fijo, inicio, fin, totalSeg)) continue;
										  int distMan = abs(nx - jx) + abs(ny - jy);
										  if (distMan < 8) continue;
										  
										  bool ocupado = false;
										  for (int i = 0; i < totalEnemigos; i++) {
											  if (nx == ex[i] && ny == ey[i]) {
												  ocupado = true;
												  break;
											  }
										  }
										  if (!ocupado) {
											  valido = true;
											  break;
										  }
									  }
									  
									  if (!valido) return false;
									  
									  int idx = totalEnemigos;
									  ex[idx] = nx;
									  ey[idx] = ny;
									  
									  int dirsX[4] = { 1, -1, 0, 0 };
									  int dirsY[4] = { 0, 0, 1, -1 };
									  int dirElegida = rand() % 4;
									  for (int d = 0; d < 4; d++) {
										  int prueba = (dirElegida + d) % 4;
										  if (!esParedSegmento(nx + dirsX[prueba], ny + dirsY[prueba], tipo, fijo, inicio, fin, totalSeg)) {
											  edx[idx] = dirsX[prueba];
											  edy[idx] = dirsY[prueba];
											  totalEnemigos++;
											  return true;
										  }
									  }
									  
									  edx[idx] = 1;
									  edy[idx] = 0;
									  totalEnemigos++;
									  return true;
									  }
									  
									  void jugarModoInfinito(int mapaElegido, char charJ1, int &recordInfinitoPts) {
										  int tipo[MAX_SEGMENTOS], fijo[MAX_SEGMENTOS], inicio[MAX_SEGMENTOS], fin[MAX_SEGMENTOS];
										  int totalSeg = 0;
										  cargarMapaDuelo(mapaElegido, tipo, fijo, inicio, fin, totalSeg);
										  
										  int jx = 2, jy = 2;
										  int puntos = 0;
										  int siguienteUmbral = PUNTOS_POR_ENEMIGO;
										  
										  int ex[MAX_ENEMIGOS_INF], ey[MAX_ENEMIGOS_INF], edx[MAX_ENEMIGOS_INF], edy[MAX_ENEMIGOS_INF];
										  int totalEnemigos = 0;
										  
										  ex[0] = ANCHO_MAPA - 4;
										  ey[0] = ALTO_MAPA - 4;
										  edx[0] = -1;
										  edy[0] = 0;
										  if (esParedSegmento(ex[0], ey[0], tipo, fijo, inicio, fin, totalSeg)) {
											  ex[0] = 25;
											  ey[0] = 10;
										  }
										  totalEnemigos = 1;
										  
										  int ptoX = 0, ptoY = 0;
										  generarPuntoAleatorio(ptoX, ptoY, jx, jy, ex, ey, totalEnemigos, tipo, fijo, inicio, fin, totalSeg);
										  
										  limpiarPantalla();
										  dibujarMapaSegmentos(tipo, fijo, inicio, fin, totalSeg);
										  
										  color(14);
										  gotoxy(OFFSET_X + ptoX, OFFSET_Y + ptoY);
										  cout << "*";
										  
										  color(12);
										  gotoxy(OFFSET_X + ex[0], OFFSET_Y + ey[0]);
										  cout << "X";
										  
										  color(10);
										  gotoxy(OFFSET_X + jx, OFFSET_Y + jy);
										  cout << charJ1;
										  color(7);
										  
										  gotoxy(OFFSET_X, OFFSET_Y + ALTO_MAPA + 1);
										  cout << "WASD/Flechas | * Punto (+10) | Cada " << PUNTOS_POR_ENEMIGO << " pts: +1 X | [ESC] Menu";
										  
										  int acumuladoEnemigosMs = 0;
										  time_t inicioPartida = time(0);
										  
										  while (true) {
											  int velEnemigoMs = 170 - (totalEnemigos - 1) * 6;
											  if (velEnemigoMs < 70) velEnemigoMs = 70;
											  
											  int seg = static_cast<int>(time(0) - inicioPartida);
											  color(15);
											  gotoxy(OFFSET_X, 0);
											  cout << "INFINITO M" << mapaElegido << " | PTS: " << puntos
											  << " | ENEMIGOS: " << totalEnemigos << "/" << MAX_ENEMIGOS_INF
											  << " | T: " << seg << "s | [ESC]   ";
											  color(7);
											  
											  if (teclaDisponible()) {
												  int tecla = leerTecla();
												  int nx = jx, ny = jy;
												  if (tecla == 27) {
													  if (puntos > recordInfinitoPts) recordInfinitoPts = puntos;
													  return;
												  } else if (tecla == 0 || tecla == 224) {
													  tecla = leerTecla();
													  if (tecla == 72) ny--;
													  else if (tecla == 80) ny++;
													  else if (tecla == 75) nx--;
													  else if (tecla == 77) nx++;
												  } else {
													  if (tecla == 'w' || tecla == 'W') ny--;
													  else if (tecla == 's' || tecla == 'S') ny++;
													  else if (tecla == 'a' || tecla == 'A') nx--;
													  else if (tecla == 'd' || tecla == 'D') nx++;
												  }
												  
												  if ((nx != jx || ny != jy) && !esParedSegmento(nx, ny, tipo, fijo, inicio, fin, totalSeg)) {
													  gotoxy(OFFSET_X + jx, OFFSET_Y + jy);
													  cout << " ";
													  jx = nx;
													  jy = ny;
													  color(10);
													  gotoxy(OFFSET_X + jx, OFFSET_Y + jy);
													  cout << charJ1;
													  color(7);
												  }
											  }
											  
											  if (jx == ptoX && jy == ptoY) {
												  puntos += 10;
												  if (puntos > recordInfinitoPts) recordInfinitoPts = puntos;
												  
												  while (puntos >= siguienteUmbral && totalEnemigos < MAX_ENEMIGOS_INF) {
													  if (generarEnemigoInfinito(ex, ey, edx, edy, totalEnemigos, jx, jy, tipo, fijo, inicio, fin, totalSeg)) {
														  int nuevoIdx = totalEnemigos - 1;
														  color(12);
														  gotoxy(OFFSET_X + ex[nuevoIdx], OFFSET_Y + ey[nuevoIdx]);
														  cout << "X";
														  color(7);
													  }
													  siguienteUmbral += PUNTOS_POR_ENEMIGO;
												  }
												  
												  generarPuntoAleatorio(ptoX, ptoY, jx, jy, ex, ey, totalEnemigos, tipo, fijo, inicio, fin, totalSeg);
												  color(14);
												  gotoxy(OFFSET_X + ptoX, OFFSET_Y + ptoY);
												  cout << "*";
												  color(7);
											  }
											  
											  acumuladoEnemigosMs += 25;
											  if (acumuladoEnemigosMs >= velEnemigoMs) {
												  acumuladoEnemigosMs = 0;
												  for (int i = 0; i < totalEnemigos; i++) {
													  gotoxy(OFFSET_X + ex[i], OFFSET_Y + ey[i]);
													  if (ex[i] == ptoX && ey[i] == ptoY) {
														  color(14);
														  cout << "*";
														  color(7);
													  } else {
														  cout << " ";
													  }
													  
													  int destX = ex[i] + edx[i];
													  int destY = ey[i] + edy[i];
													  if (esParedSegmento(destX, destY, tipo, fijo, inicio, fin, totalSeg)) {
														  if (!esParedSegmento(ex[i] - edx[i], ey[i] - edy[i], tipo, fijo, inicio, fin, totalSeg)) {
															  edx[i] = -edx[i];
															  edy[i] = -edy[i];
														  } else {
															  int dirsX[4] = { 1, -1, 0, 0 };
															  int dirsY[4] = { 0, 0, 1, -1 };
															  int startD = rand() % 4;
															  for (int d = 0; d < 4; d++) {
																  int p = (startD + d) % 4;
																  if (!esParedSegmento(ex[i] + dirsX[p], ey[i] + dirsY[p], tipo, fijo, inicio, fin, totalSeg)) {
																	  edx[i] = dirsX[p];
																	  edy[i] = dirsY[p];
																	  break;
																  }
															  }
														  }
														  destX = ex[i] + edx[i];
														  destY = ey[i] + edy[i];
													  }
													  
													  if (!esParedSegmento(destX, destY, tipo, fijo, inicio, fin, totalSeg)) {
														  ex[i] = destX;
														  ey[i] = destY;
													  }
													  
													  color(12);
													  gotoxy(OFFSET_X + ex[i], OFFSET_Y + ey[i]);
													  cout << "X";
													  color(7);
												  }
											  }
											  
											  for (int i = 0; i < totalEnemigos; i++) {
												  if (jx == ex[i] && jy == ey[i]) {
													  if (puntos > recordInfinitoPts) recordInfinitoPts = puntos;
													  pantallaFinal("=== FIN MODO INFINITO ===", "Un enemigo 'X' te atrapo en el mapa!", 12);
													  return;
												  }
											  }
											  
											  pausaMs(25);
										  }
									  }
									  
									  void jugarDuelo(int mapa, char charJ1, char charJ2) {
										  int tipo[MAX_SEGMENTOS], fijo[MAX_SEGMENTOS], inicio[MAX_SEGMENTOS], fin[MAX_SEGMENTOS];
										  int totalSeg = 0;
										  cargarMapaDuelo(mapa, tipo, fijo, inicio, fin, totalSeg);
										  
										  int x1 = 2, y1 = 2;
										  int x2 = ANCHO_MAPA - 3, y2 = 2;
										  int metaX = ANCHO_MAPA / 2, metaY = (mapa == 1) ? 17 : 11;
										  int boostX = ANCHO_MAPA / 2, boostY = (mapa == 1) ? 9 : 6;
										  bool boostEnMapa = true;
										  int portadorBoost = 0;
										  time_t tiempoBoost = 0;
										  
										  limpiarPantalla();
										  dibujarMapaSegmentos(tipo, fijo, inicio, fin, totalSeg);
										  
										  color(14);
										  gotoxy(OFFSET_X + metaX, OFFSET_Y + metaY);
										  cout << "M";
										  
										  color(13);
										  gotoxy(OFFSET_X + boostX, OFFSET_Y + boostY);
										  cout << "+";
										  
										  color(10);
										  gotoxy(OFFSET_X + x1, OFFSET_Y + y1);
										  cout << charJ1;
										  
										  color(11);
										  gotoxy(OFFSET_X + x2, OFFSET_Y + y2);
										  cout << charJ2;
										  color(7);
										  
										  gotoxy(OFFSET_X, OFFSET_Y + ALTO_MAPA + 1);
										  cout << "J1 '" << charJ1 << "' (WASD) vs J2 '" << charJ2 << "' (Flechas) | M=Meta +=Boost [ESC]";
										  
										  while (true) {
											  if (portadorBoost != 0 && !boostActivo(tiempoBoost)) {
												  portadorBoost = 0;
												  color(10);
												  gotoxy(OFFSET_X + x1, OFFSET_Y + y1); cout << charJ1;
												  color(11);
												  gotoxy(OFFSET_X + x2, OFFSET_Y + y2); cout << charJ2;
												  color(7);
											  }
											  
											  gotoxy(OFFSET_X, 0);
											  if (portadorBoost != 0) {
												  int resta = 10 - static_cast<int>(time(0) - tiempoBoost);
												  color(12);
												  cout << "DUELO M" << mapa << " | BOOST J" << portadorBoost << ": " << resta << "s (elimina al rival!)     ";
											  } else {
												  color(15);
												  cout << "DUELO M" << mapa << " | J1 '" << charJ1 << "': Verde | J2 '" << charJ2 << "': Celeste | Sin boost  ";
											  }
											  color(7);
											  
											  if (teclaDisponible()) {
												  int tecla = leerTecla();
												  if (tecla == 27) {
													  return;
												  } else if (tecla == 0 || tecla == 224) {
													  tecla = leerTecla();
													  int nx2 = x2, ny2 = y2;
													  if (tecla == 72) ny2--;
													  else if (tecla == 80) ny2++;
													  else if (tecla == 75) nx2--;
													  else if (tecla == 77) nx2++;
													  
													  if (nx2 != x2 || ny2 != y2) {
														  if (esParedSegmento(nx2, ny2, tipo, fijo, inicio, fin, totalSeg)) {
															  pantallaFinal("=== GANA JUGADOR 1 ===", "Jugador 2 choco contra una pared!", 10);
															  return;
														  }
														  if (nx2 == x1 && ny2 == y1) {
															  if (portadorBoost == 2) {
																  pantallaFinal("=== GANA JUGADOR 2 ===", "Jugador 2 elimino a J1 usando el BOOST!", 11);
																  return;
															  } else if (portadorBoost == 1) {
																  pantallaFinal("=== GANA JUGADOR 1 ===", "Jugador 2 toco a J1 mientras tenia BOOST!", 10);
																  return;
															  }
														  } else {
															  gotoxy(OFFSET_X + x2, OFFSET_Y + y2);
															  cout << " ";
															  x2 = nx2;
															  y2 = ny2;
															  color(portadorBoost == 2 ? 12 : 11);
															  gotoxy(OFFSET_X + x2, OFFSET_Y + y2);
															  cout << charJ2;
															  color(7);
														  }
													  }
												  } else {
													  int nx1 = x1, ny1 = y1;
													  if (tecla == 'w' || tecla == 'W') ny1--;
													  else if (tecla == 's' || tecla == 'S') ny1++;
													  else if (tecla == 'a' || tecla == 'A') nx1--;
													  else if (tecla == 'd' || tecla == 'D') nx1++;
													  
													  if (nx1 != x1 || ny1 != y1) {
														  if (esParedSegmento(nx1, ny1, tipo, fijo, inicio, fin, totalSeg)) {
															  pantallaFinal("=== GANA JUGADOR 2 ===", "Jugador 1 choco contra una pared!", 11);
															  return;
														  }
														  if (nx1 == x2 && ny1 == y2) {
															  if (portadorBoost == 1) {
																  pantallaFinal("=== GANA JUGADOR 1 ===", "Jugador 1 elimino a J2 usando el BOOST!", 10);
																  return;
															  } else if (portadorBoost == 2) {
																  pantallaFinal("=== GANA JUGADOR 2 ===", "Jugador 1 toco a J2 mientras tenia BOOST!", 11);
																  return;
															  }
														  } else {
															  gotoxy(OFFSET_X + x1, OFFSET_Y + y1);
															  cout << " ";
															  x1 = nx1;
															  y1 = ny1;
															  color(portadorBoost == 1 ? 12 : 10);
															  gotoxy(OFFSET_X + x1, OFFSET_Y + y1);
															  cout << charJ1;
															  color(7);
														  }
													  }
												  }
												  
												  if (boostEnMapa && x1 == boostX && y1 == boostY) {
													  boostEnMapa = false;
													  portadorBoost = 1;
													  tiempoBoost = time(0);
													  color(12);
													  gotoxy(OFFSET_X + x1, OFFSET_Y + y1); cout << charJ1;
													  color(7);
												  } else if (boostEnMapa && x2 == boostX && y2 == boostY) {
													  boostEnMapa = false;
													  portadorBoost = 2;
													  tiempoBoost = time(0);
													  color(12);
													  gotoxy(OFFSET_X + x2, OFFSET_Y + y2); cout << charJ2;
													  color(7);
												  }
												  
												  if (x1 == metaX && y1 == metaY) {
													  pantallaFinal("=== GANA JUGADOR 1 ===", "Jugador 1 llego primero a la meta!", 10);
													  return;
												  }
												  if (x2 == metaX && y2 == metaY) {
													  pantallaFinal("=== GANA JUGADOR 2 ===", "Jugador 2 llego primero a la meta!", 11);
													  return;
												  }
											  }
											  
											  pausaMs(20);
										  }
									  }
									  
									  bool chocaSnake(const int cx[], const int cy[], int largo, const int bx[], const int by[], int numBloques) {
										  if (cx[0] <= 0 || cx[0] >= ANCHO_MAPA - 1 || cy[0] <= 0 || cy[0] >= ALTO_MAPA - 1) {
											  return true;
										  }
										  for (int i = 1; i < largo; i++) {
											  if (cx[0] == cx[i] && cy[0] == cy[i]) return true;
										  }
										  for (int b = 0; b < numBloques; b++) {
											  if (cx[0] >= bx[b] && cx[0] <= bx[b] + 2 && cy[0] >= by[b] && cy[0] <= by[b] + 1) {
												  return true;
											  }
										  }
										  return false;
									  }
									  
									  void generarFruta(int &fx, int &fy, const int cx[], const int cy[], int largo, const int bx[], const int by[], int numBloques) {
										  bool libre = false;
										  while (!libre) {
											  libre = true;
											  fx = 2 + rand() % (ANCHO_MAPA - 4);
											  fy = 2 + rand() % (ALTO_MAPA - 4);
											  
											  for (int i = 0; i < largo; i++) {
												  if (fx == cx[i] && fy == cy[i]) libre = false;
											  }
											  for (int b = 0; b < numBloques; b++) {
												  if (fx >= bx[b] && fx <= bx[b] + 2 && fy >= by[b] && fy <= by[b] + 1) {
													  libre = false;
												  }
											  }
										  }
									  }
									  
									  void jugarSnake(char charJ1, int &recordSnakePts) {
										  int puntos = 0;
										  
										  for (int nivel = 1; nivel <= 3; nivel++) {
											  int velocidadMs = (nivel == 1) ? 90 : ((nivel == 2) ? 65 : 40);
											  int puntosPorFruta = nivel * 10;
											  int numBloques = (nivel == 1) ? 0 : ((nivel == 2) ? 4 : 8);
											  
											  int bx[8] = { 10, 40, 10, 40, 25, 25, 18, 34 };
											  int by[8] = { 4,  4,  14, 14, 4,  14, 9,  9 };
											  
											  int cx[MAX_SNAKE], cy[MAX_SNAKE];
											  int largo = 4;
											  int dx = 1, dy = 0;
											  int frutasComidas = 0;
											  
											  for (int i = 0; i < largo; i++) {
												  cx[i] = 26 - i;
												  cy[i] = 10;
											  }
											  
											  int dummyTipo[1], dummyFijo[1], dummyIni[1], dummyFin[1];
											  limpiarPantalla();
											  dibujarMapaSegmentos(dummyTipo, dummyFijo, dummyIni, dummyFin, 0);
											  
											  color(14);
											  for (int b = 0; b < numBloques; b++) {
												  for (int dyB = 0; dyB < 2; dyB++) {
													  gotoxy(OFFSET_X + bx[b], OFFSET_Y + by[b] + dyB);
													  cout << "###";
												  }
											  }
											  
											  int fx = 0, fy = 0;
											  generarFruta(fx, fy, cx, cy, largo, bx, by, numBloques);
											  color(12);
											  gotoxy(OFFSET_X + fx, OFFSET_Y + fy);
											  cout << "*";
											  color(7);
											  
											  gotoxy(OFFSET_X, OFFSET_Y + ALTO_MAPA + 1);
											  cout << charJ1 << " Cabeza | o Cuerpo | * Fruta | ### Bloque | [ESC] Menu";
											  
											  while (frutasComidas < 10) {
												  color(15);
												  gotoxy(OFFSET_X, 0);
												  cout << "SNAKE NV." << nivel << "/3 | FRUTAS: " << frutasComidas << "/10 | PTS: " << puntos << " | VEL: " << velocidadMs << "ms   ";
												  color(7);
												  
												  if (teclaDisponible()) {
													  int tecla = leerTecla();
													  if (tecla == 27) {
														  if (puntos > recordSnakePts) recordSnakePts = puntos;
														  return;
													  } else if (tecla == 0 || tecla == 224) {
														  tecla = leerTecla();
														  if (tecla == 72 && dy != 1)  { dx = 0; dy = -1; }
														  else if (tecla == 80 && dy != -1) { dx = 0; dy = 1; }
														  else if (tecla == 75 && dx != 1)  { dx = -1; dy = 0; }
														  else if (tecla == 77 && dx != -1) { dx = 1; dy = 0; }
													  } else {
														  if ((tecla == 'w' || tecla == 'W') && dy != 1)  { dx = 0; dy = -1; }
														  else if ((tecla == 's' || tecla == 'S') && dy != -1) { dx = 0; dy = 1; }
														  else if ((tecla == 'a' || tecla == 'A') && dx != 1)  { dx = -1; dy = 0; }
														  else if ((tecla == 'd' || tecla == 'D') && dx != -1) { dx = 1; dy = 0; }
													  }
												  }
												  
												  int colaAntX = cx[largo - 1];
												  int colaAntY = cy[largo - 1];
												  
												  for (int i = largo - 1; i > 0; i--) {
													  cx[i] = cx[i - 1];
													  cy[i] = cy[i - 1];
												  }
												  cx[0] += dx;
												  cy[0] += dy;
												  
												  if (chocaSnake(cx, cy, largo, bx, by, numBloques)) {
													  if (puntos > recordSnakePts) recordSnakePts = puntos;
													  pantallaFinal("=== FIN DE SNAKE ===", "La serpiente choco! Vuelve a intentarlo.", 12);
													  return;
												  }
												  
												  if (cx[0] == fx && cy[0] == fy) {
													  if (largo < MAX_SNAKE - 1) {
														  cx[largo] = colaAntX;
														  cy[largo] = colaAntY;
														  largo++;
													  }
													  frutasComidas++;
													  puntos += puntosPorFruta;
													  if (puntos > recordSnakePts) recordSnakePts = puntos;
													  
													  if (frutasComidas < 10) {
														  generarFruta(fx, fy, cx, cy, largo, bx, by, numBloques);
														  color(12);
														  gotoxy(OFFSET_X + fx, OFFSET_Y + fy);
														  cout << "*";
													  }
												  } else {
													  gotoxy(OFFSET_X + colaAntX, OFFSET_Y + colaAntY);
													  cout << " ";
												  }
												  
												  color(10);
												  for (int i = 1; i < largo; i++) {
													  gotoxy(OFFSET_X + cx[i], OFFSET_Y + cy[i]);
													  cout << "o";
												  }
												  color(15);
												  gotoxy(OFFSET_X + cx[0], OFFSET_Y + cy[0]);
												  cout << charJ1;
												  color(7);
												  
												  pausaMs(velocidadMs);
											  }
											  
											  if (nivel < 3) {
												  color(10);
												  gotoxy(OFFSET_X, OFFSET_Y + ALTO_MAPA + 1);
												  cout << "Nivel " << nivel << " superado! Preparando siguiente nivel...         ";
												  color(7);
												  pausaMs(1000);
											  }
										  }
										  
										  pantallaFinal("=== SNAKE COMPLETADO ===", "Completaste los 3 niveles de la serpiente!", 10);
									  }
									  
									  void mostrarInstrucciones(char charJ1, char charJ2) {
										  limpiarPantalla();
										  dibujarMarcoBloques(4, 1, 75, 22, BLOQUE_MORADO);
										  
										  const char titulo[] = "=== INSTRUCCIONES Y CONTROLES ===";
										  const char pie[] = "Presiona cualquier tecla para volver...";
										  
										  color(14);
										  gotoxy(calcularCentroX(4, 75, titulo), 3);
										  cout << titulo;
										  
										  color(10);
										  gotoxy(8, 5);
										  cout << "1. UN JUGADOR (10 niveles):";
										  color(7);
										  gotoxy(10, 6);
										  cout << "Mueve '" << charJ1 << "' con WASD/Flechas hasta 'M'. Evita 'X' y '='.";
										  
										  color(11);
										  gotoxy(8, 8);
										  cout << "2. DOS JUGADORES - DUELO:";
										  color(7);
										  gotoxy(10, 9);
										  cout << "J1 '" << charJ1 << "' (WASD) vs J2 '" << charJ2 << "' (Flechas). Meta 'M' o boost '+'.";
										  
										  color(13);
										  gotoxy(8, 11);
										  cout << "3. SNAKE (3 niveles):";
										  color(7);
										  gotoxy(10, 12);
										  cout << "Cabeza '" << charJ1 << "': come 10 frutas '*' por nivel sin chocar.";
										  
										  color(14);
										  gotoxy(8, 14);
										  cout << "4. MODO INFINITO:";
										  color(7);
										  gotoxy(10, 15);
										  cout << "Elige mapa, recoge '*' y sobrevive a mas 'X' cada " << PUNTOS_POR_ENEMIGO << " pts.";
										  
										  color(8);
										  gotoxy(8, 17);
										  cout << "Menus: Teclas 1-7 o flechas + ENTER. Juego: ESC para volver.";
										  gotoxy(calcularCentroX(4, 75, pie), 20);
										  cout << pie;
										  color(7);
										  
										  int t = leerTecla();
										  if (t == 0 || t == 224) leerTecla();
									  }
									  
									  int main() {
										  srand(static_cast<unsigned int>(time(0)));
										  configurarCursor(false);
										  
										  pantallaInicioGameBoy();
										  
										  char charJugador1 = 'A';
										  char charJugador2 = '2';
										  int recordNivelLaberinto = 0;
										  int recordPuntosSnake = 0;
										  int recordPuntosInfinito = 0;
										  int opcion = 0;
										  
										  const char* opcionesMenuPrincipal[7] = {
											  "Presione 1 para modo de 1 jugador (10 niveles)",
											  "Presione 2 para modo de 2 jugadores (duelo)",
											  "Presione 3 para modo Snake (3 niveles)",
											  "Presione 4 para modo infinito",
											  "Presione 5 para instrucciones y controles",
											  "Presione 6 para elegir personajes",
											  "Presione 7 para salir"
										  };
										  
										  const char* mapasDuelo[2] = {
											  "Presione 1 para Mapa 1: BASTION",
											  "Presione 2 para Mapa 2: ESPIRAL"
										  };
										  
										  const char* mapasInfinito[3] = {
											  "Presione 1 para Mapa 1: BASTION",
											  "Presione 2 para Mapa 2: ESPIRAL",
											  "Presione 3 para Mapa 3: CAMARA CENTRAL"
										  };
										  
										  do {
											  limpiarPantalla();
											  dibujarMarcoBloques(8, 2, 72, 20, BLOQUE_AZUL);
											  
											  const char tituloMenu[] = "N E X U S   M A Z E";
											  const char subMenu[] = "Reto Cuadruple en Consola";
											  
											  color(14);
											  gotoxy(calcularCentroX(8, 72, tituloMenu), 4);
											  cout << tituloMenu;
											  color(8);
											  gotoxy(calcularCentroX(8, 72, subMenu), 5);
											  cout << subMenu;
											  
											  color(15);
											  gotoxy(14, 7);
											  cout << "Personajes -> J1: [";
											  color(10); cout << charJugador1; color(15);
											  cout << "]   J2: [";
											  color(11); cout << charJugador2; color(15);
											  cout << "]";
											  
											  color(8);
											  gotoxy(14, 17);
											  cout << "Pulse 1-7 o use flechas + ENTER para elegir";
											  color(7);
											  gotoxy(8, 22);
											  cout << "Records: Laberinto Nv." << recordNivelLaberinto
											  << " | Snake " << recordPuntosSnake << " pts"
											  << " | Infinito " << recordPuntosInfinito << " pts";
											  
											  opcion = seleccionarOpcionFlechas(opcionesMenuPrincipal, 7, 14, 8, 10, 16);
											  
											  switch (opcion) {
												  case 1:
													  ejecutarModoUnJugador(charJugador1, recordNivelLaberinto);
													  break;
												  case 2: {
													  limpiarPantalla();
													  dibujarMarcoBloques(10, 4, 68, 17, BLOQUE_CIAN);
													  const char titDuelo[] = "=== SELECCION DE MAPA DUELO ===";
													  color(11);
													  gotoxy(calcularCentroX(10, 68, titDuelo), 6);
													  cout << titDuelo;
													  color(8);
													  gotoxy(16, 15);
													  cout << "Pulse 1-2 o use flechas + ENTER para confirmar";
													  int mapaElegido = seleccionarOpcionFlechas(mapasDuelo, 2, 16, 9, 11, 13);
													  jugarDuelo(mapaElegido, charJugador1, charJugador2);
													  break;
												  }
												  case 3:
													  jugarSnake(charJugador1, recordPuntosSnake);
													  break;
												  case 4: {
													  limpiarPantalla();
													  dibujarMarcoBloques(10, 4, 68, 17, BLOQUE_MORADO);
													  const char titInf[] = "=== SELECCION DE MAPA INFINITO ===";
													  color(14);
													  gotoxy(calcularCentroX(10, 68, titInf), 6);
													  cout << titInf;
													  color(8);
													  gotoxy(16, 15);
													  cout << "Pulse 1-3 o use flechas + ENTER para confirmar";
													  int mapaInf = seleccionarOpcionFlechas(mapasInfinito, 3, 16, 9, 14, 13);
													  jugarModoInfinito(mapaInf, charJugador1, recordPuntosInfinito);
													  break;
												  }
												  case 5:
													  mostrarInstrucciones(charJugador1, charJugador2);
													  break;
												  case 6:
													  elegirPersonajesJugadores(charJugador1, charJugador2);
													  break;
												  case 7: {
													  limpiarPantalla();
													  dibujarMarcoBloques(14, 7, 64, 14, BLOQUE_AMARILLO);
													  const char despedida[] = "Gracias por jugar Nexus Maze!";
													  color(14);
													  gotoxy(calcularCentroX(14, 64, despedida), 10);
													  cout << despedida;
													  color(7);
													  gotoxy(0, 22);
													  break;
												  }
											  }
										  } while (opcion != 7);
										  
										  #ifndef _WIN32
										  restaurarTerminalLinux();
										  #endif
										  configurarCursor(true);
										  return 0;
									  }