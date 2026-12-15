// ============================================================================
//  LENGAN ROBOT PABRIK  -  OpenGL 3.3 Core (GLFW + GLAD + GLM + stb_image)
//  Dikembangkan dari Pro7.2.cpp
//
//  File yang dibutuhkan di folder kerja (working directory):
//    cube.obj, cylinder.obj      -> model .obj (format f v/vt/vn)
//    metal.jpg, lantai.jpg, kargo.jpg  -> tekstur (jika tidak ada: checker fallback)
//
//  KONTROL
//    W A S D        : gerak kamera           Mouse   : arah pandang (yaw & pitch)
//    Scroll         : FOV / zoom             P       : toggle Perspective/Orthographic
//    F              : lampu nyala/mati       I J K L : gerak lampu (X/Z)
//    U / O          : lampu naik/turun       V       : toggle V-Sync
//    ESC            : keluar
// ============================================================================
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <iostream>
#include <vector>
#include <string>
#include <fstream>
#include <sstream>
#include <cmath>
#include <cstddef>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

const unsigned int SCR_WIDTH  = 1400;
const unsigned int SCR_HEIGHT = 800;

//  Data vertex & Mesh
struct Vertex {
    glm::vec3 Position;
    glm::vec2 TexCoords;
    glm::vec3 Normal;
};

struct Glyph { char c; unsigned char r[7]; bool desc; };   // font 5x7 (hanya karakter yang dipakai)
static const Glyph FONT[] = {
    {'0',{0x0E,0x11,0x13,0x15,0x19,0x11,0x0E},false}, {'1',{0x04,0x0C,0x04,0x04,0x04,0x04,0x0E},false},
    {'2',{0x0E,0x11,0x01,0x02,0x04,0x08,0x1F},false}, {'3',{0x1F,0x02,0x04,0x02,0x01,0x11,0x0E},false},
    {'4',{0x02,0x06,0x0A,0x12,0x1F,0x02,0x02},false}, {'5',{0x1F,0x10,0x1E,0x01,0x01,0x11,0x0E},false},
    {'6',{0x06,0x08,0x10,0x1E,0x11,0x11,0x0E},false}, {'7',{0x1F,0x01,0x02,0x04,0x08,0x08,0x08},false},
    {'8',{0x0E,0x11,0x11,0x0E,0x11,0x11,0x0E},false}, {'9',{0x0E,0x11,0x11,0x0F,0x01,0x02,0x0C},false},
    {':',{0x00,0x04,0x04,0x00,0x04,0x04,0x00},false}, {'-',{0x00,0x00,0x00,0x1F,0x00,0x00,0x00},false},
    {'A',{0x0E,0x11,0x11,0x1F,0x11,0x11,0x11},false}, {'E',{0x1F,0x10,0x10,0x1E,0x10,0x10,0x1F},false},
    {'K',{0x11,0x12,0x14,0x18,0x14,0x12,0x11},false}, {'L',{0x10,0x10,0x10,0x10,0x10,0x10,0x1F},false},
    {'M',{0x11,0x1B,0x15,0x15,0x11,0x11,0x11},false}, {'O',{0x0E,0x11,0x11,0x11,0x11,0x11,0x0E},false},
    {'P',{0x1E,0x11,0x11,0x1E,0x10,0x10,0x10},false}, {'V',{0x11,0x11,0x11,0x11,0x11,0x0A,0x04},false},
    {'a',{0x00,0x00,0x0E,0x01,0x0F,0x11,0x0F},false}, {'e',{0x00,0x00,0x0E,0x11,0x1F,0x10,0x0E},false},
    {'g',{0x0F,0x11,0x11,0x0F,0x01,0x11,0x0E},true},  {'i',{0x04,0x00,0x0C,0x04,0x04,0x04,0x0E},false},
    {'l',{0x0C,0x04,0x04,0x04,0x04,0x04,0x0E},false}, {'m',{0x00,0x00,0x1A,0x15,0x15,0x11,0x11},false},
    {'n',{0x00,0x00,0x16,0x19,0x11,0x11,0x11},false}, {'o',{0x00,0x00,0x0E,0x11,0x11,0x11,0x0E},false},
    {'t',{0x08,0x08,0x1C,0x08,0x08,0x09,0x06},false},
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
        glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex),
                     vertices.data(), GL_STATIC_DRAW);

        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int),
                     indices.data(), GL_STATIC_DRAW);

        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)0);
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                              (void*)offsetof(Vertex, TexCoords));
        glEnableVertexAttribArray(2);
        glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                              (void*)offsetof(Vertex, Normal));

        glBindVertexArray(0);
    }
};

