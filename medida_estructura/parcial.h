#ifndef PARCIAL_H
#define PARCIAL_H

#include <vector>
struct Persona;  // declarada en persona.h

void genRespuestas(const std::vector<Persona>& personas);
void genRespuestas_ptr(const std::vector<Persona*>& personasPtr);

#endif // PARCIAL_H
