#pragma once
#include <string>
#include <stdio.h>

#include "Graphics/Graphics.h"
#include "Graphics/BufferLayout.h"
#include "Graphics/matrix.h"
#include "Graphics/GraphicsWrapper.h"
#include "TextureResource.h"
#include "Resource.h"

#include "Camera.h"
class ShaderResource : public Resource {
public:


	const static std::string coreShaderSourceInjectionPoint;
	const static std::string coreShaderSourcePath[2];
	const static std::string coreShaderPortNames[2];

	static std::string coreShaderSource[2][2];
	static const std::string shaderTypeNames[2];
	static const GLenum shaderTypeEnums[2];
	GLuint id;
	GLenum shaderType;
	std::string source;
	int compileResult;
	bool compiled;

	static void LoadCoreShaderSources();

	std::string getFullShaderSourceCode();
	std::string getShaderSourceCode();
	static std::string getShaderCodeFromSource(std::string* source, GLenum t);
	static std::string getFullShaderCodeFromSource(std::string* source, GLenum t);
	int loadFromFile(const char* filepath);
	int compileShader();
	bool isCompiled();
	bool isValid();
	ShaderResource();
	ShaderResource(GLenum type);
	ShaderResource(GLenum type, const char* source);

	virtual Instance* clone_this();

	virtual ~ShaderResource();
	virtual int saveInstanceToFile(FILE* file);
	virtual int loadInstanceFromFile(void* data, int offset = 0);

	virtual int getNumSaveBytes();
};//aBus was here

class ShaderProgram : public Resource {
private:
	int U(std::string uniform);

	//Loads it's own shader from file and creates a program with it. New shader logic does not need ShaderResources at all for shaders technically
	int createProgramStandalone();
	int compileShaderStandalone(GLenum t, std::string* source = nullptr);
	std::string loadSourceFromFile();
public:
	
	std::string shaderAttributeNames[eVAttribute_MAX];
	std::string shaderUniformNames[eSUniform_MAX];
	std::string shaderTextureNames[eMaterialTexture_MAX];
	std::string shaderOutputNames[eMaterialTexture_MAX];
	bool loadInterleaved;
	//All the shaders that these programs will use will actually be the instance's children.
	GLuint id;
	BufferLayout layout; //Generated from the vertex shader's input layout
	int attachShader(ShaderResource* shader);
	int linkProgram();
	//reloadShaders -> force-reload the shaders (to fully re-compile the shader if any changes are made to the sources)
	int createProgram(bool reloadShaders = false);
	int useProgram();


	void setCameraUniforms(Camera* camera);
	void setDefaultVertexAttribute(int index, std::string name);
	void setDefaultShaderUniform(int index, std::string name);
	void setDefaultMaterialTexture(int index, std::string name);
	void setDefaultOutputPort(int index, std::string name);
	//Uniform
	int bindTexture(std::string uniform, ImageResource* tex, int type = -1);
	void unbindTexture(std::string uniform, int type);
	void unbindTextureArray(std::string uniform, int type);
	void setUniform1i(std::string uniform, int f0);
	void setUniform1f(std::string uniform, float f0);
	void setUniform2f(std::string uniform, float f0, float f1);
	void setUniform2f(std::string uniform, vec2 v);
	void setUniform3f(std::string uniform, float f0, float f1, float f2);
	void setUniform3f(std::string uniform, vec3 v);
	void setUniform4f(std::string uniform, float f0, float f1, float f2, float f3);
	void setUniform4f(std::string uniform, vec4 v);

	void setUniform1i(int id, int f0);
	void setUniform1f(int id, float f0);
	void setUniform2f(int id, float f0, float f1);
	void setUniform2f(int id, vec2 v);
	void setUniform3f(int id, float f0, float f1, float f2);
	void setUniform3f(int id, vec3 v);
	void setUniform4f(int id, float f0, float f1, float f2, float f3);
	void setUniform4f(int id, vec4 v);

	void setUniformSMat(std::string uniform, const float* fv, bool transposed, int size);
	void setUniformSMat(int id, const float* fv, bool transposed, int size);
	~ShaderProgram();
	ShaderProgram();
	ShaderProgram(std::string vs, std::string fs);


	virtual void update(float deltaTime, bool isStudio);
	virtual int saveInstanceToFile(FILE* file);
	virtual int loadInstanceFromFile(void* data, int offset = 0);

	virtual int getNumSaveBytes();

	virtual void finalizeLoad(inst_conv_map* conversionMap);

	virtual Instance* clone_this();
};