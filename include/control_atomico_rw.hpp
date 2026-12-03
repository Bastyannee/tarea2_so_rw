#ifndef CONTROL_ATOMICO_RW_HPP
#define CONTROL_ATOMICO_RW_HPP

#include <atomic>
#include <cstdint>
#include "control_rw.hpp"

class ControlAtomicoRW : public ControlRW {
public:
    static_assert(std::atomic<std::uint64_t>::is_always_lock_free,
                  "std::atomic<std::uint64_t> debe ser siempre lock-free (R9)");

    static constexpr int kShiftLectorasActivas = 0;
    static constexpr std::uint64_t kMaskLectorasActivas = 0xFFFFULL;
    static constexpr std::uint64_t kUnoLectoraActiva = 1ULL;

    static constexpr int kBitEscritoraActiva = 16;
    static constexpr std::uint64_t kMaskEscritoraActiva = (1ULL << kBitEscritoraActiva);

    static constexpr int kShiftEscritorasEsperando = 32;
    static constexpr std::uint64_t kMaskEscritorasEsperando = (0xFFFFULL << kShiftEscritorasEsperando);
    static constexpr std::uint64_t kUnoEscritoraEsperando = (1ULL << kShiftEscritorasEsperando);

    ControlAtomicoRW();

    void entrar_lectura() override;
    void salir_lectura() override;
    void entrar_escritura() override;
    void salir_escritura() override;

    void acumular_estadisticas_hebra();
    EstadisticasAtomicas obtener_estadisticas() const;

private:
    std::atomic<std::uint64_t> estado_{0};
    std::atomic<long> total_entradas_lectura_{0};
    std::atomic<long> total_entradas_escritura_{0};
    std::atomic<long> total_fallos_lectura_ocupado_{0};
    std::atomic<long> total_fallos_lectura_escritoras_esperando_{0};
    std::atomic<long> total_fallos_lectura_cas_{0};
    std::atomic<long> total_fallos_escritura_ocupado_{0};
    std::atomic<long> total_fallos_escritura_cas_{0};
};

#endif
