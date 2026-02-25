#include "utils.h"

void print_command_line_arguments(int loc_x, int loc_z, int village_size, int plot_border, int seed, bool testmode) {
    std::cout << "Command Line Arguments: " << std::endl ;
    std::cout << "\t Location (x,z) : (" << loc_x << ", " << loc_z << ")" << std::endl ;
    std::cout << "\t Village Size : " << village_size << std::endl ;
    std::cout << "\t Plot Border : " << plot_border << std::endl ;
    std::cout << "\t Seed : " << seed << std::endl ;
    std::cout << "\t Testmode : " << testmode << std::endl ;
}
void print_student_details() {
    std::cout << "Student 1 - Task A: [Vraj] - [S4176645] -  [Vrxj] " << std::endl ;
    std::cout << "Student 2 - Task B: [Vansh] - [S4171147] - [Vansh2150] " << std::endl ;
    std::cout << "Student 3 - Task C: [Ricardo] - [S4092145] - [imarikx] " << std::endl ;
}

//TASK_A HELPER METHODS 

//to check if plots overlap
bool plotsOverlap(const Plot &a, const Plot &b, const int plot_border){
 //getting a's inner plot sizes

    int a_min_x = a.origin.x + a.border;                         // left inclusive
    int a_max_x = a_min_x + a.plotLength - 1;                    // right inclusive

    int a_min_z = a.origin.z + a.border;                         // top inclusive
    int a_max_z = a_min_z + a.plotWidth - 1;                     // bottom inclusive

  
    //getting b's inner plot sizes
    int b_min_x = b.origin.x + b.border;
    int b_max_x = b_min_x + b.plotLength - 1;

    int b_min_z = b.origin.z + b.border;
    int b_max_z = b_min_z + b.plotWidth - 1;

    //keeping a buffer of 2 blocks to avoid touching each other.
    if (a_max_x + 2 < b_min_x || b_max_x  + 2< a_min_x) return false;
    if (a_max_z + 2 < b_min_z || b_max_z + 2 < a_min_z) return false;
    return true;

}

//to check for tree block
bool isTreeBlock(mcpp::BlockType block) {
    return block.id == mcpp::Blocks::OAK_WOOD.id ||
           block.id == mcpp::Blocks::BIRCH_WOOD.id ||
           block.id== mcpp::Blocks::SPRUCE_WOOD.id ||
           block.id == mcpp::Blocks::JUNGLE_WOOD.id ||
           block.id == mcpp::Blocks::BIRCH_LEAVES.id ||
           block.id == mcpp::Blocks::OAK_LEAVES.id ||
           block.id== mcpp::Blocks::SPRUCE_LEAVES.id ||
           block.id == mcpp::Blocks::JUNGLE_LEAVES.id ;
           
}

//to get slope/height difference wihtin plot
int getSlopeDifference(const mcpp::MinecraftConnection& mc, const mcpp::HeightMap& heightMap, const Plot& plot,const int plot_border) {
    int minY = 1000;
    int maxY = -1000;

    //looping through plot size and checking each block height to get real height difference 
    for (int x = plot.origin.x + plot_border; x <= plot.bound.x - plot_border; ++x) {
        for (int z = plot.origin.z + plot_border; z <= plot.bound.z - plot_border; ++z) {
            int surfaceY = heightMap.get_worldspace({x, z});    //has the curr height at x,z
            
            if (surfaceY < minY) {   //storing minY 
                minY = surfaceY;
            }
            if (surfaceY > maxY) {   //storring maxY
                maxY = surfaceY;
            }
        }
    }

    return maxY - minY; //returning difference 
}

//check if plot is clear at the height of building
bool isPlotClearAtHeight(const mcpp::MinecraftConnection& mc, const mcpp::HeightMap& heightMap, const Plot& plot,const mcpp::Chunk& chunk) {
    
    const int buildingHeight = 8;   //building height will be 8 blocks 

    int minX = plot.origin.x;
    int maxX = plot.bound.x;
    int minZ = plot.origin.z;
    int maxZ = plot.bound.z;

    bool isValid = true;

    // Looping through all border positions of the plot and if one returns false then no point looping and hence return 
    for (int x = minX; x <= maxX && isValid; ++x) { 
        for (int z = minZ; z <= maxZ && isValid; ++z) {
            
            bool isBorder = (x == minX || x == maxX || z == minZ || z == maxZ); //check if its x or z is part of plot border. 

            if (isBorder) {
                int groundY = heightMap.get_worldspace({x, z}); //get curr height at x,z
                int yTop = groundY + buildingHeight;  //groundY + 8

                int y = groundY;    //y = currheight
                //loop till yTop and until isValid = true so that we exit loop 
                while (y <= yTop && isValid) { 
                    mcpp::BlockType block = chunk.get_worldspace({x, y, z});    //get block at x,y,z

                    // Only allowing natural/air blocks
                    bool isNatural =
                        block.id == mcpp::Blocks::AIR.id ||
                        block.id == mcpp::Blocks::GRASS.id ||
                        block.id  == mcpp::Blocks::DIRT.id  ||
                        block.id  == mcpp::Blocks::STONE.id  ||
                        block.id  == mcpp::Blocks::SAND.id  ||
                        block.id  == mcpp::Blocks::GRAVEL.id  ||
                        block.id  == mcpp::Blocks::STILL_WATER.id  ||
                        block.id  == mcpp::Blocks::FLOWING_WATER.id  ||
                        block.id  == mcpp::Blocks::TALL_GRASS.id  ||
                        block.id == mcpp::Blocks::SNOW.id||
                        block.id == mcpp::Blocks::SNOW_BLOCK.id||
                        block.id  == mcpp::Blocks::DOUBLE_TALLGRASS.id ;

                    if (!isNatural) {
                        isValid = false;
                    }

                    y = y + 1;  //keep going up 
                }
            }
        }
    }

    return isValid;
}

