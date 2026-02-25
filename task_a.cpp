#include "task_a.h"
#include "utils.h"
#include <iostream>
#include <cstdlib>
#include <ctime>
#include <cmath>
#include <algorithm>
#include <vector>
#include <unistd.h>
#include <climits>
//main functions here , helper function in utils.cpp
//remove trees logic 
void removeTrees(mcpp::MinecraftConnection& mc,const int min_x,const int min_z,const int max_x,const int max_z,const mcpp::HeightMap& heightMap) {
    const int yMin = 50;
    const int yMax = 140;

    // Grab chunk data between village bounds
    mcpp::Coordinate c1 = {min_x, yMin, min_z};
    mcpp::Coordinate c2 = {max_x, yMax, max_z};
    mcpp::Chunk chunk = mc.getBlocks(c1, c2);

    std::cout << "[INFO] Removing trees in region (" 
              << min_x << "," << min_z << ") → (" 
              << max_x << "," << max_z << ")\n";

    
    //looping thru each x->z->y
    for (int x = min_x; x <= max_x; ++x) {
        for (int z = min_z; z <= max_z; ++z) {
            int yBlock =  heightMap.get_worldspace({x, z});//get the highest non-air block at x,z 
            for (int y = yBlock; y >= yMin; --y) {
                
                // Get block at x,y,z
                mcpp::BlockType block = chunk.get_worldspace({x, y, z});
               
               //if block is treeblock replace with air else break; 

                if(isTreeBlock(block)){
                    mc.setBlock({x, y, z}, mcpp::Blocks::AIR);//if tree block set it to air. 
                }
                
                
            }
        }
    }
    std::cout << "[INFO] Tree removal completed.\n";
}

