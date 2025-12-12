#version 330 core

out vec4 outCol;

uniform float red;
uniform float green;
uniform float blue;


void main()
{
    outCol = vec4(red, green, blue, 1);
} 