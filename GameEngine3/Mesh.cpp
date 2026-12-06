
#include "Mesh.h"
#include "Light.h"
#include "EngineGUI.h"
std::set<int> Mesh::render_objects;
vec3 Mesh::cameraPosition;

std::unordered_map<int, std::vector<Mesh*>> Mesh::meshDrawCallGroups[];
std::vector<Mesh*> Mesh::meshDrawCallGroupsTransparent[];

const std::string Mesh::renderLayerNames[] = {
	"None",
	"World",
	"UI",
};
const int Mesh::renderLayerEnum[] = {
	eRenderLayer_None,
	eRenderLayer_World,
	eRenderLayer_UI
};
Geometry::Geometry() : Resource() {
	name = "Geometry";
	type = InstanceType_Geometry;
	isGeometryInterleaved = false;
	autoCreateSmoothedNormals = false;

	vaoDirty = true;
	clearBuffers();
	setVBOFlags(false, false, false, false, false);
}

Geometry::~Geometry() {
	//TODO: delete vbos
}

Instance* Geometry::clone_this() {
	Geometry* g = (Geometry*)registerInstance(new Geometry(*this), true);
	g->vao = 0;
	g->clearBuffers();
	memcpy(g->vboFlags, vboFlags, eVBO_MAX);
	for (int i = 0; i < eVBO_Extra; ++i) {
		g->vbos[i].size = vbos[i].size;
		g->vbos[i].target = vbos[i].target;
		g->vbos[i].usage = vbos[i].usage;
		g->vbos[i].element_size = vbos[i].element_size;
		if (vbos[i].data != nullptr) {
			g->vbos[i].data = malloc(vbos[i].size);
			memcpy(g->vbos[i].data, vbos[i].data, vbos[i].size);
		}
	}
	if (ebo.data != nullptr) {
		g->ebo.size = ebo.size;
		g->ebo.target = ebo.target;
		g->ebo.usage = ebo.usage;
		g->ebo.element_size = ebo.element_size;
		g->ebo.data = malloc(ebo.size);
		memcpy(g->ebo.data, ebo.data, ebo.size);
	}

	
	g->vaoDirty = true;
	return g;
}
int Geometry::generateVAO(BufferLayout* layout) {
	autoSearchVBO(); //AutoSearchVBO SHOULD be fine to auto-call because there would be no other way to initialize them...
	ebo.generate();
	for (int i = eVBO_Positions; i < eVBO_MAX; ++i) {
		if (vboFlags[i]) {
			vbos[i].generate();
		}
	}
	vaoDirty = false;
	if (ebo.data == nullptr) {
		return GenVAO(&vao, vbos, nullptr, layout, eVBO_MAX);
	}
	else {
		return GenVAO(&vao, vbos, &ebo, layout, eVBO_MAX);
	}


}

void Geometry::render() {
	if (vao != 0) {
		DrawVAOElements(vao, GL_UNSIGNED_INT, (int)(ebo.size / ebo.element_size));
	}
}

void ProceduralGeometry::render() {
	if (vao != 0) {
		if (drawElements) {
			DrawVAOElements(vao, GL_UNSIGNED_INT, (int)(ebo.size / ebo.element_size));
		} else {
			DrawVAOArrays(vao, 0, (int)vertices.size());
		}
	}
}

void Geometry::setVBOFlags(bool hasPositions, bool hasUV, bool hasNormal, bool hasColor, bool hasExtra) {
	vboFlags[eVBO_Positions] = hasPositions;
	vboFlags[eVBO_UV] = hasUV;
	vboFlags[eVBO_Normal] = hasNormal;
	vboFlags[eVBO_Color] = hasColor;
	vboFlags[eVBO_Extra] = hasExtra;
}

void Geometry::clearBuffers() {
	for (int i = 0; i < eVBO_MAX; ++i) {
		vbos[i].data = nullptr;
		vbos[i].element_size = getSizeOfType(GL_FLOAT);
		vbos[i].target = GL_ARRAY_BUFFER;
		vbos[i].usage = GL_STATIC_DRAW;
		vbos[i].size = 0;
	}

	ebo.element_size = getSizeOfType(GL_UNSIGNED_INT);
	ebo.target = GL_ELEMENT_ARRAY_BUFFER;
	ebo.usage = GL_STATIC_DRAW;
	ebo.data = nullptr;
	ebo.size = 0;
	
	vaoDirty = true;
}
void ProceduralGeometry::clearBuffers() {
	for (int i = 0; i < eVBO_MAX; ++i) {
		vbos[i].data = nullptr;
		vbos[i].element_size = getSizeOfType(GL_FLOAT);
		vbos[i].target = GL_ARRAY_BUFFER;
		vbos[i].usage = bufferUpdateMode;
		vbos[i].size = 0;
	}

	ebo.element_size = getSizeOfType(GL_UNSIGNED_INT);
	ebo.target = GL_ELEMENT_ARRAY_BUFFER;
	ebo.usage = bufferUpdateMode;
	ebo.data = nullptr;
	ebo.size = 0;

	vaoDirty = true;
}
Mesh::Mesh() : SpatialInstance() {
	
	type = InstanceType_Mesh;
	name = "Mesh";
	geometry = -1;
	material = -1;
	visible = true;

	VAODirty = true;
	render_objects.insert(getId());

	cull = true;
	isFramebuffer = false;

	renderLayer = eRenderLayer_World;
}

