# Handoff Integrante 2 — Parte I: `MonitorRW`

Fuente de verdad: enunciado *Tarea 2: Lectores y escritores* (SO 2026), secciones 2, 5 y 6.
Este documento resume lo que te toca y el contrato con el resto del código.

## 1. Tus archivos (y solo estos)

| Archivo | Estado actual |
|---|---|
| `include/monitor_rw.hpp` | Stub compilable con las firmas públicas definitivas |
| `src/monitor_rw.cpp` | Stub compilable, sin sincronización |

> **NO modifiques** `src/rw.cpp`, `include/verificador.hpp`, `src/verificador.cpp`,
> `include/control_atomico_rw.hpp`, `src/control_atomico_rw.cpp` ni `Makefile`.
> `include/control_rw.hpp` es el contrato compartido: cualquier cambio se acuerda entre los tres.
> Si necesitas algo de esos archivos, pídeselo al Integrante 1.

## 2. Firmas que ya existen (no cambiarlas)

`include/monitor_rw.hpp`:

```cpp
class MonitorRW : public ControlRW {
public:
    explicit MonitorRW(Politica p, bool habilitar_traza = true);

    void entrar_lectura() override;
    void salir_lectura() override;
    void entrar_escritura() override;
    void salir_escritura() override;

    // Copia de la traza registrada (vacía si la traza está deshabilitada).
    std::vector<AnotacionTraza> obtener_traza() const;

private:
    Politica politica_;
    bool habilitar_traza_;
    std::vector<AnotacionTraza> traza_;
    // TODO: mutex, condition_variables, contadores, turnos.
};
```

Tipos que usas, definidos en `include/control_rw.hpp` (no redefinirlos):

```cpp
extern thread_local int id_hebra;          // lectoras 0..L-1, escritoras L..L+E-1
enum class Politica { Lectores, Escritores, Fifo };
enum class Tipo { Lectora, Escritora };
enum class Accion { Pide, Entra, Sale };
struct AnotacionTraza { int hebra; Tipo tipo; Accion accion; long turno; };
```

Cómo lo usa `rw.cpp`: `MonitorRW(p.politica, p.traza)`; cada hebra fija `id_hebra` antes de
llamar a tu clase; después de todos los `join()` se llama `obtener_traza()` y se pasa a
`verificar_traza(traza, politica)`. Con `notraza`, `habilitar_traza == false` y no se debe
registrar nada (las mediciones de E2 no deben pagar el costo de la traza).

### Ajustes privados que debes hacer (son tuyos)

- El enunciado pide **un atributo privado llamado `traza`** y muestra el mutex como `m`:
  renombra `traza_` → `traza` y declara el mutex como `m`.
- `obtener_traza()` es `const` y debe tomar el mutex: declara `mutable std::mutex m;`.
- El constructor con un solo argumento (`MonitorRW(Politica p)`) del enunciado sigue siendo válido
  gracias al valor por defecto de `habilitar_traza`.

## 3. Reglas de monitor (obligatorias)

- Estado de admisión (contadores, turnos, banderas) **privado**; solo lo leen/modifican los métodos.
- **Cada método público** adquiere el mutex al comenzar (`std::unique_lock<std::mutex> lk(m);`) y lo
  libera al retornar. Ninguno retorna con el mutex tomado.
- Las esperas se hacen con `std::condition_variable::wait()`.

## 4. Requisitos

### R2 — lo que te afecta
- Tu clase **solo sincroniza**: no toca el `Registro`, no hace `sleep_for` y no toca los contadores de
  diagnóstico. Todo eso ya está en `rw.cpp`, entre `entrar_*()` y `salir_*()`.
- `rw.cpp` comprueba al final `version == E*K`, `doble_version == 2*E*K`, `inconsistencias == 0`
  y `solapamientos == 0`. Si tu exclusión falla, saldrá `correcto=NO` (código de salida 2).

### R3 — Política A: prioridad de lectores (`Politica::Lectores`)
- Si **no hay escritora activa**, una lectora nueva entra **sin esperar**, aunque haya escritoras esperando.
- Al terminar una escritora con lectoras y escritoras pendientes, **las lectoras tienen prioridad**.
- Una escritora entra solo si **no hay lectoras activas ni pendientes** (ni escritora activa).
- Se acepta inanición de escritoras.

### R4 — Política B: prioridad de escritores (`Politica::Escritores`)
- Desde que existe **al menos una escritora esperando o activa**, no entran lectoras nuevas.
- Las lectoras activas terminan normalmente; al liberarse el recurso se atiende **primero a las
  escritoras pendientes**.
- Se acepta inanición de lectoras.
- Nota: la Parte II (Integrante 3) implementa esta misma política con atómicos; ambas deben
  cumplir exactamente las mismas reglas de admisión.

