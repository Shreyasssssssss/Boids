/*Naive Boids Algorithm: simulates boid flock using separation, alignment, and cohesion*/
#include "boids.h"
#include <stdlib.h>

//functionality: sets initial positions and velocities
//parameters: boids[] - array to store boids, count - number of boids to be initialized
void initBoids(boid boids[], int count){
    //creates count boids at random
    for (int i = 0; i < count; i++){
        boids[i].clusterId = -1;
        boids[i].proximityCategory = 0;
        boids[i].neighborAmount[0] = 0.0;
        boids[i].neighborAmount[1] = 0.0;
        boids[i].neighborAmount[2] = 0.0;

        for (int j = 0; j < 3; j++){

            //sets random position for boid within the box
            boids[i].position[j] = (float)rand()/(float)RAND_MAX * BOX_SIZE;

            //sets random velocity between -1 and 1
            boids[i].velocity[j] = (float)rand()/(float)RAND_MAX * 5.0f - 2.5f;
            //printf("boid in direc %d: %f\n", j, boids[i].velocity[j]);

        }
    }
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

//functionality: updates each boid's position
/*parameters: boids[] - array of current boids, next[] - array of updated boids, 
count - number of updates/boids, dt - time taken for each simulation step */
void updateBoids(boid boids[], boid next[], int count, float dt){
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
        }
        //RGB Transition
        float density = 0.1f + ((float)neighbors / (float)count);
        if (density) { // Red to Orange
        next[i].neighborAmount[0] = density + 0.33f;
        next[i].neighborAmount[1] = density;
        next[i].neighborAmount[2] = 0.1f;
        }

        //Color is based on amount of boids in a clustor

        if (neighbors > 0){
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
    }
}
