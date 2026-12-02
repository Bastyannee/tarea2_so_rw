# Plan de ejecución paralela — Tarea 2 SO (Lectores/Escritores, 2026)

Responsable del plan: Integrante 1 (arquitectura, core y QA).
Fuentes: `CLAUDE.md`, `include/control_rw.hpp`, `docs/HANDOFF_INTEGRANTE2_MONITOR.md`,
`docs/HANDOFF_INTEGRANTE3_ATOMICOS.md`, `docs/SPEC_CORE_VERIFICADOR.md`.

Objetivo: que los Integrantes 2 y 3 trabajen en paralelo y que la integración sobre `main` sea
un par de `git merge` **sin conflictos**. La garantía viene de una sola regla: **cada archivo tiene
un único dueño y nadie toca archivos ajenos**. Si dos ramas no comparten archivos, Git no puede
generar conflictos.

---

## 0. Paso previo (Integrante 1, antes de que nadie cree su rama)

El contrato todavía tiene cambios sin confirmar en `main` (`include/control_rw.hpp`,
`src/rw.cpp`, `readme.txt`, `.gitignore`, y los dos handoffs sin seguimiento). Si los Integrantes 2
y 3 ramifican antes de que se confirmen, trabajarán contra un contrato viejo
(p. ej. sin `EstadisticasAtomicas` con los 7 campos).

```sh
make clean && make && make test          # el stub debe compilar y los tests pasar
git add .gitignore include/control_rw.hpp readme.txt src/rw.cpp \
        docs/HANDOFF_INTEGRANTE2_MONITOR.md docs/HANDOFF_INTEGRANTE3_ATOMICOS.md \
        docs/PLAN_EJECUCION_PARALELA.md
git commit -m "Contrato final de ControlRW/EstadisticasAtomicas, handoffs y plan paralelo"
git tag contrato-v1                     # punto de partida común
git push origin main --tags
```

Desde `contrato-v1`, el contrato queda **congelado** (ver §1.3).

---

## 1. Reglas de aislamiento de archivos y ramas

### 1.1 Ramas

| Rama | Dueño | Parte de | Se integra en |
|---|---|---|---|
| `main` | Integrante 1 | — | — (rama de integración) |
| `feat/monitor` | Integrante 2 | `contrato-v1` | `main`, 1.º merge |
| `feat/atomico` | Integrante 3 | `contrato-v1` | `main`, 2.º merge |
| `docs/informe` (opcional) | Integrante 1 | `contrato-v1` | `main`, 3.º merge |

```sh
git fetch origin && git switch -c feat/monitor contrato-v1   # Integrante 2
git fetch origin && git switch -c feat/atomico contrato-v1   # Integrante 3
```

- Nadie hace `push` directo a `main` salvo el Integrante 1.
- Commits pequeños y frecuentes en la rama propia; `git push -u origin <rama>` al menos una vez al día.
- Prohibido `git add .` / `git add -A`: siempre `git add <archivo>` con rutas propias.
- Nada de `git push --force` sobre ramas ajenas. En la propia, solo `--force-with-lease` si se rebasó.

### 1.2 Propiedad de archivos (escritura)

| Integrante | Puede crear/editar | 
|---|---|
| **1 — Core/QA** | `include/control_rw.hpp`, `include/verificador.hpp`, `src/verificador.cpp`, `src/rw.cpp`, `Makefile`, `readme.txt`, `.gitignore`, `CLAUDE.md`, `tests/**`, `docs/SPEC_CORE_VERIFICADOR.md`, `docs/HANDOFF_*.md`, `docs/PLAN_EJECUCION_PARALELA.md`, `docs/seccion_1_y_4.tex`, `docs/informe.tex` (maestro) |
| **2 — Monitor** | `include/monitor_rw.hpp`, `src/monitor_rw.cpp`, `docs/seccion_2_monitor.tex`, `docs/anexo_trazas_e1.tex` |
| **3 — Atómicos** | `include/control_atomico_rw.hpp`, `src/control_atomico_rw.cpp`, `scripts/run_benchmarks.py`, `resultados/**` (CSV y tablas `.tex` generadas), `docs/seccion_3_atomico.tex`, `docs/seccion_5_discusion.tex` |

