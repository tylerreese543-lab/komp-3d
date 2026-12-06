#pragma once

#include "graphics_include.h"
#include <stdlib.h>
#include <stdarg.h>
#include <string>
//basic functions made easier to use for graphics. More to come

int getSizeOfType(GLenum type);
void setMat4Row(float* array, float f0, float f1, float f2, float f3);
void setMat3Row(float* array, float f0, float f1, float f2);
void debug_log(const char* format, ...);
//void multMat4(float* arrays, float* arr0, float* r1); Deleted - matrix.h added
void* offset(void* ptr, size_t offset);

//Easier/safer way to write a string to a file than using fwrite directly. Writes the length of the string followed by the string data.
int write_str(FILE* file, std::string str);

//strs_s -> stringsize_safe
size_t strs_s(std::string str);
//VBO indices for the 'Mesh' class
enum {
	eVBO_Positions = 0,
	eVBO_UV,
	eVBO_Normal,
	eVBO_Color,
	eVBO_Extra,
	eVBO_MAX,
};
//Indices for the ShaderProgams 'shaderAttributeNames' array
enum {
	eVAttribute_Position = 0,
	eVAttribute_UV,
	eVAttribute_Normal,
	eVAttribute_Color,
	eVAttribute_MAX,
};
//Indices for the ShaderPrograms 'shaderUniformAttributes' array
enum {
	eSUniform_CameraPosition = 0,
	eSUniform_CameraLookMatrix,
	eSUniform_ModelTransformMatrix,
	eSUniform_CameraProjectionMatrix,
	eSUniform_Material_DiffuseColor,
	eSUniform_Material_Specularity,
	eSUniform_CurrentTime,
	eSUniform_Text_Font,
	eSUniform_Material_Roughness,
	eSUniform_Material_TriplanarMappingEnabled,
	eSUniform_Material_TriplanarMappingScale,
	eSUniform_MAX
};

enum {
	eMaterialTexture_Diffuse = 0,
	eMaterialTexture_AmbientOcclusion,
	eMaterialTexture_Normal,
	eMaterialTexture_Specular,
	eMaterialTexture_Roughness,
	eMaterialTexture_Position,
	eMaterialTexture_InstanceID,
	eMaterialTexture_Auxiliary,
	eMaterialTexture_MAX
};
enum {
	eRenderLayer_None = 0,
	eRenderLayer_World,
	eRenderLayer_UI,
	eRenderLayer_MAX
};

enum {
	eFramebuffer_None = 0,
	eFramebuffer_Lighting = 1,
	eFramebuffer_PostProcess = 2
};

enum {
	eAxis_X = 1,
	eAxis_Y = 2,
	eAxis_Z = 3
};