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
	JSONObject json;
	JSONResource();


	JSONObject& getJSON();
	void loadFromFile(std::string filepath);
	void saveToFile(std::string filepath);

	virtual Instance* clone_this();
};
