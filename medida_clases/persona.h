#ifndef PERSONA_H
#define PERSONA_H

#include <string>
#include <iostream>
#include <iomanip>
#include <tuple>
#include <cstdlib>
/**
 * Clase que representa una persona con datos personales y financieros.
 * 
 * POR QUÉ: Para modelar una entidad persona con atributos relevantes para el sistema.
 * CÓMO: Mediante una clase con atributos privados y métodos públicos de acceso y visualización.
 * PARA QUÉ: Centralizar y encapsular la información de una persona, garantizando integridad de datos.
 */
class Persona {
private:
    std::string nombre;           // Nombre de pila
    std::string apellido;         // Apellidos
    std::string id;               // Identificador único (cédula)
    std::string ciudadNacimiento; // Ciudad de nacimiento
    std::string fechaNacimiento;  // Fecha de nacimiento en formato DD/MM/AAAA
    double ingresosAnuales;       // Ingresos anuales en pesos colombianos
    double patrimonio;            // Patrimonio total (activos)
    double deudas;                // Deudas totales (pasivos)
    bool declaranteRenta;         // Si es declarante de renta

public:
    /**
     * Constructor para inicializar todos los atributos de la persona.
     * 
     * POR QUÉ: Necesidad de crear instancias de Persona con todos sus datos.
     * CÓMO: Recibe cada atributo por valor y los mueve a los miembros correspondientes.
     * PARA QUÉ: Construir objetos Persona completos y válidos.
     */
    Persona(std::string nom, std::string ape, std::string id, 
            std::string ciudad, std::string fecha, double ingresos, 
            double patri, double deud, bool declara);
    
    // Métodos de acceso (getters) - Implementados inline para eficiencia
    std::string getNombre() const { return nombre; }
    std::string getApellido() const { return apellido; }
    std::string getId() const { return id; }
    std::string getCiudadNacimiento() const { return ciudadNacimiento; }
    std::string getFechaNacimiento() const { return fechaNacimiento; }
    double getIngresosAnuales() const { return ingresosAnuales; }
    double getPatrimonio() const { return patrimonio; }
    double getDeudas() const { return deudas; }
    bool getDeclaranteRenta() const { return declaranteRenta; }

    /**
     * Muestra toda la información de la persona de forma detallada.
     * 
     * POR QUÉ: Para inspeccionar todos los datos de una persona en formato legible.
     * CÓMO: Imprime en la salida estándar con formato.
     * PARA QUÉ: Depuración y visualización completa de un registro.
     */
    void mostrar() const;
    
    /**
     * Muestra un resumen de la persona (ID, nombre, ciudad, ingresos).
     * 
     * POR QUÉ: Para listar personas de forma compacta en listados.
     * CÓMO: Imprime solo los datos más relevantes.
     * PARA QUÉ: Visualización eficiente en colecciones grandes.
     */
    void mostrarResumen() const;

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

};

#endif // PERSONA_H