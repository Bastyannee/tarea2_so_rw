// control_atomico_rw.hpp — Parte II: control con std::atomic (prioridad escritores).
// STUB mínimo compilable dejado por Integrante 1.
// TODO: Integrante 3 — implementar con CAS y contadores por hebra.
#ifndef CONTROL_ATOMICO_RW_HPP
#define CONTROL_ATOMICO_RW_HPP

#include "control_rw.hpp"

class ControlAtomicoRW : public ControlRW {
public:
    ControlAtomicoRW();

    void entrar_lectura() override;
    void salir_lectura() override;
    void entrar_escritura() override;
    void salir_escritura() override;

    // Vuelca los contadores locales (thread_local) de la hebra actual en el
    // acumulado global. Cada hebra la llama una vez antes de terminar.
    void acumular_estadisticas_hebra();

    // Estadísticas acumuladas. Llamar tras el join() de todas las hebras.
    EstadisticasAtomicas obtener_estadisticas() const;

private:
    EstadisticasAtomicas estadisticas_;
    // TODO: Integrante 3 — estado atómico (std::atomic<...>).
};

#endif // CONTROL_ATOMICO_RW_HPP
