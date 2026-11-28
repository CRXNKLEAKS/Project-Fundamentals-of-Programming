// =====================================================================
//  interfaz.cpp  ·  FRONT-END
//  Implementa lo declarado en interfaz.h.
// =====================================================================
#include "interfaz.h"

#include <cctype>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <sstream>
#include <string> 

using namespace std;

// =====================================================================
//  Caracteres de dibujo (Unicode o ASCII según USAR_MARCOS_UNICODE)
// =====================================================================
struct Dibujo {
    string esqSupIzq, esqSupDer, esqInfIzq, esqInfDer;  // esquinas del marco
    string horizontal, vertical;                        // lados del marco
    string linea;                                       // línea suelta
    string bloqueLleno, bloqueVacio;                    // barra de nivel
    string flecha;                                      // símbolo de pregunta
};

static const Dibujo& dibujo() {
    static const Dibujo unicode = {"╔", "╗", "╚", "╝", "═", "║", "─", "█", "░", "›"};
    static const Dibujo ascii = {"+", "+", "+", "+", "=", "|", "-", "#", ".", ">"};
    return USAR_MARCOS_UNICODE ? unicode : ascii;
}

// =====================================================================
//  Consola
// =====================================================================
void iniciarConsola() {
#ifdef _WIN32
    // Windows: activa UTF-8 para los acentos (y de paso los colores en
    // Windows 10). En Linux/Mac no hace falta y esta parte no se compila.
    int resultado = system("chcp 65001 > nul");
    (void)resultado;
#endif
}

void limpiarPantalla() {
    if (USAR_COLORES) {
        cout << "\033[2J\033[H" << flush;  // código ANSI: borrar y subir el cursor
    } else {
        cout << string(30, '\n');  // sin ANSI: se "empuja" lo anterior hacia arriba
    }
}

// Se llama cuando se cierra la entrada (Ctrl+Z / Ctrl+D). Cada cambio ya
// se guardó al momento de hacerlo, así que se puede salir sin perder datos.
static void terminarPorEntradaCerrada() {
    cout << "\n  Entrada cerrada. Los datos ya estaban guardados.\n";
    exit(0);
}

void pausar() {
    cout << "\n" << gris("  Presiona Enter para continuar...") << flush;
    string descartar;
    if (!getline(cin, descartar)) {
        terminarPorEntradaCerrada();
    }
}

// =====================================================================
//  Colores ANSI
// =====================================================================
static string pintar(const string& texto, const string& codigo) {
    if (!USAR_COLORES) {
        return texto;
    }
    return "\033[" + codigo + "m" + texto + "\033[0m";  // color + texto + reinicio
}

string negrita(const string& texto) { return pintar(texto, "1"); }
string verde(const string& texto) { return pintar(texto, "32"); }
string amarillo(const string& texto) { return pintar(texto, "33"); }
string rojo(const string& texto) { return pintar(texto, "31"); }
string cian(const string& texto) { return pintar(texto, "36"); }
string gris(const string& texto) { return pintar(texto, "90"); }

// =====================================================================
//  Utilidades de texto para tablas
// =====================================================================

// Repite un texto varias veces: repetir("─", 3) -> "───"
string repetir(const string& texto, int veces) {
    string resultado;
    for (int i = 0; i < veces; ++i) {
        resultado += texto;
    }
    return resultado;
}

// Se queda con las primeras "maximo" letras sin partir un acento a la mitad
static string cortarLetras(const string& texto, size_t maximo) {
    string resultado;
    size_t letras = 0;
    for (char c : texto) {
        bool iniciaLetra = (static_cast<unsigned char>(c) & 0xC0) != 0x80;
        if (iniciaLetra) {
            if (letras == maximo) {
                break;
            }
            ++letras;
        }
        resultado += c;
    }
    return resultado;
}

string celda(const string& texto, int ancho) {
    const int letras = static_cast<int>(contarLetras(texto));
    if (letras > ancho) {
        return cortarLetras(texto, static_cast<size_t>(ancho - 1)) + ".";  // texto largo: se recorta
    }
    return texto + string(static_cast<size_t>(ancho - letras), ' ');  // se rellena con espacios
}

