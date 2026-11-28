// =====================================================================
//  reportes.cpp  ·  FRONT-END
//  Tablas y reportes en pantalla. Solo leen el inventario.
// =====================================================================
#include "reportes.h"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <sstream>

#include "interfaz.h"

using namespace std;

// =====================================================================
//  Auxiliares internas
// =====================================================================

// Nombre de un insumo; si ya fue eliminado se avisa en el historial
static string nombreDe(const Inventario& inv, int id) {
    const Insumo* insumo = inv.buscar(id);
    if (insumo != nullptr) {
        return insumo->nombre;
    }
    return "(eliminado #" + to_string(id) + ")";
}

// Unidad de un insumo ("" si ya fue eliminado)
static string unidadDe(const Inventario& inv, int id) {
    const Insumo* insumo = inv.buscar(id);
    return insumo != nullptr ? insumo->unidad : string();
}

// ¿La fecha "2026-11-27 14:10" cae en el periodo "2026-11"? (compara el inicio)
static bool enPeriodo(const string& fecha, const string& periodo) {
    return periodo.empty() || fecha.compare(0, periodo.size(), periodo) == 0;
}

static string textoPeriodo(const string& periodo) {
    return periodo.empty() ? string("Todo el historial") : "Periodo " + periodo;
}

// Número con un decimal y signo de porcentaje: 12.5 -> "12.5 %"
static string porcentaje(double valor) {
    ostringstream salida;
    salida << fixed << setprecision(1) << valor << " %";
    return salida.str();
}

// Suma de movimientos de un mismo insumo
struct Total {
    int idInsumo = 0;
    double cantidad = 0.0;  // suma de las cantidades
    int veces = 0;          // cuántos movimientos fueron
    string proveedor;       // proveedor del movimiento más reciente
};

// Suma los movimientos de un tipo, agrupados por insumo y dentro del periodo
static vector<Total> sumarPorInsumo(const Inventario& inv, TipoMovimiento tipo,
                                    const string& periodo) {
    vector<Total> totales;
    vector<string> fechas;  // última fecha vista de cada total (en paralelo)

    for (const Movimiento& m : inv.obtenerMovimientos()) {
        if (m.tipo != tipo || !enPeriodo(m.fecha, periodo)) {
            continue;
        }
        // Buscar el total de este insumo; si no existe, crearlo
        size_t posicion = totales.size();
        for (size_t i = 0; i < totales.size(); ++i) {
            if (totales[i].idInsumo == m.idInsumo) {
                posicion = i;
                break;
            }
        }
        if (posicion == totales.size()) {
            Total nuevo;
            nuevo.idInsumo = m.idInsumo;
            totales.push_back(nuevo);
            fechas.push_back("");
        }
        totales[posicion].cantidad += m.cantidad;
        totales[posicion].veces += 1;
        if (m.fecha >= fechas[posicion]) {  // se queda con el proveedor más reciente
            fechas[posicion] = m.fecha;
            totales[posicion].proveedor = m.proveedor;
        }
    }
    return totales;
}

// Cantidad total de un insumo dentro de una lista de totales (0 si no está)
static double cantidadDe(const vector<Total>& totales, int id) {
    for (const Total& t : totales) {
        if (t.idInsumo == id) {
            return t.cantidad;
        }
    }
    return 0.0;
}

// =====================================================================
//  Tablas reutilizables
// =====================================================================
void tablaExistencias(const vector<const Insumo*>& lista) {
    filaTitulos(celdaDerecha("ID", 3) + "  " + celda("Insumo", 18) + "  " +
                celdaDerecha("Existencia", 13) + "  " + celdaDerecha("Mínimo", 13) + "  " +
                celda("Nivel", 8) + "  " + celda("Estado", 12));

    for (const Insumo* insumo : lista) {
        cout << "  " << celdaDerecha(to_string(insumo->id), 3) << "  "
             << celda(insumo->nombre, 18) << "  "
             << celdaDerecha(formatoCantidad(insumo->existencia, insumo->unidad), 13) << "  "
             << celdaDerecha(formatoCantidad(insumo->stockMinimo, insumo->unidad), 13) << "  "
             << barraNivel(*insumo) << "  "
             << celdaEstado(estadoStock(*insumo), 12) << "\n";
    }
}

