// =====================================================================
//  archivo.cpp  ·  BACK-END
//  Guarda y carga los datos con fstream. Es el ÚNICO módulo que toca
//  archivos; el resto del programa solo habla con la clase Inventario.
// =====================================================================
#include "archivo.h"

#include <cctype>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iomanip>
#include <locale>
#include <sstream>
#include <vector>

using namespace std;

// =====================================================================
//  Utilidades internas
// =====================================================================

// Parte una línea en campos usando '|' y conserva los campos vacíos:
// "1||x" -> {"1", "", "x"}
static vector<string> dividirCampos(const string& linea) {
    vector<string> campos;
    string actual;
    for (char c : linea) {
        if (c == '|') {
            campos.push_back(actual);  // termina un campo
            actual.clear();
        } else {
            actual += c;
        }
    }
    campos.push_back(actual);  // el último campo (puede ir vacío)
    return campos;
}

// Convierte texto a entero positivo/cero. Devuelve false si trae letras.
static bool convertirEntero(const string& texto, int& valor) {
    const string limpio = recortar(texto);
    if (limpio.empty() || limpio.size() > 9) {
        return false;
    }
    for (char c : limpio) {
        if (!isdigit(static_cast<unsigned char>(c))) {
            return false;
        }
    }
    valor = stoi(limpio);  // seguro: solo dígitos y máximo 9
    return true;
}

// Convierte texto a decimal. Devuelve false si no es un número completo.
static bool convertirDecimal(const string& texto, double& valor) {
    const string limpio = recortar(texto);
    if (limpio.empty()) {
        return false;
    }
    istringstream entrada(limpio);
    entrada.imbue(locale::classic());  // el punto siempre es el separador decimal
    entrada >> valor;
    if (entrada.fail()) {
        return false;
    }
    char sobrante;
    if (entrada >> sobrante) {
        return false;  // quedaron caracteres sin leer, ejemplo "12abc"
    }
    return isfinite(valor);
}

// Escribe un decimal sin ceros inútiles: 12.500000 -> "12.5", 3.0 -> "3"
static string numeroParaArchivo(double valor) {
    ostringstream salida;
    salida.imbue(locale::classic());
    salida << fixed << setprecision(6) << valor;
    string texto = salida.str();
    if (texto.find('.') != string::npos) {
        while (!texto.empty() && texto.back() == '0') {
            texto.pop_back();
        }
        if (!texto.empty() && texto.back() == '.') {
            texto.pop_back();
        }
    }
    return texto;
}

static string tipoATexto(TipoMovimiento tipo) {
    switch (tipo) {
        case ENTRADA: return "ENTRADA";
        case SALIDA: return "SALIDA";
        case MERMA: return "MERMA";
    }
    return "ENTRADA";
}

static bool textoATipo(const string& texto, TipoMovimiento& tipo) {
    if (texto == "ENTRADA") { tipo = ENTRADA; return true; }
    if (texto == "SALIDA") { tipo = SALIDA; return true; }
    if (texto == "MERMA") { tipo = MERMA; return true; }
    return false;
}

// Lee todas las líneas de un archivo. Quita el '\r' de Windows y el BOM
// UTF-8 que algunos editores agregan. Devuelve false si no se pudo abrir.
static bool leerLineas(const string& ruta, vector<string>& lineas) {
    ifstream archivo(ruta.c_str());
    if (!archivo.is_open()) {
        return false;
    }
    string linea;
    bool primera = true;
    while (getline(archivo, linea)) {
        if (!linea.empty() && linea.back() == '\r') {
            linea.pop_back();
        }
        if (primera) {
            primera = false;
            if (linea.compare(0, 3, "\xEF\xBB\xBF") == 0) {
                linea.erase(0, 3);
            }
        }
        lineas.push_back(linea);
    }
    return true;
}

// Una línea se ignora si está vacía o es un comentario que empieza con '#'
static bool esLineaVacia(const string& linea) {
    const string limpia = recortar(linea);
    return limpia.empty() || limpia[0] == '#';
}

