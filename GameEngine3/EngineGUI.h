#pragma once

#include <IMGUI/imgui.h>
#include <IMGUI/imgui_impl_glfw.h>
#include <IMGUI/imgui_impl_opengl3.h>
#include <IMGUI/imgui_stdlib.h>
#include "Graphics/Graphics.h"
#include "GameInstance.h"
#include <PUGIXML/pugixml.hpp>
#include "JSONResource.h"
#include "SpatialInstance.h"
class EngineGUI {
	

	static float& axisRef(vec3& v, int axis) {
		return axis == eAxis_X ? v.X : (axis == eAxis_Y ? v.Y : v.Z);
	}
	static pugi::xml_document tooltipsXML;
	static bool wasXMLSuccessful;
	static const int EDITOR_ADD_INSTANCE[20];
	static void DrawInspectorPanel(Instance* inst);
	static std::string selectedInstanceHash;
	static std::vector<std::string> tooltipStrings;
	static int selectedInstanceId;
	//The instance selected by the other instance
	static int eyeDropperReason;
	//Some (most) eye droppers will only allow instances of a specific type (e.g. Material only allows ShaderProgram for shader port)
	static int eyeDropperSpecificType;
	//The instance calling for the eye drop
	static int eyeDropperToUpdateId;
	static int instanceAddParentId;
	//Whether we cancel the eye dropper or remove the reference;
	static char search[128];
	static bool isModalAddInstanceOpen;


	static float getDragDistanceAlongWorldAxis(vec3, vec3);
	static int maxSamplesAudioPlayback;
	static int currentSamplesAudioPlayback;
	static const std::string placeholderNoInstance;
	static bool hasEyeDropCompleted(int id, int reason = 0);
	static std::string* placeholderName(Instance* inst);
	static std::string* placeholderName(int id);
	static Instance* newInstanceFromType(int type, int p = -1);
	static std::string getTooltipString(int type);
	static void renderTooltipForItem(int tooltipType);
	static int currentSelectionDropdown;
	static int currentSelectionDropdown2;
	static int DrawDropdown(std::string name, std::string options[], int numChoices = 0, int* selection = &currentSelectionDropdown);
public:
	static int eyeDropperId;
	static bool fullyCancelEyeDropper;
	static bool isInEyeDropperMode;
	static void startEyeDropper(int id, int reason = 0, bool fullyCancel = true);
	static void endEyeDropper(int* port);
	static bool isEyeDropperValidAndOfType(int type = Instance::InstanceType_Base);
	static bool isEyeDropping();
	static bool isInspectorFocused;
	static bool isHierarchyFocused;
	static bool newInstanceSelected;
	static void InitializeEngineGUI();
	static void DrawAddInstanceModalNode();
	static void DrawHierarchyNode(Instance* inst);
	static void DrawInspectorNode();
	static void DrawRightClickVoidContextMenuNode();

	static void OpenAddInstanceModal(int p = -1);

	static float getHalfExtentForSelectedInstance(Instance* si, int axis);



	enum GizmoType {
		GizmoType_Translate = 0,
		GizmoType_Rotate,
		GizmoType_Scale,
		GizmoType_MAX
	};


	//What mesh the instance is currently hovering over (for gizmo)
	static int hoveredInstanceIdWorld;
	static const std::string gizmoTypeNames[GizmoType_MAX];
	static int axisSelected;
	static bool isGizmoActive;
	static int gizmoType;
	static vec3 mouseRayDirection;
	static vec3 originalObjectTransform;
	static Quaternion originalObjectRotation;
	static vec3 originalObjectAxis;

	static Quaternion gizmoParentRotation;  // P
	static Quaternion gizmoStartWorldRot;   // W0
	static vec3 newTransform;
	static vec3 gizmoStartScale;

	static int gizmoScaleSign;
	static vec3 gizmoFixedPoint;
	static float gizmoStartSize;
	static float gizmoStartGrab;

	static float kScaleHalfExtent;
	static float kMinScaleSize;
	static void updateGizmoObjectScale();
	static float gizmoAxisOffset;

	static bool isGizmoRender; //Whether the gizmo is on the screen;
	static void calculateMouseRayDirection();

	static void DrawGizmo();
	static void DrawScaleGizmo(Instance* si);
	static void selectInstance(Instance* inst);
	static void updateSelectedInstanceHash();

	//Short hand for converting rotation to radians;
	static bool DrawRotationFloat3(vec3* edit);
	static bool DrawRotationFloat3(Quaternion* edit);
	static bool DrawEyeDropper(std::string text, Instance* inst, int id, int reason = 0, int toolTip = -1, int specificType = -1);

	static void setAxisMovementMode(bool isMoving);

	static float getMoveDistanceAlongAxis();
	static float getRotateDistanceAlongAxis();

	static void updateGizmoObjectRotate();
	static void updateGizmoObjectTranslate();

	static void updateGizmoObject();

	static bool isEditorConsumeKeyInput(int key, int scancode, int action, int mods);

	static JSONObject editorSettings;

	//false = load, true = save
	static void EditorSettingsAction(bool save = false);

	static void DrawTransformGroup(Transform* transform, bool allowPosition = true, bool allowRotation = true, bool allowScale = true);

	static GLuint getMouseStencilGizmoID();

	static bool isInstanceSelected(Instance* inst);
	static bool isInstanceSelected(int id);
	static GLuint getMouseStencilFramebufferID(int fbo = 0);

	static void pollHoveredInstance();

};