void Mesh::setPosition(vec3 pos) {
	transform.setPosition(pos);
}

void Mesh::setRotation(vec3 rot) {
	transform.setRotation(Quaternion::fromEulerYXZ(rot.X, rot.Y, rot.Z));
}

void Mesh::setScale(vec3 scl) {
	transform.setScale(scl);
}


void Mesh::render(Camera* camera, bool transparent, int renderLayerTarget) {
	

	if (!isActive) return;
	if (renderLayer != renderLayerTarget) return;
	if (!visible) return;
	if (!isIdValid(geometry)) {
		//printf("Finding geometry\n");
		geometry = getChildIdFromType(InstanceType_Geometry);
	}
	if (!isIdValid(geometry)) {
		//printf("Finding procedural geometry\n");
		geometry = getChildIdFromType(InstanceType_ProceduralGeometry);
	}
	if (geometry == -1) {
		debug_log("Abort rendering of '%s' - has no geometry bound.\n", name.c_str());
		return;
	}

	if (camera == nullptr && !isEditorIntrinsic) {
		debug_log("Abort rendering of '%s' - has no camera attached.\n", name.c_str());
		return;
	}
	ShaderProgram* program = nullptr;
	if (prepareMaterial(&program, camera) != 0) {
		return;
	}

	
	Geometry* g = (Geometry*)getInstanceById(geometry);
	if (!g) return;
	if (!isInstanceOf(g->type, InstanceType_Geometry)) return;
	if (g->vao == 0 || VAODirty || g->vaoDirty) {
		g->generateVAO(&program->layout);
		VAODirty = false;
	}
	
	if (isFramebuffer) {
		setupRenderSettings(false, false);
		//Do not write me do depth if I am the render quad!
		glDepthMask(GL_FALSE);
		glDisable(GL_DEPTH_TEST);

		if (camera) program->setCameraUniforms(camera);
		program->setUniform1i("IsPostProcessShader", 1);
	}
	else {
		setupRenderSettings(transparent, cull);
		program->setUniform1i("IsPostProcessShader", 0);
	}
	program->setUniform1i("int_InstanceID", getId());
	bool isHovered = EngineGUI::hoveredInstanceIdWorld == getId();
	program->setUniform1i("IsHovered", isHovered ? 1 : 0);
	bool isSelected = EngineGUI::isInstanceSelected(getId());
	program->setUniform1i("IsSelected", isSelected ? 1 : 0);

	program->setUniform3f("ObjectScale", getWorldScale());
	program->setUniformSMat(program->shaderUniformNames[eSUniform_ModelTransformMatrix], getWorldTransform(), GL_TRUE, 4);
	g->render();
	
}

void Geometry::autoSearchVBO() {
	for (int i = 0; i < eVBO_MAX; ++i) {
		vboFlags[i] = (vbos[i].data != nullptr);
	}
}

void Geometry::loadFromFile(std::string filepath, int meshID, int ImporterFlags) {
	Assimp::Importer importer;
	filePath = filepath;
	int smoothNormals = 0;
	if (autoCreateSmoothedNormals) {
		smoothNormals = aiProcess_GenSmoothNormals | aiProcess_ForceGenNormals;
	}
	const aiScene* scene = importer.ReadFile(VirtualFileSystem::resolveFilePath(filepath), ImporterFlags | smoothNormals);
	if (!scene || scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE || !scene->mRootNode) {
		std::cout << "ERROR::ASSIMP::" << importer.GetErrorString() << std::endl;
		return;
	}

	if (meshID < 0 || meshID >= scene->mNumMeshes) meshID = 0;

	loadFromAssimpMesh(scene->mMeshes[meshID]);
}

