#ifndef BOIDS_H
#define BOIDS_H

#include <cglm/cglm.h>

//simulation paramaters
#define NUM_BOIDS 2000
#define BOX_SIZE 50.0f

//nearby boids detection distanes
#define DETECTION_RADIUS 3.0f
#define SEPARATION_RADIUS 1.5f

//weightage of each flocking rule
#define SEPARATION_WEIGHT 1.5f
#define ALIGNMENT_WEIGHT 1.0f
#define COHESION_WEIGHT 1.0f

//movement limits
#define MAX_SPEED 5.0f
#define MAX_FORCE 2.0f

typedef struct {
    int clusterIndex;
    vec3 colors;
} cluster;

//creating structure for boid
typedef struct {
    vec3 position;
    vec3 velocity;
    int clusterId;
    int proximityCategory;
    cluster clusterValue;
    double neighborAmount[3];
} boid;

void initBoids(boid boids[], int count);
void updateBoids(boid boids[], boid next[], int count, float dt);

#endif