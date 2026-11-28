# Diagrama de flujo del programa

```mermaid
flowchart TD
    A(["Inicio"]) --> B["Inicializar consola"]
    B --> C["Cargar inventario y movimientos"]
    C --> D{"¿Faltan datos o hay líneas dañadas?"}
    D -- "Sí" --> E["Mostrar aviso y pausar"]
    D -- "No" --> F["Mostrar resumen y menú principal"]
    E --> F

    F --> G{"Leer opción del 0 al 7"}
    G -- "1" --> H1["Registrar entrada"]
    G -- "2" --> H2["Registrar salida"]
    G -- "3" --> H3["Registrar merma"]
    G -- "4" --> H4["Consultar existencias y pausar"]
    G -- "5" --> H5["Mostrar alertas de stock y pausar"]
    G -- "6" --> A1{"Administrar insumos"}
    G -- "7" --> R1{"Reportes"}

    H1 --> F
    H2 --> F
    H3 --> F
    H4 --> F
    H5 --> F

    G -- "0" --> I["Guardar datos y mostrar despedida"]
    I --> J{"¿Se guardaron correctamente?"}
    J -- "Sí" --> K["Mostrar confirmación"]
    J -- "No" --> L["Mostrar error"]
    K --> M(["Fin"])
    L --> M

    A1 -- "1" --> A2["Registrar insumo<br/>Guardar cambios si se completa"]
    A1 -- "2" --> A3["Buscar insumo y consultar su ficha"]
    A1 -- "3" --> A4["Cambiar stock mínimo<br/>Guardar cambios si se completa"]
    A1 -- "4" --> A5["Cambiar proveedor habitual<br/>Guardar cambios si se completa"]
    A1 -- "5" --> A6["Eliminar insumo<br/>Guardar cambios si se completa"]
    A1 -- "0" --> F
    A2 --> A1
    A3 --> A1
    A4 --> A1
    A5 --> A1
    A6 --> A1

    R1 -- "1" --> R2["Reporte de consumo por periodo"]
    R1 -- "2" --> R3["Reporte de compras por periodo"]
    R1 -- "3" --> R4["Reporte de mermas por periodo"]
    R1 -- "4" --> R5["Mostrar lista de compras sugerida"]
    R1 -- "5" --> R6["Consultar historial<br/>Filtro opcional por insumo, periodo y límite"]
    R1 -- "6" --> R7["Exportar insumos y movimientos a CSV"]
    R1 -- "0" --> F
    R2 --> R1
    R3 --> R1
    R4 --> R1
    R5 --> R1
    R6 --> R1
    R7 --> R1
```

Las operaciones que modifican el inventario guardan los cambios al completarse; al salir, el programa vuelve a intentar guardar los datos. La opción CSV genera archivos de exportación, sin modificar el inventario.
