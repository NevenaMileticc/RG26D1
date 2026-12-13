#version 330 core
in vec2 uv;
out vec4 FragColor;

uniform float uAspect;
uniform int   uSegCount;
uniform vec4  uSeg[64];      // (x0,y0,x1,y1) segmenti svih zraka
uniform vec3  uCol[64];      // boja svakog segmenta
uniform int   uMirrorCount;
uniform vec4  uMirror[8];
uniform vec2  uPrism[3];     // temena prizme, CCW
uniform int   uSel;          // izabran objekat: indeks ogledala, -2 prizma, -1 nista
uniform int   uTargetCount;
uniform vec4  uTarget[4];    // (x, y, poluprecnik, pogodjena 0/1)
uniform vec3  uTargetCol[4];

// korisnicki interfejs (tekst crtan duzima)
uniform float uDim;          // zatamnjenje scene kad je nivo resen
uniform int   uTitleN;       // broj duzi naslova
uniform int   uBtnN;         // broj duzi teksta na dugmetu
uniform vec4  uUi[64];       // prvo naslov, pa tekst dugmeta
uniform vec4  uTitleBox;     // (cx, cy, polusirina, polovisina)
uniform vec4  uBtnBox;
uniform float uBtnHover;
uniform float uWinT;         // sekunde od pobede, -1 dok nivo nije resen
uniform float uTime;         // vreme u sekundama (treperenje zvezda)

float hash(vec2 p) {          // pseudoslucajan broj iz koordinata (sum)
    return fract(sin(dot(p, vec2(12.9898, 78.233))) * 43758.5453);
}

float cross2(vec2 a, vec2 b) { return a.x * b.y - a.y * b.x; }

float distSeg(vec2 p, vec2 a, vec2 b) {
    vec2 pa = p - a, ba = b - a;
    float h = clamp(dot(pa, ba) / dot(ba, ba), 0.0, 1.0);
    return length(pa - ba * h);
}

