Actúa como Desarrollador Senior de Sistemas C++17 en Linux. Lee `docs/SPEC_CORE_VERIFICADOR.md` y los headers en `include/`.
Implementa directamente en disco:
1. `src/verificador.cpp`: máquina de estados exacta de R6 para `Lectores`, `Escritores` y `Fifo`, incluyendo validación de adyacencia `Pide -> Entra` en `Lectores` cuando `escritoras_activas == 0`, verificación `turno == k` en `Fifo` y cálculo de `evidencia`.
2. `src/rw.cpp`:
   - Parseo CLI R1 y chequeo aritmético sin UB de overflow en `long` (`2*E*K` y `(L+E)*K`).
   - Creación segura de `std::thread` con rollback (`join` de creadas si ocurre `std::system_error`).
   - Ejecución de lectoras y escritoras sobre `Registro`, diagnósticos atómicos R2 (`solapamientos`, `max_lectoras_simultaneas`, `inconsistencias`), invocación a `acumular_estadisticas_hebra()` en modo `atomic` y medición E2 (`steady_clock`, `CLOCK_PROCESS_CPUTIME_ID`, latencias promedio/máx por rol).
   - Impresión del resumen final con el formato exacto exigido.
Compila con `make` usando Bash y corrige cualquier warning de `-Wall -Wextra`.
