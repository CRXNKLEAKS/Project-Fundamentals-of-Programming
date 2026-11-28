// =====================================================================
//  insumo.h  ·  BACK-END
//  ---------------------------------------------------------------------
//  Define los datos con los que trabaja todo el programa:
//    - Insumo:     un producto del almacén (café, leche, vasos...).
//    - Movimiento: una entrada, salida o merma de un insumo.
//  También declara funciones pequeñas que comparten todos los módulos:
//  estado del stock, fecha actual y utilidades de texto y números.
// =====================================================================
#pragma once

#include <cstddef>
#include <string>

// ---------------------------------------------------------------------
//  Constantes del sistema
// ---------------------------------------------------------------------

// "Por agotarse" = existencia hasta 20 % arriba del stock mínimo.
// Ejemplo: mínimo 10 kg -> "Por agotarse" de 10.01 kg a 12 kg.
// (Confirmar este porcentaje con el encargado de la cafetería.)
const double MARGEN_POR_AGOTARSE = 0.20;

// Tolerancia para comparar decimales (evita errores como 0.1 + 0.2 != 0.3)
const double EPSILON = 1e-9;

// Cantidad máxima aceptada en cualquier captura (evita errores de dedo)
const double MAX_CANTIDAD = 1000000.0;

// Largo máximo (en letras) de nombres y proveedores
const std::size_t MAX_TEXTO = 40;

// Largo máximo de una unidad de medida ("kg", "litros", "piezas"...)
const std::size_t MAX_UNIDAD = 12;

// Largo máximo de la nota (motivo) de una merma
const std::size_t MAX_NOTA = 80;

// ---------------------------------------------------------------------
//  Tipos de datos
// ---------------------------------------------------------------------

// Tipo de movimiento que cambia la existencia de un insumo
enum TipoMovimiento {
    ENTRADA,  // compra o recepción: suma a la existencia
    SALIDA,   // uso o venta: resta a la existencia
    MERMA     // pérdida (caducado, derramado, perdido): resta a la existencia
};

// Estado de un insumo al comparar su existencia con su stock mínimo
enum EstadoStock {
    SUFICIENTE,    // arriba del margen: no hay que hacer nada
    POR_AGOTARSE,  // cerca del mínimo: preparar la compra
    AGOTADO        // en el mínimo o debajo: reabastecer de inmediato
};

// Un insumo del almacén de la cafetería
struct Insumo {
    int id = 0;                // número único; nunca se reutiliza
    std::string nombre;        // ejemplo: "Café en grano"
    std::string unidad;        // kg, litros, piezas...
    double existencia = 0.0;   // cantidad que hay ahora
    double stockMinimo = 0.0;  // cantidad mínima antes de comprar
    std::string proveedor;     // proveedor habitual (puede ir vacío)
};

// Un registro del historial: cada entrada, salida o merma
struct Movimiento {
    std::string fecha;              // "AAAA-MM-DD HH:MM"
    int idInsumo = 0;               // a qué insumo pertenece
    TipoMovimiento tipo = ENTRADA;  // entrada, salida o merma
    double cantidad = 0.0;          // siempre positiva
    std::string nota;               // motivo de la merma (solo en mermas)
    std::string proveedor;          // quién entregó (solo en entradas)
};

// ---------------------------------------------------------------------
//  Funciones compartidas (se programan en insumo.cpp)
// ---------------------------------------------------------------------

// Calcula Suficiente / Por agotarse / Agotado según existencia y mínimo
EstadoStock estadoStock(const Insumo& insumo);

// Fecha y hora de la computadora con formato "AAAA-MM-DD HH:MM"
std::string fechaActual();

// true si la unidad solo admite cantidades enteras (piezas, paquetes...)
bool unidadSoloEnteros(const std::string& unidad);

// true si un número decimal no tiene parte fraccionaria (3.0 -> true)
bool esEntero(double valor);

// Número como texto, sin unidad: "8.50" o "350" (si la unidad es entera)
std::string formatoNumero(double valor, const std::string& unidad);

// Número como texto con su unidad: "8.50 kg" o "350 piezas"
std::string formatoCantidad(double valor, const std::string& unidad);

// Quita espacios, tabuladores y saltos de línea al inicio y al final
std::string recortar(const std::string& texto);

// Minúsculas y sin acentos, para comparar y buscar ("Café" -> "cafe")
std::string normalizarTexto(const std::string& texto);

// Cuenta letras reales (una "é" cuenta como 1 aunque ocupe 2 bytes)
std::size_t contarLetras(const std::string& texto);