void catalogoInsumos(const Inventario& inv) {
    vector<const Insumo*> todos;
    for (const Insumo& insumo : inv.obtenerInsumos()) {
        todos.push_back(&insumo);
    }
    tablaExistencias(todos);
}

int contarAlertas(const Inventario& inv) {
    int total = 0;
    for (const Insumo& insumo : inv.obtenerInsumos()) {
        if (estadoStock(insumo) != SUFICIENTE) {
            ++total;
        }
    }
    return total;
}

void fichaInsumo(const Inventario& inv, int id) {
    const Insumo* insumo = inv.buscar(id);
    if (insumo == nullptr) {
        mensajeError("No existe ese insumo.");
        return;
    }

    cout << "\n  " << negrita(insumo->nombre) << gris("  (ID " + to_string(insumo->id) + ")") << "\n";
    imprimirLinea();
    cout << "  " << celda("Existencia", 11) << negrita(formatoCantidad(insumo->existencia, insumo->unidad))
         << "   " << barraNivel(*insumo) << " " << celdaEstado(estadoStock(*insumo), 12) << "\n";
    cout << "  " << celda("Mínimo", 11) << formatoCantidad(insumo->stockMinimo, insumo->unidad) << "\n";
    cout << "  " << celda("Unidad", 11) << insumo->unidad << "\n";
    cout << "  " << celda("Proveedor", 11)
         << (insumo->proveedor.empty() ? gris("(sin proveedor)") : insumo->proveedor) << "\n";

    // Últimos 5 movimientos de este insumo (del más nuevo al más viejo)
    seccion("Últimos movimientos");
    const vector<Movimiento>& todos = inv.obtenerMovimientos();
    int mostrados = 0;
    for (size_t i = todos.size(); i > 0 && mostrados < 5; --i) {
        const Movimiento& m = todos[i - 1];
        if (m.idInsumo != id) {
            continue;
        }
        if (mostrados == 0) {
            filaTitulos(celda("Fecha", 16) + "  " + celda("Tipo", 8) + "  " +
                        celdaDerecha("Cantidad", 14) + "  " + celda("Detalle", 26));
        }
        const string detalle = (m.tipo == ENTRADA) ? m.proveedor : m.nota;
        cout << "  " << celda(m.fecha, 16) << "  " << celdaTipo(m.tipo, 8) << "  "
             << celdaDerecha(formatoCantidad(m.cantidad, insumo->unidad), 14) << "  "
             << celda(detalle, 26) << "\n";
        ++mostrados;
    }
    if (mostrados == 0) {
        cout << gris("  (sin movimientos registrados)") << "\n";
    }
}

// =====================================================================
//  Existencias y alertas
// =====================================================================
void mostrarExistencias(const Inventario& inv) {
    limpiarPantalla();
    encabezado("EXISTENCIAS", "Estado de todos los insumos del almacén");

    if (inv.obtenerInsumos().empty()) {
        mensajeAviso("Aún no hay insumos registrados. Agrégalos en: Administrar insumos.");
        return;
    }

    catalogoInsumos(inv);

    // Resumen: cuántos hay de cada estado
    int suficientes = 0, porAgotarse = 0, agotados = 0;
    for (const Insumo& insumo : inv.obtenerInsumos()) {
        switch (estadoStock(insumo)) {
            case SUFICIENTE: ++suficientes; break;
            case POR_AGOTARSE: ++porAgotarse; break;
            case AGOTADO: ++agotados; break;
        }
    }
    cout << "\n  " << verde("Suficientes: " + to_string(suficientes)) << "    "
         << amarillo("Por agotarse: " + to_string(porAgotarse)) << "    "
         << rojo("Agotados: " + to_string(agotados)) << "\n";

    // Leyenda para entender la tabla
    cout << gris("\n  Por agotarse = hasta " + to_string(static_cast<int>(MARGEN_POR_AGOTARSE * 100)) +
                 " % arriba del mínimo.") << "\n";
    cout << gris("  Nivel: la barra llena equivale a " + to_string(static_cast<int>(FACTOR_REABASTECER)) +
                 " veces el mínimo.") << "\n";
}

