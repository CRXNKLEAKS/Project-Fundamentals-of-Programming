# Programa Cafetería · Control de inventario (C++ puro)

Programa de consola para llevar entradas, salidas y mermas de insumos de una cafetería, con alertas de stock mínimo, reportes y guardado en archivos de texto.
Solo usa la biblioteca estándar de C++.

**Materia:** Fundamentos de Programación · UPP · Grupo 01_02

## Cómo compilar y ejecutar en Visual Studio Code

1. Abre la carpeta del repositorio con **Archivo → Abrir carpeta** (nunca un archivo suelto).
2. Abre la terminal (`Ctrl + ñ`) y entra a la carpeta del programa:
   ```
   cd Cafeteria
   ```
3. Compila todos los módulos (o presiona `Ctrl + Shift + B`):
   ```
   g++ -std=c++17 -Wall -Wextra src/*.cpp -o cafeteria
   ```
4. Ejecuta **desde la carpeta `Cafeteria`** (ahí está `data/`):
   - Windows: `.\cafeteria.exe`
   - Linux / Mac: `./cafeteria`

No uses el botón ▶ "Run C/C++ File": compila un solo archivo y falla con `undefined reference`.

## Estructura

```
Cafeteria/
├── src/
│   ├── insumo.h / .cpp       BACK-END  datos, estado de stock, utilidades
│   ├── inventario.h / .cpp   BACK-END  reglas y validaciones
│   ├── archivo.h / .cpp      BACK-END  guardar, cargar y exportar CSV (fstream)
│   ├── interfaz.h / .cpp     FRONT-END colores, marcos, tablas, lectura segura
│   ├── reportes.h / .cpp     FRONT-END existencias, alertas y reportes
│   ├── pantallas.h / .cpp    FRONT-END menús y formularios
│   └── main.cpp              FRONT-END menú principal
├── data/                     inventario.txt y movimientos.txt (datos de ejemplo)
└── docs/                     entrevista, FODA, diagramas, manual
```

## Menú

| Opción | Qué hace |
| --- | --- |
| 1 | Registrar entrada (compra o recepción) |
| 2 | Registrar salida (uso o venta) |
| 3 | Registrar merma (caducado, derramado, perdido) |
| 4 | Consultar existencias con estado y barra de nivel |
| 5 | Alertas de stock mínimo |
| 6 | Administrar insumos (registrar, buscar, mínimo, proveedor, eliminar) |
| 7 | Reportes: consumo, compras, mermas, lista de compras, historial, CSV |
| 0 | Guardar y salir |

En cualquier pregunta se puede escribir **x** para cancelar.
Los datos se guardan después de cada cambio.

## Diagrama de flujo

El diagrama del recorrido principal y de las opciones de los submenús está en [Cafeteria/docs/diagrama_flujo.md](./Cafeteria/docs/diagrama_flujo.md).
Para verlo en VS Code, abre ese archivo y usa **Ctrl + Shift + V** para la vista previa de Markdown. Si Mermaid aparece como texto, instala la extensión **Markdown Preview Mermaid Support**.

## Estados del stock

| Estado | Condición |
| --- | --- |
| Suficiente | Existencia por encima del margen |
| Por agotarse | Hasta 20 % arriba del mínimo (`MARGEN_POR_AGOTARSE` en `insumo.h`) |
| Agotado | Existencia en el mínimo o por debajo |

## Formato de los datos

Un registro por línea, campos separados por `|`:

- `inventario.txt`: `id|nombre|unidad|existencia|minimo|proveedor`
- `movimientos.txt`: `fecha|id|tipo|cantidad|nota|proveedor`

## Si algo se ve raro

| Síntoma | Solución |
| --- | --- |
| Símbolos como `←[32m` | Cambia `USAR_COLORES` a `false` en `interfaz.h` |
| Marcos con `?` o cuadros | Cambia `USAR_MARCOS_UNICODE` a `false` en `interfaz.h` |
| Acentos raros | Ejecuta `chcp 65001` antes del programa, o usa nombres sin acentos |
| Inicia vacío o no guarda | Ejecuta desde la carpeta `Cafeteria` |
| `Permission denied` al compilar | Cierra el programa abierto y compila de nuevo |
