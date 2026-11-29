#include "JSONResource.h"

#include "Graphics/GraphicsWrapper.h"

std::set<JSONObject*> JSONObject::rootObjects;
const std::string JSONObject::luaExpName = "JSON";
JSONResource::JSONResource() : Resource() {
	name = "JSONResource";
	type = InstanceType_Resource;
}
JSONObject::JSONObject(nlohmann::json _data) : JSONObject() {
	setData(_data);
}
void JSONResource::loadFromFile(std::string filepath) {	
	filePath = filepath;
	getJSON().loadFromFile(filePath);
}

void JSONResource::saveToFile(std::string filepath) {
	getJSON().saveToFile(filePath);
}

JSONObject::JSONObject() {
	dataPtr = nlohmann::json::json_pointer("");
	isProxy = false;
}

void JSONObject::makeRoot() {
	

	rootObjects.insert(this);
	root = this;
	isProxy = false;
	dataPtr = nlohmann::json::json_pointer("");
}

JSONObject::~JSONObject() {
	rootObjects.erase(this);
}
//Safe root getter that checks if the root is still valid and returns nullptr otherwise. This is to prevent dangling pointers when a root JSONObject is deleted.
JSONObject* JSONObject::getRoot() {
	if (isProxy && root) {
		if (rootObjects.find(root) != rootObjects.end()) {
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
	std::vector<char> buffer(fileSize + 1);
	buffer[fileSize] = '\0';
	fread(buffer.data(), 1, fileSize, file);
	fclose(file);
	try {
		setData(nlohmann::json::parse(buffer.data()));
	} catch (const nlohmann::json::parse_error& e) {
		//debug_log("Failed to parse JSON file '%s': %s\n", filepath.c_str(), e.what());
	}
}


JSONObject& JSONResource::getJSON() {
	return json;
}

Instance* JSONResource::clone_this() {
	JSONResource* newRes = new JSONResource();
	newRes->json = json;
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