//  Custom OBJ parser (format face: v/vt/vn)
bool loadObj(const char* path,
             std::vector<Vertex>& out_vert,
             std::vector<unsigned int>& out_ind) {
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

                if (vidx >= tmp_positions.size() ||
                    vtidx >= tmp_texcoords.size() ||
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

// Mesh lantai (quad besar, UV > 1 supaya tekstur di-tiling dengan GL_REPEAT)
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

//  Shader (Phong di Fragment Shader)
const char* vertexShaderSource = R"(
    #version 330 core
    layout (location = 0) in vec3 aPos;
    layout (location = 1) in vec2 aTexCoord;
    layout (location = 2) in vec3 aNormal;

    out vec2 TexCoord;
    out vec3 FragPos;
    out vec3 Normal;

    uniform mat4 model;
    uniform mat4 view;
    uniform mat4 projection;

    void main()
    {
        vec4 worldPos = model * vec4(aPos, 1.0);
        FragPos  = vec3(worldPos);
        Normal   = mat3(transpose(inverse(model))) * aNormal;
        TexCoord = aTexCoord;
        gl_Position = projection * view * worldPos;
    }
)";

const char* fragmentShaderSource = R"(
    #version 330 core
    out vec4 FragColor;

    in vec2 TexCoord;
    in vec3 FragPos;
    in vec3 Normal;

    uniform sampler2D texture1;
    uniform vec3  lightPos;
    uniform vec3  lightColor;
    uniform vec3  viewPos;
    uniform bool  lightOn;
    uniform bool  unlit;          // true -> dipakai untuk menggambar bola/kubus lampu
    uniform float specStrength;   // kekuatan specular material
    uniform float shininess;      // kekerasan highlight

    void main()
    {
        if (unlit) {
            FragColor = vec4(lightOn ? lightColor : lightColor * 0.25, 1.0);
            return;
        }

        vec3 texColor = texture(texture1, TexCoord).rgb;
        vec3 norm = normalize(Normal);
        vec3 result;

        if (lightOn) {
            vec3 ambient = 0.30 * lightColor;

            vec3  L    = normalize(lightPos - FragPos);
            float diff = max(dot(norm, L), 0.0);

            vec3  V    = normalize(viewPos - FragPos);
            vec3  R    = reflect(-L, norm);
            float spec = (diff > 0.0) ? pow(max(dot(V, R), 0.0), shininess) : 0.0;

            float d   = length(lightPos - FragPos);
            float att = 1.0 / (1.0 + 0.02 * d + 0.005 * d * d);

            result = (ambient + diff * lightColor * att) * texColor
                   + specStrength * spec * lightColor * att;
        } else {
            result = 0.10 * texColor;   // lampu mati -> hanya cahaya ambient redup
        }
        FragColor = vec4(result, 1.0);
    }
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

static unsigned int createBoardTexture() {
    const int W = 512, H = 256;
    std::vector<unsigned char> px(W * H * 3);

    // latar biru tua dengan garis tepi kuning
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            bool border = x < 6 || y < 6 || x >= W - 6 || y >= H - 6;
            glm::vec3 c = border ? glm::vec3(0.95f, 0.75f, 0.1f) : glm::vec3(0.08f, 0.15f, 0.35f);
            for (int k = 0; k < 3; k++) px[(y * W + x) * 3 + k] = (unsigned char)(c[k] * 255.0f);
        }

    // gambar teks (tiap piksel font = kotak scale x scale)
    auto drawText = [&](const std::string& s, int x0, int y0, int scale, glm::vec3 c) {
        for (char ch : s) {
            for (const Glyph& g : FONT) {
                if (g.c != ch) continue;
                int oy = g.desc ? 2 * scale : 0;
                for (int r = 0; r < 7; r++)
                    for (int col = 0; col < 5; col++)
                        if (g.r[r] & (0x10 >> col))
                            for (int dy = 0; dy < scale; dy++)
                                for (int dx = 0; dx < scale; dx++) {
                                    int X = x0 + col * scale + dx, Y = H - 1 - (y0 + oy + r * scale + dy);
                                    for (int k = 0; k < 3; k++) px[(Y * W + X) * 3 + k] = (unsigned char)(c[k] * 255.0f);
                                }
            }
            x0 += 6 * scale;
        }
    };

    drawText("KELOMPOK 5", 79, 24, 6, glm::vec3(1.0f, 0.85f, 0.2f));
    drawText("Anggota :", 40, 80, 4, glm::vec3(1.0f));
    drawText("412025026 - Viello", 40, 125, 4, glm::vec3(1.0f));
    drawText("412025033 - Emeli",  40, 165, 4, glm::vec3(1.0f));
    drawText("412025035 - Amelia", 40, 205, 4, glm::vec3(1.0f));

    unsigned int tex;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, W, H, 0, GL_RGB, GL_UNSIGNED_BYTE, px.data());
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
bool lightOn  = true;
bool vsyncOn  = true;
glm::vec3 lightPos(3.0f, 6.0f, 4.0f);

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