// Copia un archivo byte por byte (para dejar el respaldo .bak)
static void copiarArchivo(const string& origen, const string& destino) {
    ifstream entrada(origen.c_str(), ios::binary);
    ofstream salida(destino.c_str(), ios::binary);
    if (entrada.is_open() && salida.is_open()) {
        salida << entrada.rdbuf();
    }
}

// Escribe un archivo de forma segura: primero a un .tmp y, si todo salió
// bien, lo renombra. Así un fallo a la mitad no destruye el original.
static bool escribirArchivoSeguro(const string& ruta, const string& contenido) {
    const string temporal = ruta + ".tmp";
    {
        ofstream salida(temporal.c_str());
        if (!salida.is_open()) {
            return false;  // normalmente: no existe la carpeta data/
        }
        salida << contenido;
        salida.flush();
        if (!salida.good()) {
            salida.close();
            std::remove(temporal.c_str());
            return false;
        }
    }  // aquí se cierra el archivo temporal
    std::remove(ruta.c_str());  // en Windows rename() no sobrescribe
    if (std::rename(temporal.c_str(), ruta.c_str()) != 0) {
        return false;  // los datos quedan a salvo en el .tmp
    }
    return true;
}

// =====================================================================
//  Cargar
// =====================================================================
bool cargarDatos(Inventario& inventario, int& lineasIgnoradas) {
    lineasIgnoradas = 0;

    // ---- 1) inventario.txt (si no existe, se inicia vacío) ----
    vector<string> lineas;
    if (!leerLineas(RUTA_INVENTARIO, lineas)) {
        return false;
    }

    vector<Insumo> insumos;
    int malasInsumos = 0;
    for (const string& linea : lineas) {
        if (esLineaVacia(linea)) continue;

        vector<string> c = dividirCampos(linea);
        Insumo insumo;
        // id | nombre | unidad | existencia | minimo | proveedor
        bool ok = (c.size() == 5 || c.size() == 6) &&
                  convertirEntero(c[0], insumo.id) && insumo.id > 0 &&
                  convertirDecimal(c[3], insumo.existencia) && insumo.existencia >= 0.0 &&
                  convertirDecimal(c[4], insumo.stockMinimo) && insumo.stockMinimo >= 0.0;
        if (ok) {
            insumo.nombre = recortar(c[1]);
            insumo.unidad = recortar(c[2]);
            insumo.proveedor = (c.size() == 6) ? recortar(c[5]) : "";
            ok = !insumo.nombre.empty() && !insumo.unidad.empty();
        }
        // No se aceptan ID ni nombres repetidos
        if (ok) {
            for (const Insumo& otro : insumos) {
                if (otro.id == insumo.id ||
                    normalizarTexto(otro.nombre) == normalizarTexto(insumo.nombre)) {
                    ok = false;
                    break;
                }
            }
        }
        if (ok) {
            insumos.push_back(insumo);
        } else {
            ++malasInsumos;
        }
    }

    // ---- 2) movimientos.txt (si no existe, el historial queda vacío) ----
    vector<Movimiento> movimientos;
    int malosMovimientos = 0;
    vector<string> lineasMov;
    if (leerLineas(RUTA_MOVIMIENTOS, lineasMov)) {
        for (const string& linea : lineasMov) {
            if (esLineaVacia(linea)) continue;

            vector<string> c = dividirCampos(linea);
            Movimiento mov;
            // fecha | id | tipo | cantidad | nota | proveedor
            bool ok = (c.size() == 5 || c.size() == 6) &&
                      !recortar(c[0]).empty() &&
                      convertirEntero(c[1], mov.idInsumo) && mov.idInsumo > 0 &&
                      textoATipo(recortar(c[2]), mov.tipo) &&
                      convertirDecimal(c[3], mov.cantidad) && mov.cantidad > 0.0;
            if (ok) {
                mov.fecha = recortar(c[0]);
                mov.nota = recortar(c[4]);
                mov.proveedor = (c.size() == 6) ? recortar(c[5]) : "";
                movimientos.push_back(mov);
            } else {
                ++malosMovimientos;
            }
        }
    }

    // ---- 3) Si hubo líneas dañadas, se deja un respaldo del original ----
    if (malasInsumos > 0) {
        copiarArchivo(RUTA_INVENTARIO, RUTA_INVENTARIO + ".bak");
    }
    if (malosMovimientos > 0) {
        copiarArchivo(RUTA_MOVIMIENTOS, RUTA_MOVIMIENTOS + ".bak");
    }
    lineasIgnoradas = malasInsumos + malosMovimientos;

    // ---- 4) Pasar todo al inventario en memoria ----
    inventario.reemplazarDatos(insumos, movimientos);
    return true;
}

