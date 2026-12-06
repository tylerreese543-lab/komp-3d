#include "Scene.h"
#include "AABB.h"
#include "LuaResource.h"
#include "Shader.h"
#include "TextGeometry.h"
#include "SoundInstance.h"
#include "Value.h"
#include "Light.h"
#define LOAD_INSTANCE_TAG 10

#define LOAD_FONT_TAG 20
#define LOAD_SOUND_TAG 30
#define END_SEQUENCE_TAG 40
#define LOAD_LIGHTDATA_TAG 50
#define LOAD_HEADER_TAG 60
#define LOAD_ASSETPATH_TAG 70
int Scene::translateInstance[] = {
	-1, -1, -1
};

int Scene::gizmoGeometry[3] = {
	-1, -1, -1
};
int Scene::scaleInstance[] = {
	-1, -1, -1, -1, -1, -1
};
int Scene::originTransformInstance = -1;
int Scene::debugShader = -1;
int Scene::coreShader = -1;
#ifdef STUDIO_EDITOR
const bool Scene::isStudio = true;
#else
const bool Scene::isStudio = false;
#endif
int Scene::currentScene = -1;
Scene::Scene() : Instance() {
	name = "Scene";
	type = InstanceType_Scene;
	currentCamera = -1;
	startCamera = -1;
	uiRoot = -1;
	renderShader = -1;
	if (currentScene == -1) {
		currentScene = getId();
	}
}

void Scene::PreRender() {
	Graphics* g = Graphics::getInstance();
	g->clearWindow(eFramebuffer_Lighting);
	g->clearWindow(eFramebuffer_PostProcess);

	g->deltaTime = (glfwGetTime() - g->lastFrameTime);
	g->currentFPS = 1.0 / g->deltaTime;
	g->lastFrameTime = glfwGetTime();
	g->gamepad_data.UpdateGamepads();
	Camera* c = (Camera*)getInstanceById(currentCamera);
	if (isStudio && !c) {
		for (auto pair : Instance::world) {
			Instance* child = pair.second;
			if (!child) continue;
			if (child->type == InstanceType_Camera && child->omitFromHierarchyRender()) {
				currentCamera = child->getId();
				break;
			}
		}	
	}
	c = (Camera*)getInstanceById(currentCamera);
	if (!c) {
		debug_log("Scene::PreRender: No valid camera found for scene '%s' (ID %d). Rendering skipped.\n", name.c_str(), getId());
		return;
	}
	handleDestroyQueue();
}
void Scene::RenderScene(int passNum) {
	UIRootNode* node = (UIRootNode*)getInstanceById(uiRoot);
	Camera* ui_cam = nullptr;
	if (node) {
		ui_cam = node->getCamera();
	}


	Mesh::renderAllMeshes((Camera*)getInstanceById(currentCamera), ui_cam, passNum);

	if (isStudio && passNum == 1) {
		Collision3D::RenderAllCollisionBoxesDebug();
		for (auto pair : Instance::world) {
			Instance* child = pair.second;
			if (!child) continue;
			if (!child->isActive || child->omitFromHierarchyRender()) continue;
			if (child->type == InstanceType_Camera) {
				//printf("Rendering debug for camera '%s' (ID %d)\n", child->name.c_str(), child->getId());
				((Camera*)child)->debugRender();
			} else if (child->type == InstanceType_PointLight) {
				//printf("Rendering debug for camera '%s' (ID %d)\n", child->name.c_str(), child->getId());
				((Light*)child)->debugRender();
			}
		}
	}
}

void Scene::setCurrentScene(int scene) {
	if (getInstanceById(scene) == nullptr) {
		printf("Scene::setCurrentScene: Scene with ID %d does not exist.\n", scene);
		return;
	}

	if (getInstanceById(scene)->type != InstanceType_Scene) {
		printf("Scene::setCurrentScene: Instance with ID %d is not a Scene.\n", scene);
		return;
	}

	if (!isIdValid(scene)) {
		printf("Scene::setCurrentScene: Scene with ID %d is not valid.\n", scene);
		return;
	}
	currentScene = scene;
}

Scene* Scene::getCurrentScene() {
	return (Scene*)getInstanceById(currentScene);
}

