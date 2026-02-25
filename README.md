[![Review Assignment Due Date](https://classroom.github.com/assets/deadline-readme-button-22041afd0340ce965d47ae6ef1cefeee28c7c493a6346c4f15d667ab976d596c.svg)](https://classroom.github.com/a/L2RIlY3N)
# COSC2804_2502_A3


## Team Members

Task A. {Vraj Shah} - {s4176645@student.rmit.edu.au} - {Vrxj}

Task B. {Vansh Patel} - { s4171157@student.rmit.edu.au} - {vansh2150}

Task C. {Ricardo Azanes} - {s4092145@student.rmit.edu.au} - {imarikx}

## Assumption
- after executing the code if you see black screen in mineraft please teleport to the ground level (or break your way through top) as the player might be underground due to terraforming or smoothing or plot generation (this is just in same cases). 
- keeping minimum village size as 50 and plot border as 1, less then minimum will generate error
- if you get out of range  for chunk thats becasue i am using yMin = -30 and max=150, so a cave below the minimum height might generate this error. and for heightMap just using village total size. 

## Test
-- using minecaft word seed=1
- NOTE: task_b doesn't have deterministic testing when in testmode (it just uses seed) therefore you have to set Seed value=1 when in testmode to acheive same expected output for task b but task_a and task_c will be the same (a and c has deterministic testing), only task b will differ when comparing with expout file if its without the seed value.  task_a and task_c has implemented deterministic testing so wihtout the seed it will produce the same output.
- in some cases +-2 for plots ("[TEST MODE] Added plot") or counters ("[INFO] Skipped Plot ..(reason) ") in task_a when comparing .out to .expout file this is due to the world generation not the code and not sure on how to fix it.i've tried it mutiple times. 
- if you get error when doing --loc=x,z in command line then have the player at that same position as x,z and the code will use default x,z position instead of manually writting via command line (e.g --loc=x,z), this will work. we not sure whats wrong if you get this error ,this is only for certain coordinates. 
- when testing please use command line/terminal to get the input and put it into to .out file to check with the .expout file (e.g --testmode --seed=1) (if --loc=x,z doesnt work for some reason (it should) please teleport to the place and run without the argument as the default will be player's x & z)
- when putting it into testmode you might want to provide seed value to acheive same output or else the seed will use time as defaul value. this is cruicial to acheive same output as task_b or else it will differ when comparin to .expout file as task_b doesnt have deterministic testing.  
- for task_a i've made it so that it keeps the counter for the reasons as to why it skipped the plot (due to slope,water,touched village wall,block at plot height or plot overlap ) so that at last it prints the counter with the reasons to showcase that the functions works and have it as proof in my testing otherwise adding statements for each makes it prints too many times and makes the terminal clutter with statements. 
- for task_c, im aware that there is slight variance/randomness in waypoint generation and placement despite being in testmode. this is out of my control and i am unsure of how to work around it, but in the multiple times i have run my tests, given the set coordinates, it has not impacted the core feature being tested, however it may lead to slightly different villages in testing.
- for task_c, the word doc in which the photos are originally stored don't appear to load, so here is a link to a one drive folder containing the photo evdince as back up files, you can look at modification date of photos to see their upload before the deadline.
https://rmiteduau-my.sharepoint.com/:f:/g/personal/s4092145_student_rmit_edu_au/ErgQi-0CobJJoT4Mq8AzkWkBFC7zW1FiFfPy8uG0JQmOTg?e=maGfWi 
- PDF Form of Task_c photo evidence back up. In case all else fails, and these links do not work, I have uploaded the .pdf file into the testing folder of this repository.
https://rmiteduau-my.sharepoint.com/:b:/g/personal/s4092145_student_rmit_edu_au/EczHkfz17CtGgypUH1_yHrQBcp6Va1vU-l19l8Usr6kddw?e=2o8Vrm 


## Video
https://youtu.be/yJWMw-nlw9g?si=cfgE8wS5gnZIpIfE

## Word document for testing screenshots
- Access Type - People in RMIT Uni can access this link (please let us know if links doesn't work)
 [Word Link](https://rmiteduau-my.sharepoint.com/:w:/g/personal/s4176645_student_rmit_edu_au/ETZFbuQuXJJOiSCe8Mk1zhoBzLXBDj3O8URwMxBZRFNcOw?e=leWs6D)
- if images dont load use this pdf link to view
 [PDF Link](https://rmiteduau-my.sharepoint.com/:b:/g/personal/s4176645_student_rmit_edu_au/EQvW07kDlQdCiHcNJh-M6oQB8MMqKtRvAX4cn96Ot770cg?e=S3hCai)

## Contributions
Student #1 - {Vraj Shah}:
1. Input validation in main
2. removetrees() function in task_a.cpp
3. find_plots() function in task_a.cpp
4. Everything in plots.h  file
5. Everything in task_a.h file
6. Everything in plots.cpp file
7. smoothPlotBorder() function task_a.cpp
8. terraform() in plots.cpp file
9. place_wall() in plots.cpp file 
10. setWaypoint() in plots.cpp file
11. plotsOverlap(), isTreeBlock(), getSlopeDifference(), isPlotClearAtHeight(), countWaterBlocks() in utils.cpp
12. computeDistanceToPlotEdge(), buildWallColumn(), getBlockChunk(), isInsidePlotBoundaries() in utils.cpp


Student #2 - {Vansh Patel}:
1. everything in task_b.h file 
2. subdivison() in task_b.cpp 
3. placedoor() in taks_b.cpp
4. isDoorWay() in task_b.cpp
5. placeFurniture() in task_b.cpp
6. buildBuilding() in task_b .cpp

Student #3 - {Ricardo Azanes}:
1. Recording of minecraft video demonstration footage
2. Editing of video presentation
3. Everything in task_c.h
4. Everything in paths.h
5. Paths class in paths.cpp
6. BreadFirstSearch() in paths.cpp
7. BuildVillageHeightMap() in task_c.cpp
8. ConnectAllWaypoints() in task_c.cpp
9. ConnectAllBuildings() in task_c.cpp
10. SortWaypoints() in task_c.cpp
11. ConnectWaypoints() in task_c.cpp
12. ConnectBuildings() in task_c.cpp
13. BuildCostMap() in task_c.cpp
14. BuildPath() in task_c.cpp
15. PlacePathBlocks() in task_c.cpp
16. PathBridge() in task_c.cpp
17. PathStairs() in task_c.cpp
18. BuildLamp() in task_c.cpp

