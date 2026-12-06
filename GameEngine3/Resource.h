#pragma once

#include "GameInstance.h"
#include <filesystem>
class Resource : public Instance {
protected:

	static uint64_t nextPath;
	static std::map<std::string, uint64_t> hashedAssetPaths;
	static std::map<uint64_t, std::string> dehashedAssetPaths;
	static const std::map<std::string, std::string> resourceFilePathMacros;

	uint64_t hashedAssetID;
public:


	static uint64_t qhash(uint64_t instanceID, uint64_t seed = 0);
	static uint64_t hashAssetPath(std::string path);
	static std::string getPathFromID(uint64_t id);

	static FILE* openResourceFile(std::string filepath, const char* mode = "rb");
	static std::string resolveFilePath(const std::string& path);
	static std::string resolveFilePath(uint64_t path);
	std::string filePath;
	Resource();
	virtual int saveInstanceToFile(FILE* file);
	virtual int loadInstanceFromFile(void* data, int offset = 0);
	virtual int getNumSaveBytes();
	virtual ~Resource();
	virtual Instance* clone_this();

	virtual void finalizeLoad(inst_conv_map* conversionMap);

	static int getNumGlobalAssetPathsSaveBytes();
	static void deserializeGlobalAssetPaths(void* data, int off = 0);
	static int serializeGlobalAssetPaths(FILE* f);
};