Camera* Scene::getCamera() {
	if (!isIdValid(currentCamera)) {
		//printf("Scene::getCamera: Current camera ID %d is not valid. Attempting to find a valid camera.\n", currentCamera);
		//currentCamera = getChildIdFromType(InstanceType_Camera);

		currentCamera = -1;
		return nullptr;
	}
	return (Camera*)getInstanceById(currentCamera);
}

Camera* Scene::getCurrentCamera() {
	Scene* s = getCurrentScene();
	if (!s) {
		printf("Scene::getCurrentCamera: No current scene set.\n");
		return nullptr;
	}
	return s->getCamera();
}

int Scene::saveInstanceToFile(FILE* file) {
	int offset = 0;
	offset += Instance::saveInstanceToFile(file);
	offset += fwrite(&currentCamera, sizeof(int), 1, file);
	//offset += fwrite(&hitboxShader, sizeof(int), 1, file);
	offset += fwrite(&startCamera, sizeof(int), 1, file);
	offset += fwrite(&uiRoot, sizeof(int), 1, file);
	offset += fwrite(&renderShader, sizeof(int), 1, file);
	return offset;
}

int Scene::loadInstanceFromFile(void* data, int off) {

	//TODO: hitbox shader should no longer be written
	int o = off;
	o += Instance::loadInstanceFromFile(data, o);
	memcpy(&currentCamera, offset(data, o), sizeof(int));
	o += sizeof(int);
	//memcpy(&hitboxShader, offset(data, o), sizeof(int));
	//o += sizeof(int);
	memcpy(&startCamera, offset(data, o), sizeof(int));
	o += sizeof(int);
	memcpy(&uiRoot, offset(data, o), sizeof(int));
	o += sizeof(int);
	memcpy(&renderShader, offset(data, o), sizeof(int));
	o += sizeof(int);
	return o - off;
}

void Scene::WriteGameFileHeader(FILE* file) {
	// Magic

	// Version string (write terminating NUL so loader can read safely)

	char versionString[128];
	sprintf_s(versionString, sizeof(versionString), "%d.%d.%d", GAME_VERSION_MAJOR, GAME_VERSION_MINOR, GAME_VERSION_PATCH);
	//fwrite(versionString, sizeof(char), strlen(versionString) + 1, file); // include '\0'

	// Number of instances (use int consistently)
	int numInstances = 0;
	for (auto pair : Instance::world) {
		if (!pair.second) continue;
		if (!pair.second->omitFromSave()) {
			numInstances++;
		}
	}

	// Current scene id (guard against null)
	int currentSceneId = -1;
	Scene* cur = Scene::getCurrentScene();
	if (cur) {
		currentSceneId = cur->getId();
	}

	// Total bytes of saved instances (include BOTH tag + numBytes for each saved instance)

	writeTagAndSizeToFile(LOAD_HEADER_TAG, (sizeof(int) * 2) + (strlen(versionString) + 1) * sizeof(char), file); // Write the total size of all instances to the file
	fwrite(&numInstances, sizeof(int), 1, file);
	fwrite(&currentSceneId, sizeof(int), 1, file);
	fwrite(versionString, sizeof(char), strlen(versionString) + 1, file);
	printf("Game file header written: num instances = %d, current scene ID = %d, version = %s\n", numInstances, currentSceneId, versionString);
};

