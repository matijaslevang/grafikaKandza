#version 330 core
layout(location = 0) in vec2 aPos;
layout(location = 1) in vec4 aColor;

out vec4 vColor;

uniform float uX;
uniform float uY;
uniform float uAngle;

void main() {
    gl_Position = vec4(aPos.x + uX, aPos.y + uY, 0.0, 1.0);
    vColor = aColor;
}