string celdaDerecha(const string& texto, int ancho) {
    const int letras = static_cast<int>(contarLetras(texto));
    if (letras > ancho) {
        return cortarLetras(texto, static_cast<size_t>(ancho - 1)) + ".";
    }
    return string(static_cast<size_t>(ancho - letras), ' ') + texto;
}

// =====================================================================
//  Elementos de pantalla
// =====================================================================
void imprimirLinea() {
    cout << gris(repetir(dibujo().linea, ANCHO_PANTALLA)) << "\n";
}

// Una fila del marco: texto centrado entre los lados verticales
static void filaEnMarco(const string& texto, bool resaltar) {
    const int interior = ANCHO_PANTALLA - 2;
    const string recorte = cortarLetras(texto, static_cast<size_t>(interior));
    const int letras = static_cast<int>(contarLetras(recorte));
    const int izquierda = (interior - letras) / 2;
    const int derecha = interior - letras - izquierda;
    cout << cian(dibujo().vertical)
         << string(static_cast<size_t>(izquierda), ' ')
         << (resaltar ? negrita(recorte) : gris(recorte))
         << string(static_cast<size_t>(derecha), ' ')
         << cian(dibujo().vertical) << "\n";
}

void encabezado(const string& titulo, const string& subtitulo) {
    const int interior = ANCHO_PANTALLA - 2;
    const Dibujo& d = dibujo();
    cout << cian(d.esqSupIzq + repetir(d.horizontal, interior) + d.esqSupDer) << "\n";
    filaEnMarco(titulo, true);
    if (!subtitulo.empty()) {
        filaEnMarco(subtitulo, false);
    }
    cout << cian(d.esqInfIzq + repetir(d.horizontal, interior) + d.esqInfDer) << "\n\n";
}

void seccion(const string& titulo) {
    const int usado = 2 + 2 + 1 + static_cast<int>(contarLetras(titulo)) + 1;
    const int resto = ANCHO_PANTALLA - usado;
    cout << "\n  " << gris(repetir(dibujo().linea, 2)) << " " << pintar(titulo, "1;36") << " "
         << gris(repetir(dibujo().linea, resto > 0 ? resto : 0)) << "\n";
}

void opcionMenu(const string& tecla, const string& texto) {
    cout << "   " << pintar("[" + tecla + "]", "1;36") << "  " << texto << "\n";
}

void filaTitulos(const string& texto) {
    cout << "  " << negrita(texto) << "\n";
    imprimirLinea();
}

void notaCancelar() {
    mensajeInfo("Escribe x en cualquier momento para cancelar.");
}

// =====================================================================
//  Mensajes
// =====================================================================
void mensajeOk(const string& texto) { cout << "  " << verde("[ OK ]") << "  " << texto << "\n"; }
void mensajeError(const string& texto) { cout << "  " << rojo("[ERROR]") << " " << texto << "\n"; }
void mensajeAviso(const string& texto) { cout << "  " << amarillo("[AVISO]") << " " << texto << "\n"; }
void mensajeInfo(const string& texto) { cout << "  " << cian("[INFO]") << "  " << texto << "\n"; }

// =====================================================================
//  Estados y tipos con color
// =====================================================================
string textoEstado(EstadoStock estado) {
    switch (estado) {
        case SUFICIENTE: return "Suficiente";
        case POR_AGOTARSE: return "Por agotarse";
        case AGOTADO: return "Agotado";
    }
    return "?";
}

// Pinta un texto con el color que corresponde a un estado
static string colorEstado(EstadoStock estado, const string& texto) {
    switch (estado) {
        case SUFICIENTE: return verde(texto);
        case POR_AGOTARSE: return amarillo(texto);
        case AGOTADO: return rojo(texto);
    }
    return texto;
}

string celdaEstado(EstadoStock estado, int ancho) {
    // Primero se rellena el texto y después se pinta, para no desalinear
    return colorEstado(estado, celda(textoEstado(estado), ancho));
}

string textoTipo(TipoMovimiento tipo) {
    switch (tipo) {
        case ENTRADA: return "Entrada";
        case SALIDA: return "Salida";
        case MERMA: return "Merma";
    }
    return "?";
}

