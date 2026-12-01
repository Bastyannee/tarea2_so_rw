// verificador.cpp — Implementación del verificador de trazas (R6).
// Responsable: Integrante 1.
//
// Recorre la traza una sola vez reconstruyendo:
//   - activas    (Entra sin Sale) por tipo,
//   - pendientes (Pide sin Entra) por tipo,
// y valida en cada `Entra` las reglas comunes y las de la política. Además
// comprueba que cada hebra siga el ciclo Pide -> Entra -> Sale con un tipo
// constante (traza bien formada). Se detiene en la primera violación.
#include "verificador.hpp"

#include <string>
#include <unordered_map>

namespace {

enum class EstadoHebra { Libre, Pendiente, Activa };

struct InfoHebra {
    Tipo tipo;
    EstadoHebra estado;
};

std::string describir(const AnotacionTraza& a) {
    return std::string(nombre_tipo(a.tipo)) + " " + std::to_string(a.hebra) +
           " " + nombre_accion(a.accion) + " (turno " + std::to_string(a.turno) +
           ")";
}

}  // namespace

ResultadoVerificacion verificar_traza(const std::vector<AnotacionTraza>& traza,
                                      Politica politica) {
    ResultadoVerificacion r;

    long lectoras_activas = 0;
    long escritoras_activas = 0;
    long lectoras_pendientes = 0;
    long escritoras_pendientes = 0;
    long entradas = 0;  // número de `Entra` vistos (k para FIFO)

    std::unordered_map<int, InfoHebra> hebras;

    auto fallar = [&r](std::size_t i, const std::string& regla,
                       const AnotacionTraza& a) {
        r.politica_ok = false;
        r.indice_error = static_cast<long>(i);
        r.detalle_error = regla + " [anotacion " + std::to_string(i) + ": " +
                          describir(a) + "]";
        return r;
    };

    const std::size_t n = traza.size();
    for (std::size_t i = 0; i < n; ++i) {
        const AnotacionTraza& a = traza[i];
        const bool es_lectora = (a.tipo == Tipo::Lectora);

        // --- Coherencia del ciclo de vida de la hebra -----------------------
        auto it = hebras.find(a.hebra);
        if (it != hebras.end() && it->second.tipo != a.tipo) {
            return fallar(i, "hebra cambia de tipo dentro de la traza", a);
        }
        const EstadoHebra estado =
            (it == hebras.end()) ? EstadoHebra::Libre : it->second.estado;

        switch (a.accion) {
            case Accion::Pide: {
                if (estado != EstadoHebra::Libre) {
                    return fallar(i, "Pide de una hebra que ya esta pendiente o activa", a);
                }

                // Evidencia (Escritores): lectora pide con escritoras esperando.
                if (politica == Politica::Escritores && es_lectora &&
                    escritoras_pendientes > 0) {
                    ++r.evidencia;
                }

                // Lectores: si una lectora pide sin escritoras activas, la
                // anotación inmediatamente siguiente debe ser su `Entra`.
                if (politica == Politica::Lectores && es_lectora &&
                    escritoras_activas == 0) {
                    if (i + 1 >= n) {
                        return fallar(i, "lectores: lectora pide sin escritoras activas "
                                         "y la traza termina antes de su Entra", a);
                    }
                    const AnotacionTraza& sig = traza[i + 1];
                    if (!(sig.hebra == a.hebra && sig.tipo == Tipo::Lectora &&
                          sig.accion == Accion::Entra)) {
                        return fallar(i + 1, "lectores: lectora pidio sin escritoras activas "
                                             "pero la anotacion siguiente no es su Entra",
                                      sig);
                    }
                }

                if (es_lectora) ++lectoras_pendientes;
                else            ++escritoras_pendientes;
                hebras[a.hebra] = InfoHebra{a.tipo, EstadoHebra::Pendiente};
                break;
            }

            case Accion::Entra: {
                if (estado != EstadoHebra::Pendiente) {
                    return fallar(i, "Entra sin Pide previo", a);
                }

                // Reglas comunes a todas las políticas.
                if (es_lectora) {
                    if (escritoras_activas != 0) {
                        return fallar(i, "lectora entra con una escritora activa", a);
                    }
                } else {
                    if (lectoras_activas != 0 || escritoras_activas != 0) {
                        return fallar(i, "escritora entra con hebras activas", a);
                    }
                }

                // Reglas y evidencia por política.
                switch (politica) {
                    case Politica::Lectores:
                        if (!es_lectora && lectoras_pendientes != 0) {
                            return fallar(i, "lectores: escritora entra con lectoras pendientes", a);
                        }
                        if (es_lectora && escritoras_pendientes > 0) {
                            ++r.evidencia;
                        }
                        break;
                    case Politica::Escritores:
                        if (es_lectora && escritoras_pendientes != 0) {
                            return fallar(i, "escritores: lectora entra con escritoras pendientes", a);
                        }
                        break;
                    case Politica::Fifo:
                        if (a.turno != entradas) {
                            return fallar(i, "fifo: el " + std::to_string(entradas) +
                                             "-esimo Entra tiene turno distinto de " +
                                             std::to_string(entradas), a);
                        }
                        if (es_lectora && lectoras_activas > 0) {
                            ++r.evidencia;
                        }
                        break;
                }

                ++entradas;
                if (es_lectora) { --lectoras_pendientes;   ++lectoras_activas; }
                else            { --escritoras_pendientes; ++escritoras_activas; }
                hebras[a.hebra].estado = EstadoHebra::Activa;
                break;
            }

            case Accion::Sale: {
                if (estado != EstadoHebra::Activa) {
                    return fallar(i, "Sale sin Entra previo", a);
                }
                if (es_lectora) --lectoras_activas;
                else            --escritoras_activas;
                hebras[a.hebra].estado = EstadoHebra::Libre;
                break;
            }
        }
    }

    return r;
}
