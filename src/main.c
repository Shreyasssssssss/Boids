#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <stdio.h>
#include <cglm/cglm.h>
#include "boids.h"


// Callback to adjust the OpenGL viewport when the window is resized
void framebuffer_size_callback(GLFWwindow* window, int width, int height) {
    (void)window;
    glViewport(0, 0, width, height);
}

//Declare a changable fov
float fov = 90.0f;
//Init the camera to be able to move
float cameraX = 35.0f;
float cameraY = 35.0f;
float cameraZ = 45.0f;
float cameraSpeed = 2.0f;



// Handle keyboard input (closes window when ESC is pressed)
void process_input(GLFWwindow* window) {
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
        glfwSetWindowShouldClose(window, 1);
    }
    if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS){
        fov += 1.0f;
    }

    if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS){
        fov -= 1.0f;
    }
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS){
        cameraZ -= cameraSpeed;
        
    }
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS){
        cameraZ += cameraSpeed;
    }
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS){
        cameraX -= cameraSpeed;
    }
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS){
        cameraX += cameraSpeed;
    }
    if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS){
        cameraY -= cameraSpeed;
    }
    if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS){
        cameraY += cameraSpeed;
    }
    //printf("CameraZ: %f\n", cameraZ);
    //printf("CameraX: %f\n", cameraX);

    if (fov < 30.0f)
        fov = 30.0f;

    if (fov > 120.0f)
        fov = 120.0f;
    if (cameraX < -57.0f){
        cameraX = -57.0f;
    }
    if (cameraX > 81.0f){
        cameraX = 81.0f;
    }
    if (cameraZ < -53.0f){
        cameraZ = -53.0f;
    }
    if (cameraZ > 88.0f){
        cameraZ = 88.0f;
    }
    if (cameraY < -33.0f){
        cameraY = -33.0f;
    }
    if (cameraY > 71.0f){
        cameraY = 71.0f;
    }
    //printf("%f\n", cameraY);
}

const char *vertexShaderSource = "#version 330 core\n"
"layout (location = 0) in vec3 aPos;\n"
"layout (location = 1) in vec3 aColor;\n"
"out vec3 ourColor;"
"uniform mat4 transform;\n"
"void main()\n"
"{\n"
" gl_Position = transform * vec4(aPos, 1.0f);\n"
" ourColor = aColor;\n"
"}\n";

const char *fragmentShaderSource = "#version 330 core\n"
"out vec4 FragColor;\n"
"in vec3 ourColor;"
"uniform vec3 bColorV;\n"
"void main(){\n"
" FragColor = vec4(bColorV, 1.0);\n"
"}\n"
;

unsigned int compileShader(unsigned int type, const char* source);

int main(void) {
    // 1. Initialize GLFW and configure OpenGL 3.3 Core Profile
    if (!glfwInit()) {
        fprintf(stderr, "Failed to initialize GLFW\n");
        return -1;
    }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_FLOATING, GLFW_TRUE);
