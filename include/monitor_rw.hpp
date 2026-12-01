// monitor_rw.hpp — Parte I: monitor con std::mutex + std::condition_variable.
// STUB mínimo compilable dejado por Integrante 1.
// TODO: Integrante 2 — implementar las tres políticas y la traza.
#ifndef MONITOR_RW_HPP
#define MONITOR_RW_HPP

#include <vector>

#include "control_rw.hpp"

class MonitorRW : public ControlRW {
public:
    explicit MonitorRW(Politica p, bool habilitar_traza = true);

    void entrar_lectura() override;
    void salir_lectura() override;
    void entrar_escritura() override;
    void salir_escritura() override;

    // Copia de la traza registrada (vacía si la traza está deshabilitada).
    // Debe llamarse tras el join() de todas las hebras.
    std::vector<AnotacionTraza> obtener_traza() const;

private:
    Politica politica_;
    bool habilitar_traza_;
    std::vector<AnotacionTraza> traza_;
    // TODO: Integrante 2 — mutex, condition_variables, contadores, turnos.
};

#endif // MONITOR_RW_HPP
