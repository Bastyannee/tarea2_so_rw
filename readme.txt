Tarea 2 - Sistemas Operativos (2026)
Problema de Lectores y Escritores en C++17 (Linux)
==================================================

Integrantes
-----------
- Integrante 1 (Core, Verificador y QA): Bastián Pérez Aguayo
- Integrante 2 (Parte I - Monitor): Nicolás Silva Paredes
- Integrante 3 (Parte II - Atómicos): Cristobal Araya Lillo

Estructura
----------
include/control_rw.hpp          Interfaz ControlRW, enums Politica/Tipo/Accion,
                                AnotacionTraza, EstadisticasAtomicas, id_hebra.
include/verificador.hpp         ResultadoVerificacion y verificar_traza().
include/monitor_rw.hpp          MonitorRW (mutex + condition_variable).
include/control_atomico_rw.hpp  ControlAtomicoRW (std::atomic, prioridad escritores).
src/rw.cpp                      Programa principal: CLI, hebras, registro, métricas.
src/verificador.cpp             Verificador de trazas (R6).
src/monitor_rw.cpp              Parte I.
src/control_atomico_rw.cpp      Parte II.
tests/                          Pruebas unitarias (binarios independientes).
scripts/run_benchmarks.py       Benchmarks de la Parte II.

Compilación
-----------
  make          -> ./rw
  make tsan     -> ./rw_tsan  (ThreadSanitizer: -fsanitize=thread -g -O1)
  make asan     -> ./rw_asan  (AddressSanitizer + UBSan: -fsanitize=address,undefined -g -O1)
  make test     -> compila y ejecuta cada tests/test_*.cpp
  make clean    -> elimina binarios

Comando equivalente a `make`:
  g++ -std=c++17 -O2 -Wall -Wextra -Iinclude -pthread src/rw.cpp \
      src/monitor_rw.cpp src/control_atomico_rw.cpp src/verificador.cpp -o rw

Uso
---
  ./rw <modo> <politica> <L> <E> <K> <dur_lec_us> <dur_esc_us> [notraza]

  modo        cond | atomic   (atomic solo admite politica = escritores)
  politica    lectores | escritores | fifo
  L, E        número de hebras lectoras/escritoras (L >= 1, E >= 1, L + E <= 1000)
  K           operaciones por hebra (K >= 1)
  dur_lec_us  duración simulada de una lectura en microsegundos (>= 0)
  dur_esc_us  duración simulada de una escritura en microsegundos (>= 0)
  notraza     opcional: deshabilita la traza (y la verificación de política)

Ejemplos:
  ./rw cond lectores 8 2 100 50 100
  ./rw cond fifo 4 4 50 0 0
  ./rw atomic escritores 8 2 1000 0 0 notraza

Salida
------
Resumen con modo, política, L/E/K, version, doble_version, inconsistencias,
max_lectoras_simultaneas, tiempos (pared, CPU, espera promedio/máxima por
tipo), correcto=SI/NO; en modo cond con traza, politica_ok=SI/NO y evidencia;
en modo atomic, fallos por causa.

Notas
-----
- Los binarios de tests/ no enlazan src/rw.cpp, por lo que cada test debe
  definir: thread_local int id_hebra = -1;
