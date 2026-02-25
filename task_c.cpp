#include "task_c.h"
#include <vector>
#include <iostream>
#include <algorithm>
#include <climits>


// set values for water and roof blocks for easier recognition
static const int waterBlock= -1000000;
static const int roofBlock  =  1000000;

std::vector<std::vector<int>> BuildVillageHeightMap(
    const mcpp::HeightMap& heightMap,
    const mcpp::Chunk& chunk,
    int chunkMinY,
    int chunkMaxY
) {
    // Get the dimensions of this chunk
    int width = chunk.x_len();
    int depth = chunk.z_len();

    // Initialise an empty 2D grid filled with zeros based on chunk size
    std::vector<std::vector<int>> villageMap(depth, std::vector<int>(width, 0));

    // Loop through every position (x,z) in the chunk
    for (int z = 0; z < depth; z++) {
        for (int x = 0; x < width; x++) {

            // height at current block
            int worldY = heightMap.get(x, z);

            // Convert world coordinates into relative chunk coordinates
            int localX = x;
            int localZ = z;
            int localY = worldY - chunkMinY;

            // Ensure the Y value lies inside the chunk’s vertical range.
            // If not, set to nearest valid value
            bool belowMin = (localY < 0);
            bool aboveMax = (localY >= chunk.y_len());

            if (belowMin) {
                localY = 0;
            } else if (aboveMax) {
                localY = chunk.y_len() - 1;
            }

            // Retrieve the block type at current coordinate
            mcpp::BlockType block = chunk.get(localX, localY, localZ);

            // bool values to check for water or roof blocks
            bool isWater = (block == mcpp::Blocks::FLOWING_WATER ||
                            block == mcpp::Blocks::STILL_WATER);

            bool isRoof = (block == mcpp::Blocks::GRAY_CONCRETE);

            if (isWater) {
                // set to water value
                villageMap[z][x] = waterBlock;
            } else if (isRoof) {
                // set to roof value
                villageMap[z][x] = roofBlock;
            } else {
                // set to y value
                villageMap[z][x] = worldY;
            }
        }
    }

    return villageMap;
}



// -----------------------------------------------------------------------------
// Connect all waypoints to eachother
void ConnectAllWaypoints(mcpp::MinecraftConnection& mc,
                         const std::vector<mcpp::Coordinate>& waypoints,
                         const std::vector<std::vector<int>>& villageHeightMap,
                         int villageMinX,
                         int villageMinZ)
{
    // Sort all waypoints by distance from corner of village
    auto sorted = SortWaypoints(waypoints);

    // Iterate through all pairs of consecutive waypoints
    for (size_t i = 0; i + 1 < sorted.size(); ++i) {
        // Select a pair of waypoints to connect
        mcpp::Coordinate a = sorted[i];
        mcpp::Coordinate b = sorted[i + 1];

        // Always start from the lower Y point for smoother uphill pathing
        mcpp::Coordinate start = (a.y <= b.y) ? a : b;
        mcpp::Coordinate end   = (a.y <= b.y) ? b : a;

        // Initial attempt at connecting waypoints
        bool success = ConnectWaypoints(mc, start, end, villageHeightMap, villageMinX, villageMinZ);

        // If initial attempt fails, try next closest waypoints
        if (!success) {
            std::cout << "Retrying waypoint connection for " << start << "..." << std::endl;

            // Create list of alternate waypoint candidates with distances to start waypoint
            std::vector<std::pair<int, mcpp::Coordinate>> candidates;
            for (size_t j = 0; j < sorted.size(); ++j) {
                // Skip same index (already failed)
                if (j != i) {
                    // adds waypoints to candidates
                    int dist = std::abs(sorted[j].x - start.x) + std::abs(sorted[j].z - start.z);
                    candidates.push_back({dist, sorted[j]});
                }
            }

            // Sort next waypoint candidates by ascending distance
            std::sort(candidates.begin(), candidates.end(),
                      [](const auto& a, const auto& b) { return a.first < b.first; });

            // Try connecting to up to 5 closest waypoints if needed
            size_t attempts = 0;
            while (!success && attempts < candidates.size()) {
                const mcpp::Coordinate& nextTarget = candidates[attempts].second;
                // recalls ConnectWaypoint with new coordinate pair
                success = ConnectWaypoints(mc, start, nextTarget, villageHeightMap, villageMinX, villageMinZ);
                attempts = attempts + 1;
            }
        }
    }
}



