# Especificación Depurada: Core Harness (R1, R2, E1, E2) y Verificador (R6)

## R1. Creación y Manejo Seguro de Hebras
- Crear $L + E$ hebras con `std::thread` y esperarlas con `join()`.
- Si falla `std::thread` (`std::system_error`), informar el error en `stderr`, hacer `join()` de las hebras ya creadas y salir con código != 0.

## R2. Registro Compartido e Invariantes
- `struct Registro { long version = 0; long doble_version = 0; };`
- Escritora (dentro de sección crítica, fuera de `ControlRW`): `version++`; luego `doble_version = 2 * version;`.
- Lectora (dentro de sección crítica, fuera de `ControlRW`): leer ambos campos y verificar `doble_version == 2 * version` (si falla, incrementar `inconsistencias` atómico).
- Pausa simulada: `std::this_thread::sleep_for(std::chrono::microseconds(dur))` solo si `dur > 0`, dentro del intervalo admitido y fuera de `ControlRW`.
- Diagnósticos `std::atomic` (separados de `ControlRW`):
  - Verificar que jamás coincida una escritora con otra hebra en el intervalo admitido (`solapamientos == 0`).
  - Registrar `max_lectoras_simultaneas`.
  - Al finalizar: `version == E * K`, `doble_version == 2 * E * K`, `inconsistencias == 0`, `solapamientos == 0` -> `correcto=SI` (o `NO`).

## R6. Traza y Verificador (`verificar_traza`)
- `enum class Tipo { Lectora, Escritora };`
- `enum class Accion { Pide, Entra, Sale };`
- `struct AnotacionTraza { int hebra; Tipo tipo; Accion accion; long turno; };`
- `verificar_traza(traza, politica)` reconstruye activas (`Entra` sin `Sale`) y pendientes (`Pide` sin `Entra`), validando en cada `Entra`:
  - **Todas:** Escritora entra con `lectoras_activas == 0 && escritoras_activas == 0`. Lectora entra con `escritoras_activas == 0`.
  - **Lectores:** Escritora entra con `lectoras_pendientes == 0`. Si una lectora registra `Pide` cuando `escritoras_activas == 0`, la anotación inmediatamente siguiente debe ser su `Entra`.
  - **Escritores:** Lectora entra con `escritoras_pendientes == 0`.
  - **FIFO:** El $k$-ésimo `Entra` de la traza (desde 0) tiene `turno == k`.
- Si hay violación: registrar índice de anotación y regla incumplida (`politica_ok = false`).
- Indicador `evidencia`:
  - **Lectores:** lectoras que hacen `Entra` mientras `escritoras_pendientes > 0`.
  - **Escritores:** lectoras que hacen `Pide` mientras `escritoras_pendientes > 0`.
  - **FIFO:** lectoras que hacen `Entra` mientras `lectoras_activas > 0` (antes de sumar la actual).

## E2. Métricas de Tiempo y Salida
- Medir desde antes de lanzar/iniciar el trabajo de hebras hasta completar todos los `join()` (separando opcionalmente el tiempo de creación de hebras):
  - Tiempo de pared: `std::chrono::steady_clock`.
  - Tiempo de CPU del proceso: `clock_gettime(CLOCK_PROCESS_CPUTIME_ID, ...)`.
  - Tiempo de espera por solicitud (desde antes de `entrar_*()` hasta que retorna): promedio y máximo separados para lectoras y escritoras.
- Imprimir resumen legible con: `modo`, `politica`, operaciones (`L`, `E`, `K`), `version`, `doble_version`, `inconsistencias`, `max_lectoras_simultaneas`, tiempos, `correcto=SI/NO`, `politica_ok=SI/NO` + `evidencia` (en `cond` con traza), y fallos por causa (en `atomic`).
