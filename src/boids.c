/*Naive Boids Algorithm: simulates boid flock using separation, alignment, and cohesion*/
#include "boids.h"
#include <stdlib.h>

//functionality: sets initial positions and velocities
//parameters: boids[] - array to store boids, count - number of boids to be initialized
void initBoids(boid boids[], cluster clusters[], int count){
    //creates count boids at random
    for (int i = 0; i < count; i++){
        boids[i].clusterId = 0;
        boids[i].proximityCategory = 0; //0 is noise, 1 is edge, 2 is core
        boids[i].neighborAmount[0] = 0.0;
        boids[i].neighborAmount[1] = 0.0;
        boids[i].neighborAmount[2] = 0.0;
        boids[i].borderIds = (int*)calloc(256, sizeof(int));
        boids[i].checkForDuplicateLocal = (int*)calloc(count, sizeof(int));
        clusters[i].clusterIndex = i;

        for (int j = 0; j < 3; j++){

            //sets random position for boid within the box
            boids[i].position[j] = (float)rand()/(float)RAND_MAX * BOX_SIZE;

            //sets random velocity between -1 and 1
            boids[i].velocity[j] = (float)rand()/(float)RAND_MAX * 5.0f - 2.5f;
            //printf("boid in direc %d: %f\n", j, boids[i].velocity[j]);

            clusters[i].colors[j] = (float)rand()/(float)RAND_MAX * 0.6f + 0.2f;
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

void recursiveCheck(boid boids[], boid next[], int hasBeenColored[], int neighborArray[], int terminate, int avoidRepeat[], int count, int i){
    
    if(neighborArray[i] >= 4 && !hasBeenColored[i]){
                next[i].proximityCategory = 2;
                int k = 0;
                int hasSwitched = 0;
                if(boids[i].clusterId == 0){
                    next[i].clusterId = (int)((float)rand()/(float)RAND_MAX*100.0f+1.0f); //this should be changed to an incremental system soon
                }
                else{
                    next[i].clusterId = boids[i].clusterId; 
                }
                do{
                    if(boids[boids[i].borderIds[k]].proximityCategory == 2){
                        int isRepeat = 0;
                        int n = 0;
                        do{
                            if(avoidRepeat[n] == boids[i].borderIds[k]){
                                isRepeat = 1;
                            }
                            n++;
                        }while(avoidRepeat[n] != 0);
                        if(!isRepeat){
                        avoidRepeat[n] = boids[i].borderIds[k];
                        next[boids[i].borderIds[k]].clusterId = boids[i].clusterId;
                        recursiveCheck(boids, next, hasBeenColored, neighborArray, 0, avoidRepeat, count, boids[i].borderIds[k]);
                        hasBeenColored[boids[i].borderIds[k]] = 1;
                        }
                    }
                    k++;
                }while(boids[i].borderIds[k] != 0);
            }
}

//functionality: updates each boid's position
/*parameters: boids[] - array of current boids, next[] - array of updated boids, 
count - number of updates/boids, dt - time taken for each simulation step */
void updateBoids(boid boids[], boid next[], cluster clusters[], int count, float dt){
    for (int i = 0; i < count; i++){
        int neighborArray[count];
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
        neighborArray[i] = neighbors;
        //RGB Transition
        //float density = 0.1f + ((float)neighbors / (float)count);
        //if (density) { // Red to Orange
        //next[i].neighborAmount[0] = density + 0.33f;
        //next[i].neighborAmount[1] = density;
        //next[i].neighborAmount[2] = 0.1f;
        //}

        int isToggled[count];
        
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
                int avoidRepeat[count];
                next[i].proximityCategory = 2;
                //recursiveCheck(boids, next, hasBeenColored, neighborArray, 0, avoidRepeat, count, i);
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
        
        if(findValue(boids[5].checkForDuplicateLocal, i) == 0 && i != 5){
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
