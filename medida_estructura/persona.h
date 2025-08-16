#ifndef PERSONA_H
#define PERSONA_H

#include <string>
#include <iostream>
#include <iomanip>
#include <tuple>
#include <cstdlib>

// Estructura que representa una persona con datos personales y fiscales
struct Persona {
    // Datos básicos de identificación
    std::string nombre;           // Nombre de pila
    std::string apellido;         // Apellidos
    std::string id;               // Identificador único
    std::string ciudadNacimiento; // Ciudad de nacimiento en Colombia
    std::string fechaNacimiento;  // Fecha en formato DD/MM/AAAA
    
    // Datos fiscales y económicos
    double ingresosAnuales;       // Ingresos anuales en pesos colombianos
    double patrimonio;            // Valor total de bienes y activos
    double deudas;                // Deudas pendientes
    bool declaranteRenta;         // Si está obligado a declarar renta

    // --- Métodos de visualización ---
    void mostrar() const;         // Muestra todos los detalles completos
    void mostrarResumen() const;  // Muestra versión compacta para listados
};

// Implementación de métodos inline para mantener la estructura simple
inline void Persona::mostrar() const {
    std::cout << "-------------------------------------\n";
    std::cout << "[" << id << "] Nombre: " << nombre << " " << apellido << "\n";
    std::cout << "   - Ciudad de nacimiento: " << ciudadNacimiento << "\n";
    std::cout << "   - Fecha de nacimiento: " << fechaNacimiento << "\n\n";
    std::cout << std::fixed << std::setprecision(2);
    std::cout << "   - Ingresos anuales: $" << ingresosAnuales << "\n";
    std::cout << "   - Patrimonio: $" << patrimonio << "\n";
    std::cout << "   - Deudas: $" << deudas << "\n";
    std::cout << "   - Declarante de renta: " << (declaranteRenta ? "Sí" : "No") << "\n";
}

inline void Persona::mostrarResumen() const {
    std::cout << "[" << id << "] " << nombre << " " << apellido
              << " | " << ciudadNacimiento 
              << " | $" << std::fixed << std::setprecision(2) << ingresosAnuales;
}

// --- Helpers del parcial (edad y grupo A/B/C) ---
[[nodiscard]] static inline std::tuple<int,int,int>
parse_dd_mm_aaaa(const std::string& ddmmyyyy) {
    int d=0,m=0,y=0;
    const size_t p1 = ddmmyyyy.find('/');
    const size_t p2 = (p1==std::string::npos) ? std::string::npos
                                              : ddmmyyyy.find('/', p1+1);
    if (p1!=std::string::npos && p2!=std::string::npos) {
        d = std::atoi(ddmmyyyy.substr(0, p1).c_str());
        m = std::atoi(ddmmyyyy.substr(p1+1, p2-p1-1).c_str());
        y = std::atoi(ddmmyyyy.substr(p2+1).c_str());
    }
    return {y,m,d};
}

[[nodiscard]] static inline int
edad_en_anios(const std::string& ddmmyyyy) {
    // Fecha de corte fija del proyecto:
    constexpr int Y=2025, M=8, D=14;
    auto [y,m,d] = parse_dd_mm_aaaa(ddmmyyyy);
    int e = Y - y;
    if (m==0 || d==0) return e; // si vino mal formateada, mejor “aprox”
    if (M < m || (M==m && D < d)) e--;
    return e;
}

[[nodiscard]] static inline char
grupo_abc_por_id(std::string id) {
    // Limpieza básica (por si viene con espacios/CRLF)
    while (!id.empty() && (id.back()==' '||id.back()=='\r'||id.back()=='\n'||id.back()=='\t')) id.pop_back();
    if (id.size() < 2) return 'A';
    const char c1 = id[id.size()-2];
    const char c2 = id[id.size()-1];
    if (!std::isdigit(c1) || !std::isdigit(c2)) return 'A';
    const int dd = (c1-'0')*10 + (c2-'0');
    if (dd < 40) return 'A';
    if (dd < 80) return 'B';
    return 'C';
}

#endif // PERSONA_H