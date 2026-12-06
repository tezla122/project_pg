#version 410 core // Require GLSL 4.10 and the OpenGL core profile

// =========================================================================
// COURSE / LAB BOILERPLATE — Phong terms + shadow map sample
// (Laboratory work: shading, texturing, shadow mapping)
// =========================================================================
// PROJECT CODE — point light, spot light, fog, flat/polygonal shading
// =========================================================================

in vec3 fNormal;              // Interpolated normal from the vertex shader (eye space)
in vec4 fPosEye;              // Fragment position in eye/camera space (w usually 1)
in vec3 fPosWorld;            // Fragment position in world space
in vec2 fTexCoords;           // Interpolated UV coordinates for texture sampling
in vec4 fragPosLightSpace;    // Fragment position in light clip space (for shadow map)

out vec4 fColor;              // Final RGBA color written to the framebuffer

uniform mat4 view;            // Camera view matrix (world → eye space)

// directional light (sun) — already transformed to eye space on the CPU
uniform vec3 lightDir;        // Direction toward the sun, in eye space
uniform vec3 lightColor;      // RGB color/intensity of the directional light

// PROJECT CODE — point light (local bulb)
uniform vec3 pointLightPos;   // Point light position in world space
uniform vec3 pointLightColor; // RGB color/intensity of the point light
uniform float pointConstant;  // Attenuation constant term Kc
uniform float pointLinear;    // Attenuation linear term Kl
uniform float pointQuadratic; // Attenuation quadratic term Kq

// PROJECT CODE — spot light (flashlight attached to camera)
uniform vec3 spotLightPos;    // Spotlight position in world space
uniform vec3 spotLightDir;    // Spotlight aim direction in world space
uniform vec3 spotLightColor;  // RGB color/intensity of the spotlight
uniform float spotCutoff;     // cos(inner cone angle) — full intensity inside
uniform float spotOuterCutoff;// cos(outer cone angle) — fade to zero outside
uniform float spotConstant;   // Spotlight attenuation constant term Kc
uniform float spotLinear;     // Spotlight attenuation linear term Kl
uniform float spotQuadratic;  // Spotlight attenuation quadratic term Kq

uniform sampler2D diffuseTexture;  // Albedo / base-color texture
uniform sampler2D specularTexture; // Specular-map texture (highlight strength)
uniform sampler2D shadowMap;       // Depth texture from the light's point of view

// PROJECT CODE — render / atmosphere toggles
uniform int flatShading;   // 1 = polygonal (per-face normal), 0 = smooth
uniform int fogEnabled;    // 1 = apply distance fog, 0 = no fog
uniform vec3 fogColor;     // RGB fog color blended with shaded result
uniform float fogDensity;  // Controls how quickly fog thickens with distance

float ambientStrength = 0.15f;  // Scale for the ambient Phong term
float specularStrength = 0.5f;  // Scale for the specular Phong term
float shininess = 32.0f;        // Phong exponent (higher = tighter highlight)

// COURSE — shadow map comparison (Lab 9 style)
float computeShadow() // Returns 1.0 if fragment is in shadow, else 0.0
{
	vec3 normalizedCoords = fragPosLightSpace.xyz / fragPosLightSpace.w; // Perspective-divide light-space position to NDC
	if (normalizedCoords.z > 1.0f) { // Beyond the light frustum far plane → treat as lit
		return 0.0f; // No shadow outside the far clip range
	}

	normalizedCoords = normalizedCoords * 0.5f + 0.5f; // Remap NDC [-1,1] to texture UV/depth [0,1]
	float closestDepth = texture(shadowMap, normalizedCoords.xy).r; // Depth stored in the shadow map at this XY
	float currentDepth = normalizedCoords.z; // Depth of this fragment from the light
	float bias = 0.005f; // Small offset to reduce shadow acne (self-shadowing)
	return currentDepth - bias > closestDepth ? 1.0f : 0.0f; // Shadowed if farther from light than stored depth
}

vec3 getNormalEye() // Choose smooth interpolated normal or flat face normal
{
	// PROJECT CODE — polygonal mode: rebuild face normal from screen-space
	// derivatives (flat shading). Smooth mode: interpolate vertex normals.
	if (flatShading == 1) { // Flat/polygonal shading requested
		vec3 dx = dFdx(fPosEye.xyz); // Screen-space X derivative of eye-space position
		vec3 dy = dFdy(fPosEye.xyz); // Screen-space Y derivative of eye-space position
		return normalize(cross(dx, dy)); // Face normal = normalize(dx × dy)
	}
	return normalize(fNormal); // Smooth shading: use interpolated vertex normal
}

// COURSE — directional Phong (ambient + diffuse + specular)
vec3 computeDirectionalLight(vec3 normalEye, vec3 viewDirN) // Phong lighting for the sun
{
	vec3 lightDirN = normalize(lightDir); // Unit vector toward the directional light

	vec3 ambient = ambientStrength * lightColor; // Constant ambient contribution
	vec3 diffuse = max(dot(normalEye, lightDirN), 0.0f) * lightColor; // Lambertian diffuse (clamped ≥ 0)

	vec3 reflection = reflect(-lightDirN, normalEye); // Perfect specular reflection of incoming light
	float specCoeff = pow(max(dot(viewDirN, reflection), 0.0f), shininess); // Phong specular coefficient
	vec3 specular = specularStrength * specCoeff * lightColor; // Scaled specular highlight color

	float shadow = computeShadow(); // 1 if in shadow, 0 if lit by the sun
	return ambient + (1.0f - shadow) * (diffuse + specular); // Ambient always; diffuse+specular only if lit
}