bool saveCompressedFile(FILE* tempSrc, const char* finalSavePath, int uncompressedSize, int level) {
    if (!tempSrc) return false;

    // 1. Open the final destination file in binary write mode
	FILE* dst;
	fopen_s(&dst, finalSavePath, "wb");
    if (!dst) {
        fclose(tempSrc);
        return false;
    }



    // 2. Rewind the source FILE* back to byte 0 so we read everything written to it
    rewind(tempSrc);

	fwrite("GE3X", sizeof(char), 4, dst); // Write magic header)
	fwrite(&uncompressedSize, sizeof(int), 1, dst);
    z_stream strm{};
    if (deflateInit(&strm, level) != Z_OK) {
        fclose(tempSrc);
        fclose(dst);
        return false;
    }

    const size_t CHUNK = 16384; // 16 KB buffer (fast for game saves/assets)
    unsigned char* in = new unsigned char[CHUNK];
    unsigned char* out = new unsigned char[CHUNK];

    int flush;
    bool success = true;

    do {
        strm.avail_in = static_cast<uInt>(fread(in, 1, CHUNK, tempSrc));
        if (ferror(tempSrc)) {
            success = false;
            break;
        }
        flush = feof(tempSrc) ? Z_FINISH : Z_NO_FLUSH;
        strm.next_in = in;

        do {
            strm.avail_out = CHUNK;
            strm.next_out = out;
            deflate(&strm, flush);

            size_t have = CHUNK - strm.avail_out;
            if (fwrite(out, 1, have, dst) != have || ferror(dst)) {
                success = false;
                break;
            }
        } while (strm.avail_out == 0);

        if (!success) break;

    } while (flush != Z_FINISH);

    // 3. Clean up zlib and close both files (tmpfile auto-deletes on fclose)
    deflateEnd(&strm);
    fclose(tempSrc);
    fclose(dst);

	delete[] in;
	delete[] out;
    return success;
}

int Scene::saveSceneToFile(const char* filename) {
	FILE* f_main;
	tmpfile_s(&f_main);

	if (!f_main) {
		printf("Error saving to file: could not open\n");
		return 1;
	}

	WriteGameFileHeader(f_main);


	for (auto pair : Instance::world) {
		if (!pair.second) continue;
			if (pair.second->shouldWriteToFile()) {
				writeTagAndSizeToFile(LOAD_INSTANCE_TAG, pair.second->getNumSaveBytes(), f_main);
				printf("Saving instance ID %d, type %d (%s)\n", pair.second->getId(), pair.second->type, Instance::getInstanceNameFromType(pair.second->type).c_str());
				pair.second->saveInstanceToFile(f_main);
			}
	}

	writeTagAndSizeToFile(LOAD_ASSETPATH_TAG, VirtualFileSystem::getNumGlobalAssetPathsSaveBytes(), f_main);
	VirtualFileSystem::serializeGlobalAssetPaths(f_main);
	for (auto pair : TextGeometry::fontCharacterMaps) {
		if (!pair.second.loaded) continue;
		writeTagAndSizeToFile(LOAD_FONT_TAG, pair.second.getNumSaveBytes(), f_main);
		pair.second.serializeToFile(f_main);
	}

	for (auto pair : Audio::cachedAudioTracks) {
		if (!pair.second.loaded) continue;
		writeTagAndSizeToFile(LOAD_SOUND_TAG, pair.second.getNumSaveBytes(), f_main);
		pair.second.serializeToFile(f_main);
	}
	writeTagAndSizeToFile(LOAD_LIGHTDATA_TAG, Light::getGlobalLightDataSize(), f_main);
	Light::serializeGlobalLightData(f_main);
	writeTagAndSizeToFile(END_SEQUENCE_TAG, 0, f_main);

	int uncompressedSize = ftell(f_main);

	saveCompressedFile(f_main, filename, uncompressedSize, Z_BEST_COMPRESSION);
}


bool Scene::omitFromSave() {
	return isEditorIntrinsic;
}