// find_plots logic
std::vector<Plot> find_plots(const mcpp::Coordinate& village_origin,int village_size,int plot_border,bool testmode,const mcpp::HeightMap& heightMap, const mcpp::Chunk& villageChunk) {
    
    std::vector<Plot> plots;
    mcpp::MinecraftConnection mc;

    

    std::cout << "[INFO] Village origin: (" << village_origin.x << ", " << village_origin.z << ")\n";
    std::cout << "[INFO] Village size: " << village_size << ", Border: " << plot_border << std::endl;
   
    //computing village size
    int halfSize = village_size / 2;
    int min_x = village_origin.x - halfSize;
    int max_x = village_origin.x + halfSize;
    int min_z = village_origin.z - halfSize;
    int max_z = village_origin.z + halfSize;
    int required_plots = std::max(2, (village_size * village_size) / 1700);   //taking 6 plot per 100 (in village size). 150=7 , 200=13

    // Counters for skipped reasons
    int skipped_wall = 0;
    int skipped_slope = 0;
    int skipped_surface = 0;
    int skipped_water = 0;
    int skipped_overlap = 0;

    //if in testmode
    if (testmode) {
        std::cout << "[TEST MODE] Deterministic grid-based plot placement enabled.\n";
        

        int gap = 10; // adding some gaps between plots for waypoint generation to be possible  


        int testPlotSize = 14; // cycles between 14–20

        // Deterministic grid scan across the village area (using assignment approach)
        for (int x = min_x + 5; x <= max_x - 5 ; x += 5 + gap) {
            for (int z = min_z + 5; z <= max_z - 5; z += 5 + gap) {

                bool valid = true;   // flag controlling whether this grid cell can become a plot

                int inner_size_x = testPlotSize;
                int inner_size_z = testPlotSize;

                // // total size of plot with borders
                // int total_size_x = inner_size_x + 2 * plot_border;
                // int total_size_z = inner_size_z + 2 * plot_border;

                // treat (x,z) as the plot center in test-mode
                int half_x = inner_size_x / 2;
                int half_z = inner_size_z / 2;

                // compute NW (origin) and SE (bound) corners including plot border
                int origin_x = x - half_x - plot_border;
                int origin_z = z - half_z - plot_border;
                int bound_x  = x + half_x + plot_border - 1;
                int bound_z  = z + half_z + plot_border - 1;

                // quick bounds check against village rectangle before touching heightMap
                // (prevents out-of-range heightMap )
                if (origin_x < min_x || origin_z < min_z || bound_x > max_x || bound_z > max_z) {
                    valid = false;
                }

                // coordinates (will set their y only if valid remains true)
                mcpp::Coordinate origin = { origin_x, 0, origin_z };
                mcpp::Coordinate bound  = { bound_x,  0, bound_z  };


             

                if (valid) {
                    // Get heights for those corners
                     int originY = heightMap.get_worldspace({ origin_x, origin_z });
                     int boundY  = heightMap.get_worldspace({ bound_x,  bound_z  });

                     // set the y into our coordinates
                     origin.y = originY;
                     bound.y  = boundY;

        
                    bool inside = ( origin.x >= min_x + plot_border && bound.x <= max_x - plot_border &&
                                 origin.z >= min_z + plot_border && bound.z <= max_z - plot_border
                    
                     );
                    // --------------------------------------
                    if (!inside) {
                        skipped_wall++;
                        valid = false; 
                    }
                }

                Plot candidate(origin, bound, {0, 0, 0});
                if (valid) {
                    
                    candidate.border = plot_border;
                    candidate.plotLength = inner_size_x;
                    candidate.plotWidth = inner_size_z;

                    int slope = getSlopeDifference(mc, heightMap, candidate, plot_border);
                    if (slope > 15) {
                        skipped_slope++;
                        valid = false;
                    }
                }

                if (valid) {
                    if (!isPlotClearAtHeight(mc, heightMap, candidate, villageChunk)) {
                        skipped_surface++;
                        valid = false;
                    }
                }

                if (valid) {
                    int waterBlocks = countWaterBlocks(mc, heightMap, candidate, villageChunk, plot_border);
                    int totalBlocks = candidate.plotLength * candidate.plotWidth;
                    double waterPercent = (waterBlocks * 100.0) / totalBlocks;
                    if (waterPercent > 15.0) {
                        skipped_water++;
                        valid = false;
                    }
                }

                if (valid) {
                    //checking if plot overlaps with any other
                    bool overlapsExisting = false;
                    for (auto& p : plots) {
                        if (plotsOverlap(candidate, p, plot_border)) {
                            skipped_overlap++;
                            overlapsExisting = true;
                        }
                    }
                    if (overlapsExisting) {
                        valid = false;
                    }
                }

                if (valid) {
                    plots.push_back(candidate);
                    
                    std::cout << "[TEST MODE] Added plot at (" << x << "," << origin.y << "," << z
                            << ") size " << inner_size_x << "x" << inner_size_z << "\n";
                }

                // Cycle thru deterministic plot size
                testPlotSize++;
                if (testPlotSize > 20) {
                    testPlotSize = 14;
                }
            }
        }

        // Printing summary just once
        std::cout << "\n[TASK A] [TEST MODE SUMMARY]\n";
        std::cout << "  Total plots created: " << plots.size() << "\n";
        std::cout << "  Skipped (touching wall): " << skipped_wall << "\n";
        std::cout << "  Skipped (too steep): " << skipped_slope << "\n";
        std::cout << "  Skipped (surface blocked): " << skipped_surface << "\n";
        std::cout << "  Skipped (too much water): " << skipped_water << "\n";
        std::cout << "  Skipped (overlap): " << skipped_overlap << "\n";
        std::cout << "[TEST MODE] Total deterministic plots created: " << plots.size() << "\n";
        return plots;
    }


    //if not in testmode the rest of below runs randomly generating plots. 
    int attempts = 0;
    const int MAX_ATTEMPTS = 1000;

    while (attempts < MAX_ATTEMPTS && static_cast<int>(plots.size()) < required_plots) {
        ++attempts;
        if(attempts == MAX_ATTEMPTS){
            std::cout << "[INFO] Terminated, Reached Max Attempts." << std::endl;
        }
        
        int inner_size_x = 14 + (rand() % 7);   //length
        int inner_size_z = 14 + (rand() % 7); //width

        //includes plot size + plot border size 
        int total_size_x = inner_size_x + 2 * plot_border;
        int total_size_z = inner_size_z + 2 * plot_border;
 
        int x = min_x + (rand() % (village_size - total_size_x));   //randomly generate size-x
        int z = min_z + (rand() % (village_size - total_size_z));   //randomly generate size-z
        
        int originY = heightMap.get_worldspace({x, z}); //get y for potential plot 
        int boundY = heightMap.get_worldspace({x + total_size_x, z + total_size_z});


        mcpp::Coordinate origin = {x, originY, z};  //get origin coordinates for potential plot
        mcpp::Coordinate bound = {x + total_size_x - 1, boundY, z + total_size_z - 1}; //get bound coordinates (inclsive for loops) for potential plot 

         
        //check if it touches the village wall ].
        bool inside = true;
        if (origin.x < min_x + plot_border || bound.x > max_x - plot_border ||
            origin.z < min_z + plot_border || bound.z > max_z - plot_border) {
            inside = false;
        }

        if (!inside) {
             skipped_wall++;
        } else {
            Plot candidate(origin, bound, {0, 0, 0});
            candidate.border = plot_border;
            candidate.plotLength = inner_size_x; //setting length
            candidate.plotWidth  = inner_size_z; // setting width 
            

            int slope = getSlopeDifference(mc, heightMap, candidate, plot_border);   //check slop difference within plots

            if (slope > 15) {
                skipped_slope++;
            } 
            else if (!isPlotClearAtHeight(mc, heightMap, candidate,villageChunk)) { //if false skip
                skipped_surface++;
            } 
            else {
                int waterBlocks = countWaterBlocks(mc, heightMap, candidate,villageChunk,plot_border); //count water blocks within plot
                int totalBlocks = candidate.plotLength * candidate.plotWidth ;  //total block within blocks
                double waterPercent = (waterBlocks * 100.0) / totalBlocks;

                if (waterPercent > 15.0) {
                    skipped_water++;
                } 
                else {

                    bool overlapsExisting = false;
                    for (int i = 0; i < static_cast<int>(plots.size()); ++i) {
                        if (plotsOverlap(candidate, plots[i], plot_border)) {
                            skipped_overlap++;
                            overlapsExisting = true; 
                        }
                    }

                    if (!overlapsExisting) {
                        plots.push_back(candidate);
                        std::cout << "[SUCCESS] Added a Plot " << candidate.toString() << std::endl;
                    } 
                }
            }
        }
    }

    // Printing summary just once
    std::cout << "\n[TASK A] [Plots SUMMARY]\n";
    std::cout << "  Total plots created: " << plots.size() << "\n";
    std::cout << "  Skipped (touching wall): " << skipped_wall << "\n";
    std::cout << "  Skipped (too steep): " << skipped_slope << "\n";
    std::cout << "  Skipped (surface blocked): " << skipped_surface << "\n";
    std::cout << "  Skipped (too much water): " << skipped_water << "\n";
    std::cout << "  Skipped (overlap): " << skipped_overlap << "\n";
    

    if (plots.empty()) {
        std::cout << "[INFO] No plots were generated.\n";
    } else {
        std::cout << "[INFO] Valid plots found: " << plots.size() << std::endl;
        
    }

    return plots;
}
//terraoforming logic

