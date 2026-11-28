// =====================================================================
//  inventario.h  ·  BACK-END
//  ---------------------------------------------------------------------
//  Clase Inventario: guarda en memoria los insumos y los movimientos y
//  aplica las reglas del negocio (validaciones).
//
//  Contrato con el front-end:
//    - Las funciones que modifican datos devuelven true si se pudo.
//    - Si no se pudo, devuelven false y escriben el motivo en "error"
//      para que la pantalla solo tenga que mostrarlo.
//    - Los punteros que devuelven buscar() y buscarPorNombre() dejan de
//      ser válidos después de agregar o eliminar un insumo: úsalos de
//      inmediato y vuelve a buscar si hiciste un cambio.
// =====================================================================
#pragma once

#include <string>
#include <vector>

#include "insumo.h"

class Inventario {
public:
    // ---------------- Operaciones que modifican datos ----------------

    // Da de alta un insumo nuevo; el ID se asigna automáticamente.
    bool agregarInsumo(const std::string& nombre, const std::string& unidad,
                       double existencia, double stockMinimo,
                       const std::string& proveedor, std::string& error);

    // Suma una compra o recepción a la existencia.
    // Si "proveedor" va vacío se usa el proveedor habitual del insumo.
    bool registrarEntrada(int id, double cantidad,
                          const std::string& proveedor, std::string& error);

    // Resta lo que se usó o vendió. No deja sacar más de lo que hay.
    bool registrarSalida(int id, double cantidad, std::string& error);

    // Resta una pérdida (caducado, derramado, perdido) con su motivo.
    bool registrarMerma(int id, double cantidad,
                        const std::string& nota, std::string& error);

    // Cambia la cantidad mínima que dispara la alerta de compra.
    bool cambiarStockMinimo(int id, double nuevoMinimo, std::string& error);

    // Cambia el proveedor habitual (vacío = sin proveedor).
    bool cambiarProveedor(int id, const std::string& proveedor, std::string& error);

    // Quita un insumo del catálogo. Su historial de movimientos se conserva.
    bool eliminarInsumo(int id, std::string& error);

    // ---------------- Consultas (no modifican nada) ----------------

    // Busca por ID; devuelve nullptr si no existe.
    const Insumo* buscar(int id) const;

    // Busca por parte del nombre, sin importar mayúsculas ni acentos.
    std::vector<const Insumo*> buscarPorNombre(const std::string& parte) const;

    // true si ya hay un insumo con ese nombre (sin mayúsculas ni acentos).
    bool existeNombre(const std::string& nombre) const;

    const std::vector<Insumo>& obtenerInsumos() const;
    const std::vector<Movimiento>& obtenerMovimientos() const;

    // ---------------- Solo para el módulo archivo ----------------

    // Reemplaza todo lo que hay en memoria con lo que se leyó del disco
    // y recalcula el siguiente ID para que nunca se repita.
    void reemplazarDatos(const std::vector<Insumo>& nuevosInsumos,
                         const std::vector<Movimiento>& nuevosMovimientos);

private:
    std::vector<Insumo> insumos;          // catálogo actual
    std::vector<Movimiento> movimientos;  // historial en orden de captura
    int siguienteId = 1;                  // ID que recibirá el próximo insumo

    // Igual que buscar(), pero permite modificar el insumo encontrado.
    Insumo* buscarEditable(int id);

    // Aplica entradas, salidas y mermas con todas sus validaciones
    // y guarda el movimiento en el historial.
    bool registrarMovimiento(int id, TipoMovimiento tipo, double cantidad,
                             const std::string& nota, const std::string& proveedor,
                             std::string& error);
};
