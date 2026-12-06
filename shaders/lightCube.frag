#version 410 core

out vec4 fColor;

uniform vec3 markerColor;

void main()
{
	fColor = vec4(markerColor, 1.0f);
}
