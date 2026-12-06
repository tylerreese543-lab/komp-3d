#include "JSONResource.h"

#include "Graphics/GraphicsWrapper.h"

std::set<JSONObject*> JSONObject::rootObjects;
const std::string JSONObject::luaExpName = "JSON";
JSONResource::JSONResource() : Resource() {
	name = "JSONResource";
	type = InstanceType_JSONResource;
	load = false;
}
JSONObject::JSONObject(nlohmann::json _data) : JSONObject() {
	setData(_data);
}
void JSONResource::loadFromFile(std::string filepath) {	
	if ("" != filepath) {
		filePath = filepath;
	}
	getJSON().loadFromFile(filePath);
}

void JSONResource::saveToFile(std::string filepath) {
	if ("" != filepath) {
		filePath = filepath;
	}
	getJSON().saveToFile(filePath);
}

JSONObject::JSONObject() {
	dataPtr = nlohmann::json::json_pointer("");
	isProxy = false;

}

void JSONObject::makeRoot() {
	

	JSONRoots::getRoots().addRoot(this);
	root = this;
	isProxy = false;
	dataPtr = nlohmann::json::json_pointer("");
}

JSONObject::~JSONObject() {

	JSONRoots::getRoots().removeRoot(this);
		//debug_log("Error: Failed to erase JSONObject from rootObjects set. This may indicate a memory corruption issue.\n");
}
//Safe root getter that checks if the root is still valid and returns nullptr otherwise. This is to prevent dangling pointers when a root JSONObject is deleted.
JSONObject* JSONObject::getRoot() {
	if (isProxy && root) {
		if (JSONRoots::getRoots().isValidRoot(root)) {
			return root->getRoot();
		}
		else {
			return nullptr;
		}
	}
	return this;
}
void JSONObject::setData(nlohmann::json _data) {
	//printf("Data before set: %s\n", getData()->dump(4).c_str());
	if (getData()) {
		*getData() = _data;
	}
}

std::string JSONObject::getPathString() {
	return dataPtr.to_string();
}
void JSONObject::deriveFrom(JSONObject* parent, std::string key) {

	dataPtr = nlohmann::json::json_pointer(parent->getPathString() + "/" + key);
	isProxy = true;

	if (!parent->root && !parent->isProxy) {
		parent->makeRoot();
	}
	root = parent->root;
}

std::string JSONObject::toString(int indent) {

	if (!getData()) {
		//debug_log("Error: JSONObject is no longer valid. Returning empty string.\n");
		return "";
	}
	return getData()->dump(indent);
}

std::string JSONObject::toStringPretty() {
	return toString(4);
}
//JSON[key] = JSON.at(key) - creates a proxy JSONObject that points to the root JSONObject at the given key. Does not copy the data.
JSONObject JSONObject::at(std::string key) {
	JSONObject child;
	child.deriveFrom(this, key);
	return child;
}


nlohmann::json* JSONObject::getData() {
	if (isProxy) {

		JSONObject* r = getRoot();

		if (!r) {
			//debug_log("Error: Root JSONObject is no longer valid. Returning nullptr.\n");
			//Set root to nullptr to prevent dangling pointer access. Once a root is deleted a leaf should have no chance of re-accessing it.
			root = nullptr;
			return nullptr;
		}
		nlohmann::json* dat = r->getData();
		if (!dat->contains(dataPtr)) {
			(*dat)[dataPtr] = nullptr;
		}

		return &dat->at(dataPtr);
	}
	return &data;
}


void JSONObject::loadFromFile(std::string filepath) {
	if ("" == filepath) {
		//debug_log("Error: JSONResource::loadFromFile() called with empty filepath.\n");
		return;
	}
	FILE* file = Resource::openResourceFile(filepath, "rb");
	if (!file) {
		//debug_log("Failed to open JSON file '%s'.\n", filepath.c_str());
		return;
	}
	fseek(file, 0, SEEK_END);
	long fileSize = ftell(file);
	fseek(file, 0, SEEK_SET);
	char* buffer = new char[fileSize + 1];
	buffer[fileSize] = '\0';
	fread(buffer, 1, fileSize, file);
	fclose(file);
	loadFromString(buffer);
	delete[] buffer;
}

