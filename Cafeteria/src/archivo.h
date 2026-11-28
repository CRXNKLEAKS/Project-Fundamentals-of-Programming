// =====================================================================
//  archivo.h  ·  BACK-END
//  ---------------------------------------------------------------------
//  Guardar y cargar los datos en archivos de texto (fstream).
//  Toda la lectura y escritura del programa vive SOLO en este módulo:
//  si algún día se cambia a MySQL, solo se modifica archivo.cpp.
//
//  Formato: un registro por línea, campos separados por '|'
//    data/inventario.txt   id|nombre|unidad|existencia|minimo|proveedor
//    data/movimientos.txt  fecha|id|tipo|cantidad|nota|proveedor
// =====================================================================
#pragma once

#include <string>

#include "inventario.h"

// Rutas relativas: el programa debe ejecutarse desde la carpeta Cafeteria
const std::string RUTA_INVENTARIO = "data/inventario.txt";
const std::string RUTA_MOVIMIENTOS = "data/movimientos.txt";
const std::string RUTA_CSV_INSUMOS = "data/insumos.csv";
const std::string RUTA_CSV_MOVIMIENTOS = "data/movimientos.csv";

// Lee los dos archivos y los pasa al inventario.
//  - Devuelve false si no existe data/inventario.txt (inicia vacío).
//  - En "lineasIgnoradas" regresa cuántas líneas dañadas se saltaron;
//    en ese caso deja una copia del original con terminación .bak
bool cargarDatos(Inventario& inventario, int& lineasIgnoradas);

// Escribe los dos archivos. Devuelve false si no se pudo escribir.
bool guardarDatos(const Inventario& inventario);

// Crea data/insumos.csv y data/movimientos.csv con el mismo orden de
// columnas que los .txt; se abren en Excel o se importan a MySQL.
bool exportarCSV(const Inventario& inventario);
