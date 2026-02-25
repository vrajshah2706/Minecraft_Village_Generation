#include "plots.h"

std::vector<Plot> allPlots;
//constuctor everytime Plot object created. 
Plot::Plot(mcpp::Coordinate origin, mcpp::Coordinate bound, mcpp::Coordinate entrance)
    : origin(origin), bound(bound), entrance(entrance),
      plotHeight(0), plotSize(0), border(0), valid(false) {
    
}

mcpp::Coordinate Plot::getCentre() const{
    int centreX = (origin.x + bound.x)/2;   //gets centre x-oordinate 
    int centreZ = (origin.z + bound.z)/2;
    return {centreX, origin.y, centreZ};

}


std::string Plot::toString() const {
           //prints plots origin and bound for debugging/testing 
            return "PLOT origin=(" + std::to_string(origin.x) + "," + std::to_string(origin.z) +
                ") bound=(" + std::to_string(bound.x) + "," + std::to_string(bound.z) + 
                ") size=(" + std::to_string(plotLength) + "x" + std::to_string(plotWidth) + ")\n";
            }  
           