#include "task_b.h"
#include "plots.h"
#include <vector>
#include <iostream>
#include <mcpp/mcpp.h>
#include <cstdlib>
#include <ctime>

#include <array>


extern std::vector<Plot> allPlots;

static const int height = 5;
static std::vector<std::array<int,5>>allrooms;


void Subdivision(mcpp::MinecraftConnection &mc, int x, int y, int z, int len, int wid,bool testmode, int seed ) {
const int minimum_size = 4;
if (len < minimum_size*2 +1 && wid < minimum_size*2 +1 ) {
    // stops when the room is too small to split therefore stores the size of the room
    allrooms.push_back({x, y, z, len, wid});

    std::cout << "\t Room size is at least " << len << " by " << wid << std::endl;
  return;
}
bool splitX;
if(testmode){
    srand(seed);
    splitX = rand() % 2; // randomly decide to split vertically or horizontally
}
else {
    splitX = rand() % 2; // randomly decide to split vertically or horizontally
}

if (len < minimum_size * 2 + 1){
  splitX = false;
}
else if ( wid < minimum_size * 2 + 1){
  splitX = true;
}




// only if splitx is true
if (splitX) {
int maxSplit = len - minimum_size -1;
if(minimum_size > maxSplit) {
      allrooms.push_back({x, y, z, len, wid});
 return;
}
int Split = minimum_size + rand() % (maxSplit - minimum_size +1);
int DivX = x + Split;
// horizontal split
for (int i = 0; i < wid; ++i) {
  for (int j = y; j < y + height; ++j) {
    mc.setBlock(mcpp::Coordinate(DivX, j, z + i), mcpp::Blocks::WHITE_CONCRETE);
  }
}
//first left part
Subdivision(mc, x, y, z, Split , wid,testmode,seed);
//first right part
Subdivision(mc, DivX + 1, y, z, len - Split - 1, wid,testmode,seed);
}
else {
int maxSplit = wid - minimum_size -1;
if(minimum_size > maxSplit) {
    allrooms.push_back({x, y, z, len, wid});
 return;
}
int Split = minimum_size + rand() % (maxSplit - minimum_size +1);
int DivZ = z + Split;
// vertical split
for (int i = 0; i < len; ++i) {
  for (int j = y; j < y + height; ++j) {
    mc.setBlock(mcpp::Coordinate(x + i, j, DivZ), mcpp::Blocks::WHITE_CONCRETE);
  }
}
// leftside
Subdivision(mc, x, y, z, len , Split,testmode,seed);
//rightside
Subdivision(mc, x, y, DivZ + 1, len, wid - Split - 1,testmode,seed);
}
std::cout << "\t Subdividing the interior..." << std::endl ;
}

