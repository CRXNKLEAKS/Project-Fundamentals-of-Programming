// =====================================================================
//  pantallas.cpp  ·  FRONT-END
//  Menús y formularios. Reglas de esta capa:
//    - Aquí NO se calcula nada del negocio: se pide el dato y se llama
//      al back-end; si responde false, solo se muestra el motivo.
//    - Después de cada cambio se guarda en archivo.
// =====================================================================
#include "pantallas.h"

#include <cctype>
#include <iostream>
#include <string>
#include <vector>

#include "archivo.h"
#include "interfaz.h"
#include "reportes.h"

using namespace std;

// =====================================================================
//  Auxiliares internas
// =====================================================================

// Guarda los datos y avisa si no se pudo
static void guardarCambios(const Inventario& inv) {
    if (!guardarDatos(inv)) {
        mensajeError("No se pudo guardar en data/. Ejecuta el programa desde la carpeta "
                     "Cafeteria y revisa que exista la carpeta data.");
    }
}

// Se usa cuando el usuario escribe x en medio de un formulario
static void operacionCancelada() {
    mensajeAviso("Operación cancelada. No se guardó nada.");
    pausar();
}

// Si después de un movimiento el insumo quedó bajo, se avisa de inmediato
static void avisarEstado(const Insumo& insumo) {
    const EstadoStock estado = estadoStock(insumo);
    if (estado == AGOTADO) {
        mensajeAviso(insumo.nombre + " quedó AGOTADO: comprar de inmediato.");
    } else if (estado == POR_AGOTARSE) {
        mensajeAviso(insumo.nombre + " está POR AGOTARSE: preparar la compra.");
    }
}

// Elige un insumo escribiendo su ID o parte del nombre. Devuelve su ID,
// o 0 si no hay insumos o el usuario canceló.
static int elegirInsumo(const Inventario& inv) {
    if (inv.obtenerInsumos().empty()) {
        mensajeAviso("No hay insumos registrados. Primero registra uno en: Administrar insumos.");
        pausar();
        return 0;
    }

    while (true) {
        const string texto = pedirLinea("Insumo: ID, parte del nombre o ? para ver la lista");
        if (esCancelar(texto)) {
            return 0;
        }
        if (texto.empty()) {
            mensajeError("Escribe un ID o parte del nombre.");
            continue;
        }
        if (texto == "?") {
            cout << "\n";
            catalogoInsumos(inv);
            cout << "\n";
            continue;
        }

        // ¿Solo dígitos? Entonces es un ID
        bool soloDigitos = true;
        for (char c : texto) {
            if (!isdigit(static_cast<unsigned char>(c))) {
                soloDigitos = false;
            }
        }
        if (soloDigitos) {
            const int id = (texto.size() <= 9) ? stoi(texto) : 0;
            if (id > 0 && inv.buscar(id) != nullptr) {
                return id;
            }
            mensajeError("No existe un insumo con el ID " + texto + ". Escribe ? para ver la lista.");
            continue;
        }

        // Si no, se busca por parte del nombre
        const vector<const Insumo*> coincidencias = inv.buscarPorNombre(texto);
        if (coincidencias.empty()) {
            mensajeError("Ningún insumo coincide con \"" + texto + "\".");
        } else if (coincidencias.size() == 1) {
            return coincidencias[0]->id;
        } else {
            mensajeAviso("Hay " + to_string(coincidencias.size()) +
                         " coincidencias. Escribe el ID del que buscas:");
            cout << "\n";
            tablaExistencias(coincidencias);
            cout << "\n";
        }
    }
}

// Línea con el insumo elegido y su existencia, para tener el dato a la vista
static void mostrarInsumoElegido(const Insumo& insumo) {
    cout << "\n  Insumo: " << negrita(insumo.nombre) << "    Existencia actual: "
         << negrita(formatoCantidad(insumo.existencia, insumo.unidad)) << "    "
         << celdaEstado(estadoStock(insumo), 12) << "\n\n";
}

