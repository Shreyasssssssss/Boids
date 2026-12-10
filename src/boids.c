/*Naive Boids Algorithm: simulates boid flock using separation, alignment, and cohesion*/
#include "boids.h"
#include <stdlib.h>

//functionality: sets initial positions and velocities
//parameters: boids[] - array to store boids, count - number of boids to be initialized
void initBoids(boid boids[], cluster clusters[], int count){
    //creates count boids at random
    for (int i = 0; i < count; i++){
        float colorList[3][6] = {{1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f}, {0.0f, 1.0f, 0.0f, 1.0f, 1.0f, 0.0f}, {0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 1.0f}};
        boids[i].clusterId = 0;
        boids[i].proximityCategory = 0; //0 is noise, 1 is edge, 2 is core
        boids[i].neighborAmount[0] = 0.0;
        boids[i].neighborAmount[1] = 0.0;
        boids[i].neighborAmount[2] = 0.0;
        boids[i].fromCore = 0;
        boids[i].borderIds = (int*)calloc(256, sizeof(int));
        boids[i].checkForDuplicateLocal = (int*)calloc(count, sizeof(int));
        clusters[i].clusterIndex = i;

        for (int j = 0; j < 3; j++){

            //sets random position for boid within the box
            boids[i].position[j] = (float)rand()/(float)RAND_MAX * BOX_SIZE;

            //sets random velocity between -1 and 1
            boids[i].velocity[j] = (float)rand()/(float)RAND_MAX * 5.0f - 2.5f;
            //printf("boid in direc %d: %f\n", j, boids[i].velocity[j]);

            int colorVal = (i+5) % 6;
            clusters[i].colors[j] = colorList[j][colorVal];
        }
    }
    clusters[0].colors[0] = 0.5f;
    clusters[0].colors[1] = 0.5f;
    clusters[0].colors[2] = 0.5f;
}

//functionality: limits vector's magnitude without changing direction
//parameters: v - vector to modify, max - max allowed magnitude
void limitVector (vec3 v, float max){
    //calculates magnitude of v
    float magnitude = glm_vec3_norm(v);
    
    //modifies v to be within max
    if (magnitude > max){
        //translates v to unit vector, then scales by max
        glm_vec3_normalize(v);
        glm_vec3_scale(v, max, v);
    }
}

static void steerTowards(vec3 desiredDirection, vec3 currentVelocity, vec3 steering){
    float magnitude = glm_vec3_norm(desiredDirection);
    if (magnitude <= 1e-6f){
        glm_vec3_zero(steering);
        return;
    }

    vec3 desiredVelocity;
    glm_vec3_scale(desiredDirection, MAX_SPEED / magnitude, desiredVelocity);
    glm_vec3_sub(desiredVelocity, currentVelocity, steering);
    limitVector(steering, MAX_FORCE);
}

void removeValue(int listOfId[], int idValue){ //this is basically just arrayList remove for ints
    int removedIndex = 0;
    int i = 0;
    do{
        if(listOfId[i] == idValue){
            listOfId[i] = 0;
            removedIndex = i;
        }
        i++;
    }while(listOfId[i] != 0);
    if(removedIndex != 0){
    for(int j = removedIndex; j <= i; j++){
        listOfId[j] = listOfId[j+1];
    }
    }
}

int findValue(int listOfId[], int idValue){ //this is basically just arrayList remove for ints
    int i = 0;
    do{
        if(listOfId[i] == idValue){
            //printf("findValue worked for %d \n", idValue);
            return 1;
        }
        i++;
    }while(listOfId[i] != 0);
    return 0;
}

void removeDuplicate(int listOfId[], int length){ //removes duplicates within listOfId, when given its length (count);
    int i = 0;
    int index = 0;
    int currentlyFound[length];
    do{
        int j = 0;
        int wasRemoved = 0;
        do{
            if(currentlyFound[j] == listOfId[i]){
                removeValue(listOfId, currentlyFound[j]);
                wasRemoved = 1;
            }
            j++;
            
        }while(currentlyFound[length] != 0);
        if(!wasRemoved){
             currentlyFound[index] = listOfId[i];
             index++;   
        }
        i++;
    }while(listOfId[i] != 0);
}

