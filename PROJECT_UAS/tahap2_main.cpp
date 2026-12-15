#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <iostream>
#include <vector>
#include <string>
#include <cmath>
#include <fstream>
#include <sstream>
#include <cstddef>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

const unsigned int SCR_WIDTH  = 1280;
const unsigned int SCR_HEIGHT = 720;

//  Data vertex & Mesh
struct Vertex {
    glm::vec3 Position;
    glm::vec2 TexCoords;
    glm::vec3 Normal;
};

class Mesh {
public:
    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;
    unsigned int VAO = 0;

    Mesh(std::vector<Vertex> vertices, std::vector<unsigned int> indices) {
        this->vertices = vertices;
        this->indices = indices;
        setupMesh();
    }
    void Draw() {
        glBindVertexArray(VAO);
        glDrawElements(GL_TRIANGLES, (GLsizei)indices.size(), GL_UNSIGNED_INT, 0);
        glBindVertexArray(0);
    }
    void cleanup() {
        glDeleteVertexArrays(1, &VAO);
        glDeleteBuffers(1, &VBO);
        glDeleteBuffers(1, &EBO);
    }
private:
    unsigned int VBO = 0, EBO = 0;
    void setupMesh() {
        glGenVertexArrays(1, &VAO);
        glGenBuffers(1, &VBO);
        glGenBuffers(1, &EBO);
        glBindVertexArray(VAO);
        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), vertices.data(), GL_STATIC_DRAW);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)0);
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, TexCoords));
        glEnableVertexAttribArray(2);
        glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, Normal));
        glBindVertexArray(0);
    }
};

//  Custom OBJ parser
bool loadObj(const char* path, std::vector<Vertex>& out_vert, std::vector<unsigned int>& out_ind) {
    std::cout << "Loading Obj File : " << path << " ...\n";
    std::vector<glm::vec3> tmp_positions;
    std::vector<glm::vec2> tmp_texcoords;
    std::vector<glm::vec3> tmp_normals;
    std::ifstream file(path);
    if (!file.is_open()) {
        std::cout << "Error Loading Obj File : " << path << "!\n";
        return false;
    }

    std::string line;
    while (std::getline(file, line)) {
        std::istringstream iss(line);
        std::string prefix;
        iss >> prefix;
        if (prefix == "v") {
            glm::vec3 pos;
            iss >> pos.x >> pos.y >> pos.z;
            tmp_positions.push_back(pos);
        } else if (prefix == "vt") {
            glm::vec2 tex;
            iss >> tex.x >> tex.y;
            tmp_texcoords.push_back(tex);
        } else if (prefix == "vn") {
            glm::vec3 norm;
            iss >> norm.x >> norm.y >> norm.z;
            tmp_normals.push_back(norm);
        } else if (prefix == "f") {
            std::vector<unsigned int> faceIndices;
            std::string vertexData;
            while (iss >> vertexData) {
                std::istringstream viss(vertexData);
                std::string vidStr, vtidStr, vnidStr;
                std::getline(viss, vidStr, '/');
                std::getline(viss, vtidStr, '/');
                std::getline(viss, vnidStr, '/');
                if (vidStr.empty() || vtidStr.empty() || vnidStr.empty()) {
                    std::cout << "Format OBJ tidak didukung!\n";
                    return false;
                }
                unsigned int vidx  = std::stoi(vidStr) - 1;
                unsigned int vtidx = std::stoi(vtidStr) - 1;
                unsigned int vnidx = std::stoi(vnidStr) - 1;
                if (vidx >= tmp_positions.size() || vtidx >= tmp_texcoords.size() ||
                    vnidx >= tmp_normals.size()) {
                    std::cout << "Index OBJ tidak valid!\n";
                    return false;
                }
                Vertex vertx;
                vertx.Position  = tmp_positions[vidx];
                vertx.TexCoords = tmp_texcoords[vtidx];
                vertx.Normal    = tmp_normals[vnidx];
                out_vert.push_back(vertx);
                faceIndices.push_back((unsigned int)(out_vert.size() - 1));
            }
            // Triangulasi face (triangle fan)
            for (size_t i = 1; i + 1 < faceIndices.size(); i++) {
                out_ind.push_back(faceIndices[0]);
                out_ind.push_back(faceIndices[i]);
                out_ind.push_back(faceIndices[i + 1]);
            }
        }
    }
    file.close();
    if (out_vert.empty() || out_ind.empty()) {
        std::cout << "Model OBJ kosong atau tidak valid!\n";
        return false;
    }
    std::cout << "Model berhasil dimuat, Total Vertices: " << out_vert.size() << "\n";
    return true;
}

