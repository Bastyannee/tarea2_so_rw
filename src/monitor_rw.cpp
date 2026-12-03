// monitor_rw.cpp — STUB mínimo compilable dejado por Integrante 1.
// TODO: Integrante 2 — implementar sincronización real (sin exclusión aún).
#include "monitor_rw.hpp"

MonitorRW::MonitorRW(Politica p, bool habilitar_traza)
    : politica_(p), habilitar_traza_(habilitar_traza) {
    (void)politica_;
    (void)habilitar_traza_;
}

void MonitorRW::entrar_lectura() {
    // TODO: Integrante 2
}

void MonitorRW::salir_lectura() {
    // TODO: Integrante 2
}

void MonitorRW::entrar_escritura() {
    // TODO: Integrante 2
}

void MonitorRW::salir_escritura() {
    // TODO: Integrante 2
}

std::vector<AnotacionTraza> MonitorRW::obtener_traza() const {
    // TODO: Integrante 2 — proteger con el mutex del monitor.
    return traza_;
}