int combineArrays(int currentArray[], int currentArrayLength, int count, int newArray[]){ //adds [# terms, terms, 0] array to currentArray w/ unique terms, returns # new terms
    int newTerms = 0;
    int tempArray[count]; //creates a temporary array
    for(int i = 0; i < currentArrayLength; i++){
        tempArray[i] = currentArray[i];
    }
    for(int i = currentArrayLength; i < currentArrayLength + newArray[0]; i++){
        if(findValue(currentArray,newArray[i-currentArrayLength+1]) == 0){
            tempArray[currentArrayLength+newTerms] = newArray[i-currentArrayLength+1];
            newTerms++;
        }
    }
    currentArray = tempArray;
    return newTerms;
}

int* trimArray(int currentArray[], int count, int newArray[]){ //convert array from [# new boids, boids, 0] form into just a list of new boids
    for(int i = 1; currentArray[i] != 0; i++){
        newArray[i-1] = currentArray[i];
    }
    return newArray;
}


/*inputs:
boids (bird list), hasBeenColored (should be global for all, 1 at index if boid @ index has been colored, 0 otherwise), current (current boid looking for neighbors), core(the boid that started the process)*/
/*
checks each boid neighboring current, and colors (+ adds to hasBeenColored) if edge; else, adds to int* and marks hasBeenColored
*/
int* partRecursiveCheck(boid boids[], boid next[], int hasBeenColored[], int count, int current, int core, int *dupIndex, int tempArray[]){ //takes in a
    if(current == core){
        printf("current is core in part recursive check \n");
        boids[core].checkForDuplicateLocal[*dupIndex] = core;
        *dupIndex++; //the first element of the checkForDuplicateLocal (which is saved in core boid) will be the core boid id itself
    }     
        for(int i = 0; tempArray[i] != 0; i++){ //clear tempArray
            tempArray[i] = 0;
        } 
        int tempArrayIndex = 1; //index of new boids, starting from 1 and going up (0 is reserved for tempArrayNewBoids)
        for(int j = 0; boids[current].borderIds[j] != 0; j++){ //for every boid around the current boid
                //fprintf(stdout, "%d ", boids[current].borderIds[j]);
                int curEdge = boids[current].borderIds[j];
                printf("checking edge %d \n", curEdge);
                if(hasBeenColored[curEdge] == 0 && findValue(boids[core].checkForDuplicateLocal, curEdge) == 0){ //if not in checkForDuplicateLocal nor hasBeenColored;
                    if(boids[curEdge].proximityCategory == 2){ //and also another core point
                        printf("returning as core point \n");
                        tempArray[tempArrayIndex] = curEdge; //add to tempArray at tempArrayIndex, and increment
                        //printf("added %d to checkForDuplicate at %d (primary) \n", boids[5].checkForDuplicateLocal[dupIndex], dupIndex);
                        tempArrayIndex++;
                        printf("returned as core point \n");
                    }
                    else{ //if not, since we're only doing this process for cores, we assume proximityValue of 1 and set curEdge to 1 more than current and clusterId to that of core
                        printf("returning as edge point \n");
                        boids[curEdge].fromCore = boids[current].fromCore + 1;
                        boids[curEdge].clusterId = boids[core].clusterId;
                        hasBeenColored[curEdge] = 1;
                        printf("returns as edge point \n");
                    }
                    
                }     
        }
        tempArray[0] = tempArrayIndex - 1;
        printf("returning tempArray with index %d \n", tempArray[0]);
        return tempArray;
}

