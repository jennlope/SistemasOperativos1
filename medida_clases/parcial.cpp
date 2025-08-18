#include "parcial.h"
#include "persona.h"
#include <iostream>
#include <fstream>
#include <unordered_map>
#include <vector>
#include <algorithm>
#include <limits>
#include <cctype>
#include <string>
#include <cstdlib> // system

// -------------------------
// Clases auxiliares internas
// -------------------------
class MaxLongevC {
public:
    int edad;
    size_t idx;
    MaxLongevC(): edad(-1), idx(0) {}
};

class MaxPatC {
public:
    double val;
    size_t idx;
    MaxPatC(): val(-std::numeric_limits<double>::infinity()), idx(0) {}
};

// ===================================================
//                 Versión por VALORES
// ===================================================
// Genera todos los CSV del parcial trabajando con vector<Persona>
// - Incluye: país + por ciudad (longevidad), país + ciudad + grupo (patrimonio)
// - Además: conteos por calendario A/B/C, declarantes (conteo + muestra),
//           validación por terminación, y extras (edad promedio, top-5, mayor deuda)
void genRespuestas(const std::vector<Persona>& personas) {
    // Validación básica: no continuar si no hay datos
    if (personas.empty()) {
        std::cout << "No hay datos. Genere personas (opción 0) antes de exportar.\n";
        return;
    }

    // --- Máximos a nivel país (globales) ---
    MaxLongevC maxPaisLongev;  // persona más longeva (edad e índice)
    MaxPatC    maxPaisPat;     // persona con mayor patrimonio (valor e índice)

    // --- Estructuras por ciudad y por grupo ---
    // Para cada ciudad, guardamos el más longevo y el mayor patrimonio
    std::unordered_map<std::string, MaxLongevC> maxLongevXCiudad;
    std::unordered_map<std::string, MaxPatC>    maxPatXCiudad;

    // Para cada grupo (A/B/C), guardamos el mayor patrimonio
    MaxPatC maxPatGrupo[3]; // índices: 0=A, 1=B, 2=C

    // Conteo de personas por grupo (A/B/C)
    long long cntGrupo[3] = {0,0,0};

    // --------- Recorrido principal (una sola pasada) ---------
    for (size_t i=0; i<personas.size(); ++i) {
        const Persona& p = personas[i];

        // Calcular edad y grupo de la persona actual
        const int  edad = Persona::edad_en_anios(p.getFechaNacimiento());
        const char g    = Persona::grupo_abc_por_id(p.getId());
        const int  gi   = (g=='A'?0:(g=='B'?1:2)); // mapeo A/B/C -> 0/1/2
        cntGrupo[gi]++; // aumentar conteo por grupo

        // --- Actualizar máximos a nivel país ---
        if (edad > maxPaisLongev.edad) { maxPaisLongev.edad = edad; maxPaisLongev.idx = i; }
        if (p.getPatrimonio() > maxPaisPat.val) { maxPaisPat.val = p.getPatrimonio(); maxPaisPat.idx = i; }

        // --- Actualizar máximos por ciudad ---
        auto& mlc = maxLongevXCiudad[p.getCiudadNacimiento()];
        if (edad > mlc.edad) { mlc.edad = edad; mlc.idx = i; }

        auto& mpc = maxPatXCiudad[p.getCiudadNacimiento()];
        if (p.getPatrimonio() > mpc.val) { mpc.val = p.getPatrimonio(); mpc.idx = i; }

        // --- Actualizar máximo por grupo (patrimonio) ---
        if (p.getPatrimonio() > maxPatGrupo[gi].val) {
            maxPatGrupo[gi].val = p.getPatrimonio();
            maxPatGrupo[gi].idx = i;
        }
    }

    // Crear carpeta de salida (no falla si ya existe)
    (void)system("mkdir -p results");

    // -------------------------
    // 1) Longevidad (CSV) — país + por ciudad
    // -------------------------
    {
        std::ofstream out("results/resumen_longevidad.csv");
        // scope: "pais" o "ciudad"
        out << "scope,ciudad,id,nombre,edad\n";

        // Fila a nivel país (persona más longeva del conjunto)
        const Persona& pmaxPais = personas[maxPaisLongev.idx];
        out << "pais,," << pmaxPais.getId() << ","
            << (pmaxPais.getNombre() + std::string(" ") + pmaxPais.getApellido()) << ","
            << maxPaisLongev.edad << "\n";

        // Filas por ciudad (persona más longeva de cada ciudad)
        for (auto& kv : maxLongevXCiudad) {
            const std::string& ciudad = kv.first;
            const MaxLongevC& mx = kv.second;
            const Persona& pc = personas[mx.idx];
            out << "ciudad," << ciudad << ","
                << pc.getId() << ","
                << (pc.getNombre() + std::string(" ") + pc.getApellido()) << ","
                << mx.edad << "\n";
        }
    }

    // -------------------------
    // 2) Patrimonio (CSV) — país + por ciudad + por grupo
    // -------------------------
    {
        std::ofstream out("results/resumen_patrimonio.csv");
        // scope: "pais" o "ciudad" o "grupo"
        out << "scope,ciudad,grupo,id,nombre,patrimonio\n";

        // Fila a nivel país (persona con mayor patrimonio)
        const Persona& pmaxPais = personas[maxPaisPat.idx];
        out << "pais,,,"            // scope=pais, ciudad=vacío, grupo=vacío
            << pmaxPais.getId() << ","
            << (pmaxPais.getNombre() + std::string(" ") + pmaxPais.getApellido()) << ","
            << maxPaisPat.val << "\n";

        // Filas por ciudad (mayor patrimonio de cada ciudad)
        for (auto& kv : maxPatXCiudad) {
            const std::string& ciudad = kv.first;
            const MaxPatC& mx = kv.second;
            const Persona& pc = personas[mx.idx];
            out << "ciudad," << ciudad << ",,"
                << pc.getId() << ","
                << (pc.getNombre() + std::string(" ") + pc.getApellido()) << ","
                << mx.val << "\n";
        }

        // Filas por grupo (mayor patrimonio A, B y C)
        const char gch[3] = {'A','B','C'};
        for (int k=0; k<3; ++k) {
            if (maxPatGrupo[k].val == -std::numeric_limits<double>::infinity()) continue; // si no hubo nadie en ese grupo
            const Persona& pg = personas[maxPatGrupo[k].idx];
            out << "grupo,," << gch[k] << ","
                << pg.getId() << ","
                << (pg.getNombre() + std::string(" ") + pg.getApellido()) << ","
                << maxPatGrupo[k].val << "\n";
        }
    }

    // -------------------------
    // 3) Conteo por calendario (A/B/C)
    // -------------------------
    {
        std::ofstream out("results/decl_calendario.csv");
        out << "grupo,count\n";
        out << "A," << cntGrupo[0] << "\n";
        out << "B," << cntGrupo[1] << "\n";
        out << "C," << cntGrupo[2] << "\n";
    }

    // -------------------------
    // 3.1) Declarantes: conteo por grupo + muestra
    // -------------------------
    {
        long long cntDecl[3] = {0,0,0};     // cuántos declaran por grupo
        long long cntNoDecl[3] = {0,0,0};   // cuántos NO declaran por grupo
        int sampleCount[3] = {0,0,0};       // control de tamaño de muestra por grupo
        constexpr int N_MUESTRA = 100;      // máximo de filas de muestra por grupo

        // CSV 1: resumen de conteos (por grupo)
        std::ofstream outConteo("results/decl_conteo_por_grupo.csv");
        outConteo << "grupo,declarante_count,no_declarante_count,total\n";

        // CSV 2: muestra de declarantes (id, nombre, ciudad, terminación, grupo)
        std::ofstream outMuestra("results/decl_listado_muestra.csv");
        outMuestra << "id,nombre,ciudad,terminacion,grupo\n";

        // Recorrido para clasificar por grupo y construir contadores + muestra
        for (const Persona& p : personas) {
            const char g  = Persona::grupo_abc_por_id(p.getId());
            const int  gi = (g=='A'?0:(g=='B'?1:2));

            // Obtener los últimos 2 dígitos del ID como número (terminación)
            int dd = 0;
            const std::string& sid = p.getId();
            if (sid.size() >= 2 &&
                std::isdigit(static_cast<unsigned char>(sid[sid.size()-1])) &&
                std::isdigit(static_cast<unsigned char>(sid[sid.size()-2]))) {
                dd = (sid[sid.size()-2]-'0')*10 + (sid[sid.size()-1]-'0');
            }

            if (p.getDeclaranteRenta()) {
                cntDecl[gi]++;
                // Agregar a la muestra (hasta N_MUESTRA por grupo)
                if (sampleCount[gi] < N_MUESTRA) {
                    outMuestra << p.getId() << ","
                               << (p.getNombre() + std::string(" ") + p.getApellido()) << ","
                               << p.getCiudadNacimiento() << ","
                               << dd << ","
                               << g << "\n";
                    sampleCount[gi]++;
                }
            } else {
                cntNoDecl[gi]++;
            }
        }

        // Escribir resumen final por grupo
        outConteo << "A," << cntDecl[0] << "," << cntNoDecl[0] << "," << (cntDecl[0]+cntNoDecl[0]) << "\n";
        outConteo << "B," << cntDecl[1] << "," << cntNoDecl[1] << "," << (cntDecl[1]+cntNoDecl[1]) << "\n";
        outConteo << "C," << cntDecl[2] << "," << cntNoDecl[2] << "," << (cntDecl[2]+cntNoDecl[2]) << "\n";
    }

    // -------------------------
    // 3.2) Validación por terminación del ID
    // -------------------------
    {
        std::ofstream out("results/decl_validacion.csv");
        out << "id,terminacion,grupo_calculado,ok\n";

        for (const Persona& p : personas) {
            const std::string& sid = p.getId();

            // Tomar la terminación (dos últimos dígitos), si existen
            int dd = 0; bool okDigits=false;
            if (sid.size() >= 2 &&
                std::isdigit(static_cast<unsigned char>(sid[sid.size()-1])) &&
                std::isdigit(static_cast<unsigned char>(sid[sid.size()-2]))) {
                dd = (sid[sid.size()-2]-'0')*10 + (sid[sid.size()-1]-'0');
                okDigits = true;
            }

            // Grupo calculado por la función auxiliar
            const char gcalc = Persona::grupo_abc_por_id(sid);

            // Grupo esperado según la regla 00-39 A, 40-79 B, 80-99 C
            char gcheck = 'A';
            if (okDigits) {
                if (dd < 40) gcheck = 'A';
                else if (dd < 80) gcheck = 'B';
                else gcheck = 'C';
            }

            // ok = 1 si coincide, 0 en caso contrario (y requiere que haya dígitos válidos)
            const bool ok = okDigits && (gcalc == gcheck);
            out << sid << "," << dd << "," << gcalc << "," << (ok ? "1" : "0") << "\n";
        }
    }

    // -------------------------
    // Extra 1: Edad promedio por ciudad (desc)
    // -------------------------
    {
        // Acumular suma de edades y cantidad de personas por ciudad
        std::unordered_map<std::string, std::pair<long long,int>> edadCiudad;

        for (const Persona& p : personas) {
            const int edad = Persona::edad_en_anios(p.getFechaNacimiento());
            auto& e = edadCiudad[p.getCiudadNacimiento()];
            e.first += edad; // suma acumulada de edades
            e.second++;      // conteo de personas
        }

        // Convertir a vector (ciudad, promedio) para poder ordenar
        std::vector<std::pair<std::string,double>> promedios;
        promedios.reserve(edadCiudad.size());
        for (auto& kv : edadCiudad)
            promedios.push_back({kv.first, (double)kv.second.first / kv.second.second});

        // Orden descendente por promedio de edad
        std::sort(promedios.begin(), promedios.end(),
                  [](auto& a, auto& b){ return a.second > b.second; });

        // Escribir CSV
        std::ofstream out("results/edad_promedio_ciudad.csv");
        out << "ciudad,edad_promedio\n";
        for (auto& kv : promedios) out << kv.first << "," << kv.second << "\n";
    }

    // -------------------------
    // Extra 2: Top 5 ciudades con más declarantes
    // -------------------------
    {
        // Contar declarantes por ciudad
        std::unordered_map<std::string,long long> declPorCiudad;
        for (const Persona& p : personas)
            if (p.getDeclaranteRenta()) declPorCiudad[p.getCiudadNacimiento()]++;

        // Pasar a vector para ordenar por cantidad
        std::vector<std::pair<std::string,long long>> lista(declPorCiudad.begin(), declPorCiudad.end());
        std::sort(lista.begin(), lista.end(),
                  [](auto& a, auto& b){ return a.second > b.second; });

        // Escribir solo los 5 primeros
        std::ofstream out("results/top5_declarantes.csv");
        out << "ciudad,declarantes\n";
        for (size_t i=0; i<lista.size() && i<5; ++i)
            out << lista[i].first << "," << lista[i].second << "\n";
    }

    // -------------------------
    // Extra 3: Persona con mayor deuda
    // -------------------------
    {
        // Buscar el máximo de deudas y guardar el índice correspondiente
        double maxDeuda = -1;
        size_t idxMaxDeuda = 0;

        for (size_t i=0; i<personas.size(); ++i) {
            const double d = personas[i].getDeudas();
            if (d > maxDeuda) { maxDeuda = d; idxMaxDeuda = i; }
        }

        // Escribir CSV con la persona de mayor deuda
        const Persona& pmax = personas[idxMaxDeuda];
        std::ofstream out("results/max_deuda.csv");
        out << "id,nombre,ciudad,deuda\n";
        out << pmax.getId() << ","
            << (pmax.getNombre() + std::string(" ") + pmax.getApellido()) << ","
            << pmax.getCiudadNacimiento() << ","
            << maxDeuda << "\n";
    }

    // Mensaje final en consola para confirmar escritura
    std::cout << "✔ CSVs del parcial escritos en ./results/ (clases/valores)\n";
}