// counting water blocks inside plot (not including border ) 
int countWaterBlocks(const mcpp::MinecraftConnection& mc, const mcpp::HeightMap& heightMap, const Plot& plot,const mcpp::Chunk& chunk, const int plot_border) {
    int waterCount = 0;
    
    for (int x = plot.origin.x + plot_border ; x < plot.bound.x - plot_border; ++x) {
        for (int z = plot.origin.z + plot_border; z < plot.bound.z - plot_border; ++z) {
            int y = heightMap.get_worldspace({x, z});   //gets curr height
            mcpp::BlockType block = chunk.get_worldspace({x, y, z}); //check curr block
        
            bool isWater = block.id == mcpp::Blocks::STILL_WATER.id || block == mcpp::Blocks::FLOWING_WATER.id;
            if (isWater) {
                waterCount++;
            }
        }
    }

    return waterCount;
}


//smoothing  plot 
//using formula provided by the assignment 
int computeDistanceToPlotEdge(int x, int z, int innerMinX, int innerMaxX, int innerMinZ, int innerMaxZ) {
    // Distance outside the plot border region
    int dx = 0;
    if (x < innerMinX){
        dx = innerMinX - x; //distance from left(border) to the plot
    }
    else if (x > innerMaxX){
        dx = x - innerMaxX; //distance from right(border) to the plot 
    }

    int dz = 0;
    if (z < innerMinZ) {
        dz = innerMinZ - z; //distance form below plot
    }
    else if (z > innerMaxZ) {
        dz = z - innerMaxZ; //distance above plot 
    }

    // taking max for dx or dz for a "sqaure" right outside the plot 
    return std::max(dx, dz);
}

//helper function for place_walls
//to build the walls for each column
void buildWallColumn (int x, int z, int wall_height,mcpp::MinecraftConnection& mc,const mcpp::HeightMap& heightMap,mcpp::Chunk& chunk) {
        int groundY = heightMap.get_worldspace({x, z}); //getting ground height
        
        // Build 3 stone blocks
        mc.setBlocks({x, groundY, z}, {x, groundY + 3, z}, mcpp::Blocks::STONE);

        // Place top slab
        mc.setBlock({x, groundY+4, z}, mcpp::Blocks::STONE_SLAB);
 };

 //gets chunk 
mcpp::Chunk getBlockChunk(const int min_x,const int max_x,const int min_z, const int max_z,const  std::vector<Plot>& plot,const mcpp::HeightMap& heightMap,
                          const mcpp::MinecraftConnection& mc,int village_size,const mcpp::Coordinate& origin){
    
    //get the lowest and highest height within the plot and using that to generate chunk within plot. 
    int yBottom = INT_MAX;
    int yTop = INT_MIN;
    for (int x = min_x; x <=  max_x; ++x) {
        for (int z = min_z; z <= max_z; ++z) {
            int h = heightMap.get_worldspace({x, z});
            if (h < yBottom) {
                yBottom = h ;
            } 
            if (h > yTop) {
                yTop = h ;
            }
        }
    }
    mcpp::Coordinate c1 = {min_x, yBottom, min_z};
    mcpp::Coordinate c2 = {max_x, yTop, max_z};
    mcpp::Chunk chunk = mc.getBlocks(c1, c2);

    return chunk;
}

//waypoint logic
//to check if waypoint coordinate is inside plot boundaries, not touching village wall and isnt water
bool isInsidePlotBoundaries(const mcpp::Coordinate& candidate,
                                     const std::vector<Plot>& plots,
                                     const mcpp::HeightMap& heightMap,
                                     const mcpp::Coordinate& villageMin,
                                     const mcpp::Coordinate& villageMax,
                                     const mcpp::MinecraftConnection& mc) {
    // Check if candidate is inside any plot or its border
    for (const auto& p : plots) {
        if (candidate.x >= p.origin.x && candidate.x <= p.bound.x &&
            candidate.z >= p.origin.z && candidate.z <= p.bound.z) {
            return true; // inside a plot or border then invalid
        }
    }

    // Check if touches or crosses the village wall
    if (candidate.x <= villageMin.x || candidate.x >= villageMax.x ||
        candidate.z <= villageMin.z || candidate.z >= villageMax.z) {
        return true; // outside/too close to wall then invalid
    }

    //check if water 
    int y = heightMap.get_worldspace({candidate.x, candidate.z});
    mcpp::BlockType block = mc.getBlock({candidate.x, y, candidate.z});
    if (block.id == mcpp::Blocks::STILL_WATER.id ||
        block.id == mcpp::Blocks::FLOWING_WATER.id) {
        return true; //if water then invalid 
    }

    return false; //valid spot
}