void smoothPlotBorder(const Plot& plot, const mcpp::HeightMap& heightMap, mcpp::MinecraftConnection& mc, const mcpp::Chunk& villageChunk,  int& totalSmoothedPlot ) {
    const int border = plot.border;

    // Inner plot -actual flat area
    int innerMinX = plot.origin.x + border;
    int innerMaxX = plot.bound.x - border;
    int innerMinZ = plot.origin.z + border;
    int innerMaxZ = plot.bound.z - border;

    // intialising Outer limit for smoothing region (1 block further out from actual plot)
    int smoothMinX = plot.origin.x - 1;
    int smoothMaxX = plot.bound.x + 1;
    int smoothMinZ = plot.origin.z - 1;
    int smoothMaxZ = plot.bound.z + 1;

    //looping thru every block around, just outside the plot 
    for (int x = smoothMinX; x <= smoothMaxX; ++x) {
        for (int z = smoothMinZ; z <= smoothMaxZ; ++z) {

            bool skip = false; // whether to skip or not 
            // if x,z is inside plot's area skip 
            if (x >= innerMinX && x <= innerMaxX && z >= innerMinZ && z <= innerMaxZ) {
                skip = true;
            }

            if(!skip){
                // Calculating distance from (x, z) to the inner plot edge
                int d = computeDistanceToPlotEdge(x, z, innerMinX, innerMaxX, innerMinZ, innerMaxZ);

                // Only smoothing up to the plot's border 
                if (d <= border) {
                    int terrainY = heightMap.get_worldspace({x, z});    //curr terrain height 
                    int targetY = plot.plotHeight;      //height of the flat plot 
                    //  ratio - closer to the plot = height blend
                    //if the block is right next to the plot edgde d is small hence blen =1 
                    //if block farther out from the edge d is large hence belnd = 0
                    float blend = 1.0 - (float)d / (border + 1);
                    //interpolating smoothly between teriana  and plot height 
                    int blendedY = std::round(terrainY + (targetY - terrainY) * blend);

                    // buidling up to the terrain height 
                    mc.setBlocks({x, 1, z}, {x, blendedY, z}, mcpp::Blocks::DIRT);
                    

                    
                }
            }
        }
    }

    ++totalSmoothedPlot; 
}



