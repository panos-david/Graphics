//
// Εργασία 1Γ – 2025 – Καταστροφέας
//
// Φοιτητές:
//  - Ντούτσης Παναγιώτης Δαυίδ, ΑΜ: 5479
//  - Μίλσης Δημήτριος, ΑΜ: 4964
//
// Αρχείο υλοποίησης: Source-1C.cpp
//
#include <stdio.h>
#include <stdlib.h>
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <algorithm>
// Prevent Windows min/max macros from interfering with GLM
#define NOMINMAX
// GLEW
#include <GL/glew.h>
// GLFW
#include <GLFW/glfw3.h>
GLFWwindow* window;
// GLM
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
using namespace glm;
using namespace std;

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"


GLuint LoadShaders(const char* vertex_file_path, const char* fragment_file_path) {

    GLuint VertexShaderID = glCreateShader(GL_VERTEX_SHADER);
    GLuint FragmentShaderID = glCreateShader(GL_FRAGMENT_SHADER);

    //   Load vertex shader  
    std::string VertexShaderCode;
    std::ifstream vStream(vertex_file_path, std::ios::in);
    if (!vStream.is_open()) {
        printf("Impossible to open %s.\n", vertex_file_path);
        return 0;
    }
    {
        std::stringstream s;
        s << vStream.rdbuf();
        VertexShaderCode = s.str();
    }

    //  Load fragment shader  
    std::string FragmentShaderCode;
    std::ifstream fStream(fragment_file_path, std::ios::in);
    if (!fStream.is_open()) {
        printf("Impossible to open %s.\n", fragment_file_path);
        return 0;
    }
    {
        std::stringstream s;
        s << fStream.rdbuf();
        FragmentShaderCode = s.str();
    }

    GLint Result;
    int InfoLogLength;

    //   Compile vertex shader  
    char const* vsPtr = VertexShaderCode.c_str();
    glShaderSource(VertexShaderID, 1, &vsPtr, NULL);
    glCompileShader(VertexShaderID);

    glGetShaderiv(VertexShaderID, GL_COMPILE_STATUS, &Result);
    glGetShaderiv(VertexShaderID, GL_INFO_LOG_LENGTH, &InfoLogLength);
    if (InfoLogLength > 0) {
        std::vector<char> msg(InfoLogLength + 1);
        glGetShaderInfoLog(VertexShaderID, InfoLogLength, NULL, msg.data());
        printf("%s\n", msg.data());
    }

    //   Compile fragment shader  
    char const* fsPtr = FragmentShaderCode.c_str();
    glShaderSource(FragmentShaderID, 1, &fsPtr, NULL);
    glCompileShader(FragmentShaderID);

    glGetShaderiv(FragmentShaderID, GL_COMPILE_STATUS, &Result);
    glGetShaderiv(FragmentShaderID, GL_INFO_LOG_LENGTH, &InfoLogLength);
    if (InfoLogLength > 0) {
        std::vector<char> msg(InfoLogLength + 1);
        glGetShaderInfoLog(FragmentShaderID, InfoLogLength, NULL, msg.data());
        printf("%s\n", msg.data());
    }

    //   Link program  
    GLuint ProgramID = glCreateProgram();
    glAttachShader(ProgramID, VertexShaderID);
    glAttachShader(ProgramID, FragmentShaderID);

    glBindAttribLocation(ProgramID, 0, "vertexPosition_modelspace");
    glBindAttribLocation(ProgramID, 1, "vertexColor");
    glBindAttribLocation(ProgramID, 2, "vertexUV");

    glLinkProgram(ProgramID);

    glGetProgramiv(ProgramID, GL_LINK_STATUS, &Result);
    glGetProgramiv(ProgramID, GL_INFO_LOG_LENGTH, &InfoLogLength);
    if (InfoLogLength > 0) {
        std::vector<char> msg(InfoLogLength + 1);
        glGetProgramInfoLog(ProgramID, InfoLogLength, NULL, msg.data());
        printf("%s\n", msg.data());
    }

    glDeleteShader(VertexShaderID);
    glDeleteShader(FragmentShaderID);

    return ProgramID;
}


// Texture Loader (stb_image) - with multiple path search