// -----------------------------------------------------------------------------
// Connect all buildings to a waypoint
void ConnectAllBuildings(mcpp::MinecraftConnection& mc,
                         const std::vector<mcpp::Coordinate>& waypoints,
                         const std::vector<Plot>& plots,
                         const std::vector<std::vector<int>>& villageHeightMap,
                         int villageMinX,
                         int villageMinZ)
{
    // For every building plot in the village
    for (const auto& plot : plots) {
        mcpp::Coordinate entrance = plot.entrance;

        // Calculate distances from this building's entrance to each waypoint
        std::vector<std::pair<int, mcpp::Coordinate>> candidates;
        for (const auto& wp : waypoints) {
            int dist = std::abs(wp.x - entrance.x) + std::abs(wp.z - entrance.z);
            candidates.push_back({dist, wp});
        }

        // Sort all possible connections by ascending distance (closest first)
        std::sort(candidates.begin(), candidates.end(),
                  [](const auto& a, const auto& b) { return a.first < b.first; });

        bool success = false;
        size_t attempts = 0;

        // Attempt to connect this building to up to 5 closest waypoints
        while (!success && attempts < candidates.size()) {
            const mcpp::Coordinate& closest = candidates[attempts].second;
            // recalls ConnectBuildings with new coordinate pair
            success = ConnectBuildings(mc, entrance, closest, villageHeightMap, villageMinX, villageMinZ);
            attempts = attempts + 1;
        }
    }

    // After all buildings are connected, place lamps at each waypoint
    for (const auto& wp : waypoints) {
        BuildLamp(mc, wp);
    }
}



// -----------------------------------------------------------------------------
// Helper function to sort waypoints by distance. 
std::vector<mcpp::Coordinate> SortWaypoints(const std::vector<mcpp::Coordinate>& waypoints)
{

    // Find the smallest X and Z coordinates among all waypoints.
    int minX = std::min_element(
        waypoints.begin(), waypoints.end(),
        [](const auto& a, const auto& b) { return a.x < b.x; })->x;

    int minZ = std::min_element(
        waypoints.begin(), waypoints.end(),
        [](const auto& a, const auto& b) { return a.z < b.z; })->z;

    // Pick the waypoint nearest to the corner (minX, minZ) as the start point.
    mcpp::Coordinate start = waypoints.front();
    int minDist = INT_MAX;

    // Iterate through waypoints looking for closest waypoint
    for (const auto& wp : waypoints) {
        int dist = std::abs(wp.x - minX) + std::abs(wp.z - minZ);
        if (dist < minDist) {
            minDist = dist;
            start = wp;
        }
    }

    // Two vectors to pass waypoints to
    // List of unvisited waypoints
    std::vector<mcpp::Coordinate> remaining = waypoints;
    // List of sorted waypoints
    std::vector<mcpp::Coordinate> ordered; 
    ordered.reserve(waypoints.size());

    // Start from the chosen waypoint and remove it from the unvisited list.
    mcpp::Coordinate current = start;
    ordered.push_back(current);
    remaining.erase(std::remove(remaining.begin(), remaining.end(), current), remaining.end());

    // Keep selecting the nearest neighbor until all waypoints are checked ordered.
    while (!remaining.empty()) {
        // Find the waypoint closest to the current one (Manhattan distance).
        auto nextIt = std::min_element(
            remaining.begin(), remaining.end(),
            [&](const auto& a, const auto& b) {
                int distA = std::abs(current.x - a.x) + std::abs(current.z - a.z);
                int distB = std::abs(current.x - b.x) + std::abs(current.z - b.z);
                return distA < distB;
            }
        );

        // Move to that waypoint next
        current = *nextIt;
        ordered.push_back(current);

        // Remove from the remaining list
        remaining.erase(nextIt);
    }

    // Return the fully ordered list of waypoints
    return ordered;
}