string celdaTipo(TipoMovimiento tipo, int ancho) {
    const string texto = celda(textoTipo(tipo), ancho);
    switch (tipo) {
        case ENTRADA: return verde(texto);
        case SALIDA: return cian(texto);
        case MERMA: return rojo(texto);
    }
    return texto;
}

// Barra de 6 casillas: llena = el doble del mínimo (la meta de compra)
string barraNivel(const Insumo& insumo) {
    const int casillas = 6;
    double proporcion = 0.0;
    if (insumo.stockMinimo <= EPSILON) {
        proporcion = insumo.existencia > EPSILON ? 1.0 : 0.0;  // sin mínimo: lleno si hay algo
    } else {
        proporcion = insumo.existencia / (insumo.stockMinimo * 2.0);
    }
    if (proporcion < 0.0) proporcion = 0.0;
    if (proporcion > 1.0) proporcion = 1.0;

    const int llenas = static_cast<int>(round(proporcion * casillas));
    const string barra = repetir(dibujo().bloqueLleno, llenas) +
                         repetir(dibujo().bloqueVacio, casillas - llenas);
    return "[" + colorEstado(estadoStock(insumo), barra) + "]";
}

// =====================================================================
//  Lectura segura
// =====================================================================
string   pedirLinea(const string& pregunta) {
    cout << "  " << cian(dibujo().flecha) << " " << pregunta << ": " << flush;
    string linea;
    if (!std::getline(cin, linea)) {
        terminarPorEntradaCerrada();  // evita el ciclo infinito con Ctrl+Z
    }
    return recortar(linea);
}

bool esCancelar(const string& texto) {
    return texto == "x" || texto == "X";
}

// Convierte texto a entero. Solo acepta dígitos (con signo opcional).
static bool analizarEntero(const string& texto, int& valor) {
    if (texto.empty() || texto.size() > 9) {
        return false;
    }
    size_t inicio = (texto[0] == '-' || texto[0] == '+') ? 1 : 0;
    if (inicio == texto.size()) {
        return false;  // solo traía el signo
    }
    for (size_t i = inicio; i < texto.size(); ++i) {
        if (!isdigit(static_cast<unsigned char>(texto[i]))) {
            return false;
        }
    }
    valor = stoi(texto);  // seguro: solo dígitos y máximo 9 caracteres
    return true;
}

int leerOpcion(const string& pregunta, int minimo, int maximo) {
    while (true) {
        int valor = 0;
        if (analizarEntero(pedirLinea(pregunta), valor) && valor >= minimo && valor <= maximo) {
            return valor;
        }
        mensajeError("Opción no válida. Escribe un número entre " + to_string(minimo) +
                     " y " + to_string(maximo) + ".");
    }
}

bool leerEntero(const string& pregunta, int minimo, int maximo, int& valor) {
    while (true) {
        const string texto = pedirLinea(pregunta);
        if (esCancelar(texto)) {
            return false;
        }
        int leido = 0;
        if (analizarEntero(texto, leido) && leido >= minimo && leido <= maximo) {
            valor = leido;
            return true;
        }
        mensajeError("Escribe un número entero entre " + to_string(minimo) + " y " +
                     to_string(maximo) + ".");
    }
}

// Convierte texto a decimal. Acepta coma o punto y cuenta los decimales.
static bool analizarDecimal(const string& entrada, double& valor, int& decimales) {
    string texto = entrada;
    for (char& c : texto) {
        if (c == ',') c = '.';  // "2,5" se trata como "2.5"
    }
    if (texto.empty() || texto.size() > 15) {
        return false;
    }
    size_t inicio = (texto[0] == '-' || texto[0] == '+') ? 1 : 0;
    bool hayDigitos = false;
    bool hayPunto = false;
    decimales = 0;
    for (size_t i = inicio; i < texto.size(); ++i) {
        const char c = texto[i];
        if (isdigit(static_cast<unsigned char>(c))) {
            hayDigitos = true;
            if (hayPunto) ++decimales;
        } else if (c == '.' && !hayPunto) {
            hayPunto = true;
        } else {
            return false;  // letras, símbolos o dos puntos
        }
    }
    if (!hayDigitos) {
        return false;
    }
    istringstream flujo(texto);
    flujo >> valor;
    return !flujo.fail();
}