// =====================================================================
//  ENTRADA (compra o recepción)
// =====================================================================
void pantallaEntrada(Inventario& inv) {
    limpiarPantalla();
    encabezado("REGISTRAR ENTRADA", "Compra o recepción de mercancía");
    notaCancelar();
    cout << "\n";

    const int id = elegirInsumo(inv);
    if (id == 0) return;
    const Insumo* insumo = inv.buscar(id);
    mostrarInsumoElegido(*insumo);

    double cantidad = 0.0;
    if (!leerCantidad("Cantidad recibida (" + insumo->unidad + ")", insumo->unidad, false, cantidad)) {
        operacionCancelada();
        return;
    }

    // Si el insumo ya tiene proveedor habitual, Enter lo usa
    string pregunta = "Proveedor";
    pregunta += insumo->proveedor.empty() ? " (opcional, Enter = ninguno)"
                                          : " (Enter = " + insumo->proveedor + ")";
    string proveedor;
    if (!leerTexto(pregunta, false, MAX_TEXTO, proveedor)) {
        operacionCancelada();
        return;
    }

    string error;
    if (!inv.registrarEntrada(id, cantidad, proveedor, error)) {
        mensajeError(error);
        pausar();
        return;
    }
    guardarCambios(inv);

    insumo = inv.buscar(id);  // se vuelve a buscar por si cambió la memoria
    cout << "\n";
    mensajeOk("Entrada registrada: +" + formatoCantidad(cantidad, insumo->unidad) + " de " +
              insumo->nombre + ".");
    mensajeInfo("Nueva existencia: " + formatoCantidad(insumo->existencia, insumo->unidad) + " (" +
                textoEstado(estadoStock(*insumo)) + ").");
    pausar();
}

// =====================================================================
//  SALIDA (uso o venta)
// =====================================================================
void pantallaSalida(Inventario& inv) {
    limpiarPantalla();
    encabezado("REGISTRAR SALIDA", "Insumo usado o vendido");
    notaCancelar();
    cout << "\n";

    const int id = elegirInsumo(inv);
    if (id == 0) return;
    const Insumo* insumo = inv.buscar(id);
    mostrarInsumoElegido(*insumo);

    if (insumo->existencia <= EPSILON) {
        mensajeError("No hay existencia de este insumo. Registra una entrada primero.");
        pausar();
        return;
    }

    // Se repite la pregunta hasta que la cantidad no pase de lo que hay
    double cantidad = 0.0;
    while (true) {
        if (!leerCantidad("Cantidad usada o vendida (" + insumo->unidad + ")", insumo->unidad,
                          false, cantidad)) {
            operacionCancelada();
            return;
        }
        if (cantidad <= insumo->existencia + EPSILON) {
            break;
        }
        mensajeError("No alcanza la existencia: hay " +
                     formatoCantidad(insumo->existencia, insumo->unidad) + ".");
    }

    string error;
    if (!inv.registrarSalida(id, cantidad, error)) {
        mensajeError(error);
        pausar();
        return;
    }
    guardarCambios(inv);

    insumo = inv.buscar(id);
    cout << "\n";
    mensajeOk("Salida registrada: -" + formatoCantidad(cantidad, insumo->unidad) + " de " +
              insumo->nombre + ".");
    mensajeInfo("Nueva existencia: " + formatoCantidad(insumo->existencia, insumo->unidad) + " (" +
                textoEstado(estadoStock(*insumo)) + ").");
    avisarEstado(*insumo);
    pausar();
}