static std::vector<std::array<int, 2>> doorsPlaced; 
void place_doors(mcpp::MinecraftConnection &mc, int y) {

  std::cout << "\t placing doors ..." << std::endl;

    for (size_t i = 0; i < allrooms.size(); ++i) {
        for (size_t j = i + 1; j < allrooms.size(); ++j) {

            // room1
            int x1 = allrooms[i][0];
            int z1 = allrooms[i][2];
            int len1 = allrooms[i][3];
            int wid1 = allrooms[i][4];

            // room2
            int x2 = allrooms[j][0];
            int z2 = allrooms[j][2];
            int len2 = allrooms[j][3];
            int wid2 = allrooms[j][4];


            // xaxis adjacency
            if (x1 + len1 + 1 == x2 || x2 + len2 + 1 == x1) {
                int overlapStartZ;
                if (z1 > z2)
                    overlapStartZ = z1;
                else
                    overlapStartZ = z2;

                int endZ1 = z1 + wid1;
                int endZ2 = z2 + wid2;
                int overlapEndZ;
                if (endZ1 < endZ2)
                    overlapEndZ = endZ1;
                else
                    overlapEndZ = endZ2;

                if (overlapEndZ - overlapStartZ > 2) {
                    int doorZ = overlapStartZ + 1 + rand() % (overlapEndZ - overlapStartZ - 2);
                    int doorX;
                    if (x1 + len1 + 1 == x2)
                        doorX = x1 + len1;
                    else
                        doorX = x2 + len2;

                    // Checking duplicates
                    bool exists = false;
                    for (size_t k = 0; k < doorsPlaced.size(); ++k) {
                         if (doorsPlaced[k][0] == doorX && doorsPlaced[k][1] == doorZ) {
                         exists = true;
      
                        }
                    }

                  if (!exists) {
    // Clear 2-block space
    mc.setBlock(mcpp::Coordinate(doorX, y, doorZ), 0);
    mc.setBlock(mcpp::Coordinate(doorX, y + 1, doorZ), 0);

bool eastWest = (x1 + len1 + 1 == x2 || x2 + len2 + 1 == x1);

    if (eastWest) {
        mc.setBlock(mcpp::Coordinate(doorX, y + 1, doorZ), mcpp::BlockType(64, 8)); // upper
    mc.setBlock(mcpp::Coordinate(doorX, y, doorZ), 64);                          // lower
    } else {
        
    mc.setBlock(mcpp::Coordinate(doorX, y + 1, doorZ), mcpp::BlockType(64, 11)); // upper
        mc.setBlock(mcpp::Coordinate(doorX, y, doorZ), mcpp::BlockType(64, 3));      // lower
    }

    doorsPlaced.push_back({doorX, doorZ});
}


                }
            }

            // zaxis adjacency
            if (z1 + wid1 + 1 == z2 || z2 + wid2 + 1 == z1) {
                int overlapStartX;
                if (x1 > x2)
                    overlapStartX = x1;
                else
                    overlapStartX = x2;

                int endX1 = x1 + len1;
                int endX2 = x2 + len2;
                int overlapEndX;
                if (endX1 < endX2)
                    overlapEndX = endX1;
                else
                    overlapEndX = endX2;

                if (overlapEndX - overlapStartX > 2) {
                    int doorX = overlapStartX + 1 + rand() % (overlapEndX - overlapStartX - 2);
                    int doorZ;
                    if (z1 + wid1 + 1 == z2)
                        doorZ = z1 + wid1;
                    else
                        doorZ = z2 + wid2;

                    // Checking duplicates or if it already exists
                    bool exists = false;
                    for (size_t k = 0; k < doorsPlaced.size(); ++k) {
                        if (doorsPlaced[k][0] == doorX && doorsPlaced[k][1] == doorZ) {
                        exists = true;
                     }
                    }

                if (!exists) {
    // Clear 2-block space
    mc.setBlock(mcpp::Coordinate(doorX, y, doorZ), 0);
    mc.setBlock(mcpp::Coordinate(doorX, y + 1, doorZ), 0);

    bool eastWest = (x1 + len1 + 1 == x2 || x2 + len2 + 1 == x1);

    if (eastWest) {
       
    mc.setBlock(mcpp::Coordinate(doorX, y + 1, doorZ), mcpp::BlockType(64, 8)); // upper
        mc.setBlock(mcpp::Coordinate(doorX, y, doorZ), 64);                          // lower
    } else {
        
    mc.setBlock(mcpp::Coordinate(doorX, y + 1, doorZ), mcpp::BlockType(64, 11)); // upper
        mc.setBlock(mcpp::Coordinate(doorX, y, doorZ), mcpp::BlockType(64, 3));      // lower
    }

    doorsPlaced.push_back({doorX, doorZ});
}


                }
            }
        }
    }
}


bool isDoorWay(int x, int z, const std::vector<std::array<int, 2>> &doorsPlaced) {
   for (auto &door : doorsPlaced) {
        if (door[0] == x && door[1] == z) {
           
            return true;
        }
    }
    return false;
}


