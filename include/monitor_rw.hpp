#pragma once

#include <condition_variable>
#include <mutex>
#include <vector>

#include "control_rw.hpp"

// Parte I: monitor lectores/escritores con tres políticas de admisión.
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
    // Predicados de admisión (se llaman con `m` tomado).
    bool lectora_puede_entrar(long turno) const;
    bool escritora_puede_entrar(long turno) const;
    // Agrega una anotación (con `m` tomado) si la traza está habilitada.
    void anotar(Tipo tipo, Accion accion, long turno);

    Politica politica_;
    bool habilitar_traza_;
    std::vector<AnotacionTraza> traza;

    mutable std::mutex m;
    std::condition_variable cv_lectoras;   // lectoras esperando admisión
    std::condition_variable cv_escritoras; // escritoras esperando admisión

    // Estado de admisión (solo se toca con `m` tomado).
    int lectoras_activas_ = 0;
    int lectoras_pendientes_ = 0;    // hicieron Pide y aún no Entra
    int escritoras_pendientes_ = 0;  // hicieron Pide y aún no Entra
    bool escritora_activa_ = false;

    // FIFO.
    long siguiente_turno_ = 0;   // próximo turno a asignar en un Pide
    long proximo_a_admitir_ = 0; // turno que corresponde admitir ahora
};