void mostrarAlertas(const Inventario& inv) {
    limpiarPantalla();
    encabezado("ALERTAS DE STOCK MÍNIMO", "Insumos que necesitan compra");

    vector<const Insumo*> agotados;
    vector<const Insumo*> porAgotarse;
    for (const Insumo& insumo : inv.obtenerInsumos()) {
        EstadoStock estado = estadoStock(insumo);
        if (estado == AGOTADO) agotados.push_back(&insumo);
        if (estado == POR_AGOTARSE) porAgotarse.push_back(&insumo);
    }

    if (agotados.empty() && porAgotarse.empty()) {
        mensajeOk("Todo en orden: ningún insumo está por agotarse.");
        return;
    }

    if (!agotados.empty()) {
        cout << "  " << rojo("[AGOTADO]") << " Comprar de inmediato\n\n";
        tablaExistencias(agotados);
        cout << "\n";
    }
    if (!porAgotarse.empty()) {
        cout << "  " << amarillo("[POR AGOTARSE]") << " Preparar la compra\n\n";
        tablaExistencias(porAgotarse);
        cout << "\n";
    }
    mensajeInfo("Cuánto comprar: Reportes > Lista de compras sugerida.");
}

// =====================================================================
//  Reporte de consumo (salidas)
// =====================================================================
void reporteConsumo(const Inventario& inv, const string& periodo) {
    limpiarPantalla();
    encabezado("REPORTE DE CONSUMO", "Lo que se usó o vendió · " + textoPeriodo(periodo));

    vector<Total> totales = sumarPorInsumo(inv, SALIDA, periodo);
    if (totales.empty()) {
        mensajeAviso("No hay salidas registradas en este periodo.");
        return;
    }
    // Los de más movimientos primero
    sort(totales.begin(), totales.end(), [](const Total& a, const Total& b) {
        if (a.veces != b.veces) return a.veces > b.veces;
        return a.idInsumo < b.idInsumo;
    });

    filaTitulos(celda("Insumo", 26) + "  " + celdaDerecha("Cantidad usada", 16) + "  " +
                celdaDerecha("Salidas", 8) + "  " + celdaDerecha("Promedio", 16));

    int totalSalidas = 0;
    for (const Total& t : totales) {
        const string unidad = unidadDe(inv, t.idInsumo);
        // El promedio siempre lleva 2 decimales (2.5 piezas por salida es posible)
        const double media = t.cantidad / t.veces;
        string promedio = (unidadSoloEnteros(unidad) && esEntero(media)) ? formatoNumero(media, unidad)
                                                                         : formatoNumero(media, "");
        if (!unidad.empty()) {
            promedio += " " + unidad;
        }
        cout << "  " << celda(nombreDe(inv, t.idInsumo), 26) << "  "
             << celdaDerecha(formatoCantidad(t.cantidad, unidad), 16) << "  "
             << celdaDerecha(to_string(t.veces), 8) << "  "
             << celdaDerecha(promedio, 16) << "\n";
        totalSalidas += t.veces;
    }
    cout << "\n  Total de salidas registradas: " << negrita(to_string(totalSalidas)) << "\n";
    cout << gris("  Promedio = cantidad usada entre el número de salidas.") << "\n";
}

