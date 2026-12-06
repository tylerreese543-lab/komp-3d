#include "VirtualFileSystem.h"
#include <filesystem>
#include "Graphics/GraphicsWrapper.h"
const std::map<std::string, std::string> VirtualFileSystem::resourceFilePathMacros = {
	{"res:/", "assets"},
	{"core:/", "core"},
	{"saves:/", "saves"}
};

std::map<std::string, uint64_t>  VirtualFileSystem::hashedAssetPaths;
std::map<uint64_t, std::string>  VirtualFileSystem::dehashedAssetPaths;
uint64_t VirtualFileSystem::nextPath = 0;

uint64_t VirtualFileSystem::hashAssetPath(std::string path) {
	if (hashedAssetPaths.find(path) == hashedAssetPaths.end()) {
		hashedAssetPaths[path] = qhash(++nextPath, 674);
	}

	return hashedAssetPaths[path];
}

uint64_t VirtualFileSystem::qhash(uint64_t instanceID, uint64_t seed) {
    uint64_t x = instanceID + seed + 0x9e3779b97f4a7c15ULL;
    x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
    x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
    return x ^ (x >> 31);
}
int VirtualFileSystem::getNumGlobalAssetPathsSaveBytes() {
	int offset = 0;
	offset += sizeof(int);
	for (auto pair : hashedAssetPaths) {
		offset += sizeof(uint64_t) + ((pair.first.length() + 1) * sizeof(char));
	}

	return offset;
}

int VirtualFileSystem::serializeGlobalAssetPaths(FILE* f) {
	int offset = 0;

	int mapSize = hashedAssetPaths.size();
	offset += fwrite(&mapSize, sizeof(int), 1, f);
	for (auto pair : hashedAssetPaths) {
		offset += fwrite(pair.first.c_str(), sizeof(char), pair.first.length() + 1, f);
		offset += fwrite(&pair.second, sizeof(uint64_t), 1, f);
	}

	return offset;
}

void VirtualFileSystem::deserializeGlobalAssetPaths(void* data, int off) {
	int o = off;

	int mapSize = *(int*)offset(data, o);
	o += sizeof(int);
	for (int i = 0; i < mapSize; ++i) {
		std::string path = std::string((char*)offset(data, o));
		o += path.length() + 1;
		uint64_t id = *(uint64_t*)offset(data, o);
		o += sizeof(uint64_t);

		dehashedAssetPaths[id] = path;
	}
}


std::string VirtualFileSystem::resolveFilePath(std::string path) {
	std::string resolvedPath = path;
	for (const auto& macro : resourceFilePathMacros) {
		const std::string& macroKey = macro.first;
		const std::string& macroValue = macro.second;
		size_t pos = resolvedPath.find(macroKey);
		if (pos != std::string::npos) {
			resolvedPath.replace(pos, macroKey.length(), macroValue);
		}
	}
	debug_log("Resolved file path: %s\n", resolvedPath.c_str());
	return resolvedPath;
}

std::string VirtualFileSystem::resolveFilePath(uint64_t id) {
	return resolveFilePath(getFilePathFromID(id));
}

std::string VirtualFileSystem::getFilePathFromID(uint64_t id) {
	if (id == 0) return "error";
	if (dehashedAssetPaths.find(id) == dehashedAssetPaths.end()) {
		return "error";
	}

	return dehashedAssetPaths[id];
}