//takes in the values of the current boids of layer, and outputs the next layer of boids in cluster
int* layerRecursiveCheck(boid boids[], boid next[], int hasBeenColored[], int count, int current[], int core, int *dupIndex, int tempArray[], int layerArray[]){
    int layerArrayLength; //and its length
    for(int i = 0; layerArray[i] != 0; i++){ //clear layerArray
            layerArray[i] = 0;
        }
    printf("start of layer recursive check \n");
    for(int index = 0; current[index] != 0; index++){
        tempArray = partRecursiveCheck(boids, next, hasBeenColored, count, current[index], core, dupIndex, tempArray); //this gets the current layer's new border boids
        printf("gets index %d of current vals in layer \n", index);
        if(tempArray[0] == 0){ //if we have a tempArray initialized with no new boids, we ignore it
            printf("index returns null, terminate \n");
            continue;
        }
        if(index == 0){
            printf("index is zero, setting this trimmed array to layerArray \n");
            layerArrayLength = tempArray[0];
            printf("layerArrayLength is initially %d \n", layerArrayLength);
            layerArray = trimArray(tempArray, count, tempArray); //else, trim the array to just boid vals
        }
        else{
            printf("layer is NOT zero, concatinating to current layerArray \n");
            int layerArrayIncrease = combineArrays(layerArray, layerArrayLength, count, tempArray);
            layerArrayLength += layerArrayIncrease;
            printf("layerArrayIncrease is %d \n", layerArrayIncrease);
        }
    }
    printf("at end of layer, layerArrayLength is %d \n", layerArrayLength);
    if(layerArrayLength > 1 && layerArrayLength < count){
    for(int i = 0; i < layerArrayLength; i++){//integrate the new boids in layerArray into the cluster
        printf("initializing %d to cluster \n", layerArray[i]);
        boids[i].clusterId = boids[core].clusterId;
        boids[i].fromCore = boids[current[0]].fromCore + 1;
        boids[core].checkForDuplicateLocal[*dupIndex] = layerArray[i];
        hasBeenColored[layerArray[i]] = 1;
        *dupIndex++;
    }
    }
    return layerArray;
}

void fullRecursiveCheck(boid boids[], boid next[], int hasBeenColored[], int count, int core, int *dupIndex, int tempArray[], int layerArray[]){
    printf("gets to full recursive check \n");
    int *allRecursiveCheck;
    int initValues[count];
    initValues[0] = core;
    printf("initializes values for full recursive check \n");
    allRecursiveCheck = layerRecursiveCheck(boids, next, hasBeenColored, count, initValues, core, dupIndex, tempArray, layerArray);
    printf("gets layer from layerRecursiveCheck \n");
    int run = 1;
    while(run > 0 && run < 10){
    if(allRecursiveCheck[0] == 0){
        printf("layer returns null, terminating \n");
        break;
    }
    else{
        printf("goes to next layer \n");
        allRecursiveCheck = layerRecursiveCheck(boids, next, hasBeenColored, count, allRecursiveCheck, core, dupIndex, tempArray, layerArray);
        run++;
    }
    }
}

