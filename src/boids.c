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

int* trimArray(int currentArray[], int count){ //convert array from [# new boids, boids, 0] form into just a list of new boids
    int newArray[count];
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
int* partRecursiveCheck(boid boids[], boid next[], int hasBeenColored[], int count, int current, int core, int *dupIndex){ //takes in a
    if(current == core){
        boids[core].checkForDuplicateLocal[*dupIndex] = core;
        *dupIndex++; //the first element of the checkForDuplicateLocal (which is saved in core boid) will be the core boid id itself
    }       
        int tempArray[count]; //temporary array for current boid's edge boids
        int tempArrayIndex = 1; //index of new boids, starting from 1 and going up (0 is reserved for tempArrayNewBoids)
        for(int j = 0; boids[current].borderIds[j] != 0; j++){ //for every boid around the current boid
                //fprintf(stdout, "%d ", boids[current].borderIds[j]);
                int curEdge = boids[current].borderIds[j];
                if(hasBeenColored[curEdge] == 0 && findValue(boids[core].checkForDuplicateLocal, curEdge) == 0){ //if not in checkForDuplicateLocal nor hasBeenColored;
                    if(boids[curEdge].proximityCategory == 2){ //and also another core point
                    tempArray[tempArrayIndex] = curEdge; //add to tempArray at tempArrayIndex, and increment
                    //printf("added %d to checkForDuplicate at %d (primary) \n", boids[5].checkForDuplicateLocal[dupIndex], dupIndex);
                    tempArrayIndex++;
                    }
                    else{ //if not, since we're only doing this process for cores, we assume proximityValue of 1 and set curEdge to 1 more than current and clusterId to that of core
                    boids[curEdge].fromCore = boids[current].fromCore + 1;
                    boids[curEdge].clusterId = boids[core].clusterId;
                    hasBeenColored[curEdge] = 1;
                    }
                    
                }     
        }
        tempArray[0] = tempArrayIndex - 1;
        return tempArray;
}

//takes in the values of the current boids of layer, and outputs the next layer of boids in cluster
int* layerRecursiveCheck(boid boids[], boid next[], int hasBeenColored[], int count, int current[], int core, int *dupIndex){
    int* layerArray; //relative layer of recursion
    int layerArrayLength; //and its length
    for(int index = 0; current[index] != 0; index++){
        int* tempArray;
        tempArray = partRecursiveCheck(boids, next, hasBeenColored, count, current[index], core, dupIndex); //this gets the current layer's new border boids
        if(tempArray[0] == 0){ //if we have a tempArray initialized with no new boids, we ignore it
            continue;
        }
        if(index == 0){
            layerArrayLength = tempArray[0];
            layerArray = trimArray(tempArray, count); //else, trim the array to just boid vals
        }
        else{
        layerArrayLength += combineArrays(layerArray, layerArrayLength, count, tempArray);
        }
    }
    for(int i = 0; layerArray[i] != 0; i++){//integrate the new boids in layerArray into the cluster
        boids[i].clusterId = boids[core].clusterId;
        boids[i].fromCore = boids[current[0]].fromCore + 1;
        boids[core].checkForDuplicateLocal[*dupIndex] = layerArray[i];
        hasBeenColored[layerArray[i]] = 1;
        *dupIndex++;
    }
    return layerArray;
}

int fullRecursiveCheck(boid boids[], boid next[], int hasBeenColored[], int count, int current[], int core, int *dupIndex){
    int *allRecursiveCheck;
    int initValues[count];
    initValues[0] = core;
    allRecursiveCheck = layerRecursiveCheck(boids, next, hasBeenColored, count, initValues, core, dupIndex);
    int run = 1;
    while(run > 0 && run < 10){
    if(allRecursiveCheck[0] == 0){
        return 0;
    }
    else{
        allRecursiveCheck = layerRecursiveCheck(boids, next, hasBeenColored, count, allRecursiveCheck, core, dupIndex);
        run++;
    }
    }
    return 0;
}

//functionality: updates each boid's position
/*parameters: boids[] - array of current boids, next[] - array of updated boids, 
count - number of updates/boids, dt - time taken for each simulation step */
void updateBoids(boid boids[], boid next[], cluster clusters[], int count, float dt){
    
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
        //RGB Transition
        //float density = 0.1f + ((float)neighbors / (float)count);
        //if (density) { // Red to Orange
        //next[i].neighborAmount[0] = density + 0.33f;
        //next[i].neighborAmount[1] = density;
        //next[i].neighborAmount[2] = 0.1f;
        //}
        
        if(i == 5){ //THIS IS THE BETTER-WORKING IMPLEMENTATION OF RECURSIVE DBSCAN, UPDATE ALL ELSE LATER
            for(int n = 0; n < count; n++){
                boids[5].checkForDuplicateLocal[n] = 0;
            }
            fprintf(stdout, "boid #%d: proximityNum: %d    neighbors: %d   clusterId: %d   neighbor ids: ", i, next[i].proximityCategory, neighbors, next[i].clusterId);
            
            int dupIndex = 0;
            boids[5].checkForDuplicateLocal[dupIndex] = 5;
            dupIndex++;
            
            for(int j = 0; boids[i].borderIds[j] != 0; j++){
                fprintf(stdout, "%d ", boids[i].borderIds[j]);
                boids[5].checkForDuplicateLocal[dupIndex] = boids[i].borderIds[j];
                //printf("added %d to checkForDuplicate at %d (primary) \n", boids[5].checkForDuplicateLocal[dupIndex], dupIndex);
                dupIndex++;
            }
            fprintf(stdout, "\n");
            //fprintf(stdout, "neighbor IDs of neighbors to boid #%d excl repeat: \n", i);
            for(int j = 0; boids[i].borderIds[j] != 0; j++){
                int curPrimaryEdge = boids[i].borderIds[j];
                for(int k = 0; boids[curPrimaryEdge].borderIds[k] != 0; k++){
                    int curSecondaryEdge = boids[curPrimaryEdge].borderIds[k];
                    //float distanceCheck = glm_vec3_distance(boids[5].position, boids[curSecondaryEdge].position);
                    //fprintf(stdout, "%d: ", boids[curPrimaryEdge].borderIds[k]);
                    if(findValue(boids[5].checkForDuplicateLocal, curSecondaryEdge) == 0 /*&& distanceCheck < (2.0f*DETECTION_RADIUS)*/){
                        boids[5].checkForDuplicateLocal[dupIndex] = curSecondaryEdge;
                        //printf("added %d to checkForDuplicate at %d (secondary) \n", boids[5].checkForDuplicateLocal[dupIndex], dupIndex);

                        dupIndex++;
                        //fprintf(stdout, "%d", boids[curPrimaryEdge].borderIds[k]);

                        if(boids[boids[curPrimaryEdge].borderIds[k]].proximityCategory == 1){
                            //fprintf(stdout, " (edge)");
                        }
                        //fprintf(stdout, ", ")
                    }
                }
                
                //fprintf(stdout, "\n");
            }

            fprintf(stdout, "\n");

            printf("%d, ", dupIndex);
            printf("[ ");
            for(int n = 0; boids[5].checkForDuplicateLocal[n] != 0; n++){
                    printf(" %d, ", boids[5].checkForDuplicateLocal[n]);
                }
            printf(" ] \n");
        }
        //Color is based on amount of boids in a clustor

        //next[i].proximityCategory = 0;
        int hasBeenColored[count];
        if(neighbors == 0){
            next[i].proximityCategory = 0;
            next[i].clusterId = 0;
            //hasBeenColored[i] = 1;
        }
        else if (neighbors > 0){
            if(neighbors >= 4 && !hasBeenColored[i]){

            }
            else{
                if(!hasBeenColored[i]){
                for(int k = 0; boids[i].borderIds[k] != 0; k++){
                    if(boids[boids[i].borderIds[k]].proximityCategory == 2){
                        next[i].proximityCategory = 1;
                        next[i].clusterId = next[boids[i].borderIds[k]].clusterId;
                        //hasBeenColored[i] = 1;
                        //break;
                    } 
                }
                if(!hasBeenColored[i]){
                        next[i].proximityCategory = 0;
                        next[i].clusterId = 0;
                        //hasBeenColored[i] = 1;
                }
            }
            }
            vec3 center;
            glm_vec3_scale(alignment, 1.0f / neighbors, alignment);
            steerTowards(alignment, boids[i].velocity, alignment);

            glm_vec3_scale(cohesion, 1.0f / neighbors, center);
            glm_vec3_sub(center, boids[i].position, cohesion);
            steerTowards(cohesion, boids[i].velocity, cohesion);
        }

        if (glm_vec3_norm(separation) > 1e-6f){
            steerTowards(separation, boids[i].velocity, separation);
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
                next[i].position[k] = 0.0f;
                next[i].velocity[k] *= -1;
            }
            else if (next[i].position[k] > BOX_SIZE){
                next[i].position[k] = BOX_SIZE;
                next[i].velocity[k] *= -1;
            }
        }
        
        if(i < 5 && i != 0){
            next[i].neighborAmount[0] = clusters[i].colors[0];
            next[i].neighborAmount[1] = clusters[i].colors[1];
            next[i].neighborAmount[2] = clusters[i].colors[2];
        }
        else if(findValue(boids[5].checkForDuplicateLocal, i) == 0 && i != 5){
            next[i].neighborAmount[0] = clusters[0].colors[0];
            next[i].neighborAmount[1] = clusters[0].colors[1];
            next[i].neighborAmount[2] = clusters[0].colors[2];
        }else if(i == 5){
            next[i].neighborAmount[0] = 0.0f;
            next[i].neighborAmount[1] = 1.0f;
            next[i].neighborAmount[2] = 1.0f;
        }
        else if(findValue(boids[5].borderIds, i) == 1){
            next[i].neighborAmount[0] = 0.0f;
            next[i].neighborAmount[1] = 0.8f;
            next[i].neighborAmount[2] = 0.8f;
        }
        else{
            /*int hasBlueNeighbor = 0;
            for(int k = 0; boids[i].borderIds[k] == 0; k++){
                fprintf(stderr, "newline encounter \n");
                int curTertiaryEdge = boids[i].borderIds[k];
                fprintf(stderr, "looking for %d, ", curTertiaryEdge);
                int tempValue = findValue(boids[5].checkForDuplicateLocal, curTertiaryEdge);
                fprintf(stderr, "returns %d, ", tempValue);
                if(tempValue == 1){
                    
                    fprintf(stderr, "secondary edge was true! \n");
                    hasBlueNeighbor = 1;
                }
            }
            if(hasBlueNeighbor == 1){*/
                    next[i].neighborAmount[0] = 0.0f;
                    next[i].neighborAmount[1] = 0.6f;
                    next[i].neighborAmount[2] = 0.6f;
            /*   }
            else{
                    fprintf(stderr, "secondary edge failed :( \n");
                    next[i].neighborAmount[0] = clusters[0].colors[0];
                    next[i].neighborAmount[1] = clusters[0].colors[1];
                    next[i].neighborAmount[2] = clusters[0].colors[2];
            }*/
            
        }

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

        
    }
