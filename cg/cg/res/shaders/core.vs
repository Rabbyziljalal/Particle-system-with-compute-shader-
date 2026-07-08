#version 330 core
layout(location=0) in vec4 position;
layout(location=1) in vec4 color;
out vec4 ourColor;
uniform mat4 transform;
uniform mat4 projection;
uniform mat4 view;
void main()
{
gl_Position = projection * view * transform * position;
gl_PointSize = 3.5;
ourColor = color;
}