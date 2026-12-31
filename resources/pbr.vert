#version 450 core

layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec2 aTexCoords;
layout (location = 3) in vec4 aTangent;

layout (std140) uniform Matrices {
	mat4 projection;
	mat4 view;
};

uniform mat4 model;
uniform mat4 normalMat;

out VS_OUT {
	vec3 FragPos;
	vec3 Normal;
	vec2 TexCoords;
	mat3 TBN;
} vs_out;

void main() {
	vec4 worldPos = model * vec4(aPos, 1.0);
	vec3 N = vec3(normalMat * vec4(aNormal, 0.0));
	vec3 T = vec3(model * vec4(aTangent.xyz, 0.0));
	vec3 B = cross(N, T) * aTangent.w;

	vs_out.FragPos = worldPos.xyz;
	vs_out.Normal = N;
	vs_out.TexCoords = aTexCoords;
	vs_out.TBN = mat3(T, B, N);

	gl_Position = projection * view * worldPos;
}