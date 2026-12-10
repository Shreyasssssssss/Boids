#ifndef BOIDS_H
#define BOIDS_H

#include <cglm/cglm.h>

//simulation paramaters
#define NUM_BOIDS 150
#define BOX_SIZE 35.0f

//nearby boids detection distanes
#define DETECTION_RADIUS 4.0f
#define SEPARATION_RADIUS 2.0f

//weightage of each flocking rule
#define SEPARATION_WEIGHT 4.0f
#define ALIGNMENT_WEIGHT 2.0f
#define COHESION_WEIGHT 1.5f

//movement limits
#define MAX_SPEED 5.0f
#define MAX_FORCE 2.0f

typedef struct {
    int clusterIndex;
    float colors[3];
} cluster;

//creating structure for boid
typedef struct {
    vec3 position;
    vec3 velocity;
    int clusterId;
    int proximityCategory;
    cluster clusterValue;
    int* borderIds;
    int* checkForDuplicateLocal;
    int fromCore;
    double neighborAmount[3];
} boid;

void initBoids(boid boids[], cluster clusters[], int count);
void updateBoids(boid boids[], boid next[], cluster clusters[], int count, float dt);

#endif