std::string findAssetFile(const std::string& filename) {
    // Πιθανές τοποθεσίες του αρχείου - ελέγχουμε πολλαπλές θέσεις
    std::vector<std::string> searchPaths = {
        filename,                           // Τρέχον directory
        "./" + filename,                    // Τρέχον directory (explicit)
        "../" + filename,                   // Parent directory
        "../../" + filename,                // Two levels up
        "../../../" + filename,             // Three levels up
        "assets/" + filename,               // Assets folder
        "../assets/" + filename,            // Parent assets folder
        "../../assets/" + filename,         // Two levels up assets
        "textures/" + filename,             // Textures folder
        "../textures/" + filename,          // Parent textures folder
    };

    for (const auto& path : searchPaths) {
        std::ifstream test(path);
        if (test.good()) {
            std::cout << "✓ Found asset at: " << path << "\n";
            return path;
        }
    }

    // Αν δεν βρεθεί, τυπώνουμε όλες τις τοποθεσίες που δοκιμάσαμε
    std::cerr << "✗ Asset not found: " << filename << "\n";
    std::cerr << "  Searched in the following locations:\n";
    for (const auto& path : searchPaths) {
        std::cerr << "    - " << path << "\n";
    }
    return filename;
}

GLuint loadTexture(const char* path) {

    std::string fullPath = findAssetFile(path);

    int w, h, ch;
    stbi_set_flip_vertically_on_load(true);
    unsigned char* data = stbi_load(fullPath.c_str(), &w, &h, &ch, 0);

    if (!data) {
        std::cerr << "✗ Failed to load texture: " << fullPath << "\n";
        std::cerr << "  Original requested: " << path << "\n";
        return 0;
    }

    std::cout << "✓ Texture loaded successfully: " << fullPath 
              << " (" << w << "x" << h << ", channels: " << ch << ")\n";

    GLenum fmt = (ch == 4 ? GL_RGBA : GL_RGB);

    GLuint tex;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);

    glTexImage2D(GL_TEXTURE_2D, 0, fmt, w, h, 0, fmt, GL_UNSIGNED_BYTE, data);
    glGenerateMipmap(GL_TEXTURE_2D);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    stbi_image_free(data);
    return tex;
}


// Camera TYPE A — EXACTLY AS EXERCISE


float camPitch = 0.0f;    // W / X rotates around X
float camYaw = 0.0f;    // Q / Z rotates around Y
float camDist = 20.0f;   // +/- change distance ONLY

glm::mat4 ViewMatrix;
glm::mat4 ProjectionMatrix;

void computeCamera() {

    glm::vec3 base(0.0f, -5.0f, camDist);

    glm::mat4 Rx = glm::rotate(glm::mat4(1.0f), camPitch, glm::vec3(1, 0, 0));
    glm::mat4 Ry = glm::rotate(glm::mat4(1.0f), camYaw, glm::vec3(0, 1, 0));

    glm::vec3 eye = glm::vec3(Ry * Rx * glm::vec4(base, 1.0f));

    ViewMatrix = glm::lookAt(
        eye,
        glm::vec3(0, 0, 0),
        glm::vec3(0, 1, 0)
    );
}

//  PART 2 — OBJ LOADER + MESH BUILDER + BOUNDS



//  OBJ STRUCT


struct OBJMesh {
    std::vector<glm::vec3> positions;
    std::vector<glm::vec2> uvs;
};

// Negative index fix (Blender-style)
static int fixIndex(int idx, int count) {
    if (idx > 0) return idx - 1;
    if (idx < 0) return count + idx;
    return 0;
}


//  OBJ LOADER  (supports v, vt, vn, f with all formats: v/t/n, v//n, v/t)


