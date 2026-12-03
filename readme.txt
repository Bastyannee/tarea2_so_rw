Tarea 2 - Sistemas Operativos (2026)
Lectores y escritores: políticas de prioridad con monitores y operaciones atómicas
C++17 / Linux
=================================================================================

Integrantes y distribución del trabajo
--------------------------------------
- Integrante 1: Bastián Pérez Aguayo
    Core, verificador y QA.
    Archivos: include/control_rw.hpp, include/verificador.hpp,
              src/rw.cpp, src/verificador.cpp, Makefile, readme.txt, tests/
    Requisitos: R1, R2, R6 (verificador), E1/E2 (arnés de medición).

- Integrante 2: Nicolás Silva Paredes
    Parte I: monitor MonitorRW (std::mutex + std::condition_variable).
    Archivos: include/monitor_rw.hpp, src/monitor_rw.cpp
    Requisitos: R3, R4, R5, R6 (traza), R7.
    Especificación: docs/HANDOFF_INTEGRANTE2_MONITOR.md

- Integrante 3: Cristobal Araya Lillo
    Parte II: ControlAtomicoRW (std::atomic + CAS, prioridad de escritores).
    Archivos: include/control_atomico_rw.hpp, src/control_atomico_rw.cpp,
              scripts/run_benchmarks.py
    Requisitos: R8, R9, R10, E1/E2 (ejecución de experimentos).
    Especificación: docs/HANDOFF_INTEGRANTE3_ATOMICOS.md

Estructura del repositorio
--------------------------
include/control_rw.hpp          Contrato común: interfaz ControlRW, enums
                                Politica/Tipo/Accion, AnotacionTraza,
                                EstadisticasAtomicas, extern id_hebra.
include/verificador.hpp         ResultadoVerificacion y verificar_traza().
include/monitor_rw.hpp          MonitorRW (Parte I).
include/control_atomico_rw.hpp  ControlAtomicoRW (Parte II).
src/rw.cpp                      Programa principal: CLI, creación de hebras,
                                registro compartido, diagnósticos, métricas.
src/verificador.cpp             Verificador de trazas (R6).
src/monitor_rw.cpp              Implementación de la Parte I.
src/control_atomico_rw.cpp      Implementación de la Parte II.
tests/test_verificador.cpp      Pruebas unitarias del verificador (binario propio).
scripts/run_benchmarks.py       Automatización de E1/E2.
docs/                           Especificaciones internas y secciones del informe.
Makefile                        Reglas de compilación, sanitizers y tests.

Requisitos
----------
Linux, g++ con soporte C++17 (probado con GCC), make. Para los sanitizers,
g++ con libtsan/libasan/libubsan instaladas.

Compilación
-----------
  make          Genera ./rw (-std=c++17 -O2 -Wall -Wextra -pthread).
  make tsan     Genera ./rw_tsan (ThreadSanitizer: -fsanitize=thread -g -O1).
  make asan     Genera ./rw_asan (AddressSanitizer + UBSan:
                -fsanitize=address,undefined -g -O1).
  make test     Compila y ejecuta cada tests/test_*.cpp como binario
                independiente (no enlazan src/rw.cpp).
  make clean    Elimina ./rw, ./rw_tsan, ./rw_asan y los binarios de tests/.

Comando equivalente a `make`:
  g++ -std=c++17 -O2 -Wall -Wextra -Iinclude -pthread src/rw.cpp \
      src/monitor_rw.cpp src/control_atomico_rw.cpp src/verificador.cpp -o rw

Ejecución
---------
  ./rw <modo> <politica> <L> <E> <K> <dur_lec_us> <dur_esc_us> [notraza]

  modo        cond    monitor con mutex y variables de condición (Parte I)
              atomic  control con atómicos y CAS (Parte II)
  politica    lectores | escritores | fifo
              (modo atomic solo admite: escritores)
  L           número de hebras lectoras,  L >= 1
  E           número de hebras escritoras, E >= 1, con L + E <= 1000
  K           operaciones por hebra, K >= 1
  dur_lec_us  duración simulada de cada lectura, en microsegundos (>= 0)
  dur_esc_us  duración simulada de cada escritura, en microsegundos (>= 0)
  notraza     opcional: desactiva la traza de admisión y su verificación
              (usar solo para las mediciones de tiempo de E2)

  Se rechazan valores no enteros, fuera de rango, o para los que 2*E*K o
  (L+E)*K no quepan en un long.

Ejemplos:
  ./rw cond escritores 6 2 100 200 500
  ./rw atomic escritores 6 2 100 200 500
  ./rw cond escritores 6 2 100 200 500 notraza
  ./rw cond lectores 8 1 200 1000 100
  ./rw cond fifo 8 8 100 0 0
  ./rw atomic escritores 8 8 10000 0 0 notraza

Salida
------
Resumen en formato clave=valor (una o dos claves por línea):
  - modo, politica, L, E, K, duraciones, operaciones de lectura/escritura.
  - version y doble_version (con su valor esperado), inconsistencias,
    solapamientos, max_lectoras_simultaneas.
  - tiempo_pared_s, tiempo_creacion_hebras_s, tiempo_cpu_s.
  - espera promedio y máxima (us) separadas para lectoras y escritoras.
  - correcto=SI/NO   (version == E*K, doble_version == 2*E*K,
                      inconsistencias == 0 y solapamientos == 0).
  - Modo cond con traza:   anotaciones_traza, politica_ok=SI/NO, evidencia;
                           si hay violación, error_traza_indice y
                           error_traza_regla.
  - Modo cond con notraza: politica_ok=N/A.
  - Modo atomic:           entradas_lectura/escritura (con esperado),
                           estadisticas_ok=SI/NO (informativo),
                           fallos_lectura_ocupado,
                           fallos_lectura_escritoras_esperando,
                           fallos_lectura_cas,
                           fallos_escritura_ocupado,
                           fallos_escritura_cas,
                           fallos_totales.

Códigos de salida
-----------------
  0   Ejecución correcta: correcto=SI y, en modo cond con traza,
      politica_ok=SI.
  1   Error de argumentos/CLI (uso inválido, valores fuera de rango,
      combinación modo/política no implementada) o fallo al crear hebras
      (se informa en stderr y se hace join() de las ya creadas).
  2   Fallo de invariantes (correcto=NO) o violación de política
      (politica_ok=NO).

Reproducción de resultados
--------------------------
  make && make test
  python3 scripts/run_benchmarks.py      (ver el propio script para opciones)

Notas
-----
- Los binarios de tests/ no enlazan src/rw.cpp, por lo que cada test debe
  definir: thread_local int id_hebra = -1;
- Cero alertas de ThreadSanitizer no demuestran ausencia de carreras: solo
  se analizan las intercalaciones que ocurrieron en esa ejecución.
- Se declara el uso de Inteligencia Artificial en el proceso de desarrollo, como herramienta de apoyo. 