// Pide un número cualquiera (sin reglas de rango). false = canceló.
static bool leerNumeroBase(const string& pregunta, double& valor) {
    while (true) {
        const string texto = pedirLinea(pregunta);
        if (esCancelar(texto)) {
            return false;
        }
        int decimales = 0;
        double leido = 0.0;
        if (!analizarDecimal(texto, leido, decimales)) {
            mensajeError("Escribe un número válido (ejemplo: 2.5 o 2,5).");
            continue;
        }
        if (decimales > 3) {
            mensajeError("Usa máximo 3 decimales.");
            continue;
        }
        valor = leido;
        return true;
    }
}

bool leerDecimal(const string& pregunta, double minimo, double maximo, double& valor) {
    while (true) {
        double leido = 0.0;
        if (!leerNumeroBase(pregunta, leido)) {
            return false;
        }
        if (leido >= minimo - EPSILON && leido <= maximo + EPSILON) {
            valor = leido;
            return true;
        }
        mensajeError("El valor debe estar entre " + formatoNumero(minimo, "") + " y " +
                     formatoNumero(maximo, "") + ".");
    }
}

bool leerCantidad(const string& pregunta, const string& unidad,
                  bool permitirCero, double& valor) {
    while (true) {
        double leido = 0.0;
        if (!leerNumeroBase(pregunta, leido)) {
            return false;
        }
        if (leido < 0.0) {
            mensajeError("No se aceptan cantidades negativas.");
        } else if (!permitirCero && leido <= EPSILON) {
            mensajeError("La cantidad debe ser mayor que 0.");
        } else if (leido > MAX_CANTIDAD) {
            mensajeError("La cantidad es demasiado grande (máximo 1,000,000).");
        } else if (unidadSoloEnteros(unidad) && !esEntero(leido)) {
            mensajeError("La unidad \"" + unidad + "\" solo admite números enteros.");
        } else {
            valor = leido;
            return true;
        }
    }
}

bool leerTexto(const string& pregunta, bool obligatorio, size_t maximo, string& texto) {
    while (true) {
        const string leido = pedirLinea(pregunta);
        if (esCancelar(leido)) {
            return false;
        }
        if (leido.empty() && obligatorio) {
            mensajeError("Este dato es obligatorio.");
        } else if (leido.find('|') != string::npos) {
            mensajeError("No uses el carácter | (separa los datos en los archivos).");
        } else if (contarLetras(leido) > maximo) {
            mensajeError("Máximo " + to_string(maximo) + " letras.");
        } else {
            texto = leido;
            return true;
        }
    }
}

bool confirmar(const string& pregunta) {
    while (true) {
        const string respuesta = normalizarTexto(pedirLinea(pregunta + " (s/n)"));
        if (respuesta == "s" || respuesta == "si") return true;
        if (respuesta == "n" || respuesta == "no" || respuesta.empty()) return false;
        mensajeError("Responde s (sí) o n (no).");
    }
}

// true si el texto es AAAA-MM o AAAA-MM-DD con fecha posible
static bool periodoValido(const string& texto) {
    if (texto.size() != 7 && texto.size() != 10) {
        return false;
    }
    for (size_t i = 0; i < texto.size(); ++i) {
        const bool esGuion = (i == 4 || i == 7);
        if (esGuion != (texto[i] == '-')) {
            return false;  // guion donde no va, o dígito donde sí va guion
        }
        if (!esGuion && !isdigit(static_cast<unsigned char>(texto[i]))) {
            return false;
        }
    }
    const int mes = stoi(texto.substr(5, 2));
    if (mes < 1 || mes > 12) {
        return false;
    }
    if (texto.size() == 10) {
        const int dia = stoi(texto.substr(8, 2));
        if (dia < 1 || dia > 31) {
            return false;
        }
    }
    return true;
}

bool leerPeriodo(string& periodo) {
    while (true) {
        const string texto = pedirLinea("Periodo AAAA-MM o AAAA-MM-DD (Enter = todo)");
        if (esCancelar(texto)) {
            return false;
        }
        if (texto.empty()) {
            periodo = "";
            return true;
        }
        if (periodoValido(texto)) {
            periodo = texto;
            return true;
        }
        mensajeError("Formato no válido. Ejemplos: 2026-11 o 2026-11-27.");
    }
}