// -----------------------------------------------------------------------------
// Builds a costmap between two waypoints and attempts to build a path
bool ConnectWaypoints(mcpp::MinecraftConnection& mc,
                      const mcpp::Coordinate& startPos,
                      const mcpp::Coordinate& endPos,
                      const std::vector<std::vector<int>>& villageHeightMap,
                      int villageMinX,
                      int villageMinZ)
{
    // Builds a costmap between the waypoints as the corners
    // Basing flatness off of starting waypoint y val
    std::vector<std::vector<int>> costMap =
        BuildCostMap(villageHeightMap, startPos, endPos, villageMinX, villageMinZ);

    // Attempts to connect the two waypoints with shortest path from costMap
    bool validPath = BuildPath(mc, costMap, startPos, endPos);

    // Returns the valid value of the path
    return validPath;
}



// -----------------------------------------------------------------------------
// Builds a costmap between entrance and waypoint and attemps to connect path
bool ConnectBuildings(mcpp::MinecraftConnection& mc,
                      const mcpp::Coordinate& entrance,
                      const mcpp::Coordinate& closestWaypoint,
                      const std::vector<std::vector<int>>& villageHeightMap,
                      int villageMinX,
                      int villageMinZ)
{
    // Get grid dimensions for boundary checks
    const int numRows = static_cast<int>(villageHeightMap.size());
    const int numCols = static_cast<int>(villageHeightMap[0].size());

    // Start by assuming the given entrance is valid due to house being built
    mcpp::Coordinate adjustedEntrance = entrance;
    bool foundValid = false;

    // Track the lowest ground height found (block without roof block)
    int minY = mc.getHeight({entrance.x, entrance.z});

    // Directional offsets for 4 adjacent blocks
    const int dirX[4] = { 1, -1, 0, 0 };
    const int dirZ[4] = { 0, 0, 1, -1 };

    // Check adjacent tiles for a valid entrance
    int d = 0;
    while (d < 4) {
        int checkX = entrance.x + dirX[d];
        int checkZ = entrance.z + dirZ[d];
        d++;

        // Convert world coordinates to local indices for the height map
        int localX = checkX - villageMinX;
        int localZ = checkZ - villageMinZ;

        // Validate bounds to prevent accessing outside the grid
        bool inBounds = (localX >= 0 && localX < numCols &&
                         localZ >= 0 && localZ < numRows);

        if (inBounds) {
            // Skip over unwalkable blocks (roofs)
            int blockValue = villageHeightMap[localZ][localX];
            if (blockValue != 999) {
                // Get ground height at this neighbor block
                int groundY = mc.getHeight({checkX, checkZ});

                // Choose this as a better entrance if it's lower
                if (!foundValid || groundY < minY) {
                    adjustedEntrance = {checkX, groundY, checkZ};
                    minY = groundY;
                    foundValid = true;
                }
            }
        }
    }

    // Decide which coordinate should be path start and end based on y vals
    mcpp::Coordinate start = (adjustedEntrance.y <= closestWaypoint.y)
                                 ? adjustedEntrance : closestWaypoint;
    mcpp::Coordinate end = (adjustedEntrance.y <= closestWaypoint.y)
                               ? closestWaypoint : adjustedEntrance;

    // Builds a costmap between the waypoint and entrance as the corners
    // Basing flatness off of starting waypoint y val
    std::vector<std::vector<int>> costMap =
        BuildCostMap(villageHeightMap, start, end, villageMinX, villageMinZ);

    // Attempts to connect the entrance to waypoint with shortest path
    bool validPath = BuildPath(mc, costMap, start, end);

    // Returns the valid value of the path
    return validPath;
}