// =====================================================================
//  Reporte de compras (entradas) y proveedores
// =====================================================================
void reporteCompras(const Inventario& inv, const string& periodo) {
    limpiarPantalla();
    encabezado("REPORTE DE COMPRAS", "Lo que entró al almacén · " + textoPeriodo(periodo));

    vector<Total> totales = sumarPorInsumo(inv, ENTRADA, periodo);
    if (totales.empty()) {
        mensajeAviso("No hay entradas registradas en este periodo.");
        return;
    }
    sort(totales.begin(), totales.end(), [](const Total& a, const Total& b) {
        if (a.veces != b.veces) return a.veces > b.veces;
        return a.idInsumo < b.idInsumo;
    });

    seccion("Compras por insumo");
    filaTitulos(celda("Insumo", 20) + "  " + celdaDerecha("Cantidad", 14) + "  " +
                celdaDerecha("Entradas", 8) + "  " + celda("Último proveedor", 26));
    int totalEntradas = 0;
    for (const Total& t : totales) {
        cout << "  " << celda(nombreDe(inv, t.idInsumo), 20) << "  "
             << celdaDerecha(formatoCantidad(t.cantidad, unidadDe(inv, t.idInsumo)), 14) << "  "
             << celdaDerecha(to_string(t.veces), 8) << "  "
             << celda(t.proveedor.empty() ? string("(sin proveedor)") : t.proveedor, 26) << "\n";
        totalEntradas += t.veces;
    }

    // ---- Entradas agrupadas por proveedor ----
    struct PorProveedor {
        string nombre;
        int entradas = 0;
        string ultima;  // fecha de la entrada más reciente
    };
    vector<PorProveedor> proveedores;
    for (const Movimiento& m : inv.obtenerMovimientos()) {
        if (m.tipo != ENTRADA || !enPeriodo(m.fecha, periodo)) {
            continue;
        }
        const string nombre = m.proveedor.empty() ? string("(sin proveedor)") : m.proveedor;
        size_t posicion = proveedores.size();
        for (size_t i = 0; i < proveedores.size(); ++i) {
            if (proveedores[i].nombre == nombre) {
                posicion = i;
                break;
            }
        }
        if (posicion == proveedores.size()) {
            PorProveedor nuevo;
            nuevo.nombre = nombre;
            proveedores.push_back(nuevo);
        }
        proveedores[posicion].entradas += 1;
        if (m.fecha > proveedores[posicion].ultima) {
            proveedores[posicion].ultima = m.fecha;
        }
    }
    sort(proveedores.begin(), proveedores.end(),
         [](const PorProveedor& a, const PorProveedor& b) { return a.entradas > b.entradas; });

    seccion("Entradas por proveedor");
    filaTitulos(celda("Proveedor", 30) + "  " + celdaDerecha("Entradas", 8) + "  " +
                celda("Última entrada", 16));
    for (const PorProveedor& p : proveedores) {
        cout << "  " << celda(p.nombre, 30) << "  " << celdaDerecha(to_string(p.entradas), 8)
             << "  " << celda(p.ultima, 16) << "\n";
    }
    cout << "\n  Total de entradas registradas: " << negrita(to_string(totalEntradas)) << "\n";
}

