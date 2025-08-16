#include <iostream>
#include <vector>
#include <limits>
#include <memory>
#include "persona.h"
#include "generador.h"
#include "monitor.h"
#include <unordered_map>
#include <fstream>
#include <algorithm>  
/**
 * Muestra el menú principal de la aplicación.
 * 
 * POR QUÉ: Guiar al usuario a través de las funcionalidades disponibles.
 * CÓMO: Imprimiendo las opciones en consola.
 * PARA QUÉ: Interacción amigable con el usuario.
 */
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

static void generar_respuestas_parcial_clases(const std::vector<Persona>& personas) {
    // Máximos país / ciudad / grupo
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

        MaxLongevC& mlc = maxLongevXCiudad[p.getCiudadNacimiento()];
        if (edad > mlc.edad) { mlc.edad = edad; mlc.idx = i; }

        if (p.getPatrimonio() > maxPaisPat.val) { maxPaisPat.val = p.getPatrimonio(); maxPaisPat.idx = i; }

        MaxPatC& mpc = maxPatXCiudad[p.getCiudadNacimiento()];
        if (p.getPatrimonio() > mpc.val) { mpc.val = p.getPatrimonio(); mpc.idx = i; }

        if (p.getPatrimonio() > maxPatGrupo[gi].val) { maxPatGrupo[gi].val = p.getPatrimonio(); maxPatGrupo[gi].idx = i; }
    }

    (void)system("mkdir -p results");


    // 1) Longevidad
    {
        std::ofstream out("results/resumen_longevidad.csv");
        out << "scope,ciudad,id,nombre,edad\n";
        const Persona& pmax = personas[maxPaisLongev.idx];
        out << "pais,," << pmax.getId() << "," << (pmax.getNombre() + std::string(" ") + pmax.getApellido()) << "," << maxPaisLongev.edad << "\n";
        for (auto& it : maxLongevXCiudad) {
            const std::string& ciudad = it.first;
            const MaxLongevC&  mx     = it.second;
            const Persona&     pc     = personas[mx.idx];
            out << "ciudad," << ciudad << "," << pc.getId() << "," << (pc.getNombre() + std::string(" ") + pc.getApellido()) << "," << mx.edad << "\n";
        }
    }

    // 2) Patrimonio (país, por ciudad, por grupo)
    {
        std::ofstream out("results/resumen_patrimonio.csv");
        out << "scope,ciudad,grupo,id,nombre,patrimonio\n";
        const Persona& pmax = personas[maxPaisPat.idx];
        out << "pais,,," << pmax.getId() << "," << (pmax.getNombre() + std::string(" ") + pmax.getApellido()) << "," << maxPaisPat.val << "\n";
        for (auto& it : maxPatXCiudad) {
            const std::string& ciudad = it.first;
            const MaxPatC&     mx     = it.second;
            const Persona&     pc     = personas[mx.idx];
            out << "ciudad," << ciudad << ",," << pc.getId() << "," << (pc.getNombre() + std::string(" ") + pc.getApellido()) << "," << mx.val << "\n";
        }
        const char gch[3] = {'A','B','C'};
        for (int k=0;k<3;++k) {
            if (maxPatGrupo[k].val == -std::numeric_limits<double>::infinity()) continue;
            const Persona& pg = personas[maxPatGrupo[k].idx];
            out << "grupo,," << gch[k] << "," << pg.getId() << "," << (pg.getNombre() + std::string(" ") + pg.getApellido()) << "," << maxPatGrupo[k].val << "\n";
        }
    }

    // 3) Conteo por calendario A/B/C (todas las personas)
    {
        std::ofstream out("results/decl_calendario.csv");
        out << "grupo,count\n";
        out << "A," << cntGrupo[0] << "\n";
        out << "B," << cntGrupo[1] << "\n";
        out << "C," << cntGrupo[2] << "\n";
    }

