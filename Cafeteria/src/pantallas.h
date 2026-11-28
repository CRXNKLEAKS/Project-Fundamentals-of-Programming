// =====================================================================
//  pantallas.h  ·  FRONT-END
//  ---------------------------------------------------------------------
//  Menús y formularios que usan el inventario. Cada pantalla pide los
//  datos, llama al back-end, muestra el resultado y guarda en archivo.
// =====================================================================
#pragma once

#include "inventario.h"

void menuInsumos(Inventario& inventario);    // registrar, buscar, mínimo, proveedor, eliminar
void pantallaEntrada(Inventario& inventario);  // compra o recepción
void pantallaSalida(Inventario& inventario);   // uso o venta
void pantallaMerma(Inventario& inventario);    // caducado, derramado, perdido
void menuReportes(Inventario& inventario);     // reportes e historial