Los archivos de informe de cada integrante son **nuevos** y fragmentos para `\input{}` (mismo formato
que `docs/seccion_1_y_4.tex`: sin preámbulo, con `\label{}`), así nunca chocan con el maestro.

### 1.3 Archivos congelados (desde `contrato-v1` hasta el cierre)

`include/control_rw.hpp`, `src/rw.cpp`, `include/verificador.hpp`, `src/verificador.cpp`,
`Makefile`, `tests/**`, `.gitignore`, `CLAUDE.md`, `readme.txt`, `docs/SPEC_CORE_VERIFICADOR.md`,
`docs/HANDOFF_*.md`. Además, para cada integrante, **todo archivo del otro** es de solo lectura.

Las **firmas públicas** de `monitor_rw.hpp` y `control_atomico_rw.hpp` también están congeladas
(las usa `rw.cpp`); solo se cambia la parte `private:` y los `#include`.

**Protocolo de cambio de un archivo congelado** (debería ser excepcional):
1. El solicitante abre un *issue* en GitHub o avisa por el canal del grupo con el diff propuesto.
2. Integrante 1 lo aplica en `main` y empuja.
3. El solicitante incorpora el cambio en su rama con `git merge origin/main` (o `git rebase origin/main`
   si su rama no es compartida). Como el cambio está en un archivo que él no toca, no hay conflicto.

### 1.4 Guardia antes de cada `push` (los tres)

```sh
# Lista los archivos tocados por la rama respecto del punto de partida.
git diff --name-only contrato-v1...HEAD
```

- Integrante 2: la salida solo puede contener `include/monitor_rw.hpp`, `src/monitor_rw.cpp`, `docs/seccion_2_monitor.tex`, `docs/anexo_trazas_e1.tex`.
- Integrante 3: solo `include/control_atomico_rw.hpp`, `src/control_atomico_rw.cpp`, `scripts/run_benchmarks.py`, `resultados/*`, `docs/seccion_3_atomico.tex`, `docs/seccion_5_discusion.tex`.

Si aparece cualquier otro archivo: `git restore --source=contrato-v1 -- <archivo>` y volver a confirmar.

### 1.5 Dependencias entre ramas (y cómo romperlas)

- **Integrante 2** no depende de nadie: `./rw cond ...` funciona con el stub atómico.
- **Integrante 3** no depende del monitor para `atomic escritores`. `run_benchmarks.py` sí ejecuta
  `cond`; para probar el script antes de la integración, crear una rama **local y desechable**:
  `git switch -c tmp/prueba feat/atomico && git merge origin/feat/monitor` — nunca se empuja.
- **Sección 5** necesita los números finales de E1/E2, que solo existen tras integrar ambas partes:
  se redacta al final (§4, paso 6). Mientras tanto se puede escribir su estructura.

---

## 2. Prompt para el Integrante 2 — Parte I: `MonitorRW`

Copiar y pegar en Claude Code, dentro del repo, sobre la rama `feat/monitor`.

````text
Actúa como Desarrollador Senior de Sistemas C++17 en Linux. Soy el Integrante 2 de la Tarea 2 de SO
(lectores/escritores). Trabajo en la rama `feat/monitor`, creada desde el tag `contrato-v1`.

Lee primero, en este orden: `CLAUDE.md`, `docs/PLAN_EJECUCION_PARALELA.md` (§1),
`include/control_rw.hpp`, `docs/HANDOFF_INTEGRANTE2_MONITOR.md`, `include/monitor_rw.hpp`,
`src/monitor_rw.cpp`, y lee (sin modificar) `src/rw.cpp` y `src/verificador.cpp` para entender
cómo se usa mi clase y qué se verifica.

ARCHIVOS: solo puedo editar `include/monitor_rw.hpp`, `src/monitor_rw.cpp`, y crear
`docs/seccion_2_monitor.tex` y `docs/anexo_trazas_e1.tex`. Cualquier otro archivo es de solo lectura;
si crees que hace falta cambiar uno, detente y dímelo en vez de editarlo. No cambies las firmas
públicas de MonitorRW: `explicit MonitorRW(Politica p, bool habilitar_traza = true)`, los cuatro
métodos override y `std::vector<AnotacionTraza> obtener_traza() const`.

