#ifndef TASK_C_H
#define TASK_C_H

#include <vector>
#include <mcpp/mcpp.h>
#include "paths.h"
#include "plots.h"

// Generate a 2D village height map from given HeightMap and Chunk
std::vector<std::vector<int>> BuildVillageHeightMap(
    const mcpp::HeightMap& heightMap,
    const mcpp::Chunk& chunk,
    int chunkMinY,
    int chunkMaxY);


// Connect every waypoint and reconnect isolated waypoints
void ConnectAllWaypoints(mcpp::MinecraftConnection& mc,
                         const std::vector<mcpp::Coordinate>& waypoints,
                         const std::vector<std::vector<int>>& villageHeightMap,
                         int villageMinX,
                         int villageMinZ);


// Connect every building to nearest waypoint and add lamps
void ConnectAllBuildings(mcpp::MinecraftConnection& mc,
                         const std::vector<mcpp::Coordinate>& waypoints,
                         const std::vector<Plot>& plots,
                         const std::vector<std::vector<int>>& villageHeightMap,
                         int villageMinX,
                         int villageMinZ);


// sort all waypoints
std::vector<mcpp::Coordinate> SortWaypoints(const std::vector<mcpp::Coordinate>& waypoints);


// connect two specific waypoints with a gravel path
bool ConnectWaypoints(mcpp::MinecraftConnection& mc,
                      const mcpp::Coordinate& startPos,
                      const mcpp::Coordinate& endPos,
                      const std::vector<std::vector<int>>& villageHeightMap,
                      int villageMinX,
                      int villageMinZ) ;


// connect building entrance to closest waypoint
bool ConnectBuildings(mcpp::MinecraftConnection& mc,
                      const mcpp::Coordinate& entrance,
                      const mcpp::Coordinate& closestWaypoint,
                      const std::vector<std::vector<int>>& villageHeightMap,
                      int villageMinX,
                      int villageMinZ) ;


// build a sub-rectangle cost map between start and end positions using villageHeightMap
std::vector<std::vector<int>> BuildCostMap(
    const std::vector<std::vector<int>>& villageHeightMap,
    const mcpp::Coordinate& startPos,
    const mcpp::Coordinate& endPos,
    int villageMinX,
    int villageMinZ);


// builds the path via a path object using BFS
bool BuildPath(mcpp::MinecraftConnection& mc,
               const std::vector<std::vector<int>>& costMap,
               const mcpp::Coordinate& startPos,
               const mcpp::Coordinate& endPos) ;


// places blocks along given path
void PlacePathBlocks(mcpp::MinecraftConnection& mc, const Path& path);


// helper for building bridges
void PathBridge(
    mcpp::MinecraftConnection& mc,
    const std::vector<Path::Node*>& reversedNodes,
    size_t startIdx,
    size_t endIdx,
    int gravelY,
    int dxDir,
    int dzDir
);


// helper for building descending stairs
size_t PathStairs(
    mcpp::MinecraftConnection& mc,
    const std::vector<Path::Node*>& reversedNodes,
    const std::vector<int>& pathHeights,
    size_t startIdx,
    int prevGravelY,
    size_t lookahead
);


// places lamps at waypoint coordinates
void BuildLamp(mcpp::MinecraftConnection& mc, const mcpp::Coordinate& pos);


#endif // TASK_C_H
