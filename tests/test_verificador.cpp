// test_verificador.cpp — Pruebas unitarias de verificar_traza() (R6).
// Responsable: Integrante 1. Binario independiente: no enlaza src/rw.cpp.
#undef NDEBUG
#include <cassert>
#include <cstdio>
#include <string>
#include <vector>

#include "control_rw.hpp"
#include "verificador.hpp"

thread_local int id_hebra = -1;

namespace {

using Traza = std::vector<AnotacionTraza>;

const Tipo LEC = Tipo::Lectora;
const Tipo ESC = Tipo::Escritora;

AnotacionTraza pide(int h, Tipo t, long turno = -1) { return {h, t, Accion::Pide, turno}; }
AnotacionTraza entra(int h, Tipo t, long turno = -1) { return {h, t, Accion::Entra, turno}; }
AnotacionTraza sale(int h, Tipo t, long turno = -1) { return {h, t, Accion::Sale, turno}; }

int ejecutadas = 0;

void ok(const Traza& t, Politica p, long evidencia_esperada) {
    const ResultadoVerificacion r = verificar_traza(t, p);
    if (!r.politica_ok) std::fprintf(stderr, "  inesperado: %s\n", r.detalle_error.c_str());
    assert(r.politica_ok);
    assert(r.indice_error == -1);
    assert(r.detalle_error.empty());
    assert(r.evidencia == evidencia_esperada);
}

void falla(const Traza& t, Politica p, long indice_esperado, const std::string& fragmento) {
    const ResultadoVerificacion r = verificar_traza(t, p);
    assert(!r.politica_ok);
    assert(r.indice_error == indice_esperado);
    if (r.detalle_error.find(fragmento) == std::string::npos) {
        std::fprintf(stderr, "  detalle '%s' no contiene '%s'\n", r.detalle_error.c_str(),
                     fragmento.c_str());
    }
    assert(r.detalle_error.find(fragmento) != std::string::npos);
}

#define CASO(nombre)                                         \
    static void nombre();                                    \
    struct Registro_##nombre {                               \
        Registro_##nombre() { casos().push_back({#nombre, nombre}); } \
    } registro_##nombre;                                     \
    static void nombre()

struct Caso {
    const char* nombre;
    void (*fn)();
};
std::vector<Caso>& casos() {
    static std::vector<Caso> v;
    return v;
}

const Politica TODAS[] = {Politica::Lectores, Politica::Escritores, Politica::Fifo};

// ---------------------------------------------------------------------------
// Trazas válidas
// ---------------------------------------------------------------------------
CASO(traza_vacia_valida) {
    for (Politica p : TODAS) ok({}, p, 0);
}

CASO(ciclo_simple_lectora_y_escritora) {
    const Traza t = {pide(0, LEC, 0), entra(0, LEC, 0), sale(0, LEC, 0),
                     pide(1, ESC, 1), entra(1, ESC, 1), sale(1, ESC, 1)};
    for (Politica p : TODAS) ok(t, p, 0);
}

CASO(lectoras_concurrentes_validas) {
    // Dos lectoras simultáneas, luego una escritora sola.
    const Traza t = {pide(0, LEC, 0), entra(0, LEC, 0), pide(1, LEC, 1), entra(1, LEC, 1),
                     sale(0, LEC, 0), sale(1, LEC, 1), pide(2, ESC, 2), entra(2, ESC, 2),
                     sale(2, ESC, 2)};
    ok(t, Politica::Lectores, 0);
    ok(t, Politica::Escritores, 0);
    ok(t, Politica::Fifo, 1);  // lectora 1 entra con lectora 0 activa
}

CASO(misma_hebra_repite_ciclos) {
    Traza t;
    for (long k = 0; k < 5; ++k) {
        t.push_back(pide(7, ESC, k));
        t.push_back(entra(7, ESC, k));
        t.push_back(sale(7, ESC, k));
    }
    for (Politica p : TODAS) ok(t, p, 0);
}

// ---------------------------------------------------------------------------
// Exclusión mutua (reglas comunes)
// ---------------------------------------------------------------------------
CASO(escritora_entra_con_lectora_activa) {
    const Traza t = {pide(0, LEC, 0), entra(0, LEC, 0), pide(1, ESC, 1), entra(1, ESC, 1)};
    for (Politica p : TODAS) falla(t, p, 3, "escritora entra con hebras activas");
}