OBJMesh loadOBJ(const std::string& path) {

    OBJMesh out;

    std::ifstream file(path);
    if (!file.is_open()) {
        std::cerr << "Could not open OBJ: " << path << "\n";
        return out;
    }

    std::vector<glm::vec3> tempPos;
    std::vector<glm::vec2> tempUV;
    std::vector<glm::vec3> tempNorm;

    std::string line;
    while (std::getline(file, line)) {

        if (line.size() < 2) continue;

        std::stringstream ss(line);
        std::string type;
        ss >> type;

        // vertex positions
        if (type == "v") {
            float x, y, z;
            ss >> x >> y >> z;
            tempPos.emplace_back(x, y, z);
        }
        // texture coordinates
        else if (type == "vt") {
            float u, v;
            ss >> u >> v;
            tempUV.emplace_back(u, v);
        }
        // normals
        else if (type == "vn") {
            float x, y, z;
            ss >> x >> y >> z;
            tempNorm.emplace_back(x, y, z);
        }
        // faces
        else if (type == "f") {
            std::vector<std::string> tokens;
            std::string tok;
            while (ss >> tok) tokens.push_back(tok);

            auto parseFaceIndex = [&](const std::string& s,
                int& vi, int& ti, int& ni) {
                    vi = ti = ni = 0;
                    int p1 = s.find('/');
                    if (p1 == std::string::npos) {
                        vi = std::stoi(s);
                        return;
                    }
                    int p2 = s.find('/', p1 + 1);

                    vi = std::stoi(s.substr(0, p1));

                    if (p2 == std::string::npos) {
                        // v/t
                        if (p1 + 1 < (int)s.size())
                            ti = std::stoi(s.substr(p1 + 1));
                    }
                    else {
                        // v/t/n or v//n
                        if (p2 > p1 + 1)
                            ti = std::stoi(s.substr(p1 + 1, p2 - p1 - 1));
                        if (p2 + 1 < (int)s.size())
                            ni = std::stoi(s.substr(p2 + 1));
                    }
                };

            auto pushTri = [&](int a, int b, int c) {
                int vi[3], ti[3], ni[3];

                parseFaceIndex(tokens[a], vi[0], ti[0], ni[0]);
                parseFaceIndex(tokens[b], vi[1], ti[1], ni[1]);
                parseFaceIndex(tokens[c], vi[2], ti[2], ni[2]);

                for (int k = 0; k < 3; k++) {
                    int idxV = fixIndex(vi[k], tempPos.size());
                    out.positions.push_back(tempPos[idxV]);

                    if (ti[k] != 0) {
                        int idxT = fixIndex(ti[k], tempUV.size());
                        out.uvs.push_back(tempUV[idxT]);
                    }
                    else {
                        out.uvs.emplace_back(0.0f, 0.0f);
                    }
                }
                };

            if (tokens.size() == 3)          pushTri(0, 1, 2);
            else if (tokens.size() == 4) { pushTri(0, 1, 2); pushTri(0, 2, 3); }
            else if (tokens.size() > 4) {
                for (size_t i = 1; i + 1 < tokens.size(); i++)
                    pushTri(0, i, i + 1);
            }
        }
    }

    return out;
}


//  BUILD MESH (VAO + VBO pos + color + uv)


struct Mesh {
    GLuint vao = 0;
    GLuint vboPos = 0;
    GLuint vboCol = 0;
    GLuint vboUV = 0;
    GLsizei vertexCount = 0;
};

static std::vector<float> makeSolidColor(int count, const glm::vec4& c) {
    std::vector<float> out;
    out.reserve(count * 4);
    for (int i = 0; i < count; i++) {
        out.push_back(c.r);
        out.push_back(c.g);
        out.push_back(c.b);
        out.push_back(c.a);
    }
    return out;
}

Mesh meshFromOBJ(const OBJMesh& obj, const glm::vec4& color, bool textured) {
    Mesh m;
    auto col = makeSolidColor(obj.positions.size(), color);

    glGenVertexArrays(1, &m.vao);
    glBindVertexArray(m.vao);

    glGenBuffers(1, &m.vboPos);
    glBindBuffer(GL_ARRAY_BUFFER, m.vboPos);
    glBufferData(GL_ARRAY_BUFFER, obj.positions.size() * sizeof(glm::vec3), obj.positions.data(), GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, (void*)0);

    glGenBuffers(1, &m.vboCol);
    glBindBuffer(GL_ARRAY_BUFFER, m.vboCol);
    glBufferData(GL_ARRAY_BUFFER, col.size() * sizeof(float), col.data(), GL_STATIC_DRAW);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, 0, (void*)0);

    glGenBuffers(1, &m.vboUV);
    glBindBuffer(GL_ARRAY_BUFFER, m.vboUV);
    glBufferData(GL_ARRAY_BUFFER, obj.uvs.size() * sizeof(glm::vec2), obj.uvs.data(), GL_STATIC_DRAW);
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 0, (void*)0);

    m.vertexCount = obj.positions.size();

    glBindVertexArray(0);
    return m;
}


