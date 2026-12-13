#include "optics.h"

// n(lambda) = A + B / lambda^2   (B je namerno vece od realnog stakla da se efekat vidi)
float refractiveIndex(float lambdaUm) {
    return 1.5f + 0.02f / (lambdaUm * lambdaUm);
}

Col wavelengthToRGB(float nm) {
    Col c = {0, 0, 0};
    if      (nm < 440) { c.r = -(nm - 440) / 60.0f; c.b = 1; }
    else if (nm < 490) { c.g = (nm - 440) / 50.0f;  c.b = 1; }
    else if (nm < 510) { c.g = 1; c.b = -(nm - 510) / 20.0f; }
    else if (nm < 580) { c.r = (nm - 510) / 70.0f;  c.g = 1; }
    else if (nm < 645) { c.r = 1; c.g = -(nm - 645) / 65.0f; }
    else               { c.r = 1; }
    return c;
}

std::vector<V2> traceRay(V2 O, V2 d, float lambdaUm,
                         const std::vector<Mirror>& mir,
                         const Prism& pr, int maxSeg) {
    std::vector<V2> pts;
    pts.push_back(O);
    float n = refractiveIndex(lambdaUm);

    for (int k = 0; k < maxSeg; k++) {
        float bestT = 1e9f;
        int hitType = 0, hitI = -1;          // 0 nista, 1 ogledalo, 2 ivica prizme

        // presek zraka O + t*d sa duzi A + s*e
        auto test = [&](V2 A, V2 B, int type, int i) {
            V2 e = B - A;
            float den = cross(d, e);
            if (std::fabs(den) < 1e-8f) return;          // paralelno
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

        if (hitType == 1) {                              // ogledalo: refleksija
            V2 e = mir[hitI].b - mir[hitI].a;
            V2 nn = normalize({-e.y, e.x});
            d = d - nn * (2.0f * dot(d, nn));
        } else {                                         // prizma: Snelov zakon
            V2 a = pr.v[hitI], b = pr.v[(hitI + 1) % 3];
            V2 e = b - a;
            V2 nOut = normalize({e.y, -e.x});            // spoljasnja normala (CCW)
            bool entering = dot(d, nOut) < 0.0f;
            V2 nrm = entering ? nOut : nOut * -1.0f;     // normala usmerena protiv zraka
            float eta  = entering ? 1.0f / n : n;        // n1 / n2
            float cosi = -dot(d, nrm);
            float kk   = 1.0f - eta * eta * (1.0f - cosi * cosi);
            if (kk < 0.0f)                               // totalna unutrasnja refleksija
                d = d + nrm * (2.0f * cosi);
            else
                d = d * eta + nrm * (eta * cosi - std::sqrt(kk));
            d = normalize(d);
        }
    }
    return pts;
}

bool inTriangle(V2 p, const Prism& pr) {
    for (int j = 0; j < 3; j++) {
        V2 a = pr.v[j], b = pr.v[(j + 1) % 3];
        if (cross(b - a, p - a) < 0.0f) return false;
    }
    return true;
}
