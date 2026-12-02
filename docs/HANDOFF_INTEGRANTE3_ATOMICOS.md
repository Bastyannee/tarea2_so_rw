# Handoff Integrante 3 — Parte II: `ControlAtomicoRW` + benchmarks

Fuente de verdad: enunciado *Tarea 2: Lectores y escritores* (SO 2026), secciones 3, 4, 5 y 6.
Este documento resume lo que te toca y el contrato con el resto del código.

## 1. Tus archivos (y solo estos)

| Archivo | Estado actual |
|---|---|
| `include/control_atomico_rw.hpp` | Stub compilable con las firmas públicas definitivas |
| `src/control_atomico_rw.cpp` | Stub compilable, sin sincronización |
| `scripts/run_benchmarks.py` | Vacío |

> **NO modifiques** `src/rw.cpp`, `include/verificador.hpp`, `src/verificador.cpp`,
> `include/monitor_rw.hpp` ni `src/monitor_rw.cpp`. Tampoco el `Makefile` (si necesitas un
> cambio, pídeselo al Integrante 1). `include/control_rw.hpp` es el contrato compartido: cualquier
> cambio se acuerda entre los tres.

## 2. Firmas que ya existen (no cambiarlas)

`include/control_atomico_rw.hpp`:

```cpp
class ControlAtomicoRW : public ControlRW {
public:
    ControlAtomicoRW();

    void entrar_lectura() override;
    void salir_lectura() override;
    void entrar_escritura() override;
    void salir_escritura() override;

    // Vuelca los contadores locales de la hebra actual en el acumulado global.
    // Cada hebra la llama una vez antes de terminar.
    void acumular_estadisticas_hebra();

    // Estadísticas acumuladas. Se llama tras el join() de todas las hebras.
    EstadisticasAtomicas obtener_estadisticas() const;

private:
    EstadisticasAtomicas estadisticas_;   // reemplazable: es privado y tuyo
    // TODO: estado atómico (std::atomic<std::uint64_t>).
};
```

`include/control_rw.hpp` (contrato, **nombres exactos de los campos**):

```cpp
struct EstadisticasAtomicas {
    long entradas_lectura = 0;                     // admisiones exitosas de lectoras
    long entradas_escritura = 0;                   // admisiones exitosas de escritoras
    long fallos_lectura_ocupado = 0;               // lectora: escritora activa
    long fallos_lectura_escritoras_esperando = 0;  // lectora: escritoras esperando (evidencia)
    long fallos_lectura_cas = 0;                   // lectora: CAS fallido
    long fallos_escritura_ocupado = 0;             // escritora: escritora o lectoras activas
    long fallos_escritura_cas = 0;                 // escritora: CAS fallido
};
inline long total_fallos(const EstadisticasAtomicas& s);   // suma de los 5 fallos_*
```

Cómo lo usa `rw.cpp` (ya implementado):
1. Crea `ControlAtomicoRW()` cuando `modo == atomic` (solo con `politica == escritores`).
2. Cada hebra ejecuta sus `K` operaciones y, **al final**, llama una vez a
   `acumular_estadisticas_hebra()`.
3. Tras todos los `join()`, llama a `obtener_estadisticas()` e imprime cada campo, `fallos_totales`
   y `estadisticas_ok` (= `entradas_lectura == L*K && entradas_escritura == E*K`).

## 3. Requisitos

### R8 — Clase de la versión atómica
- Implementa la **prioridad de escritores (R4)** con las mismas reglas de admisión que el monitor:
  desde que hay al menos una escritora esperando o activa, no entran lectoras nuevas; las activas
  terminan; al quedar libre se atiende primero a las escritoras.
- **No es un monitor**: sin mutex; sus métodos se ejecutan concurrentemente.
- Tu clase **solo sincroniza**: no toca el `Registro`, no hace pausas ni toca diagnósticos
  (eso está en `rw.cpp`).

