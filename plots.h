#ifndef PLOTS_H
#define PLOTS_H

#include <mcpp/mcpp.h>
#include <string>

class Plot {
    public:
        mcpp::Coordinate origin; // minimum/north-west (-x, -z) corner
        mcpp::Coordinate bound; // maximum/south-east (x, z) corner
        mcpp::Coordinate entrance; // for paths and house generation

        Plot(mcpp::Coordinate origin, mcpp::Coordinate bound, mcpp::Coordinate entrance) ;

        // additional fields and methods as needed
        int plotHeight;            // Y level (after flatten)
        int plotSize;              // side length
        int border;                // border width
        bool valid;                // if plot valid
        int plotLength;             //length
        int plotWidth;          //width

        mcpp::Coordinate getCentre() const;
        std::string toString() const ;
                

} ;
extern std::vector<Plot> allPlots;
#endif