void terraform(std::vector<Plot>& plots, const mcpp::HeightMap& heightMap,const mcpp::Coordinate& village_origin, const mcpp::Chunk& villageChunk, bool testmode ) {
    if (plots.empty()) {
        std::cout << "[INFO] No plots to terraform.\n";
        return;
    }

   

    int totalTerraformed =0; 
    int totalSmoothedPlot = 0; 

    mcpp::MinecraftConnection mc;

    for (auto &plot : plots) {

        int innerMinX = plot.origin.x + plot.border;
        int innerMaxX = plot.bound.x - plot.border;
        int innerMinZ = plot.origin.z + plot.border;
        int innerMaxZ = plot.bound.z - plot.border;

        

        //determining the hight range within the plot min and max
        int globalTop = INT_MIN;
        int globalBottom = INT_MAX;

        for (int x = innerMinX; x <= innerMaxX; ++x) {
            for (int z = innerMinZ; z <= innerMaxZ; ++z) {
                int h = heightMap.get_worldspace({x, z});
                globalTop = std::max(globalTop, h);
                globalBottom = std::min(globalBottom, h);
            }
        }
        //fatten ground till highest height within plot
        int flattenY = globalTop  ;
        
        int yHigh = globalTop + 8; //to clear upper space
        int yLow = std::max(1, globalBottom - 15); ///starting from bottom
        

        for (int x = innerMinX ; x <= innerMaxX ; ++x) {
            for (int z = innerMinZ; z <= innerMaxZ; ++z) {
                // Filling ground with dirt up to flattenY (highest height within plot)
                mc.setBlocks({x, yLow, z}, {x, flattenY  , z}, mcpp::Blocks::STONE);

                // // clearing space above plot to air 
                mc.setBlocks({x, flattenY + 1 , z}, {x, yHigh, z}, mcpp::Blocks::AIR);
            }
        }

       
        //Record the final flat height for this plot
        plot.plotHeight = flattenY;


         ++totalTerraformed; //increment total terraformed plots

        
        //assigning entrance for the plot here as the height changes with terraforming. 
        int border = plot.border;   
        int innerX = plot.plotLength;   //getting plot's length
        int innerZ = plot.plotWidth;    //getting plot's width
   

        int plotCenterX = (plot.origin.x + plot.bound.x) / 2;   //gettin plot's centre for x-oordinate
        int plotCenterZ = (plot.origin.z + plot.bound.z) / 2;   //getting plot's centre for z-oordinate
        //calculating distance from village centre to the plot
        int dx = village_origin.x - plotCenterX;    //gets plot's x distance from village center
        int dz = village_origin.z - plotCenterZ;    //gets plot's z distance from village center  

        //determine main direction
        int entranceSide = 0; // 0=N  1=E 2=S 3=W

        //if distance difference for x > z the plot is more left/right from the village center, else its more to shifted upwards/downwards 
        if (std::abs(dx) > std::abs(dz)) {
             entranceSide = (dx > 0) ? 1 : 3; // East(right) or West(left)
        } 
        else {
            entranceSide = (dz > 0) ? 2 : 0; // South(down) or North(up)
        }

        //now giving randomness 
        //it will generate random offset along the edge of the plot to avoid corners or always placing in the middle
        int offset;
        //if in testmode , assigning entrance deterministically
        if(testmode){
            offset = 2 ; //to stay from corners
            offset += 2;    //incrementing predictably  
            if(offset>8){
                offset =2; //reset 
            }

        }
        else{
            //if north or south 
            if (entranceSide == 0 || entranceSide == 2){ 
                offset = 2 + rand() % std::max(1, innerX / 2 - 2); //adding +2 to avoid corners. 
            }
            //if east or west 
            else {
                offset = 2 + rand() % std::max(1, innerZ / 2 - 2);
            }
        }

        mcpp::Coordinate entrance;

        if (entranceSide == 0){
            entrance = {plot.origin.x + border + offset, flattenY, plot.origin.z + border};// North
        }    
        else if (entranceSide == 1){
            entrance =  {plot.bound.x - border, flattenY, plot.origin.z + border + offset}; // East
        }
        else if (entranceSide == 2){
            entrance = {plot.origin.x + border + offset, flattenY, plot.bound.z - border}; // South
        }
        else {
            entrance ={plot.origin.x + border, flattenY, plot.origin.z + border + offset}; // West
        }

        plot.entrance = entrance;
        plot.valid = true;

        std::cout << "[INFO] Assigned entrance at (" 
                << entrance.x << "," << entrance.y << "," << entrance.z
                << ") on side " << entranceSide << std::endl;

        
        smoothPlotBorder(plot,heightMap, mc, villageChunk,totalSmoothedPlot);
       

    
    }
    //clearing every air to prevent dirt blocks on top of the plot after smoothing.
    for (auto &plot : plots) {
        int innerMinX = plot.origin.x + plot.border;
        int innerMaxX = plot.bound.x - plot.border;
        int innerMinZ = plot.origin.z + plot.border;
        int innerMaxZ = plot.bound.z - plot.border;
        int yHigh = plot.plotHeight + 8;  // clear a bit above final flat height

        for (int x = innerMinX; x <= innerMaxX; ++x) {
            for (int z = innerMinZ; z <= innerMaxZ; ++z) {
                mc.setBlocks({x, plot.plotHeight + 1, z}, {x, yHigh, z}, mcpp::Blocks::AIR);
            }
        }
    }


    //add print statemnt to say how many terraofmred plots
    std::cout << "[INFO] " << totalTerraformed << " Plots have been terraformed.\n";
    std::cout << "[INFO] " << totalSmoothedPlot << " Plots have been smoothed.\n";
}