TAREA 1 — Implementar MonitorRW como monitor clásico:
- Exclusión mutua: un `mutable std::mutex m;` privado. CADA método público empieza con
  `std::unique_lock<std::mutex> lk(m);` y ninguno retorna con el mutex tomado.
  Renombra el atributo `traza_` a `traza` (el enunciado lo exige con ese nombre).
- Estado privado de admisión, p. ej.: `int lectoras_activas`, `bool escritora_activa`,
  `int lectoras_esperando`, `int escritoras_esperando`, y para FIFO `long siguiente_turno` (próximo
  turno a repartir) y `long proximo_a_admitir`. Solo lo tocan los métodos, siempre con `m` tomado.
- Esperas con `std::condition_variable`, SIEMPRE con `while (!pred) cv.wait(lk);` o
  `cv.wait(lk, pred)`. Decide si usas una cv por clase (`cv_lectoras`, `cv_escritoras`) o una sola con
  `notify_all()`; en cualquier caso, ningún `notify_one()` puede despertar a la hebra equivocada y dejar
  dormida a otra que sí podía entrar. Ante la duda, `notify_all()`.
- Política Lectores (R3): una lectora entra si no hay escritora activa (aunque haya escritoras
  esperando) — sin pasar por wait() en ese caso. Una escritora entra solo si no hay escritora activa,
  ni lectoras activas, ni lectoras esperando. Al salir una escritora, se despierta primero a las
  lectoras. Se acepta inanición de escritoras.
- Política Escritores (R4): una lectora entra solo si no hay escritora activa ni escritoras esperando.
  Una escritora entra si no hay escritora activa ni lectoras activas. Al liberarse el recurso se
  atiende primero a las escritoras pendientes. Se acepta inanición de lectoras.
- Política Fifo (R5): en `entrar_*`, al tomar el mutex se asigna `mi_turno = siguiente_turno++`
  (turnos consecutivos desde 0). Lectora espera `mi_turno == proximo_a_admitir && !escritora_activa`;
  escritora espera `mi_turno == proximo_a_admitir && !escritora_activa && lectoras_activas == 0`.
  Al ser admitida: `proximo_a_admitir++` y `notify_all()` (así la lectora siguiente entra en paralelo
  si también es lectora). Al salir, `notify_all()`. NO supongas que mutex::lock() ni notify_one() son
  FIFO. Resultado esperado: el k-ésimo `Entra` de la traza tiene `turno == k`, que es lo que comprueba
  el verificador; demuéstralo en un comentario breve.
- Traza (R6), solo si `habilitar_traza == true` (argumento `notraza` de la CLI ⇒ false, y entonces no
  se registra NADA ni se reserva memoria; E2 mide sin traza):
  * `entrar_*`: `Pide` inmediatamente después de tomar el mutex y antes de cualquier wait();
    `Entra` justo antes de retornar. `salir_*`: `Sale`.
  * Todas las anotaciones con el mutex tomado. `hebra = id_hebra` (el `extern thread_local int
    id_hebra` de control_rw.hpp; NO lo redefinas), `tipo` según el método, `turno` = turno FIFO o -1
    en Lectores/Escritores.
  * `obtener_traza()` toma `m` y retorna una copia.
- Prohibiciones de R7: nada de `std::shared_mutex`, `pthread_rwlock_t`, semáforos, spinlocks, espera
  activa, `sleep_for`/pausas para coordinar, ni `std::atomic` para decidir admisión. La clase solo
  sincroniza: no toca el Registro, ni los diagnósticos, ni hace pausas (eso está en rw.cpp).