// =====================================================================
//  MERMA (caducado, derramado, perdido)
// =====================================================================
void pantallaMerma(Inventario& inv) {
    limpiarPantalla();
    encabezado("REGISTRAR MERMA", "Producto caducado, derramado o perdido");
    notaCancelar();
    cout << "\n";

    const int id = elegirInsumo(inv);
    if (id == 0) return;
    const Insumo* insumo = inv.buscar(id);
    mostrarInsumoElegido(*insumo);

    if (insumo->existencia <= EPSILON) {
        mensajeError("No hay existencia de este insumo, no hay nada que dar de baja.");
        pausar();
        return;
    }

    double cantidad = 0.0;
    while (true) {
        if (!leerCantidad("Cantidad perdida (" + insumo->unidad + ")", insumo->unidad, false,
                          cantidad)) {
            operacionCancelada();
            return;
        }
        if (cantidad <= insumo->existencia + EPSILON) {
            break;
        }
        mensajeError("No alcanza la existencia: hay " +
                     formatoCantidad(insumo->existencia, insumo->unidad) + ".");
    }

    // Motivo: opciones rápidas + nota opcional
    cout << "\n";
    opcionMenu("1", "Caducado");
    opcionMenu("2", "Derramado");
    opcionMenu("3", "Perdido");
    opcionMenu("4", "Otro (escribir motivo)");
    int opcion = 0;
    if (!leerEntero("Elige el motivo", 1, 4, opcion)) {
        operacionCancelada();
        return;
    }

    string motivo;
    if (opcion == 1) motivo = "Caducado";
    if (opcion == 2) motivo = "Derramado";
    if (opcion == 3) motivo = "Perdido";
    string nota;
    if (opcion == 4) {
        if (!leerTexto("Escribe el motivo", true, 60, nota)) {
            operacionCancelada();
            return;
        }
        motivo = nota;
    } else {
        if (!leerTexto("Nota adicional (opcional, Enter = ninguna)", false, 60, nota)) {
            operacionCancelada();
            return;
        }
        if (!nota.empty()) {
            motivo += " - " + nota;
        }
    }

    string error;
    if (!inv.registrarMerma(id, cantidad, motivo, error)) {
        mensajeError(error);
        pausar();
        return;
    }
    guardarCambios(inv);

    insumo = inv.buscar(id);
    cout << "\n";
    mensajeOk("Merma registrada: -" + formatoCantidad(cantidad, insumo->unidad) + " de " +
              insumo->nombre + " (" + motivo + ").");
    mensajeInfo("Nueva existencia: " + formatoCantidad(insumo->existencia, insumo->unidad) + " (" +
                textoEstado(estadoStock(*insumo)) + ").");
    avisarEstado(*insumo);
    pausar();
}

// =====================================================================
//  ADMINISTRAR INSUMOS
// =====================================================================

// Formulario para dar de alta un insumo nuevo
static void registrarInsumo(Inventario& inv) {
    limpiarPantalla();
    encabezado("REGISTRAR INSUMO", "Alta de un producto nuevo en el almacén");
    notaCancelar();
    cout << "\n";

    // 1) Nombre (se avisa de inmediato si ya existe)
    string nombre;
    while (true) {
        if (!leerTexto("Nombre del insumo", true, MAX_TEXTO, nombre)) {
            operacionCancelada();
            return;
        }
        if (!inv.existeNombre(nombre)) {
            break;
        }
        mensajeError("Ya existe un insumo con ese nombre.");
    }

    // 2) Unidad de medida
    cout << "\n  Unidad de medida:\n";
    opcionMenu("1", "kg");
    opcionMenu("2", "litros");
    opcionMenu("3", "piezas");
    opcionMenu("4", "paquetes");
    opcionMenu("5", "Otra (escribir)");
    int opcionUnidad = 0;
    if (!leerEntero("Elige la unidad", 1, 5, opcionUnidad)) {
        operacionCancelada();
        return;
    }
    string unidad;
    if (opcionUnidad == 1) unidad = "kg";
    if (opcionUnidad == 2) unidad = "litros";
    if (opcionUnidad == 3) unidad = "piezas";
    if (opcionUnidad == 4) unidad = "paquetes";
    if (opcionUnidad == 5 &&
        !leerTexto("Escribe la unidad (ejemplo: g, ml, cajas)", true, MAX_UNIDAD, unidad)) {
        operacionCancelada();
        return;
    }

    // 3) Cantidades y proveedor
    cout << "\n";
    double existencia = 0.0;
    double minimo = 0.0;
    string proveedor;
    if (!leerCantidad("Existencia inicial (" + unidad + ")", unidad, true, existencia) ||
        !leerCantidad("Stock mínimo (" + unidad + ")", unidad, true, minimo) ||
        !leerTexto("Proveedor habitual (opcional, Enter = ninguno)", false, MAX_TEXTO, proveedor)) {
        operacionCancelada();
        return;
    }

    // 4) Resumen y confirmación
    seccion("Resumen");
    cout << "  " << celda("Nombre", 20) << negrita(nombre) << "\n";
    cout << "  " << celda("Unidad", 20) << unidad << "\n";
    cout << "  " << celda("Existencia inicial", 20) << formatoCantidad(existencia, unidad) << "\n";
    cout << "  " << celda("Stock mínimo", 20) << formatoCantidad(minimo, unidad) << "\n";
    cout << "  " << celda("Proveedor", 20) << (proveedor.empty() ? gris("(ninguno)") : proveedor) << "\n\n";
    if (!confirmar("¿Guardar este insumo?")) {
        operacionCancelada();
        return;
    }

    string error;
    if (!inv.agregarInsumo(nombre, unidad, existencia, minimo, proveedor, error)) {
        mensajeError(error);
        pausar();
        return;
    }
    guardarCambios(inv);
    cout << "\n";
    mensajeOk("Insumo registrado con el ID " + to_string(inv.obtenerInsumos().back().id) + ".");
    pausar();
}