// ===================================================
//        Versión con PUNTEROS: genRespuestas_ptr()
// ===================================================
void genRespuestas_ptr(const std::vector<Persona*>& personas) {
    if (personas.empty()) {
        std::cout << "No hay datos (punteros). Genere personas (opción 0) antes de exportar.\n";
        return;
    }

    // --------- Acumuladores principales ----------
    MaxLongevC maxPaisLongev;  // Persona más longeva (todo el país)
    MaxPatC    maxPaisPat;     // Persona con mayor patrimonio (todo el país)

    // Diccionarios (mapas) para almacenar máximos por ciudad
    std::unordered_map<std::string, MaxLongevC> maxLongevXCiudad;
    std::unordered_map<std::string, MaxPatC>    maxPatXCiudad;

    // Arreglo para almacenar el máximo patrimonio por grupo A/B/C
    MaxPatC maxPatGrupo[3]; 

    // Contadores de personas por grupo (A/B/C)
    long long cntGrupo[3] = {0,0,0};

    // --------- Recorrido principal (1 sola pasada) ---------
    for (size_t i=0; i<personas.size(); ++i) {
        const Persona* p = personas[i];

        // Calcular edad y grupo de la persona
        const int  edad = Persona::edad_en_anios(p->getFechaNacimiento());
        const char g    = Persona::grupo_abc_por_id(p->getId());
        const int  gi   = (g=='A'?0:(g=='B'?1:2));
        cntGrupo[gi]++;

        // Actualizar máximo del país (longevidad y patrimonio)
        if (edad > maxPaisLongev.edad) { maxPaisLongev.edad = edad; maxPaisLongev.idx = i; }
        if (p->getPatrimonio() > maxPaisPat.val) { maxPaisPat.val = p->getPatrimonio(); maxPaisPat.idx = i; }

        // Actualizar máximo por ciudad (longevidad y patrimonio)
        auto& mlc = maxLongevXCiudad[p->getCiudadNacimiento()];
        if (edad > mlc.edad) { mlc.edad = edad; mlc.idx = i; }

        auto& mpc = maxPatXCiudad[p->getCiudadNacimiento()];
        if (p->getPatrimonio() > mpc.val) { mpc.val = p->getPatrimonio(); mpc.idx = i; }

        // Actualizar máximo por grupo A/B/C
        if (p->getPatrimonio() > maxPatGrupo[gi].val) {
            maxPatGrupo[gi].val = p->getPatrimonio();
            maxPatGrupo[gi].idx = i;
        }
    }

    // Crear carpeta de resultados
    (void)system("mkdir -p results");

    // -------------------------
    // 1) Longevidad (país + ciudades)
    // -------------------------
    {
        std::ofstream out("results/resumen_longevidad.csv");
        out << "scope,ciudad,id,nombre,edad\n";

        // País
        const Persona* pmaxPais = personas[maxPaisLongev.idx];
        out << "pais,," << pmaxPais->getId() << ","
            << (pmaxPais->getNombre() + " " + pmaxPais->getApellido()) << ","
            << maxPaisLongev.edad << "\n";

        // Ciudades
        for (auto& kv : maxLongevXCiudad) {
            const std::string& ciudad = kv.first;
            const MaxLongevC& mx = kv.second;
            const Persona* pc = personas[mx.idx];
            out << "ciudad," << ciudad << ","
                << pc->getId() << ","
                << (pc->getNombre() + " " + pc->getApellido()) << ","
                << mx.edad << "\n";
        }
    }

    // -------------------------
    // 2) Patrimonio (país + ciudades + grupos)
    // -------------------------
    {
        std::ofstream out("results/resumen_patrimonio.csv");
        out << "tipo,ciudad,grupo,id,nombre,patrimonio\n";

        // País
        const Persona* pmaxPais = personas[maxPaisPat.idx];
        out << "pais,,," << pmaxPais->getId() << ","
            << (pmaxPais->getNombre() + " " + pmaxPais->getApellido()) << ","
            << maxPaisPat.val << "\n";

        // Ciudades
        for (auto& kv : maxPatXCiudad) {
            const std::string& ciudad = kv.first;
            const MaxPatC& mx = kv.second;
            const Persona* pc = personas[mx.idx];
            out << "ciudad," << ciudad << ",," << pc->getId() << ","
                << (pc->getNombre() + " " + pc->getApellido()) << ","
                << mx.val << "\n";
        }

        // Grupos A/B/C
        const char gch[3] = {'A','B','C'};
        for (int k=0; k<3; ++k) {
            if (maxPatGrupo[k].val == -std::numeric_limits<double>::infinity()) continue;
            const Persona* pg = personas[maxPatGrupo[k].idx];
            out << "grupo,," << gch[k] << "," << pg->getId() << ","
                << (pg->getNombre() + " " + pg->getApellido()) << ","
                << maxPatGrupo[k].val << "\n";
        }
    }

    // -------------------------
    // 3) Conteo de personas por grupo A/B/C
    // -------------------------
    {
        std::ofstream out("results/decl_calendario.csv");
        out << "grupo,count\n";
        out << "A," << cntGrupo[0] << "\n";
        out << "B," << cntGrupo[1] << "\n";
        out << "C," << cntGrupo[2] << "\n";
    }

    // -------------------------
    // 3.1) Declarantes: conteo + muestra de hasta 100 personas
    // -------------------------
    {
        long long cntDecl[3] = {0,0,0};
        long long cntNoDecl[3] = {0,0,0};
        int sampleCount[3] = {0,0,0};
        constexpr int N_MUESTRA = 100;

        std::ofstream outConteo("results/decl_conteo_por_grupo.csv");
        outConteo << "grupo,declarante_count,no_declarante_count,total\n";

        std::ofstream outMuestra("results/decl_listado_muestra.csv");
        outMuestra << "id,nombre,ciudad,terminacion,grupo\n";

        for (const Persona* p : personas) {
            const char g  = Persona::grupo_abc_por_id(p->getId());
            const int  gi = (g=='A'?0:(g=='B'?1:2));

            // Extraer terminación (últimos 2 dígitos del ID)
            int dd = 0;
            const std::string& sid = p->getId();
            if (sid.size() >= 2 &&
                std::isdigit((unsigned char)sid[sid.size()-1]) &&
                std::isdigit((unsigned char)sid[sid.size()-2])) {
                dd = (sid[sid.size()-2]-'0')*10 + (sid[sid.size()-1]-'0');
            }

            if (p->getDeclaranteRenta()) {
                cntDecl[gi]++;
                if (sampleCount[gi] < N_MUESTRA) {
                    outMuestra << p->getId() << ","
                               << (p->getNombre() + " " + p->getApellido()) << ","
                               << p->getCiudadNacimiento() << ","
                               << dd << "," << g << "\n";
                    sampleCount[gi]++;
                }
            } else {
                cntNoDecl[gi]++;
            }
        }

        outConteo << "A," << cntDecl[0] << "," << cntNoDecl[0] << "," << (cntDecl[0]+cntNoDecl[0]) << "\n";
        outConteo << "B," << cntDecl[1] << "," << cntNoDecl[1] << "," << (cntDecl[1]+cntNoDecl[1]) << "\n";
        outConteo << "C," << cntDecl[2] << "," << cntNoDecl[2] << "," << (cntDecl[2]+cntNoDecl[2]) << "\n";
    }

    // -------------------------
    // 3.2) Validación de grupo (según ID vs cálculo DIAN)
    // -------------------------
    {
        std::ofstream out("results/decl_validacion.csv");
        out << "id,terminacion,grupo_calculado,ok\n";

        for (const Persona* p : personas) {
            const std::string& sid = p->getId();
            int dd = 0; bool okDigits=false;

            if (sid.size() >= 2 &&
                std::isdigit((unsigned char)sid[sid.size()-1]) &&
                std::isdigit((unsigned char)sid[sid.size()-2])) {
                dd = (sid[sid.size()-2]-'0')*10 + (sid[sid.size()-1]-'0');
                okDigits = true;
            }

            const char gcalc = Persona::grupo_abc_por_id(sid);

            // Verificación manual
            char gcheck = 'A';
            if (okDigits) {
                if (dd < 40) gcheck = 'A';
                else if (dd < 80) gcheck = 'B';
                else gcheck = 'C';
            }

            const bool ok = okDigits && (gcalc == gcheck);
            out << sid << "," << dd << "," << gcalc << "," << (ok ? "1" : "0") << "\n";
        }
    }

    // -------------------------
    // Extra 1: Edad promedio por ciudad
    // -------------------------
    {
        std::unordered_map<std::string, std::pair<long long,int>> edadCiudad;
        for (const Persona* p : personas) {
            const int edad = Persona::edad_en_anios(p->getFechaNacimiento());
            auto& e = edadCiudad[p->getCiudadNacimiento()];
            e.first += edad; e.second++;
        }

        std::vector<std::pair<std::string,double>> promedios;
        promedios.reserve(edadCiudad.size());
        for (auto& kv : edadCiudad)
            promedios.push_back({kv.first, (double)kv.second.first / kv.second.second});

        std::sort(promedios.begin(), promedios.end(),
                  [](auto& a, auto& b){ return a.second > b.second; });

        std::ofstream out("results/edad_promedio_ciudad.csv");
        out << "ciudad,edad_promedio\n";
        for (auto& kv : promedios) out << kv.first << "," << kv.second << "\n";
    }

    // -------------------------
    // Extra 2: Top 5 ciudades con más declarantes
    // -------------------------
    {
        std::unordered_map<std::string,long long> declPorCiudad;
        for (const Persona* p : personas)
            if (p->getDeclaranteRenta()) declPorCiudad[p->getCiudadNacimiento()]++;

        std::vector<std::pair<std::string,long long>> lista(declPorCiudad.begin(), declPorCiudad.end());
        std::sort(lista.begin(), lista.end(),
                  [](auto& a, auto& b){ return a.second > b.second; });

        std::ofstream out("results/top5_declarantes.csv");
        out << "ciudad,declarantes\n";
        for (size_t i=0; i<lista.size() && i<5; ++i)
            out << lista[i].first << "," << lista[i].second << "\n";
    }

    // -------------------------
    // Extra 3: Persona con mayor deuda
    // -------------------------
    {
        double maxDeuda = -1; size_t idxMaxDeuda = 0;
        for (size_t i=0; i<personas.size(); ++i) {
            const double d = personas[i]->getDeudas();
            if (d > maxDeuda) { maxDeuda = d; idxMaxDeuda = i; }
        }

        const Persona* pmax = personas[idxMaxDeuda];
        std::ofstream out("results/max_deuda.csv");
        out << "id,nombre,ciudad,deuda\n";
        out << pmax->getId() << "," << (pmax->getNombre() + " " + pmax->getApellido()) << ","
            << pmax->getCiudadNacimiento() << "," << maxDeuda << "\n";
    }

    // Mensaje final en consola
    std::cout << "✔ CSVs del parcial escritos en ./results/ (clases/punteros)\n";
}