#include "D:/OpenGL/include/glad.h"
#include "D:/OpenGL/include/glfw3.h"
#include <iostream>
#include <vector>
#include <cmath>
#include <string>
#include <cstdlib>
#include <ctime>
#include "D:/OpenGL/glm/glm.hpp"
#include "D:/OpenGL/glm/gtc/matrix_transform.hpp"
#include "D:/OpenGL/glm/gtc/type_ptr.hpp"
#include "Shader.h"
#include "Camera.h"

const unsigned int SCR_WIDTH = 1280;
const unsigned int SCR_HEIGHT = 720;

Camera camera(glm::vec3(2.0f, 1.7f, 2.0f));
float deltaTime = 0.0f, lastFrame = 0.0f;
float lastX = SCR_WIDTH / 2.0f, lastY = SCR_HEIGHT / 2.0f;
bool firstMouse = true;

const int MAP_W = 41, MAP_H = 41;
bool grid[MAP_W][MAP_H];

// 怪物属性
glm::vec3 monsterPos;
bool monsterActive = false;
float monsterSpawnTimer = 0.0f;
float monsterSpeed = 2.5f;
unsigned int monsterVAO, monsterVBO, monsterEBO;
int monsterIndexCount = 0;

// 红屏与重生
bool isCaught = false;
float caughtTimer = 0.0f;
int caughtCount = 0;
int uCaughtCountLoc = -1;

void framebuffer_size_callback(GLFWwindow* window, int width, int height) { glViewport(0, 0, width, height); }
void mouse_callback(GLFWwindow* window, double xposIn, double yposIn) {
    if (isCaught) return;
    float xpos = static_cast<float>(xposIn), ypos = static_cast<float>(yposIn);
    if (firstMouse) { lastX = xpos; lastY = ypos; firstMouse = false; }
    camera.ProcessMouseMovement(xpos - lastX, lastY - ypos);
    lastX = xpos; lastY = ypos;
}

void processInput(GLFWwindow* window) {
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) glfwSetWindowShouldClose(window, true);
    if (isCaught) return;

    float velocity = 3.0f * deltaTime;
    if (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS) velocity = 6.0f * deltaTime;

    glm::vec3 pos = camera.Position;
    float radius = 0.25f;
    float oldX = pos.x, oldZ = pos.z;
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) { pos.x += camera.Front.x * velocity; pos.z += camera.Front.z * velocity; }
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) { pos.x -= camera.Front.x * velocity; pos.z -= camera.Front.z * velocity; }
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) { pos.x -= camera.Right.x * velocity; pos.z -= camera.Right.z * velocity; }
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) { pos.x += camera.Right.x * velocity; pos.z += camera.Right.z * velocity; }

    int nx = (int)(pos.x + (pos.x > oldX ? radius : -radius));
    int nz_old = (int)oldZ;
    if (nx >= 0 && nx < MAP_W && nz_old >= 0 && nz_old < MAP_H && grid[nx][nz_old]) pos.x = oldX;
    int nz = (int)(pos.z + (pos.z > oldZ ? radius : -radius));
    int nx_new = (int)pos.x;
    if (nx_new >= 0 && nx_new < MAP_W && nz >= 0 && nz < MAP_H && grid[nx_new][nz]) pos.z = oldZ;

    pos.y = 1.7f;
    camera.Position = pos;
}

void generateMap() {
    for (int y = 0; y < MAP_H; y++) for (int x = 0; x < MAP_W; x++) grid[x][y] = true;
    srand((unsigned)time(NULL));
    for (int y = 1; y < MAP_H - 1; y++) {
        for (int x = 1; x < MAP_W - 1; x++) {
            if ((y % 6) < 3 || (x % 6) < 3) grid[x][y] = false;
        }
    }
}