void Geometry::loadFromFile(std::string filepath, std::string meshName, int ImporterFlags) {
	Assimp::Importer importer;
	filePath = filepath;
	int smoothNormals = 0;
	if (autoCreateSmoothedNormals) {
		smoothNormals = aiProcess_GenSmoothNormals | aiProcess_ForceGenNormals;
	}
	const aiScene* scene = importer.ReadFile(VirtualFileSystem::resolveFilePath(filepath), ImporterFlags | smoothNormals);
	if (!scene || scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE || !scene->mRootNode) {
		std::cout << "ERROR::ASSIMP::" << importer.GetErrorString() << std::endl;
		return;
	}
	int meshID = -1;
	for (int i = 0; i < scene->mNumMeshes; ++i) {


		if (strcmp(meshName.c_str(), scene->mMeshes[i]->mName.C_Str()) == 0) {
			meshID = i;
			break;
		}
	}

	if (meshID < 0 || meshID >= scene->mNumMeshes) meshID = 0;
	loadFromAssimpMesh(scene->mMeshes[meshID]);
}


void Geometry::loadFromAssimpMesh(aiMesh* mesh) {
	

	if (!mesh) return;
	int sizePos = mesh->mNumVertices * 3;
	int sizeUV = mesh->mNumVertices * 2;
	int sizeNormal = mesh->mNumVertices * 3;
	int sizeColor = mesh->mNumVertices * 3;
	int sizeIndices = mesh->mNumFaces * 3;


	aiAABB boundingBox = mesh->mAABB;
	boundingBoxMin = vec3(boundingBox.mMin.x, boundingBox.mMin.y, boundingBox.mMin.z);
	boundingBoxMax = vec3(boundingBox.mMax.x, boundingBox.mMax.y, boundingBox.mMax.z);
	clearBuffers();
	//TODO: add interleaved load capabilties
	if (mesh->HasPositions()) {
		vbos[eVBO_Positions].data = malloc(sizePos * sizeof(float));
		vbos[eVBO_Positions].calcSize(sizePos);
		memcpy(vbos[eVBO_Positions].data, mesh->mVertices, vbos[eVBO_Positions].size);
	}
	//Automatically use the 1st texture set
	if (mesh->HasTextureCoords(0)) {
		vbos[eVBO_UV].data = malloc(sizeUV * sizeof(float));
		vbos[eVBO_UV].calcSize(sizeUV);
		
		float* float_data = (float*)vbos[eVBO_UV].data;
		for (int i = 0; i < mesh->mNumVertices; ++i) {
			float_data[(i * 2) + 0] = mesh->mTextureCoords[0][i].x;
			float_data[(i * 2) + 1] = mesh->mTextureCoords[0][i].y;
		}
	}
	if (mesh->HasNormals()) {
		vbos[eVBO_Normal].data = malloc(sizeNormal * sizeof(float));
		vbos[eVBO_Normal].calcSize(sizeNormal);
		memcpy(vbos[eVBO_Normal].data, mesh->mNormals, vbos[eVBO_Normal].size);
	}
	if (mesh->HasVertexColors(0)) {
		vbos[eVBO_Color].data = malloc(sizeColor * sizeof(float));
		vbos[eVBO_Color].calcSize(sizeColor);
		memcpy(vbos[eVBO_Color].data, mesh->mColors[0], vbos[eVBO_Color].size);
	}

	if (mesh->HasFaces()) {
		ebo.data = malloc(sizeIndices * sizeof(unsigned int));
		ebo.calcSize(sizeIndices);


		unsigned int* int_data = (unsigned int*)ebo.data;
		for (int i = 0; i < mesh->mNumFaces; ++i) {
			int_data[(i * 3) + 0] = mesh->mFaces[i].mIndices[0];
			int_data[(i * 3) + 1] = mesh->mFaces[i].mIndices[1];
			int_data[(i * 3) + 2] = mesh->mFaces[i].mIndices[2];
		}
	}

	if (mesh->HasTangentsAndBitangents()) {
		//TODO: add support for tangents/bitangents in the import in the extra VBO
	}
	/*
	TODO: Actually expand these dynamically to fit any extra UV / Color data in the mesh file.
	Gives more creative freedom to developers in shaders
	*/

	vaoDirty = true;
	updateBuffers();
	autoSearchVBO();
}
int Geometry::saveInstanceToFile(FILE* file) {
	int offset = 0;
	offset += Resource::saveInstanceToFile(file);
	offset += fwrite(&isGeometryInterleaved, sizeof(bool), 1, file);
	offset += fwrite(&vboFlags, sizeof(bool), eVBO_MAX, file);
	offset += fwrite(&autoCreateSmoothedNormals, sizeof(bool), 1, file);
	return offset;
}

