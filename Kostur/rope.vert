#version 330 core

layout(location = 0) in vec2 inPos;
layout(location = 1) in vec4 inCol;
out vec4 chCol;

uniform float uX;
uniform float uY;
uniform float multiplication;

void main()
{
    if (multiplication == 1.5) {
        gl_Position = vec4(inPos.x + uX, inPos.y * multiplication + uY - 0.23, 0.0, 1.0);
    } else {
        gl_Position = vec4(inPos.x + uX, inPos.y * multiplication + uY, 0.0, 1.0);
    }
    
    chCol = inCol;
}