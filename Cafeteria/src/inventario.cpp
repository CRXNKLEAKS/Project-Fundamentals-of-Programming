// =====================================================================
//  inventario.cpp  ·  BACK-END
//  Reglas del negocio: alta de insumos, entradas, salidas, mermas y
//  todas las validaciones para que el inventario nunca quede mal.
// =====================================================================
#include "inventario.h"

#include <cmath>

using namespace std;

// =====================================================================
//  Validaciones internas (solo se usan dentro de este archivo)
// =====================================================================

// Revisa un texto: obligatorio, largo máximo y sin el carácter '|'.
// El '|' está prohibido porque separa los campos en los archivos .txt.
static bool textoValido(const string& texto, const string& campo,
                        bool obligatorio, size_t maximo, string& error) {
    if (obligatorio && texto.empty()) {
        error = "El campo \"" + campo + "\" es obligatorio.";
        return false;
    }
    if (texto.find('|') != string::npos) {
        error = "El campo \"" + campo + "\" no puede llevar el carácter |.";
        return false;
    }
    if (contarLetras(texto) > maximo) {
        error = "El campo \"" + campo + "\" admite máximo " + to_string(maximo) + " letras.";
        return false;
    }
    return true;
}

// Revisa un número: que sea válido, que esté en rango y que sea entero
// cuando la unidad lo pide (piezas, paquetes...).
static bool numeroValido(double valor, bool permitirCero, const string& unidad,
                         const string& campo, string& error) {
    // "!(valor >= 0)" también detecta valores inválidos como NaN
    if (permitirCero && !(valor >= 0.0)) {
        error = campo + " no puede ser menor que 0.";
        return false;
    }
    if (!permitirCero && !(valor > EPSILON)) {
        error = campo + " debe ser mayor que 0.";
        return false;
    }
    if (valor > MAX_CANTIDAD) {
        error = campo + " es demasiado grande (máximo 1000000).";
        return false;
    }
    if (unidadSoloEnteros(unidad) && !esEntero(valor)) {
        error = campo + " debe ser un número entero porque la unidad es \"" + unidad + "\".";
        return false;
    }
    return true;
}

// =====================================================================
//  Alta de insumos
// =====================================================================
bool Inventario::agregarInsumo(const string& nombre, const string& unidad,
                               double existencia, double stockMinimo,
                               const string& proveedor, string& error) {
    // 1) Quitar espacios sobrantes al inicio y al final
    const string nom = recortar(nombre);
    const string uni = recortar(unidad);
    const string prov = recortar(proveedor);

    // 2) Validar los textos
    if (!textoValido(nom, "Nombre", true, MAX_TEXTO, error)) return false;
    if (!textoValido(uni, "Unidad", true, MAX_UNIDAD, error)) return false;
    if (!textoValido(prov, "Proveedor", false, MAX_TEXTO, error)) return false;

    // 3) No repetir nombres ("Café" y "cafe" se consideran iguales)
    if (existeNombre(nom)) {
        error = "Ya existe un insumo llamado \"" + nom + "\".";
        return false;
    }

    // 4) Validar las cantidades (aquí sí se permite 0)
    if (!numeroValido(existencia, true, uni, "La existencia", error)) return false;
    if (!numeroValido(stockMinimo, true, uni, "El stock mínimo", error)) return false;

    // 5) Crear el insumo con el siguiente ID disponible
    Insumo nuevo;
    nuevo.id = siguienteId;
    nuevo.nombre = nom;
    nuevo.unidad = uni;
    nuevo.existencia = existencia;
    nuevo.stockMinimo = stockMinimo;
    nuevo.proveedor = prov;

    insumos.push_back(nuevo);
    ++siguienteId;  // el ID usado ya no se vuelve a asignar
    return true;
}

// =====================================================================
//  Movimientos: entrada, salida y merma
// =====================================================================
bool Inventario::registrarEntrada(int id, double cantidad,
                                  const string& proveedor, string& error) {
    string prov = recortar(proveedor);
    // Si no se escribió proveedor se usa el habitual del insumo
    if (prov.empty()) {
        const Insumo* insumo = buscar(id);
        if (insumo != nullptr) {
            prov = insumo->proveedor;
        }
    }
    return registrarMovimiento(id, ENTRADA, cantidad, "", prov, error);
}

bool Inventario::registrarSalida(int id, double cantidad, string& error) {
    return registrarMovimiento(id, SALIDA, cantidad, "", "", error);
}

bool Inventario::registrarMerma(int id, double cantidad, const string& nota, string& error) {
    return registrarMovimiento(id, MERMA, cantidad, recortar(nota), "", error);
}