int Geometry::loadInstanceFromFile(void* data, int off) {
	int o = off;
	o += Resource::loadInstanceFromFile(data, o);
	memcpy(&isGeometryInterleaved, offset(data, o), sizeof(bool));
	o += sizeof(bool);
	memcpy(&vboFlags, offset(data, o), sizeof(bool) * eVBO_MAX);
	o += sizeof(bool) * eVBO_MAX;
	memcpy(&autoCreateSmoothedNormals, offset(data, o), sizeof(bool));
	o += sizeof(bool);
	//TODO: store/load importer flags/mesh ID but for now just use the defaults
	return o - off;
}

void Geometry::finalizeLoad(inst_conv_map* conversionMap) {
	Resource::finalizeLoad(conversionMap);

	if (filePath.length() > 0) {
		loadFromFile(filePath);
	}
}

int Mesh::distanceQsortCompareFunction(const void* a, const void* b) {
	//a, b = Mesh**
	Mesh* MeshA = *(Mesh**)a;
	Mesh* MeshB = *(Mesh**)b;

	float distanceA = (Mesh::cameraPosition - MeshA->getWorldPosition()).gmag();
	float distanceB = (Mesh::cameraPosition - MeshB->getWorldPosition()).gmag();

	if (distanceA > distanceB) return -1;
	if (distanceA < distanceB) return 1;
	return 0;


}

void Mesh::setMeshDrawCallGroups() {

	//Optimization; pre-gather the draw calls before rendering so we dont check each for multiple render passes.

	/*
	TODO: remove material grouping for transparent objects (a closer object may be occluded if their material is iterated later than a further object)

	Reserve material grouping for opaque objects only, and leave transparent objects to be sorted in a single vector;
	*/
	for (int i = 0; i < eRenderGroup_MAX; ++i) {
		meshDrawCallGroups[i].clear();
		meshDrawCallGroups[i].reserve(render_objects.size());
	}

	for (int i = 0; i < eRenderTransparentGroup_MAX; ++i) {
		meshDrawCallGroupsTransparent[i].clear();
		meshDrawCallGroupsTransparent[i].reserve(render_objects.size());
	}
	for (int id : render_objects) {
		Mesh* m = (Mesh*)getInstanceById(id);
		if (!m) continue;
		if (!isInstanceOf(m->type, InstanceType_Mesh)) continue;
		Material* material = (Material*)getInstanceById(m->material);
		if (material && !m->isEditorIntrinsic) {
			bool materialTransparent = material->isTransparentMaterial();
			if (m->renderLayer == eRenderLayer_World) {
				if (!materialTransparent && material->isLit) {
					meshDrawCallGroups[eRenderGroup_Core][material->getId()].push_back(m);
				}
				else if (!materialTransparent && !material->isLit) {
					meshDrawCallGroups[eRenderGroup_Custom][material->getId()].push_back(m);
				}
				else if (materialTransparent) {
					meshDrawCallGroupsTransparent[eRenderTransparentGroup_Core].push_back(m);
				}
			} else if (m->renderLayer == eRenderLayer_UI) {
				meshDrawCallGroupsTransparent[eRenderTransparentGroup_UI].push_back(m);
			}
		}
	}




}

void Mesh::sortMeshesByDistance(int drawCallGroup, vec3 camera) {
	Mesh::cameraPosition = camera;
	std::qsort(meshDrawCallGroupsTransparent[drawCallGroup].data(), meshDrawCallGroupsTransparent[drawCallGroup].size(), sizeof(Mesh*), Mesh::distanceQsortCompareFunction);
}
void Mesh::renderAllMeshes(Camera* camera, Camera* ui, int passNum) {
	if (!camera)  {
		debug_log("No camera provided for rendering meshes. Aborting render.\n");
		return;
	}

	if (passNum == 0) {
		for (auto pair : meshDrawCallGroups[eRenderGroup_Core]) {
			Material* mat = (Material*)getInstanceById(pair.first);
			
			mat->applyMaterial();
			mat->getShader()->setCameraUniforms(camera);

			for (Mesh* m : pair.second) {
					m->render(camera);
			}
		}
	}
	if (passNum == 1) {

		for (auto pair : meshDrawCallGroups[eRenderGroup_Custom]) {
			Material* mat = (Material*)getInstanceById(pair.first);
			
			mat->applyMaterial();
			mat->getShader()->setCameraUniforms(camera);

			for (Mesh* m : pair.second) {
					m->render(camera);
			}
		}

		sortMeshesByDistance(eRenderTransparentGroup_Core, camera->getWorldPosition());

		for (Mesh* m : meshDrawCallGroupsTransparent[eRenderTransparentGroup_Core]) {
			Material* mat = (Material*)getInstanceById(m->material);
			m->render(camera, true);
		}
	}

	if (passNum == 2 && ui) {
		sortMeshesByDistance(eRenderTransparentGroup_UI, camera->getWorldPosition());
		for (Mesh* m : meshDrawCallGroupsTransparent[eRenderTransparentGroup_UI]) {
			Material* mat = (Material*)getInstanceById(m->material);
			m->render(camera, true, eRenderLayer_UI);
		}
	}
}