// place_wall logic 

void place_wall(const mcpp::Coordinate& origin,int village_size,const mcpp::HeightMap& heightMap,const std::vector<Plot>& plots) {
    mcpp::MinecraftConnection mc;
    // Skiping if no valid plots found
    if (plots.empty()) {
        std::cout << "[INFO] No valid plots found. Walls not placed.\n";
        return;
    }

    // getting wall boundaries
    int half_size = village_size / 2;
    int min_x = origin.x - half_size;
    int max_x = origin.x + half_size;
    int min_z = origin.z - half_size;
    int max_z = origin.z + half_size;

    
    //load chunk arounf village size. 
    mcpp::Chunk chunk = getBlockChunk(min_x,max_x,min_z,max_z,plots,heightMap,mc,village_size,origin);

    const int wall_height = 4;  // placing 4 blocks - 3 stone + 1 slab

    std::cout << "[INFO] Placing village walls around "
              << "(" << min_x << "," << min_z << ") to ("
              << max_x << "," << max_z << ")\n";
    
   

    //Buildijg walls on all four sides
    //loopps thru x -oordinate s
    for (int x = min_x; x <= max_x; ++x) {
        buildWallColumn(x, min_z,wall_height,mc,heightMap,chunk); // North
        buildWallColumn(x, max_z,wall_height,mc,heightMap,chunk); // South
    }

    //loops thru z-oordinates
    for (int z = min_z; z <= max_z; ++z) {
        buildWallColumn(min_x, z,wall_height,mc,heightMap,chunk); // West
        buildWallColumn(max_x, z,wall_height,mc,heightMap,chunk); // East
    }

    
    
    std::cout << "[INFO] Walls placed around (" << origin.x << ", " << origin.z
              << ") of size " << village_size << std::endl;



}

//Waypoint logic

 //if plot size < 5 it will geenrate 1 and if >=6 it will generate 2 and so on if mutiple of 3