//  BOX MESH (for bullets)


Mesh makeBoxMesh(float sx, float sy, float sz, const glm::vec4& c) {

    std::vector<float> pos;
    std::vector<float> uv;

    float x0 = 0, y0 = 0, z0 = 0;
    float x1 = sx, y1 = sy, z1 = sz;

    float d[] = {
        // front
        x0,y0,z0, x1,y0,z0, x1,y1,z0,
        x0,y0,z0, x1,y1,z0, x0,y1,z0,
        // back
        x0,y0,z1, x1,y1,z1, x1,y0,z1,
        x0,y0,z1, x0,y1,z1, x1,y1,z1,
        // left
        x0,y0,z0, x0,y1,z1, x0,y0,z1,
        x0,y0,z0, x0,y1,z0, x0,y1,z1,
        // right
        x1,y0,z0, x1,y0,z1, x1,y1,z1,
        x1,y0,z0, x1,y1,z1, x1,y1,z0
    };

    pos.insert(pos.end(), d, d + 8 * 9);

    for (int i = 0;i < 8 * 3;i++) {
        float x = d[3 * i], z = d[3 * i + 2];
        uv.push_back((x - x0) / sx);
        uv.push_back((z - z0) / sz);
    }

    Mesh m;
    auto col = makeSolidColor(pos.size() / 3, c);

    glGenVertexArrays(1, &m.vao);
    glBindVertexArray(m.vao);

    glGenBuffers(1, &m.vboPos);
    glBindBuffer(GL_ARRAY_BUFFER, m.vboPos);
    glBufferData(GL_ARRAY_BUFFER, pos.size() * sizeof(float), pos.data(), GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, (void*)0);

    glGenBuffers(1, &m.vboCol);
    glBindBuffer(GL_ARRAY_BUFFER, m.vboCol);
    glBufferData(GL_ARRAY_BUFFER, col.size() * sizeof(float), col.data(), GL_STATIC_DRAW);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, 0, (void*)0);

    glGenBuffers(1, &m.vboUV);
    glBindBuffer(GL_ARRAY_BUFFER, m.vboUV);
    glBufferData(GL_ARRAY_BUFFER, uv.size() * sizeof(float), uv.data(), GL_STATIC_DRAW);
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 0, (void*)0);

    m.vertexCount = pos.size() / 3;

    glBindVertexArray(0);
    return m;
}


//  BOUNDS (AABB) for collisions


struct Bounds {
    glm::vec3 min;
    glm::vec3 max;
};

struct BoundsBox {
    glm::vec3 min;
    glm::vec3 max;
};

Bounds computeBounds(const OBJMesh& obj) {

    Bounds b;
    if (obj.positions.empty()) {
        b.min = glm::vec3(0);
        b.max = glm::vec3(0);
        return b;
    }

    b.min = b.max = obj.positions[0];

    for (auto& p : obj.positions) {
        b.min = glm::min(b.min, p);
        b.max = glm::max(b.max, p);
    }
    return b;
}

static bool overlap1D(float a1, float a2, float b1, float b2) {
    return (a2 >= b1) && (b2 >= a1);
}

bool aabbIntersect(const Bounds& A, const glm::vec3& tA,
    const Bounds& B, const glm::vec3& tB) {

    glm::vec3 Amin = A.min + tA;
    glm::vec3 Amax = A.max + tA;
    glm::vec3 Bmin = B.min + tB;
    glm::vec3 Bmax = B.max + tB;

    return overlap1D(Amin.x, Amax.x, Bmin.x, Bmax.x) &&
        overlap1D(Amin.y, Amax.y, Bmin.y, Bmax.y) &&
        overlap1D(Amin.z, Amax.z, Bmin.z, Bmax.z);
}

bool aabbIntersectBox(const Bounds& A, const glm::vec3& tA,
    const BoundsBox& B, const glm::vec3& tB) {

    glm::vec3 Amin = A.min + tA;
    glm::vec3 Amax = A.max + tA;
    glm::vec3 Bmin = B.min + tB;
    glm::vec3 Bmax = B.max + tB;

    return overlap1D(Amin.x, Amax.x, Bmin.x, Bmax.x) &&
        overlap1D(Amin.y, Amax.y, Bmin.y, Bmax.y) &&
        overlap1D(Amin.z, Amax.z, Bmin.z, Bmax.z);
}