int Geometry::getNumSaveBytes() {
	return Resource::getNumSaveBytes() + (sizeof(bool) * (eVBO_MAX + 2));
}

int Mesh::getNumSaveBytes() {
	return SpatialInstance::getNumSaveBytes() + (3 * sizeof(int)) + (2 * sizeof(bool));
}

int Mesh::destroy() {
	return Instance::destroy();
}

Instance* Mesh::clone_this() {
	Mesh* i = (Mesh*)registerInstance(new Mesh(*this), true);
	return i;
}

int Mesh::saveInstanceToFile(FILE* file) {
	int offset = 0;
	offset += SpatialInstance::saveInstanceToFile(file);
	offset += fwrite(&geometry, sizeof(int), 1, file);
	offset += fwrite(&material, sizeof(int), 1, file);
	offset += fwrite(&visible, sizeof(bool), 1, file);
	offset += fwrite(&cull, sizeof(bool), 1, file);
	offset += fwrite(&renderLayer, sizeof(int), 1, file);
	return offset;
}

int Mesh::loadInstanceFromFile(void* data, int off) {

	int o = off;
	o += SpatialInstance::loadInstanceFromFile(data, o);
	geometry = *(int*)offset(data, o);
	o += sizeof(int);
	material = *(int*)offset(data, o);
	o += sizeof(int);
	visible = *(bool*)offset(data, o);
	o += sizeof(bool);
	cull = *(bool*)offset(data, o);
	o += sizeof(bool);
	renderLayer = *(int*)offset(data, o);
	o += sizeof(int);
	debug_log("Loaded geometry ID: %d, material ID: %d, visible: %d\n", geometry, material, visible);
	return o - off;
}

void Mesh::finalizeLoad(inst_conv_map* conversionMap) {

	SpatialInstance::finalizeLoad(conversionMap);
	debug_log("Finalizing load of Mesh '%s' (ID: %d) with geometry ID: %d, material ID: %d\n", name.c_str(), instanceId, geometry, material);
	if (conversionMap->find(geometry) != conversionMap->end()) {
		geometry = conversionMap->at(geometry);
		debug_log("Converted geometry ID to: %d\n", geometry);
	}
	if (conversionMap->find(material) != conversionMap->end()) {
		material = conversionMap->at(material);
		debug_log("Converted material ID to: %d\n", material);
	}
}
ProceduralGeometry::ProceduralGeometry() : Geometry() {
	name = "ProceduralGeometry";
	type = InstanceType_ProceduralGeometry;
	numExtraFloats = 0;
	bufferUpdateMode = GL_DYNAMIC_DRAW;
	isGeometryInterleaved = false;
}

ProceduralGeometry::~ProceduralGeometry() {
	clearData();
}

ProceduralVertex::ProceduralVertex(vec3 position, vec3 normal, vec2 uv, vec3 color) {
	this->position = position;
	this->normal = normal;
	this->uv = uv;
	this->color = color;
}
void ProceduralGeometry::addVertex(ProceduralVertex vertex) {
	vertices.push_back(vertex);
	if (numExtraFloats > 0) {
		extraFloatData.push_back((float*)malloc(numExtraFloats * sizeof(float)));
	}
	buffersDirty = true;
}

void ProceduralGeometry::addTriangle(unsigned int a, unsigned int b, unsigned int c) {
	indices.push_back(a);
	indices.push_back(b);
	indices.push_back(c);
	buffersDirty = true;
}
void ProceduralGeometry::clearData(bool onlyFloats) {
	buffersDirty = true;
	for (float* data : extraFloatData) {
		free(data);
	}
	extraFloatData.clear();
	if (onlyFloats) return;
	vertices.clear();
	indices.clear();
}

