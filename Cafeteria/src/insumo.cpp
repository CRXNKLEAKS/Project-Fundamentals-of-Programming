// =====================================================================
//  insumo.cpp  ·  BACK-END
//  Programa las funciones compartidas que se declararon en insumo.h.
// =====================================================================
#include "insumo.h"

#include <cctype>
#include <cmath>
#include <ctime>
#include <iomanip>
#include <sstream>

using namespace std;

// ---------------------------------------------------------------------
//  Estado del stock
// ---------------------------------------------------------------------
EstadoStock estadoStock(const Insumo& insumo) {
    // 1) En el mínimo o por debajo: hay que reabastecer ya
    if (insumo.existencia <= insumo.stockMinimo + EPSILON) {
        return AGOTADO;
    }

    // 2) Hasta 20 % arriba del mínimo: está por agotarse
    double limite = insumo.stockMinimo * (1.0 + MARGEN_POR_AGOTARSE);
    if (insumo.existencia <= limite + EPSILON) {
        return POR_AGOTARSE;
    }

    // 3) Arriba del margen: hay suficiente
    return SUFICIENTE;
}

// ---------------------------------------------------------------------
//  Fecha actual "AAAA-MM-DD HH:MM"
//  Este formato se puede ordenar como texto y filtrar por mes
//  ("2026-11") o por día ("2026-11-27") comparando el inicio.
// ---------------------------------------------------------------------
string fechaActual() {
    time_t ahora = time(nullptr);   // segundos desde 1970
    tm* local = localtime(&ahora);  // los convierte a fecha y hora local
    if (local == nullptr) {
        return "0000-00-00 00:00";
    }
    char texto[20];
    strftime(texto, sizeof(texto), "%Y-%m-%d %H:%M", local);
    return string(texto);
}

// ---------------------------------------------------------------------
//  Unidades que solo aceptan números enteros (no existen 1.5 vasos)
// ---------------------------------------------------------------------
bool unidadSoloEnteros(const string& unidad) {
    const string u = normalizarTexto(unidad);
    const string enteras[] = {"pieza",   "piezas",   "pza",     "pzas",
                              "paquete", "paquetes", "caja",    "cajas",
                              "bolsa",   "bolsas",   "botella", "botellas"};
    for (const string& e : enteras) {
        if (u == e) {
            return true;
        }
    }
    return false;
}

bool esEntero(double valor) {
    return fabs(valor - round(valor)) < EPSILON;
}

// ---------------------------------------------------------------------
//  Formato de números para mostrar en pantalla
// ---------------------------------------------------------------------
string formatoNumero(double valor, const string& unidad) {
    if (fabs(valor) < 0.005) {
        valor = 0.0;  // evita que se muestre "-0.00"
    }
    ostringstream salida;
    // Unidades enteras sin decimales; las demás con 2 decimales
    salida << fixed << setprecision(unidadSoloEnteros(unidad) ? 0 : 2) << valor;
    return salida.str();
}

string formatoCantidad(double valor, const string& unidad) {
    string texto = formatoNumero(valor, unidad);
    if (!unidad.empty()) {
        texto += " " + unidad;
    }
    return texto;
}

// ---------------------------------------------------------------------
//  Utilidades de texto
// ---------------------------------------------------------------------
string recortar(const string& texto) {
    const string espacios = " \t\r\n";
    size_t inicio = texto.find_first_not_of(espacios);
    if (inicio == string::npos) {
        return "";  // el texto solo tenía espacios
    }
    size_t fin = texto.find_last_not_of(espacios);
    return texto.substr(inicio, fin - inicio + 1);
}

// Recibe el segundo byte de una letra acentuada en UTF-8 (el primero es
// 0xC3) y devuelve la letra sin acento, o '\0' si no es una vocal/ñ/ç.
static char letraSinAcento(unsigned char segundo) {
    // Las minúsculas (0xA0-0xBF) son las mayúsculas (0x80-0x9F) + 0x20
    if (segundo >= 0xA0) {
        segundo = static_cast<unsigned char>(segundo - 0x20);
    }
    if (segundo >= 0x80 && segundo <= 0x85) return 'a';  // À Á Â Ã Ä Å
    if (segundo == 0x87) return 'c';                     // Ç
    if (segundo >= 0x88 && segundo <= 0x8B) return 'e';  // È É Ê Ë
    if (segundo >= 0x8C && segundo <= 0x8F) return 'i';  // Ì Í Î Ï
    if (segundo == 0x91) return 'n';                     // Ñ
    if (segundo >= 0x92 && segundo <= 0x96) return 'o';  // Ò Ó Ô Õ Ö
    if (segundo >= 0x99 && segundo <= 0x9C) return 'u';  // Ù Ú Û Ü
    return '\0';
}

string normalizarTexto(const string& texto) {
    const string limpio = recortar(texto);
    string resultado;
    for (size_t i = 0; i < limpio.size(); ++i) {
        unsigned char c = static_cast<unsigned char>(limpio[i]);

        // Letra acentuada en UTF-8: dos bytes, el primero es 0xC3
        if (c == 0xC3 && i + 1 < limpio.size()) {
            char base = letraSinAcento(static_cast<unsigned char>(limpio[i + 1]));
            if (base != '\0') {
                resultado += base;
                ++i;  // se salta el segundo byte
                continue;
            }
        }
        resultado += static_cast<char>(tolower(c));
    }
    return resultado;
}

size_t contarLetras(const string& texto) {
    size_t total = 0;
    for (char c : texto) {
        // En UTF-8 los bytes "de continuación" tienen la forma 10xxxxxx;
        // solo se cuentan los bytes que inician una letra.
        if ((static_cast<unsigned char>(c) & 0xC0) != 0x80) {
            ++total;
        }
    }
    return total;
}