std::vector<mcpp::Coordinate> setWaypoint(const std::vector<Plot>& plots,const mcpp::HeightMap& heightMap,const mcpp::Coordinate& village_origin,const mcpp::Coordinate& villageMin,
    const mcpp::Coordinate& villageMax,
    const mcpp::MinecraftConnection& mc,
    bool testmode){

    std::vector<mcpp::Coordinate> waypoints;
    
    if (plots.empty()) {
        std::cout << "[INFO] No plots available for waypoint generation.\n";
        return waypoints;
    }
    //if a single plot cant generate a waypoint as there is no plot to compare. 
    if(plots.size() == 1 ){
        std::cout << "[INFO] Single Plot Found, No waypoint generated.\n";
        return waypoints; 
    }

    int targetCount = std::max(1, static_cast<int>(plots.size() / 3));
    int generated = 0;

    // Track which plots are already grouped
    std::vector<bool> used(plots.size(), false);

    // Helper  to calculate distance between two plots
    auto distanceSq = [](const Plot& a, const Plot& b) {
        mcpp::Coordinate ca = a.getCentre();    //gets centre for plot a
        mcpp::Coordinate cb = b.getCentre();    //gets centre  for plot b 
        int dx = ca.x - cb.x;   //gets distance x 
        int dz = ca.z - cb.z;   //gets distance z
        return dx * dx + dz * dz; // squared distance 
    };

    bool stop = false; //used to stop outer loop when enoigh waypoint generated

    //grouping 3 nearest plots and stoping 
    for (size_t i = 0; i < plots.size() && !stop; i++) {
        if (!used[i]) {     //if plot i not in used vector then process
            std::vector<Plot> group;    //group vector
            group.push_back(plots[i]);  //push it into group 
            used[i] = true; //set the i to true to indicate  its true 

             // Find two closest unused plots to plots[i]
            for (int g = 0; g < 2; g++) {   //just two more plots needed
                int nearestIndex = -1;  
                int nearestDistance = INT_MAX;  //max distance 

                for (size_t j = 0; j < plots.size(); j++) { //loop thru plot size
                    // Skip already used plots or the same one
                    bool skipFlag = false;
                    if (used[j] || j == i) { //if the plot is used or the plot is same as the one we added. skip 
                        skipFlag = true;
                    }

                    if (!skipFlag) {    //if not then process
                        int distance = distanceSq(plots[i], plots[j]);  //get distance from current plot to the potential candidtae plot
                        if (distance < nearestDistance) {   //will find smallest distance while looping thru all the plots 
                            nearestDistance = distance;
                            nearestIndex = static_cast<int>(j); //keeps setting the index of the nearest plot  
                        }
                    }
                }
                // If we found a valid nearest plot, add it to the group
                if (nearestIndex != -1) {
                    group.push_back(plots[nearestIndex]);   //add the nearest plot from i to group 
                    used[nearestIndex] = true;  //set that plot index to true to indicates its true
                }
            }
        

            //summing each plot's coordinates to get centre (for every 3 plots)
            int sum_x = 0;
            int sum_z = 0;
            for (const Plot& p : group) {   //for through group vector
                auto c = p.getCentre();
                sum_x += c.x;   //gets plot's centre-x and z
                sum_z += c.z;
            }
            int cx = sum_x / static_cast<int>(group.size());
            int cz = sum_z / static_cast<int>(group.size());
            int cy = heightMap.get_worldspace({cx, cz});
            mcpp::Coordinate candidate = {cx, cy, cz};  

            // Check if the position is valid (not inside a plot or outside village)
            bool invalid = isInsidePlotBoundaries(candidate, plots, heightMap, villageMin, villageMax, mc);
            mcpp::Coordinate validCandidate = candidate;
   
            // In test mode, move predictably if invalid
            if (testmode && invalid) {
                bool found = false;
                for (int dx = 0; dx <= 15 && !found; dx += 1) {
                    for (int dz = 0; dz <= 15 && !found; dz += 1) {
                        mcpp::Coordinate test = {cx + dx, 0, cz + dz};
                        test.y = heightMap.get_worldspace({test.x, test.z});
                        if (!isInsidePlotBoundaries(test, plots, heightMap, villageMin, villageMax, mc)) {
                            validCandidate = test;
                            invalid = false;
                            found = true;
                        }
                    }
                }
            }

            // If not in testmode, check random nearby area
            if (!testmode && invalid) {
                int radius = 20;
                bool found = false;
                for (int dx = -radius; dx <= radius && !found; dx++) {
                    for (int dz = -radius; dz <= radius && !found; dz++) {
                        mcpp::Coordinate test = {cx + dx, 0, cz + dz};
                        test.y = heightMap.get_worldspace({test.x, test.z});
                        if (!isInsidePlotBoundaries(test, plots, heightMap, villageMin, villageMax, mc)) {
                            validCandidate = test;
                            invalid = false;
                            found = true;
                        }
                    }
                }
            }
            
            //if not inside any plot adding as waypoint 
            if (!invalid) { //if found or invalid = false then add. 
               
                 waypoints.push_back(validCandidate);
                ++generated;
                std::cout << "[INFO] Added waypoint at ("
                  << validCandidate.x << "," << validCandidate.y << ","
                  << validCandidate.z << ")\n";
            } 
            else {
                std::cout << "[INFO] No valid waypoint found near group " << i / 3 << ".\n";
            }

            // exiting if we meet the target to save time
            if (generated >= targetCount) {
                i = plots.size();  // end the outer loop (break)
            }
        }

        
    }
    if (waypoints.empty()) {
        std::cout << "[INFO] No valid waypoints could be generated\n";
    }


    return waypoints; 



} 