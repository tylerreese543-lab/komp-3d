#pragma once

#include <string>
#include <map>
class VirtualFileSystem
{
private:
	static uint64_t nextPath;
public:
	static const std::map<std::string, std::string> resourceFilePathMacros;
	static std::map<std::string, uint64_t> hashedAssetPaths;
	static std::map<uint64_t, std::string> dehashedAssetPaths;


	static uint64_t hashAssetPath(std::string id);
	static std::string getFilePathFromID(uint64_t id);

	static int getNumGlobalAssetPathsSaveBytes();
	static void deserializeGlobalAssetPaths(void* data, int off = 0);
	static int serializeGlobalAssetPaths(FILE* f);

	static uint64_t qhash(uint64_t instanceID, uint64_t seed = 0);

	static std::string resolveFilePath(std::string path);
	static std::string resolveFilePath(uint64_t id);
};