// Mesh lantai (UV > 1 supaya tekstur di-tiling dengan GL_REPEAT)
Mesh makeFloor(float half, float tiles) {
    std::vector<Vertex> v = {
        {{-half, 0.0f,  half}, {0.0f, 0.0f},   {0, 1, 0}},
        {{ half, 0.0f,  half}, {tiles, 0.0f},  {0, 1, 0}},
        {{ half, 0.0f, -half}, {tiles, tiles}, {0, 1, 0}},
        {{-half, 0.0f, -half}, {0.0f, tiles},  {0, 1, 0}},
    };
    std::vector<unsigned int> i = {0, 1, 2, 0, 2, 3};
    return Mesh(v, i);
}

//  Shader sementara (tekstur tanpa lighting)
const char* vertexShaderSource = R"(
    #version 330 core
    layout (location = 0) in vec3 aPos;
    layout (location = 1) in vec2 aTexCoord;
    out vec2 TexCoord;
    uniform mat4 model;
    uniform mat4 view;
    uniform mat4 projection;
    void main() {
        TexCoord = aTexCoord;
        gl_Position = projection * view * model * vec4(aPos, 1.0);
    }
)";

const char* fragmentShaderSource = R"(
    #version 330 core
    out vec4 FragColor;
    in vec2 TexCoord;
    uniform sampler2D texture1;
    void main() { FragColor = texture(texture1, TexCoord); }
)";

unsigned int compileShader(GLenum type, const char* src) {
    unsigned int s = glCreateShader(type);
    glShaderSource(s, 1, &src, NULL);
    glCompileShader(s);
    int ok; char log[1024];
    glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        glGetShaderInfoLog(s, 1024, NULL, log);
        std::cout << "Shader compile error:\n" << log << std::endl;
    }
    return s;
}

unsigned int createProgram() {
    unsigned int vs = compileShader(GL_VERTEX_SHADER, vertexShaderSource);
    unsigned int fs = compileShader(GL_FRAGMENT_SHADER, fragmentShaderSource);
    unsigned int p = glCreateProgram();
    glAttachShader(p, vs);
    glAttachShader(p, fs);
    glLinkProgram(p);
    int ok; char log[1024];
    glGetProgramiv(p, GL_LINK_STATUS, &ok);
    if (!ok) {
        glGetProgramInfoLog(p, 1024, NULL, log);
        std::cout << "Program link error:\n" << log << std::endl;
    }
    glDeleteShader(vs);
    glDeleteShader(fs);
    return p;
}

//  Tekstur (REPEAT + mipmap trilinear). Jika file tidak ada -> checker fallback
unsigned int loadTexture(const char* path, glm::vec3 fallbackColor) {
    unsigned int tex;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    int w, h, ch;
    unsigned char* data = stbi_load(path, &w, &h, &ch, 0);
    if (data) {
        GLenum format = (ch == 4) ? GL_RGBA : (ch == 1 ? GL_RED : GL_RGB);
        glTexImage2D(GL_TEXTURE_2D, 0, format, w, h, 0, format, GL_UNSIGNED_BYTE, data);
        stbi_image_free(data);
    } else {
        std::cout << "Gagal memuat tekstur: " << path << " (pakai checker fallback)\n";
        const int N = 64;
        std::vector<unsigned char> px(N * N * 3);
        for (int y = 0; y < N; y++)
            for (int x = 0; x < N; x++) {
                float k = (((x / 8) + (y / 8)) % 2) ? 1.0f : 0.6f;
                for (int c = 0; c < 3; c++)
                    px[(y * N + x) * 3 + c] = (unsigned char)(255.0f * fallbackColor[c] * k);
            }
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, N, N, 0, GL_RGB, GL_UNSIGNED_BYTE, px.data());
    }
    glGenerateMipmap(GL_TEXTURE_2D);
    return tex;
}