void place_furniture(mcpp::MinecraftConnection &mc, int y){

  std::cout << "\t placingfurniture ..." << std::endl;
    for(size_t i =0; i<allrooms.size();++i){
        int x = allrooms[i][0];
        int z = allrooms[i][2];
        int len = allrooms[i][3];
        int wid = allrooms[i][4];
        //Living room furniture
  
        if(i == 0){

            for(int i=0; i<len; i++){
               for(int j=0; j<wid; j++){
                if(!isDoorWay(x + i, z + j, doorsPlaced)) {
                   mc.setBlock(mcpp::Coordinate(x + i, y, z + j), mcpp::Blocks::RED_CARPET);
               }
            }
           }
if(!isDoorWay(x + 1, z + 2, doorsPlaced)) {
           mc.setBlock(mcpp::Coordinate(x + 1, y, z + 2), mcpp::Blocks::DARK_OAK_WOOD);
}
if(!isDoorWay(x + 1, z + 2, doorsPlaced)) {
           mc.setBlock(mcpp::Coordinate(x + 1, y + 1, z + 2), mcpp::Blocks::DARK_OAK_WOOD);
}
if(!isDoorWay(x + 1, z + 2, doorsPlaced)) {
           mc.setBlock(mcpp::Coordinate(x + 2, y + 1, z + 2), mcpp::Blocks::DARK_OAK_WOOD);
}
if(!isDoorWay(x + 3, z + 2, doorsPlaced)) {
           mc.setBlock(mcpp::Coordinate(x + 3, y + 1, z + 2), mcpp::Blocks::DARK_OAK_WOOD);
}
if(!isDoorWay(x + 3, z + 2, doorsPlaced)) {
           mc.setBlock(mcpp::Coordinate(x + 3, y, z + 2), mcpp::Blocks::DARK_OAK_WOOD);
}

if(!isDoorWay(x + 2, z + 1, doorsPlaced)) {
           mc.setBlock(mcpp::Coordinate(x + 2, y , z + 1), mcpp::Blocks::DARK_OAK_WOOD);
}

if(!isDoorWay(x , z + 2, doorsPlaced)) {
            mc.setBlock(mcpp::Coordinate(x, y, z + 2), mcpp::Blocks::BOOKSHELF);
}
else{
    if(!isDoorWay(x , z + 2, doorsPlaced)) {
    mc.setBlock(mcpp::Coordinate(x+1, y, z + 2), mcpp::Blocks::BOOKSHELF);
}
}
    
        }

        //Kitchen furniture
        else if(i == 1){
           // make the floor stone 
            y=y-1;
            for(int i=0; i<len; i++){
               for(int j=0; j<wid; j++){
                   mc.setBlock(mcpp::Coordinate(x + i, y, z + j), mcpp::Blocks::STONE);
               }
           }
           y=y+1;
if(!isDoorWay(x, z, doorsPlaced)) {
           mc.setBlock(mcpp::Coordinate(x, y, z ), mcpp::Blocks::	BLACK_CONCRETE);
           mc.setBlock(mcpp::Coordinate(x, y+1, z), mcpp::Blocks::	WHITE_CARPET);
}
else{
     mc.setBlock(mcpp::Coordinate(x+1, y, z ), mcpp::Blocks::	BLACK_CONCRETE);
           mc.setBlock(mcpp::Coordinate(x+1, y+1, z), mcpp::Blocks::	WHITE_CARPET);
}
if(!isDoorWay(x , z+1, doorsPlaced)) {
            mc.setBlock(mcpp::Coordinate(x , y, z+1), mcpp::Blocks::	BLACK_CONCRETE);
            mc.setBlock(mcpp::Coordinate(x, y+1, z+1), mcpp::Blocks::	WHITE_CARPET);
}
else{
          mc.setBlock(mcpp::Coordinate(x , y, z+2), mcpp::Blocks::	BLACK_CONCRETE);
            mc.setBlock(mcpp::Coordinate(x, y+1, z+2), mcpp::Blocks::	WHITE_CARPET);
}
            if(!isDoorWay(x, z + 3, doorsPlaced)) {
            mc.setBlock(mcpp::Coordinate(x, y, z+3), mcpp::Blocks::	CAULDRON);
            }

        }
        //Bedroom furniture
        else if(i ==2){

            mc.setBlock(mcpp::Coordinate(x+1, y, z), mcpp::Blocks::	BED);
            for(int i=0; i<len; i++){
               for(int j=0; j<wid; j++){
                     mc.setBlock(mcpp::Coordinate(x + i, y, z + j),  mcpp::Blocks::	BLUE_CARPET);
               }
           }

mcpp::BlockType bedFoot(26, 2);  
mcpp::BlockType bedHead(26, 10);  

mc.setBlock(mcpp::Coordinate(x + 1, y, z + 1), bedFoot);
mc.setBlock(mcpp::Coordinate(x + 1, y, z + 2), bedHead);

mc.setBlock(mcpp::Coordinate(x + 1, y - 1, z + 1), mcpp::Blocks::WHITE_CONCRETE);
mc.setBlock(mcpp::Coordinate(x + 1, y - 1, z + 2), mcpp::Blocks::WHITE_CONCRETE);




mc.setBlock(mcpp::Coordinate(x + len - 2, y, z + 1), mcpp::Blocks::CHEST);


        }
        //Bathroom furniture
        else if(i ==3){
           
            y=y-1;
            for(int i=0; i<len; i++){
               for(int j=0; j<wid; j++){
            mc.setBlock(mcpp::Coordinate(x + i, y, z + j), mcpp::Blocks::QUARTZ_BLOCK);
               }
              }
              y=y+1;
              if(!isDoorWay(x, z, doorsPlaced) || !isDoorWay(x+1, z, doorsPlaced)){
            mc.setBlock(mcpp::Coordinate(x, y, z), mcpp::Blocks::WHITE_CONCRETE);
            mc.setBlock(mcpp::Coordinate(x+1, y , z), mcpp::Blocks::HOPPER);	
            mc.setBlock(mcpp::Coordinate(x, y + 1, z), mcpp::Blocks::WHITE_CONCRETE);
          mc.setBlock(mcpp::Coordinate(x+1, y + 1, z), mcpp::Blocks::IRON_TRAPDOOR);
              }
              else{
                    if(!isDoorWay(x, z+1, doorsPlaced)|| !isDoorWay(x, z+2, doorsPlaced)){
            mc.setBlock(mcpp::Coordinate(x, y, z+1), mcpp::Blocks::WHITE_CONCRETE);
            mc.setBlock(mcpp::Coordinate(x, y , z+1), mcpp::Blocks::HOPPER);
            mc.setBlock(mcpp::Coordinate(x, y + 1, z+2), mcpp::Blocks::WHITE_CONCRETE);
            mc.setBlock(mcpp::Coordinate(x, y + 1, z+2), mcpp::Blocks::IRON_TRAPDOOR);
                    }
                }
                    
              

for (int i = 0; i < 3; ++i) {
    for (int j = 0; j < 2; ++j) {
        if(!(i == 1 && j == 1)) {
            if(!isDoorWay(x + i, z + j, doorsPlaced)) {
            mc.setBlock(mcpp::Coordinate(x + 1 + i, y, z + wid - 2 + j), mcpp::Blocks::QUARTZ_BLOCK);
            }
        }
    }
}
if(!isDoorWay(x+3, z, doorsPlaced)) {
            mc.setBlock(mcpp::Coordinate(x+3, y, z), mcpp::Blocks::CAULDRON);
}
else{
    if(!isDoorWay(x+2, z, doorsPlaced)) {
            mc.setBlock(mcpp::Coordinate(x+2, y, z), mcpp::Blocks::CAULDRON);
}
}
        }
            
        
    else{
            for(int i=0; i<len; i++){
               for(int j=0; j<wid; j++){
                if(!isDoorWay(x + i, z + j, doorsPlaced)) {
                     mc.setBlock(mcpp::Coordinate(x + i, y, z + j),  mcpp::Blocks::	BLUE_CARPET);
                }
               }
           }

mcpp::BlockType bedFoot(26, 2);  
mcpp::BlockType bedHead(26, 10);  

mc.setBlock(mcpp::Coordinate(x + 1, y, z + 1), bedFoot);
mc.setBlock(mcpp::Coordinate(x + 1, y, z + 2), bedHead);

mc.setBlock(mcpp::Coordinate(x + 1, y - 1, z + 1), mcpp::Blocks::WHITE_CONCRETE);
mc.setBlock(mcpp::Coordinate(x + 1, y - 1, z + 2), mcpp::Blocks::WHITE_CONCRETE);
mc.setBlock(mcpp::Coordinate(x + len - 2, y, z + 2), mcpp::Blocks::DARK_OAK_WOOD);


mc.setBlock(mcpp::Coordinate(x + len - 2, y, z + 1), mcpp::Blocks::CHEST);

        }
    }
}



