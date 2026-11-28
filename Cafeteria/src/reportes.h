// =====================================================================
//  reportes.h  ·  FRONT-END
//  ---------------------------------------------------------------------
//  Tablas y reportes que se muestran en pantalla. Solo LEEN el
//  inventario (const); nunca modifican datos.
//  Cada reporte limpia la pantalla y dibuja su propio encabezado;
//  quien lo llama decide si hace una pausa después.
//
//  Parámetro "periodo": "" = todo el historial, "AAAA-MM" = un mes,
//  "AAAA-MM-DD" = un día.
// =====================================================================
#pragma once

#include <string>
#include <vector>

#include "inventario.h"

// Meta de compra: se sugiere comprar hasta tener 2 veces el stock mínimo
const double FACTOR_REABASTECER = 2.0;

// Cuántas filas se muestran antes de preguntar si se sigue (historial)
const int FILAS_POR_PAGINA = 15;

// ---- Tablas reutilizables ----
void tablaExistencias(const std::vector<const Insumo*>& lista);  // tabla con estado
void catalogoInsumos(const Inventario& inventario);              // todos los insumos
int contarAlertas(const Inventario& inventario);                 // agotados + por agotarse
void fichaInsumo(const Inventario& inventario, int id);          // detalle de un insumo

// ---- Pantallas de consulta ----
void mostrarExistencias(const Inventario& inventario);
void mostrarAlertas(const Inventario& inventario);

// ---- Reportes ----
void reporteConsumo(const Inventario& inventario, const std::string& periodo);
void reporteCompras(const Inventario& inventario, const std::string& periodo);
void reporteMermas(const Inventario& inventario, const std::string& periodo);
void listaComprasSugerida(const Inventario& inventario);

// idInsumo = 0 muestra todos; limite = 0 muestra todo con paginación
void historialMovimientos(const Inventario& inventario, int idInsumo,
                          const std::string& periodo, int limite);
