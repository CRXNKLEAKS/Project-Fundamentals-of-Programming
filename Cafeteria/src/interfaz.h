// =====================================================================
//  interfaz.h  ·  FRONT-END
//  ---------------------------------------------------------------------
//  Herramientas visuales y de captura que usan todas las pantallas:
//    - limpiar pantalla, encabezados con marco, colores y mensajes
//    - tablas alineadas (aunque haya acentos)
//    - lectura segura de números y textos (nunca se cicla)
//
//  Convención: en cualquier pregunta el usuario puede escribir "x"
//  para cancelar; las funciones leerXxx() devuelven false si cancela.
// =====================================================================
#pragma once

#include <cstddef>
#include <string>

#include "insumo.h"

// ---------------------------------------------------------------------
//  Configuración visual (cámbiala aquí si algo se ve raro)
// ---------------------------------------------------------------------

// false si en tu consola aparecen símbolos como ←[32m en vez de colores
const bool USAR_COLORES = true;

// false si los marcos se ven como signos de interrogación o cuadros
const bool USAR_MARCOS_UNICODE = true;

// Ancho de los marcos y líneas, en caracteres
const int ANCHO_PANTALLA = 80;

// ---------------------------------------------------------------------
//  Consola
// ---------------------------------------------------------------------
void iniciarConsola();   // prepara acentos y colores (Windows)
void limpiarPantalla();  // borra la pantalla
void pausar();           // "Presiona Enter para continuar..."

// ---------------------------------------------------------------------
//  Colores (si USAR_COLORES es false regresan el texto sin cambios)
// ---------------------------------------------------------------------
std::string negrita(const std::string& texto);
std::string verde(const std::string& texto);
std::string amarillo(const std::string& texto);
std::string rojo(const std::string& texto);
std::string cian(const std::string& texto);
std::string gris(const std::string& texto);

// ---------------------------------------------------------------------
//  Elementos de pantalla
// ---------------------------------------------------------------------
void imprimirLinea();                                    // línea horizontal
void encabezado(const std::string& titulo,
                const std::string& subtitulo = "");      // título dentro de un marco
void seccion(const std::string& titulo);                 // ── Título ────────
void opcionMenu(const std::string& tecla,
                const std::string& texto);               //  [1]  Texto
void filaTitulos(const std::string& texto);              // títulos de tabla + línea
void notaCancelar();                                     // "Escribe x para cancelar"

void mensajeOk(const std::string& texto);     // [ OK ]    en verde
void mensajeError(const std::string& texto);  // [ERROR]   en rojo
void mensajeAviso(const std::string& texto);  // [AVISO]   en amarillo
void mensajeInfo(const std::string& texto);   // [INFO]    en cian

// ---------------------------------------------------------------------
//  Tablas: celdas con ancho fijo (cuentan letras, no bytes)
// ---------------------------------------------------------------------
std::string repetir(const std::string& texto, int veces);
std::string celda(const std::string& texto, int ancho);         // alineada a la izquierda
std::string celdaDerecha(const std::string& texto, int ancho);  // alineada a la derecha

std::string textoEstado(EstadoStock estado);                 // "Suficiente"...
std::string celdaEstado(EstadoStock estado, int ancho);      // con color
std::string textoTipo(TipoMovimiento tipo);                  // "Entrada"...
std::string celdaTipo(TipoMovimiento tipo, int ancho);       // con color
std::string barraNivel(const Insumo& insumo);                // [████░░] de 8 caracteres

// ---------------------------------------------------------------------
//  Lectura segura
// ---------------------------------------------------------------------

// Muestra la pregunta y lee una línea ya recortada. Si se cierra la
// entrada (Ctrl+Z / Ctrl+D) el programa termina sin ciclarse.
std::string pedirLinea(const std::string& pregunta);

// true si el usuario escribió "x" (cancelar)
bool esCancelar(const std::string& texto);

// Opción de un menú: repite hasta que sea un entero entre minimo y maximo
int leerOpcion(const std::string& pregunta, int minimo, int maximo);

// Igual, pero el usuario puede cancelar con "x" (devuelve false)
bool leerEntero(const std::string& pregunta, int minimo, int maximo, int& valor);

// Decimal entre minimo y maximo; acepta 1.5 y 1,5 (máximo 3 decimales)
bool leerDecimal(const std::string& pregunta, double minimo, double maximo, double& valor);

// Cantidad de un insumo: no negativa, entera si la unidad es de piezas,
// y mayor que 0 salvo que permitirCero sea true
bool leerCantidad(const std::string& pregunta, const std::string& unidad,
                  bool permitirCero, double& valor);

// Texto libre: sin el carácter '|' y con largo máximo.
// Si no es obligatorio, Enter devuelve true con el texto vacío.
bool leerTexto(const std::string& pregunta, bool obligatorio,
               std::size_t maximo, std::string& texto);

// Pregunta sí/no (Enter = no)
bool confirmar(const std::string& pregunta);

// Periodo AAAA-MM o AAAA-MM-DD; Enter = todo el historial (periodo vacío)
bool leerPeriodo(std::string& periodo);