int Scene::loadSceneFromFile(const char* filename) {


	inst_conv_map instanceIdConversionMap; // Map to store old ID to new ID mapping
	instanceIdConversionMap[-1] = -1; //Ensure that empty ports remain empty.
	FILE* f_main;
	fopen_s(&f_main, VirtualFileSystem::resolveFilePath(filename).c_str(), "rb");

	fseek(f_main, 0, SEEK_END);
    long totalFileSize = ftell(f_main);
    rewind(f_main);

	if (!f_main) {
		printf("Error loading from file: could not open\n");
		return 1;
	}
	int numInstances = 0;

	int totalBytesToRead = LoadGameFileHeader(f_main, &numInstances);
	if (totalBytesToRead < 0) {
		printf("Error loading from file: invalid header\n");
		return 1;
	}
	int compressedSize = totalFileSize - 8; // 4 bytes for "GE3X" + 4 bytes for uncompressed size
	unsigned char* buffer = new unsigned char[totalBytesToRead];
	unsigned char* compressedBuffer = new unsigned char[compressedSize];

	fread(compressedBuffer, sizeof(unsigned char), compressedSize, f_main);

	uncompress(buffer, (uLongf*)&totalBytesToRead, compressedBuffer, compressedSize);
	int o = 0;
	std::set<int> loadedInstanceIds; // To track loaded instance IDs

	printf("Total bytes to read: %d\n", totalBytesToRead);
	while(o < totalBytesToRead) {
		int tag = *(int*)offset(buffer, o);
		o += sizeof(int);
		int numBytes = *(int*)offset(buffer, o);
		o += sizeof(int);
		printf("Tag ID %d (hex: 0x%X), size = %d\n",tag, tag, numBytes);
		
		if (tag == LOAD_INSTANCE_TAG) {
			int type = *(int*)offset(buffer, o);
			o += sizeof(int);

			Instance* inst = newInstanceFromType(type);

			printf("Loading instance type %d, %s\n", type, Instance::getInstanceNameFromType(type).c_str());

			loadedInstanceIds.insert(inst->getId()); // Track the loaded instance ID
			printf("ID=%d, Said %d, Load %d\n", inst->getId(), numBytes, inst->loadInstanceFromFile(buffer, o));
			printf("PID=%d\n", inst->parentId);
			instanceIdConversionMap[inst->savedId] = inst->getId(); // Store the mapping of old ID to new ID

		}
		else if (tag == LOAD_FONT_TAG) {
			Font::deserializeFromFile(buffer, o);
		}
		else if (tag == LOAD_SOUND_TAG) {
			AudioTrack::deserializeFromFile(buffer, o);
		}
		else if (tag == LOAD_LIGHTDATA_TAG) {
			Light::deserializeGlobalLightData(buffer, o);
		}
		else if (tag == END_SEQUENCE_TAG) {
			break;
		}
		else if (tag == LOAD_HEADER_TAG) {
			// Skip the header data
			int o2 = o;
			numInstances = *(int*)offset(buffer, o2); // Skip totalBytes and read numInstances
			o2 += sizeof(int);
			currentScene = *(int*)offset(buffer, o2); // Skip totalBytes and numInstances 
			o2 += sizeof(int);
			std::string versionString((char*)offset(buffer, o2));
		}
		else if (tag == LOAD_ASSETPATH_TAG) {
			VirtualFileSystem::deserializeGlobalAssetPaths(buffer, o);
		}
		else {
			printf("Unknown tag %d encountered while loading scene. Skipping %d bytes.\n", tag, numBytes);
		}

		o += numBytes;
	}


	Scene::setCurrentScene(instanceIdConversionMap[currentScene]);
	Scene* cur = Scene::getCurrentScene();
	//cur->hitboxShader = instanceIdConversionMap[cur->hitboxShader];
	cur->startCamera = instanceIdConversionMap[cur->startCamera];
	cur->uiRoot = instanceIdConversionMap[cur->uiRoot];
	cur->renderShader = instanceIdConversionMap[cur->renderShader];

	if (!isStudio) {
		cur->currentCamera = instanceIdConversionMap[cur->currentCamera];
		printf("Current camera ID updated to %d\n", cur->currentCamera);
	}

	for (int id : loadedInstanceIds) {
		Instance* i = getInstanceById(id);
		if (isInstanceOf(i->type, InstanceType_LuaResource)) continue;
		i->finalizeLoad(&instanceIdConversionMap);
	}

	for (int id : loadedInstanceIds) {
		Instance* i = getInstanceById(id);
		if (!isInstanceOf(i->type, InstanceType_LuaResource)) continue;
		i->finalizeLoad(&instanceIdConversionMap);
	}
	fclose(f_main);
	printf("Finished loading scene from file: %d instances, acurrent scene ID: %d\n", numInstances, Scene::getCurrentScene()->getId());
	return 0;
}

int Scene::LoadGameFileHeader(FILE* f, int* numInstances) {
	int o = 0;

	char header[4];
	fread(header, sizeof(char), 4, f);
	if (strncmp(header, "GE3X", 4) != 0) {
		printf("Error loading from file: invalid header\n");
		return -1;
	}
	int numBytes = 0;
	fread(&numBytes, sizeof(int), 1, f);
	o += 4;

	return numBytes;
}

