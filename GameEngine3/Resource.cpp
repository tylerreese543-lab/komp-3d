#include "Resource.h"
#include "Graphics/GraphicsWrapper.h"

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


int Resource::saveInstanceToFile(FILE* file) {
	int offset = Instance::saveInstanceToFile(file);

	uint64_t path = VirtualFileSystem::hashAssetPath(filePath);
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

	filePath = VirtualFileSystem::getFilePathFromID(hashedAssetID);
	hashedAssetID = 0; 
}

FILE* Resource::openResourceFile(std::string filepath, const char* mode) {
	FILE* f;
	fopen_s(&f, VirtualFileSystem::resolveFilePath(filepath).c_str(), mode);
	if (!f) {
		return nullptr;
	}
	return f;
}