### R9 — Implementación con atómicos
- Estado en **una sola palabra privada `std::atomic<std::uint64_t>`** con campos de bits para, al
  menos: lectoras activas, escritora activa (bit) y escritoras esperando.
- **Documentar el formato** y justificar que ningún campo desborda con `L + E <= 1000`
  (p. ej. 10 bits ya bastan: 2^10 = 1024 > 1000; dejar margen es buena idea).
- Incluir en la clase:
  ```cpp
  static_assert(std::atomic<std::uint64_t>::is_always_lock_free);
  ```
- Usar solo `load()`, `fetch_add()`, `fetch_sub()`, `compare_exchange_weak/strong(esperado, nuevo)`
  **con sus argumentos básicos** (sin `memory_order` explícito).
- **La admisión de cada lectora y escritora se decide con un CAS exitoso** sobre esa palabra.
  No vale comprobar y luego incrementar por separado.
- Una escritora queda **registrada como esperando antes de reintentar** (p. ej. `fetch_add` del campo
  "esperando"); desde ese momento ninguna lectora nueva entra. Al ser admitida, **el mismo CAS** la
  descuenta de esperando y la marca activa.
- Lectoras **concurrentes**: prohibido serializarlas con un candado global (`atomic_flag` o bandera CAS).
- Prohibido: `std::mutex`, `condition_variable`, `shared_mutex`, semáforos, spinlocks de biblioteca,
  `pthread_rwlock_t`, `std::atomic::wait()`, `notify_one()/notify_all()` (C++20), pausas para coordinar.
- Espera **activa**: reintentar, opcionalmente con `std::this_thread::yield()`.

### R10 — Corrección, instrumentación y progreso
- Mismas reglas de admisión que la política de escritores del monitor; deben cumplirse las
  invariantes de R2 (`correcto=SI`).
- Contadores **locales por hebra** de intentos fallidos, separados por causa. Mapeo exacto a los campos:

| Causa (R10) | Lectora | Escritora |
|---|---|---|
| Recurso ocupado | `fallos_lectura_ocupado` (hay escritora activa) | `fallos_escritura_ocupado` (escritora activa o lectoras activas) |
| Escritoras esperando | `fallos_lectura_escritoras_esperando` | — (no aplica) |
| CAS fallido (cambio de otra hebra o fallo espurio de `_weak`) | `fallos_lectura_cas` | `fallos_escritura_cas` |
| Éxito | `entradas_lectura` | `entradas_escritura` |

  - Cada intento cuenta **exactamente una vez**: en una entrada o en una única causa.
  - **Precedencia:** si se cumple más de una causa, cuenta como **recurso ocupado**
    (orden: ocupado > escritoras esperando > CAS).
  - `fallos_lectura_escritoras_esperando` es la **evidencia** de que actuó la prioridad de escritores.
- Acumulación, **compatible con "sumar después de los `join()`"**:
  - Cuenta en variables `thread_local` (o locales) sin sincronización.
  - `acumular_estadisticas_hebra()` suma esos locales al acumulado global y los pone a cero.
    Como varias hebras la llaman a la vez, el acumulado debe ser atómico (p. ej. reemplazar
    `estadisticas_` por campos `std::atomic<long>` y usar `fetch_add`). Esto es solo estadística,
    no decide admisión, pero evita carreras de datos que TSan reportaría.
  - `obtener_estadisticas()` copia el acumulado a un `EstadisticasAtomicas` y lo retorna; `rw.cpp`
    solo la llama después de los `join()`.
- No se exige lock-free; debes poder explicar por qué no lo es (ver §5).

### E1 — Corrección y prioridades (lo ejecuta tu script)
Al menos **5 ejecuciones** por caso, para `cond lectores`, `cond escritores`, `cond fifo` y
`atomic escritores`:

| L | E | K | dur_lec_us | dur_esc_us |
|---|---|---|---|---|
| 1 | 1 | 20 | 500 | 500 |
| 6 | 2 | 100 | 200 | 500 |
| 2 | 6 | 100 | 500 | 200 |
| 8 | 8 | 100 | 0 | 0 |
| 8 | 1 | 200 | 1000 | 100 |