TAREA 2 — Validar (pégame la salida resumida):
  make && make test
  Para cada política p en {lectores, escritores, fifo} y cada configuración de E1
  (L E K dur_lec dur_esc): (1 1 20 500 500), (6 2 100 200 500), (2 6 100 500 200), (8 8 100 0 0),
  (8 1 200 1000 100), ejecuta `./rw cond p ...` 5 veces y confirma código de salida 0,
  `correcto=SI`, `politica_ok=SI`, y anota `evidencia` (debe ser > 0 donde haya varias lectoras).
  Luego `make tsan` y `./rw_tsan cond <p> 6 2 100 200 500` para las tres políticas: cero alertas.
  Luego `make asan` y `./rw_asan cond fifo 8 8 100 0 0`: cero errores.
  (Si TSan falla con "unexpected memory mapping", reintenta con `setarch -R ./rw_tsan ...`.)
  Por último, `git diff --name-only contrato-v1...HEAD` debe listar solo mis archivos.

TAREA 3 — Redactar `docs/seccion_2_monitor.tex` (fragmento para \input{}, mismo estilo y paquetes que
`docs/seccion_1_y_4.tex`; sin preámbulo; `\section{Diseño del monitor \texttt{MonitorRW}}` con
`\label{sec:monitor}`). Extensión objetivo: 1,75 páginas. Contenido:
  1. Estado privado y significado de cada campo; por qué todo está protegido por `m`.
  2. Variables de condición y qué espera cada una.
  3. Tabla: predicado exacto de admisión de lectora y de escritora para cada política, y a quién se
     notifica en cada salida.
  4. FIFO en detalle (pseudocódigo corto): reparto de turnos, admisión simultánea de lectoras
     consecutivas, cómo una escritora bloquea a las posteriores, y argumento de que el k-ésimo
     `Entra` tiene turno k.
  5. Argumento de ausencia de esperas perdidas (predicados en while + qué notify se usa y por qué).
  6. Cómo se respeta R7 (lista de lo que no se usa).
Y `docs/anexo_trazas_e1.tex`: un fragmento breve (≤ 12 líneas) de traza real por política que
muestre la regla (Lectores: lectora entra con escritoras pendientes; Escritores: lectora que pide
mientras una escritora espera y entra después de ella; FIFO: dos lectoras consecutivas activas a la
vez y una escritora que espera a que terminen).

TAREA 4 — Preparar mi parte de la presentación (3 min): diseño del monitor y algoritmo FIFO. Dame un
guion de 3 diapositivas máximo.

Haz commits pequeños con `git add <ruta>` (nunca `git add .`). No hagas merge a main ni toques otras
ramas.
````

---

## 3. Prompt para el Integrante 3 — Parte II: `ControlAtomicoRW` + benchmarks

Copiar y pegar en Claude Code, dentro del repo, sobre la rama `feat/atomico`.

````text
Actúa como Desarrollador Senior de Sistemas C++17 en Linux, experto en concurrencia con atómicos.
Soy el Integrante 3 de la Tarea 2 de SO (lectores/escritores). Trabajo en la rama `feat/atomico`,
creada desde el tag `contrato-v1`.

Lee primero, en este orden: `CLAUDE.md`, `docs/PLAN_EJECUCION_PARALELA.md` (§1),
`include/control_rw.hpp` (en especial el comentario de `EstadisticasAtomicas`),
`docs/HANDOFF_INTEGRANTE3_ATOMICOS.md`, `include/control_atomico_rw.hpp`,
`src/control_atomico_rw.cpp`, y lee (sin modificar) `src/rw.cpp` para ver cuándo se llaman
`acumular_estadisticas_hebra()` y `obtener_estadisticas()` y qué claves imprime.

ARCHIVOS: solo puedo editar `include/control_atomico_rw.hpp`, `src/control_atomico_rw.cpp`,
`scripts/run_benchmarks.py`, todo lo que esté bajo `resultados/`, y crear
`docs/seccion_3_atomico.tex` y `docs/seccion_5_discusion.tex`. Cualquier otro archivo es de solo
lectura; si crees que hace falta cambiar uno, detente y dímelo. No cambies las firmas públicas:
`ControlAtomicoRW()`, los cuatro override, `void acumular_estadisticas_hebra()`,
`EstadisticasAtomicas obtener_estadisticas() const`.

TAREA 1 — Implementar ControlAtomicoRW (prioridad de escritores, R8–R10):
- Estado en UNA palabra privada `std::atomic<std::uint64_t> estado;` (incluye <atomic>, <cstdint>) y
  dentro de la clase: `static_assert(std::atomic<std::uint64_t>::is_always_lock_free);`
