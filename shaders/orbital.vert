#version 330 core
layout (location = 0) in vec3 position;
out vec2 Uv;
void main()
{
    gl_Position = vec4(position, 1.0);
    Uv = position.xy; // Coordinates from -1 to 1 for the whole screen
}