void JSONObject::loadFromString(std::string jsonString) {

	try {
		setData(nlohmann::json::parse(jsonString));
	} catch (const nlohmann::json::parse_error& e) {
		debug_log("Failed to parse JSON string: %s\n", e.what());
	}
}


JSONObject& JSONResource::getJSON() {
	return json;
}

Instance* JSONResource::clone_this() {
	JSONResource* newRes = new JSONResource();
	newRes->json = json;
	newRes->autoLoadFromFile = autoLoadFromFile;
	newRes->saveJSONToInstance = saveJSONToInstance;
	newRes->json.makeRoot();
	return newRes;
}

JSONObject::JSONObject(const JSONObject& other) {
	data = other.data;
	dataPtr = other.dataPtr;
	isProxy = other.isProxy;
	if (!isProxy) {
		makeRoot();
	}
	else {
		root = other.root;
	}
}

int JSONObject::length() {
	if (!getData()) {
		//debug_log("Error: JSONObject is no longer valid. Returning 0.\n");
		return 0;
	}
	if (getData()->is_array() || getData()->is_object()) {
		return getData()->size();
	}
	else {
		return 0;
	}
}

void JSONObject::saveToFile(std::string filepath) {
	if ("" == filepath) {
		//debug_log("Error: JSONResource::saveToFile() called with empty filepath.\n");
		return;
	}
	FILE* file = Resource::openResourceFile(filepath, "wb");
	if (!file) {
		//debug_log("Failed to open JSON file '%s' for writing.\n", filepath.c_str());
		return;
	}

	std::string str = toStringPretty();
	fwrite(str.c_str(), sizeof(char), str.size(), file);
	fclose(file);
}

int JSONResource::saveInstanceToFile(FILE* file) {
	int offset = 0;
	offset += Resource::saveInstanceToFile(file);
	offset += fwrite(&autoLoadFromFile, sizeof(bool), 1, file);
	offset += fwrite(&saveJSONToInstance, sizeof(bool), 1, file);
	
	if (saveJSONToInstance) {
		offset += write_str(file, getJSON().toString());
	}
	else {
		offset += write_str(file, "");
	}
	return offset;
}

int JSONResource::loadInstanceFromFile(void* data, int off) {
	int o = off;
	o += Resource::loadInstanceFromFile(data, o);
	autoLoadFromFile = *(bool*)offset(data, o);
	o += sizeof(bool);
	saveJSONToInstance = *(bool*)offset(data, o);
	o += sizeof(bool);
	int jsonStringLength = *(int*)offset(data, o);
	o += sizeof(int);
	if (jsonStringLength > 0 && !autoLoadFromFile) {
		char* jsonStringData = (char*)offset(data, o);
		std::string jsonString(jsonStringData, jsonStringLength);
		getJSON().loadFromString(jsonString);

		load = false;
	}
	else {
		load = true;
	}
	o += jsonStringLength;
	return o - off;
}


void JSONResource::finalizeLoad(inst_conv_map* conversionMap) {
	Resource::finalizeLoad(conversionMap);

	if (load) {
		loadFromFile(filePath);
	}

	load = false;
}
int JSONResource::getNumSaveBytes() {
	int size = Resource::getNumSaveBytes();
	size += sizeof(bool); // autoLoadFromFile
	size += sizeof(bool); // saveJSONToInstance
	if (saveJSONToInstance) {
		size += strs_s(getJSON().toString());
	}
	else {
		size += strs_s(""); // empty string length
	}
	return size;
}

bool JSONObject::missing() {
	JSONObject* r = getRoot();

	if (!r) {
		//debug_log("Error: Root JSONObject is no longer valid. Returning nullptr.\n");
		//Set root to nullptr to prevent dangling pointer access. Once a root is deleted a leaf should have no chance of re-accessing it.
		return true;
	}
	nlohmann::json* dat = r->getData();
	if (!dat->contains(dataPtr)) {
		return true;
	}
	return getData()->is_null();
}

bool JSONObject::missing(std::string key) {
	return this->at(key).missing();
}

void JSONObject::setDataIfMissing(std::string key, nlohmann::json newData) {
	if (this->missing(key)) {
		this->at(key).setData(newData);
	}
}