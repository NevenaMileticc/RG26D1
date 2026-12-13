#include "levels.h"

std::vector<Level> makeLevels() {
    std::vector<Level> L;
    Prism start = {{ {-0.30f, -0.77f}, {0.30f, -0.77f}, {0.0f, -0.25f} }};  // prizma dole, van zraka

    // Nivo 1: samo prizma. Crvena i plava meta leze na prirodnom spektru.
    L.push_back({
        { {{0.7f,-0.95f},{1.0f,-0.75f}}, {{0.5f,0.8f},{0.9f,0.5f}}, {{-0.6f,0.6f},{-0.2f,0.8f}} },
        start,
        { {{1.5f,-0.48f}, 0.12f, 600, 700}, {{1.5f,-0.68f}, 0.12f, 400, 490} }
    });

    // Nivo 2: crvena meta je gore, pa crveni deo spektra mora da se skrene ogledalom.
    L.push_back({
        { {{-0.9f,0.4f},{-0.62f,0.5f}}, {{0.5f,0.8f},{0.9f,0.5f}} },
        start,
        { {{1.4f,0.85f}, 0.14f, 600, 700}, {{1.5f,-0.68f}, 0.12f, 400, 490} }
    });

    // Nivo 3: i crveni i plavi deo moraju da se skrenu, svaki svojim ogledalom.
    L.push_back({
        { {{-0.9f,0.4f},{-0.62f,0.5f}}, {{-1.2f,-0.8f},{-0.9f,-0.7f}} },
        start,
        { {{1.4f,0.85f}, 0.14f, 600, 700}, {{0.7f,-0.85f}, 0.14f, 400, 490} }
    });

    // Nivo 4: isto kao nivo 3, ali manje mete i jedno suvisno ogledalo.
    L.push_back({
        { {{-0.9f,0.4f},{-0.62f,0.5f}}, {{-1.2f,-0.8f},{-0.9f,-0.7f}}, {{-0.6f,0.6f},{-0.2f,0.8f}} },
        start,
        { {{1.4f,0.85f}, 0.11f, 600, 700}, {{0.7f,-0.85f}, 0.11f, 400, 490} }
    });
    return L;
}
