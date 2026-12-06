#include "Resource.h"
#include "Graphics/GraphicsWrapper.h"

const std::map<std::string, std::string> Resource::resourceFilePathMacros = {
	{"res:/", "assets"},
	{"core:/", "core"},
	{"saves:/", "saves"}
};

std::map<std::string, uint64_t> Resource::hashedAssetPaths;
std::map<uint64_t, std::string> Resource::dehashedAssetPaths;
uint64_t Resource::nextPath = 0;

uint64_t Resource::hashAssetPath(std::string path) {
	if (hashedAssetPaths.find(path) == hashedAssetPaths.end()) {
		hashedAssetPaths[path] = qhash(++nextPath, 674);
	}

	return hashedAssetPaths[path];
}

uint64_t Resource::qhash(uint64_t instanceID, uint64_t seed) {
    uint64_t x = instanceID + seed + 0x9e3779b97f4a7c15ULL;
    x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
    x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
    return x ^ (x >> 31);
}
int Resource::getNumGlobalAssetPathsSaveBytes() {
	int offset = 0;
	offset += sizeof(int);
	for (auto pair : hashedAssetPaths) {
		offset += sizeof(uint64_t) + ((pair.first.length() + 1) * sizeof(char));
	}

	return offset;
}

int Resource::serializeGlobalAssetPaths(FILE* f) {
	int offset = 0;

	int mapSize = hashedAssetPaths.size();
	offset += fwrite(&mapSize, sizeof(int), 1, f);
	for (auto pair : hashedAssetPaths) {
		offset += fwrite(pair.first.c_str(), sizeof(char), pair.first.length() + 1, f);
		offset += fwrite(&pair.second, sizeof(uint64_t), 1, f);
	}

	return offset;
}

void Resource::deserializeGlobalAssetPaths(void* data, int off) {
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
std::string Resource::resolveFilePath(const std::string& path) {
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
Resource::Resource() : Instance() {
	name = "Resource";
	type = InstanceType_Resource;

	hashedAssetID = 0;
	filePath = "";
}

Resource::~Resource() {
}

Instance* Resource::clone_this() {
	Resource* r = (Resource*)registerInstance(new Resource(*this), true);
	return r;
}

FILE* Resource::openResourceFile(std::string filepath, const char* mode) {
	std::string resolvedPath = resolveFilePath(filepath);
	FILE* file;
	fopen_s(&file, resolvedPath.c_str(), mode);
	if (!file) {
		debug_log("ERROR: Failed to open resource file '%s'.\n", resolvedPath.c_str());
		return nullptr;
	}
	return file;
}


int Resource::saveInstanceToFile(FILE* file) {
	int offset = Instance::saveInstanceToFile(file);

	uint64_t path = hashAssetPath(filePath);
	offset += fwrite(&path, sizeof(uint64_t), 1, file);
	return offset;
}

int Resource::loadInstanceFromFile(void* data, int off) {
	int o = off;
	o += Instance::loadInstanceFromFile(data, o);
	hashedAssetID = *(uint64_t*)offset(data, o);
	o += sizeof(uint64_t);
	return o - off;
}

int Resource::getNumSaveBytes() {
	int size = Instance::getNumSaveBytes();
	size += sizeof(uint64_t);
	return size;
}

void Resource::finalizeLoad(inst_conv_map* conversionMap) {
	Instance::finalizeLoad(conversionMap);

	filePath = getPathFromID(hashedAssetID);
	hashedAssetID = 0; 
}

std::string Resource::getPathFromID(uint64_t id) {
	if (id == 0) return "error";
	if (dehashedAssetPaths.find(id) == dehashedAssetPaths.end()) {
		return "error";
	}

	return dehashedAssetPaths[id];
}

std::string Resource::resolveFilePath(uint64_t id) {
	return resolveFilePath(getPathFromID(id));
}