### R5 — Política C: FIFO (`Politica::Fifo`)
- Cada solicitud recibe un **turno al registrarse** en el monitor (en el `Pide`), consecutivos desde 0.
- Se respeta el orden de turnos, **admitiendo simultáneamente lectoras consecutivas** mientras no haya
  una escritora con turno anterior pendiente.
- Una escritora espera a que terminen las lectoras admitidas antes de su turno y bloquea a las
  lectoras posteriores.
- **No** suponer que `mutex::lock()` ni `notify_one()` son FIFO: el orden lo implementa tu código
  (p. ej. contador `siguiente_turno` y `proximo_a_admitir`, con `notify_all()` o una
  condición por solicitud).
- El verificador exige: el k-ésimo `Entra` de toda la traza (desde 0) tiene `turno == k`.
  Es decir, el orden de **admisión** debe ser exactamente el orden de turnos.

### R6 — Traza de admisión (tu parte)
- `entrar_*()` agrega `Pide` **en cuanto adquiere el mutex**, antes de cualquier `wait()`, y
  `Entra` **justo antes de retornar**. `salir_*()` agrega `Sale`.
- Toda anotación se agrega **con el mutex tomado** (así el orden del vector es el orden real de
  cambios de estado).
- `hebra = id_hebra`; `tipo` según el método; `turno` = turno FIFO, o **`-1`** en las otras políticas.
- `obtener_traza()` retorna una **copia**, en exclusión mutua.
- Lo que comprueba el verificador (ya implementado en `src/verificador.cpp`, no lo toques):

| Política | Regla en cada `Entra` |
|---|---|
| Todas | Escritora: 0 lectoras y 0 escritoras activas. Lectora: 0 escritoras activas. |
| Lectores | Escritora: 0 lectoras pendientes. Además, si una lectora hace `Pide` sin escritora activa, la **anotación siguiente** debe ser su `Entra`. |
| Escritores | Lectora: 0 escritoras pendientes. |
| FIFO | k-ésimo `Entra` ↔ `turno == k`. |

  Además exige ciclo bien formado por hebra: `Pide → Entra → Sale`, sin repetir ni saltar pasos.
- Indicador `evidencia` (lo calcula el verificador): Lectores = lectoras que entran con escritoras
  pendientes; Escritores = lectoras que piden con escritoras pendientes; FIFO = lectoras que entran
  con otra lectora activa. Con configuraciones de varias lectoras debería ser > 0.

### R7 — Restricciones de la Parte I
- Cada condición de espera en un `while` alrededor de `wait(lock)` o con `wait(lock, predicado)`.
- Notificar a las hebras habilitadas al cambiar el estado. Un `notify_one()` a la hebra equivocada
  **no puede** dejar bloqueada a otra que sí podía entrar (ante la duda, `notify_all()` o una
  condición por clase de espera).
- Prohibido: `std::shared_mutex`, `pthread_rwlock_t`, semáforos, spinlocks, espera activa.
- Prohibido usar pausas para coordinar hebras.
- Misma carga y mismo registro para las tres políticas (lo garantiza `rw.cpp`).

## 5. Cómo probar

```sh
make && make test
./rw cond lectores   8 1 200 1000 100     # esperar politica_ok=SI, evidencia > 0
./rw cond escritores 2 6 100 500 200
./rw cond fifo       8 8 100 0 0
make tsan && ./rw_tsan cond fifo 6 2 100 200 500   # sin alertas de TSan
```

Criterio de aceptación: código de salida `0` (`correcto=SI` y `politica_ok=SI`) en las cinco
configuraciones de E1, repetidas al menos 5 veces, para las tres políticas, y sin alertas en `rw_tsan`.

## 6. Informe (sección 2) y presentación

**Sección 2 del informe — Diseño de `MonitorRW`:**
- Estado privado (contadores, banderas, turnos) y su significado.
- Variables de condición utilizadas y qué espera cada una.
- Condición de admisión exacta (predicado del `wait`) de lectoras y escritoras para cada política,
  y a quién se notifica en cada salida.
- FIFO en detalle: asignación de turnos, cómo se admiten lectoras consecutivas en paralelo y cómo
  una escritora bloquea a las posteriores.
- Breve justificación de que no hay esperas perdidas (ningún `notify_one()` equivocado).
- Aporte al anexo de E1: un fragmento breve de traza por política donde se vea la regla
  (p. ej. en escritores, lectora que pide mientras una escritora espera y entra después de ella).

**Presentación (10 min, participan todos):** te corresponde explicar el diseño del monitor, en
especial la política FIFO, con su pseudocódigo/algoritmo.