// PROJECT CODE — point light with quadratic attenuation
// att = 1 / (Kc + Kl*d + Kq*d^2)  (course lighting / real-time approx.)
vec3 computePointLight(vec3 normalEye, vec3 viewDirN) // Phong lighting for the local bulb
{
	vec3 lightPosEye = vec3(view * vec4(pointLightPos, 1.0f)); // Transform point light position to eye space
	vec3 lightDirN = normalize(lightPosEye - fPosEye.xyz); // Direction from fragment to point light
	float dist = length(lightPosEye - fPosEye.xyz); // Distance from fragment to point light
	float attenuation = 1.0f / (pointConstant + pointLinear * dist + pointQuadratic * dist * dist); // Inverse-square-style falloff

	vec3 ambient = ambientStrength * pointLightColor; // Ambient term from the point light
	vec3 diffuse = max(dot(normalEye, lightDirN), 0.0f) * pointLightColor; // Diffuse term from the point light

	vec3 reflection = reflect(-lightDirN, normalEye); // Specular reflection vector for the point light
	float specCoeff = pow(max(dot(viewDirN, reflection), 0.0f), shininess); // Phong specular coefficient
	vec3 specular = specularStrength * specCoeff * pointLightColor; // Specular highlight from the point light

	return (ambient + diffuse + specular) * attenuation; // Scale all terms by distance attenuation
}

// PROJECT CODE — spot light = attenuated point light limited by a cone
// intensity *= smoothstep(outer, inner, cosTheta)
vec3 computeSpotLight(vec3 normalEye, vec3 viewDirN) // Phong lighting for the camera flashlight
{
	vec3 lightPosEye = vec3(view * vec4(spotLightPos, 1.0f)); // Spotlight position in eye space
	vec3 spotDirEye = normalize(mat3(view) * spotLightDir); // Spotlight direction rotated into eye space (no translation)

	vec3 lightDirN = normalize(lightPosEye - fPosEye.xyz); // Direction from fragment toward the spotlight
	float dist = length(lightPosEye - fPosEye.xyz); // Distance to the spotlight
	float attenuation = 1.0f / (spotConstant + spotLinear * dist + spotQuadratic * dist * dist); // Distance attenuation

	float theta = dot(lightDirN, normalize(-spotDirEye)); // Cosine of angle between light→frag and spot aim
	float epsilon = spotCutoff - spotOuterCutoff; // Width of the soft cone edge (inner − outer cosines)
	float intensity = clamp((theta - spotOuterCutoff) / max(epsilon, 0.001f), 0.0f, 1.0f); // Soft cone falloff in [0,1]

	vec3 ambient = ambientStrength * spotLightColor; // Ambient term from the spotlight
	vec3 diffuse = max(dot(normalEye, lightDirN), 0.0f) * spotLightColor; // Diffuse term from the spotlight

	vec3 reflection = reflect(-lightDirN, normalEye); // Specular reflection vector for the spotlight
	float specCoeff = pow(max(dot(viewDirN, reflection), 0.0f), shininess); // Phong specular coefficient
	vec3 specular = specularStrength * specCoeff * spotLightColor; // Specular highlight from the spotlight

	return (ambient + diffuse + specular) * attenuation * intensity; // Attenuate and mask by cone intensity
}

// PROJECT CODE — exponential fog: f = e^(-density * dist)
float computeFogFactor() // Returns blend weight: 1 = fully clear, 0 = fully fogged
{
	float dist = length(fPosEye.xyz); // Distance from camera to this fragment
	return exp(-pow(dist * fogDensity, 2.0f)); // Squared exponential fog factor
}

void main() // Entry point: shade one fragment and write fColor
{
	vec3 normalEye = getNormalEye(); // Per-fragment surface normal in eye space
	vec3 viewDirN = normalize(-fPosEye.xyz); // View direction: from fragment toward the camera

	vec3 lighting = computeDirectionalLight(normalEye, viewDirN); // Start with sun lighting (includes shadows)
	lighting += computePointLight(normalEye, viewDirN); // Add point-light contribution
	lighting += computeSpotLight(normalEye, viewDirN); // Add spotlight contribution

	vec3 diffuseColor = texture(diffuseTexture, fTexCoords).rgb; // Sample albedo color at UV
	vec3 specularColor = texture(specularTexture, fTexCoords).rgb; // Sample specular map at UV

	vec3 color = min(lighting * diffuseColor + lighting * 0.2f * specularColor, 1.0f); // Combine lighting with textures, clamp to 1

	if (fogEnabled == 1) { // Apply atmospheric fog when enabled
		float fogFactor = computeFogFactor(); // How much original color remains (vs fog)
		color = mix(fogColor, color, fogFactor); // Lerp fog color → shaded color by fogFactor
	}

	fColor = vec4(color, 1.0f); // Output final opaque RGB color
}
