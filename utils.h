#ifndef UTILS_H
#define UTILS_H

#include "plots.h"
#include "task_a.h"
#include <iostream>
#include <vector>
#include <climits>


void print_student_details();

void print_command_line_arguments(int loc_x, int loc_z, int village_size, int plot_border, int seed, bool testmode);
//task A helper methods :
//removeTrees helpers
bool isTreeBlock(mcpp::BlockType block);
//find_plots helpers 
bool plotsOverlap(const Plot &a, const Plot &b, const int plot_border);
int getSlopeDifference(const mcpp::MinecraftConnection& mc, const mcpp::HeightMap& heightMap, const Plot& plot,const int plot_border);
bool isPlotClearAtHeight(const mcpp::MinecraftConnection& mc, const mcpp::HeightMap& heightMap, const Plot& plot,const mcpp::Chunk& chunk);
int countWaterBlocks(const mcpp::MinecraftConnection& mc, const mcpp::HeightMap& heightMap, const Plot& plot,const mcpp::Chunk& chunk, const int plot_border);
//terraform hlpers 
int computeDistanceToPlotEdge(int x, int z, int innerMinX, int innerMaxX, int innerMinZ, int innerMaxZ);
//place_wallls helpers
void buildWallColumn (int x, int z, int wall_height,mcpp::MinecraftConnection& mc,const mcpp::HeightMap& heightMap,mcpp::Chunk& chunk);
mcpp::Chunk getBlockChunk(const int min_x,const int max_x,const int min_z, const int max_z,const  std::vector<Plot>& plot,const mcpp::HeightMap& heightMap,
                          const mcpp::MinecraftConnection& mc,int village_size,const mcpp::Coordinate& origin);
//waypoint helpers
bool isInsidePlotBoundaries(const mcpp::Coordinate& candidate,
                                     const std::vector<Plot>& plots,
                                     const mcpp::HeightMap& heightMap,
                                     const mcpp::Coordinate& villageMin,
                                     const mcpp::Coordinate& villageMax,
                                     const mcpp::MinecraftConnection& mc);
#endif