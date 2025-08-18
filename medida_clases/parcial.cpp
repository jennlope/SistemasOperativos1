#include "parcial.h"
#include "persona.h"   // getters y helpers estáticos (edad_en_anios, grupo_abc_por_id)
#include <vector>
#include <string>
#include <unordered_map>
#include <fstream>
#include <limits>
#include <algorithm>
#include <cctype>
#include <cstdlib>     // system

// NOTA: usamos (void)system("mkdir -p results") para crear la carpeta results sin dependencias.

void genRespuestas(const std::vector<Persona>& personas) {
    if (personas.empty()) {
        std::cout << "No hay datos. Genere personas (opción 0) antes de exportar.\n";
        return;
    }

    // ===== Acumuladores principales (una pasada) =====
    struct MaxLongevC { int edad=-1; size_t idx=0; };
    struct MaxPatC    { double val=-std::numeric_limits<double>::infinity(); size_t idx=0; };

    MaxLongevC maxPaisLongev;
    MaxPatC    maxPaisPat;
    std::unordered_map<std::string, MaxLongevC> maxLongevXCiudad;
    std::unordered_map<std::string, MaxPatC>    maxPatXCiudad;
    MaxPatC maxPatGrupo[3]; // 0:A 1:B 2:C
    long long cntGrupo[3] = {0,0,0};

    for (size_t i=0;i<personas.size();++i) {
        const Persona& p = personas[i];
        const int  edad = Persona::edad_en_anios(p.getFechaNacimiento());
        const char g    = Persona::grupo_abc_por_id(p.getId());
        const int  gi   = (g=='A'?0: (g=='B'?1:2));
        cntGrupo[gi]++;

        if (edad > maxPaisLongev.edad) { maxPaisLongev.edad = edad; maxPaisLongev.idx = i; }

        auto& mlc = maxLongevXCiudad[p.getCiudadNacimiento()];
        if (edad > mlc.edad) { mlc.edad = edad; mlc.idx = i; }

        if (p.getPatrimonio() > maxPaisPat.val) { maxPaisPat.val = p.getPatrimonio(); maxPaisPat.idx = i; }

        auto& mpc = maxPatXCiudad[p.getCiudadNacimiento()];
        if (p.getPatrimonio() > mpc.val) { mpc.val = p.getPatrimonio(); mpc.idx = i; }

        if (p.getPatrimonio() > maxPatGrupo[gi].val) { maxPatGrupo[gi].val = p.getPatrimonio(); maxPatGrupo[gi].idx = i; }
    }

    // Crear carpeta results
    (void)system("mkdir -p results");

    // 1) Longevidad
    {
        std::ofstream out("results/resumen_longevidad.csv");
        out << "scope,ciudad,id,nombre,edad\n";
        const Persona& pmax = personas[maxPaisLongev.idx];
        out << "pais,," << pmax.getId() << "," << (pmax.getNombre() + std::string(" ") + pmax.getApellido()) << "," << maxPaisLongev.edad << "\n";
        for (auto& kv : maxLongevXCiudad) {
            const std::string& ciudad = kv.first;
            const auto& mx = kv.second;
            const Persona& pc = personas[mx.idx];
            out << "ciudad," << ciudad << "," << pc.getId() << "," << (pc.getNombre() + std::string(" ") + pc.getApellido()) << "," << mx.edad << "\n";
        }
    }

    // 2) Patrimonio
    {
        std::ofstream out("results/resumen_patrimonio.csv");
        out << "scope,ciudad,grupo,id,nombre,patrimonio\n";
        const Persona& pmax = personas[maxPaisPat.idx];
        out << "pais,,," << pmax.getId() << "," << (pmax.getNombre() + std::string(" ") + pmax.getApellido()) << "," << maxPaisPat.val << "\n";
        for (auto& kv : maxPatXCiudad) {
            const std::string& ciudad = kv.first;
            const auto& mx = kv.second;
            const Persona& pc = personas[mx.idx];
            out << "ciudad," << ciudad << ",," << pc.getId() << "," << (pc.getNombre() + std::string(" ") + pc.getApellido()) << "," << mx.val << "\n";
        }
        const char gch[3] = {'A','B','C'};
        for (int k=0;k<3;++k) {
            if (maxPatGrupo[k].val == -std::numeric_limits<double>::infinity()) continue;
            const Persona& pg = personas[maxPatGrupo[k].idx];
            out << "grupo,," << gch[k] << "," << pg.getId() << "," << (pg.getNombre() + std::string(" ") + pg.getApellido()) << "," << maxPatGrupo[k].val << "\n";
        }
    }

    // 3) Conteo por calendario (todas las personas)
    {
        std::ofstream out("results/decl_calendario.csv");
        out << "grupo,count\n";
        out << "A," << cntGrupo[0] << "\n";
        out << "B," << cntGrupo[1] << "\n";
        out << "C," << cntGrupo[2] << "\n";
    }

    // 3.1 Declarantes: conteo + listado muestra
    {
        long long cntDecl[3] = {0,0,0};
        long long cntNoDecl[3] = {0,0,0};
        int sampleCount[3] = {0,0,0};
        const int N_MUESTRA = 100;

        std::ofstream outConteo("results/decl_conteo_por_grupo.csv");
        outConteo << "grupo,declarante_count,no_declarante_count,total\n";

        std::ofstream outMuestra("results/decl_listado_muestra.csv");
        outMuestra << "id,nombre,ciudad,terminacion,grupo\n";

        for (const Persona& p : personas) {
            char g  = Persona::grupo_abc_por_id(p.getId());
            int gi  = (g=='A'?0:(g=='B'?1:2));

            int dd = 0;
            const std::string& sid = p.getId();
            if (sid.size() >= 2 && std::isdigit(static_cast<unsigned char>(sid[sid.size()-1])) &&
                                   std::isdigit(static_cast<unsigned char>(sid[sid.size()-2]))) {
                dd = (sid[sid.size()-2]-'0')*10 + (sid[sid.size()-1]-'0');
            }

            bool decl = p.getDeclaranteRenta();
            if (decl) {
                cntDecl[gi]++;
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

        outConteo << "A," << cntDecl[0] << "," << cntNoDecl[0] << "," << (cntDecl[0]+cntNoDecl[0]) << "\n";
        outConteo << "B," << cntDecl[1] << "," << cntNoDecl[1] << "," << (cntDecl[1]+cntNoDecl[1]) << "\n";
        outConteo << "C," << cntDecl[2] << "," << cntNoDecl[2] << "," << (cntDecl[2]+cntNoDecl[2]) << "\n";
    }

    // 3.2 Validación por terminación
    {
        std::ofstream out("results/decl_validacion.csv");
        out << "id,terminacion,grupo_calculado,ok\n";
        for (const Persona& p : personas) {
            const std::string& sid = p.getId();
            int dd = 0; bool okDigits = false;
            if (sid.size() >= 2 && std::isdigit(static_cast<unsigned char>(sid[sid.size()-1])) &&
                                   std::isdigit(static_cast<unsigned char>(sid[sid.size()-2]))) {
                dd = (sid[sid.size()-2]-'0')*10 + (sid[sid.size()-1]-'0');
                okDigits = true;
            }
            char gcalc = Persona::grupo_abc_por_id(sid);
            char gcheck = 'A';
            if (okDigits) {
                if (dd < 40) gcheck = 'A';
                else if (dd < 80) gcheck = 'B';
                else gcheck = 'C';
            }
            bool ok = okDigits && (gcalc == gcheck);
            out << sid << "," << dd << "," << gcalc << "," << (ok ? "1" : "0") << "\n";
        }
    }

    // === Pregunta extra 1: Edad promedio por ciudad (desc) ===
    {
        std::unordered_map<std::string, std::pair<long long,int>> edadCiudad;
        for (const auto& p : personas) {
            int edad = Persona::edad_en_anios(p.getFechaNacimiento());
            auto& e = edadCiudad[p.getCiudadNacimiento()];
            e.first += edad; e.second++;
        }
        std::vector<std::pair<std::string,double>> promedios;
        promedios.reserve(edadCiudad.size());
        for (auto& kv : edadCiudad) {
            promedios.push_back({kv.first, (double)kv.second.first / kv.second.second});
        }
        std::sort(promedios.begin(), promedios.end(), [](auto&a,auto&b){return a.second > b.second;});
        std::ofstream out("results/edad_promedio_ciudad.csv");
        out << "ciudad,edad_promedio\n";
        for (auto& kv : promedios) out << kv.first << "," << kv.second << "\n";
    }

    // === Pregunta extra 2: Top 5 ciudades con más declarantes ===
    {
        std::unordered_map<std::string,long long> declPorCiudad;
        for (const auto& p : personas) if (p.getDeclaranteRenta()) declPorCiudad[p.getCiudadNacimiento()]++;
        std::vector<std::pair<std::string,long long>> lista(declPorCiudad.begin(), declPorCiudad.end());
        std::sort(lista.begin(), lista.end(), [](auto&a,auto&b){return a.second > b.second;});
        std::ofstream out("results/top5_declarantes.csv");
        out << "ciudad,declarantes\n";
        for (size_t i=0; i<lista.size() && i<5; i++) out << lista[i].first << "," << lista[i].second << "\n";
    }

    // === Pregunta extra 3: Persona con mayor deuda ===
    {
        double maxDeuda = -1; size_t idxMaxDeuda = 0;
        for (size_t i=0;i<personas.size();++i) {
            double d = personas[i].getDeudas();
            if (d > maxDeuda) { maxDeuda = d; idxMaxDeuda = i; }
        }
        const auto& pmax = personas[idxMaxDeuda];
        std::ofstream out("results/max_deuda.csv");
        out << "id,nombre,ciudad,deuda\n";
        out << pmax.getId() << ","
            << (pmax.getNombre() + std::string(" ") + pmax.getApellido()) << ","
            << pmax.getCiudadNacimiento() << ","
            << maxDeuda << "\n";
    }

    std::cout << "✔ CSVs del parcial escritos en ./results/\n";
}

void genRespuestas_ptr(const std::vector<Persona*>& personas) {
    if (personas.empty()) {
        std::cout << "No hay datos. Genere personas (opción 0) antes de exportar.\n";
        return;
    }

    struct MaxLongevC { int edad=-1; size_t idx=0; };
    struct MaxPatC    { double val=-std::numeric_limits<double>::infinity(); size_t idx=0; };

    MaxLongevC maxPaisLongev;
    MaxPatC    maxPaisPat;
    std::unordered_map<std::string, MaxLongevC> maxLongevXCiudad;
    std::unordered_map<std::string, MaxPatC>    maxPatXCiudad;
    MaxPatC maxPatGrupo[3]; // 0:A 1:B 2:C
    long long cntGrupo[3] = {0,0,0};

    // ===== Pasada única para acumular todo lo base =====
    for (size_t i=0;i<personas.size();++i) {
        const Persona* p = personas[i];
        const int  edad = Persona::edad_en_anios(p->getFechaNacimiento());
        const char g    = Persona::grupo_abc_por_id(p->getId());
        const int  gi   = (g=='A'?0: (g=='B'?1:2));
        cntGrupo[gi]++;

        if (edad > maxPaisLongev.edad) { maxPaisLongev.edad = edad; maxPaisLongev.idx = i; }

        auto& mlc = maxLongevXCiudad[p->getCiudadNacimiento()];
        if (edad > mlc.edad) { mlc.edad = edad; mlc.idx = i; }

        if (p->getPatrimonio() > maxPaisPat.val) { maxPaisPat.val = p->getPatrimonio(); maxPaisPat.idx = i; }

        auto& mpc = maxPatXCiudad[p->getCiudadNacimiento()];
        if (p->getPatrimonio() > mpc.val) { mpc.val = p->getPatrimonio(); mpc.idx = i; }

        if (p->getPatrimonio() > maxPatGrupo[gi].val) { maxPatGrupo[gi].val = p->getPatrimonio(); maxPatGrupo[gi].idx = i; }
    }

    (void)system("mkdir -p results");

    // 1) Longevidad
    {
        std::ofstream out("results/resumen_longevidad.csv");
        out << "scope,ciudad,id,nombre,edad\n";
        const Persona* pmax = personas[maxPaisLongev.idx];
        out << "pais,," << pmax->getId() << "," << (pmax->getNombre() + std::string(" ") + pmax->getApellido()) << "," << maxPaisLongev.edad << "\n";
        for (auto& kv : maxLongevXCiudad) {
            const std::string& ciudad = kv.first;
            const auto& mx = kv.second;
            const Persona* pc = personas[mx.idx];
            out << "ciudad," << ciudad << "," << pc->getId() << "," << (pc->getNombre() + std::string(" ") + pc->getApellido()) << "," << mx.edad << "\n";
        }
    }

    // 2) Patrimonio
    {
        std::ofstream out("results/resumen_patrimonio.csv");
        out << "scope,ciudad,grupo,id,nombre,patrimonio\n";
        const Persona* pmax = personas[maxPaisPat.idx];
        out << "pais,,," << pmax->getId() << "," << (pmax->getNombre() + std::string(" ") + pmax->getApellido()) << "," << maxPaisPat.val << "\n";
        for (auto& kv : maxPatXCiudad) {
            const std::string& ciudad = kv.first;
            const auto& mx = kv.second;
            const Persona* pc = personas[mx.idx];
            out << "ciudad," << ciudad << ",," << pc->getId() << "," << (pc->getNombre() + std::string(" ") + pc->getApellido()) << "," << mx.val << "\n";
        }
        const char gch[3] = {'A','B','C'};
        for (int k=0;k<3;++k) {
            if (maxPatGrupo[k].val == -std::numeric_limits<double>::infinity()) continue;
            const Persona* pg = personas[maxPatGrupo[k].idx];
            out << "grupo,," << gch[k] << "," << pg->getId() << "," << (pg->getNombre() + std::string(" ") + pg->getApellido()) << "," << maxPatGrupo[k].val << "\n";
        }
    }

    // 3) Conteo por calendario (todas las personas)
    {
        std::ofstream out("results/decl_calendario.csv");
        out << "grupo,count\n";
        out << "A," << cntGrupo[0] << "\n";
        out << "B," << cntGrupo[1] << "\n";
        out << "C," << cntGrupo[2] << "\n";
    }

    // 3.1 Declarantes: conteo + muestra
    {
        long long cntDecl[3] = {0,0,0};
        long long cntNoDecl[3] = {0,0,0};
        int sampleCount[3] = {0,0,0};
        const int N_MUESTRA = 100;

        std::ofstream outConteo("results/decl_conteo_por_grupo.csv");
        outConteo << "grupo,declarante_count,no_declarante_count,total\n";

        std::ofstream outMuestra("results/decl_listado_muestra.csv");
        outMuestra << "id,nombre,ciudad,terminacion,grupo\n";

        for (const Persona* p : personas) {
            const char g  = Persona::grupo_abc_por_id(p->getId());
            const int  gi = (g=='A'?0:(g=='B'?1:2));

            int dd = 0;
            const std::string& sid = p->getId();
            if (sid.size() >= 2 && std::isdigit(static_cast<unsigned char>(sid[sid.size()-1])) &&
                                   std::isdigit(static_cast<unsigned char>(sid[sid.size()-2]))) {
                dd = (sid[sid.size()-2]-'0')*10 + (sid[sid.size()-1]-'0');
            }

            const bool decl = p->getDeclaranteRenta();
            if (decl) {
                cntDecl[gi]++;
                if (sampleCount[gi] < N_MUESTRA) {
                    outMuestra << p->getId() << ","
                               << (p->getNombre() + std::string(" ") + p->getApellido()) << ","
                               << p->getCiudadNacimiento() << ","
                               << dd << ","
                               << g << "\n";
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

    // 3.2 Validación por terminación
    {
        std::ofstream out("results/decl_validacion.csv");
        out << "id,terminacion,grupo_calculado,ok\n";
        for (const Persona* p : personas) {
            const std::string& sid = p->getId();
            int dd = 0; bool okDigits = false;
            if (sid.size() >= 2 && std::isdigit(static_cast<unsigned char>(sid[sid.size()-1])) &&
                                   std::isdigit(static_cast<unsigned char>(sid[sid.size()-2]))) {
                dd = (sid[sid.size()-2]-'0')*10 + (sid[sid.size()-1]-'0');
                okDigits = true;
            }
            const char gcalc = Persona::grupo_abc_por_id(sid);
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

    // Extra 1: Edad promedio por ciudad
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
        std::sort(promedios.begin(), promedios.end(), [](auto&a,auto&b){return a.second > b.second;});
        std::ofstream out("results/edad_promedio_ciudad.csv");
        out << "ciudad,edad_promedio\n";
        for (auto& kv : promedios) out << kv.first << "," << kv.second << "\n";
    }

    // Extra 2: Top 5 ciudades con más declarantes
    {
        std::unordered_map<std::string,long long> declPorCiudad;
        for (const Persona* p : personas) if (p->getDeclaranteRenta()) declPorCiudad[p->getCiudadNacimiento()]++;
        std::vector<std::pair<std::string,long long>> lista(declPorCiudad.begin(), declPorCiudad.end());
        std::sort(lista.begin(), lista.end(), [](auto&a,auto&b){return a.second > b.second;});
        std::ofstream out("results/top5_declarantes.csv");
        out << "ciudad,declarantes\n";
        for (size_t i=0; i<lista.size() && i<5; i++) out << lista[i].first << "," << lista[i].second << "\n";
    }

    // Extra 3: Persona con mayor deuda
    {
        double maxDeuda = -1; size_t idxMaxDeuda = 0;
        for (size_t i=0;i<personas.size();++i) {
            double d = personas[i]->getDeudas();
            if (d > maxDeuda) { maxDeuda = d; idxMaxDeuda = i; }
        }
        const Persona* pmax = personas[idxMaxDeuda];
        std::ofstream out("results/max_deuda.csv");
        out << "id,nombre,ciudad,deuda\n";
        out << pmax->getId() << ","
            << (pmax->getNombre() + std::string(" ") + pmax->getApellido()) << ","
            << pmax->getCiudadNacimiento() << ","
            << maxDeuda << "\n";
    }

    std::cout << "✔ CSVs del parcial escritos en ./results/ (modo punteros)\n";
}