//functionality: updates each boid's position
/*parameters: boids[] - array of current boids, next[] - array of updated boids, 
count - number of updates/boids, dt - time taken for each simulation step */
void updateBoids(boid boids[], boid next[], cluster clusters[], int count, int *clusterIndex, float dt){
    int neighborArray[count];
    for (int i = 0; i < count; i++){
        vec3 separation = {0.0f, 0.0f, 0.0f};
        vec3 alignment = {0.0f, 0.0f, 0.0f};
        vec3 cohesion = {0.0f, 0.0f, 0.0f};
        int neighbors = 0;
        

        //compare current boid with every other boid
        for (int j = 0; j < count; j++){
            //continue if equal because it's not a neighbor of itself
            if (i==j){continue;}

            float distance = glm_vec3_distance(boids[i].position, boids[j].position);

            //counts number of neighbors the current boid has
            if (distance < DETECTION_RADIUS){
                /*if(neighbors > 256){
                    fprintf(stderr, "neighbors reached 256 for a boid \n");
                    boids[i].borderIds = (int*)realloc(boids[i].borderIds, (1024*sizeof(int)));
                }*/
                boids[i].borderIds[neighbors] = j;
                neighbors++;

                //adds all neighboring birds' velocities
                glm_vec3_add(alignment, boids[j].velocity, alignment);

                //
                glm_vec3_add(cohesion, boids[j].position, cohesion);

                //avoids birds that are too close
                if (distance < SEPARATION_RADIUS && distance > 0.0f){
                    vec3 difference;
                    //calculates opposite direction from neighbor
                    glm_vec3_sub(boids[i].position, boids[j].position, difference);
                    //give closer birds a stronger influence
                    glm_vec3_normalize(difference);
                    glm_vec3_scale(difference, 1.0f / distance, difference);
                    //adds each neighbor's repulsion to total separation vector
                    glm_vec3_add(separation, difference, separation);
                }
            }
            else{
                removeValue(boids[i].borderIds, j);
            }
        }

        if(neighbors > 0){
            vec3 center;
            glm_vec3_scale(alignment, 1.0f / neighborArray[i], alignment);
            steerTowards(alignment, boids[i].velocity, alignment);

            glm_vec3_scale(cohesion, 1.0f / neighborArray[i], center);
            glm_vec3_sub(center, boids[i].position, cohesion);
            steerTowards(cohesion, boids[i].velocity, cohesion);

            if (glm_vec3_norm(separation) > 1e-6f){
                steerTowards(separation, boids[i].velocity, separation);
            }
        }
        //apply weight to each limited steering force
        glm_vec3_scale(cohesion, COHESION_WEIGHT, cohesion);
        glm_vec3_scale(alignment, ALIGNMENT_WEIGHT, alignment);
        glm_vec3_scale(separation, SEPARATION_WEIGHT, separation);

        //combine the 3 steering vectors
        vec3 acceleration;
        glm_vec3_add(separation, alignment, acceleration);
        glm_vec3_add(acceleration, cohesion, acceleration);
        limitVector(acceleration, MAX_FORCE);

        //update velocity using acceleration
        glm_vec3_scale(acceleration, dt, acceleration);
        glm_vec3_add(boids[i].velocity, acceleration, next[i].velocity);
        limitVector(next[i].velocity, MAX_SPEED);

        //update position using new velocity
        vec3 movement;
        glm_vec3_scale(next[i].velocity, dt, movement);
        glm_vec3_add(boids[i].position, movement, next[i].position);

        //keep boids inside the simulation box
        for (int k = 0; k < 3; k++){
            if (next[i].position[k] < 0.0f){
                //printf("bounce recorded \n");
                next[i].position[k] = 0.0f;
                next[i].velocity[k] *= -1;
            }
            else if (next[i].position[k] > BOX_SIZE){
                //printf("bounce recorded \n");
                next[i].position[k] = BOX_SIZE;
                next[i].velocity[k] *= -1;
            }
        }

        neighborArray[i] = neighbors;
    }

        //next[i].proximityCategory = 0;
        //printf("makes it to DBScan\n");
    int hasBeenColored[count];
    int idOfCurrentCore = 0;
    for(int i = 0; i < count; i++){
        hasBeenColored[i] = 0;
    }
    for(int i = 0; i < count; i++){ //checks for no neighbors (noise) and core points first
        if(neighborArray[i] == 0){
            //printf("registers noise \n");
            boids[i].proximityCategory = 0;
            boids[i].clusterId = 0;
            hasBeenColored[i] = 1;
        }
        else if (neighborArray[i] > 0){
            if(neighborArray[i] >= 4 && !hasBeenColored[i]){
                printf("found core boid %d \n", i);
                boids[i].proximityCategory = 2;
            }
         
    }
}
    for(int i = 0; i < count; i++){ //checks for edge points next
        if (!hasBeenColored[i] && boids[i].proximityCategory != 2){
                for(int k = 0; boids[i].borderIds[k] != 0; k++){
                    if(boids[boids[i].borderIds[k]].proximityCategory == 2){
                        printf("boid %d found to be edge to %d \n", i, boids[i].borderIds[k]);
                        boids[i].proximityCategory = 1;
                        break;
                    } 
                }
                if(boids[i].proximityCategory != 1){
                        boids[i].proximityCategory = 0;
                        boids[i].clusterId = 0;
                        hasBeenColored[i] = 1;
                }
            }
         
    }
    for(int i = 0; i < count; i++){ //now runs coloring from core points
    if(!hasBeenColored[i]){
            if(boids[i].proximityCategory == 2){
                printf("attempts to start a DBScan recursive w/ boid #%d \n", i);
                printf("list of borderIds w/ proximityVals for core: [");
                for(int k = 0; boids[i].borderIds[k] != 0; k++){
                    printf(" boid: %d and proximityValue: %d", boids[i].borderIds[k], boids[boids[i].borderIds[k]].proximityCategory);
                }
                printf(" ] \n");
                int tempArray[count];
                int tempLayerArray[count];
                int core = i;
                boids[i].fromCore = 0;
                int dupIndex = 0;
                printf("initializes vars for DBScan recursive\n");
                if(boids[i].clusterId == 0){
                    int hasNeighbor = 0;
                    printf("gets to neighbor color loop \n");
                    for(int j = 0; boids[i].borderIds[j] != 0; j++){
                        if(boids[boids[i].borderIds[j]].clusterId != 0){
                            printf("attempts to read border's clusterId \n");
                            boids[i].clusterId = boids[boids[i].borderIds[j]].clusterId;
                            printf("assigns clusterId from neighbors \n");
                            hasNeighbor = 1;
                            break;
                        }
                    }
                    if(!hasNeighbor && idOfCurrentCore != 0){
                        printf("attempts to read clusterIndex \n");
                        boids[i].clusterId = boids[idOfCurrentCore].clusterId + 1;
                        printf("boid #%d is now colorIndex %d \n", i, *clusterIndex);
                        idOfCurrentCore = i;
                        printf("idOfCurrentCore is set \n");
                    }
                    else if(!hasNeighbor && idOfCurrentCore == 0){
                        boids[i].clusterId = 1;
                        idOfCurrentCore = i;
                        printf("idOfCurrentCore is set (init) \n");
                    }
                }

                fullRecursiveCheck(boids, next, hasBeenColored, count, core, &dupIndex, tempArray, tempLayerArray);
                for(int j = 0; boids[i].borderIds[j] != 0; j++){
                    boids[i].borderIds[j] = 0;
                }
                printf("successfully terminated \n");
            }
    } 
    }

    for(int i = 0; i < count; i++){
        next[i].neighborAmount[0] = clusters[boids[i].clusterId].colors[0] - ((float)(boids[i].fromCore) * 0.1f);
        next[i].neighborAmount[1] = clusters[boids[i].clusterId].colors[1] - ((float)(boids[i].fromCore) * 0.1f);
        next[i].neighborAmount[2] = clusters[boids[i].clusterId].colors[2] - ((float)(boids[i].fromCore) * 0.1f);
        //printf("color of #%d: %f %f %f \n", i, next[i].neighborAmount[0], next[i].neighborAmount[1], next[i].neighborAmount[2]);
    }

    /*for(int i = 0; i < count; i++){
        checkForDuplicate[i] = 0;
    }*/

    /*int hasBeenColored[count];
    for(int i = 0; i < count; i++){
        hasBeenColored[i] = 0;
    }
    for(int i = 0; i < count; i++){
        next[i].proximityCategory = 0;
        int prevId = next[i].clusterId;
        next[i].clusterId = 0;
        if(neighborArray[i] == 0){
            next[i].proximityCategory = 0;
            next[i].clusterId = 0;
            hasBeenColored[i]++;
        }
        else if (neighborArray[i] > 0){
            if(neighborArray[i] >= 4){
                next[i].proximityCategory = 2;
                int k = 0;
                int hasSwitched = 0;
                do{
                    if(boids[boids[i].borderIds[k]].proximityCategory == 2){
                        if(hasBeenColored[i] && !hasBeenColored[boids[i].borderIds[k]]){
                            boids[boids[i].borderIds[k]].clusterId = boids[i].clusterId;
                            hasBeenColored[boids[i].borderIds[k]]++;
                        }
                    }
                }while(boids[i].borderIds[k] != 0);
                if(!hasSwitched){
                    if(prevId == 0){
                        boids[i].clusterId = (int)((float)rand()/(float)RAND_MAX*50.0f+1.0f);
                        hasBeenColored[i]++;
                    }
                    else{
                        boids[i].clusterId = prevId;
                        hasBeenColored[i]++;
                    }
                }
            }
            else{
                for(int k = 0; boids[i].borderIds[k] != 0; k++){
                    if(boids[boids[i].borderIds[k]].proximityCategory == 2){
                        boids[i].proximityCategory = 1;
                        boids[i].clusterId = boids[boids[i].borderIds[k]].clusterId;
                        hasBeenColored[i]++;
                        break;
                    }
                }
            }
        }*/

        for(int i = 0; i < count; i++){
            boids[i].fromCore = 0;
        }
        
    }
