#include "paths.h"
#include <queue>
#include <vector>
#include <iostream>

// Path class each node stores coordinates and pointer to nexy node

// Constructor
Path::Path() : nodeHead(nullptr) {}

// Destructor
Path::~Path() {
    Node* current = nodeHead;
    while (current != nullptr) {
        Node* next = current->nextNode; 
        delete current; 
        current = next;
    }
}


 // adds a new coord step to start of path, becomes new head
void Path::AddStep(const mcpp::Coordinate& coord) {
    Node* newNode = new Node(coord);
    newNode->nextNode = nodeHead;
    nodeHead = newNode;
}

// Debugging purposes, printing the path
void Path::PrintPath() const {
    Node* currentNode = nodeHead;

    // Iterate through all nodes and print their coordinates
    while (currentNode != nullptr) {
        std::cout << "(" << currentNode->coord.x << ", "
                  << currentNode->coord.y << ", "
                  << currentNode->coord.z << ")\n";
        currentNode = currentNode->nextNode;
    }
}


 // ------------------------------------------------------------------
 // BFS function to find the lowest cost route to end coordinate
void BreadthFirstSearch(
    const std::vector<std::vector<int>>& costMap,
    const mcpp::Coordinate2D& startCoordinate,
    const mcpp::Coordinate2D& endCoordinate,
    Path& path
) {
    // Dimensions of the cost map
    const int numRows = static_cast<int>(costMap.size());
    const int numCols = static_cast<int>(costMap[0].size());

    // Calculate the smallest x and z to use as offset base
    int minX = std::min(startCoordinate.x, endCoordinate.x);
    int minZ = std::min(startCoordinate.z, endCoordinate.z);

    // Convert world coordinates to relative cost map size
    int relStartX = startCoordinate.x - minX;
    int relStartZ = startCoordinate.z - minZ;
    int relEndX   = endCoordinate.x - minX;
    int relEndZ   = endCoordinate.z - minZ;

    // Constants used in the algorithm
    const int INF_COST = 999999;
    const int UNWALKABLE_COST = 100000000; 

    // Distance map initialised to INF_COST (unvisited)
    std::vector<std::vector<int>> distanceMap(numRows, std::vector<int>(numCols, INF_COST));

    // Parent map used to reconstruct the final path
    std::vector<std::vector<mcpp::Coordinate2D>> parentMap(
        numRows, std::vector<mcpp::Coordinate2D>(numCols, {-1, -1}));

    // BFS queue holds the coordinates to process
    std::queue<mcpp::Coordinate2D> bfsQueue;

    // Starting position setup
    distanceMap[relStartZ][relStartX] = 0;
    bfsQueue.push({relStartX, relStartZ});

    // Movement offsets for the 4 adjacent directions
    const int dirOffsets[4][2] = {
        {0, -1},
        {0, 1},
        {1, 0},
        {-1, 0}
    };

    bool destinationReached = false;


    // loop to explore all valid tiles unti destination reached
    while (!bfsQueue.empty() && !destinationReached) {
        // Take the next coordinate from the queue
        mcpp::Coordinate2D currentCoord = bfsQueue.front();
        bfsQueue.pop();

        int currentX = currentCoord.x;
        int currentZ = currentCoord.z;

        // Check if the goal has been reached
        if (currentX == relEndX && currentZ == relEndZ) {
            destinationReached = true;
        }

        // check all four neighbouring squares
        int dirIndex = 0;
        while (dirIndex < 4) {
            int neighborX = currentX + dirOffsets[dirIndex][0];
            int neighborZ = currentZ + dirOffsets[dirIndex][1];
            dirIndex++;

            // Ensure neighbour is within bounds, prevents error from mismatching coordinates
            bool inBounds = (neighborX >= 0 && neighborX < numCols &&
                             neighborZ >= 0 && neighborZ < numRows);

            if (inBounds) {
                // cost of moving into neighbour
                int tileCost = costMap[neighborZ][neighborX];
                // ignore roof blocks
                bool walkable = (tileCost < UNWALKABLE_COST);

                if (walkable) {
                    // Calculate total cost if this neighbour is used
                    int newCost = distanceMap[currentZ][currentX] + tileCost;

                    // Update if this path is cheaper than any previously found
                    bool isBetter = (newCost < distanceMap[neighborZ][neighborX]);
                    if (isBetter) {
                        distanceMap[neighborZ][neighborX] = newCost;
                        parentMap[neighborZ][neighborX] = {currentX, currentZ};

                        // queue this neighbour to explore it later
                        bfsQueue.push({neighborX, neighborZ});
                    }
                }
            }
        }
    }


     // if destinateion reached, build path from reverse order
    if (destinationReached) {
        int reconstructX = relEndX;
        int reconstructZ = relEndZ;
        bool reconstructing = true;

        while (reconstructing) {
            // Convert from relative indices to world coordinates
            int worldX = reconstructX + minX;
            int worldZ = reconstructZ + minZ;
            int worldY = 0;  // Y height handled later when placing blocks

            // Add current coordinate as a step in the path
            path.AddStep({worldX, worldY, worldZ});

            // Move to the parent coordinate in the path
            mcpp::Coordinate2D parent = parentMap[reconstructZ][reconstructX];
            bool hasParent = !(parent.x == -1 && parent.z == -1);

            // Stop reconstructing when reaching start or missing parent
            // else keep going
            if ((reconstructX == relStartX && reconstructZ == relStartZ) || !hasParent) {
                reconstructing = false;
            } else {
                reconstructX = parent.x;
                reconstructZ = parent.z;
            }
        }
    }
}
