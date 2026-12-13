#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <fstream>
#include <sstream>
#include <iostream>
#include <string>
#include <cstdlib>
#include <vector>
#include <cmath>

// ======================= pomocne funkcije za OpenGL =======================
static std::string readFile(const char* path) {
    std::ifstream f(path);
    if (!f) { std::cerr << "Ne mogu da otvorim " << path << "\n"; std::exit(1); }
    std::stringstream ss; ss << f.rdbuf();
    return ss.str();
}

static GLuint compile(GLenum type, const char* path) {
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

static GLuint makeProgram(const char* vs, const char* fs) {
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

// ============================ 2D matematika ===============================
struct V2 { float x, y; };
static V2    operator+(V2 a, V2 b) { return {a.x + b.x, a.y + b.y}; }
static V2    operator-(V2 a, V2 b) { return {a.x - b.x, a.y - b.y}; }
static V2    operator*(V2 a, float s) { return {a.x * s, a.y * s}; }
static float dot(V2 a, V2 b)   { return a.x * b.x + a.y * b.y; }
static float cross(V2 a, V2 b) { return a.x * b.y - a.y * b.x; }
static V2    normalize(V2 a)   { float l = std::sqrt(dot(a, a)); return {a.x / l, a.y / l}; }

struct Mirror { V2 a, b; };
struct Prism  { V2 v[3]; };            // temena u CCW redosledu
struct Col    { float r, g, b; };
struct Target { V2 pos; float r; float nmMin, nmMax; };

// Cauchyjeva formula: n(lambda) = A + B / lambda^2   (lambda u mikrometrima)
static float refractiveIndex(float lambdaUm) {
    return 1.5f + 0.02f / (lambdaUm * lambdaUm);
}

// talasna duzina (nm) -> priblizna RGB boja
static Col wavelengthToRGB(float nm) {
    Col c = {0, 0, 0};
    if      (nm < 440) { c.r = -(nm - 440) / 60.0f; c.b = 1; }
    else if (nm < 490) { c.g = (nm - 440) / 50.0f;  c.b = 1; }
    else if (nm < 510) { c.g = 1; c.b = -(nm - 510) / 20.0f; }
    else if (nm < 580) { c.r = (nm - 510) / 70.0f;  c.g = 1; }
    else if (nm < 645) { c.r = 1; c.g = -(nm - 645) / 65.0f; }
    else               { c.r = 1; }
    return c;
}

// prati jedan zrak jedne talasne duzine; vraca temena izlomljene linije
static std::vector<V2> traceRay(V2 O, V2 d, float lambdaUm,
                                const std::vector<Mirror>& mir,
                                const Prism& pr, int maxSeg) {
    std::vector<V2> pts;
    pts.push_back(O);
    float n = refractiveIndex(lambdaUm);

    for (int k = 0; k < maxSeg; k++) {
        float bestT = 1e9f;
        int hitType = 0, hitI = -1;          // 0 nista, 1 ogledalo, 2 ivica prizme

        auto test = [&](V2 A, V2 B, int type, int i) {
            V2 e = B - A;
            float den = cross(d, e);
            if (std::fabs(den) < 1e-8f) return;
            V2 ao = A - O;
            float t = cross(ao, e) / den;
            float s = cross(ao, d) / den;
            if (t > 1e-4f && s >= 0.0f && s <= 1.0f && t < bestT) {
                bestT = t; hitType = type; hitI = i;
            }
        };
        for (int i = 0; i < (int)mir.size(); i++) test(mir[i].a, mir[i].b, 1, i);
        for (int j = 0; j < 3; j++)               test(pr.v[j], pr.v[(j + 1) % 3], 2, j);

        if (hitType == 0) { pts.push_back(O + d * 10.0f); break; }

        O = O + d * bestT;
        pts.push_back(O);

        if (hitType == 1) {                        // ogledalo: refleksija
            V2 e = mir[hitI].b - mir[hitI].a;
            V2 nn = normalize({-e.y, e.x});
            d = d - nn * (2.0f * dot(d, nn));
        } else {                                   // prizma: Snelov zakon
            V2 a = pr.v[hitI], b = pr.v[(hitI + 1) % 3];
            V2 e = b - a;
            V2 nOut = normalize({e.y, -e.x});      // spoljasnja normala (CCW)
            bool entering = dot(d, nOut) < 0.0f;
            V2 nrm = entering ? nOut : nOut * -1.0f;   // normala usmerena protiv zraka
            float eta  = entering ? 1.0f / n : n;      // n1 / n2
            float cosi = -dot(d, nrm);
            float kk   = 1.0f - eta * eta * (1.0f - cosi * cosi);
            if (kk < 0.0f)                         // totalna unutrasnja refleksija
                d = d + nrm * (2.0f * cosi);
            else
                d = d * eta + nrm * (eta * cosi - std::sqrt(kk));
            d = normalize(d);
        }
    }
    return pts;
}

// rastojanje tacke od duzi
static float distPointSeg(V2 p, V2 a, V2 b) {
    V2 pa = p - a, ba = b - a;
    float h = dot(pa, ba) / dot(ba, ba);
    h = h < 0.0f ? 0.0f : (h > 1.0f ? 1.0f : h);
    V2 q = pa - ba * h;
    return std::sqrt(dot(q, q));
}

// da li je tacka unutar prizme (sve tri strane sa leve strane, CCW)
static bool inTriangle(V2 p, const Prism& pr) {
    for (int j = 0; j < 3; j++) {
        V2 a = pr.v[j], b = pr.v[(j + 1) % 3];
        if (cross(b - a, p - a) < 0.0f) return false;
    }
    return true;
}

// rotacija tacke p oko centra c za ugao ang
static V2 rotateAround(V2 p, V2 c, float ang) {
    float s = std::sin(ang), co = std::cos(ang);
    V2 d = p - c;
    return { c.x + d.x * co - d.y * s, c.y + d.x * s + d.y * co };
}

// ================== tekst: mali "vektorski" font od duzi ==================
// svaki znak je skup duzi u jedinicnom kvadratu, a shader ih crta kao linije
static void addGlyph(std::vector<float>& o, char ch, V2 org, float w, float h) {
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

static float textWidth(const std::string& s, float h) {
    return 0.85f * h * (float)s.size() - 0.30f * h;
}

static void addText(std::vector<float>& o, const std::string& s, V2 center, float h) {
    float w = 0.55f * h, adv = 0.85f * h;
    float x = center.x - textWidth(s, h) * 0.5f;
    float y = center.y - h * 0.5f;
    for (char c : s) { addGlyph(o, c, {x, y}, w, h); x += adv; }
}

// ============================== konfete ===================================
struct Particle { V2 pos, vel; float angle, spin, size, phase; Col col; };

static float rnd(float a, float b) { return a + (b - a) * (std::rand() / (float)RAND_MAX); }

static void spawnConfetti(std::vector<Particle>& ps, int n, float aspect) {
    static const Col pal[6] = { {1.0f,0.25f,0.30f}, {1.0f,0.80f,0.20f}, {0.30f,0.90f,0.40f},
                                {0.30f,0.60f,1.0f}, {0.80f,0.40f,1.0f}, {1.0f,0.50f,0.80f} };
    for (int i = 0; i < n; i++) {
        Particle p;
        p.pos   = { rnd(-aspect, aspect), rnd(1.05f, 1.7f) };
        p.vel   = { rnd(-0.15f, 0.15f), rnd(-0.9f, -0.4f) };
        p.angle = rnd(0.0f, 6.28f);
        p.spin  = rnd(-6.0f, 6.0f);
        p.size  = rnd(12.0f, 22.0f);
        p.phase = rnd(0.0f, 6.28f);
        p.col   = pal[std::rand() % 6];
        ps.push_back(p);
    }
}

// ================================ nivoi ===================================
struct Level {
    std::vector<Mirror> mirrors;     // pocetne pozicije
    Prism prism;                     // pocetna pozicija
    std::vector<Target> targets;
};

static std::vector<Level> makeLevels() {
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

int main() {
    if (!glfwInit()) return 1;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

    GLFWwindow* win = glfwCreateWindow(1280, 720, "RG26D1", nullptr, nullptr);
    if (!win) { glfwTerminate(); return 1; }
    glfwMakeContextCurrent(win);
    glfwSwapInterval(1);
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) return 1;

    GLuint prog  = makeProgram("shaders/basic.vert",    "shaders/basic.frag");
    GLuint cprog = makeProgram("shaders/confetti.vert", "shaders/confetti.frag");

    // kvad preko celog ekrana (dva trougla)
    float quad[] = { -1,-1,  1,-1,  1,1,   -1,-1,  1,1,  -1,1 };
    GLuint vao, vbo;
    glGenVertexArrays(1, &vao); glGenBuffers(1, &vbo);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(quad), quad, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    // konfete: tacke sa atributima (pozicija2, ugao1, velicina1, boja3)
    GLuint cvao, cvbo;
    glGenVertexArrays(1, &cvao); glGenBuffers(1, &cvbo);
    glBindVertexArray(cvao);
    glBindBuffer(GL_ARRAY_BUFFER, cvbo);
    const GLsizei stride = 7 * sizeof(float);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, stride, (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 1, GL_FLOAT, GL_FALSE, stride, (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 1, GL_FLOAT, GL_FALSE, stride, (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, stride, (void*)(4 * sizeof(float)));
    glEnableVertexAttribArray(3);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_PROGRAM_POINT_SIZE);

    GLint locAsp    = glGetUniformLocation(prog, "uAspect");
    GLint locSegN   = glGetUniformLocation(prog, "uSegCount");
    GLint locSeg    = glGetUniformLocation(prog, "uSeg");
    GLint locCol    = glGetUniformLocation(prog, "uCol");
    GLint locMirN   = glGetUniformLocation(prog, "uMirrorCount");
    GLint locMir    = glGetUniformLocation(prog, "uMirror");
    GLint locPrism  = glGetUniformLocation(prog, "uPrism");
    GLint locSel    = glGetUniformLocation(prog, "uSel");
    GLint locTgtN   = glGetUniformLocation(prog, "uTargetCount");
    GLint locTgt    = glGetUniformLocation(prog, "uTarget");
    GLint locTgtCol = glGetUniformLocation(prog, "uTargetCol");
    GLint locDim    = glGetUniformLocation(prog, "uDim");
    GLint locTitleN = glGetUniformLocation(prog, "uTitleN");
    GLint locBtnN   = glGetUniformLocation(prog, "uBtnN");
    GLint locUi     = glGetUniformLocation(prog, "uUi");
    GLint locTitleB = glGetUniformLocation(prog, "uTitleBox");
    GLint locBtnB   = glGetUniformLocation(prog, "uBtnBox");
    GLint locHover  = glGetUniformLocation(prog, "uBtnHover");
    GLint locWinT   = glGetUniformLocation(prog, "uWinT");
    GLint locCAsp   = glGetUniformLocation(cprog, "uAspect");
    GLint locCScale = glGetUniformLocation(cprog, "uScale");

    // laser je isti u svim nivoima
    const V2 emitter = {-1.5f, -0.36f};
    const V2 dir = normalize({0.948f, 0.319f});

    // talasne duzine (8 uzoraka spektra) i njihove boje
    const int NW = 8, MAXSEG = 8;
    float lam[NW];
    Col wcol[NW];
    {
        Col sum = {0, 0, 0};
        for (int i = 0; i < NW; i++) {
            float nm = 400.0f + 300.0f * i / (NW - 1);
            lam[i] = nm / 1000.0f;
            wcol[i] = wavelengthToRGB(nm);
            sum.r += wcol[i].r; sum.g += wcol[i].g; sum.b += wcol[i].b;
        }
        for (int i = 0; i < NW; i++) {
            wcol[i].r *= 1.5f / sum.r; wcol[i].g *= 1.5f / sum.g; wcol[i].b *= 1.5f / sum.b;
        }
    }

    // ---- stanje igre ----
    std::vector<Level> levels = makeLevels();
    int levelIdx = 0;
    std::vector<Mirror> mirrors;
    Prism prism;
    std::vector<Target> targets;
    float tgtCol[4 * 3] = {0};
    int  sel = -1;                  // -1 nista, -2 prizma, >=0 indeks ogledala
    bool solved = false;
    double solvedAt = 0.0;
    float dimAmt = 0.0f, spawnAcc = 0.0f;
    std::vector<Particle> particles;

    auto loadLevel = [&](int idx) {
        const Level& lv = levels[idx];
        mirrors = lv.mirrors; prism = lv.prism; targets = lv.targets;
        for (size_t i = 0; i < 4 * 3; i++) tgtCol[i] = 0.0f;
        for (size_t i = 0; i < targets.size(); i++) {
            Col c = wavelengthToRGB(0.5f * (targets[i].nmMin + targets[i].nmMax));
            tgtCol[i*3+0] = c.r; tgtCol[i*3+1] = c.g; tgtCol[i*3+2] = c.b;
        }
        sel = -1; solved = false; dimAmt = 0.0f; particles.clear();
        std::string t = "RG26D1 - Nivo " + std::to_string(idx + 1);
        glfwSetWindowTitle(win, t.c_str());
    };
    loadLevel(levelIdx);

    bool prevDown = false, prevR = false;
    V2   lastMouse = {0, 0};
    double lastT = glfwGetTime();

    while (!glfwWindowShouldClose(win)) {
        glfwPollEvents();
        if (glfwGetKey(win, GLFW_KEY_ESCAPE) == GLFW_PRESS)
            glfwSetWindowShouldClose(win, GLFW_TRUE);

        int fw, fh; glfwGetFramebufferSize(win, &fw, &fh);
        int ww, wh; glfwGetWindowSize(win, &ww, &wh);
        glViewport(0, 0, fw, fh);
        float aspect = wh > 0 ? (float)ww / wh : 1.0f;

        double now = glfwGetTime();
        float dt = (float)(now - lastT);
        lastT = now;
        if (dt > 0.1f) dt = 0.1f;

        // ---- unos ----
        double mx, my; glfwGetCursorPos(win, &mx, &my);
        V2 m = { ((float)(mx / ww) * 2.0f - 1.0f) * aspect,
                 1.0f - (float)(my / wh) * 2.0f };
        bool down = glfwGetMouseButton(win, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;

        // polozaj dugmeta (potreban i za klik i za crtanje)
        const V2 btnC = {0.0f, -0.15f};
        const float btnHW = 0.45f, btnHH = 0.11f;
        bool overBtn = solved && std::fabs(m.x - btnC.x) < btnHW && std::fabs(m.y - btnC.y) < btnHH;

        bool curR = glfwGetKey(win, GLFW_KEY_R) == GLFW_PRESS;
        if (curR && !prevR) loadLevel(levelIdx);        // R: restart nivoa
        prevR = curR;

        if (down && !prevDown) {
            if (solved) {
                if (overBtn) {                           // dugme: sledeci nivo
                    levelIdx = (levelIdx + 1) % (int)levels.size();
                    loadLevel(levelIdx);
                }
            } else {                                     // klik: izaberi najblizi objekat
                float best = 0.08f; sel = -1;
                for (int i = 0; i < (int)mirrors.size(); i++) {
                    float d = distPointSeg(m, mirrors[i].a, mirrors[i].b);
                    if (d < best) { best = d; sel = i; }
                }
                float dPr = inTriangle(m, prism) ? 0.0f : 1e9f;
                for (int j = 0; j < 3; j++)
                    dPr = std::fmin(dPr, distPointSeg(m, prism.v[j], prism.v[(j + 1) % 3]));
                if (dPr < best) { best = dPr; sel = -2; }
            }
        }
        if (down && !solved && sel != -1) {              // prevlacenje
            V2 delta = m - lastMouse;
            if (sel >= 0) { mirrors[sel].a = mirrors[sel].a + delta; mirrors[sel].b = mirrors[sel].b + delta; }
            else for (int j = 0; j < 3; j++) prism.v[j] = prism.v[j] + delta;
        }
        float rot = 0.0f;                                // rotacija tasterima Q / E
        if (glfwGetKey(win, GLFW_KEY_Q) == GLFW_PRESS) rot += 1.5f * dt;
        if (glfwGetKey(win, GLFW_KEY_E) == GLFW_PRESS) rot -= 1.5f * dt;
        if (rot != 0.0f && sel != -1 && !solved) {
            if (sel >= 0) {
                V2 c = (mirrors[sel].a + mirrors[sel].b) * 0.5f;
                mirrors[sel].a = rotateAround(mirrors[sel].a, c, rot);
                mirrors[sel].b = rotateAround(mirrors[sel].b, c, rot);
            } else {
                V2 c = (prism.v[0] + prism.v[1] + prism.v[2]) * (1.0f / 3.0f);
                for (int j = 0; j < 3; j++) prism.v[j] = rotateAround(prism.v[j], c, rot);
            }
        }
        prevDown = down;
        lastMouse = m;

        // ---- simulacija: prati sve talasne duzine ----
        float segs[NW * MAXSEG * 4];
        float cols[NW * MAXSEG * 3];
        int segN = 0;
        bool hit[4] = {false, false, false, false};
        for (int w = 0; w < NW; w++) {
            std::vector<V2> pts = traceRay(emitter, dir, lam[w], mirrors, prism, MAXSEG);
            float nm = lam[w] * 1000.0f;
            for (size_t i = 0; i + 1 < pts.size(); i++, segN++) {
                segs[segN*4+0] = pts[i].x;   segs[segN*4+1] = pts[i].y;
                segs[segN*4+2] = pts[i+1].x; segs[segN*4+3] = pts[i+1].y;
                float fade = std::pow(0.9f, (float)i);
                cols[segN*3+0] = wcol[w].r * fade;
                cols[segN*3+1] = wcol[w].g * fade;
                cols[segN*3+2] = wcol[w].b * fade;
                for (size_t t = 0; t < targets.size(); t++)
                    if (nm >= targets[t].nmMin && nm <= targets[t].nmMax &&
                        distPointSeg(targets[t].pos, pts[i], pts[i+1]) < targets[t].r)
                        hit[t] = true;
            }
        }
        bool allHit = true;
        float tgt[4 * 4] = {0};
        for (size_t t = 0; t < targets.size(); t++) {
            tgt[t*4+0] = targets[t].pos.x; tgt[t*4+1] = targets[t].pos.y;
            tgt[t*4+2] = targets[t].r;     tgt[t*4+3] = hit[t] ? 1.0f : 0.0f;
            if (!hit[t]) allHit = false;
        }
        if (allHit && !solved) {                         // nivo upravo resen
            solved = true; solvedAt = now; sel = -1;
            spawnConfetti(particles, 220, aspect);
            spawnAcc = 0.0f;
            std::string t = "RG26D1 - Nivo " + std::to_string(levelIdx + 1) + " resen!";
            glfwSetWindowTitle(win, t.c_str());
        }

        // ---- konfete: fizika ----
        if (solved && now - solvedAt < 2.5) {            // jos nekoliko sekundi dosipaj nove
            spawnAcc += 100.0f * dt;
            int n = (int)spawnAcc;
            if (n > 0) { spawnConfetti(particles, n, aspect); spawnAcc -= n; }
        }
        for (size_t i = 0; i < particles.size();) {
            Particle& p = particles[i];
            p.pos.x += (p.vel.x + 0.25f * std::sin((float)now * 3.0f + p.phase)) * dt;
            p.pos.y += p.vel.y * dt;
            p.angle += p.spin * dt;
            if (p.pos.y < -1.1f) { particles[i] = particles.back(); particles.pop_back(); }
            else i++;
        }
        std::vector<float> pbuf;
        pbuf.reserve(particles.size() * 7);
        for (const Particle& p : particles) {
            pbuf.push_back(p.pos.x); pbuf.push_back(p.pos.y);
            pbuf.push_back(p.angle); pbuf.push_back(p.size);
            pbuf.push_back(p.col.r); pbuf.push_back(p.col.g); pbuf.push_back(p.col.b);
        }

        // ---- interfejs: naslov i tekst dugmeta ----
        std::vector<float> ui;
        int titleN = 0, btnN = 0;
        V2 titleBox_c = {0.0f, 0.35f}; float titleHW = 0.0f, titleHH = 0.0f;
        if (solved) {
            bool last = (levelIdx == (int)levels.size() - 1);
            std::string title = last ? "BRAVO" : "NIVO RESEN";
            std::string btn   = "NIVO " + std::to_string(last ? 1 : levelIdx + 2);
            const float th = 0.22f;
            addText(ui, title, titleBox_c, th);
            titleN = (int)ui.size() / 4;
            addText(ui, btn, btnC, 0.12f);
            btnN = (int)ui.size() / 4 - titleN;
            titleHW = textWidth(title, th) * 0.5f + 0.08f;
            titleHH = th * 0.5f + 0.08f;
            if (titleN + btnN > 64) { titleN = btnN = 0; }
        }
        ui.resize(64 * 4, 0.0f);
        dimAmt = solved ? std::fmin(0.55f, dimAmt + dt * 1.2f) : 0.0f;

        // ---- crtanje ----
        float mir[8 * 4]; int mirN = 0;
        for (size_t i = 0; i < mirrors.size() && mirN < 8; i++, mirN++) {
            mir[mirN*4+0] = mirrors[i].a.x; mir[mirN*4+1] = mirrors[i].a.y;
            mir[mirN*4+2] = mirrors[i].b.x; mir[mirN*4+3] = mirrors[i].b.y;
        }
        float prismArr[6];
        for (int i = 0; i < 3; i++) { prismArr[i*2] = prism.v[i].x; prismArr[i*2+1] = prism.v[i].y; }

        glClearColor(0.02f, 0.02f, 0.05f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        glUseProgram(prog);
        glUniform1f(locAsp, aspect);
        glUniform1i(locSegN, segN);
        glUniform4fv(locSeg, segN, segs);
        glUniform3fv(locCol, segN, cols);
        glUniform1i(locMirN, mirN);
        glUniform4fv(locMir, mirN, mir);
        glUniform2fv(locPrism, 3, prismArr);
        glUniform1i(locSel, sel);
        glUniform1i(locTgtN, (int)targets.size());
        glUniform4fv(locTgt, (int)targets.size(), tgt);
        glUniform3fv(locTgtCol, (int)targets.size(), tgtCol);
        glUniform1f(locDim, dimAmt);
        glUniform1i(locTitleN, titleN);
        glUniform1i(locBtnN, btnN);
        glUniform4fv(locUi, 64, ui.data());
        glUniform4f(locTitleB, titleBox_c.x, titleBox_c.y, titleHW, titleHH);
        glUniform4f(locBtnB, btnC.x, btnC.y, btnHW, btnHH);
        glUniform1f(locHover, overBtn ? 1.0f : 0.0f);
        glUniform1f(locWinT, solved ? (float)(now - solvedAt) : -1.0f);
        glBindVertexArray(vao);
        glDrawArrays(GL_TRIANGLES, 0, 6);

        if (!particles.empty()) {                        // konfete iznad svega
            glUseProgram(cprog);
            glUniform1f(locCAsp, aspect);
            glUniform1f(locCScale, fh / 720.0f);
            glBindVertexArray(cvao);
            glBindBuffer(GL_ARRAY_BUFFER, cvbo);
            glBufferData(GL_ARRAY_BUFFER, pbuf.size() * sizeof(float), pbuf.data(), GL_STREAM_DRAW);
            glDrawArrays(GL_POINTS, 0, (GLsizei)particles.size());
        }

        glfwSwapBuffers(win);
    }
    glfwTerminate();
    return 0;
}