//  Helper matriks
static glm::mat4 tr(float x, float y, float z) { return glm::translate(glm::mat4(1.0f), glm::vec3(x, y, z)); }
static glm::mat4 sc(float x, float y, float z) { return glm::scale(glm::mat4(1.0f), glm::vec3(x, y, z)); }
static glm::mat4 rotX(float deg) { return glm::rotate(glm::mat4(1.0f), glm::radians(deg), glm::vec3(1, 0, 0)); }
static glm::mat4 rotY(float deg) { return glm::rotate(glm::mat4(1.0f), glm::radians(deg), glm::vec3(0, 1, 0)); }
static glm::mat4 rotZ(float deg) { return glm::rotate(glm::mat4(1.0f), glm::radians(deg), glm::vec3(0, 0, 1)); }

//  State global (kamera, input, toggle)
glm::vec3 cameraPos(0.0f, 4.5f, 11.0f);
glm::vec3 cameraFront(0.0f, 0.0f, -1.0f);
glm::vec3 cameraUp(0.0f, 1.0f, 0.0f);
float yaw = -90.0f, pitch = -20.0f, fov = 45.0f;
bool  firstMouse = true;
double lastX = SCR_WIDTH / 2.0, lastY = SCR_HEIGHT / 2.0;

bool useOrtho = false;
bool vsyncOn  = true;

void updateCameraFront() {
    glm::vec3 f;
    f.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
    f.y = sin(glm::radians(pitch));
    f.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));
    cameraFront = glm::normalize(f);
}

void framebuffer_size_callback(GLFWwindow*, int width, int height) {
    glViewport(0, 0, width, height);
}

void mouse_callback(GLFWwindow*, double xpos, double ypos) {
    if (firstMouse) { lastX = xpos; lastY = ypos; firstMouse = false; }
    float xoff = (float)(xpos - lastX) * 0.1f;
    float yoff = (float)(lastY - ypos) * 0.1f;
    lastX = xpos; lastY = ypos;

    yaw += xoff;
    pitch += yoff;
    if (pitch > 89.0f)  pitch = 89.0f;
    if (pitch < -89.0f) pitch = -89.0f;
    updateCameraFront();
}

void scroll_callback(GLFWwindow*, double, double yoffset) {
    fov -= (float)yoffset * 2.0f;
    if (fov < 10.0f) fov = 10.0f;
    if (fov > 90.0f) fov = 90.0f;
}

// true hanya pada saat tombol baru ditekan (debounce)
bool keyOnce(GLFWwindow* w, int key, bool& prev) {
    bool now = glfwGetKey(w, key) == GLFW_PRESS;
    bool fired = now && !prev;
    prev = now;
    return fired;
}

void processInput(GLFWwindow* window, float dt) {
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    // --- Kamera WASD ---
    float speed = 5.0f * dt;
    glm::vec3 right = glm::normalize(glm::cross(cameraFront, cameraUp));
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) cameraPos += speed * cameraFront;
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) cameraPos -= speed * cameraFront;
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) cameraPos -= speed * right;
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) cameraPos += speed * right;

    // --- Toggle ---
    static bool pP = false, pV = false;
    if (keyOnce(window, GLFW_KEY_P, pP)) useOrtho = !useOrtho;
    if (keyOnce(window, GLFW_KEY_V, pV)) {
        vsyncOn = !vsyncOn;
        glfwSwapInterval(vsyncOn ? 1 : 0);
    }
}