// -----------------------------------------------------------------------------
// Helper function generating costmap from two waypoints as subrectangle of villagemap
std::vector<std::vector<int>> BuildCostMap(
    const std::vector<std::vector<int>>& villageHeightMap,
    const mcpp::Coordinate& startPos,     
    const mcpp::Coordinate& endPos,                       
    int villageMinX,                     
    int villageMinZ                      
) {

    // Convert minecraft world coordinates to local map coordinates
    int startX = startPos.x - villageMinX;
    int startZ = startPos.z - villageMinZ;
    int endX   = endPos.x   - villageMinX;
    int endZ   = endPos.z   - villageMinZ;


    // Calculate the rectangle bound of costmap within villagemap
    int minX = std::min(startX, endX);
    int minZ = std::min(startZ, endZ);
    int maxX = std::max(startX, endX);
    int maxZ = std::max(startZ, endZ);

    int width = maxX - minX + 1;
    int depth = maxZ - minZ + 1;


    // Use y val at start waypoint (determined by startX/Z) as base height
    int baseHeight = villageHeightMap[startZ][startX];


    // Initialise a costmap with size of rectangle with base value 1.
    std::vector<std::vector<int>> costMap(depth, std::vector<int>(width, 1));


    // Iterate through each cell of costmap
    for (int z = 0; z < depth; ++z) {
        for (int x = 0; x < width; ++x) {
            int val = villageHeightMap[minZ + z][minX + x];

            // If current cell has waterBlock val
            if (val == waterBlock) {
                // High penalty for water
                costMap[z][x] = 100000;
            } 
            // If current cell has roofBlock val
            else if (val == roofBlock) {
                // Extreme high cost to basically make pathing impossible
                costMap[z][x] = 100000000; 
            } 
            else {
                // Calculates height dif from current cell to base cell
                int heightDiff = std::abs(val - baseHeight);
                // Penalizes difference in height value 
                costMap[z][x] = 25 + heightDiff * heightDiff;
            }
        }
    }

    return costMap;
}



//------------------------------------------------------------------------------
// Finds shortest path between two waypoints with BFS with costmap weighing
bool BuildPath(mcpp::MinecraftConnection& mc,
               const std::vector<std::vector<int>>& costMap,
               const mcpp::Coordinate& startPos, 
               const mcpp::Coordinate& endPos) 
{

    // cout to demonstrate compilation progress and debug
    std::cout << "Finding path between " << startPos
              << " and " << endPos << std::endl;

    // Initial value of path found 
    bool pathFound = false;  
    // linked list ADT of coordinates to store resulting shortest path
    Path pathResult;         


    // Algorithm to find shortest path between two waypoints
    BreadthFirstSearch(
        costMap,
        { startPos.x, startPos.z },
        { endPos.x, endPos.z },
        pathResult 
    );


    // If valid path has been found
    if (pathResult.nodeHead) {
        std::cout << "Building path between " << startPos
                  << " and " << endPos << std::endl << std::endl;

        // Place physical blocks alogng path in a walkable path
        PlacePathBlocks(mc, pathResult);

        pathFound = true;
    } 
    // No valid path has been found
    // Tells parent function to try connecting waypoint/building again
    else {
        std::cout << "BuildPath: No path found. "
                  << "Trying again with different coordinates." << std::endl << std::endl;
    }

    // Return whether if valid path was found
    return pathFound;
}



