# Arquitectura y Reglas del Proyecto (Tarea 2 SO - 2026)

## Equipo (3 Integrantes) y Fronteras de Archivos
- **Integrante 1 (Core, Verificador y QA):** `include/control_rw.hpp`, `include/verificador.hpp`, `src/verificador.cpp`, `src/rw.cpp`, `Makefile`, `readme.txt`, `tests/`.
- **Integrante 2 (Parte I - Monitor):** `include/monitor_rw.hpp`, `src/monitor_rw.cpp`.
- **Integrante 3 (Parte II - Atómicos):** `include/control_atomico_rw.hpp`, `src/control_atomico_rw.cpp`, `scripts/run_benchmarks.py`.
- **Regla estricta:** El Integrante 1 solo deja stubs mínimos compilables en `monitor_rw.*` y `control_atomico_rw.*`.

## Compilación y Entorno (Linux / C++17)
- Binario principal en raíz: `g++ -std=c++17 -O2 -Wall -Wextra -Iinclude -pthread src/rw.cpp src/monitor_rw.cpp src/control_atomico_rw.cpp src/verificador.cpp -o rw`
- Sanitizers: `make tsan` (`-fsanitize=thread -g -O1`) y `make asan` (`-fsanitize=address,undefined -g -O1`).
- Binarios de prueba unitaria van en `tests/` con su propio `main()`, nunca mezclados con `./rw`.

## Contratos e Invariantes Inmutables
1. **CLI (R1):** `./rw <modo> <politica> <L> <E> <K> <dur_lec_us> <dur_esc_us> [notraza]`
   - `modo`: `cond` | `atomic` (`atomic` solo admite `politica == "escritores"`).
   - `politica`: `lectores` | `escritores` | `fifo`.
   - Rangos: $L \ge 1$, $E \ge 1$, $L + E \le 1000$, $K \ge 1$, duraciones $\ge 0$.
   - Verificar sin *signed overflow* que `2 * E * K` y `(L + E) * K` caben en `long`.
2. **Interfaz `ControlRW`:** Métodos virtuales puros `entrar_lectura()`, `salir_lectura()`, `entrar_escritura()`, `salir_escritura()`.
3. **Constructores:**
   - `MonitorRW(Politica p, bool habilitar_traza = true)`
   - `ControlAtomicoRW()` + `void acumular_estadisticas_hebra()` + `EstadisticasAtomicas obtener_estadisticas() const`
4. **Identificador de hebra (R6):** `extern thread_local int id_hebra;` declarado en `control_rw.hpp` y definido en `rw.cpp`.