- Formato sugerido (documéntalo con constantes `constexpr` de desplazamiento/máscara y un diagrama en
  comentario): bits 0–15 lectoras activas; bit 16 escritora activa; bits 32–47 escritoras esperando;
  resto reservado en 0. Justificación de no-desbordamiento: con L + E ≤ 1000, lectoras activas ≤ L ≤ 999
  y escritoras esperando ≤ E ≤ 999, ambos < 2^16 = 65536 (bastarían 10 bits, 2^10 = 1024 > 1000; se deja
  margen). Una sola escritora activa cabe en 1 bit porque la exclusión lo garantiza. Ningún acarreo
  cruza de un campo al siguiente, y fetch_sub solo se aplica sobre campos previamente incrementados por
  la misma hebra, así que no hay underflow.
- Operaciones permitidas: SOLO `load()`, `fetch_add()`, `fetch_sub()`,
  `compare_exchange_weak/strong(esperado, nuevo)` con sus argumentos básicos (sin memory_order
  explícito: todo seq_cst).
- entrar_escritura(): primero `estado.fetch_add(UNA_ESPERANDO)` — desde ese momento queda registrada
  como esperando y ninguna lectora nueva entra. Luego ciclo: `s = estado.load()`; si escritora activa o
  lectoras activas > 0 ⇒ fallo `ocupado` y reintenta; si no, CAS(s, s - UNA_ESPERANDO + BIT_ESCRITORA):
  éxito ⇒ entrada (el MISMO CAS la descuenta de esperando y la marca activa); fallo ⇒ fallo `cas`.
- entrar_lectura(): ciclo: `s = estado.load()`; si escritora activa ⇒ `ocupado`; si no, si escritoras
  esperando > 0 ⇒ `escritoras_esperando`; si no, CAS(s, s + UNA_LECTORA): éxito ⇒ entrada; fallo ⇒ `cas`.
  La admisión SIEMPRE se decide con un CAS exitoso; prohibido "comprobar y luego fetch_add".
  Las lectoras deben poder estar activas simultáneamente: nada de candado global, atomic_flag ni bandera
  CAS que las serialice.
- salir_lectura(): `fetch_sub(UNA_LECTORA)`. salir_escritura(): `fetch_sub(BIT_ESCRITORA)`.
- Espera activa: tras cada intento fallido, `std::this_thread::yield()` (opcional pero recomendado).
- Instrumentación R10: contadores `thread_local` (o estáticos thread_local en el .cpp) por causa, sin
  sincronización. Cada iteración del ciclo cuenta EXACTAMENTE una vez: una entrada o una causa.
  Precedencia: ocupado > escritoras_esperando > cas. Mapeo exacto a los campos de
  `EstadisticasAtomicas` (no los renombres): entradas_lectura, entradas_escritura,
  fallos_lectura_ocupado, fallos_lectura_escritoras_esperando, fallos_lectura_cas,
  fallos_escritura_ocupado, fallos_escritura_cas.
  `acumular_estadisticas_hebra()` suma los locales a un acumulado global de `std::atomic<long>` con
  fetch_add y los pone a 0 (la llaman varias hebras a la vez). `obtener_estadisticas()` copia el
  acumulado a un `EstadisticasAtomicas` con load(). Reemplaza el miembro `estadisticas_` si hace falta
  (es privado).
  Ojo: los contadores thread_local pertenecen a la hebra, no a la instancia; documenta que el programa
  crea una sola instancia por ejecución.
- Prohibiciones de R9: std::mutex, condition_variable, shared_mutex, semáforos, spinlocks de biblioteca,
  pthread_rwlock_t, std::atomic::wait()/notify_one()/notify_all(), sleep_for o pausas para coordinar.
  La clase solo sincroniza (no toca Registro, diagnósticos ni hace pausas de trabajo).
