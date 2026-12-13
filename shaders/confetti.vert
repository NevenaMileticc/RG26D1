#version 330 core
layout(location = 0) in vec2  aPos;     // pozicija u svetu (x u [-aspect,aspect], y u [-1,1])
layout(location = 1) in float aAngle;   // trenutni ugao rotacije papirica
layout(location = 2) in float aSize;    // velicina u pikselima (pri visini prozora 720)
layout(location = 3) in vec3  aColor;

uniform float uAspect;
uniform float uScale;                   // visina prozora / 720

out vec3  vColor;
out float vAngle;

void main() {
    gl_Position  = vec4(aPos.x / uAspect, aPos.y, 0.0, 1.0);
    gl_PointSize = aSize * uScale;
    vColor = aColor;
    vAngle = aAngle;
}
