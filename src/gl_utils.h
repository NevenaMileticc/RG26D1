// gl_utils.h - ucitavanje i kompajliranje sejdera
#pragma once
#include <glad/gl.h>

// ucita, kompajlira i povezuje vertex i fragment sejder (samo imena fajlova iz foldera shaders);
// pri gresci ispise log i izlazi
GLuint makeProgram(const char* vertexFile, const char* fragmentFile);
