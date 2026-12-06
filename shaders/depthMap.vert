#version 410 core

// COURSE / LAB BOILERPLATE — depth pass for shadow mapping (Lab 9)

layout(location=0) in vec3 vPosition;

uniform mat4 lightSpaceTrMatrix;
uniform mat4 model;

void main()
{
	gl_Position = lightSpaceTrMatrix * model * vec4(vPosition, 1.0f);
}