int main() {
    if (!glfwInit()) return -1;

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "Lengan Robot Pabrik", NULL, NULL);
    if (!window) { glfwTerminate(); return -1; }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetScrollCallback(window, scroll_callback);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) return -1;

    glEnable(GL_DEPTH_TEST);
    updateCameraFront();

    unsigned int prog = createProgram();

    std::vector<Vertex> cubeV, cylV;
    std::vector<unsigned int> cubeI, cylI;
    if (!loadObj("cube.obj", cubeV, cubeI))     return -1;
    if (!loadObj("cylinder.obj", cylV, cylI))   return -1;
    Mesh cubeMesh(cubeV, cubeI);
    Mesh cylMesh(cylV, cylI);
    Mesh floorMesh = makeFloor(12.0f, 10.0f);

    unsigned int texMetal = loadTexture("metal.jpg",  glm::vec3(0.7f, 0.72f, 0.78f));
    unsigned int texFloor = loadTexture("lantai.jpg", glm::vec3(0.5f, 0.5f, 0.5f));
    unsigned int texCargo = loadTexture("kargo.jpg",  glm::vec3(0.75f, 0.5f, 0.25f));

    glUseProgram(prog);
    int locModel = glGetUniformLocation(prog, "model");
    glUniform1i(glGetUniformLocation(prog, "texture1"), 0);

    auto drawPart = [&](Mesh& mesh, const glm::mat4& model, unsigned int tex) {
        glUniformMatrix4fv(locModel, 1, GL_FALSE, glm::value_ptr(model));
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, tex);
        mesh.Draw();
    };

    double lastFrame = glfwGetTime();

    while (!glfwWindowShouldClose(window)) {
        double now = glfwGetTime();
        float dt = (float)(now - lastFrame);
        lastFrame = now;

        processInput(window, dt);

        if (useOrtho) glClearColor(0.05f, 0.15f, 0.35f, 1.0f);
        else          glClearColor(0.2f, 0.3f, 0.3f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        int dw, dh;
        glfwGetFramebufferSize(window, &dw, &dh);
        if (dw == 0 || dh == 0) { glfwPollEvents(); continue; }
        float aspect = (float)dw / (float)dh;

        glm::mat4 projection;
        if (useOrtho) {
            float oh = 6.0f * (fov / 45.0f);
            float ow = oh * aspect;
            projection = glm::ortho(-ow, ow, -oh, oh, -50.0f, 100.0f);
        } else {
            projection = glm::perspective(glm::radians(fov), aspect, 0.1f, 100.0f);
        }
        glm::mat4 view = glm::lookAt(cameraPos, cameraPos + cameraFront, cameraUp);

        glUseProgram(prog);
        glUniformMatrix4fv(glGetUniformLocation(prog, "projection"), 1, GL_FALSE, glm::value_ptr(projection));
        glUniformMatrix4fv(glGetUniformLocation(prog, "view"), 1, GL_FALSE, glm::value_ptr(view));

        // Pose diam (animasi dikerjakan Anggota 3)
        float baseYaw = -45.0f, shoulder = -35.0f, elbow = -50.0f, grip = 0.18f;

        drawPart(floorMesh, glm::mat4(1.0f), texFloor);
        drawPart(cylMesh, tr(0, 0.2f, 0) * sc(2.4f, 0.4f, 2.4f), texMetal);

        glm::mat4 M0 = tr(0, 0.4f, 0) * rotY(baseYaw);
        drawPart(cylMesh, M0 * tr(0, 0.3f, 0) * sc(1.4f, 0.6f, 1.4f), texMetal);

        glm::mat4 M1 = M0 * tr(0, 0.6f, 0) * rotZ(shoulder);
        drawPart(cylMesh, M1 * rotX(90.0f) * sc(0.6f, 0.7f, 0.6f), texMetal);
        drawPart(cubeMesh, M1 * tr(0, 1.0f, 0) * sc(0.35f, 2.0f, 0.35f), texMetal);

        glm::mat4 M2 = M1 * tr(0, 2.0f, 0) * rotZ(elbow);
        drawPart(cylMesh, M2 * rotX(90.0f) * sc(0.5f, 0.6f, 0.5f), texMetal);
        drawPart(cubeMesh, M2 * tr(0, 0.8f, 0) * sc(0.28f, 1.6f, 0.28f), texMetal);

        glm::mat4 M3 = M2 * tr(0, 1.6f, 0);
        drawPart(cubeMesh, M3 * tr(0, 0.1f, 0) * sc(0.6f, 0.2f, 0.4f), texMetal);
        drawPart(cubeMesh, M3 * tr(-grip, 0.4f, 0) * sc(0.1f, 0.5f, 0.3f), texMetal);
        drawPart(cubeMesh, M3 * tr( grip, 0.4f, 0) * sc(0.1f, 0.5f, 0.3f), texMetal);

        drawPart(cubeMesh, tr(0, 0.15f, 3.4f) * sc(10.0f, 0.3f, 1.6f), texMetal);
        drawPart(cubeMesh, tr(0, 0.7f, 3.4f) * sc(0.8f, 0.8f, 0.8f), texCargo);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    cubeMesh.cleanup();
    cylMesh.cleanup();
    floorMesh.cleanup();
    glDeleteTextures(1, &texMetal);
    glDeleteTextures(1, &texFloor);
    glDeleteTextures(1, &texCargo);
    glDeleteProgram(prog);
    glfwTerminate();
    return 0;
}