//------------------------------------------------------------------------------
// Places physical blocks along the given path automatically ascending/descending slopes
void PlacePathBlocks(mcpp::MinecraftConnection& mc, const Path& path) {

    // Convert into a vector for easier logic
    std::vector<Path::Node*> forwardNodes;
    Path::Node* currentNode = path.nodeHead;
    
    // Looping through the path
    while (currentNode != nullptr) {
        // Adding into new vector
        forwardNodes.push_back(currentNode);
        currentNode = currentNode->nextNode; 
    }

    // Reverseing vector to start from highest point and path top downward
    std::vector<Path::Node*> reversedNodes;
    // Reserving to avoid memory reallocation
    reversedNodes.reserve(forwardNodes.size());
    // Rewriting vector in reverse order
    for (int index = static_cast<int>(forwardNodes.size()) - 1; index >= 0; --index) {
        reversedNodes.push_back(forwardNodes[index]);
    }

    // Storing heights of each coordinate in path
    // Avoids repeated calling of mcpp library
    std::vector<int> pathHeights;
    pathHeights.reserve(reversedNodes.size());
    for (size_t i = 0; i < reversedNodes.size(); ++i) {
        int posX = reversedNodes[i]->coord.x; 
        int posZ = reversedNodes[i]->coord.z; 
        pathHeights.push_back(mc.getHeight({posX, posZ}));
    }

    // Track gravel height from previous node coordinate
    int previousGravelY = -1;

    // Constant for loop iterating of how far to look ahead
    const size_t lookaheadDistance = 30;

    // Constant for gravel block as int value (minimises mcpp calls)
    const int gravelBlockId = mcpp::Blocks::GRAVEL.id; 

    // Begin iterating through all nodes in the path
    size_t nodeIndex = 0;
    while (nodeIndex < reversedNodes.size()) {
        // Find world coordinates from current node
        int worldX = reversedNodes[nodeIndex]->coord.x;
        int worldZ = reversedNodes[nodeIndex]->coord.z;

        // Determine the ground surface height at current node
        int groundY = pathHeights[nodeIndex];
        // Assumes gravel initially placed on ground level
        int gravelY = groundY;

        // Comparing height to previous gravel height
        if (previousGravelY != -1) {
            // positive if going up, negative if down
            int heightDifference = groundY - previousGravelY;

            // If descending over a nonpathable gap ( 1 > block height)
            if (previousGravelY - groundY >= 2) {
                // Check if we can build a bridge or stairs
                bool bridgeFound = false;
                size_t endBridgeIndex = nodeIndex;
                // Look ahead capped at remaining nodes to cover
                size_t maxLookaheadIndex = std::min(nodeIndex + lookaheadDistance, reversedNodes.size() - 1);

                // Determine the direction of travel (for bridge alignment)
                int deltaXDirection = 0;
                int deltaZDirection = 0;
                if (nodeIndex + 1 < reversedNodes.size()) {
                    // Calculate direction vector from current to next node
                    deltaXDirection = reversedNodes[nodeIndex + 1]->coord.x - worldX;
                    deltaZDirection = reversedNodes[nodeIndex + 1]->coord.z - worldZ;
                    // Normalize to -1, 0, or 1 to indicate direction of bridge
                    if (deltaXDirection != 0) deltaXDirection = (deltaXDirection > 0) ? 1 : -1;
                    if (deltaZDirection != 0) deltaZDirection = (deltaZDirection > 0) ? 1 : -1;
                }

                // Scan ahead up to the lookahead limit to find where terrain levels off (Same y val)
                size_t scanIndex = nodeIndex + 1;
                bool continueLooking = true;
                while (scanIndex <= maxLookaheadIndex && continueLooking) {
                    // x,y,z values ahead
                    int aheadY = pathHeights[scanIndex];
                    int aheadX = reversedNodes[scanIndex]->coord.x;
                    int aheadZ = reversedNodes[scanIndex]->coord.z;

                    // Determine current bridge segment direction
                    int currentDeltaX = aheadX - reversedNodes[scanIndex - 1]->coord.x;
                    int currentDeltaZ = aheadZ - reversedNodes[scanIndex - 1]->coord.z;
                    if (currentDeltaX != 0) currentDeltaX = (currentDeltaX > 0) ? 1 : -1;
                    if (currentDeltaZ != 0) currentDeltaZ = (currentDeltaZ > 0) ? 1 : -1;
                    bool movingSameDirection = (currentDeltaX == deltaXDirection && currentDeltaZ == deltaZDirection);

                    // If same height and found and same direction, build bridge
                    if (std::abs(aheadY - previousGravelY) <= 1 && movingSameDirection) {
                        mcpp::BlockType aheadBlock = mc.getBlock({aheadX, aheadY, aheadZ}); // check block ahead
                        int aheadBlockId = aheadBlock.id;
                        // Checking if already gravel (prevents bridging on existing bridges)
                        if (aheadBlockId != gravelBlockId) {
                            // Marks location of bridge end
                            endBridgeIndex = scanIndex; 
                            bridgeFound = true;
                        }
                        // Stop looking for bridge in current iteration
                        continueLooking = false;
                    } else if (!movingSameDirection) {
                        // If change in direction, stop bridging. 
                        continueLooking = false;
                        
                    }
                    scanIndex++;
                }

                // If suitable bridge endpoint found, build bridge segment
                if (bridgeFound) {
                    // Maintain current height for a flat bridge
                    gravelY = previousGravelY;
                    // Calls helper function
                    PathBridge(mc, reversedNodes, nodeIndex, endBridgeIndex, gravelY, deltaXDirection, deltaZDirection);
                    // Store current height
                    previousGravelY = gravelY;
                    // skip bridge nodes already built
                    nodeIndex = endBridgeIndex + 1;

                // Otherwise, terrain doesnt go back up, staircase downwards
                } else {
                    // Calls helper function for stairs returns stair loop index
                    nodeIndex = PathStairs(mc, reversedNodes, pathHeights, nodeIndex, previousGravelY, lookaheadDistance);
                    // Update last gravel height after stairs
                    previousGravelY = mc.getHeight({
                        reversedNodes[nodeIndex - 1]->coord.x,
                        reversedNodes[nodeIndex - 1]->coord.z
                    });
                }

            // If terrain is ascending
            } else if (heightDifference > 1) {
                 // Raise gravel level one block higher
                gravelY = previousGravelY + 1;
                mc.setBlock({worldX, gravelY - 1, worldZ}, mcpp::Blocks::STONE);
                mc.setBlock({worldX, gravelY, worldZ}, mcpp::Blocks::GRAVEL);
                // Store current height
                previousGravelY = gravelY;
                nodeIndex++;

            // else, flat terrain no ascending or descending needed
            } else {
                // Flat terrain
                gravelY = groundY;
                mc.setBlock({worldX, gravelY - 1, worldZ}, mcpp::Blocks::STONE);
                mc.setBlock({worldX, gravelY, worldZ}, mcpp::Blocks::GRAVEL);
                previousGravelY = gravelY;
                // Maintain height
                nodeIndex++;
            }

        // For initial node
        } else {
            // Sets starting gravel block
            gravelY = groundY;
            mc.setBlock({worldX, gravelY - 1, worldZ}, mcpp::Blocks::STONE);
            mc.setBlock({worldX, gravelY, worldZ}, mcpp::Blocks::GRAVEL);
            previousGravelY = gravelY;
            nodeIndex++;
        }
    }
}



