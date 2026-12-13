// text.h - tekst nacrtan od duzi (mali vektorski font)
#pragma once
#include <string>
#include <vector>
#include "math2d.h"

// dodaje duzi jednog znaka u vektor out (po 4 float: x0, y0, x1, y1)
void addGlyph(std::vector<float>& out, char ch, V2 org, float w, float h);

// ukupna sirina teksta visine h
float textWidth(const std::string& s, float h);

// dodaje duzi celog teksta, centriranog oko tacke center
void addText(std::vector<float>& out, const std::string& s, V2 center, float h);
