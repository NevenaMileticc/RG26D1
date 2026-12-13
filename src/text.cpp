#include "text.h"

// svaki znak je skup duzi u jedinicnom kvadratu, a sejder ih crta kao linije
void addGlyph(std::vector<float>& o, char ch, V2 org, float w, float h) {
    auto S = [&](float x0, float y0, float x1, float y1) {
        o.push_back(org.x + x0 * w); o.push_back(org.y + y0 * h);
        o.push_back(org.x + x1 * w); o.push_back(org.y + y1 * h);
    };
    if (ch >= '0' && ch <= '9') {               // cifre: sedam segmenata A-G
        static const char* masks[10] = { "ABCDEF", "BC", "ABGED", "ABGCD", "FGBC",
                                         "AFGCD", "AFGEDC", "ABC", "ABCDEFG", "ABCDFG" };
        for (const char* m = masks[ch - '0']; *m; m++) {
            switch (*m) {
                case 'A': S(0, 1, 1, 1);   break;
                case 'B': S(1, 1, 1, .5f); break;
                case 'C': S(1, .5f, 1, 0); break;
                case 'D': S(0, 0, 1, 0);   break;
                case 'E': S(0, .5f, 0, 0); break;
                case 'F': S(0, 1, 0, .5f); break;
                case 'G': S(0, .5f, 1, .5f); break;
            }
        }
        return;
    }
    switch (ch) {
        case 'N': S(0,0,0,1); S(0,1,1,0); S(1,0,1,1); break;
        case 'I': S(.5f,0,.5f,1); S(.15f,1,.85f,1); S(.15f,0,.85f,0); break;
        case 'V': S(0,1,.5f,0); S(.5f,0,1,1); break;
        case 'O': S(0,0,1,0); S(1,0,1,1); S(1,1,0,1); S(0,1,0,0); break;
        case 'R': S(0,0,0,1); S(0,1,1,1); S(1,1,1,.5f); S(1,.5f,0,.5f); S(.35f,.5f,1,0); break;
        case 'E': S(0,0,0,1); S(0,1,1,1); S(0,.5f,.8f,.5f); S(0,0,1,0); break;
        case 'S': S(1,1,0,1); S(0,1,0,.5f); S(0,.5f,1,.5f); S(1,.5f,1,0); S(1,0,0,0); break;
        case 'B': S(0,0,0,1); S(0,1,1,1); S(1,1,1,.5f); S(1,.5f,0,.5f); S(1,.5f,1,0); S(1,0,0,0); break;
        case 'A': S(0,0,.5f,1); S(.5f,1,1,0); S(.2f,.4f,.8f,.4f); break;
        default: break;                           // razmak i nepoznati znaci
    }
}

float textWidth(const std::string& s, float h) {
    return 0.85f * h * (float)s.size() - 0.30f * h;
}

void addText(std::vector<float>& o, const std::string& s, V2 center, float h) {
    float w = 0.55f * h, adv = 0.85f * h;
    float x = center.x - textWidth(s, h) * 0.5f;
    float y = center.y - h * 0.5f;
    for (char c : s) { addGlyph(o, c, {x, y}, w, h); x += adv; }
}
