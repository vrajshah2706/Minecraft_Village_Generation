
#include <mcpp/mcpp.h>
#include <vector>
#include <iostream>
#include <ctime>

#include "plots.h"
#include "utils.h"
#include "task_a.h"
#include "task_b.h"
#include "task_c.h"
#include <climits>

int main(const int argc, const char *const *const argv) {
    print_student_details() ;
    
    mcpp::MinecraftConnection mc; 
    // Read command line arguments:
    //loc=352,-1129 or loc=-644 -447 
    //get postion of player 
    mcpp::Coordinate pos = mc.getPlayerPosition(); 
    int loc_x = pos.x; //default to player postion 
    int loc_z = pos.z ;   
    int village_size = 200 ;  //default
    int plot_border = 10;   //default
    int seed =  static_cast<int>(time(nullptr));    //using random seed (time)
    bool testmode = false ; //default

    bool unRecongnised = false; 
    // looping through all command-line arguments
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];

        //Location
        if (arg.rfind("--loc=", 0) == 0) {  //finding --loc=
            try {
                std::string coords = arg.substr(6); // removes "--loc="
                size_t commaPos = coords.find(','); //then finds comma
                if (commaPos == std::string::npos)
                    throw std::invalid_argument("missing comma");

                // loc_x = std::stoi(coords.substr(0, commaPos));  //gets x
                // loc_z = std::stoi(coords.substr(commaPos + 1)); //gets z
                std::string xs = coords.substr(0, commaPos);        // x part
                std::string zs = coords.substr(commaPos + 1);       // z part

                // Remove trailing spaces from zs oordinate only
                while (!zs.empty() && std::isspace(zs.back()))
                    zs.pop_back();
                

                loc_x = std::stoi(xs);
                loc_z = std::stoi(zs);
                


            } catch (...) {
                std::cout << "[ERROR] Invalid format for --loc (expected --loc=x,z)\n";
                return {};
            }
        }

        //Village Size
        else if (arg.rfind("--village-size=", 0) == 0) {
            try {
                village_size = std::stoi(arg.substr(15));//gets the value afer = 
            } catch (...) {
                std::cout << "[ERROR] Invalid value for --village-size (expected integer)\n";
                return {};
            }
        }

        //Plot Border
        else if (arg.rfind("--plot-border=", 0) == 0) {
            try {
                plot_border = std::stoi(arg.substr(14));
            } catch (...) {
                std::cout << "[ERROR] Invalid value for --plot-border (expected integer)\n";
                return {};
            }
        }

        //Seed
        else if (arg.rfind("--seed=", 0) == 0) {
            try {
                seed = std::stoi(arg.substr(7));
            } catch (...) {
                std::cout << "[ERROR] Invalid value for --seed (expected integer)\n";
                return {};
            }
        }

        //Testmode 
        else if (arg == "--testmode") {
            testmode = true;    //sets testmode to true
        }

        // Unrecognized
        else {
            unRecongnised = true; 
            std::cout << "[WARNING] Ignored unknown argument: " << arg << "\n";
        }
    }
    if(unRecongnised){
        std::cout <<"[ERROR] unreconginsed argument found check warning and retype\n";
        return {};
    }

    //validating values
    if (village_size < 50) {
        std::cout << "[ERROR] Invalid Village Size. Must be >= 50.\n";
        return {};
    }
    if (plot_border < 1) {
        std::cout << "[ERROR] Invalid Plot-Border Size. Must be greater than 0.\n";
        return {};
    }
    if (plot_border >= village_size) {
        std::cout << "[ERROR] Invalid Plot-Border Size. Cannot be >= village size.\n";
        return {};
    }

        

    print_command_line_arguments(loc_x, loc_z, village_size, plot_border, seed, testmode) ;


      
       
     
        // ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
        // Task A
        std::cout << "Task A: Finding Plots and Terraforming" << std::endl ;

        std::cout << "\t Finding plots..." << std::endl ;
        int x = loc_x; 
        int z = loc_z;
        int y = mc.getHeight({x,z}); //get highest non-air block at loc_x and loc_z

        // Final coordinate for the village center
        mcpp::Coordinate villageOrigin = {x, y, z};
        // Preloading HeightMap aroud Village size for performance
        int halfSize = village_size / 2;
        int minX = villageOrigin.x - halfSize;
        int maxX = villageOrigin.x + halfSize;
        int minZ = villageOrigin.z - halfSize;
        int maxZ = villageOrigin.z + halfSize;

        mcpp::HeightMap tempheightMap = mc.getHeights({minX, minZ}, {maxX, maxZ});  //temp height map to remove trees
        removeTrees(mc,minX,minZ,maxX,maxZ, tempheightMap); //calling remove trees function 
        
        //re-doing heightMap so that we get actuals heights after removal of trees 
        mcpp::HeightMap heightMap = mc.getHeights({minX, minZ}, {maxX, maxZ});  

        //loading chunk for block to pass into helper methods
        int yMin = -40; 
        int yMax = 200; 
        mcpp::Coordinate c1 = {minX, yMin, minZ};
        mcpp::Coordinate c2 = {maxX, yMax, maxZ};
        mcpp::Chunk villageChunk = mc.getBlocks(c1, c2);
        //task a testmode
        if (testmode) {
            std::cout << "[TEST MODE ENABLED] [TASK A]: Using deterministic behaviour.\n";
            srand(seed); // fixed seed for predictable random results  , gets it from user input or will be time 
            std::vector<Plot> plots = find_plots(villageOrigin, village_size, plot_border, testmode,heightMap,villageChunk) ;
            std::cout << "\t[TASK A] Doing some landscaping..." << std::endl ;
            terraform(plots,heightMap,villageOrigin,villageChunk,testmode ) ;    //passing vector and heightMap
            std::cout << "\t [TASK A] Placing a cool wall around the village..." << std::endl ;
            place_wall(villageOrigin,village_size,heightMap,plots) ;    
            std::cout << "\t [TASK A] Generating Waypoints..." << std::endl ;
            std::vector<mcpp::Coordinate> wayPoints =  setWaypoint(plots, heightMap, villageOrigin, {minX, villageOrigin.y, minZ}, {maxX, villageOrigin.y, maxZ}, mc,testmode);
            std::cout<<"\t TASK_A done \n ---------------------------------------------\n";
            // ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
            
          
            // // Task B
           
            std::cout << "Task B: Building Houses" << std::endl ;
            allPlots = plots;
            build_buildings(testmode,seed) ;


            // ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
            
            
            // Task C
  
            std::cout<<"---------------------------------------------\n";
            std::cout << "Task C: Building Paths" << std::endl ;

            // Step 1: Determine actual Y range from heightMap
            int width  = std::abs(maxX - minX) + 1;
            int depth  = std::abs(maxZ - minZ) + 1;
            int minY = INT_MAX;
            int maxY = INT_MIN;

            // generating a new heightmap after Task. A terraforming
            mcpp::HeightMap newheightMap = mc.getHeights({minX, minZ}, {maxX, maxZ});  
            

            // finding the y bounds from height map to pass into chunk.
            for (int j = 0; j < depth; ++j) {
                for (int i = 0; i < width; ++i) {
                    int h = newheightMap.get(i, j);
                    if (h < minY) minY = h;
                    if (h > maxY) maxY = h;
                }
            }

            //Retrieve all blocks within the village and height bounds and storing into a 3D vector of block ID's
            mcpp::Coordinate chunkStart = {minX, minY, minZ};
            mcpp::Coordinate chunkEnd   = {maxX, maxY, maxZ};
            mcpp::Chunk chunk = mc.getBlocks(chunkStart, chunkEnd);

            //Generate optimized 2D vector village heightmap
            std::vector<std::vector<int>> villageHeightMap = BuildVillageHeightMap(
                newheightMap, chunk, minY, maxY
            );

            std::cout << "Village heightmap generated successfully!" << std::endl;

            std::cout << "\t Connecting waypoints with a fancy path..." << std::endl ;

            // connecting all waypoints to other waypoints
            // if waypoints size is not more than 1, avoid calling function
            if (wayPoints.size() >= 2) {
                ConnectAllWaypoints(mc, wayPoints, villageHeightMap, minX, minZ);
            } else {
                std::cout << "Not enough waypoints to connect" << std::endl;
            }


            std::cout << "\t Connecting buildings to waypoints with more fancy paths..." << std::endl ; 
            // Connecting all building entrances to waypoints 
            // If at least one waypoint to connect to and one building to connect then we connect 
            if (wayPoints.size() >= 1 && plots.size() >= 1) { 
                ConnectAllBuildings(mc, wayPoints, plots, villageHeightMap, minX, minZ); 
            } else { 
                std::cout << "No waypoints for houses to connect to" << std::endl; 
            }


            return 0;
            

        } 
        else {
            srand(static_cast<unsigned int>(seed));
            // Insert finding plots here.
            std::cout << "\t[TASK A] Fidning Plots..." << std::endl ;

            std::vector<Plot> plots = find_plots(villageOrigin, village_size, plot_border, testmode,heightMap,villageChunk) ;
            
            std::cout << "\t[TASK A] Doing some landscaping..." << std::endl ;

            // Insert terraforming here.
            terraform(plots,heightMap,villageOrigin,villageChunk,testmode) ;    //passing vector and heightMap

            // Insert Placing a wall here.
            std::cout << "\t[TASK A] Placing a cool wall around the village..." << std::endl ;
            place_wall(villageOrigin,village_size,heightMap,plots) ;
            std::cout << "\t [TASK A] Generating Waypoints..." << std::endl ;
            std::vector<mcpp::Coordinate> wayPoints =  setWaypoint(plots, heightMap, villageOrigin, {minX, villageOrigin.y, minZ}, {maxX, villageOrigin.y, maxZ}, mc,testmode);
            std::cout<<"\t Task_A Done \n ---------------------------------------------\n";
            
           
            // // ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
            // // Task B
            std::cout << "Task B: Building Houses" << std::endl ;
            allPlots = plots;
            build_buildings(testmode,seed) ;


            // ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
            // Task C
  
            std::cout<<"---------------------------------------------\n";
            std::cout << "Task C: Building Paths" << std::endl ;

            // Determine actual Y range from heightMap
            int width  = std::abs(maxX - minX) + 1;
            int depth  = std::abs(maxZ - minZ) + 1;
            int minY = INT_MAX;
            int maxY = INT_MIN;

            // generating a new heightmap after Task. A terraforming
            mcpp::HeightMap newheightMap = mc.getHeights({minX, minZ}, {maxX, maxZ});  
            

            // finding the y bounds from height map to pass into chunk.
            for (int j = 0; j < depth; ++j) {
                for (int i = 0; i < width; ++i) {
                    int h = newheightMap.get(i, j);
                    if (h < minY) minY = h;
                    if (h > maxY) maxY = h;
                }
            }

            //Retrieve all blocks within the village and height bounds and storing into a 3D vector of block ID's
            mcpp::Coordinate chunkStart = {minX, minY, minZ};
            mcpp::Coordinate chunkEnd   = {maxX, maxY, maxZ};
            mcpp::Chunk chunk = mc.getBlocks(chunkStart, chunkEnd);

            //Generate optimized 2D vector village heightmap
            std::vector<std::vector<int>> villageHeightMap = BuildVillageHeightMap(
                newheightMap, chunk, minY, maxY
            );

            std::cout << "Village heightmap generated successfully!" << std::endl;

            std::cout << "\t Connecting waypoints with a fancy path..." << std::endl ;
            // connecting all waypoints to other waypoints
            // if waypoints size is not more than 1, avoid calling function
            if (wayPoints.size() >= 2) {
                ConnectAllWaypoints(mc, wayPoints, villageHeightMap, minX, minZ);
            } else {
                std::cout << "Not enough waypoints to connect" << std::endl;
            }


            std::cout << "\t Connecting buildings to waypoints with more fancy paths..." << std::endl ; 
            // Connecting all building entrances to waypoints 
            // If at least one waypoint to connect to and one building to connect then we connect 
            if (wayPoints.size() >= 1 && plots.size() >= 1) { 
                ConnectAllBuildings(mc, wayPoints, plots, villageHeightMap, minX, minZ); 
            } else { 
                std::cout << "No waypoints for houses to connect to" << std::endl; 
            }

            return 0;
         }
            
    
}
