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

// Estadísticas del control basado en atómicos (Parte II, modo `atomic`).
// Cada hebra acumula contadores locales y los vuelca con
// ControlAtomicoRW::acumular_estadisticas_hebra() antes de terminar.
struct EstadisticasAtomicas {
    long entradas_lectura = 0;               // entradas exitosas de lectoras
    long entradas_escritura = 0;             // entradas exitosas de escritoras
    long fallos_lectura_escritora_activa = 0;   // CAS/intento de lectora fallido: había escritora dentro
    long fallos_lectura_escritora_pendiente = 0; // lectora cede: había escritora esperando (prioridad escritores)
    long fallos_lectura_contencion = 0;         // CAS de lectora fallido por carrera con otra lectora
    long fallos_escritura_ocupado = 0;          // CAS de escritora fallido: recurso ocupado
    long fallos_escritura_contencion = 0;       // CAS de escritora fallido por carrera con otra escritora
};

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