Informar: en `cond`, invariantes R2 (`correcto`), `politica_ok` y `evidencia`; en `atomic`,
invariantes R2 y los fallos por causa. La 5.ª configuración busca inanición de escritoras en
`lectores`; la 3.ª, esperas de lectoras en `escritores`.

### E2 — Costo de sincronización
- Comparar `cond escritores` vs `atomic escritores` con las configuraciones de E1 y **`notraza`**.
  La 4.ª configuración se ejecuta con **K = 10000** (L=8, E=8, duraciones 0).
- Por ejecución: `tiempo_pared_s`, `tiempo_cpu_s`, espera promedio/máxima de lectoras y escritoras,
  `max_lectoras_simultaneas` y `fallos_totales` (atomic). Presentar **promedios de 5 ejecuciones**.

### `scripts/run_benchmarks.py`
- Ejecuta `./rw` (no recompila; asume `make` previo) para E1 y E2 según las tablas anteriores.
- La salida de `./rw` es una lista de pares `clave=valor` separados por espacios/saltos de línea.
  Las claves estables son: `version`, `doble_version`, `inconsistencias`, `solapamientos`,
  `max_lectoras_simultaneas`, `tiempo_pared_s`, `tiempo_creacion_hebras_s`, `tiempo_cpu_s`,
  `espera_lectura_prom_us`, `espera_lectura_max_us`, `espera_escritura_prom_us`,
  `espera_escritura_max_us`, `correcto`, `politica_ok`, `evidencia`, `entradas_lectura`,
  `entradas_escritura`, `estadisticas_ok`, `fallos_lectura_ocupado`,
  `fallos_lectura_escritoras_esperando`, `fallos_lectura_cas`, `fallos_escritura_ocupado`,
  `fallos_escritura_cas`, `fallos_totales`. (Ojo: `version=10 (esperado 10)` → tomar el primer token.)
- Código de salida de `./rw`: `0` OK, `1` error de CLI/creación de hebras, `2` fallo de invariantes
  o de política. Registrar cualquier ejecución con código ≠ 0.
- Guardar resultados crudos (CSV) y una tabla de promedios por (modo, política, configuración).
- Solo biblioteca estándar de Python 3 (sin dependencias externas) para que sea reproducible.

## 4. Cómo probar

```sh
make && make test
./rw atomic escritores 2 6 100 500 200       # correcto=SI, estadisticas_ok=SI,
                                             # fallos_lectura_escritoras_esperando > 0
./rw atomic lectores 2 2 10 0 0              # debe rechazarse con código 1 (ya lo hace rw.cpp)
make tsan && ./rw_tsan atomic escritores 8 8 1000 0 0 notraza   # sin alertas de TSan
```

## 5. Informe (secciones 3 y 5) y presentación

**Sección 3 — Diseño de `ControlAtomicoRW`:**
- Formato de la palabra (diagrama de bits, máscaras/desplazamientos) y justificación de no-desbordamiento.
- Condiciones de entrada y salida de lectoras y escritoras sobre la palabra.
- Papel del CAS como punto de decisión atómico (por qué no basta `load` + `fetch_add`).
- Mecanismo de espera activa (reintento, `yield`).
- **Un entrelazamiento concreto** que muestre por qué no es necesariamente lock-free
  (p. ej. escritora admitida que queda suspendida; las demás reintentan sin progresar).
  No basta con decir "usa CAS".

**Sección 5 — Discusión:** tiempo de pared, tiempo de CPU, equidad e inanición y conclusiones a partir
de E1/E2: efecto de la contención y de la espera activa (CPU de `atomic` vs `cond`), recordando que el
tiempo de CPU incluye todo el trabajo y que una ejecución rápida no prueba corrección.

**Presentación (10 min, participan todos):** te corresponde el formato y protocolo de la palabra
atómica con su algoritmo, y el resumen de la comparación `cond` vs `atomic`.