void main() {
    vec2 p = vec2(uv.x * uAspect, uv.y);
    vec3 col = vec3(0.02, 0.02, 0.05);

    // zvezde u pozadini: svet je podeljen na celije, a svaka celija ima ili nema jednu zvezdu
    vec2 cell = floor(p * 40.0);                 // 40 celija po jedinici sveta
    vec2 f    = fract(p * 40.0);                 // polozaj piksela unutar celije [0,1]
    float h   = hash(cell);                      // pseudoslucajan broj za ovu celiju
    if (h > 0.93) {                              // oko 7% celija ima zvezdu
        vec2 starPos = vec2(hash(cell + 17.0), hash(cell + 43.0));        // gde je zvezda u celiji
        float shape  = 1.0 - smoothstep(0.0, 0.18, length(f - starPos));  // sitna tacka sa mekom ivicom
        float speed  = 0.6 + 1.6 * hash(cell + 5.0);                      // svaka zvezda trepti svojom brzinom
        float twinkle = 0.8 + 0.2 * sin(uTime * speed + 40.0 * h);        // blago treperenje (80% do 100%)
        float bright  = 0.15 + 0.35 * hash(cell + 71.0);                  // neke zvezde su svetlije
        col += vec3(0.8, 0.85, 1.0) * shape * bright * twinkle;
    }

    for (int i = 0; i < uSegCount; i++) {
        float d = distSeg(p, uSeg[i].xy, uSeg[i].zw);
        float glow = 0.00005 / (d*d + 0.00005)
                   + 0.0003  / (d*d + 0.002);
        col += uCol[i] * glow;
    }

    // prizma
    vec2 a = uPrism[0], b = uPrism[1], c = uPrism[2];
    if (cross2(b-a, p-a) >= 0.0 && cross2(c-b, p-b) >= 0.0 && cross2(a-c, p-c) >= 0.0)
        col += vec3(0.04, 0.07, 0.12);
    float dp = min(distSeg(p, a, b), min(distSeg(p, b, c), distSeg(p, c, a)));
    vec3 prismEdge = (uSel == -2) ? vec3(1.0, 0.85, 0.3) : vec3(0.6, 0.85, 1.0);
    col = mix(col, prismEdge, 1.0 - smoothstep(0.003, 0.007, dp));

    // ogledala (izabrano je zuto)
    for (int i = 0; i < uMirrorCount; i++) {
        float d = distSeg(p, uMirror[i].xy, uMirror[i].zw);
        vec3 mc = (i == uSel) ? vec3(1.0, 0.85, 0.3) : vec3(0.7, 0.8, 0.9);
        col = mix(col, mc, 1.0 - smoothstep(0.004, 0.008, d));
    }

    // mete: prsten, a kad su pogodjene i ispuna i oreol
    for (int i = 0; i < uTargetCount; i++) {
        vec2  tc  = uTarget[i].xy;
        float r   = uTarget[i].z;
        float hit = uTarget[i].w;
        float d   = length(p - tc);
        float ring = 1.0 - smoothstep(0.004, 0.009, abs(d - r));
        float fill = (1.0 - smoothstep(r - 0.005, r, d)) * hit;
        float aura = hit * 0.004 / (d*d + 0.004);
        col += uTargetCol[i] * (ring * 0.8 + fill * 1.2 + aura * 0.5);
    }

    col = 1.0 - exp(-col);        // tone mapping
    col *= 1.0 - uDim;            // zatamni scenu kad je nivo resen

    // efekat pobede: talasi koji se sire iz svake mete
    if (uWinT >= 0.0) {
        for (int i = 0; i < uTargetCount; i++) {
            float d    = length(p - uTarget[i].xy);                  // rastojanje od mete
            float R    = 1.4 * uWinT;                                // poluprecnik talasa raste sa vremenom
            float band = 1.0 - smoothstep(0.0, 0.12, abs(d - R));    // pojas oko ivice talasa
            float wave = 0.5 + 0.5 * sin(70.0 * (d - R));            // sinusni talasi
            float sparkle = 0.75 + 0.25 * hash(floor(p * 90.0 + floor(uWinT * 15.0)));  // sum
            float fade = exp(-1.1 * uWinT);                          // slabi tokom vremena
            col += uTargetCol[i] * band * wave * sparkle * fade * 1.3;
        }
    }

    // naslov
    if (uTitleN > 0) {
        vec2 q = abs(p - uTitleBox.xy);
        if (q.x < uTitleBox.z && q.y < uTitleBox.w) {
            float dm = 1e9;
            for (int i = 0; i < uTitleN; i++)
                dm = min(dm, distSeg(p, uUi[i].xy, uUi[i].zw));
            float stroke = 1.0 - smoothstep(0.007, 0.013, dm);
            float glow   = 0.0006 / (dm*dm + 0.0006);
            col = mix(col, vec3(1.0, 0.9, 0.4), clamp(stroke + 0.15 * glow, 0.0, 1.0));
        }
    }

    // dugme (zaobljen pravougaonik) i njegov tekst
    if (uBtnN > 0) {
        vec2 q = abs(p - uBtnBox.xy) - uBtnBox.zw + 0.04;
        float sdf  = length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - 0.04;
        float fill = 1.0 - smoothstep(0.0, 0.008, sdf);
        vec3 bc = mix(vec3(0.15, 0.65, 0.40), vec3(0.30, 0.90, 0.55), uBtnHover);
        col = mix(col, bc, fill);
        col = mix(col, vec3(1.0), (1.0 - smoothstep(0.0, 0.006, abs(sdf))) * 0.8);
        if (sdf < 0.0) {
            float dm = 1e9;
            for (int i = uTitleN; i < uTitleN + uBtnN; i++)
                dm = min(dm, distSeg(p, uUi[i].xy, uUi[i].zw));
            col = mix(col, vec3(0.03, 0.08, 0.10), 1.0 - smoothstep(0.006, 0.011, dm));
        }
    }

    FragColor = vec4(col, 1.0);
}