// Función central: todas las entradas, salidas y mermas pasan por aquí,
// así las validaciones están en un solo lugar.
bool Inventario::registrarMovimiento(int id, TipoMovimiento tipo, double cantidad,
                                     const string& nota, const string& proveedor,
                                     string& error) {
    // 1) El insumo debe existir
    Insumo* insumo = buscarEditable(id);
    if (insumo == nullptr) {
        error = "No existe un insumo con el ID " + to_string(id) + ".";
        return false;
    }

    // 2) La cantidad debe ser mayor que 0 (y entera si son piezas)
    if (!numeroValido(cantidad, false, insumo->unidad, "La cantidad", error)) {
        return false;
    }

    // 3) Salidas y mermas no pueden ser mayores que la existencia
    if (tipo != ENTRADA && cantidad > insumo->existencia + EPSILON) {
        error = "No alcanza la existencia: hay " +
                formatoCantidad(insumo->existencia, insumo->unidad) +
                " y se intentó sacar " + formatoCantidad(cantidad, insumo->unidad) + ".";
        return false;
    }

    // 4) Una entrada no puede pasar del máximo permitido
    if (tipo == ENTRADA && insumo->existencia + cantidad > MAX_CANTIDAD) {
        error = "La existencia resultante sería demasiado grande.";
        return false;
    }

    // 5) Validar los textos del movimiento
    if (tipo == MERMA && !textoValido(nota, "Motivo", true, MAX_NOTA, error)) {
        return false;
    }
    if (!textoValido(proveedor, "Proveedor", false, MAX_TEXTO, error)) {
        return false;
    }

    // 6) Actualizar la existencia
    if (tipo == ENTRADA) {
        insumo->existencia += cantidad;
    } else {
        insumo->existencia -= cantidad;
    }
    if (fabs(insumo->existencia) < EPSILON) {
        insumo->existencia = 0.0;  // limpia residuos como 0.0000000001
    }

    // 7) Guardar el movimiento en el historial
    Movimiento movimiento;
    movimiento.fecha = fechaActual();
    movimiento.idInsumo = id;
    movimiento.tipo = tipo;
    movimiento.cantidad = cantidad;
    movimiento.nota = (tipo == MERMA) ? nota : "";
    movimiento.proveedor = (tipo == ENTRADA) ? proveedor : "";
    movimientos.push_back(movimiento);
    return true;
}

// =====================================================================
//  Cambios al catálogo
// =====================================================================
bool Inventario::cambiarStockMinimo(int id, double nuevoMinimo, string& error) {
    Insumo* insumo = buscarEditable(id);
    if (insumo == nullptr) {
        error = "No existe un insumo con el ID " + to_string(id) + ".";
        return false;
    }
    if (!numeroValido(nuevoMinimo, true, insumo->unidad, "El stock mínimo", error)) {
        return false;
    }
    insumo->stockMinimo = nuevoMinimo;
    return true;
}

bool Inventario::cambiarProveedor(int id, const string& proveedor, string& error) {
    Insumo* insumo = buscarEditable(id);
    if (insumo == nullptr) {
        error = "No existe un insumo con el ID " + to_string(id) + ".";
        return false;
    }
    const string prov = recortar(proveedor);
    if (!textoValido(prov, "Proveedor", false, MAX_TEXTO, error)) {
        return false;
    }
    insumo->proveedor = prov;
    return true;
}

bool Inventario::eliminarInsumo(int id, string& error) {
    for (size_t i = 0; i < insumos.size(); ++i) {
        if (insumos[i].id == id) {
            // Se borra del catálogo; los movimientos se quedan como historial
            insumos.erase(insumos.begin() + static_cast<long>(i));
            return true;
        }
    }
    error = "No existe un insumo con el ID " + to_string(id) + ".";
    return false;
}

// =====================================================================
//  Consultas
// =====================================================================
const Insumo* Inventario::buscar(int id) const {
    for (const Insumo& insumo : insumos) {
        if (insumo.id == id) {
            return &insumo;
        }
    }
    return nullptr;
}

Insumo* Inventario::buscarEditable(int id) {
    for (Insumo& insumo : insumos) {
        if (insumo.id == id) {
            return &insumo;
        }
    }
    return nullptr;
}

vector<const Insumo*> Inventario::buscarPorNombre(const string& parte) const {
    vector<const Insumo*> encontrados;
    const string clave = normalizarTexto(parte);
    if (clave.empty()) {
        return encontrados;  // búsqueda vacía: no regresa nada
    }
    for (const Insumo& insumo : insumos) {
        // "cafe" encuentra "Café en grano" y "Café molido"
        if (normalizarTexto(insumo.nombre).find(clave) != string::npos) {
            encontrados.push_back(&insumo);
        }
    }
    return encontrados;
}

bool Inventario::existeNombre(const string& nombre) const {
    const string clave = normalizarTexto(nombre);
    for (const Insumo& insumo : insumos) {
        if (normalizarTexto(insumo.nombre) == clave) {
            return true;
        }
    }
    return false;
}

const vector<Insumo>& Inventario::obtenerInsumos() const {
    return insumos;
}

const vector<Movimiento>& Inventario::obtenerMovimientos() const {
    return movimientos;
}

// =====================================================================
//  Carga desde archivo
// =====================================================================
void Inventario::reemplazarDatos(const vector<Insumo>& nuevosInsumos,
                                 const vector<Movimiento>& nuevosMovimientos) {
    insumos = nuevosInsumos;
    movimientos = nuevosMovimientos;

    // El siguiente ID se calcula con los insumos Y con los movimientos,
    // para que un insumo nuevo no herede el historial de uno eliminado.
    int mayor = 0;
    for (const Insumo& insumo : insumos) {
        if (insumo.id > mayor) mayor = insumo.id;
    }
    for (const Movimiento& movimiento : movimientos) {
        if (movimiento.idInsumo > mayor) mayor = movimiento.idInsumo;
    }
    siguienteId = mayor + 1;
}
