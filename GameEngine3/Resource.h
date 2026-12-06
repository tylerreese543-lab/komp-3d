#pragma once

#include "GameInstance.h"
#include "VirtualFileSystem.h"
class Resource : public Instance {
protected:
	uint64_t hashedAssetID;
public:



	static FILE* openResourceFile(std::string filepath, const char* mode = "rb");
	std::string filePath;
	Resource();
	virtual int saveInstanceToFile(FILE* file);
	virtual int loadInstanceFromFile(void* data, int offset = 0);
	virtual int getNumSaveBytes();
	virtual ~Resource();
	virtual Instance* clone_this();

	virtual void finalizeLoad(inst_conv_map* conversionMap);
};