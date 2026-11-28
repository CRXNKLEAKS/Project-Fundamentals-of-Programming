// =====================================================================
//  main.cpp  ·  FRONT-END
//  Programa de control de inventario para una cafetería.
//  Aquí solo vive el menú principal: carga los datos, muestra el
//  resumen, manda a cada pantalla y guarda al salir.
//
//  Compilar (desde la carpeta Cafeteria):
//    g++ -std=c++17 -Wall -Wextra src/*.cpp -o cafeteria
// =====================================================================
#include <iostream>
#include <string>

#include "archivo.h"
#include "interfaz.h"
#include "inventario.h"
#include "pantallas.h"
#include "reportes.h"

using namespace std;

// Dibuja el menú principal con la barra de resumen (fecha, insumos, alertas)
static void mostrarMenuPrincipal(const Inventario& inv) {
    limpiarPantalla();
    encabezado("CAFETERÍA · CONTROL DE INVENTARIO", "Fundamentos de Programación · UPP");

    const int totalInsumos = static_cast<int>(inv.obtenerInsumos().size());
    const int alertas = contarAlertas(inv);
    cout << "  Fecha: " << negrita(fechaActual())
         << "     Insumos: " << negrita(to_string(totalInsumos))
         << "     Alertas: " << (alertas > 0 ? rojo(to_string(alertas)) : verde("0")) << "\n";

    if (alertas > 0) {
        cout << "\n";
        mensajeAviso(to_string(alertas) + (alertas == 1 ? " insumo necesita atención" : " insumos necesitan atención") +
                     ". Revisa la opción 5.");
    }

    seccion("MENÚ PRINCIPAL");
    opcionMenu("1", "Registrar entrada (compra o recepción)");
    opcionMenu("2", "Registrar salida (uso o venta)");
    opcionMenu("3", "Registrar merma (caducado, derramado, perdido)");
    opcionMenu("4", "Consultar existencias");
    opcionMenu("5", "Alertas de stock mínimo");
    opcionMenu("6", "Administrar insumos");
    opcionMenu("7", "Reportes");
    opcionMenu("0", "Guardar y salir");
    cout << "\n";
}

int main() {
    iniciarConsola();

    // ---- 1) Cargar los datos guardados ----
    Inventario inventario;
    int lineasIgnoradas = 0;
    const bool seCargo = cargarDatos(inventario, lineasIgnoradas);

    // Avisos de arranque (solo si hay algo que decir)
    if (!seCargo || lineasIgnoradas > 0) {
        limpiarPantalla();
        encabezado("CAFETERÍA · CONTROL DE INVENTARIO", "Aviso de inicio");
        if (!seCargo) {
            mensajeAviso("No se encontró " + RUTA_INVENTARIO + ". Se inicia con el inventario vacío.");
            mensajeInfo("Si ya tenías datos, cierra el programa y ejecútalo desde la carpeta Cafeteria.");
        }
        if (lineasIgnoradas > 0) {
            mensajeAviso(to_string(lineasIgnoradas) + " línea(s) dañada(s) se ignoraron al cargar.");
            mensajeInfo("Se dejó una copia del archivo original con terminación .bak en data/.");
        }
        pausar();
    }

    // ---- 2) Ciclo del menú principal ----
    bool salir = false;
    while (!salir) {
        mostrarMenuPrincipal(inventario);

        switch (leerOpcion("Elige una opción", 0, 7)) {
            case 1: pantallaEntrada(inventario); break;
            case 2: pantallaSalida(inventario); break;
            case 3: pantallaMerma(inventario); break;
            case 4: mostrarExistencias(inventario); pausar(); break;
            case 5: mostrarAlertas(inventario); pausar(); break;
            case 6: menuInsumos(inventario); break;
            case 7: menuReportes(inventario); break;
            default: salir = true; break;  // 0 = salir
        }
    }

    // ---- 3) Guardar y despedirse ----
    limpiarPantalla();
    encabezado("CAFETERÍA · CONTROL DE INVENTARIO", "Hasta pronto");
    if (guardarDatos(inventario)) {
        mensajeOk("Datos guardados en la carpeta data/.");
    } else {
        mensajeError("No se pudo guardar. Ejecuta el programa desde la carpeta Cafeteria.");
    }
    cout << "\n";
    return 0;
}