int Scene::getNumSaveBytes() {
	return (4 * sizeof(int)) +Instance::getNumSaveBytes();
}

Instance* Scene::newInstanceFromType(int type) {
	Instance* inst = nullptr;
	switch (type) {
	case InstanceType_Scene:
		inst = new Scene();
		break;
	case InstanceType_Undefined:
		inst = new Instance();
		break;
	case InstanceType_Base:
		inst = new Instance();
		break;
	case InstanceType_Camera:
		inst = new Camera();
		break;
	case InstanceType_Mesh:
		inst = new Mesh();
		break;
	case InstanceType_Geometry:
		inst = new Geometry();
		break;
	case InstanceType_ProceduralGeometry:
		inst = new ProceduralGeometry();
		break;
	case InstanceType_Material:
		inst = new Material();
		break;
	case InstanceType_LuaResource:
		inst = new LuaResource();
		break;
	case InstanceType_ShaderProgram:
		inst = new ShaderProgram();
		break;
	case InstanceType_ShaderResource:
		inst = new ShaderResource();
		break;
	case InstanceType_ImageResource:
		inst = new ImageResource();
		break;
	case InstanceType_Collision2D:
		inst = new Collision2D();
		break;
	case InstanceType_Collision3D:
		inst = new Collision3D();
		break;
	case InstanceType_TextGeometry:
		inst = new TextGeometry();
		break;
	case InstanceType_UIRootNode:
		inst = new UIRootNode();
		break;
	case InstanceType_Audio:
		inst = new Audio();
		break;
	case InstanceType_Folder:
		inst = new Folder();
		break;
	case InstanceType_IntegerValue:
		inst = new IntegerValue();
		break;
	case InstanceType_FloatValue:
		inst = new FloatValue();
		break;
	case InstanceType_StringValue:
		inst = new StringValue();
		break;
	case InstanceType_BooleanValue:
		inst = new BooleanValue();
		break;
	case InstanceType_Vector3Value:
		inst = new Vector3Value();
		break;
	case InstanceType_InstanceValue:
		inst = new InstanceValue();
		break;
	case InstanceType_PointLight:
		inst = new Light();
		break;
	case InstanceType_Spatial:
		inst = new SpatialInstance();
		break;
	case InstanceType_Resource:
		inst = new Resource();
		break;
	case InstanceType_JSONResource:
		inst = new JSONResource();
		break;
	default:
		debug_log("Error creating new Instance: unknown instance type %d\n", type);
		return nullptr;
	}
			return inst;
}

UIRootNode::UIRootNode() {
	name = "UIRootNode";
	type = InstanceType_UIRootNode;

	camera = -1;
}

void UIRootNode::setCamera(int id) {
	if (!getInstanceById(id)) return;
	if (isInstanceOf(getInstanceById(id)->type, InstanceType_Camera)) {
		camera = id;
	}
}

Camera* UIRootNode::getCamera() {
	return (Camera*)getInstanceById(camera);
}

int UIRootNode::saveInstanceToFile(FILE* file) {
	int offset = Instance::saveInstanceToFile(file);
	offset += fwrite(&camera, sizeof(int), 1, file);
	return offset;
}

int UIRootNode::getNumSaveBytes() {
	return Instance::getNumSaveBytes() + sizeof(int);
}

int UIRootNode::loadInstanceFromFile(void* data, int off) {
	int o = off;
	o += Instance::loadInstanceFromFile(data, o);
	camera = *(int*)offset(data, o);
	o += sizeof(int);

	return o - off;
}

void UIRootNode::finalizeLoad(inst_conv_map* conversionMap) {
	Instance::finalizeLoad(conversionMap);
	if (this->camera != -1) {
		this->camera = conversionMap->at(this->camera);
	}
}

Instance* UIRootNode::clone_this() {
	UIRootNode* c = (UIRootNode*)registerInstance(new UIRootNode(*this), true);
	return c;
}

void Scene::writeTagAndSizeToFile(int tag, int size, FILE* file) {
	fwrite(&tag, sizeof(int), 1, file);
	fwrite(&size, sizeof(int), 1, file);
}