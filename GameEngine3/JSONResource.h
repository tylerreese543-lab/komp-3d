#pragma once
#include "Resource.h"

#include <nlohmann/json.hpp>
#include <memory>
#include <set>
class JSONObject {
	nlohmann::json data;
	//If this is a proxy of a parent object , this will point to the parent object. Otherwise, it will be ""4.
	nlohmann::json::json_pointer dataPtr;

	bool isProxy;

	//Stores all root pointers
	static std::set<JSONObject*> rootObjects;
	JSONObject* root;


public:

	const static std::string luaExpName;
	~JSONObject();
	JSONObject* getRoot();
	nlohmann::json* getData();
	std::string getPathString();
	void setData(nlohmann::json data);
	explicit JSONObject(nlohmann::json data);
	JSONObject();
	JSONObject(const JSONObject& other);
	void loadFromFile(std::string filepath);
	void loadFromString(std::string jsonString);
	void saveToFile(std::string filepath);
	void deriveFrom(JSONObject* parent, std::string key);


	int length();
	JSONObject at(std::string key);

	JSONObject operator[](std::string key) {
		return at(key);
	}

	JSONObject operator[](int index) {
		return at(std::to_string(index));
	}

	void operator=(nlohmann::json newData) {
		setData(newData);
	}

	operator nlohmann::json& () {
		return *getData();
	}

	std::string toString(int indent = -1);
	std::string toStringPretty();
	void makeRoot();
};

class JSONResource : public Resource
{

public:

	//Automatically loads a JSON file when scene is loaded from file
	bool autoLoadFromFile;

	/*
	If true, the JSON data will be saved to the instance when the scene is saved, and will be auto-loaded for later use. 
	This eliminates requirement for filepaths to load JSON data.

	Loading internally does not take priority over file loading, so if a file is specified, it will be loaded instead of the internal data.
	*/
	bool saveJSONToInstance;
	JSONObject json;
	JSONResource();


	JSONObject& getJSON();
	void loadFromFile(std::string filepath = "");
	void saveToFile(std::string filepath = "");

	virtual Instance* clone_this();

	virtual int saveInstanceToFile(FILE* file);
	virtual int loadInstanceFromFile(void* data, int off = 0);
	virtual int getNumSaveBytes();
};