CASO(escritora_entra_con_escritora_activa) {
    const Traza t = {pide(0, ESC, 0), entra(0, ESC, 0), pide(1, ESC, 1), entra(1, ESC, 1)};
    for (Politica p : TODAS) falla(t, p, 3, "escritora entra con hebras activas");
}

CASO(lectora_entra_con_escritora_activa) {
    // En Lectores la lectora pide con escritora activa: no aplica adyacencia.
    const Traza t = {pide(0, ESC, 0), entra(0, ESC, 0), pide(1, LEC, 1), entra(1, LEC, 1)};
    for (Politica p : TODAS) falla(t, p, 3, "lectora entra con una escritora activa");
}

// ---------------------------------------------------------------------------
// Trazas mal formadas
// ---------------------------------------------------------------------------
CASO(entra_sin_pide) {
    for (Politica p : TODAS) falla({entra(0, LEC, 0)}, p, 0, "Entra sin Pide");
}

CASO(sale_sin_entra) {
    for (Politica p : TODAS) falla({pide(0, ESC, 0), sale(0, ESC, 0)}, p, 1, "Sale sin Entra");
}

CASO(pide_doble) {
    const Traza t = {pide(0, ESC, 0), pide(0, ESC, 1)};
    for (Politica p : TODAS) falla(t, p, 1, "Pide de una hebra");
}

CASO(hebra_cambia_de_tipo) {
    const Traza t = {pide(0, ESC, 0), entra(0, ESC, 0), sale(0, ESC, 0), pide(0, LEC, 1)};
    for (Politica p : TODAS) falla(t, p, 3, "cambia de tipo");
}

// ---------------------------------------------------------------------------
// FIFO
// ---------------------------------------------------------------------------
CASO(fifo_orden_correcto) {
    const Traza t = {pide(0, ESC, 0), pide(1, LEC, 1), pide(2, LEC, 2), entra(0, ESC, 0),
                     sale(0, ESC, 0), entra(1, LEC, 1), entra(2, LEC, 2), sale(1, LEC, 1),
                     sale(2, LEC, 2)};
    ok(t, Politica::Fifo, 1);
}

CASO(fifo_adelantamiento) {
    // La lectora con turno 1 entra antes que la escritora con turno 0.
    const Traza t = {pide(0, ESC, 0), pide(1, LEC, 1), entra(1, LEC, 1)};
    falla(t, Politica::Fifo, 2, "fifo");
}

CASO(fifo_turno_saltado) {
    const Traza t = {pide(0, LEC, 0), entra(0, LEC, 0), sale(0, LEC, 0),
                     pide(1, LEC, 2), entra(1, LEC, 2)};
    falla(t, Politica::Fifo, 4, "fifo");
}

CASO(fifo_turno_no_aplica_a_otras_politicas) {
    const Traza t = {pide(0, LEC, 9), entra(0, LEC, 9), sale(0, LEC, 9)};
    ok(t, Politica::Lectores, 0);
    ok(t, Politica::Escritores, 0);
    falla(t, Politica::Fifo, 1, "fifo");
}

CASO(fifo_evidencia_exacta) {
    // Tres lectoras simultáneas (2 entran con activas > 0), luego escritora,
    // luego dos lectoras más (1 entra con activas > 0): evidencia = 3.
    const Traza t = {
        pide(0, LEC, 0), entra(0, LEC, 0), pide(1, LEC, 1), entra(1, LEC, 1),
        pide(2, LEC, 2), entra(2, LEC, 2), pide(3, ESC, 3), sale(0, LEC, 0),
        sale(1, LEC, 1), sale(2, LEC, 2), entra(3, ESC, 3), sale(3, ESC, 3),
        pide(0, LEC, 4), entra(0, LEC, 4), pide(1, LEC, 5), entra(1, LEC, 5),
        sale(0, LEC, 4), sale(1, LEC, 5)};
    ok(t, Politica::Fifo, 3);
}

// ---------------------------------------------------------------------------
// Prioridad Lectores
// ---------------------------------------------------------------------------
CASO(lectores_escritora_entra_con_lectora_pendiente) {
    const Traza t = {pide(0, ESC), entra(0, ESC), pide(1, LEC), pide(2, ESC),
                     sale(0, ESC), entra(2, ESC)};
    falla(t, Politica::Lectores, 5, "lectores: escritora entra con lectoras pendientes");
    // La misma traza es válida bajo Escritores (no hay regla para escritoras).
    ok(t, Politica::Escritores, 0);
}

