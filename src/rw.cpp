// rw.cpp — Programa principal (harness R1, R2, E1, E2).
// Responsable: Integrante 1.
//
// Uso: ./rw <modo> <politica> <L> <E> <K> <dur_lec_us> <dur_esc_us> [notraza]
#include <algorithm>
#include <atomic>
#include <cerrno>
#include <chrono>
#include <climits>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <memory>
#include <mutex>
#include <string>
#include <system_error>
#include <thread>
#include <vector>

#include "control_atomico_rw.hpp"
#include "control_rw.hpp"
#include "monitor_rw.hpp"
#include "verificador.hpp"

thread_local int id_hebra = -1;

namespace {

// ---------------------------------------------------------------------------
// R1: parámetros de línea de comandos
// ---------------------------------------------------------------------------
enum class Modo { Cond, Atomic };

struct Parametros {
    Modo modo = Modo::Cond;
    Politica politica = Politica::Lectores;
    int L = 0;
    int E = 0;
    long K = 0;
    long dur_lec_us = 0;
    long dur_esc_us = 0;
    bool traza = true;
};

void uso(const char* prog) {
    std::fprintf(stderr,
                 "Uso: %s <modo> <politica> <L> <E> <K> <dur_lec_us> <dur_esc_us> [notraza]\n"
                 "  modo       cond | atomic   (atomic solo admite politica = escritores)\n"
                 "  politica   lectores | escritores | fifo\n"
                 "  L, E       L >= 1, E >= 1, L + E <= 1000\n"
                 "  K          K >= 1\n"
                 "  dur_*_us   duraciones en microsegundos (>= 0)\n",
                 prog);
}

// Convierte `s` completo a long en base 10. Rechaza vacío, basura final y
// valores fuera de rango de `long`.
bool parsear_long(const char* s, long& out) {
    if (s == nullptr || *s == '\0') return false;
    errno = 0;
    char* fin = nullptr;
    const long v = std::strtol(s, &fin, 10);
    if (errno == ERANGE || fin == s || *fin != '\0') return false;
    out = v;
    return true;
}

bool parsear_argumentos(int argc, char** argv, Parametros& p) {
    if (argc != 8 && argc != 9) {
        std::fprintf(stderr, "rw: numero de argumentos invalido (%d)\n", argc - 1);
        return false;
    }

    const std::string modo = argv[1];
    if (modo == "cond") {
        p.modo = Modo::Cond;
    } else if (modo == "atomic") {
        p.modo = Modo::Atomic;
    } else {
        std::fprintf(stderr, "rw: modo invalido '%s'\n", argv[1]);
        return false;
    }

    if (!parsear_politica(argv[2], p.politica)) {
        std::fprintf(stderr, "rw: politica invalida '%s'\n", argv[2]);
        return false;
    }
    if (p.modo == Modo::Atomic && p.politica != Politica::Escritores) {
        std::fprintf(stderr, "rw: el modo atomic solo admite politica 'escritores'\n");
        return false;
    }

    long L = 0, E = 0, K = 0, dl = 0, de = 0;
    if (!parsear_long(argv[3], L) || !parsear_long(argv[4], E) ||
        !parsear_long(argv[5], K) || !parsear_long(argv[6], dl) ||
        !parsear_long(argv[7], de)) {
        std::fprintf(stderr, "rw: L, E, K y duraciones deben ser enteros decimales validos\n");
        return false;
    }
    if (L < 1 || E < 1) {
        std::fprintf(stderr, "rw: se requiere L >= 1 y E >= 1\n");
        return false;
    }
    // L, E >= 1 ya verificados: la resta no desborda y evita sumar L + E.
    if (L > 1000 || E > 1000 - L) {
        std::fprintf(stderr, "rw: se requiere L + E <= 1000\n");
        return false;
    }
    if (K < 1) {
        std::fprintf(stderr, "rw: se requiere K >= 1\n");
        return false;
    }
    if (dl < 0 || de < 0) {
        std::fprintf(stderr, "rw: las duraciones deben ser >= 0\n");
        return false;
    }

    // Chequeo aritmético sin signed overflow: 1 <= L+E <= 1000, por lo que
    // 2*E y L+E son exactos; basta comparar K contra LONG_MAX / factor.
    const long dos_e = 2 * E;
    const long total_hebras = L + E;
    if (K > LONG_MAX / dos_e) {
        std::fprintf(stderr, "rw: 2*E*K no cabe en long\n");
        return false;
    }
    if (K > LONG_MAX / total_hebras) {
        std::fprintf(stderr, "rw: (L+E)*K no cabe en long\n");
        return false;
    }

    if (argc == 9) {
        if (std::string(argv[8]) != "notraza") {
            std::fprintf(stderr, "rw: argumento opcional invalido '%s' (se espera 'notraza')\n",
                         argv[8]);
            return false;
        }
        p.traza = false;
    }

    p.L = static_cast<int>(L);
    p.E = static_cast<int>(E);
    p.K = K;
    p.dur_lec_us = dl;
    p.dur_esc_us = de;
    return true;
}

// ---------------------------------------------------------------------------
// R2: registro compartido y diagnósticos (independientes de ControlRW)
// ---------------------------------------------------------------------------
struct Registro {
    long version = 0;
    long doble_version = 0;
};

struct Diagnosticos {
    std::atomic<int> lectoras_dentro{0};
    std::atomic<int> escritoras_dentro{0};
    std::atomic<int> max_lectoras_simultaneas{0};
    std::atomic<long> solapamientos{0};
    std::atomic<long> inconsistencias{0};
};

// E2: tiempos de espera por hebra (cada hebra escribe solo su casilla; se
// leen tras join(), que establece la relación happens-before).
struct Latencias {
    double suma_ns = 0.0;
    long long max_ns = 0;
    long muestras = 0;
};

// Barrera de arranque: las hebras esperan a que todas hayan sido creadas
// (o a que se aborte por un fallo de creación).
class Compuerta {
public:
    // Devuelve true si se debe trabajar, false si se abortó.
    bool esperar() {
        std::unique_lock<std::mutex> lk(m_);
        cv_.wait(lk, [this] { return abierta_; });
        return !abortada_;
    }
    void abrir(bool abortar) {
        {
            std::lock_guard<std::mutex> lk(m_);
            abierta_ = true;
            abortada_ = abortar;
        }
        cv_.notify_all();
    }

private:
    std::mutex m_;
    std::condition_variable cv_;
    bool abierta_ = false;
    bool abortada_ = false;
};

struct Contexto {
    const Parametros* p = nullptr;
    ControlRW* control = nullptr;
    ControlAtomicoRW* control_atomico = nullptr;  // no nulo solo en modo atomic
    Registro registro;
    Diagnosticos diag;
    Compuerta compuerta;
    std::vector<Latencias> latencias;  // índice = id_hebra
};

void actualizar_max(std::atomic<int>& maximo, int valor) {
    int actual = maximo.load();
    while (valor > actual && !maximo.compare_exchange_weak(actual, valor)) {
    }
}

void pausa(long dur_us) {
    if (dur_us > 0) std::this_thread::sleep_for(std::chrono::microseconds(dur_us));
}

void registrar_espera(Latencias& lat, std::chrono::steady_clock::time_point t0,
                      std::chrono::steady_clock::time_point t1) {
    const long long ns =
        std::chrono::duration_cast<std::chrono::nanoseconds>(t1 - t0).count();
    lat.suma_ns += static_cast<double>(ns);
    if (ns > lat.max_ns) lat.max_ns = ns;
    ++lat.muestras;
}

void hebra_lectora(Contexto* ctx, int id) {
    id_hebra = id;
    if (!ctx->compuerta.esperar()) return;

    const Parametros& p = *ctx->p;
    Latencias& lat = ctx->latencias[static_cast<std::size_t>(id)];

    for (long k = 0; k < p.K; ++k) {
        const auto t0 = std::chrono::steady_clock::now();
        ctx->control->entrar_lectura();
        const auto t1 = std::chrono::steady_clock::now();
        registrar_espera(lat, t0, t1);

        // --- intervalo admitido (lectura) ---
        const int dentro = ctx->diag.lectoras_dentro.fetch_add(1) + 1;
        actualizar_max(ctx->diag.max_lectoras_simultaneas, dentro);
        if (ctx->diag.escritoras_dentro.load() != 0) {
            ctx->diag.solapamientos.fetch_add(1);
        }

        const long v = ctx->registro.version;
        const long dv = ctx->registro.doble_version;
        if (dv != 2 * v) ctx->diag.inconsistencias.fetch_add(1);

        pausa(p.dur_lec_us);

        ctx->diag.lectoras_dentro.fetch_sub(1);
        // --- fin intervalo admitido ---

        ctx->control->salir_lectura();
    }

    if (ctx->control_atomico != nullptr) ctx->control_atomico->acumular_estadisticas_hebra();
}

void hebra_escritora(Contexto* ctx, int id) {
    id_hebra = id;
    if (!ctx->compuerta.esperar()) return;

    const Parametros& p = *ctx->p;
    Latencias& lat = ctx->latencias[static_cast<std::size_t>(id)];

    for (long k = 0; k < p.K; ++k) {
        const auto t0 = std::chrono::steady_clock::now();
        ctx->control->entrar_escritura();
        const auto t1 = std::chrono::steady_clock::now();
        registrar_espera(lat, t0, t1);

        // --- intervalo admitido (escritura) ---
        const int dentro = ctx->diag.escritoras_dentro.fetch_add(1) + 1;
        if (dentro > 1 || ctx->diag.lectoras_dentro.load() != 0) {
            ctx->diag.solapamientos.fetch_add(1);
        }

        ctx->registro.version++;
        ctx->registro.doble_version = 2 * ctx->registro.version;

        pausa(p.dur_esc_us);

        ctx->diag.escritoras_dentro.fetch_sub(1);
        // --- fin intervalo admitido ---

        ctx->control->salir_escritura();
    }

    if (ctx->control_atomico != nullptr) ctx->control_atomico->acumular_estadisticas_hebra();
}

// ---------------------------------------------------------------------------
// E2: utilidades de tiempo
// ---------------------------------------------------------------------------
bool tiempo_cpu(double& segundos) {
    timespec ts{};
    if (clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &ts) != 0) return false;
    segundos = static_cast<double>(ts.tv_sec) + static_cast<double>(ts.tv_nsec) / 1e9;
    return true;
}