void build_buildings(bool testmode, int seed) {
    mcpp::MinecraftConnection mc;
    if(testmode){
         srand(seed);
    }
    else{
        srand(time(NULL));
    }




for (size_t i = 0; i < allPlots.size(); i++) {
    
    Plot &plot = allPlots[i];
        if (plot.valid) {
            
        int border;
if (plot.border > 0) {
    border = plot.border;
} else {
    border = 1;
}
        int build_x = plot.origin.x + border;
        int build_z = plot.origin.z + border;
        int length  = (plot.bound.x - plot.origin.x + 1) - 2 * border;
        int width   = (plot.bound.z - plot.origin.z + 1) - 2 * border;

int build_y = mc.getHeight(mcpp::Coordinate2D(build_x, build_z));






//BASE
for(int i=0; i<length; i++){
  for(int j=0; j<width; j++){
     mc.setBlock(mcpp::Coordinate(build_x+i,build_y,build_z+j), mcpp::Blocks::WHITE_CONCRETE);
  }
}




int border_y = build_y + 1;
for(int y = border_y; y< border_y + height; ++y){
   for (int x = build_x; x < build_x + length; ++x) {
     mc.setBlock(mcpp::Coordinate(x, y, build_z), mcpp::Blocks::WHITE_CONCRETE);                // front side
     mc.setBlock(mcpp::Coordinate(x, y, build_z + width - 1), mcpp::Blocks::WHITE_CONCRETE);   // back side
}
}
for(int y = border_y; y< border_y + height; ++y){
for (int z = build_z; z < build_z + width; ++z) {
     mc.setBlock(mcpp::Coordinate(build_x, y, z), mcpp::Blocks::WHITE_CONCRETE);                // left side
     mc.setBlock(mcpp::Coordinate(build_x + length - 1, y, z), mcpp::Blocks::WHITE_CONCRETE);   // right side
}
}

std::cout << "\t Building the exterior of the buildings..." << std::endl ;
allrooms.clear();
Subdivision(mc, build_x + 1, border_y, build_z + 1, length - 2, width - 2,testmode,seed);

std::cout << "\t Doing some interior decorating..." << std::endl ;
place_doors(mc, border_y);

place_furniture(mc, border_y);



// WINDOWS
int window_height = 2;
int start_offset = 2;  
int window_width = 2; 
int skip_width = 2;    


for (int x = build_x + start_offset; x < build_x + length - 1; x += window_width + skip_width) {
    for (int y = border_y + 1; y < border_y + 1 + window_height; ++y) {  // leave 1 block above base
        for (int i = 0; i < window_width && x + i < build_x + length - 1; ++i) {
            mc.setBlock(mcpp::Coordinate(x + i, y, build_z), mcpp::Blocks::GLASS);
        }
        for (int i = 0; i < window_width && x + i < build_x + length - 1; ++i) {
            mc.setBlock(mcpp::Coordinate(x + i, y, build_z + width - 1), mcpp::Blocks::GLASS);
        }
    }
}



for (int z = build_z + start_offset; z < build_z + width - 1; z += window_width + skip_width) {
    for (int y = border_y + 1; y < border_y + 1 + window_height; ++y) {  
        for (int i = 0; i < window_width && z + i < build_z + width - 1; ++i) {
            mc.setBlock(mcpp::Coordinate(build_x, y, z + i), mcpp::Blocks::GLASS);
        }
        for (int i = 0; i < window_width && z + i < build_z + width - 1; ++i) {
            mc.setBlock(mcpp::Coordinate(build_x + length - 1, y, z + i), mcpp::Blocks::GLASS);
        }
    }
}



// ROOF 
int roof = build_y + height + 1;

for (int i = 0; i < length; ++i) {
    for (int j = 0; j < width; ++j) {
        mc.setBlock(mcpp::Coordinate(build_x + i, roof, build_z + j), mcpp::Blocks::GRAY_CONCRETE);
    }
}
roof = roof + 1;

for (int i = 1; i < length - 1; ++i) {
    for (int j = 1; j < width - 1; ++j) {
        mc.setBlock(mcpp::Coordinate(build_x + i, roof, build_z + j), mcpp::Blocks::GRAY_CONCRETE);
    }
}
roof = roof + 1;

for (int i = 2; i < length - 2; ++i) {
    for (int j = 2; j < width - 2; ++j) {
        mc.setBlock(mcpp::Coordinate(build_x + i, roof, build_z + j), mcpp::Blocks::GRAY_CONCRETE);
    }
}

}
    }

//main entrance door
for (size_t i = 0; i < allPlots.size(); i++) {
   Plot &plot = allPlots[i];
mcpp::Coordinate entrance = plot.entrance;
    int doorX = entrance.x;
    int doorY = entrance.y+1;
    int doorZ = entrance.z;

    mc.setBlock(mcpp::Coordinate(doorX, doorY, doorZ), 0);
    mc.setBlock(mcpp::Coordinate(doorX, doorY + 1, doorZ), 0);
    
    mc.setBlock(mcpp::Coordinate(doorX+1, doorY, doorZ), 0);
    mc.setBlock(mcpp::Coordinate(doorX+1, doorY + 1, doorZ), 0);
    

    mc.setBlock(mcpp::Coordinate(doorX, doorY, doorZ), 0);
    mc.setBlock(mcpp::Coordinate(doorX, doorY + 1, doorZ), 0);
    

    bool eastWest = (entrance.x == plot.origin.x || entrance.x == plot.bound.x);

       if (eastWest) {
    mc.setBlock(mcpp::Coordinate(doorX, doorY, doorZ + 1), 0);      
    mc.setBlock(mcpp::Coordinate(doorX, doorY + 1, doorZ + 1), 0);   
} else {
    mc.setBlock(mcpp::Coordinate(doorX + 1, doorY, doorZ), 0);       
    mc.setBlock(mcpp::Coordinate(doorX + 1, doorY + 1, doorZ), 0);   
}


    if (eastWest) {
        mc.setBlock(mcpp::Coordinate(doorX, doorY + 1, doorZ), mcpp::BlockType(64, 8));
        mc.setBlock(mcpp::Coordinate(doorX, doorY, doorZ), mcpp::BlockType(64, 0));
    } else {
        mc.setBlock(mcpp::Coordinate(doorX, doorY + 1, doorZ), mcpp::BlockType(64, 11));
        mc.setBlock(mcpp::Coordinate(doorX, doorY, doorZ), mcpp::BlockType(64, 3));
    }
}

}