// === 3.1 Declarantes: conteo y listado de muestra (simple) ===
// Abrimos los CSVs aquí y escribimos directo durante el recorrido.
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

            // terminación (dos últimos dígitos)
            int dd = 0;
            const std::string& sid = p.getId();
            if (sid.size() >= 2 && std::isdigit(static_cast<unsigned char>(sid[sid.size()-1])) &&
                                std::isdigit(static_cast<unsigned char>(sid[sid.size()-2]))) {
                dd = (sid[sid.size()-2]-'0')*10 + (sid[sid.size()-1]-'0');
            }

            bool decl = p.getDeclaranteRenta();
            if (decl) {
                cntDecl[gi]++;
                // guardamos directamente una muestra de hasta N_MUESTRA por grupo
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

        // volcar conteos
        outConteo << "A," << cntDecl[0] << "," << cntNoDecl[0] << "," << (cntDecl[0]+cntNoDecl[0]) << "\n";
        outConteo << "B," << cntDecl[1] << "," << cntNoDecl[1] << "," << (cntDecl[1]+cntNoDecl[1]) << "\n";
        outConteo << "C," << cntDecl[2] << "," << cntNoDecl[2] << "," << (cntDecl[2]+cntNoDecl[2]) << "\n";
    }

    // 3.2 Validación de asignación por terminación del documento
    {
        std::ofstream out("results/decl_validacion.csv");
        out << "id,terminacion,grupo_calculado,ok\n";
        for (const Persona& p : personas) {
            const std::string& sid = p.getId();
            int dd = 0;
            bool okDigits = false;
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

        // === Pregunta Adicional 1: Edad promedio por ciudad (orden desc) ===
    {
        std::unordered_map<std::string, std::pair<long long,int>> edadCiudad;
        for (const auto& p : personas) {
            int edad = Persona::edad_en_anios(p.getFechaNacimiento());
            auto& e = edadCiudad[p.getCiudadNacimiento()];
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
            if (p.getDeclaranteRenta()) {
                declPorCiudad[p.getCiudadNacimiento()]++;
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
            double deud = personas[i].getDeudas();
            if (deud > maxDeuda) { maxDeuda = deud; idxMaxDeuda = i; }
        }
        const auto& pmax = personas[idxMaxDeuda];
        std::ofstream out("results/max_deuda.csv");
        out << "id,nombre,ciudad,deuda\n";
        out << pmax.getId() << ","
            << (pmax.getNombre() + std::string(" ") + pmax.getApellido()) << ","
            << pmax.getCiudadNacimiento() << ","
            << maxDeuda << "\n";
    }

    std::cout << "✔ CSVs en ./results/: resumen_longevidad.csv, resumen_patrimonio.csv, decl_calendario.csv, "
                 "decl_conteo_por_grupo.csv, decl_listado_muestra.csv, decl_validacion.csv\n";
}



/**
 * Punto de entrada principal del programa.
 * 
 * POR QUÉ: Iniciar la aplicación y manejar el flujo principal.
 * CÓMO: Mediante un bucle que muestra el menú y procesa la opción seleccionada.
 * PARA QUÉ: Ejecutar las funcionalidades del sistema.
 */
int main() {
    srand(time(nullptr)); // Semilla para generación aleatoria
    
    // Puntero inteligente para gestionar la colección de personas
    // POR QUÉ: Evitar fugas de memoria y garantizar liberación automática.
    std::unique_ptr<std::vector<Persona>> personas = nullptr;
    
    Monitor monitor; // Monitor para medir rendimiento
    
    int opcion;
    do {
        mostrarMenu();
        std::cin >> opcion;
        
        // Variables locales para uso en los casos
        size_t tam = 0;
        int indice;
        std::string idBusqueda;
        
        // Iniciar medición de tiempo y memoria para la operación actual
        monitor.iniciar_tiempo();
        long memoria_inicio = monitor.obtener_memoria();
        
        switch(opcion) {
            case 0: { // Crear nuevo conjunto de datos
                int n;
                std::cout << "\nIngrese el número de personas a generar: ";
                std::cin >> n;
                
                if (n <= 0) {
                    std::cout << "Error: Debe generar al menos 1 persona\n";
                    break;
                }
                
                // Generar el nuevo conjunto de personas
                auto nuevasPersonas = generarColeccion(n);
                tam = nuevasPersonas.size();
                
                // Mover el conjunto al puntero inteligente (propiedad única)
                personas = std::make_unique<std::vector<Persona>>(std::move(nuevasPersonas));
                
                // Medir tiempo y memoria usada
                double tiempo_gen = monitor.detener_tiempo();
                long memoria_gen = monitor.obtener_memoria() - memoria_inicio;
                
                std::cout << "Generadas " << tam << " personas en " 
                          << tiempo_gen << " ms, Memoria: " << memoria_gen << " KB\n";
                
                // Registrar la operación
                monitor.registrar("Crear datos", tiempo_gen, memoria_gen);
                break;
            }
                
            case 1: { // Mostrar resumen de todas las personas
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
                
            case 2: { // Mostrar detalle por índice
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
                
            case 3: { // Buscar por ID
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
                
            case 4: // Mostrar estadísticas de rendimiento
                monitor.mostrar_resumen();
                break;
                
            case 5: // Exportar estadísticas a CSV
                monitor.exportar_csv();
                break;
                
            case 6: {
                if (!personas || personas->empty()) {
                    std::cout << "\nNo hay datos disponibles. Use opción 0 primero.\n";
                    break;
                }
                monitor.iniciar_tiempo();
                long memoria_inicio = monitor.obtener_memoria();

                generar_respuestas_parcial_clases(*personas);

                double t = monitor.detener_tiempo();
                long m = monitor.obtener_memoria() - memoria_inicio;
                monitor.registrar("Parcial CSVs (clases)", t, m);
                break;
            }


            case 7: // Salir
                std::cout << "Saliendo...\n";
                break;
                
            default:
                std::cout << "Opción inválida!\n";
        }
        
        // Mostrar estadísticas de la operación (excepto para opciones 4,5,6)
        if (opcion >= 0 && opcion <= 6) {
            double tiempo = monitor.detener_tiempo();
            long memoria = monitor.obtener_memoria() - memoria_inicio;
            monitor.mostrar_estadistica("Opción " + std::to_string(opcion), tiempo, memoria);
        }
        
    } while(opcion != 7);
    
    return 0;
}