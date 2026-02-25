#ifndef PARTB_H
#define PARTB_H


#include <vector>
#include <iostream>
#include <mcpp/mcpp.h>


void build_buildings(bool testmode, int seed );
void Subdivision(mcpp::MinecraftConnection &mc, int x, int y, int z, int len, int wid,bool testmode,int seed);
void place_furniture(mcpp::MinecraftConnection &mc, int y);
bool isDoorWay(int x, int z, const std::vector<std::array<int, 2>> &doorsPlaced);
void place_doors(mcpp::MinecraftConnection &mc, int y);

#endif // PARTB_H
