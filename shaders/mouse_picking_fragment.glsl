#version 330

uniform uint entity;
layout (location = 0) out uint FragColor;

void main()
{
   FragColor = entity;
}