- Escribe en un comentario del .cpp por qué NO es lock-free y por qué no se exige: el problema
  lectores/escritores es intrínsecamente bloqueante (la exclusión obliga a esperar a quien tiene el
  recurso). Entrelazamiento concreto: la escritora W hace su CAS exitoso (bit activa = 1) y el
  planificador la suspende antes de salir_escritura(); todas las demás hebras ven "ocupado" y reintentan
  indefinidamente sin que ninguna complete una operación ⇒ no hay progreso del sistema mientras W no
  corra ⇒ no es lock-free. `is_always_lock_free` solo garantiza que la PALABRA atómica no se implemente
  con un candado interno oculto (lo que violaría "sin mutex"), no que el algoritmo sea lock-free.
  Además puede haber inanición de lectoras (aceptada por R4).

TAREA 2 — Validar (pégame la salida resumida):
  make && make test
  ./rw atomic escritores 2 6 100 500 200   → código 0, correcto=SI, estadisticas_ok=SI,
                                             fallos_lectura_escritoras_esperando > 0
  ./rw atomic lectores 2 2 10 0 0          → código 1 (rw.cpp ya lo rechaza)
  make tsan && ./rw_tsan atomic escritores 8 8 1000 0 0 notraza   → cero alertas
  make asan && ./rw_asan atomic escritores 8 8 1000 0 0 notraza   → cero errores
  (Si TSan falla con "unexpected memory mapping", reintenta con `setarch -R ./rw_tsan ...`.)
  Las 5 configuraciones de E1 con `atomic escritores`, 5 veces cada una, todas con código 0.
  `git diff --name-only contrato-v1...HEAD` debe listar solo mis archivos.

TAREA 3 — `scripts/run_benchmarks.py` (Python 3, solo biblioteca estándar, ejecutable con
`python3 scripts/run_benchmarks.py [--reps 5] [--bin ./rw] [--out resultados] [--solo e1|e2]`):
- No compila: asume `make` previo; si `./rw` no existe, termina con mensaje claro.
- E1: casos `cond lectores`, `cond escritores`, `cond fifo`, `atomic escritores` × configuraciones
  (L E K dur_lec dur_esc): (1 1 20 500 500), (6 2 100 200 500), (2 6 100 500 200), (8 8 100 0 0),
  (8 1 200 1000 100) × 5 réplicas = 100 ejecuciones, CON traza.
- E2: `cond escritores` vs `atomic escritores`, mismas configuraciones pero la 4.ª con K = 10000, con el
  argumento `notraza`, × 5 réplicas = 50 ejecuciones.
- Usa `subprocess.run([...], capture_output=True, text=True, timeout=...)` con lista de argumentos (sin
  shell). Parsea la salida como pares `clave=valor` separados por espacios/saltos de línea, tomando el
  primer token del valor (`version=10 (esperado 10)` → `10`). Guarda también `codigo_salida` y stderr.
  Cualquier ejecución con código ≠ 0 se registra y se reporta al final (no aborta el lote).
- Salidas en `resultados/`: `e1_crudo.csv`, `e2_crudo.csv` (una fila por ejecución, todas las claves
  conocidas del handoff §3 como columnas), `e1_resumen.csv`/`e2_resumen.csv` con promedios por
  (modo, política, configuración), y `tabla_e1.tex`/`tabla_e2.tex` (booktabs) listas para \input{}.
  E1 resume: % de ejecuciones con correcto=SI y politica_ok=SI, evidencia promedio, y en atomic los
  fallos promedio por causa. E2 resume: tiempo_pared_s, tiempo_cpu_s, espera_lectura_prom_us,
  espera_lectura_max_us, espera_escritura_prom_us, espera_escritura_max_us,
  max_lectoras_simultaneas, fallos_totales (atomic).
- Hasta que `feat/monitor` esté integrada, los casos `cond` fallarán contra el stub: pruébalo en una
  rama local desechable (`git switch -c tmp/prueba && git merge origin/feat/monitor`) que nunca se
  empuja, o con `--solo` y solo casos atomic. Los CSV definitivos se generan en main tras la
  integración.