void buildGeometry(std::vector<float>& verts, std::vector<unsigned int>& indices) {
    verts.clear(); indices.clear();
    for (int y = 0; y < MAP_H; y++) {
        for (int x = 0; x < MAP_W; x++) {
            if (grid[x][y]) continue;
            float x0 = x, x1 = x + 1, z0 = y, z1 = y + 1, y0 = 0.0f, y1 = 3.0f;
            auto addQuad = [&](glm::vec3 p0, glm::vec3 p1, glm::vec3 p2, glm::vec3 p3, glm::vec3 n) {
                unsigned int i = verts.size() / 9;
                verts.insert(verts.end(), { p0.x,p0.y,p0.z, n.x,n.y,n.z, 0,0, 0.0f });
                verts.insert(verts.end(), { p1.x,p1.y,p1.z, n.x,n.y,n.z, 1,0, 0.0f });
                verts.insert(verts.end(), { p2.x,p2.y,p2.z, n.x,n.y,n.z, 1,1, 0.0f });
                verts.insert(verts.end(), { p3.x,p3.y,p3.z, n.x,n.y,n.z, 0,1, 0.0f });
                indices.insert(indices.end(), { i,i + 1,i + 2, i,i + 2,i + 3 });
                };
            addQuad(glm::vec3(x0, y0, z0), glm::vec3(x0, y0, z1), glm::vec3(x1, y0, z1), glm::vec3(x1, y0, z0), glm::vec3(0, 1, 0));
            addQuad(glm::vec3(x0, y1, z0), glm::vec3(x1, y1, z0), glm::vec3(x1, y1, z1), glm::vec3(x0, y1, z1), glm::vec3(0, -1, 0));
            if (y > 0 && grid[x][y - 1]) addQuad(glm::vec3(x0, y0, z0), glm::vec3(x1, y0, z0), glm::vec3(x1, y1, z0), glm::vec3(x0, y1, z0), glm::vec3(0, 0, -1));
            if (y < MAP_H - 1 && grid[x][y + 1]) addQuad(glm::vec3(x1, y0, z1), glm::vec3(x0, y0, z1), glm::vec3(x0, y1, z1), glm::vec3(x1, y1, z1), glm::vec3(0, 0, 1));
            if (x > 0 && grid[x - 1][y]) addQuad(glm::vec3(x0, y0, z1), glm::vec3(x0, y0, z0), glm::vec3(x0, y1, z0), glm::vec3(x0, y1, z1), glm::vec3(-1, 0, 0));
            if (x < MAP_W - 1 && grid[x + 1][y]) addQuad(glm::vec3(x1, y0, z1), glm::vec3(x1, y0, z0), glm::vec3(x1, y1, z0), glm::vec3(x1, y1, z1), glm::vec3(1, 0, 0));
        }
    }
}

