#ifndef PARCIAL_H
#define PARCIAL_H

#include <vector>
class Persona;  // declarada en persona.h

// Genera TODOS los CSV del parcial (longevidad, patrimonio, calendario,
// conteos de declarantes, listado muestra, validación, y las 3 preguntas extra).
void genRespuestas(const std::vector<Persona>& personas);
void genRespuestas_ptr(const std::vector<Persona*>& personasPtr);

#endif // PARCIAL_H
