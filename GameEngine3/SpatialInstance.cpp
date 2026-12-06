#include "SpatialInstance.h"


#include "Graphics/GraphicsWrapper.h"
Transform::Transform() {
	position = vec3(0, 0, 0);
	rotation = Quaternion();
	scale = vec3(1, 1, 1);
}

Transform::Transform(vec3 pos) : Transform() {
	position = pos;
}
Transform::Transform(vec3 pos, Quaternion rot, vec3 scl) : Transform() {
	position = pos;
	rotation = rot;
	scale = scl;
}
mat4 Transform::getMatrix() const {
	return mat4::transform(position, scale, rotation);
}

vec3 Transform::getPosition() const {
	return position;
}

Quaternion Transform::getRotation() const {
	return rotation;
}

vec3 Transform::getScale() const {
	return scale;
}


void Transform::setPosition(vec3 pos) {
	position = pos;
}

void Transform::setRotation(Quaternion rot) {
	rotation = rot;
}

void Transform::setScale(vec3 scl) {
	scale = scl;
}

SpatialInstance::SpatialInstance() : Instance() {
	updateTransformCache();
	type = InstanceType_Spatial;
}

void SpatialInstance::updateTransformCache() {
	cachedTransform = transform;
	cachedLocalTransform = transform.getMatrix();
}
bool SpatialInstance::isCacheDirty() {
	return transform != cachedTransform;
}
Instance* SpatialInstance::clone_this() {
	SpatialInstance* i = new SpatialInstance(*this);
	return (SpatialInstance*)registerInstance(i, true);
}
mat4 SpatialInstance::getLocalTransform() {
	if (isCacheDirty()) {
		updateTransformCache();
	}
	return cachedLocalTransform;
}

mat4 SpatialInstance::getWorldTransform() {
	if (parent == nullptr) {
		return getLocalTransform();
	}
	else {
		SpatialInstance* parentSpatial = getNextSpatialParent();
		if (parentSpatial) {
			return parentSpatial->getWorldTransform() * getLocalTransform();
		}
		else {
			return getLocalTransform();
		}
	}
}

mat3 SpatialInstance::getWorldRotationMatrix() {
	return getWorldRotation();
}
vec3 SpatialInstance::getWorldPosition() {
	mat4 worldTransform = getWorldTransform();
	return vec3(worldTransform.m[0][3], worldTransform.m[1][3], worldTransform.m[2][3]);
}


/* TODO: Combine position, scale, and orientation into a single object (CoordinatePoint) to make operations easier + use quaternions */
Quaternion SpatialInstance::getWorldRotation() {
	if (parent == nullptr) {
		return transform.getRotation();
	}
	else {
		SpatialInstance* parentSpatial = getNextSpatialParent();
		if (parentSpatial) {
			return parentSpatial->getWorldRotation() * transform.getRotation();
		}
		else {
			return transform.getRotation();
		}
	}
}

vec3 SpatialInstance::getWorldScale() {
	if (parent == nullptr) {
		return transform.getScale();
	}
	else {
		SpatialInstance* parentSpatial = getNextSpatialParent();
		if (parentSpatial) {
			vec3 parentScale = parentSpatial->getWorldScale();
			return transform.getScale() * parentScale;
		}
		else {
			return transform.getScale();
		}
	}
}

SpatialInstance* SpatialInstance::getNextSpatialParent() {
	Instance* currentParent = parent;
	while (currentParent != nullptr) {
		SpatialInstance* spatialParent = dynamic_cast<SpatialInstance*>(currentParent);
		if (spatialParent && isInstanceOf(spatialParent->type, InstanceType_Spatial)) {
			return spatialParent;
		}
		currentParent = currentParent->parent;
	}

	return nullptr;
}

void SpatialInstance::update(float deltaTime, bool isStudio) {
	// Update logic for SpatialInstance can be added here if needed
}

int SpatialInstance::saveInstanceToFile(FILE* file) {
	Instance::saveInstanceToFile(file);
	fwrite(&transform, sizeof(Transform), 1, file);
	return 0;
}

int SpatialInstance::loadInstanceFromFile(void* data, int off) {
	int o = off;
	o += Instance::loadInstanceFromFile(data, o);
	transform = *(Transform*)offset(data, o);
	o += sizeof(Transform);
	return o - off;
}

int SpatialInstance::getNumSaveBytes() {
	return Instance::getNumSaveBytes() + sizeof(Transform);
}

vec3 SpatialInstance::getHalfExtents() {
	return 0.5f;
}