// =====================================================================
//  Guardar
// =====================================================================
bool guardarDatos(const Inventario& inventario) {
    // Contenido de inventario.txt
    ostringstream textoInsumos;
    for (const Insumo& i : inventario.obtenerInsumos()) {
        textoInsumos << i.id << '|' << i.nombre << '|' << i.unidad << '|'
                     << numeroParaArchivo(i.existencia) << '|'
                     << numeroParaArchivo(i.stockMinimo) << '|'
                     << i.proveedor << '\n';
    }

    // Contenido de movimientos.txt
    ostringstream textoMovimientos;
    for (const Movimiento& m : inventario.obtenerMovimientos()) {
        textoMovimientos << m.fecha << '|' << m.idInsumo << '|' << tipoATexto(m.tipo) << '|'
                         << numeroParaArchivo(m.cantidad) << '|' << m.nota << '|'
                         << m.proveedor << '\n';
    }

    bool okInsumos = escribirArchivoSeguro(RUTA_INVENTARIO, textoInsumos.str());
    bool okMovimientos = escribirArchivoSeguro(RUTA_MOVIMIENTOS, textoMovimientos.str());
    return okInsumos && okMovimientos;
}

// =====================================================================
//  Exportar a CSV
// =====================================================================

// Pone comillas a un campo CSV cuando trae comas, comillas o saltos
static string campoCsv(const string& texto) {
    if (texto.find_first_of(",\"\n\r") == string::npos) {
        return texto;
    }
    string resultado = "\"";
    for (char c : texto) {
        if (c == '"') {
            resultado += "\"\"";  // una comilla dentro del texto se duplica
        } else {
            resultado += c;
        }
    }
    resultado += '"';
    return resultado;
}

bool exportarCSV(const Inventario& inventario) {
    const string bom = "\xEF\xBB\xBF";  // para que Excel muestre bien los acentos

    ostringstream insumos;
    insumos << bom << "id,nombre,unidad,existencia,stock_minimo,proveedor\n";
    for (const Insumo& i : inventario.obtenerInsumos()) {
        insumos << i.id << ',' << campoCsv(i.nombre) << ',' << campoCsv(i.unidad) << ','
                << numeroParaArchivo(i.existencia) << ',' << numeroParaArchivo(i.stockMinimo)
                << ',' << campoCsv(i.proveedor) << '\n';
    }

    ostringstream movimientos;
    movimientos << bom << "fecha,id_insumo,tipo,cantidad,nota,proveedor\n";
    for (const Movimiento& m : inventario.obtenerMovimientos()) {
        movimientos << campoCsv(m.fecha) << ',' << m.idInsumo << ',' << tipoATexto(m.tipo) << ','
                    << numeroParaArchivo(m.cantidad) << ',' << campoCsv(m.nota) << ','
                    << campoCsv(m.proveedor) << '\n';
    }

    bool ok1 = escribirArchivoSeguro(RUTA_CSV_INSUMOS, insumos.str());
    bool ok2 = escribirArchivoSeguro(RUTA_CSV_MOVIMIENTOS, movimientos.str());
    return ok1 && ok2;
}
