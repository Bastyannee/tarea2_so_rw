Actúa como Ingeniero de QA y Concurrencia. Lee `docs/SPEC_CORE_VERIFICADOR.md` y audita `src/verificador.cpp` y `src/rw.cpp`.
1. Crea `tests/test_verificador.cpp` con pruebas unitarias exhaustivas (usando `<cassert>`) que cubran trazas válidas, violaciones de exclusión mutua, violación de orden FIFO, violación de prioridad en `Lectores` y `Escritores`, y conteo exacto de `evidencia`.
2. Ejecuta `make test` y corre `./tests/test_verificador`.
3. Ejecuta pruebas de borde en `./rw` (overflow de `long`, `atomic` con `fifo`, $L+E > 1000$, duraciones negativas).
4. Compila con `make tsan` y `make asan`, ejecuta `./rw` con los stubs y verifica 0 errores. Luego vuelve a dejar compilado con `make` (`-O2`).
Reporta únicamente el resultado de cada prueba y si corregiste algún bug.