struct ResumenEspera {
    double prom_us = 0.0;
    double max_us = 0.0;
};

ResumenEspera resumir(const std::vector<Latencias>& lat, std::size_t desde,
                      std::size_t hasta) {
    double suma = 0.0;
    long long maximo = 0;
    long muestras = 0;
    for (std::size_t i = desde; i < hasta; ++i) {
        suma += lat[i].suma_ns;
        maximo = std::max(maximo, lat[i].max_ns);
        muestras += lat[i].muestras;
    }
    ResumenEspera r;
    if (muestras > 0) r.prom_us = suma / static_cast<double>(muestras) / 1e3;
    r.max_us = static_cast<double>(maximo) / 1e3;
    return r;
}

const char* si_no(bool b) { return b ? "SI" : "NO"; }

}  // namespace

int main(int argc, char** argv) {
    Parametros p;
    if (!parsear_argumentos(argc, argv, p)) {
        uso(argc > 0 ? argv[0] : "rw");
        return 1;
    }

    const std::size_t total = static_cast<std::size_t>(p.L) + static_cast<std::size_t>(p.E);

    // Construcción del control según el modo.
    std::unique_ptr<MonitorRW> monitor;
    std::unique_ptr<ControlAtomicoRW> atomico;
    Contexto ctx;
    ctx.p = &p;
    if (p.modo == Modo::Cond) {
        monitor.reset(new MonitorRW(p.politica, p.traza));
        ctx.control = monitor.get();
    } else {
        atomico.reset(new ControlAtomicoRW());
        ctx.control = atomico.get();
        ctx.control_atomico = atomico.get();
    }
    ctx.latencias.assign(total, Latencias{});

    std::vector<std::thread> hebras;
    hebras.reserve(total);  // emplace_back no realoja: sin movimientos durante la creación

    // E2: inicio de la medición (antes de lanzar las hebras).
    double cpu_inicio = 0.0;
    if (!tiempo_cpu(cpu_inicio)) {
        std::perror("rw: clock_gettime(CLOCK_PROCESS_CPUTIME_ID)");
        return 1;
    }
    const auto pared_inicio = std::chrono::steady_clock::now();

    // R1: creación segura con rollback. Las hebras ya creadas están bloqueadas
    // en la compuerta: se abre en modo abortar (salen sin trabajar) y se les
    // hace join() antes de terminar con código != 0.
    auto rollback = [&ctx, &hebras]() {
        ctx.compuerta.abrir(/*abortar=*/true);
        for (auto& h : hebras) {
            if (h.joinable()) h.join();
        }
    };
    try {
        for (int i = 0; i < p.L; ++i) hebras.emplace_back(hebra_lectora, &ctx, i);
        for (int j = 0; j < p.E; ++j) hebras.emplace_back(hebra_escritora, &ctx, p.L + j);
    } catch (const std::system_error& e) {
        std::fprintf(stderr, "rw: fallo al crear la hebra %zu de %zu: %s (codigo %d)\n",
                     hebras.size() + 1, total, e.what(), e.code().value());
        rollback();
        return 1;
    } catch (const std::exception& e) {  // p. ej. std::bad_alloc del estado de la hebra
        std::fprintf(stderr, "rw: fallo al crear la hebra %zu de %zu: %s\n",
                     hebras.size() + 1, total, e.what());
        rollback();
        return 1;
    }
    const auto pared_creadas = std::chrono::steady_clock::now();
    ctx.compuerta.abrir(/*abortar=*/false);

    for (auto& h : hebras) h.join();

    const auto pared_fin = std::chrono::steady_clock::now();
    double cpu_fin = 0.0;
    if (!tiempo_cpu(cpu_fin)) {
        std::perror("rw: clock_gettime(CLOCK_PROCESS_CPUTIME_ID)");
        return 1;
    }

    const double t_pared =
        std::chrono::duration<double>(pared_fin - pared_inicio).count();
    const double t_creacion =
        std::chrono::duration<double>(pared_creadas - pared_inicio).count();
    const double t_cpu = cpu_fin - cpu_inicio;

    const ResumenEspera esp_lec = resumir(ctx.latencias, 0, static_cast<std::size_t>(p.L));
    const ResumenEspera esp_esc = resumir(ctx.latencias, static_cast<std::size_t>(p.L), total);

    // R2: verificación final (productos ya validados sin overflow).
    const long version_esperada = static_cast<long>(p.E) * p.K;
    const long doble_esperada = 2 * version_esperada;
    const long inconsistencias = ctx.diag.inconsistencias.load();
    const long solapamientos = ctx.diag.solapamientos.load();
    const bool correcto = ctx.registro.version == version_esperada &&
                          ctx.registro.doble_version == doble_esperada &&
                          inconsistencias == 0 && solapamientos == 0;

    // --- Resumen -----------------------------------------------------------
    std::printf("modo=%s\n", p.modo == Modo::Cond ? "cond" : "atomic");
    std::printf("politica=%s\n", nombre_politica(p.politica));
    std::printf("L=%d E=%d K=%ld\n", p.L, p.E, p.K);
    std::printf("dur_lec_us=%ld dur_esc_us=%ld\n", p.dur_lec_us, p.dur_esc_us);
    std::printf("operaciones_lectura=%ld operaciones_escritura=%ld\n",
                static_cast<long>(p.L) * p.K, version_esperada);
    std::printf("version=%ld (esperado %ld)\n", ctx.registro.version, version_esperada);
    std::printf("doble_version=%ld (esperado %ld)\n", ctx.registro.doble_version,
                doble_esperada);
    std::printf("inconsistencias=%ld\n", inconsistencias);
    std::printf("solapamientos=%ld\n", solapamientos);
    std::printf("max_lectoras_simultaneas=%d\n", ctx.diag.max_lectoras_simultaneas.load());
    std::printf("tiempo_pared_s=%.6f\n", t_pared);
    std::printf("tiempo_creacion_hebras_s=%.6f\n", t_creacion);
    std::printf("tiempo_cpu_s=%.6f\n", t_cpu);
    std::printf("espera_lectura_prom_us=%.3f espera_lectura_max_us=%.3f\n",
                esp_lec.prom_us, esp_lec.max_us);
    std::printf("espera_escritura_prom_us=%.3f espera_escritura_max_us=%.3f\n",
                esp_esc.prom_us, esp_esc.max_us);
    std::printf("correcto=%s\n", si_no(correcto));

    bool politica_ok = true;
    if (p.modo == Modo::Cond) {
        if (p.traza) {
            const std::vector<AnotacionTraza> traza = monitor->obtener_traza();
            const ResultadoVerificacion rv = verificar_traza(traza, p.politica);
            politica_ok = rv.politica_ok;
            std::printf("anotaciones_traza=%zu\n", traza.size());
            std::printf("politica_ok=%s evidencia=%ld\n", si_no(rv.politica_ok),
                        rv.evidencia);
            if (!rv.politica_ok) {
                std::printf("error_traza_indice=%ld\n", rv.indice_error);
                std::printf("error_traza_regla=%s\n", rv.detalle_error.c_str());
            }
        } else {
            std::printf("politica_ok=N/A (traza deshabilitada)\n");
        }
    } else {
        // R10: contadores por causa, ya sumados (obtener_estadisticas() tras los join()).
        const EstadisticasAtomicas st = atomico->obtener_estadisticas();
        const long entradas_lec_esperadas = static_cast<long>(p.L) * p.K;
        const bool estadisticas_ok = st.entradas_lectura == entradas_lec_esperadas &&
                                     st.entradas_escritura == version_esperada;
        std::printf("entradas_lectura=%ld (esperado %ld) entradas_escritura=%ld (esperado %ld)\n",
                    st.entradas_lectura, entradas_lec_esperadas, st.entradas_escritura,
                    version_esperada);
        std::printf("estadisticas_ok=%s\n", si_no(estadisticas_ok));
        std::printf("fallos_lectura_ocupado=%ld\n", st.fallos_lectura_ocupado);
        std::printf("fallos_lectura_escritoras_esperando=%ld\n",
                    st.fallos_lectura_escritoras_esperando);
        std::printf("fallos_lectura_cas=%ld\n", st.fallos_lectura_cas);
        std::printf("fallos_escritura_ocupado=%ld\n", st.fallos_escritura_ocupado);
        std::printf("fallos_escritura_cas=%ld\n", st.fallos_escritura_cas);
        std::printf("fallos_totales=%ld\n", total_fallos(st));
    }

    return (correcto && politica_ok) ? 0 : 2;
}