void buildMonsterGeometry() {
    std::vector<float> vertices;
    std::vector<unsigned int> indices;
    auto addBox = [&](float cx, float cy, float cz, float sx, float sy, float sz) {
        unsigned int i = vertices.size() / 9;
        float x0 = cx - sx / 2, x1 = cx + sx / 2, y0 = cy - sy / 2, y1 = cy + sy / 2, z0 = cz - sz / 2, z1 = cz + sz / 2;
        vertices.insert(vertices.end(), { x0,y0,z0, 0,0,-1, 0,0, 1.0f }); vertices.insert(vertices.end(), { x1,y0,z0, 0,0,-1, 1,0, 1.0f });
        vertices.insert(vertices.end(), { x1,y1,z0, 0,0,-1, 1,1, 1.0f }); vertices.insert(vertices.end(), { x0,y1,z0, 0,0,-1, 0,1, 1.0f });
        vertices.insert(vertices.end(), { x0,y0,z1, 0,0,1, 0,0, 1.0f }); vertices.insert(vertices.end(), { x1,y0,z1, 0,0,1, 1,0, 1.0f });
        vertices.insert(vertices.end(), { x1,y1,z1, 0,0,1, 1,1, 1.0f }); vertices.insert(vertices.end(), { x0,y1,z1, 0,0,1, 0,1, 1.0f });
        indices.insert(indices.end(), { i,i + 1,i + 2, i,i + 2,i + 3, i + 4,i + 5,i + 6, i + 4,i + 6,i + 7, i + 0,i + 4,i + 7, i + 0,i + 7,i + 3, i + 1,i + 5,i + 6, i + 1,i + 6,i + 2, i + 3,i + 7,i + 6, i + 3,i + 6,i + 2, i + 0,i + 1,i + 5, i + 0,i + 5,i + 4 });
        };
    addBox(0, 1.2f, 0, 0.3f, 1.2f, 0.2f); addBox(0, 2.0f, 0, 0.25f, 0.35f, 0.25f);
    addBox(-0.25f, 0.9f, 0, 0.1f, 1.0f, 0.1f); addBox(0.25f, 0.9f, 0, 0.1f, 1.0f, 0.1f);
    addBox(-0.1f, 0.3f, 0, 0.12f, 0.8f, 0.12f); addBox(0.1f, 0.3f, 0, 0.12f, 0.8f, 0.12f);
    monsterIndexCount = indices.size();

    glGenVertexArrays(1, &monsterVAO); glGenBuffers(1, &monsterVBO); glGenBuffers(1, &monsterEBO);
    glBindVertexArray(monsterVAO);
    glBindBuffer(GL_ARRAY_BUFFER, monsterVBO); glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, monsterEBO); glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 9 * sizeof(float), (void*)0); glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 9 * sizeof(float), (void*)(3 * sizeof(float))); glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 9 * sizeof(float), (void*)(6 * sizeof(float))); glEnableVertexAttribArray(2);
    glVertexAttribPointer(3, 1, GL_FLOAT, GL_FALSE, 9 * sizeof(float), (void*)(8 * sizeof(float))); glEnableVertexAttribArray(3);
}

void spawnMonster() {
    int attempts = 0;
    while (attempts < 200) {
        int rx = 1 + rand() % (MAP_W - 2); int rz = 1 + rand() % (MAP_H - 2);
        if (!grid[rx][rz]) {
            glm::vec3 newPos(rx + 0.5f, 0.0f, rz + 0.5f);
            float dist = glm::length(newPos - camera.Position);
            if (dist > 10.0f && dist < 15.0f) { monsterPos = newPos; monsterActive = true; return; }
        }
        attempts++;
    }
}