#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

    // 2. Create the window and make its OpenGL context current
    GLFWwindow* window = glfwCreateWindow(800, 600, "Boids Simulation", NULL, NULL);
    if (window == NULL) {
        fprintf(stderr, "Failed to create GLFW window\n");
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    //May tell the program that it is 2d
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);

    // 3. Load all OpenGL function pointers via GLAD
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        fprintf(stderr, "Failed to initialize GLAD\n");
        glfwTerminate();
        return -1;
    }
    glfwSetWindowAttrib(window, GLFW_FLOATING, GLFW_TRUE);
    // !!!!!!!!!!!!!!! Handle Stuff before compiling !!!!!!!!!!!!!!!!!!!!!!!!!! 
    // Shader Stuff ||
    unsigned int vertexShader = compileShader(GL_VERTEX_SHADER, vertexShaderSource);

    //Fragment Shader ||
    unsigned int fragmentShader = compileShader(GL_FRAGMENT_SHADER, fragmentShaderSource);

    if (vertexShader == 0 || fragmentShader == 0) {
        if (vertexShader != 0) {
            glDeleteShader(vertexShader);
        }
        if (fragmentShader != 0) {
            glDeleteShader(fragmentShader);
        }
        glfwDestroyWindow(window);
        glfwTerminate();
        return -1;
    }

    // Finish Compiling Shader ||
    unsigned int shaderProgram;
    shaderProgram = glCreateProgram();
    glAttachShader(shaderProgram, vertexShader);
    glAttachShader(shaderProgram, fragmentShader);
    glLinkProgram(shaderProgram);

    int linkSuccess;
    char infoLog[512];
    glGetProgramiv(shaderProgram, GL_LINK_STATUS, &linkSuccess);
    if (!linkSuccess) {
        glGetProgramInfoLog(shaderProgram, sizeof(infoLog), NULL, infoLog);
        fprintf(stderr, "ERROR::PROGRAM::LINKING_FAILED\n%s\n", infoLog);
        glDeleteShader(vertexShader);
        glDeleteShader(fragmentShader);
        glDeleteProgram(shaderProgram);
        glfwDestroyWindow(window);
        glfwTerminate();
        return -1;
    }

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    // Tetrahedron with an upright tip and an extended rear edge.
    float vertices[] = {
        // positions        // colors
         0.0f,  1.5f, -0.333333f, 0.9f, 0.9f, 0.9f,
        -1.0f, -1.0f,  1.0f, 0.9f, 0.9f, 0.9f,
         1.0f, -1.0f,  1.0f, 0.9f, 0.9f, 0.9f,
         0.0f, -1.0f, -3.0f, 0.9f, 0.9f, 0.9f
    };

        unsigned int indices[] = {
            0, 1, 2,
            0, 3, 1,
            0, 2, 3,
            1, 3, 2
        };

    // Create a Vertex I think
    unsigned int VBO;
    unsigned int EBO;
    unsigned int VAO;
    //Put that point into a Engine to Generate, Create 1 Vertex at one Point
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glGenBuffers(1, &EBO);
    //Generate several Buffer for multiple points at once
    glBindVertexArray(VAO);

    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);
    //Vertex points, no stride because it starts with vertext then color then vertext etc...
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    // color attribute list given vertices and color
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3* sizeof(float)));
    glEnableVertexAttribArray(1);

    glBindBuffer(GL_ARRAY_BUFFER, 0);

    glBindVertexArray(0);

    // uncomment this call to draw in wireframe polygons.
    //glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);

    //Init the boids
    boid boidsA[NUM_BOIDS];
    boid boidsB[NUM_BOIDS];
    boid *current = boidsA;
    boid *next = boidsB;
    cluster clusters[NUM_BOIDS+1];
    int *clusterIndex = (int*)calloc(1, sizeof(int));
    *clusterIndex = 1;

    initBoids(current, clusters, NUM_BOIDS);
    for (int i = 0; i < NUM_BOIDS; i++){
        next[i] = current[i];
    }
    //Tell open GL it is 3D
    glEnable(GL_DEPTH_TEST);

    unsigned int transformLoc = glGetUniformLocation(shaderProgram, "transform");
    unsigned int bColorVLoc = glGetUniformLocation(shaderProgram, "bColorV");
    double previousTime = glfwGetTime();

    int tick_count = 0;
    while (!glfwWindowShouldClose(window)) {
        //Input
        
        process_input(window);

        double now = glfwGetTime();
        float dt = (float)(now - previousTime);
        previousTime = now;

        if (dt >= 1.0){
            double fps = (double)tick_count /(double)(dt);

            printf("FPS: %.2f\n", fps);

            tick_count = 0;
        }
        if (dt > 0.05f) {
            dt = 0.05f;
        }
        
        updateBoids(current, next, clusters, NUM_BOIDS, clusterIndex, dt);

        int width, height;
        glfwGetFramebufferSize(window, &width, &height);
        glViewport(0, 0, width, height);
        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        if (width > 0 && height > 0) {
            mat4 projection;
            mat4 view;
            mat4 viewProjection;

            glm_perspective(
            glm_rad(fov),
            width/height,
            0.1f,
            100.0f,
            projection
        );
            glm_lookat(
                (vec3){cameraX, cameraY, cameraZ},
                (vec3){BOX_SIZE / 2.0f, BOX_SIZE / 2.0f, BOX_SIZE / 2.0f},
                (vec3){0.0f, 1.0f, 0.0f},
                view
            );
            glm_mat4_mul(projection, view, viewProjection);

            glUseProgram(shaderProgram);
            glBindVertexArray(VAO);
            for (int i = 0; i < NUM_BOIDS; i++) {
                mat4 model;
                mat4 transform;
                glm_mat4_identity(model);
                glm_translate(model, next[i].position);
                glm_scale(model, (vec3){0.5f, 0.5f, 0.5f});
                glm_mat4_mul(viewProjection, model, transform);
                glUniformMatrix4fv(transformLoc, 1, GL_FALSE, (float *)transform);
                glUniform3fv(bColorVLoc, 1, (vec3){next[i].neighborAmount[0], next[i].neighborAmount[1], next[i].neighborAmount[2]});
                glDrawElements(GL_TRIANGLES, 12, GL_UNSIGNED_INT, 0);
            }
            glBindVertexArray(0);
        }

        boid *temp = current;
        current = next;
        next = temp;
        
        tick_count++;

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);
    glDeleteBuffers(1, &EBO);
    glDeleteProgram(shaderProgram);

    glfwDestroyWindow(window);
    (void)glfwTerminate();
    return 0;
}

unsigned int compileShader(unsigned int type, const char* source){
    unsigned int shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, NULL);
    glCompileShader(shader);
    int success;
    char infoLog[512];
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success) {
        glGetShaderInfoLog(shader, sizeof(infoLog), NULL, infoLog);
        fprintf(stderr, "ERROR::SHADER::COMPILATION_FAILED\n%s\n", infoLog);
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}