void ProceduralGeometry::setVertexPosition(int index, vec3 position) {
	if (index < 0 || index >= vertices.size()) return;
	vertices[index].position = position;

	if (!isBuffersDirty()) {
		float* Data = (float*)vbos[eVBO_Positions].data;
		Data[index * 3 + 0] = position.X;
		Data[index * 3 + 1] = position.Y;
		Data[index * 3 + 2] = position.Z;
		
		printf("Updating vertex %d position to (%f, %f, %f)\n", index, position.X, position.Y, position.Z);
		vbos[eVBO_Positions].setDataSub(index * 3 * sizeof(float), 3 * sizeof(float), &Data[index * 3]);
	}
	else {
		printf("Buffers are dirty, not updating vertex %d position to (%f, %f, %f)\n", index, position.X, position.Y, position.Z);

	}
	//buffersDirty = true;
}

void ProceduralGeometry::setVertexNormal(int index, vec3 normal) {
	if (index < 0 || index >= vertices.size()) return;
	vertices[index].normal = normal;

	if (!isBuffersDirty()) {
	float* Data = (float*)vbos[eVBO_Normal].data;
	Data[index * 3 + 0] = normal.X;
	Data[index * 3 + 1] = normal.Y;
	Data[index * 3 + 2] = normal.Z;

	vbos[eVBO_Normal].setDataSub(index * 3 * sizeof(float), 3 * sizeof(float), &Data[index * 3]);
	}
	//buffersDirty = true;
}

void ProceduralGeometry::setVertexUV(int index, vec2 uv) {
	if (index < 0 || index >= vertices.size()) return;
	vertices[index].uv = uv;
	
	/*
	Dont update the buffers if they are dirty, as that means there is a possibility that
	the data for this vertex does not exist yet in the VBO
	*/
	if (!isBuffersDirty()) {
		float* Data = (float*)vbos[eVBO_UV].data;
		Data[index * 2 + 0] = uv.X;
		Data[index * 2 + 1] = uv.Y;

		vbos[eVBO_UV].setDataSub(index * 2 * sizeof(float), 2 * sizeof(float), &Data[index * 2]);
	}
	//buffersDirty = true;
}

void ProceduralGeometry::setVertexColor(int index, vec3 color) {
	if (index < 0 || index >= vertices.size()) return;
	vertices[index].color = color;
	/*
	Dont update the buffers if they are dirty, as that means there is a possibility that
	the data for this vertex does not exist yet in the VBO
	*/
	if (!isBuffersDirty()) {
		float* Data = (float*)vbos[eVBO_Color].data;
		Data[index * 3 + 0] = color.X;
		Data[index * 3 + 1] = color.Y;
		Data[index * 3 + 2] = color.Z;
	
		vbos[eVBO_Color].setDataSub(index * 3 * sizeof(float), 3 * sizeof(float), &Data[index * 3]);
	}
	//buffersDirty = true;
}

void ProceduralGeometry::setVertexExtraFloatData(int index, float* data) {
	if (index < 0 || index >= vertices.size()) return;
	if (numExtraFloats <= 0) return;
	memcpy(extraFloatData[index], data, numExtraFloats * sizeof(float));

	if (!isBuffersDirty()) {
		//Update the VBO with the new data
		float* Data = (float*)vbos[eVBO_Extra].data;
		memcpy(Data + (index * numExtraFloats), data, numExtraFloats * sizeof(float));

		vbos[eVBO_Extra].setDataSub(index * numExtraFloats * sizeof(float), numExtraFloats * sizeof(float), &Data[index * numExtraFloats]);
	}
	//buffersDirty = true;
}

bool ProceduralGeometry::isBuffersDirty() {
	return buffersDirty;
}

bool ProceduralGeometry::isEmpty() {
	return vertices.empty() || (drawElements && indices.empty());
}