// true hanya pada saat tombol baru ditekan 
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

    // --- Lampu digerakkan ---
    float ls = 5.0f * dt;
    if (glfwGetKey(window, GLFW_KEY_J) == GLFW_PRESS) lightPos.x -= ls;
    if (glfwGetKey(window, GLFW_KEY_L) == GLFW_PRESS) lightPos.x += ls;
    if (glfwGetKey(window, GLFW_KEY_I) == GLFW_PRESS) lightPos.z -= ls;
    if (glfwGetKey(window, GLFW_KEY_K) == GLFW_PRESS) lightPos.z += ls;
    if (glfwGetKey(window, GLFW_KEY_U) == GLFW_PRESS) lightPos.y += ls;
    if (glfwGetKey(window, GLFW_KEY_O) == GLFW_PRESS) lightPos.y -= ls;

    // --- Toggle ---
    static bool pP = false, pF = false, pV = false;
    if (keyOnce(window, GLFW_KEY_P, pP)) useOrtho = !useOrtho;
    if (keyOnce(window, GLFW_KEY_F, pF)) lightOn = !lightOn;
    if (keyOnce(window, GLFW_KEY_V, pV)) {
        vsyncOn = !vsyncOn;
        glfwSwapInterval(vsyncOn ? 1 : 0);
    }
}

