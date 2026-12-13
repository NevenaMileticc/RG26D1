#version 330 core
in vec3  vColor;
in float vAngle;
out vec4 FragColor;

void main() {
    vec2 c = gl_PointCoord - 0.5;
    float s = sin(vAngle), co = cos(vAngle);
    vec2 r = vec2(c.x * co - c.y * s, c.x * s + c.y * co);   // rotacija koordinata

    // papirić koji se prevrce: sirina zavisi od cos(ugla)
    float w = 0.5 * abs(cos(vAngle * 1.7)) + 0.08;
    if (abs(r.x) > 0.3 || abs(r.y) > w * 0.5) discard;

    float shade = 0.75 + 0.25 * cos(vAngle * 3.0);            // svetlija i tamnija strana
    FragColor = vec4(vColor * shade, 1.0);
}
