#include "control_atomico_rw.hpp"
#include <thread>

namespace {
thread_local EstadisticasAtomicas stats_locales{};

constexpr std::uint64_t extraer_lectoras_activas(std::uint64_t s) noexcept {
    return (s & ControlAtomicoRW::kMaskLectorasActivas) >> ControlAtomicoRW::kShiftLectorasActivas;
}

constexpr bool hay_escritora_activa(std::uint64_t s) noexcept {
    return (s & ControlAtomicoRW::kMaskEscritoraActiva) != 0;
}

constexpr std::uint64_t extraer_escritoras_esperando(std::uint64_t s) noexcept {
    return (s & ControlAtomicoRW::kMaskEscritorasEsperando) >> ControlAtomicoRW::kShiftEscritorasEsperando;
}
} // namespace

ControlAtomicoRW::ControlAtomicoRW() = default;

void ControlAtomicoRW::entrar_lectura() {
    std::uint64_t esperado = estado_.load();
    while (true) {
        if (hay_escritora_activa(esperado)) {
            ++stats_locales.fallos_lectura_ocupado;
            std::this_thread::yield();
            esperado = estado_.load();
            continue;
        }
        if (extraer_escritoras_esperando(esperado) > 0) {
            ++stats_locales.fallos_lectura_escritoras_esperando;
            std::this_thread::yield();
            esperado = estado_.load();
            continue;
        }
        const std::uint64_t nuevo = esperado + kUnoLectoraActiva;
        if (estado_.compare_exchange_weak(esperado, nuevo)) {
            ++stats_locales.entradas_lectura;
            return;
        }
        ++stats_locales.fallos_lectura_cas;
        std::this_thread::yield();
    }
}

void ControlAtomicoRW::salir_lectura() {
    estado_.fetch_sub(kUnoLectoraActiva);
}

void ControlAtomicoRW::entrar_escritura() {
    std::uint64_t esperado = estado_.fetch_add(kUnoEscritoraEsperando) + kUnoEscritoraEsperando;
    while (true) {
        if (hay_escritora_activa(esperado) || extraer_lectoras_activas(esperado) > 0) {
            ++stats_locales.fallos_escritura_ocupado;
            std::this_thread::yield();
            esperado = estado_.load();
            continue;
        }
        const std::uint64_t nuevo = (esperado - kUnoEscritoraEsperando) | kMaskEscritoraActiva;
        if (estado_.compare_exchange_weak(esperado, nuevo)) {
            ++stats_locales.entradas_escritura;
            return;
        }
        ++stats_locales.fallos_escritura_cas;
        std::this_thread::yield();
    }
}

void ControlAtomicoRW::salir_escritura() {
    estado_.fetch_sub(kMaskEscritoraActiva);
}

void ControlAtomicoRW::acumular_estadisticas_hebra() {
    total_entradas_lectura_.fetch_add(stats_locales.entradas_lectura);
    total_entradas_escritura_.fetch_add(stats_locales.entradas_escritura);
    total_fallos_lectura_ocupado_.fetch_add(stats_locales.fallos_lectura_ocupado);
    total_fallos_lectura_escritoras_esperando_.fetch_add(stats_locales.fallos_lectura_escritoras_esperando);
    total_fallos_lectura_cas_.fetch_add(stats_locales.fallos_lectura_cas);
    total_fallos_escritura_ocupado_.fetch_add(stats_locales.fallos_escritura_ocupado);
    total_fallos_escritura_cas_.fetch_add(stats_locales.fallos_escritura_cas);
    stats_locales = EstadisticasAtomicas{};
}

EstadisticasAtomicas ControlAtomicoRW::obtener_estadisticas() const {
    EstadisticasAtomicas res;
    res.entradas_lectura = total_entradas_lectura_.load();
    res.entradas_escritura = total_entradas_escritura_.load();
    res.fallos_lectura_ocupado = total_fallos_lectura_ocupado_.load();
    res.fallos_lectura_escritoras_esperando = total_fallos_lectura_escritoras_esperando_.load();
    res.fallos_lectura_cas = total_fallos_lectura_cas_.load();
    res.fallos_escritura_ocupado = total_fallos_escritura_ocupado_.load();
    res.fallos_escritura_cas = total_fallos_escritura_cas_.load();
    return res;
}