//  PART 3 — GAME STRUCTS + MAIN LOOP


struct Enemy {
    glm::vec3 translation;
    bool alive = true;
};

struct Bullet {
    glm::vec3 translation;
    bool active = false;
};

int main() {

    //      - GLFW / WINDOW INIT        -

    if (!glfwInit()) {
        fprintf(stderr, "Failed to initialize GLFW\n");
        return -1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    window = glfwCreateWindow(
        850, 850,
        u8"Εργασία 1Γ – 2025 – Καταστροφέας",
        nullptr, nullptr
    );

    if (!window) {
        fprintf(stderr, "Failed to open GLFW window.\n");
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);
    glfwSwapInterval(1); // VSync

    //      - GLEW INIT           --

    glewExperimental = GL_TRUE;
    if (glewInit() != GLEW_OK) {
        fprintf(stderr, "Failed to initialize GLEW\n");
        return -1;
    }

    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glClearColor(0.2f, 0.2f, 0.25f, 1.0f);

    //      - SHADERS            

    GLuint programID = LoadShaders(
        "P1CVertexShader.vertexshader",
        "P1CFragmentShader.fragmentshader"
    );
    if (!programID) {
        fprintf(stderr, "Failed to load shaders\n");
        return -1;
    }

    GLuint MatrixID = glGetUniformLocation(programID, "MVP");
    GLuint SamplerID = glGetUniformLocation(programID, "myTextureSampler");
    GLuint UseTextureID = glGetUniformLocation(programID, "useTexture");


    //      - PROJECTION / CAMERA        

    ProjectionMatrix = glm::perspective(
        glm::radians(60.0f),
        1.0f,       // 850/850
        0.1f,
        200.0f
    );

    // Type A camera — αρχικές τιμές
    camPitch = 0.0f;
    camYaw = 0.0f;
    camDist = 20.0f;
    computeCamera();   // ΠΟΛΥ ΣΗΜΑΝΤΙΚΟ: αρχικοποίηση ViewMatrix

    //      - TEXTURE            

    GLuint textureID = loadTexture("textureA.jpg");
    if (!textureID) {
        // Δημιουργούμε ένα fallback λευκό texture 1x1
        std::cerr << "\n⚠️  WARNING: Texture not found! Creating fallback white texture.\n";
        std::cerr << "    To fix this, place textureA.jpg in one of these locations:\n";
        std::cerr << "    1. Same folder as the .exe file\n";
        std::cerr << "    2. Parent folder (../)\n";
        std::cerr << "    3. In an 'assets' or 'textures' subfolder\n\n";
        
        // Δημιουργία λευκού texture 1x1 pixel
        unsigned char whitePixel[] = {255, 255, 255, 255};
        glGenTextures(1, &textureID);
        glBindTexture(GL_TEXTURE_2D, textureID);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, whitePixel);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        
        std::cout << "✓ Fallback texture created. Program will continue...\n\n";
    }

    //      - LOAD OBJs           -

    OBJMesh Aobj = loadOBJ("CharacterA.obj");
    OBJMesh CubeObj = loadOBJ("cube.obj");
    
    // DEBUG: Ελέγχουμε αν έχουμε UV coordinates
    std::cout << "CharacterA: " << Aobj.positions.size() << " vertices, " 
              << Aobj.uvs.size() << " UV coords\n";
    std::cout << "Cube: " << CubeObj.positions.size() << " vertices, " 
              << CubeObj.uvs.size() << " UV coords\n";

    Mesh characterMesh = meshFromOBJ(Aobj, glm::vec4(1, 1, 1, 1), true);
    Mesh cubeMesh = meshFromOBJ(CubeObj, glm::vec4(1.0f, 1.0f, 0.0f, 1.0f), false);

    if (characterMesh.vertexCount == 0 || cubeMesh.vertexCount == 0) {
        std::cerr << "OBJ meshes failed to load, aborting.\n";
        return -1;
    }

    //      - COLLISION BOUNDS         

    Bounds charBounds = computeBounds(Aobj);
    Bounds cubeBounds = computeBounds(CubeObj);

    // Βρίσκουμε την κορυφή του CharacterA (μέγιστο y)
    glm::vec3 apexLocal = Aobj.positions[0];
    for (auto& p : Aobj.positions) {
        if (p.y > apexLocal.y) apexLocal = p;
    }

    //      - BULLET MESH          --

    float bulletSX = 0.25f, bulletSY = 0.5f, bulletSZ = 0.25f;

    Mesh bulletMesh = makeBoxMesh(
        bulletSX, bulletSY, bulletSZ,
        glm::vec4(1.0f, 1.0f, 0.0f, 1.0f)   // κίτρινο
    );

    BoundsBox bulletBounds;
    bulletBounds.min = glm::vec3(0, 0, 0);
    bulletBounds.max = glm::vec3(bulletSX, bulletSY, bulletSZ);

    //      - GAME STATE           

    float AposX = 0.0f;   // θέση CharacterA στον x
    float stepA = 1.5f;   // βήμα κίνησης (a/2)
    bool  playerAlive = true;
    bool  gameOver = false;

    // Εχθροί: 5 cubes σε γραμμή, πάνω
    std::vector<Enemy> enemies;
    for (int i = 0; i < 5; ++i) {
        Enemy e;
        e.translation = glm::vec3(-9.0f + i * 4.0f, 10.0f, 0.0f);
        e.alive = true;
        enemies.push_back(e);
    }

    double enemyTimer = 0.0;
    const double enemyStepSec = 5.0;
    float enemyStepY = -1.0f;   // m/2 προς τα κάτω

    // Bullets
    std::vector<Bullet> bullets;
    float bulletSpeed = 8.0f;
    float bulletMaxY = 25.0f;

    //      - INPUT STATE (edge detection)     

    bool prevJ = false, prevL = false;
    bool prevW = false, prevXk = false;
    bool prevQ = false, prevZk = false;
    bool prevPlus = false, prevMinus = false;
    bool prevSpace = false;

    auto keyPressed = [&](int key) {
        return glfwGetKey(window, key) == GLFW_PRESS;
        };

    double lastTime = glfwGetTime();

    //      - MAIN LOOP           -

    while (!glfwWindowShouldClose(window) &&
        glfwGetKey(window, GLFW_KEY_ESCAPE) != GLFW_PRESS &&
        glfwGetKey(window, GLFW_KEY_1) != GLFW_PRESS) {

        double now = glfwGetTime();
        double deltaTime = now - lastTime;
        lastTime = now;
        enemyTimer += deltaTime;

        //   Clear & basic state  
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glUseProgram(programID);

        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, textureID);
        glUniform1i(SamplerID, 0);

        //      - INPUT: CharacterA movement    --

        if (!gameOver && playerAlive) {
            bool J = keyPressed(GLFW_KEY_J);
            bool L = keyPressed(GLFW_KEY_L);

            if (J && !prevJ) AposX -= stepA;
            if (L && !prevL) AposX += stepA;

            prevJ = J;
            prevL = L;
        }

        //      - INPUT: Camera controls     --

        bool kpPlus = keyPressed(GLFW_KEY_KP_ADD);
        bool kpMinus = keyPressed(GLFW_KEY_KP_SUBTRACT);
        bool W = keyPressed(GLFW_KEY_W);
        bool Xk = keyPressed(GLFW_KEY_X);
        bool Q = keyPressed(GLFW_KEY_Q);
        bool Zk = keyPressed(GLFW_KEY_Z);

        // Zoom only changes distance (Type A)
        if (kpPlus && !prevPlus) {
            camDist -= 1.0f;
            if (camDist < 5.0f) camDist = 5.0f;
            computeCamera();
        }
        if (kpMinus && !prevMinus) {
            camDist += 1.0f;
            if (camDist > 100.0f) camDist = 100.0f;
            computeCamera();
        }
        prevPlus = kpPlus;
        prevMinus = kpMinus;

        // Pitch (X-axis)
        if (W && !prevW) {
            camPitch += 0.05f;
            computeCamera();
        }
        if (Xk && !prevXk) {
            camPitch -= 0.05f;
            computeCamera();
        }

        // Yaw (Y-axis)
        if (Q && !prevQ) {
            camYaw += 0.05f;
            computeCamera();
        }
        if (Zk && !prevZk) {
            camYaw -= 0.05f;
            computeCamera();
        }

        prevW = W;
        prevXk = Xk;
        prevQ = Q;
        prevZk = Zk;

        //      - INPUT: Shooting        -

        bool Space = keyPressed(GLFW_KEY_SPACE);
        if (Space && !prevSpace && !gameOver && playerAlive) {
            Bullet b;
            b.active = true;

            glm::vec3 charTrans(AposX, 0.0f, 0.0f);
            glm::vec3 apexWorld = apexLocal + charTrans;

            // Βάση bullet να ξεκινάει από την κορυφή
            b.translation = apexWorld - glm::vec3(
                bulletSX * 0.5f,
                0.0f,
                bulletSZ * 0.5f
            );

            bullets.push_back(b);
        }
        prevSpace = Space;

        //      - ENEMY MOTION         -

        if (!gameOver) {
            if (enemyTimer >= enemyStepSec) {
                enemyTimer -= enemyStepSec;
                for (auto& e : enemies) {
                    if (!e.alive) continue;
                    e.translation.y += enemyStepY; // προς τα κάτω
                }
            }
        }

        //      - BULLET MOTION         

        for (auto& b : bullets) {
            if (!b.active) continue;
            if (!gameOver) {
                b.translation.y += bulletSpeed * (float)deltaTime;
            }
            if (b.translation.y > bulletMaxY) {
                b.active = false;
            }
        }

        //      - COLLISIONS: bullets vs enemies   -

        if (!gameOver) {
            for (auto& b : bullets) {
                if (!b.active) continue;

                for (auto& e : enemies) {
                    if (!e.alive) continue;

                    if (aabbIntersectBox(
                        cubeBounds, e.translation,
                        bulletBounds, b.translation
                    )) {
                        e.alive = false;
                        b.active = false;
                        break;
                    }
                }
            }
        }

        //      - COLLISIONS: enemies vs CharacterA  -

        if (!gameOver && playerAlive) {
            glm::vec3 charTrans(AposX, 0.0f, 0.0f);

            for (auto& e : enemies) {
                if (!e.alive) continue;

                if (aabbIntersect(
                    charBounds, charTrans,
                    cubeBounds, e.translation
                )) {
                    gameOver = true;
                    playerAlive = false;
                    break;
                }
            }
        }

        //      - RENDERING          -

        glm::mat4 MVP;

        // CharacterA
        if (playerAlive) {
            glm::mat4 ModelA = glm::translate(
                glm::mat4(1.0f),
                glm::vec3(AposX, 0.0f, 0.0f)
            );
            MVP = ProjectionMatrix * ViewMatrix * ModelA;
            glUniformMatrix4fv(MatrixID, 1, GL_FALSE, &MVP[0][0]);
            glUniform1i(UseTextureID, 1);
            glBindVertexArray(characterMesh.vao);
            glDrawArrays(GL_TRIANGLES, 0, characterMesh.vertexCount);
        }

        // Enemies (cubes)
        for (auto& e : enemies) {
            if (!e.alive) continue;

            glm::mat4 ModelE = glm::translate(
                glm::mat4(1.0f),
                e.translation
            );
            MVP = ProjectionMatrix * ViewMatrix * ModelE;
            glUniformMatrix4fv(MatrixID, 1, GL_FALSE, &MVP[0][0]);
            glUniform1i(UseTextureID, 0);
            glBindVertexArray(cubeMesh.vao);
            glDrawArrays(GL_TRIANGLES, 0, cubeMesh.vertexCount);
        }

        // Bullets
        for (auto& b : bullets) {
            if (!b.active) continue;

            glm::mat4 ModelB = glm::translate(
                glm::mat4(1.0f),
                b.translation
            );
            MVP = ProjectionMatrix * ViewMatrix * ModelB;
            glUniformMatrix4fv(MatrixID, 1, GL_FALSE, &MVP[0][0]);

            glUniform1i(UseTextureID, 0);          // ⚠️ ΧΩΡΙΣ texture -> κίτρινο
            glBindVertexArray(bulletMesh.vao);
            glDrawArrays(GL_TRIANGLES, 0, bulletMesh.vertexCount);
        }

        //      - SWAP / POLL         --

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}