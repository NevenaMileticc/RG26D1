// optics.h - fizika svetlosti: ogledala, prizma, disperzija, pracenje zraka
#pragma once
#include <vector>
#include "math2d.h"

struct Mirror { V2 a, b; };            // ogledalo je duz od a do b
struct Prism  { V2 v[3]; };            // trougao, temena u CCW redosledu

// laser je isti u svim nivoima
inline const V2 kEmitter = {-1.5f, -0.36f};
inline V2 laserDir() { return normalize({0.948f, 0.319f}); }

// spektar uzorkujemo u 8 talasnih duzina, ravnomerno od 400 do 700 nm
constexpr int kNumWavelengths = 8;
inline float sampleNm(int i) { return 400.0f + 300.0f * i / (kNumWavelengths - 1); }

// indeks prelamanja stakla za talasnu duzinu (mikrometri), Cauchyjeva formula
float refractiveIndex(float lambdaUm);

// priblizna RGB boja za talasnu duzinu u nanometrima
Col wavelengthToRGB(float nm);

// prati jedan zrak jedne talasne duzine; vraca temena izlomljene linije
std::vector<V2> traceRay(V2 O, V2 d, float lambdaUm,
                         const std::vector<Mirror>& mir,
                         const Prism& pr, int maxSeg);

// da li je tacka unutar prizme
bool inTriangle(V2 p, const Prism& pr);
