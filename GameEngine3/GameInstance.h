#pragma once
#include <string>
#include <vector>
#include <map>
#include <unordered_map>
#include <set>

#define GAME_VERSION_MAJOR 0
#define GAME_VERSION_MINOR 1
#define GAME_VERSION_PATCH 0

#define GAME_VERSION_STRING "0.1.0"

#include <queue>

#include "Engine/tooltips.h"

#include "TagContainer.h"
typedef std::map<int, int> inst_conv_map;
class Instance {
	static int currentinstanceID;
	static std::map<unsigned int, unsigned int> instanceHierarchyMap;
public:

	//types of instances and their roots (for isInstanceOf())
	static void registerHierarchy();
	static bool isInstanceOf(unsigned int classId, unsigned int targetId);
	static Instance* registerInstance(Instance* instance, bool clone = false);
	static bool isRegistered(Instance* instance);
	static bool isIdValid(int ID);
	static Instance* getInstanceById(int ID);
	static std::unordered_map<int, Instance*> world;
	static std::set<int> activeWorld;
	enum {
		InstanceType_Undefined = 0,
		InstanceType_Base,
		InstanceType_RenderObject,
		InstanceType_Geometry,
		InstanceType_Resource,
		InstanceType_ShaderResource,
		InstanceType_ImageResource,
		InstanceType_ShaderProgram,
		InstanceType_Camera,
		InstanceType_Mesh,
		InstanceType_Scene,
		InstanceType_Material,
		InstanceType_LuaResource,
		InstanceType_Value,
		InstanceType_IntegerValue,
		InstanceType_BooleanValue,
		InstanceType_FloatValue,
		InstanceType_StringValue,
		InstanceType_InstanceValue,
		InstanceType_Vector3Value,
		InstanceType_Collision2D,
		InstanceType_Collision3D,
		InstanceType_ProceduralGeometry,
		InstanceType_TextGeometry,
		InstanceType_UIRootNode,
		InstanceType_Audio,
		InstanceType_Folder,
		InstanceType_PointLight,
		InstanceType_Spatial,
		InstanceType_JSONResource,
		InstanceType_Count
	};
	static const std::string instanceTypeNames[InstanceType_Count];
	static std::set<Instance*> destroyQueue;
	Instance();
	virtual ~Instance();
	//Clones an individual instance
	virtual Instance* clone_this();
	//Clones this instance's entire hierarchy
	virtual Instance* clone();
	virtual int destroy();
	int instanceId;
	int savedId;
	int parentId;
	int type;
	//Is this created in the editor or should it be saved to the actual game
	bool isEditorIntrinsic;
	bool registered;
	bool saveToFile;

	bool isActive;
	std::string name;

	TagContainer tags;

	Instance* parent;
	std::set<Instance*> children;
	std::set<int> childIds; //Only use this for temp save/load;
	int getId();
	virtual int addChild(Instance* child);
	virtual int setParent(Instance* parent);
	virtual Instance* getChildFromName(const std::string& name);
	virtual Instance* getChildFromId(int id);
	virtual Instance* getChildFromIndex(int index);
	virtual Instance* getChildFromType(int type);
	virtual Instance* getChildFromClass(const std::string& className);
	virtual void update(float deltaTime, bool isStudio);
	virtual int getChildIdFromType(int type);
	virtual int getTypeTooltip();
	virtual void makeActive();
	virtual void makeInactive();
	virtual std::string getEngineGUIHash();
	void listChildren();
	

	//Am I the descendant of an inactive folder?


	bool hasTag(std::string tag);
	void addTag(std::string tag);
	void removeTag(std::string tag);
	bool is(int type);
	bool isInstanceDescendantOfInactiveFolder();	//Checks parents' 'omitFromSave()'
	bool shouldWriteToFile();
	virtual bool omitFromSave();
	virtual bool omitFromHierarchyRender();
	virtual int getNumSaveBytes();
	static std::string getInstanceNameFromType(int type);
	static void handleDestroyQueue();
	virtual int saveInstanceToFile(FILE* file); //Returns a pointer to the data representing this instance. The caller is responsible for freeing this memory.
	virtual int loadInstanceFromFile(void* data, int offset = 0); //Loads the instance from the given data. The caller is responsible for ensuring that the data is valid and properly formatted.
	virtual void finalizeLoad(inst_conv_map* conversionMap); //Called after the instance has been loaded from file and all children have been loaded. This is useful for setting up any references to other instances that may not have been loaded yet.
};

void* offset(void* ptr, size_t offset);

//Easier/safer way to write a string to a file than using fwrite directly. Writes the length of the string followed by the string data.
int write_str(FILE* file, std::string str);

//strs_s -> stringsize_safe
size_t strs_s(std::string str);
class Folder : public Instance {
public:
	bool storageFolder;
	Folder();
	virtual int getNumSaveBytes();
	virtual int saveInstanceToFile(FILE* file); //Returns a pointer to the data representing this instance. The caller is responsible for freeing this memory.
	virtual int loadInstanceFromFile(void* data, int offset = 0);
};