void ProceduralGeometry::generateBuffers() {

	if (!isBuffersDirty()) return;
	if (isEmpty()) return;
	//Generate VBOs

	clearBuffers(); 

	if (isGeometryInterleaved) {

	}
	else {
		vbos[eVBO_Positions].data = malloc(vertices.size() * 3 * sizeof(float));
		vbos[eVBO_Positions].calcSize(vertices.size() * 3);
		float* posData = (float*)vbos[eVBO_Positions].data;
		for (size_t i = 0; i < vertices.size(); ++i) {
			printf("Setting vertex %zu position: (%f, %f, %f)\n", i, vertices[i].position.X, vertices[i].position.Y, vertices[i].position.Z);
			posData[i * 3 + 0] = vertices[i].position.X;
			posData[i * 3 + 1] = vertices[i].position.Y;
			posData[i * 3 + 2] = vertices[i].position.Z;
		}
		vbos[eVBO_Normal].data = malloc(vertices.size() * 3 * sizeof(float));
		vbos[eVBO_Normal].calcSize(vertices.size() * 3);
		float* normData = (float*)vbos[eVBO_Normal].data;
		for (size_t i = 0; i < vertices.size(); ++i) {
			normData[i * 3 + 0] = vertices[i].normal.X;
			normData[i * 3 + 1] = vertices[i].normal.Y;
			normData[i * 3 + 2] = vertices[i].normal.Z;
		}
		vbos[eVBO_UV].data = malloc(vertices.size() * 2 * sizeof(float));
		vbos[eVBO_UV].calcSize(vertices.size() * 2);
		float* uvData = (float*)vbos[eVBO_UV].data;
		for (size_t i = 0; i < vertices.size(); ++i) {
			uvData[i * 2 + 0] = vertices[i].uv.X;
			uvData[i * 2 + 1] = vertices[i].uv.Y;
		}
		vbos[eVBO_Color].data = malloc(vertices.size() * 3 * sizeof(float));
		vbos[eVBO_Color].calcSize(vertices.size() * 3);
		float* colorData = (float*)vbos[eVBO_Color].data;
		for (size_t i = 0; i < vertices.size(); ++i) {
			colorData[i * 3 + 0] = vertices[i].color.X;
			colorData[i * 3 + 1] = vertices[i].color.Y;
			colorData[i * 3 + 2] = vertices[i].color.Z;
		}

		for (size_t i = 0; i < extraFloatData.size(); ++i) {
			vbos[eVBO_Extra].data = malloc(vertices.size() * numExtraFloats * sizeof(float));
			vbos[eVBO_Extra].calcSize(vertices.size() * numExtraFloats);
			float* extraData = (float*)vbos[eVBO_Extra].data;
			memcpy(extraData + (i * numExtraFloats), extraFloatData[i], numExtraFloats * sizeof(float));
		}

		//Generate EBO

		if (drawElements && !indices.empty()) {
			ebo.data = malloc(indices.size() * sizeof(unsigned int));
			ebo.calcSize(indices.size());
			memcpy(ebo.data, indices.data(), ebo.size);
		}
	}
	
	ebo.generate();
	for (int i = eVBO_Positions; i < eVBO_MAX; ++i) {
		if (vboFlags[i]) {
			vbos[i].generate();
		}
	}

	updateBuffers();
	buffersDirty = false;
}

void ProceduralGeometry::setNumExtraFloats(int num) {
	if (num < 0 or num >= MAX_EXTRA_FLOATS) return;
	numExtraFloats = num;
}
void Geometry::updateBuffers() {
	for (int i = 0; i < eVBO_MAX; ++i) {
		if (vbos[i].id == 0) {
			vbos[i].generate();
			continue;
		}
		vbos[i].update();
	}
	ebo.update();
}
Instance* ProceduralGeometry::clone_this() {
	ProceduralGeometry* g = (ProceduralGeometry*)registerInstance(new ProceduralGeometry(*this), true);
	g->vao = 0;
	g->clearBuffers();
	g->clearData(true);
	g->vertices = vertices;
	g->setNumExtraFloats(numExtraFloats);
	g->indices = indices;
	memcpy(g->vboFlags, vboFlags, eVBO_MAX);
	for (int i = 0; i < eVBO_Extra; ++i) {
		g->vbos[i].size = vbos[i].size;
		g->vbos[i].target = vbos[i].target;
		g->vbos[i].usage = vbos[i].usage;
		g->vbos[i].element_size = vbos[i].element_size;
		if (vbos[i].data != nullptr) {
			g->vbos[i].data = malloc(vbos[i].size);
			memcpy(g->vbos[i].data, vbos[i].data, vbos[i].size);
		}
	}
	if (ebo.data != nullptr) {
		g->ebo.size = ebo.size;
		g->ebo.target = ebo.target;
		g->ebo.usage = ebo.usage;
		g->ebo.element_size = ebo.element_size;
		g->ebo.data = malloc(ebo.size);
		memcpy(g->ebo.data, ebo.data, ebo.size);
	}
	return g;
}

int ProceduralGeometry::generateVAO(BufferLayout* bufferLayout) {
	//printf("Generating VAO for ProceduralGeometry '%s' with %zu vertices and %zu indices.\n", name.c_str(), vertices.size(), indices.size());
	generateBuffers();
	return Geometry::generateVAO(bufferLayout);
}

