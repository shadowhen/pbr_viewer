#version 450 core

out vec4 FragColor;

in VS_OUT {
	vec3 FragPos;
	vec3 Normal;
	vec2 TexCoords;
	mat3 TBN;
} fs_in;

uniform struct Material {
	vec3 baseColorFactor;
	float metallicFactor;
	float roughnessFactor;

	bool useNormalTexture;

	sampler2D baseColorTexture;
	sampler2D metallicRoughnessTexture;
	sampler2D normalTexture;
} material;

#define NUM_LIGHTS 4
uniform struct Light {
	vec4 position;
	vec3 color;
	bool enabled;
} lights[NUM_LIGHTS];

uniform vec3 ambientColor;
uniform vec3 viewPos;

const float PI = 3.14159265359;

float DistributionGGX(vec3 N, vec3 H, float roughness) {
	float a = roughness * roughness;
	float a2 = a * a;
	float NdotH = max(dot(N, H), 0.0);
	float NdotH2 = NdotH * NdotH;

	float nom = a2;
	float denom = (NdotH2 * (a2 - 1.0) + 1.0);
	denom = PI * denom * denom;

	return nom / denom;
}

float GeometrySchlickGGX(float NdotV, float roughness) {
	float r = roughness + 1.0;
	float k = (r * r) / 8.0;

	float nom = NdotV;
	float denom = NdotV * (1.0 - k) + k;

	return nom / denom;
}

float GeometrySmith(vec3 N, vec3 V, vec3 L, float roughness) {
	float NdotV = max(dot(N, V), 0.0);
	float NdotL = max(dot(N, L), 0.0);
	float ggx1 = GeometrySchlickGGX(NdotV, roughness);
	float ggx2 = GeometrySchlickGGX(NdotL, roughness);
	return ggx1 * ggx2;
}

vec3 fresnelSchlick(float cosTheta, vec3 F0) {
	return F0 + (1.0 - F0) * pow(clamp(1.0 - cosTheta, 0.0, 1.0), 5.0);
}

void main() {
	vec3 N;
	if (material.useNormalTexture) {
		// sample from normal texture
		N = texture(material.normalTexture, fs_in.TexCoords).rgb;

		// convert sample from [0, 1] to [-1, 1]
		N = N * 2.0 - 1.0;
		
		// convert normal from tangent space to world space with TBN matrix
		N = normalize(fs_in.TBN * N);
	} else {
		N = normalize(fs_in.Normal);
	}

	vec3 V = normalize(viewPos - fs_in.FragPos);

	// sample base color from base color texture multipied by base color factor
	vec3 baseColor = material.baseColorFactor * texture(material.baseColorTexture, fs_in.TexCoords).rgb;

	// sample metallic and roughness from metallic/roughness texture multipled by its respective factors
	vec3 metallicRoughness = texture(material.metallicRoughnessTexture, fs_in.TexCoords).rgb;
	float roughness = clamp(material.roughnessFactor * metallicRoughness.g, 0.045, 1.0);
	float metallic = clamp(material.metallicFactor * metallicRoughness.b, 0.0, 1.0);

	vec3 F0 = vec3(0.04);
	F0 = mix(F0, baseColor, metallic);

	// reflectance equation
	vec3 Lo = vec3(0.0);
	for (int i = 0; i < NUM_LIGHTS; i++) {
		if (!lights[i].enabled)
			continue;

		// use position's w to represent positional light if w > 0 
		bool isPositionalLight = lights[i].position.w > 0.0;

		// calculate per-light distance
		vec3 L = normalize(lights[i].position.xyz - fs_in.FragPos);
		vec3 H = normalize(V + L);

		float dist = 1.0;
		if (isPositionalLight) {
			dist = length(lights[i].position.xyz - fs_in.FragPos);
		}
		float attenuation = 1.0 / (dist * dist);
		vec3 radiance = lights[i].color * attenuation;

		// Cook-Torrance BRDF
		float NDF = DistributionGGX(N, H, roughness);
		float G = GeometrySmith(N, V, L, roughness);
		vec3 F = fresnelSchlick(max(dot(H, V), 0.0), F0);

		vec3 numerator = NDF * G * F;
		float denomiator = 4.0 * max(dot(N, V), 0.0) * max(dot(N, L), 0.0) + 0.0001;

		vec3 specular = numerator / denomiator;

		vec3 kS = F;
		vec3 kD = vec3(1.0) - kS;
		kD *= 1.0 - metallic;

		float NdotL = max(dot(N, L), 0.0);
		Lo += (kD * baseColor / PI + specular) * radiance * NdotL;
	}

	// calculate linear color result
	vec3 ambient = ambientColor * baseColor;
	vec3 colorLinear = ambient + Lo;

	// apply gamma correction
	vec3 colorGammaCorrected = pow(colorLinear, vec3(1.0 / 2.2));
	
	// use the gamma corrected color in the fragment
	FragColor = vec4(colorGammaCorrected, 1.0);
}