TAREA 4 — Informe (fragmentos para \input{}, mismo estilo que `docs/seccion_1_y_4.tex`, sin preámbulo):
- `docs/seccion_3_atomico.tex` (`\section{Diseño de \texttt{ControlAtomicoRW}}`,
  `\label{sec:atomico}`, ~1,75 páginas): diagrama de bits y máscaras; justificación de
  no-desbordamiento; condiciones de entrada/salida de lectoras y escritoras; el CAS como único punto
  de decisión (contraejemplo de por qué load + fetch_add no basta: dos hebras leen el mismo estado
  libre y ambas entran); registro previo de la escritora como esperando; espera activa con yield;
  entrelazamiento concreto que muestra que no es lock-free y por qué no se exige; mapeo de causas de
  fallo a contadores (R10) con su precedencia.
- `docs/seccion_5_discusion.tex` (`\section{Discusión de resultados}`, `\label{sec:discusion}`,
  ~1,5 páginas): deja ahora la estructura con marcadores; se completa con los números finales tras la
  integración. Temas: tiempo de pared, tiempo de CPU (la espera activa de atomic quema CPU frente a
  cond, que duerme), efecto de la contención (config 4 con K=10000), equidad e inanición (config 5 en
  lectores, config 3 en escritores), y recordar que el tiempo de CPU incluye todo el trabajo y que una
  ejecución rápida no prueba corrección (por eso E1 verifica invariantes y política).

TAREA 5 — Preparar mi parte de la presentación (3 min): formato y protocolo de la palabra atómica con
su algoritmo, y la comparación cond vs atomic (una tabla y un gráfico). Guion de 3 diapositivas máximo.

Haz commits pequeños con `git add <ruta>` (nunca `git add .`). No hagas merge a main ni toques otras
ramas.
````

---

## 4. Checklist de integración final y presentación

Lo ejecuta el Integrante 1 en `main`, con los otros dos disponibles. Cada paso tiene un criterio de
salida: si falla, se arregla **en la rama del dueño** y se vuelve a ese paso.

### Paso 1 — Precondiciones (cada dueño, en su rama)
- [ ] Integrante 2: `feat/monitor` empujada; TAREA 2 de su prompt en verde (E1 cond ×5, TSan, ASan).
- [ ] Integrante 3: `feat/atomico` empujada; TAREA 2 de su prompt en verde (atomic ×5, TSan, ASan).
- [ ] Guardia §1.4 sin archivos ajenos en ambas ramas.

### Paso 2 — Merge en orden
```sh
git switch main && git pull --ff-only origin main
git status                                          # árbol limpio, obligatorio

git merge --no-ff origin/feat/monitor -m "Integra Parte I: MonitorRW"
make clean && make && make test                     # debe pasar antes del 2.º merge

git merge --no-ff origin/feat/atomico -m "Integra Parte II: ControlAtomicoRW y benchmarks"
make clean && make && make test
```
Por qué este orden: el monitor no depende de nada y deja `cond` funcional, que es lo que el script
del Integrante 3 necesita para E1. Si las reglas de §1 se respetaron, **ningún merge puede tener
conflictos**; si Git reporta uno, alguien tocó un archivo ajeno: `git merge --abort` y se corrige en
esa rama.

### Paso 3 — Compilación con sanitizers
```sh
make tsan && make asan
for p in lectores escritores fifo; do ./rw_tsan cond $p 6 2 100 200 500 > /dev/null || echo "FALLO tsan $p"; done
./rw_tsan atomic escritores 8 8 1000 0 0 notraza > /dev/null || echo "FALLO tsan atomic"
for p in lectores escritores fifo; do ./rw_asan cond $p 8 8 100 0 0 > /dev/null || echo "FALLO asan $p"; done
./rw_asan atomic escritores 8 8 1000 0 0 notraza > /dev/null || echo "FALLO asan atomic"
```
- [ ] Cero reportes `WARNING: ThreadSanitizer` / `ERROR: AddressSanitizer` / `runtime error:` en stderr.
- [ ] (Fedora: si TSan aborta con "unexpected memory mapping", usar `setarch -R ./rw_tsan ...`.)

### Paso 4 — Experimentos E1 y E2
```sh
make clean && make                                  # binario -O2, nunca el de sanitizers
python3 scripts/run_benchmarks.py --reps 5 --out resultados
```
- [ ] E1: 100/100 ejecuciones con código 0; `politica_ok=SI` en todas las `cond`; `evidencia > 0`
      donde hay varias lectoras; `fallos_lectura_escritoras_esperando > 0` en atomic config 3.