// =====================================================================
//  Reporte de mermas
// =====================================================================
void reporteMermas(const Inventario& inv, const string& periodo) {
    limpiarPantalla();
    encabezado("REPORTE DE MERMAS", "Pérdidas por caducidad, derrames y extravíos · " +
                                        textoPeriodo(periodo));

    vector<Total> mermas = sumarPorInsumo(inv, MERMA, periodo);
    if (mermas.empty()) {
        mensajeOk("No hay mermas registradas en este periodo.");
        return;
    }
    const vector<Total> salidas = sumarPorInsumo(inv, SALIDA, periodo);

    sort(mermas.begin(), mermas.end(), [](const Total& a, const Total& b) {
        if (a.veces != b.veces) return a.veces > b.veces;
        return a.idInsumo < b.idInsumo;
    });

    filaTitulos(celda("Insumo", 22) + "  " + celdaDerecha("Perdido", 14) + "  " +
                celdaDerecha("Veces", 6) + "  " + celdaDerecha("% merma", 9));
    for (const Total& t : mermas) {
        // % merma = lo perdido entre todo lo que salió del almacén (uso + merma)
        const double usado = cantidadDe(salidas, t.idInsumo);
        const double porcentajePerdido = t.cantidad / (usado + t.cantidad) * 100.0;
        string textoPorcentaje = celdaDerecha(porcentaje(porcentajePerdido), 9);
        if (porcentajePerdido >= 10.0) textoPorcentaje = rojo(textoPorcentaje);
        else if (porcentajePerdido >= 5.0) textoPorcentaje = amarillo(textoPorcentaje);

        cout << "  " << celda(nombreDe(inv, t.idInsumo), 22) << "  "
             << celdaDerecha(formatoCantidad(t.cantidad, unidadDe(inv, t.idInsumo)), 14) << "  "
             << celdaDerecha(to_string(t.veces), 6) << "  " << textoPorcentaje << "\n";
    }
    cout << gris("\n  % merma = perdido ÷ (usado + perdido). Rojo desde 10 %, amarillo desde 5 %.") << "\n";

    // ---- Detalle: las últimas 10 mermas con su motivo ----
    seccion("Últimas mermas");
    filaTitulos(celda("Fecha", 16) + "  " + celda("Insumo", 20) + "  " +
                celdaDerecha("Cantidad", 13) + "  " + celda("Motivo", 23));
    const vector<Movimiento>& todos = inv.obtenerMovimientos();
    int mostradas = 0;
    for (size_t i = todos.size(); i > 0 && mostradas < 10; --i) {
        const Movimiento& m = todos[i - 1];
        if (m.tipo != MERMA || !enPeriodo(m.fecha, periodo)) {
            continue;
        }
        cout << "  " << celda(m.fecha, 16) << "  " << celda(nombreDe(inv, m.idInsumo), 20) << "  "
             << celdaDerecha(formatoCantidad(m.cantidad, unidadDe(inv, m.idInsumo)), 13) << "  "
             << celda(m.nota, 23) << "\n";
        ++mostradas;
    }
}

// =====================================================================
//  Lista de compras sugerida
// =====================================================================

// Cuánto comprar para llegar a FACTOR_REABASTECER veces el mínimo
static double cantidadSugerida(const Insumo& insumo) {
    const double meta = insumo.stockMinimo * FACTOR_REABASTECER;
    const double faltante = meta - insumo.existencia;
    if (faltante <= EPSILON) {
        return 0.0;
    }
    if (unidadSoloEnteros(insumo.unidad)) {
        return ceil(faltante - EPSILON);                  // piezas: se redondea hacia arriba
    }
    return ceil(faltante * 100.0 - EPSILON) / 100.0;       // decimales: 2 cifras, hacia arriba
}

// Clave para ordenar por proveedor (los que no tienen proveedor, al final)
static string clavePorProveedor(const Insumo& insumo) {
    return insumo.proveedor.empty() ? string("\x7f") : normalizarTexto(insumo.proveedor);
}