int main() {
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3); glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3); glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "Backrooms", NULL, NULL);
    if (!window) return -1;
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) return -1;

    glEnable(GL_DEPTH_TEST);
    Shader shader("shaders/basic.vert", "shaders/basic.frag");
    uCaughtCountLoc = glGetUniformLocation(shader.ID, "uCaughtCount");

    generateMap();
    std::vector<float> vertices; std::vector<unsigned int> indices;
    buildGeometry(vertices, indices); buildMonsterGeometry();

    unsigned int VBO, VAO, EBO;
    glGenVertexArrays(1, &VAO); glGenBuffers(1, &VBO); glGenBuffers(1, &EBO);
    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO); glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO); glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 9 * sizeof(float), (void*)0); glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 9 * sizeof(float), (void*)(3 * sizeof(float))); glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 9 * sizeof(float), (void*)(6 * sizeof(float))); glEnableVertexAttribArray(2);
    glVertexAttribPointer(3, 1, GL_FLOAT, GL_FALSE, 9 * sizeof(float), (void*)(8 * sizeof(float))); glEnableVertexAttribArray(3);

    int frames = 0; double lastTime = glfwGetTime();

    while (!glfwWindowShouldClose(window)) {
        float currentFrame = glfwGetTime();
        deltaTime = currentFrame - lastFrame; lastFrame = currentFrame;

        if (isCaught) {
            caughtTimer += deltaTime;
            if (caughtTimer > 1.5f) { isCaught = false; caughtTimer = 0.0f; monsterActive = false; monsterSpawnTimer = 0.0f; }
        }
        else {
            monsterSpawnTimer += deltaTime;
            if (!monsterActive && monsterSpawnTimer > 3.0f) { spawnMonster(); monsterSpawnTimer = 0.0f; }
            processInput(window);
            if (monsterActive) {
                float dist = glm::length(monsterPos - camera.Position);
                if (dist < 18.0f) {
                    glm::vec3 dir = camera.Position - monsterPos; dir.y = 0;
                    if (glm::length(dir) > 0.1f) {
                        dir = glm::normalize(dir);
                        glm::vec3 nextPos = monsterPos + dir * monsterSpeed * deltaTime;
                        int m_nx = (int)nextPos.x; int m_nz = (int)monsterPos.z;
                        if (m_nx >= 0 && m_nx < MAP_W && m_nz >= 0 && m_nz < MAP_H && !grid[m_nx][m_nz]) monsterPos.x = nextPos.x;
                        int m_nz2 = (int)nextPos.z; int m_nx2 = (int)monsterPos.x;
                        if (m_nx2 >= 0 && m_nx2 < MAP_W && m_nz2 >= 0 && m_nz2 < MAP_H && !grid[m_nx2][m_nz2]) monsterPos.z = nextPos.z;
                    }
                }
                if (dist < 1.8f) { isCaught = true; caughtCount++; monsterActive = false; }
            }
        }

        frames++;
        if (currentFrame - lastTime >= 0.5) {
            std::string title = "Backrooms | FPS: " + std::to_string((int)(frames / (currentFrame - lastTime))) + " | Cam: (" + std::to_string(camera.Position.x).substr(0, 5) + ", " + std::to_string(camera.Position.y).substr(0, 5) + ", " + std::to_string(camera.Position.z).substr(0, 5) + ")";
            if (isCaught) title = "!!! 被怪物抓到了 " + std::to_string(caughtCount) + " 次 !!!";
            glfwSetWindowTitle(window, title.c_str());
            frames = 0; lastTime = currentFrame;
        }

        glClearColor(0.05f, 0.04f, 0.03f, 1.0f); glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        shader.use();
        glm::mat4 projection = glm::perspective(glm::radians(camera.Zoom), (float)SCR_WIDTH / (float)SCR_HEIGHT, 0.1f, 100.0f);
        glm::mat4 view = camera.GetViewMatrix(); glm::mat4 model = glm::mat4(1.0f);
        shader.setMat4("projection", projection); shader.setMat4("view", view); shader.setMat4("model", model); shader.setVec3("viewPos", camera.Position);

        glm::vec3 lightFollow = camera.Position + camera.Front * 4.0f; lightFollow.y = 2.8f;
        shader.setVec3("lightPos", lightFollow); shader.setVec3("lightColor", 0.7f, 0.75f, 0.8f); shader.setVec3("fogColor", 0.2f, 0.18f, 0.15f); shader.setFloat("fogDensity", 0.1f);
        glUniform1i(uCaughtCountLoc, isCaught ? caughtCount : 0);

        glBindVertexArray(VAO); glDrawElements(GL_TRIANGLES, indices.size(), GL_UNSIGNED_INT, 0);

        if (monsterActive) {
            glm::mat4 monsterModel = glm::mat4(1.0f); monsterModel = glm::translate(monsterModel, monsterPos);
            glm::vec3 lookDir = camera.Position - monsterPos; lookDir.y = 0.0f;
            float angle = atan2(lookDir.x, lookDir.z); monsterModel = glm::rotate(monsterModel, angle, glm::vec3(0, 1, 0));
            shader.setMat4("model", monsterModel); glBindVertexArray(monsterVAO); glDrawElements(GL_TRIANGLES, monsterIndexCount, GL_UNSIGNED_INT, 0);
        }

        glfwSwapBuffers(window); glfwPollEvents();
    }

    glfwTerminate(); return 0;
}