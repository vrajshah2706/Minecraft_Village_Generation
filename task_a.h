#ifndef TASK_A
#define TASK_A

#include <vector>

#include "plots.h"
#include "utils.h"
#include <mcpp/mcpp.h> 

std::vector<Plot> find_plots(const mcpp::Coordinate& village_origin,int village_size,int plot_border, bool testmode,const mcpp::HeightMap& heightMap,const mcpp::Chunk& villageChunk);

void terraform(std::vector<Plot>& plots,const mcpp::HeightMap& heightMap,const mcpp::Coordinate& village_origin,const mcpp::Chunk& villageChunk, bool testmode) ;

void place_wall(const mcpp::Coordinate& origin,int village_size,const mcpp::HeightMap& heightMap,const std::vector<Plot>& plots);

std::vector<mcpp::Coordinate> setWaypoint(const std::vector<Plot>& plots,const mcpp::HeightMap& heightMap,const mcpp::Coordinate& village_origin,const mcpp::Coordinate& villageMin,
    const mcpp::Coordinate& villageMax,
    const mcpp::MinecraftConnection& mc,
    bool testmode);

void removeTrees(mcpp::MinecraftConnection& mc,const int min_x,const int min_z,const int max_x,const int max_z,const mcpp::HeightMap& heightMap);
#endif