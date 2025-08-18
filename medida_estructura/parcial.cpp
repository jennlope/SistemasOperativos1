#include "parcial.h"
#include "persona.h"   // campos públicos + helpers libres (edad_en_anios, grupo_abc_por_id)
#include <vector>
#include <string>
#include <unordered_map>
#include <fstream>
#include <limits>
#include <algorithm>
#include <cctype>
#include <cstdlib>     // system
#include <iostream>

void genRespuestas(const std::vector<Persona>& personas) {
    if (personas.empty()) {
        std::cout << "No hay datos. Genere personas (opción 0) antes de exportar.\n";
        return;
    }

    struct MaxLongev { int edad=-1; size_t idx=0; };
    struct MaxPat    { double val=-std::numeric_limits<double>::infinity(); size_t idx=0; };

    MaxLongev maxPaisLongev;
    MaxPat    maxPaisPat;
    std::unordered_map<std::string, MaxLongev> maxLongevXCiudad;
    std::unordered_map<std::string, MaxPat>    maxPatXCiudad;
    MaxPat maxPatGrupo[3]; // 0:A 1:B 2:C
    long long cntGrupo[3] = {0,0,0};

    for (size_t i=0;i<personas.size();++i) {
        const auto& p = personas[i];
        int  edad = edad_en_anios(p.fechaNacimiento);
        char g    = grupo_abc_por_id(p.id);
        int  gi   = (g=='A'?0: (g=='B'?1:2));
        cntGrupo[gi]++;

        if (edad > maxPaisLongev.edad) maxPaisLongev = {edad, i};

        auto& mlc = maxLongevXCiudad[p.ciudadNacimiento];
        if (edad > mlc.edad) mlc = {edad, i};

        if (p.patrimonio > maxPaisPat.val) maxPaisPat = {p.patrimonio, i};

        auto& mpc = maxPatXCiudad[p.ciudadNacimiento];
        if (p.patrimonio > mpc.val) mpc = {p.patrimonio, i};

        if (p.patrimonio > maxPatGrupo[gi].val) maxPatGrupo[gi] = {p.patrimonio, i};
    }

    (void)system("mkdir -p results");

    // 1) Longevidad
    {
        std::ofstream out("results/resumen_longevidad.csv");
        out << "scope,ciudad,id,nombre,edad\n";
        const auto& pmax = personas[maxPaisLongev.idx];
        out << "pais,," << pmax.id << "," << (pmax.nombre + std::string(" ") + pmax.apellido) << "," << maxPaisLongev.edad << "\n";
        for (auto& kv : maxLongevXCiudad) {
            const std::string& ciudad = kv.first;
            const auto& mx = kv.second;
            const auto& pc = personas[mx.idx];
            out << "ciudad," << ciudad << "," << pc.id << "," << (pc.nombre + std::string(" ") + pc.apellido) << "," << mx.edad << "\n";
        }
    }

    // 2) Patrimonio
    {
        std::ofstream out("results/resumen_patrimonio.csv");
        out << "scope,ciudad,grupo,id,nombre,patrimonio\n";
        const auto& pmax = personas[maxPaisPat.idx];
        out << "pais,,," << pmax.id << "," << (pmax.nombre + std::string(" ") + pmax.apellido) << "," << maxPaisPat.val << "\n";
        for (auto& kv : maxPatXCiudad) {
            const std::string& ciudad = kv.first;
            const auto& mx = kv.second;
            const auto& pc = personas[mx.idx];
            out << "ciudad," << ciudad << ",," << pc.id << "," << (pc.nombre + std::string(" ") + pc.apellido) << "," << mx.val << "\n";
        }
        const char gch[3] = {'A','B','C'};
        for (int k=0;k<3;++k) {
            if (maxPatGrupo[k].val == -std::numeric_limits<double>::infinity()) continue;
            const auto& pg = personas[maxPatGrupo[k].idx];
            out << "grupo,," << gch[k] << "," << pg.id << "," << (pg.nombre + std::string(" ") + pg.apellido) << "," << maxPatGrupo[k].val << "\n";
        }
    }

    // 3) Conteo por calendario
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

        for (const auto& p : personas) {
            char g  = grupo_abc_por_id(p.id);
            int gi  = (g=='A'?0:(g=='B'?1:2));
            int dd  = 0;
            if (p.id.size() >= 2 && std::isdigit(static_cast<unsigned char>(p.id[p.id.size()-1])) &&
                                   std::isdigit(static_cast<unsigned char>(p.id[p.id.size()-2]))) {
                dd = (p.id[p.id.size()-2]-'0')*10 + (p.id[p.id.size()-1]-'0');
            }

            bool decl = p.declaranteRenta;
            if (decl) {
                cntDecl[gi]++;
                if (sampleCount[gi] < N_MUESTRA) {
                    outMuestra << p.id << ","
                               << (p.nombre + std::string(" ") + p.apellido) << ","
                               << p.ciudadNacimiento << ","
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
        for (const auto& p : personas) {
            int dd = 0; bool okDigits=false;
            if (p.id.size() >= 2 && std::isdigit(static_cast<unsigned char>(p.id[p.id.size()-1])) &&
                                   std::isdigit(static_cast<unsigned char>(p.id[p.id.size()-2]))) {
                dd = (p.id[p.id.size()-2]-'0')*10 + (p.id[p.id.size()-1]-'0');
                okDigits = true;
            }
            char gcalc = grupo_abc_por_id(p.id);
            char gcheck = 'A';
            if (okDigits) { if (dd < 40) gcheck = 'A'; else if (dd < 80) gcheck = 'B'; else gcheck = 'C'; }
            bool ok = okDigits && (gcalc == gcheck);
            out << p.id << "," << dd << "," << gcalc << "," << (ok ? "1" : "0") << "\n";
        }
    }

    // Extra 1: Edad promedio por ciudad
    {
        std::unordered_map<std::string, std::pair<long long,int>> edadCiudad;
        for (const auto& p : personas) {
            int edad = edad_en_anios(p.fechaNacimiento);
            auto& e = edadCiudad[p.ciudadNacimiento];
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
        for (const auto& p : personas) if (p.declaranteRenta) declPorCiudad[p.ciudadNacimiento]++;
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
            double d = personas[i].deudas;
            if (d > maxDeuda) { maxDeuda = d; idxMaxDeuda = i; }
        }
        const auto& pmax = personas[idxMaxDeuda];
        std::ofstream out("results/max_deuda.csv");
        out << "id,nombre,ciudad,deuda\n";
        out << pmax.id << "," << (pmax.nombre + std::string(" ") + pmax.apellido) << ","
            << pmax.ciudadNacimiento << "," << maxDeuda << "\n";
    }

    std::cout << "✔ CSVs del parcial escritos en ./results/\n";
}

void genRespuestas_ptr(const std::vector<Persona*>& personas) {
    if (personas.empty()) {
        std::cout << "No hay datos. Genere personas (opción 0) antes de exportar.\n";
        return;
    }

    struct MaxLongev { int edad=-1; size_t idx=0; };
    struct MaxPat    { double val=-std::numeric_limits<double>::infinity(); size_t idx=0; };

    MaxLongev maxPaisLongev;
    MaxPat    maxPaisPat;
    std::unordered_map<std::string, MaxLongev> maxLongevXCiudad;
    std::unordered_map<std::string, MaxPat>    maxPatXCiudad;
    MaxPat maxPatGrupo[3]; // 0:A 1:B 2:C
    long long cntGrupo[3] = {0,0,0};

    for (size_t i=0;i<personas.size();++i) {
        const Persona* p = personas[i];
        int  edad = edad_en_anios(p->fechaNacimiento);
        char g    = grupo_abc_por_id(p->id);
        int  gi   = (g=='A'?0: (g=='B'?1:2));
        cntGrupo[gi]++;

        if (edad > maxPaisLongev.edad) maxPaisLongev = {edad, i};

        auto& mlc = maxLongevXCiudad[p->ciudadNacimiento];
        if (edad > mlc.edad) mlc = {edad, i};

        if (p->patrimonio > maxPaisPat.val) maxPaisPat = {p->patrimonio, i};

        auto& mpc = maxPatXCiudad[p->ciudadNacimiento];
        if (p->patrimonio > mpc.val) mpc = {p->patrimonio, i};

        if (p->patrimonio > maxPatGrupo[gi].val) maxPatGrupo[gi] = {p->patrimonio, i};
    }

    (void)system("mkdir -p results");

    // 1) Longevidad
    {
        std::ofstream out("results/resumen_longevidad.csv");
        out << "scope,ciudad,id,nombre,edad\n";
        const auto* pmax = personas[maxPaisLongev.idx];
        out << "pais,," << pmax->id << "," << (pmax->nombre + " " + pmax->apellido) << "," << maxPaisLongev.edad << "\n";
        for (auto& kv : maxLongevXCiudad) {
            const std::string& ciudad = kv.first;
            const auto& mx = kv.second;
            const auto* pc = personas[mx.idx];
            out << "ciudad," << ciudad << "," << pc->id << "," << (pc->nombre + " " + pc->apellido) << "," << mx.edad << "\n";
        }
    }

    // 2) Patrimonio
    {
        std::ofstream out("results/resumen_patrimonio.csv");
        out << "scope,ciudad,grupo,id,nombre,patrimonio\n";
        const auto* pmax = personas[maxPaisPat.idx];
        out << "pais,,," << pmax->id << "," << (pmax->nombre + " " + pmax->apellido) << "," << maxPaisPat.val << "\n";
        for (auto& kv : maxPatXCiudad) {
            const std::string& ciudad = kv.first;
            const auto& mx = kv.second;
            const auto* pc = personas[mx.idx];
            out << "ciudad," << ciudad << ",," << pc->id << "," << (pc->nombre + " " + pc->apellido) << "," << mx.val << "\n";
        }
        const char gch[3] = {'A','B','C'};
        for (int k=0;k<3;++k) {
            if (maxPatGrupo[k].val == -std::numeric_limits<double>::infinity()) continue;
            const auto* pg = personas[maxPatGrupo[k].idx];
            out << "grupo,," << gch[k] << "," << pg->id << "," << (pg->nombre + " " + pg->apellido) << "," << maxPatGrupo[k].val << "\n";
        }
    }

    // 3) Conteo por calendario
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

        for (const auto* p : personas) {
            char g  = grupo_abc_por_id(p->id);
            int gi  = (g=='A'?0:(g=='B'?1:2));
            int dd  = 0;
            if (p->id.size() >= 2 && std::isdigit(static_cast<unsigned char>(p->id[p->id.size()-1])) &&
                                   std::isdigit(static_cast<unsigned char>(p->id[p->id.size()-2]))) {
                dd = (p->id[p->id.size()-2]-'0')*10 + (p->id[p->id.size()-1]-'0');
            }

            bool decl = p->declaranteRenta;
            if (decl) {
                cntDecl[gi]++;
                if (sampleCount[gi] < N_MUESTRA) {
                    outMuestra << p->id << ","
                               << (p->nombre + " " + p->apellido) << ","
                               << p->ciudadNacimiento << ","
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
        for (const auto* p : personas) {
            int dd = 0; bool okDigits=false;
            if (p->id.size() >= 2 && std::isdigit(static_cast<unsigned char>(p->id[p->id.size()-1])) &&
                                   std::isdigit(static_cast<unsigned char>(p->id[p->id.size()-2]))) {
                dd = (p->id[p->id.size()-2]-'0')*10 + (p->id[p->id.size()-1]-'0');
                okDigits = true;
            }
            char gcalc = grupo_abc_por_id(p->id);
            char gcheck = 'A';
            if (okDigits) { if (dd < 40) gcheck = 'A'; else if (dd < 80) gcheck = 'B'; else gcheck = 'C'; }
            bool ok = okDigits && (gcalc == gcheck);
            out << p->id << "," << dd << "," << gcalc << "," << (ok ? "1" : "0") << "\n";
        }
    }

    // Extra 1: Edad promedio por ciudad
    {
        std::unordered_map<std::string, std::pair<long long,int>> edadCiudad;
        for (const auto* p : personas) {
            int edad = edad_en_anios(p->fechaNacimiento);
            auto& e = edadCiudad[p->ciudadNacimiento];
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
        for (const auto* p : personas) if (p->declaranteRenta) declPorCiudad[p->ciudadNacimiento]++;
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
            double d = personas[i]->deudas;
            if (d > maxDeuda) { maxDeuda = d; idxMaxDeuda = i; }
        }
        const auto* pmax = personas[idxMaxDeuda];
        std::ofstream out("results/max_deuda.csv");
        out << "id,nombre,ciudad,deuda\n";
        out << pmax->id << "," << (pmax->nombre + " " + pmax->apellido) << ","
            << pmax->ciudadNacimiento << "," << maxDeuda << "\n";
    }

    std::cout << "✔ CSVs del parcial escritos en ./results/\n";
}