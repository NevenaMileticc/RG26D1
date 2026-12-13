#include "gl_utils.h"
#include <fstream>
#include <sstream>
#include <iostream>
#include <string>
#include <cstdlib>

// folder sa sejderima; CMake ga postavlja na apsolutnu putanju, pa igra radi iz bilo kog foldera
#ifndef RG_SHADER_DIR
#define RG_SHADER_DIR "shaders"
#endif

static std::string readFile(const std::string& path) {
    std::ifstream f(path);
    if (!f) { std::cerr << "Ne mogu da otvorim " << path << "\n"; std::exit(1); }
    std::stringstream ss; ss << f.rdbuf();
    return ss.str();
}

static GLuint compile(GLenum type, const char* file) {
    std::string path = std::string(RG_SHADER_DIR) + "/" + file;
    std::string src = readFile(path);
    const char* c = src.c_str();
    GLuint s = glCreateShader(type);
    glShaderSource(s, 1, &c, nullptr);
    glCompileShader(s);
    GLint ok; glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[1024]; glGetShaderInfoLog(s, 1024, nullptr, log);
        std::cerr << path << ":\n" << log << "\n"; std::exit(1);
    }
    return s;
}

GLuint makeProgram(const char* vs, const char* fs) {
    GLuint v = compile(GL_VERTEX_SHADER, vs), f = compile(GL_FRAGMENT_SHADER, fs);
    GLuint p = glCreateProgram();
    glAttachShader(p, v); glAttachShader(p, f); glLinkProgram(p);
    GLint ok; glGetProgramiv(p, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[1024]; glGetProgramInfoLog(p, 1024, nullptr, log);
        std::cerr << "Link: " << log << "\n"; std::exit(1);
    }
    glDeleteShader(v); glDeleteShader(f);
    return p;
}
