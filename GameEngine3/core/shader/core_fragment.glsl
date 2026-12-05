#version 330 core

in vec4 out_color;
in vec2 out_texCoord;
in vec3 out_normal;
in vec3 out_Position;

in vec3 out_LclNormal;
in vec3 out_LclPosition;
out vec4 g_Diffuse;

uniform sampler2D t_Diffuse;
uniform sampler2D t_Roughness;
uniform bool m_HasDiffuseTexture;
uniform sampler2D t_AmbientOcclusion;
uniform bool m_HasAmbientOcclusionTexture;
uniform bool m_HasRoughnessTexture;
uniform vec4 m_DiffuseColor;
uniform bool m_HasSpecularTexture;
uniform sampler2D t_Specular;
uniform float m_Roughness;
uniform int m_Specularity;
out vec3 g_Normal;
out vec3 g_Position;
out float g_Specular;
out float g_Roughness;
out vec4 g_Auxiliary;
out int g_InstanceID;
uniform bool m_TriplanarMappingEnabled;
uniform float m_TriplanarMappingScale;

uniform int int_InstanceID;

uniform bool IsHovered;
uniform bool IsSelected;
void main() {
	
	vec3 col = m_DiffuseColor.rgb;
	vec2 uv;

	if (m_TriplanarMappingEnabled) {
		vec3 n = abs(normalize(out_LclNormal));


    // Pick the dominant axis of the cube face
		if (n.x > n.y && n.x > n.z) {
		    uv = out_LclPosition.zy * m_TriplanarMappingScale; // Left/Right faces
		} else if (n.y > n.x && n.y > n.z) {
		    uv = out_LclPosition.xz * m_TriplanarMappingScale; // Top/Bottom faces
		} else {
			uv = out_LclPosition.xy * m_TriplanarMappingScale; // Front/Back faces
		}
	} else {
		uv = out_texCoord;
	}


    // Scale determines how many world units equal one full texture loop
	if (m_HasDiffuseTexture) {
		col *= texture(t_Diffuse, uv).rgb;
	}
	float AOValue = 1.;
	if (m_HasAmbientOcclusionTexture) {
		AOValue = texture(t_AmbientOcclusion, uv).r;
	}
	float rough = m_Roughness;
	if (m_HasRoughnessTexture) {
		rough *= texture(t_Roughness, uv).r;
	}

	float spec = float(m_Specularity);
	if (m_HasSpecularTexture) {
		spec *= texture(t_Specular, uv).r;
	}

	g_Specular = spec;
	g_Roughness = rough;
	g_Diffuse = vec4(col * AOValue, m_DiffuseColor.a);
	g_Normal = out_normal;
	g_Position = out_Position;
	g_InstanceID = int_InstanceID;

	if (IsSelected) {
		g_Auxiliary = vec4(0.5, 0.5, 0.5, 1.);
	} else if (IsHovered) {
		g_Auxiliary = vec4(0.25, 0.25, 0.25, 1.);
	}
}