//  MAIN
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

    // --- Muat 2 model .obj eksternal ke struktur Mesh ---
    std::vector<Vertex> cubeV, cylV;
    std::vector<unsigned int> cubeI, cylI;
    if (!loadObj("cube.obj", cubeV, cubeI))     return -1;
    if (!loadObj("cylinder.obj", cylV, cylI))   return -1;
    Mesh cubeMesh(cubeV, cubeI);
    Mesh cylMesh(cylV, cylI);
    Mesh floorMesh = makeFloor(12.0f, 10.0f);

    // --- Tekstur ---
    unsigned int texMetal  = loadTexture("metal.jpg",  glm::vec3(0.7f, 0.72f, 0.78f));
    unsigned int texFloor  = loadTexture("lantai.jpg", glm::vec3(0.5f, 0.5f, 0.5f));
    unsigned int texCargo  = loadTexture("kargo.jpg",  glm::vec3(0.75f, 0.5f, 0.25f));
    unsigned int texBoard = createBoardTexture();
    
    // --- Lokasi uniform ---
    glUseProgram(prog);
    int locModel = glGetUniformLocation(prog, "model");
    int locView  = glGetUniformLocation(prog, "view");
    int locProj  = glGetUniformLocation(prog, "projection");
    int locSpec  = glGetUniformLocation(prog, "specStrength");
    int locShin  = glGetUniformLocation(prog, "shininess");
    int locUnlit = glGetUniformLocation(prog, "unlit");
    int locLPos  = glGetUniformLocation(prog, "lightPos");
    int locLCol  = glGetUniformLocation(prog, "lightColor");
    int locLOn   = glGetUniformLocation(prog, "lightOn");
    int locVPos  = glGetUniformLocation(prog, "viewPos");
    glUniform1i(glGetUniformLocation(prog, "texture1"), 0);

    // Menggambar satu bagian: matriks model + tekstur + material
    auto drawPart = [&](Mesh& mesh, const glm::mat4& model, unsigned int tex,
                        float spec, float shin) {
        glUniformMatrix4fv(locModel, 1, GL_FALSE, glm::value_ptr(model));
        glUniform1f(locSpec, spec);
        glUniform1f(locShin, shin);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, tex);
        mesh.Draw();
    };

    // --- Waktu & animasi (deltaTime dengan clamping) ---
    double lastFrame = glfwGetTime();
    float animTime   = 0.0f;  
    float cargoPhase = 0.0f;   // fase ping-pong kargo
    const float MAX_DT = 0.05f;

    double fpsTimer = glfwGetTime();
    int frames = 0;

    while (!glfwWindowShouldClose(window)) {
        double now = glfwGetTime();
        float dt = (float)(now - lastFrame);
        lastFrame = now;
        if (dt > MAX_DT) dt = MAX_DT;   

        processInput(window, dt);

        // Update animasi (semua berbasis dt)
        animTime   += dt;
        cargoPhase += dt * 0.25f;      

        // Kargo ping-pong (gelombang segitiga 0..1..0)
        float p = std::fmod(cargoPhase, 2.0f);
        if (p > 1.0f) p = 2.0f - p;
        float cargoX = -4.0f + 8.0f * p;

        // Sudut sendi lengan (siklik)
        float baseYaw  = -45.0f + 55.0f * std::sin(animTime * 0.5f);
        float shoulder = -(35.0f + 15.0f * std::sin(animTime * 0.9f));
        float elbow    = -(50.0f + 30.0f * std::sin(animTime * 1.3f + 1.0f));
        float grip     = 0.18f + 0.10f * std::sin(animTime * 2.5f);

        // ===== Render =====
        if (useOrtho) glClearColor(0.05f, 0.15f, 0.35f, 1.0f);   // nuansa blueprint
        else          glClearColor(0.2f, 0.3f, 0.3f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        int dw, dh;
        glfwGetFramebufferSize(window, &dw, &dh);
        if (dw == 0 || dh == 0) { glfwPollEvents(); continue; }   // window minimized
        float aspect = (float)dw / (float)dh;

        glm::mat4 projection;
        if (useOrtho) {
            float oh = 6.0f * (fov / 45.0f);   // FOV/scroll tetap berfungsi sebagai zoom
            float ow = oh * aspect;
            projection = glm::ortho(-ow, ow, -oh, oh, -50.0f, 100.0f);
        } else {
            projection = glm::perspective(glm::radians(fov), aspect, 0.1f, 100.0f);
        }
        glm::mat4 view = glm::lookAt(cameraPos, cameraPos + cameraFront, cameraUp);

        glUseProgram(prog);
        glUniformMatrix4fv(locProj, 1, GL_FALSE, glm::value_ptr(projection));
        glUniformMatrix4fv(locView, 1, GL_FALSE, glm::value_ptr(view));
        glUniform3fv(locLPos, 1, glm::value_ptr(lightPos));
        glUniform3f(locLCol, 1.0f, 0.95f, 0.85f);
        glUniform1i(locLOn, lightOn ? 1 : 0);
        glUniform3fv(locVPos, 1, glm::value_ptr(cameraPos));
        glUniform1i(locUnlit, 0);

        // --- Lantai pabrik (spec rendah, tekstur di-tiling) ---
        drawPart(floorMesh, glm::mat4(1.0f), texFloor, 0.15f, 16.0f);

        // --- Basis robot ---
        drawPart(cylMesh, tr(0, 0.2f, 0) * sc(2.4f, 0.4f, 2.4f), texMetal, 1.0f, 128.0f);

        // --- Papan identitas kelompok ---
        drawPart(cubeMesh, tr(-5.0f, 2.0f, -2.0f) * sc(4.0f, 2.0f, 0.15f), texBoard, 0.0f, 1.0f);
        
        // --- Turret (berputar yaw) ---
        glm::mat4 M0 = tr(0, 0.4f, 0) * rotY(baseYaw);
        drawPart(cylMesh, M0 * tr(0, 0.3f, 0) * sc(1.4f, 0.6f, 1.4f), texMetal, 1.0f, 128.0f);

        // --- Sendi bahu + segmen lengan 1 ---
        glm::mat4 M1 = M0 * tr(0, 0.6f, 0) * rotZ(shoulder);
        drawPart(cylMesh, M1 * rotX(90.0f) * sc(0.6f, 0.7f, 0.6f), texMetal, 1.0f, 128.0f);
        drawPart(cubeMesh, M1 * tr(0, 1.0f, 0) * sc(0.35f, 2.0f, 0.35f), texMetal, 1.0f, 128.0f);

        // --- Sendi siku + segmen lengan 2 ---
        glm::mat4 M2 = M1 * tr(0, 2.0f, 0) * rotZ(elbow);
        drawPart(cylMesh, M2 * rotX(90.0f) * sc(0.5f, 0.6f, 0.5f), texMetal, 1.0f, 128.0f);
        drawPart(cubeMesh, M2 * tr(0, 0.8f, 0) * sc(0.28f, 1.6f, 0.28f), texMetal, 1.0f, 128.0f);

        // --- Pergelangan & capit (membuka-menutup) ---
        glm::mat4 M3 = M2 * tr(0, 1.6f, 0);
        drawPart(cubeMesh, M3 * tr(0, 0.1f, 0) * sc(0.6f, 0.2f, 0.4f), texMetal, 1.0f, 128.0f);
        drawPart(cubeMesh, M3 * tr(-grip, 0.4f, 0) * sc(0.1f, 0.5f, 0.3f), texMetal, 1.0f, 128.0f);
        drawPart(cubeMesh, M3 * tr( grip, 0.4f, 0) * sc(0.1f, 0.5f, 0.3f), texMetal, 1.0f, 128.0f);

        // --- Konveyor + kargo ping-pong ---
        drawPart(cubeMesh, tr(0, 0.15f, 3.4f) * sc(10.0f, 0.3f, 1.6f), texMetal, 0.7f, 64.0f);
        drawPart(cubeMesh, tr(cargoX, 0.7f, 3.4f) * sc(0.8f, 0.8f, 0.8f), texCargo, 0.3f, 32.0f);

        // --- Penanda posisi lampu (unlit) ---
        glUniform1i(locUnlit, 1);
        drawPart(cubeMesh, tr(lightPos.x, lightPos.y, lightPos.z) * sc(0.25f, 0.25f, 0.25f),
                 texMetal, 0.0f, 1.0f);
        glUniform1i(locUnlit, 0);

        // Judul jendela: FPS + status toggle
        frames++;
        if (now - fpsTimer >= 0.5) {
            std::string title = "Lengan Robot Pabrik | FPS " + std::to_string((int)(frames / (now - fpsTimer))) +
                                " | " + (useOrtho ? "Orthographic" : "Perspective") +
                                " | Lampu " + (lightOn ? "ON" : "OFF") +
                                " | VSync " + (vsyncOn ? "ON" : "OFF");
            glfwSetWindowTitle(window, title.c_str());
            frames = 0;
            fpsTimer = now;
        }

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    cubeMesh.cleanup();
    cylMesh.cleanup();
    floorMesh.cleanup();
    glDeleteTextures(1, &texMetal);
    glDeleteTextures(1, &texFloor);
    glDeleteTextures(1, &texCargo);
    glDeleteTextures(1, &texBoard);
    glDeleteProgram(prog);

    glfwTerminate();
    return 0;
}
