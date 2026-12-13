// main.cpp - prozor, igracka petlja, unos i povezivanje svih modula
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <string>
#include <vector>
#include <cmath>
#include <ctime>

#include "math2d.h"     // V2, Col, osnovna geometrija
#include "optics.h"     // ogledala, prizma, pracenje zraka
#include "levels.h"     // nivoi i mete
#include "generator.h"  // proceduralno generisanje nivoa posle nivoa 4
#include "text.h"       // tekst od duzi
#include "confetti.h"   // sistem cestica
#include "gl_utils.h"   // ucitavanje sejdera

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
    const V2 emitter = kEmitter;
    const V2 dir = laserDir();

    // talasne duzine (8 uzoraka spektra) i njihove boje
    const int NW = kNumWavelengths, MAXSEG = 8;
    float lam[NW];
    Col wcol[NW];
    {
        Col sum = {0, 0, 0};
        for (int i = 0; i < NW; i++) {
            float nm = sampleNm(i);
            lam[i] = nm / 1000.0f;
            wcol[i] = wavelengthToRGB(nm);
            sum.r += wcol[i].r; sum.g += wcol[i].g; sum.b += wcol[i].b;
        }
        for (int i = 0; i < NW; i++) {
            wcol[i].r *= 1.5f / sum.r; wcol[i].g *= 1.5f / sum.g; wcol[i].b *= 1.5f / sum.b;
        }
    }

    // ---- stanje igre ----
    std::vector<Level> levels = makeLevels();             // 4 rucno napravljena nivoa
    const unsigned sessionSeed = (unsigned)std::time(nullptr);   // svako pokretanje igre daje drugacije nivoe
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
        // posle nivoa 4 igra sama generise nove (jednom po nivou, pa R vraca isti nivo)
        while ((int)levels.size() <= idx)
            levels.push_back(generateLevel(sessionSeed + 7919u * (unsigned)levels.size(), (int)levels.size() - 3));
        const Level& lv = levels[idx];
        mirrors = lv.mirrors; prism = lv.prism; targets = lv.targets;
        for (size_t i = 0; i < 4 * 3; i++) tgtCol[i] = 0.0f;
        for (size_t i = 0; i < targets.size(); i++) {
            Col c = wavelengthToRGB(0.5f * (targets[i].nmMin + targets[i].nmMax));
            tgtCol[i*3+0] = c.r; tgtCol[i*3+1] = c.g; tgtCol[i*3+2] = c.b;
        }
        sel = -1; solved = false; dimAmt = 0.0f; particles.clear();
        std::string t = "RG26D1 - Nivo " + std::to_string(idx + 1) + (idx >= 4 ? " (generisan)" : "");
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
                    levelIdx++;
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
                    if (targetHit(targets[t], nm, pts[i], pts[i+1]))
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
        updateConfetti(particles, dt, (float)now);
        std::vector<float> pbuf;
        fillConfettiBuffer(particles, pbuf);

        // ---- interfejs: naslov i tekst dugmeta ----
        std::vector<float> ui;
        int titleN = 0, btnN = 0;
        V2 titleBox_c = {0.0f, 0.35f}; float titleHW = 0.0f, titleHH = 0.0f;
        if (solved) {
            std::string title = "NIVO RESEN";
            std::string btn   = "NIVO " + std::to_string(levelIdx + 2);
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
