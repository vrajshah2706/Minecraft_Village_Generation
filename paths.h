#ifndef PATHS_H
#define PATHS_H

#include <vector>
#include <iostream>
#include <queue>
#include <mcpp/mcpp.h>

/*
 * Path class for storing a linked list of coordinates representing a path.
 */
class Path {
public:
    /*
     * Node class representing a step in the path.
     */
    class Node {
    public:
        mcpp::Coordinate coord;  // Coordinate of this step
        Node* nextNode;           // Pointer to next node in the path

        Node(const mcpp::Coordinate& c) : coord(c), nextNode(nullptr) {}
    };

    Node* nodeHead;  // Head of the linked list

    Path();
    ~Path();

    // Add a step to the path (adds to the front)
    void AddStep(const mcpp::Coordinate& coordinate);

    // Print the path to console
    void PrintPath() const;
};

/*
 * Performs a breadth-first search to find a path from startCoordinate
 * to endCoordinate using a cost map and height map.
 */
void BreadthFirstSearch(const std::vector<std::vector<int>>& costMap,
                        const mcpp::Coordinate2D& startCoordinate,
                        const mcpp::Coordinate2D& endCoordinate,
                        Path& path);

                        
#endif // PATHS_H