static void buscarInsumo(const Inventario& inv) {
    limpiarPantalla();
    encabezado("BUSCAR INSUMO", "Consulta de un insumo y sus últimos movimientos");
    notaCancelar();
    cout << "\n";

    const int id = elegirInsumo(inv);
    if (id == 0) return;
    fichaInsumo(inv, id);
    pausar();
}

static void cambiarMinimo(Inventario& inv) {
    limpiarPantalla();
    encabezado("CAMBIAR STOCK MÍNIMO", "Define cuándo avisar que hay que comprar");
    notaCancelar();
    cout << "\n";

    const int id = elegirInsumo(inv);
    if (id == 0) return;
    const Insumo* insumo = inv.buscar(id);
    cout << "\n  Insumo: " << negrita(insumo->nombre) << "    Mínimo actual: "
         << negrita(formatoCantidad(insumo->stockMinimo, insumo->unidad)) << "\n\n";

    double nuevo = 0.0;
    if (!leerCantidad("Nuevo stock mínimo (" + insumo->unidad + ")", insumo->unidad, true, nuevo)) {
        operacionCancelada();
        return;
    }
    string error;
    if (!inv.cambiarStockMinimo(id, nuevo, error)) {
        mensajeError(error);
        pausar();
        return;
    }
    guardarCambios(inv);

    insumo = inv.buscar(id);
    cout << "\n";
    mensajeOk("Mínimo actualizado a " + formatoCantidad(insumo->stockMinimo, insumo->unidad) + ".");
    mensajeInfo("Estado actual: " + textoEstado(estadoStock(*insumo)) + ".");
    pausar();
}

static void cambiarProveedorHabitual(Inventario& inv) {
    limpiarPantalla();
    encabezado("CAMBIAR PROVEEDOR", "Proveedor habitual de un insumo");
    notaCancelar();
    cout << "\n";

    const int id = elegirInsumo(inv);
    if (id == 0) return;
    const Insumo* insumo = inv.buscar(id);
    cout << "\n  Insumo: " << negrita(insumo->nombre) << "    Proveedor actual: "
         << (insumo->proveedor.empty() ? gris("(ninguno)") : insumo->proveedor) << "\n\n";

    string proveedor;
    if (!leerTexto("Nuevo proveedor (Enter = dejar sin proveedor)", false, MAX_TEXTO, proveedor)) {
        operacionCancelada();
        return;
    }
    string error;
    if (!inv.cambiarProveedor(id, proveedor, error)) {
        mensajeError(error);
        pausar();
        return;
    }
    guardarCambios(inv);
    cout << "\n";
    mensajeOk("Proveedor actualizado.");
    pausar();
}

static void eliminarInsumo(Inventario& inv) {
    limpiarPantalla();
    encabezado("ELIMINAR INSUMO", "Quita un insumo del catálogo");
    notaCancelar();
    cout << "\n";

    const int id = elegirInsumo(inv);
    if (id == 0) return;
    const Insumo* insumo = inv.buscar(id);
    const string nombre = insumo->nombre;  // se copia: el puntero dejará de ser válido
    cout << "\n  Insumo: " << negrita(nombre) << "    Existencia: "
         << formatoCantidad(insumo->existencia, insumo->unidad) << "\n\n";

    if (insumo->existencia > EPSILON) {
        mensajeAviso("Todavía hay existencia de este insumo.");
    }
    mensajeInfo("Su historial de movimientos se conserva en los reportes.");
    if (!confirmar("¿Seguro que quieres eliminar \"" + nombre + "\"?")) {
        operacionCancelada();
        return;
    }

    string error;
    if (!inv.eliminarInsumo(id, error)) {
        mensajeError(error);
        pausar();
        return;
    }
    guardarCambios(inv);
    cout << "\n";
    mensajeOk("Insumo \"" + nombre + "\" eliminado.");
    pausar();
}