//------------------------------------------------------------------------------
// Helper Function for building bridges along path
void PathBridge(
    mcpp::MinecraftConnection& mc,
    const std::vector<Path::Node*>& reversedNodes,
    size_t startIndex,
    size_t endIndex,
    int gravelY,
    int deltaXDirection,
    int deltaZDirection
) {
    // Start building bridge from given start index
    size_t segmentIndex = startIndex;
    bool continueBuilding = true;

    // Loop through each path node until reaching end or direction change
    while (segmentIndex <= endIndex && continueBuilding) {
        // Get current bridge coordinate
        int bridgeX = reversedNodes[segmentIndex]->coord.x;
        int bridgeZ = reversedNodes[segmentIndex]->coord.z;

        // If not at end, check whether the direction changes
        if (segmentIndex + 1 <= endIndex) {
            int nextX = reversedNodes[segmentIndex + 1]->coord.x;
            int nextZ = reversedNodes[segmentIndex + 1]->coord.z;

            // Stop building if next step moves opposite to intended direction
            if ((nextX - bridgeX) * deltaXDirection < 0 || (nextZ - bridgeZ) * deltaZDirection < 0) {
                continueBuilding = false;
            }
        }

        // If still going the same direction, place blocks
        if (continueBuilding) {
            mc.setBlock({bridgeX, gravelY - 1, bridgeZ}, mcpp::Blocks::STONE);
            mc.setBlock({bridgeX, gravelY, bridgeZ}, mcpp::Blocks::GRAVEL);
            segmentIndex++; // move to next bridge segment
        } else {
            // Ends loop early if no valid conditions met
            segmentIndex = endIndex + 1; 
        }
    }
}



