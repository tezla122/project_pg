#version 410 core

in vec3 fNormal;
in vec4 fPosEye;
in vec3 fPosWorld;
in vec2 fTexCoords;
in vec4 fragPosLightSpace;

out vec4 fColor;

uniform mat4 view;

uniform vec3 lightDir;
uniform vec3 lightColor;

uniform vec3 pointLightPos;
uniform vec3 pointLightColor;
uniform float pointConstant;
uniform float pointLinear;
uniform float pointQuadratic;

uniform vec3 spotLightPos;
uniform vec3 spotLightDir;
uniform vec3 spotLightColor;
uniform float spotCutoff;
uniform float spotOuterCutoff;
uniform float spotConstant;
uniform float spotLinear;
uniform float spotQuadratic;

uniform sampler2D diffuseTexture;
uniform sampler2D specularTexture;
uniform sampler2D shadowMap;

uniform int flatShading;
uniform int fogEnabled;
uniform vec3 fogColor;
uniform float fogDensity;

float ambientStrength = 0.15f;
float specularStrength = 0.5f;
float shininess = 32.0f;

float computeShadow()
{
	vec3 normalizedCoords = fragPosLightSpace.xyz / fragPosLightSpace.w;
	if (normalizedCoords.z > 1.0f) {
		return 0.0f;
	}

	normalizedCoords = normalizedCoords * 0.5f + 0.5f;
	float closestDepth = texture(shadowMap, normalizedCoords.xy).r;
	float currentDepth = normalizedCoords.z;
	float bias = 0.005f;
	return currentDepth - bias > closestDepth ? 1.0f : 0.0f;
}

vec3 getNormalEye()
{

	if (flatShading == 1) {
		vec3 dx = dFdx(fPosEye.xyz);
		vec3 dy = dFdy(fPosEye.xyz);
		return normalize(cross(dx, dy));
	}
	return normalize(fNormal);
}

vec3 computeDirectionalLight(vec3 normalEye, vec3 viewDirN)
{
	vec3 lightDirN = normalize(lightDir);

	vec3 ambient = ambientStrength * lightColor;
	vec3 diffuse = max(dot(normalEye, lightDirN), 0.0f) * lightColor;

	vec3 reflection = reflect(-lightDirN, normalEye);
	float specCoeff = pow(max(dot(viewDirN, reflection), 0.0f), shininess);
	vec3 specular = specularStrength * specCoeff * lightColor;

	float shadow = computeShadow();
	return ambient + (1.0f - shadow) * (diffuse + specular);
}

vec3 computePointLight(vec3 normalEye, vec3 viewDirN)
{
	vec3 lightPosEye = vec3(view * vec4(pointLightPos, 1.0f));
	vec3 lightDirN = normalize(lightPosEye - fPosEye.xyz);
	float dist = length(lightPosEye - fPosEye.xyz);
	float attenuation = 1.0f / (pointConstant + pointLinear * dist + pointQuadratic * dist * dist);

	vec3 ambient = ambientStrength * pointLightColor;
	vec3 diffuse = max(dot(normalEye, lightDirN), 0.0f) * pointLightColor;

	vec3 reflection = reflect(-lightDirN, normalEye);
	float specCoeff = pow(max(dot(viewDirN, reflection), 0.0f), shininess);
	vec3 specular = specularStrength * specCoeff * pointLightColor;

	return (ambient + diffuse + specular) * attenuation;
}

vec3 computeSpotLight(vec3 normalEye, vec3 viewDirN)
{
	vec3 lightPosEye = vec3(view * vec4(spotLightPos, 1.0f));
	vec3 spotDirEye = normalize(mat3(view) * spotLightDir);

	vec3 lightDirN = normalize(lightPosEye - fPosEye.xyz);
	float dist = length(lightPosEye - fPosEye.xyz);
	float attenuation = 1.0f / (spotConstant + spotLinear * dist + spotQuadratic * dist * dist);

	float theta = dot(lightDirN, normalize(-spotDirEye));
	float epsilon = spotCutoff - spotOuterCutoff;
	float intensity = clamp((theta - spotOuterCutoff) / max(epsilon, 0.001f), 0.0f, 1.0f);

	vec3 ambient = ambientStrength * spotLightColor;
	vec3 diffuse = max(dot(normalEye, lightDirN), 0.0f) * spotLightColor;

	vec3 reflection = reflect(-lightDirN, normalEye);
	float specCoeff = pow(max(dot(viewDirN, reflection), 0.0f), shininess);
	vec3 specular = specularStrength * specCoeff * spotLightColor;

	return (ambient + diffuse + specular) * attenuation * intensity;
}

float computeFogFactor()
{
	float dist = length(fPosEye.xyz);
	return exp(-pow(dist * fogDensity, 2.0f));
}

void main()
{
	vec3 normalEye = getNormalEye();
	vec3 viewDirN = normalize(-fPosEye.xyz);

	vec3 lighting = computeDirectionalLight(normalEye, viewDirN);
	lighting += computePointLight(normalEye, viewDirN);
	lighting += computeSpotLight(normalEye, viewDirN);

	vec3 diffuseColor = texture(diffuseTexture, fTexCoords).rgb;
	vec3 specularColor = texture(specularTexture, fTexCoords).rgb;

	vec3 color = min(lighting * diffuseColor + lighting * 0.2f * specularColor, 1.0f);

	if (fogEnabled == 1) {
		float fogFactor = computeFogFactor();
		color = mix(fogColor, color, fogFactor);
	}

	fColor = vec4(color, 1.0f);
}