- [ ] E2: 50/50 con código 0; `resultados/tabla_e2.tex` generada.
- [ ] Ejecutar en una máquina sin otras cargas pesadas y anotar CPU/núcleos/kernel/compilador
      (`lscpu`, `uname -r`, `g++ --version`) para el informe.
- [ ] Commit de `resultados/` (lo hace el Integrante 3 o el 1 en su nombre).

### Paso 5 — Revisión cruzada (15 min)
- [ ] Integrante 1 revisa `monitor_rw.cpp` contra R3–R7 y `control_atomico_rw.cpp` contra R8–R10.
- [ ] Integrante 2 revisa el `.cpp` atómico; Integrante 3 revisa el monitor (cada uno debe poder
      explicar la parte del otro en la defensa).

### Paso 6 — Informe PDF (máx. 8 páginas)
El Integrante 1 crea `docs/informe.tex` (maestro: preámbulo con los paquetes listados en la cabecera de
`seccion_1_y_4.tex`) e incluye los fragmentos en este orden. Como `seccion_1_y_4.tex` contiene dos
`\section`, conviene que el Integrante 1 lo parta en `seccion_1_arquitectura.tex` y
`seccion_4_verificador.tex` para respetar el orden del informe.

| # | Sección | Archivo | Autor | Páginas |
|---|---|---|---|---|
| 1 | Arquitectura y flujo de integración | `seccion_1_arquitectura.tex` | I1 | 1,0 |
| 2 | Diseño de `MonitorRW` | `seccion_2_monitor.tex` | I2 | 1,75 |
| 3 | Diseño de `ControlAtomicoRW` | `seccion_3_atomico.tex` | I3 | 1,75 |
| 4 | Verificador e invariantes | `seccion_4_verificador.tex` | I1 | 1,0 |
| 5 | Resultados (tablas E1/E2) y discusión | `seccion_5_discusion.tex` + `resultados/tabla_e*.tex` | I3 | 2,0 |
| A | Anexo: trazas de E1 | `anexo_trazas_e1.tex` | I2 | 0,5 |
|   | **Total** | | | **8,0** |

```sh
cd docs && latexmk -pdf informe.tex     # o pdflatex ×2
pdfinfo informe.pdf | grep Pages        # ≤ 8
```
- [ ] Integrante 3 completa la Sección 5 con los números reales de `resultados/`.
- [ ] Todas las `\ref` resuelven (sin `??`), sin `Overfull \hbox` visibles, ≤ 8 páginas.
- [ ] `readme.txt` actualizado (I1): cómo compilar, ejecutar y correr el script.

### Paso 7 — Cierre del repositorio
```sh
git push origin main
git tag entrega-final && git push origin entrega-final
```
- [ ] Clonar en un directorio limpio, `make && make test && python3 scripts/run_benchmarks.py --reps 1`
      funciona desde cero.

### Paso 8 — Presentación (10 minutos, participan los tres)

| Tiempo | Quién | Contenido | Diapositivas |
|---|---|---|---|
| 0:00–2:00 | Integrante 1 | Problema, arquitectura (`ControlRW`, reparto de archivos), CLI, invariantes R2 y cómo el verificador valida la traza (R6) | 2 |
| 2:00–5:00 | Integrante 2 | Monitor: estado, condiciones, predicados por política; algoritmo FIFO (turnos, lectoras consecutivas en paralelo, escritora que bloquea) con una traza de ejemplo | 3 |
| 5:00–8:00 | Integrante 3 | Palabra atómica (diagrama de bits), protocolo con CAS, registro previo de la escritora, por qué no es lock-free; resultados E2 cond vs atomic (tabla + gráfico de CPU/pared) | 3 |
| 8:00–9:30 | Integrante 1 | E1 (todas las ejecuciones correctas, evidencia por política), conclusiones y limitaciones | 1 |
| 9:30–10:00 | — | Margen / transición a preguntas | — |

- [ ] Un ensayo completo cronometrado; cada integrante debe poder responder preguntas sobre las tres partes.
- [ ] Llevar salidas de ejecución ya capturadas (no depender de una demo en vivo).
