# Triage en urgencias: colas de prioridad (P1)

Pregunta de investigación: ¿qué estructura minimiza el tiempo de atención en una cola de urgencias y a partir de qué tamaño n se nota la diferencia entre montículo, arreglo, lista ordenada y FIFO?

## Compilar y ejecutar
    make                 # compila ./triage (gcc -std=c11 -Wall -Wextra)
    make test            # pruebas con assert
    make experiment      # regenera results/raw.csv y results/summary.csv (semilla 42)
    ./triage file data/ejemplo.txt [heap|array|list|fifo]

Formato de eventos: `L id nivel hora` (llegada) y `A hora` (atender). `#` es comentario.

## Estructuras implementadas (src/)
| Módulo | Estructura | insertar | extraer |
|---|---|---|---|
| pq_heap.c | montículo binario | O(log n) | O(log n) |
| pq_array.c | arreglo no ordenado | O(1) | O(n) |
| pq_list.c | lista enlazada ordenada | O(n) | O(1) |
| pq_fifo.c | cola circular (línea base) | O(1) | O(1) |
| hash.c | tabla hash id→paciente (encadenamiento) | O(1) esp. | O(1) esp. |

Orden de atención: nivel (1 = más grave), luego hora de llegada, luego id (desempate estable).

## Diseño experimental
5 tamaños (10^3 a 10^5), 5 repeticiones, 2 distribuciones (uniforme y sesgada), 4 estructuras, mismos eventos para todas.
Llegada con probabilidad 0.55 por evento (cola creciente). Métricas: tiempo (clock, solo procesamiento), comparaciones,
memoria estimada (nodos × sizeof + tabla hash), espera media y máxima por nivel (en ticks). Para n pequeños se repite la corrida
interna y se promedia porque clock() es grueso.

## Limitaciones
Un solo médico, tiempo discreto (1 evento = 1 tick), sin tiempos de servicio variables.
## Pruebas

Se ejecutan con un solo comando: `make test`.

El archivo `tests/test_all.c` verifica con `assert`:
- Que el montículo, el arreglo y la lista ordenada atienden a 500 pacientes (con llegadas empatadas) en el mismo orden que una ordenación de referencia.
- Que el montículo cumple su propiedad después de cada inserción y cada extracción.
- Que extraer de una estructura vacía devuelve error.
- Que la cola FIFO respeta el orden de llegada.
- El desempate: a igual nivel y hora de llegada, se atiende primero el id menor.
- Que la tabla hash maneja colisiones (pocas cubetas, 1000 pacientes), rechaza ids duplicados y devuelve NULL si el id no existe.
- Que el simulador atiende a todos los pacientes que llegan, con las cuatro estructuras.
- Que la prioridad no empeora la espera del nivel 1 frente a FIFO.

También se probó con AddressSanitizer y UBSan (`-fsanitize=address,undefined`) sin errores.

## Resultados

Tiempo medio ± desviación estándar (5 repeticiones), distribución uniforme:

[AQUÍ PEGAS LA TABLA]

![Tiempo frente a n](paper/fig_tiempo.png)
![Cociente t(n)/f(n)](paper/fig_cociente.png)
![Espera por nivel](paper/fig_espera.png)

Los datos completos están en `results/raw.csv` (cada repetición) y `results/summary.csv` (medias).
| n | Montículo (ms) | Arreglo (ms) | Lista ord. (ms) | FIFO (ms) |
|---|---|---|---|---|
| 1000 | 0.03 ± 0.02 | 0.13 ± 0.04 | 0.03 ± 0.00 | 0.01 ± 0.00 |
| 3000 | 0.08 ± 0.00 | 0.91 ± 0.10 | 0.13 ± 0.01 | 0.02 ± 0.00 |
| 10000 | 0.34 ± 0.02 | 6.33 ± 0.41 | 0.83 ± 0.07 | 0.08 ± 0.00 |
| 30000 | 1.19 ± 0.01 | 48.25 ± 2.17 | 6.78 ± 0.25 | 0.26 ± 0.00 |
| 100000 | 4.86 ± 0.04 | 458.84 ± 29.32 | 87.86 ± 6.32 | 1.00 ± 0.04 |

## Análisis de eficiencia

| Estructura | Complejidad esperada | Qué se observó |
|---|---|---|
| Montículo binario | O(n log n) en total | Es la más rápida de las tres con prioridad: 4.86 ms con n = 100 000 |
| Arreglo no ordenado | Θ(n²) (extraer es O(L)) | 458.84 ms con n = 100 000; el cociente t/n² se mantiene casi constante |
| Lista enlazada ordenada | O(n²) (insertar es O(L)) | 87.86 ms con n = 100 000 |
| FIFO | Θ(n) | La más rápida, pero no considera la gravedad |

Con n = 100 000 el montículo es unas 458.84 / 4.86 ≈ 94 veces más rápido que el arreglo y unas 87.86 / 4.86 ≈ 18 veces más que la lista ordenada. Las comparaciones medidas coinciden con las que predice el análisis: para el arreglo, unas 0.0276·n² frente a 0.0275·n² esperado.

La prioridad reduce mucho la espera de los pacientes graves (nivel 1) frente a FIFO, pero no baja la espera media global: la traslada a los niveles menos graves.

## Limitaciones

- Un solo médico y tiempo discreto (1 evento = 1 tick), sin tiempos de servicio variables.
- Datos sintéticos y escenario de sobrecarga: la cola crece de forma sostenida.
- El tiempo se mide con `clock()` en una sola máquina.
