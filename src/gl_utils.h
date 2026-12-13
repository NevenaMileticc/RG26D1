// gl_utils.h - ucitavanje i kompajliranje sejdera
#pragma once
#include <glad/glad.h>

// ucita, kompajlira i povezuje vertex i fragment sejder; pri gresci ispise log i izlazi
GLuint makeProgram(const char* vertexPath, const char* fragmentPath);
