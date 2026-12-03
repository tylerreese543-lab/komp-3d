#pragma once
#include "GameInstance.h"
#include "Graphics/matrix.h"



class Transform {

public:

	vec3 position;
	Quaternion rotation;
	vec3 scale;
	Transform();
	Transform(vec3 pos);
	Transform(vec3 pos, Quaternion rot, vec3 scl);
	mat4 getMatrix() const;

	vec3 getPosition() const;
	Quaternion getRotation() const;
	vec3 getScale() const;
	void setPosition(vec3 pos);
	void setRotation(Quaternion rot);
	void setScale(vec3 scl);

	operator std::string() const {
		return "Position: " + std::string(position) + ", Rotation: " + std::string(rotation) + ", Scale: " + std::string(scale);
	}

	operator mat4() const {
		return getMatrix();
	}

	bool operator== (const Transform& other) const {
		return position == other.position && rotation == other.rotation && scale == other.scale;
	}

	bool operator != (const Transform& other) const {
		return !(*this == other);
	}

	Transform operator* (const Transform& t) const {
		return Transform(position + t.position, rotation * t.rotation, scale * t.scale);
	}
};
class SpatialInstance : public Instance
{

protected:
	void updateTransformCache();
	bool isCacheDirty();
public:
	SpatialInstance();

	virtual void update(float deltaTime, bool isStudio);
	Transform transform;

	Transform cachedTransform;

	mat4 cachedLocalTransform;


	mat4 getLocalTransform();
	mat4 getWorldTransform();

	vec3 getWorldPosition();
	Quaternion getWorldRotation();
	vec3 getWorldScale();

	//Recursively gets the next parent that is a SpatialInstance, or nullptr if there are no more parents.
	SpatialInstance* getNextSpatialParent();
	virtual Instance* clone_this();

	virtual int saveInstanceToFile(FILE* file);
	virtual int loadInstanceFromFile(void* data, int offset = 0);
	virtual int getNumSaveBytes();

	mat3 getWorldRotationMatrix();

	virtual vec3 getHalfExtents();
};