void menuInsumos(Inventario& inv) {
    while (true) {
        limpiarPantalla();
        encabezado("ADMINISTRAR INSUMOS", "Catálogo del almacén");
        opcionMenu("1", "Registrar insumo nuevo");
        opcionMenu("2", "Buscar insumo (ficha y movimientos)");
        opcionMenu("3", "Cambiar stock mínimo");
        opcionMenu("4", "Cambiar proveedor habitual");
        opcionMenu("5", "Eliminar insumo");
        opcionMenu("0", "Volver al menú principal");
        cout << "\n";

        switch (leerOpcion("Elige una opción", 0, 5)) {
            case 1: registrarInsumo(inv); break;
            case 2: buscarInsumo(inv); break;
            case 3: cambiarMinimo(inv); break;
            case 4: cambiarProveedorHabitual(inv); break;
            case 5: eliminarInsumo(inv); break;
            default: return;  // 0 = volver
        }
    }
}

// =====================================================================
//  REPORTES
// =====================================================================

// Pide un periodo y muestra el reporte que se le pase como función
static void reporteConPeriodo(const Inventario& inv,
                              void (*reporte)(const Inventario&, const string&)) {
    limpiarPantalla();
    encabezado("PERIODO DEL REPORTE", "Elige qué fechas incluir");
    notaCancelar();
    cout << "\n";

    string periodo;
    if (!leerPeriodo(periodo)) {
        return;  // canceló: vuelve al menú de reportes
    }
    reporte(inv, periodo);
    pausar();
}

static void pantallaHistorial(const Inventario& inv) {
    limpiarPantalla();
    encabezado("HISTORIAL DE MOVIMIENTOS", "Elige los filtros");
    notaCancelar();
    cout << "\n";

    int id = 0;
    if (confirmar("¿Filtrar por un insumo?")) {
        id = elegirInsumo(inv);
        if (id == 0) return;
    }
    string periodo;
    if (!leerPeriodo(periodo)) return;
    int limite = 0;
    if (!leerEntero("¿Cuántos movimientos mostrar? (0 = todos, por páginas)", 0, 5000, limite)) return;

    historialMovimientos(inv, id, periodo, limite);
    pausar();
}

static void pantallaExportar(const Inventario& inv) {
    limpiarPantalla();
    encabezado("EXPORTAR A CSV", "Para abrir en Excel o importar a MySQL");
    if (exportarCSV(inv)) {
        mensajeOk("Archivos creados:");
        cout << "    " << RUTA_CSV_INSUMOS << "\n    " << RUTA_CSV_MOVIMIENTOS << "\n";
    } else {
        mensajeError("No se pudieron crear los archivos. Revisa que exista la carpeta data.");
    }
    pausar();
}

void menuReportes(Inventario& inv) {
    while (true) {
        limpiarPantalla();
        encabezado("REPORTES", "Consumo, compras, mermas e historial");
        opcionMenu("1", "Consumo (lo que se usó o vendió)");
        opcionMenu("2", "Compras y proveedores");
        opcionMenu("3", "Mermas (pérdidas)");
        opcionMenu("4", "Lista de compras sugerida");
        opcionMenu("5", "Historial de movimientos");
        opcionMenu("6", "Exportar a CSV (Excel / MySQL)");
        opcionMenu("0", "Volver al menú principal");
        cout << "\n";

        switch (leerOpcion("Elige una opción", 0, 6)) {
            case 1: reporteConPeriodo(inv, reporteConsumo); break;
            case 2: reporteConPeriodo(inv, reporteCompras); break;
            case 3: reporteConPeriodo(inv, reporteMermas); break;
            case 4: listaComprasSugerida(inv); pausar(); break;
            case 5: pantallaHistorial(inv); break;
            case 6: pantallaExportar(inv); break;
            default: return;  // 0 = volver
        }
    }
}