void listaComprasSugerida(const Inventario& inv) {
    limpiarPantalla();
    encabezado("LISTA DE COMPRAS SUGERIDA",
               "Meta: llegar a " + to_string(static_cast<int>(FACTOR_REABASTECER)) +
                   " veces el stock mínimo");

    vector<const Insumo*> pendientes;
    for (const Insumo& insumo : inv.obtenerInsumos()) {
        if (estadoStock(insumo) != SUFICIENTE) {
            pendientes.push_back(&insumo);
        }
    }
    if (pendientes.empty()) {
        mensajeOk("No hace falta comprar nada por ahora.");
        return;
    }

    // Se ordena por proveedor para poder hacer los pedidos de uno en uno
    sort(pendientes.begin(), pendientes.end(), [](const Insumo* a, const Insumo* b) {
        const string claveA = clavePorProveedor(*a);
        const string claveB = clavePorProveedor(*b);
        if (claveA != claveB) return claveA < claveB;
        return normalizarTexto(a->nombre) < normalizarTexto(b->nombre);
    });

    string proveedorActual = "\x01";  // valor imposible para forzar el primer encabezado
    for (const Insumo* insumo : pendientes) {
        if (insumo->proveedor != proveedorActual) {
            proveedorActual = insumo->proveedor;
            seccion("Proveedor: " + (proveedorActual.empty() ? string("(sin proveedor)") : proveedorActual));
            filaTitulos(celda("Insumo", 24) + "  " + celdaDerecha("Existencia", 14) + "  " +
                        celdaDerecha("Mínimo", 14) + "  " + celdaDerecha("Comprar", 14));
        }
        const double comprar = cantidadSugerida(*insumo);
        string textoComprar = comprar > EPSILON ? formatoCantidad(comprar, insumo->unidad)
                                                : string("definir mínimo");
        textoComprar = celdaDerecha(textoComprar, 14);
        textoComprar = (estadoStock(*insumo) == AGOTADO) ? rojo(textoComprar) : amarillo(textoComprar);

        cout << "  " << celda(insumo->nombre, 24) << "  "
             << celdaDerecha(formatoCantidad(insumo->existencia, insumo->unidad), 14) << "  "
             << celdaDerecha(formatoCantidad(insumo->stockMinimo, insumo->unidad), 14) << "  "
             << textoComprar << "\n";
    }
    cout << "\n  Insumos por comprar: " << negrita(to_string(pendientes.size())) << "\n";
    cout << gris("  Rojo = agotado (urgente). Amarillo = por agotarse.") << "\n";
}

// =====================================================================
//  Historial de movimientos (con paginación)
// =====================================================================
void historialMovimientos(const Inventario& inv, int idInsumo, const string& periodo, int limite) {
    limpiarPantalla();
    const string quien = (idInsumo == 0) ? string("Todos los insumos") : nombreDe(inv, idInsumo);
    encabezado("HISTORIAL DE MOVIMIENTOS", quien + " · " + textoPeriodo(periodo));

    // Posiciones de los movimientos que cumplen el filtro, del más nuevo al más viejo
    const vector<Movimiento>& todos = inv.obtenerMovimientos();
    vector<size_t> posiciones;
    for (size_t i = todos.size(); i > 0; --i) {
        const Movimiento& m = todos[i - 1];
        if (idInsumo != 0 && m.idInsumo != idInsumo) continue;
        if (!enPeriodo(m.fecha, periodo)) continue;
        posiciones.push_back(i - 1);
    }
    if (posiciones.empty()) {
        mensajeAviso("No hay movimientos con ese filtro.");
        return;
    }

    size_t mostrar = posiciones.size();
    if (limite > 0 && static_cast<size_t>(limite) < mostrar) {
        mostrar = static_cast<size_t>(limite);
    }
    const size_t porPagina = static_cast<size_t>(FILAS_POR_PAGINA);

    for (size_t i = 0; i < mostrar; ++i) {
        // Al inicio de cada página se dibujan los títulos
        if (i % porPagina == 0) {
            if (i > 0) {
                // Fin de página: Enter continúa, x termina
                if (esCancelar(pedirLinea("Enter = siguiente página, x = salir"))) {
                    return;
                }
                cout << "\n";
            }
            filaTitulos(celda("Fecha", 16) + "  " + celda("Tipo", 8) + "  " + celda("Insumo", 16) +
                        "  " + celdaDerecha("Cantidad", 14) + "  " + celda("Detalle", 15));
        }

        const Movimiento& m = todos[posiciones[i]];
        const string signo = (m.tipo == ENTRADA) ? "+" : "-";
        const string detalle = (m.tipo == ENTRADA) ? m.proveedor : m.nota;
        cout << "  " << celda(m.fecha, 16) << "  " << celdaTipo(m.tipo, 8) << "  "
             << celda(nombreDe(inv, m.idInsumo), 16) << "  "
             << celdaDerecha(signo + formatoCantidad(m.cantidad, unidadDe(inv, m.idInsumo)), 14) << "  "
             << celda(detalle, 15) << "\n";
    }
    cout << "\n" << gris("  Mostrando " + to_string(mostrar) + " de " + to_string(posiciones.size()) +
                          " movimientos.") << "\n";
}
