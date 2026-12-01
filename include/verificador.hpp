// verificador.hpp — Verificador de trazas (R6).
// Responsable: Integrante 1.
#ifndef VERIFICADOR_HPP
#define VERIFICADOR_HPP

#include <string>
#include <vector>

#include "control_rw.hpp"

struct ResultadoVerificacion {
    bool politica_ok = true;     // false si alguna anotación viola las reglas
    long evidencia = 0;          // indicador de la política (ver SPEC R6)
    long indice_error = -1;      // índice de la primera anotación inválida (-1 si no hay)
    std::string detalle_error;   // regla incumplida (vacío si politica_ok)
};

// Reconstruye hebras activas/pendientes recorriendo la traza y valida, en cada
// `Entra`, las reglas comunes y las de `politica`. Se detiene en la primera
// violación. Es una función pura: no depende de estado global.
ResultadoVerificacion verificar_traza(const std::vector<AnotacionTraza>& traza,
                                      Politica politica);

#endif // VERIFICADOR_HPP
