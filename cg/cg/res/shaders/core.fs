#version 330 core
out vec4 FragColor;
in vec4 ourColor;
void main()
{
vec2 coord = gl_PointCoord - vec2(0.5);
float dist = length(coord);
if(dist > 0.5) discard;
float alpha = 1.0 - (dist * 2.0);
alpha = pow(alpha, 2.0);
FragColor = vec4(ourColor.rgb, ourColor.a * alpha);
}