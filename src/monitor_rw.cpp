// monitor_rw.cpp — STUB mínimo compilable dejado por Integrante 1.
// TODO: Integrante 2 — implementar sincronización real (sin exclusión aún).
#include "monitor_rw.hpp"

MonitorRW::MonitorRW(Politica p, bool habilitar_traza)
    : politica_(p), habilitar_traza_(habilitar_traza) {}

void MonitorRW::anotar(Tipo tipo, Accion accion, long turno) {
    if (!habilitar_traza_) return;
    traza.push_back(AnotacionTraza{id_hebra, tipo, accion, turno});
}

bool MonitorRW::lectora_puede_entrar(long turno) const {
    if (escritora_activa_) return false;
    switch (politica_) {
        case Politica::Lectores:   return true;
        case Politica::Escritores: return escritoras_pendientes_ == 0;
        case Politica::Fifo:       return turno == proximo_a_admitir_;
    }
    return false;
}

bool MonitorRW::escritora_puede_entrar(long turno) const {
    if (escritora_activa_ || lectoras_activas_ > 0) return false;
    switch (politica_) {
        case Politica::Lectores:   return lectoras_pendientes_ == 0;
        case Politica::Escritores: return true;
        case Politica::Fifo:       return turno == proximo_a_admitir_;
    }
    return false;
}

void MonitorRW::entrar_lectura() {
    std::unique_lock<std::mutex> lk(m);
    long turno = -1;
    if (politica_ == Politica::Fifo) turno = siguiente_turno_++;
    ++lectoras_pendientes_;
    anotar(Tipo::Lectora, Accion::Pide, turno);

    while (!lectora_puede_entrar(turno)) cv_lectoras.wait(lk);

    --lectoras_pendientes_;
    ++lectoras_activas_;
    if (politica_ == Politica::Fifo) {
        ++proximo_a_admitir_;
        // El siguiente turno puede ser una lectora (entra en paralelo) o una escritora.
        cv_lectoras.notify_all();
        cv_escritoras.notify_all();
    }
    anotar(Tipo::Lectora, Accion::Entra, turno);
}

void MonitorRW::salir_lectura() {
    std::unique_lock<std::mutex> lk(m);
    --lectoras_activas_;
    anotar(Tipo::Lectora, Accion::Sale, -1);
    if (lectoras_activas_ == 0) cv_escritoras.notify_all();
    // En FIFO no hace falta despertar lectoras: el avance de turno ya lo notificó.
}

void MonitorRW::entrar_escritura() {
    std::unique_lock<std::mutex> lk(m);
    long turno = -1;
    if (politica_ == Politica::Fifo) turno = siguiente_turno_++;
    ++escritoras_pendientes_;
    anotar(Tipo::Escritora, Accion::Pide, turno);

    while (!escritora_puede_entrar(turno)) cv_escritoras.wait(lk);

    --escritoras_pendientes_;
    escritora_activa_ = true;
    if (politica_ == Politica::Fifo) ++proximo_a_admitir_;
    anotar(Tipo::Escritora, Accion::Entra, turno);
}

void MonitorRW::salir_escritura() {
    std::unique_lock<std::mutex> lk(m);
    escritora_activa_ = false;
    anotar(Tipo::Escritora, Accion::Sale, -1);
    // Cada política decide por predicado quién entra: se despierta a ambas clases.
    cv_lectoras.notify_all();
    cv_escritoras.notify_all();
}

std::vector<AnotacionTraza> MonitorRW::obtener_traza() const {
    std::unique_lock<std::mutex> lk(m);
    return traza;
}