int ProceduralGeometry::saveInstanceToFile(FILE* file) {
	int offset = 0;
	offset += Geometry::saveInstanceToFile(file);
	offset += fwrite(&numExtraFloats, sizeof(int), 1, file);
	offset += fwrite(&drawElements, sizeof(bool), 1, file);
	offset += fwrite(&bufferUpdateMode, sizeof(GLenum), 1, file);
	int numVertices = vertices.size();
	offset += fwrite(&numVertices, sizeof(int), 1, file);
	offset += fwrite(&vertices, sizeof(ProceduralVertex), vertices.size(), file);
	int numIndices = indices.size();
	offset += fwrite(&numIndices, sizeof(int), 1, file);
	offset += fwrite(&indices, sizeof(int), indices.size(), file);
	for (float* data : extraFloatData) {
		offset += fwrite(data, sizeof(float), numExtraFloats, file);
	}
	return offset;
}

int ProceduralGeometry::loadInstanceFromFile(void* data, int off) {
	int o = off;
	o += Geometry::loadInstanceFromFile(data, o);
	memcpy(&numExtraFloats, offset(data, o), sizeof(int));
	o += sizeof(int);
	memcpy(&drawElements, offset(data, o), sizeof(bool));
	o += sizeof(bool);
	memcpy(&bufferUpdateMode, offset(data, o), sizeof(GLenum));
	o += sizeof(GLenum);
	int numVertices = *(int*)offset(data, o);
	o += sizeof(int);
	vertices.resize(100);
	//memcpy(vertices.data(), offset(data, o), sizeof(ProceduralVertex) * numVertices);
	o += sizeof(ProceduralVertex) * numVertices;
	int numIndices = *(int*)offset(data, o);
	o += sizeof(int);
	//indices.resize(numIndices);
	//memcpy(indices.data(), offset(data, o), sizeof(int) * numIndices);
	o += sizeof(int) * numIndices;
	extraFloatData.resize(vertices.size());
	for (size_t i = 0; i < vertices.size(); ++i) {
		extraFloatData[i] = (float*)malloc(numExtraFloats * sizeof(float));
		memcpy(extraFloatData[i], (char*)offset(data, o), sizeof(float) * numExtraFloats);
		o += sizeof(float) * numExtraFloats;
	}
	return o - off;
}

int ProceduralGeometry::getNumSaveBytes() {
	int size = Geometry::getNumSaveBytes();
	size += sizeof(int) + sizeof(int);
	size += sizeof(int) + sizeof(bool) + sizeof(GLenum);
	size += sizeof(ProceduralVertex) * vertices.size();
	size += sizeof(int) * indices.size();
	size += sizeof(float) * numExtraFloats * vertices.size();
	return size;
}

void Mesh::setupRenderSettings(bool transparent, bool backfaceCulling) {
	glEnable(GL_DEPTH_TEST);
	glDepthFunc(GL_LEQUAL);
	if (backfaceCulling) {
		glEnable(GL_CULL_FACE);
		glCullFace(GL_BACK);
	}
	else {
		glDisable(GL_CULL_FACE);
	}

	if (transparent) {
		glEnable(GL_BLEND);
		glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
		glDepthMask(GL_FALSE);
	}
	else {
		glDisable(GL_BLEND);
		glDepthMask(GL_TRUE);
	}

	if (renderLayer == eRenderLayer_UI || isEditorIntrinsic) {
		glDisable(GL_DEPTH_TEST);
		glDepthMask(GL_FALSE);
		glDisable(GL_CULL_FACE);
	}
}

int Mesh::prepareMaterial(ShaderProgram** shaderOut, Camera* camera) {
	Instance* m = getInstanceById(material);
	if (!m) {
		debug_log("No valid shader or material for '%s'. Aborting render.\n", name.c_str());
		return -1;
	}
	if (!isInstanceOf(m->type, InstanceType_Material)) {
		debug_log("Instance referenced as material/shader is not valid. Aborting render (type = %d).\n", m->type);
		return -1;
	}
	ShaderProgram* program = nullptr;
	if (isInstanceOf(m->type, InstanceType_Material)) {
		Material* mat = (Material*)m;
		program = mat->getShader();

		if (isEditorIntrinsic || mat->isTransparentMaterial()) { 
			mat->applyMaterial();
			if (camera) program->setCameraUniforms(camera);
		};
	}

	*shaderOut = program;
	if (!program) {
		return -1;
	}
	return 0;
}


void Mesh::makeActive() {
	render_objects.insert(getId());
	SpatialInstance::makeActive();
}

void Mesh::makeInactive() {
	render_objects.erase(getId());
	SpatialInstance::makeInactive();
}

vec3 Mesh::getHalfExtents() {


	if (getInstanceById(geometry)) {
		Geometry* g = (Geometry*)getInstanceById(geometry);
		if (g) {
			return (g->boundingBoxMax - g->boundingBoxMin) * 0.5f;
		}
	}
	return vec3(0.5f, 0.5f, 0.5f);
}