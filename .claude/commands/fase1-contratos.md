Actúa como Arquitecto de Sistemas C++17. Lee `CLAUDE.md` y `docs/SPEC_CORE_VERIFICADOR.md`.
Implementa directamente en disco:
1. `include/control_rw.hpp`: interfaz `ControlRW`, enums `Politica`, `Tipo`, `Accion`, `AnotacionTraza`, `EstadisticasAtomicas` y `extern thread_local int id_hebra;`.
2. `include/verificador.hpp`: estructura `ResultadoVerificacion` (`politica_ok`, `evidencia`, `indice_error`, `detalle_error`) y firma de `verificar_traza`.
3. Stubs mínimos compilables en `include/monitor_rw.hpp`, `src/monitor_rw.cpp`, `include/control_atomico_rw.hpp` y `src/control_atomico_rw.cpp` (con comentarios `// TODO: Integrante 2` / `// TODO: Integrante 3`).
4. `Makefile` (targets: `all`, `tsan`, `asan`, `test`, `clean`) y `readme.txt`.
No imprimas los archivos en el chat; confirma solo que fueron escritos.
