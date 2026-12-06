#pragma once
#include "GameInstance.h"
#include "Camera.h"
#include "Mesh.h"

#include <ZLIB_1_3_2/zlib.h>
#include <ZLIB_1_3_2/zconf.h>

class Scene : public Instance
{
	static int currentScene;

	static void WriteGameFileHeader(FILE* file);
	static int LoadGameFileHeader(FILE* file, int* numInstances);

public:


	static int gizmoGeometry[3];
	static int translateInstance[3];
	static int scaleInstance[6];
	static int originTransformInstance;
	static int debugShader;
	static int coreShader;
	static const bool isStudio;
	int currentCamera;
	//The ID of the camera to load into currentCamera when this is loaded at runtime;
	int startCamera;
	int uiRoot;
	int renderShader;


	Scene();

	static Instance* newInstanceFromType(int type = InstanceType_Undefined);
	static void setCurrentScene(int scene);
	static Scene* getCurrentScene();
	Camera* getCamera();
	static Camera* getCurrentCamera();
	void PreRender();
	void RenderScene(int passNum);
	virtual bool omitFromSave();

	virtual int saveInstanceToFile(FILE* file);
	virtual int loadInstanceFromFile(void* data, int offset = 0);

	static int saveSceneToFile(const char* filepath);
	static int loadSceneFromFile(const char* filepath);

	virtual int getNumSaveBytes();

	static void writeTagAndSizeToFile(int tag, int size, FILE* file);
};

class UIRootNode : public Instance {
public:
	int camera;
	Camera* getCamera();

	UIRootNode();
	virtual Instance* clone_this();
	virtual void setCamera(int id);
	virtual int getNumSaveBytes();
	virtual int saveInstanceToFile(FILE* file);
	virtual int loadInstanceFromFile(void* data, int off = 0);
	virtual void finalizeLoad(inst_conv_map* conversionMap);
};

bool saveCompressedFile(FILE* tempSrc, const char* finalSavePath, int uncompressedSize, int level = Z_DEFAULT_COMPRESSION);