//------------------------------------------------------------------------------
// Helper function for building descending stairs along path
size_t PathStairs(
    mcpp::MinecraftConnection& mc,
    const std::vector<Path::Node*>& reversedNodes,
    const std::vector<int>& pathHeights,
    size_t startIndex,
    int previousGravelY,
    size_t lookaheadDistance
) {
    // Start descending stairs construction
    size_t stairIndex = startIndex;
    bool stairsActive = true;

    // Continue while still descending and within lookahead limit
    while (stairIndex < reversedNodes.size() && stairsActive 
           && previousGravelY - pathHeights[stairIndex] >= 1 
           && stairIndex < startIndex + lookaheadDistance) {

        // Next stair one block lower
        int stepGravelY = previousGravelY - 1;

        // X/Z position of stair
        int stepX = reversedNodes[stairIndex]->coord.x;
        int stepZ = reversedNodes[stairIndex]->coord.z;


        mc.setBlock({stepX, stepGravelY - 1, stepZ}, mcpp::Blocks::STONE);
        mc.setBlock({stepX, stepGravelY, stepZ}, mcpp::Blocks::GRAVEL);

        // Update current stair height
        previousGravelY = stepGravelY;

        stairIndex++;

        // Flag if no longer descending
        if (!(previousGravelY - pathHeights[stairIndex] >= 1)) {
            stairsActive = false;
        }
    }

    // Return the index where stair building stopped
    return stairIndex;
}



// -----------------------------------------------------------------------------
// Places lamp at given coordinate (waypoint structure marker)
void BuildLamp(mcpp::MinecraftConnection& mc, const mcpp::Coordinate& pos) {

    // Make 3x3 path under lamp
    for (int dx = -1; dx <= 1; dx++) {
        for (int dz = -1; dz <= 1; dz++) {
            int worldX = pos.x + dx;
            int worldZ = pos.z + dz;
            
            mc.setBlock({worldX, pos.y - 1, worldZ}, mcpp::Blocks::STONE);
            mc.setBlock({worldX, pos.y, worldZ}, mcpp::Blocks::GRAVEL);
        }
    }

   // Building lamp structure
    mc.setBlock({pos.x, pos.y, pos.z}, mcpp::Blocks::MOSSY_STONE_BRICKS);
    mc.setBlock({pos.x, pos.y + 1, pos.z}, mcpp::Blocks::MOSSY_COBBLESTONE_WALL);
    mc.setBlock({pos.x, pos.y + 2, pos.z}, mcpp::Blocks::MOSSY_COBBLESTONE_WALL); 
    mc.setBlock({pos.x, pos.y + 3, pos.z}, mcpp::Blocks::HOPPER);
    mc.setBlock({pos.x, pos.y + 4, pos.z}, mcpp::Blocks::SEA_LANTERN);
    mc.setBlock({pos.x, pos.y + 5, pos.z}, mcpp::Blocks::SPRUCE_WOOD_PLANK);
    mc.setBlock({pos.x + 1, pos.y + 5, pos.z}, mcpp::Blocks::SPRUCE_WOOD_SLAB);
    mc.setBlock({pos.x - 1, pos.y + 5, pos.z}, mcpp::Blocks::SPRUCE_WOOD_SLAB);
    mc.setBlock({pos.x, pos.y + 5, pos.z + 1}, mcpp::Blocks::SPRUCE_WOOD_SLAB);
    mc.setBlock({pos.x, pos.y + 5, pos.z - 1}, mcpp::Blocks::SPRUCE_WOOD_SLAB);
}




