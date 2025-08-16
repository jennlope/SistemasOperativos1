#include <iostream>
#include <vector>
#include <limits> // Para manejo de límites de entrada
#include <memory> // Para std::unique_ptr y std::make_unique
#include "persona.h"
#include "generador.h"
#include "monitor.h" // Nuevo header para monitoreo
#include <unordered_map>
#include <fstream>
#include <algorithm> 

void mostrarMenu() {
    std::cout << "\n\n=== MENÚ PRINCIPAL ===";
    std::cout << "\n0. Crear nuevo conjunto de datos";
    std::cout << "\n1. Mostrar resumen de todas las personas";
    std::cout << "\n2. Mostrar detalle completo por índice";
    std::cout << "\n3. Buscar persona por ID";
    std::cout << "\n4. Mostrar estadísticas de rendimiento";
    std::cout << "\n5. Exportar estadísticas a CSV";
    std::cout << "\n6. Generar respuestas del parcial (CSVs)";
    std::cout << "\n7. Salir";
    std::cout << "\nSeleccione una opción: ";
}

struct MaxLongev { int edad=-1; size_t idx=0; };
struct MaxPat    { double val=-std::numeric_limits<double>::infinity(); size_t idx=0; };

void generar_respuestas_parcial_estructura(const std::vector<Persona>& personas) {
    MaxLongev maxPaisLongev;
    MaxPat    maxPaisPat;
    std::unordered_map<std::string, MaxLongev> maxLongevXCiudad;
    std::unordered_map<std::string, MaxPat>    maxPatXCiudad;
    MaxPat maxPatGrupo[3]; // 0:A 1:B 2:C
    long long cntGrupo[3] = {0,0,0};

    for (size_t i=0;i<personas.size();++i) {
        const auto& p = personas[i]; // struct: acceso directo a campos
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

    system("mkdir -p results");

    // 1) Longevidad
    {
        std::ofstream out("results/resumen_longevidad.csv");
        out << "scope,ciudad,id,nombre,edad\n";
        const auto& pmax = personas[maxPaisLongev.idx];
        out << "pais,," << pmax.id << "," << (pmax.nombre + " " + pmax.apellido) << "," << maxPaisLongev.edad << "\n";
        for (auto& [ciudad, mx] : maxLongevXCiudad) {
            const auto& pc = personas[mx.idx];
            out << "ciudad," << ciudad << "," << pc.id << "," << (pc.nombre + " " + pc.apellido) << "," << mx.edad << "\n";
        }
    }

    // 2) Patrimonio
    {
        std::ofstream out("results/resumen_patrimonio.csv");
        out << "scope,ciudad,grupo,id,nombre,patrimonio\n";
        const auto& pmax = personas[maxPaisPat.idx];
        out << "pais,,," << pmax.id << "," << (pmax.nombre + " " + pmax.apellido) << "," << maxPaisPat.val << "\n";
        for (auto& [ciudad, mx] : maxPatXCiudad) {
            const auto& pc = personas[mx.idx];
            out << "ciudad," << ciudad << ",," << pc.id << "," << (pc.nombre + " " + pc.apellido) << "," << mx.val << "\n";
        }
        const char gch[3] = {'A','B','C'};
        for (int k=0;k<3;++k) {
            if (maxPatGrupo[k].val==-std::numeric_limits<double>::infinity()) continue;
            const auto& pg = personas[maxPatGrupo[k].idx];
            out << "grupo,," << gch[k] << "," << pg.id << "," << (pg.nombre + " " + pg.apellido) << "," << maxPatGrupo[k].val << "\n";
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

    // === 3.1 Listado y conteo de DECLARANTES por calendario A/B/C ===
    struct RowDecl {
        std::string id, nombre, ciudad;
        int terminacion;
        char grupo;
        bool declarante;
    };

    long long cntDecl[3] = {0,0,0};
    long long cntNoDecl[3] = {0,0,0};
    std::vector<RowDecl> muestra; muestra.reserve(300);
    const int N_MUESTRA = 100;
    int porGrupoMuestra[3] = {0,0,0};

    for (const auto& p : personas) {
        char g  = grupo_abc_por_id(p.id);         // helper fuera de clase si así lo definiste
        int gi  = (g=='A'?0:(g=='B'?1:2));
        int dd  = 0;
        if (p.id.size() >= 2 && std::isdigit(p.id[p.id.size()-1]) && std::isdigit(p.id[p.id.size()-2])) {
            dd = (p.id[p.id.size()-2]-'0')*10 + (p.id[p.id.size()-1]-'0');
        }
        bool decl = p.declaranteRenta;

        if (decl) cntDecl[gi]++; else cntNoDecl[gi]++;

        if (decl && porGrupoMuestra[gi] < N_MUESTRA) {
            muestra.push_back(RowDecl{
                p.id,
                p.nombre + std::string(" ") + p.apellido,
                p.ciudadNacimiento,
                dd, g, true
            });
            porGrupoMuestra[gi]++;
        }
    }

    {
        std::ofstream out("results/decl_conteo_por_grupo.csv");
        out << "grupo,declarante_count,no_declarante_count,total\n";
        out << "A," << cntDecl[0] << "," << cntNoDecl[0] << "," << (cntDecl[0]+cntNoDecl[0]) << "\n";
        out << "B," << cntDecl[1] << "," << cntNoDecl[1] << "," << (cntDecl[1]+cntNoDecl[1]) << "\n";
        out << "C," << cntDecl[2] << "," << cntNoDecl[2] << "," << (cntDecl[2]+cntNoDecl[2]) << "\n";
    }

    {
        std::ofstream out("results/decl_listado_muestra.csv");
        out << "id,nombre,ciudad,terminacion,grupo\n";
        for (const auto& r : muestra) {
            out << r.id << "," << r.nombre << "," << r.ciudad << "," << r.terminacion << "," << r.grupo << "\n";
        }
    }

    // === 3.2 Validación por terminación ===
    {
        std::ofstream out("results/decl_validacion.csv");
        out << "id,terminacion,grupo_calculado,ok\n";
        for (const auto& p : personas) {
            int dd = 0;
            bool okDigits = false;
            if (p.id.size() >= 2 && std::isdigit(p.id[p.id.size()-1]) && std::isdigit(p.id[p.id.size()-2])) {
                dd = (p.id[p.id.size()-2]-'0')*10 + (p.id[p.id.size()-1]-'0');
                okDigits = true;
            }
            char gcalc = grupo_abc_por_id(p.id);
            char gcheck = 'A';
            if (okDigits) {
                if (dd < 40) gcheck = 'A';
                else if (dd < 80) gcheck = 'B';
                else gcheck = 'C';
            }
            bool ok = okDigits && (gcalc == gcheck);
            out << p.id << "," << dd << "," << gcalc << "," << (ok ? "1" : "0") << "\n";
        }
    }

        // === Pregunta Adicional 1: Edad promedio por ciudad (orden desc) ===
    {
        std::unordered_map<std::string, std::pair<long long,int>> edadCiudad;
        for (const auto& p : personas) {
            int edad = edad_en_anios(p.fechaNacimiento);
            auto& e = edadCiudad[p.ciudadNacimiento];
            e.first += edad;
            e.second++;
        }
        std::vector<std::pair<std::string,double>> promedios;
        for (auto& kv : edadCiudad) {
            double prom = (double)kv.second.first / kv.second.second;
            promedios.push_back({kv.first,prom});
        }
        std::sort(promedios.begin(), promedios.end(),
                  [](auto&a,auto&b){return a.second > b.second;});
        std::ofstream out("results/edad_promedio_ciudad.csv");
        out << "ciudad,edad_promedio\n";
        for (auto& kv : promedios) {
            out << kv.first << "," << kv.second << "\n";
        }
    }

    // === Pregunta Adicional 2: Top 5 ciudades con más declarantes ===
    {
        std::unordered_map<std::string,long long> declPorCiudad;
        for (const auto& p : personas) {
            if (p.declaranteRenta) {
                declPorCiudad[p.ciudadNacimiento]++;
            }
        }
        std::vector<std::pair<std::string,long long>> lista(declPorCiudad.begin(), declPorCiudad.end());
        std::sort(lista.begin(), lista.end(), [](auto&a,auto&b){return a.second > b.second;});
        std::ofstream out("results/top5_declarantes.csv");
        out << "ciudad,declarantes\n";
        for (size_t i=0; i<lista.size() && i<5; i++) {
            out << lista[i].first << "," << lista[i].second << "\n";
        }
    }

    // === Pregunta Adicional 3: Persona con mayor deuda ===
    {
        double maxDeuda = -1;
        size_t idxMaxDeuda = 0;
        for (size_t i=0;i<personas.size();++i) {
            double deud = personas[i].deudas;
            if (deud > maxDeuda) { maxDeuda = deud; idxMaxDeuda = i; }
        }
        const auto& pmax = personas[idxMaxDeuda];
        std::ofstream out("results/max_deuda.csv");
        out << "id,nombre,ciudad,deuda\n";
        out << pmax.id << ","
            << (pmax.nombre + " " + pmax.apellido) << ","
            << pmax.ciudadNacimiento << ","
            << maxDeuda << "\n";
    }

    std::cout << "✔ CSVs en ./results/: resumen_longevidad.csv, resumen_patrimonio.csv, decl_calendario.csv\n";
}


int main() {
    srand(time(nullptr));
    
    // Usar unique_ptr para manejar la colección de personas
    std::unique_ptr<std::vector<Persona>> personas = nullptr;
    Monitor monitor;
    
    int opcion;
    do {
        mostrarMenu();
        std::cin >> opcion;
        
        size_t tam = 0;
        int indice;
        std::string idBusqueda;
        
        // Iniciar medición de tiempo y memoria para esta operación
        monitor.iniciar_tiempo();
        long memoria_inicio = monitor.obtener_memoria();
        
        switch(opcion) {
            case 0: {
                int n;
                std::cout << "\nIngrese el número de personas a generar: ";
                std::cin >> n;
                
                if (n <= 0) {
                    std::cout << "Error: Debe generar al menos 1 persona\n";
                    break;
                }
                
                // Generar el nuevo conjunto de datos
                personas = std::make_unique<std::vector<Persona>>(generarColeccion(n));
                tam = personas->size();
                
                double tiempo_gen = monitor.detener_tiempo();
                long memoria_gen = monitor.obtener_memoria() - memoria_inicio;
                
                std::cout << "Generadas " << tam << " personas en " 
                          << tiempo_gen << " ms, Memoria: " << memoria_gen << " KB\n";
                
                monitor.registrar("Crear datos", tiempo_gen, memoria_gen);
                break;
            }
                
            case 1: {
                if (!personas || personas->empty()) {
                    std::cout << "\nNo hay datos disponibles. Use opción 0 primero.\n";
                    break;
                }
                
                tam = personas->size();
                std::cout << "\n=== RESUMEN DE PERSONAS (" << tam << ") ===\n";
                for(size_t i = 0; i < tam; ++i) {
                    std::cout << i << ". ";
                    (*personas)[i].mostrarResumen();
                    std::cout << "\n";
                }
                
                double tiempo_mostrar = monitor.detener_tiempo();
                long memoria_mostrar = monitor.obtener_memoria() - memoria_inicio;
                monitor.registrar("Mostrar resumen", tiempo_mostrar, memoria_mostrar);
                break;
            }
                
            case 2: {
                if (!personas || personas->empty()) {
                    std::cout << "\nNo hay datos disponibles. Use opción 0 primero.\n";
                    break;
                }
                
                tam = personas->size();
                std::cout << "\nIngrese el índice (0-" << tam-1 << "): ";
                if(std::cin >> indice) {
                    if(indice >= 0 && static_cast<size_t>(indice) < tam) {
                        (*personas)[indice].mostrar();
                    } else {
                        std::cout << "Índice fuera de rango!\n";
                    }
                } else {
                    std::cout << "Entrada inválida!\n";
                    std::cin.clear();
                    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                }
                
                double tiempo_detalle = monitor.detener_tiempo();
                long memoria_detalle = monitor.obtener_memoria() - memoria_inicio;
                monitor.registrar("Mostrar detalle", tiempo_detalle, memoria_detalle);
                break;
            }
                
            case 3: {
                if (!personas || personas->empty()) {
                    std::cout << "\nNo hay datos disponibles. Use opción 0 primero.\n";
                    break;
                }
                
                std::cout << "\nIngrese el ID a buscar: ";
                std::cin >> idBusqueda;
                
                if(const Persona* encontrada = buscarPorID(*personas, idBusqueda)) {
                    encontrada->mostrar();
                } else {
                    std::cout << "No se encontró persona con ID " << idBusqueda << "\n";
                }
                
                double tiempo_busqueda = monitor.detener_tiempo();
                long memoria_busqueda = monitor.obtener_memoria() - memoria_inicio;
                monitor.registrar("Buscar por ID", tiempo_busqueda, memoria_busqueda);
                break;
            }
                
            case 4:
                monitor.mostrar_resumen();
                break;
                
            case 5:
                monitor.exportar_csv();
                break;
                
            case 6: {
                if (!personas || personas->empty()) {
                    std::cout << "\nNo hay datos disponibles. Use opción 0 primero.\n";
                    break;
                }
                generar_respuestas_parcial_estructura(*personas);
                double tiempo = monitor.detener_tiempo();
                long memoria  = monitor.obtener_memoria() - memoria_inicio;
                monitor.registrar("Parcial CSVs (estructura)", tiempo, memoria);
                break;
            }
            case 7:
                std::cout << "Saliendo...\n";
                break;
                
            default:
                std::cout << "Opción inválida!\n";
        }
        
        // Mostrar estadísticas para las operaciones principales
        if (opcion >= 0 && opcion <= 6) {
            double tiempo = monitor.detener_tiempo();
            long memoria = monitor.obtener_memoria() - memoria_inicio;
            monitor.mostrar_estadistica("Opción " + std::to_string(opcion), tiempo, memoria);
        }
        
    } while(opcion != 7);
    
    return 0;
}