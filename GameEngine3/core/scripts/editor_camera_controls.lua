local speed = 2.4
local gravity = 0.5
local moveVector = Vector3.new();
local jumpable = false;


local camera = scene.CurrentCamera;
MouseData:SetMouseInputMode(true);


local g = GamepadData:Get(0);
local useController = g ~= nil;


local cameraYaw = 0;
local cameraPitch = 0;
function Tick(deltaTime)
	
	if KeyboardData:IsKeyDown(Enum.KeyCode.E) then
		MouseData:SetMouseInputMode(false);
	elseif KeyboardData:IsKeyDown(Enum.KeyCode.Q) then
		MouseData:SetMouseInputMode(true);
	end
	
	if (KeyboardData:IsKeyDown(Enum.KeyCode.LeftControl)) then
		speed = 1
	else
		speed = 10
	end
	camera = scene.CurrentCamera
	if (camera) then
	moveVector = Vector3.new(
		(KeyboardData:IsKeyDown(Enum.KeyCode.D) and 1 or 0) - (KeyboardData:IsKeyDown(Enum.KeyCode.A) and 1 or 0), 
		0, 
		(KeyboardData:IsKeyDown(Enum.KeyCode.W) and 1 or 0) - (KeyboardData:IsKeyDown(Enum.KeyCode.S) and 1 or 0)
	) * speed * deltaTime * camera.LookMatrix;
	moveVector.Y = moveVector.Y + ((KeyboardData:IsKeyDown(Enum.KeyCode.Spacebar) and 1 or 0) - (KeyboardData:IsKeyDown(Enum.KeyCode.LeftShift) and 1 or 0)) * speed * deltaTime
	camera.Position = camera.Position + moveVector

	if (MouseData:IsRawMouseInput()) then
		

		cameraYaw = cameraYaw + MouseData.Delta.X * 0.003
		cameraPitch = cameraPitch + MouseData.Delta.Y * 0.003

		if cameraPitch > math.pi * 0.5 then
			cameraPitch = math.pi * 0.5
		elseif cameraPitch < -math.pi * 0.5 then
			cameraPitch = -math.pi * 0.5
		end
		camera.Rotation = Vector3.new(-cameraPitch, -cameraYaw, 0);

	end
	end
end