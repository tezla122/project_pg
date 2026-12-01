#version 410 core

// COURSE / LAB BOILERPLATE — solid color for the light marker cube

out vec4 fColor;

uniform vec3 markerColor;

void main()
{
	fColor = vec4(markerColor, 1.0f);
}
