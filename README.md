# Sistema de Análisis Airbnb — Avance 1

Proyecto del curso **Estructura de Datos Avanzado** (USIL).

## Módulos implementados

| Módulo | Clase principal | Algoritmos |
|--------|-----------------|------------|
| **M1 — Ordenamiento y Ranking** | `SortingEngine` | QuickSort, HeapSort, MergeSort, BubbleSort, IntroSort + Búsqueda binaria (iterativa, recursiva, interpolación) |
| **M2 — Búsqueda Textual** | `TextSearchEngine`, `HashIndex` | KMP, Rabin-Karp, Fuerza Bruta + Hashing con encadenamiento, direccionamiento abierto, universal |
| **M3 — Muestreo Probabilístico** | `ProbabilisticSampler` | Muestreo simple, estratificado, Reservoir, Monte Carlo (clásico, importancia), Las Vegas |

## Estructura del proyecto

```
airbnb_avance1/
├── include/              ← Headers (.h) de cada clase
├── src/                  ← Implementaciones (.cpp) + main.cpp
├── data/
│   └── buenos_aires/     ← CSVs reales de Inside Airbnb
│       ├── listings.csv
│       ├── listings_detailed.csv  (extraer de listings.csv.gz)
│       ├── reviews.csv
│       └── neighbourhoods.csv
├── results/              ← Métricas exportadas (CSV/JSON)
├── Makefile
└── README.md
```

## Compilación

Requiere **g++ con soporte C++17**.

```bash
cd airbnb_avance1
make           # compila el proyecto
make run       # compila y ejecuta
make clean     # limpia archivos compilados
```

## Datos reales de Buenos Aires (verificados)

| Métrica | Valor cargado | Esperado (Excel) |
|---|---|---|
| Listings | 27,348 | 27,348 ✅ |
| Listings con rating | 24,045 | 24,045 ✅ |
| Reviews | 1,042,702 | 1,042,702 ✅ |
| Rating promedio | 4.20 | — |

**Nota:** El dataset de Buenos Aires de Inside Airbnb **no incluye precios** (restricción del proveedor para Argentina). Para pruebas sobre precio, usar los datos simulados o agregar la ciudad de Londres / París / Río.

## Uso

```
1. Cargar / generar dataset (elegir ciudad)
   → Pregunta: ¿Datos REALES o SIMULADOS?
2. Ejecutar Módulo M1 (Ordenamiento y Ranking)
3. Ejecutar Módulo M2 (Búsqueda Textual)
4. Ejecutar Módulo M3 (Muestreo Probabilístico)
5. Ver resumen de métricas recolectadas
6. Exportar métricas (CSV / JSON)
0. Salir
```

## Resultados ejemplo (Buenos Aires, datos reales)

**M1 — Ordenamiento por rating (27,348 listings):**
- HeapSort: 33 ms
- IntroSort: 46 ms
- QuickSort: 85 ms
- MergeSort: 263 ms
- BubbleSort: 15,304 ms (15 segundos → demuestra O(n²))

**M2 — Búsqueda "Palermo" en nombres:** 7,430 coincidencias en ~11 ms con Rabin-Karp.

**M3 — Estimar rating promedio (real = 4.20):**
- Muestra de 500: estimación 4.23 (error 0.60%)
- Muestra de 5,000: estimación 4.21 (error 0.16%)

## Cómo agregar más ciudades

Para Londres, París o Río:
1. Descargar de [Inside Airbnb](http://insideairbnb.com/get-the-data/) los archivos `listings.csv`, `reviews.csv` y `listings.csv.gz` (extraer este último a `listings_detailed.csv`).
2. Crear la carpeta `data/londres/` (o `data/paris/`, `data/rio_de_janeiro/`).
3. Colocar los archivos ahí.

El parser detecta automáticamente la ciudad por el nombre de la carpeta.

## Métricas recolectadas

- **Tiempo de ejecución** (ms) — `<chrono>`
- **Throughput** (operaciones/segundo)
- **Memoria estimada** (MB)
- **Precision, Recall, F1-Score** (M2 — búsqueda textual)
- **Tasa de colisiones** (M2 — hashing)
- **Sesgo y error relativo** (M3 — muestreo)
- **Intervalo de confianza al 95%** (M3)

Las métricas se exportan a `results/metricas.csv` y `results/metricas.json`.

