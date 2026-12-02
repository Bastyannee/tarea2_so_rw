// control_rw.hpp — Contratos comunes del problema Lectores/Escritores (Tarea 2 SO).
// Responsable: Integrante 1 (Core). Este archivo es el contrato compartido:
// cualquier cambio debe acordarse con los Integrantes 2 y 3.
#ifndef CONTROL_RW_HPP
#define CONTROL_RW_HPP

#include <string>

// Identificador lógico de la hebra actual (R6).
// Definido en src/rw.cpp. Lectoras: 0..L-1, escritoras: L..L+E-1; -1 = sin asignar.
// Los binarios de tests/ que no enlazan rw.cpp deben definirlo ellos mismos.
extern thread_local int id_hebra;

// Política de prioridad del control de acceso.
enum class Politica { Lectores, Escritores, Fifo };

// Tipo de hebra que genera una anotación de traza.
enum class Tipo { Lectora, Escritora };

// Evento registrado en la traza.
enum class Accion { Pide, Entra, Sale };

// Una anotación de la traza (R6).
// `turno`: número de orden de llegada asignado en `Pide` (FIFO); en las demás
// políticas puede valer -1. El k-ésimo `Entra` de una traza FIFO debe tener turno == k.
struct AnotacionTraza {
    int hebra;
    Tipo tipo;
    Accion accion;
    long turno;
};

// Estadísticas del control basado en atómicos (Parte II, modo `atomic`, R10).
//
// Un "intento de admisión" es una iteración del ciclo de reintento de
// entrar_lectura()/entrar_escritura(). Cada intento termina en éxito (cuenta
// en entradas_*) o en exactamente UNA causa de fallo (cuenta en fallos_*):
//
//   *_ocupado              el estado leído impide entrar porque el recurso está
//                          ocupado: lectora -> hay escritora activa;
//                          escritora -> hay escritora activa o lectoras activas.
//   fallos_lectura_escritoras_esperando
//                          (solo lectoras) no hay escritora activa, pero hay
//                          escritoras esperando: la prioridad de escritores
//                          actuó. Es la evidencia de R10.
//   *_cas                  el estado leído permitía entrar, pero el CAS falló
//                          (otra hebra cambió la palabra o fallo espurio de
//                          compare_exchange_weak()).
//
// Precedencia (R10): si en un intento se cumple más de una causa, se cuenta
// como *_ocupado. Orden de clasificación: ocupado > escritoras_esperando > cas.
//
// Protocolo de acumulación (contrato con rw.cpp):
//   1. Cada hebra cuenta en variables locales (thread_local o locales del
//      método), sin sincronización.
//   2. Antes de terminar, la hebra llama UNA vez a
//      ControlAtomicoRW::acumular_estadisticas_hebra(), que suma sus contadores
//      locales al acumulado global (p. ej. std::atomic<long>::fetch_add) y los
//      pone a cero. rw.cpp ya hace esta llamada al final de cada hebra.
//   3. rw.cpp llama a obtener_estadisticas() solo después de todos los join();
//      el join() garantiza que el acumulado incluye a todas las hebras.
//
// Consistencia esperada al final: entradas_lectura == L*K y
// entradas_escritura == E*K (rw.cpp lo comprueba e informa).
struct EstadisticasAtomicas {
    long entradas_lectura = 0;                     // admisiones exitosas de lectoras
    long entradas_escritura = 0;                   // admisiones exitosas de escritoras
    long fallos_lectura_ocupado = 0;               // lectora: escritora activa
    long fallos_lectura_escritoras_esperando = 0;  // lectora: escritoras esperando (evidencia)
    long fallos_lectura_cas = 0;                   // lectora: CAS fallido
    long fallos_escritura_ocupado = 0;             // escritora: escritora o lectoras activas
    long fallos_escritura_cas = 0;                 // escritora: CAS fallido
};

// Suma de todos los intentos de admisión fallidos (E2).
inline long total_fallos(const EstadisticasAtomicas& s) {
    return s.fallos_lectura_ocupado + s.fallos_lectura_escritoras_esperando +
           s.fallos_lectura_cas + s.fallos_escritura_ocupado + s.fallos_escritura_cas;
}

// Interfaz abstracta de control de acceso. Las implementaciones NO tocan el
// Registro compartido ni realizan pausas: solo sincronizan.
class ControlRW {
public:
    virtual ~ControlRW() = default;

    virtual void entrar_lectura() = 0;
    virtual void salir_lectura() = 0;
    virtual void entrar_escritura() = 0;
    virtual void salir_escritura() = 0;
};

// Utilidades de conversión (inline para no requerir un .cpp adicional).
inline const char* nombre_politica(Politica p) {
    switch (p) {
        case Politica::Lectores:   return "lectores";
        case Politica::Escritores: return "escritores";
        case Politica::Fifo:       return "fifo";
    }
    return "?";
}

// Devuelve true y escribe en `out` si `s` es una política válida.
inline bool parsear_politica(const std::string& s, Politica& out) {
    if (s == "lectores")   { out = Politica::Lectores;   return true; }
    if (s == "escritores") { out = Politica::Escritores; return true; }
    if (s == "fifo")       { out = Politica::Fifo;       return true; }
    return false;
}

inline const char* nombre_tipo(Tipo t) {
    return t == Tipo::Lectora ? "lectora" : "escritora";
}

inline const char* nombre_accion(Accion a) {
    switch (a) {
        case Accion::Pide:  return "pide";
        case Accion::Entra: return "entra";
        case Accion::Sale:  return "sale";
    }
    return "?";
}

#endif // CONTROL_RW_HPP