CASO(lectores_adyacencia_ok) {
    const Traza t = {pide(0, LEC), entra(0, LEC), pide(1, LEC), entra(1, LEC),
                     sale(0, LEC), sale(1, LEC)};
    ok(t, Politica::Lectores, 0);
}

CASO(lectores_adyacencia_violada_por_otra_hebra) {
    const Traza t = {pide(0, LEC), pide(1, LEC), entra(0, LEC), entra(1, LEC)};
    falla(t, Politica::Lectores, 1, "anotacion siguiente no es su Entra");
    ok(t, Politica::Escritores, 0);
}

CASO(lectores_adyacencia_violada_por_otra_accion) {
    // Lectora 0 pide sin escritoras activas pero la siguiente es un Pide de escritora.
    const Traza t = {pide(0, LEC), pide(1, ESC), entra(0, LEC)};
    falla(t, Politica::Lectores, 1, "anotacion siguiente no es su Entra");
}

CASO(lectores_adyacencia_traza_truncada) {
    falla({pide(0, LEC)}, Politica::Lectores, 0, "traza termina");
    ok({pide(0, LEC)}, Politica::Escritores, 0);
}

CASO(lectores_adyacencia_no_aplica_con_escritora_activa) {
    // La lectora pide con escritora activa: puede haber anotaciones intermedias.
    const Traza t = {pide(0, ESC), entra(0, ESC), pide(1, LEC), pide(2, LEC),
                     sale(0, ESC), entra(1, LEC), entra(2, LEC), sale(1, LEC), sale(2, LEC)};
    ok(t, Politica::Lectores, 0);
}

CASO(lectores_evidencia_exacta) {
    // E0 activa; E1 pide (pendiente). L2 y L3 piden con escritora activa.
    // E0 sale; L2 y L3 entran con E1 pendiente -> evidencia 2. Luego E1.
    // Finalmente L4 pide/entra sin escritoras -> no cuenta.
    const Traza t = {pide(0, ESC), entra(0, ESC), pide(1, ESC), pide(2, LEC), pide(3, LEC),
                     sale(0, ESC), entra(2, LEC), entra(3, LEC), sale(2, LEC), sale(3, LEC),
                     entra(1, ESC), sale(1, ESC), pide(4, LEC), entra(4, LEC), sale(4, LEC)};
    ok(t, Politica::Lectores, 2);
}

// ---------------------------------------------------------------------------
// Prioridad Escritores
// ---------------------------------------------------------------------------
CASO(escritores_lectora_entra_con_escritora_pendiente) {
    const Traza t = {pide(0, LEC), entra(0, LEC), pide(1, ESC), pide(2, LEC), entra(2, LEC)};
    falla(t, Politica::Escritores, 4, "escritores: lectora entra con escritoras pendientes");
    // Bajo Lectores es válida (lectora entra con escritora pendiente -> evidencia).
    // Nota: L2 pide sin escritoras activas y su Entra es la siguiente anotación.
    ok(t, Politica::Lectores, 1);
}

CASO(escritores_evidencia_exacta) {
    // L0 activa; E1 pide; L2 y L3 piden con E1 pendiente (evidencia 2) y esperan.
    // L0 sale; E1 entra/sale; L2, L3 entran. L4 pide sin pendientes -> no cuenta.
    const Traza t = {pide(0, LEC), entra(0, LEC), pide(1, ESC), pide(2, LEC), pide(3, LEC),
                     sale(0, LEC), entra(1, ESC), sale(1, ESC), entra(2, LEC), entra(3, LEC),
                     pide(4, LEC), entra(4, LEC), sale(2, LEC), sale(3, LEC), sale(4, LEC)};
    ok(t, Politica::Escritores, 2);
}

CASO(escritores_evidencia_se_detiene_en_violacion) {
    // Evidencia contada antes de la violación se conserva; no sigue contando.
    const Traza t = {pide(0, ESC), pide(1, LEC), entra(1, LEC), pide(2, LEC)};
    const ResultadoVerificacion r = verificar_traza(t, Politica::Escritores);
    assert(!r.politica_ok);
    assert(r.indice_error == 2);
    assert(r.evidencia == 1);
}

}  // namespace

int main() {
    for (const Caso& c : casos()) {
        c.fn();  // assert aborta ante el primer fallo
        ++ejecutadas;
        std::printf("  [OK] %s\n", c.nombre);
    }
    std::printf("test_verificador: %d casos OK\n", ejecutadas);
    return 0;
}
