#include "Globals.h"
#include "ModuleCamera.h"

#include "Keyboard.h"
#include "Mouse.h"
#include "Application.h"

#include <algorithm>
#include <cmath>

ModuleCamera::~ModuleCamera()
{
	if (relativeMouseMode)
	{
		Mouse& mouse = Mouse::Get();
		mouse.SetMode(Mouse::MODE_ABSOLUTE);
		mouse.SetVisible(true);
	}
}

bool ModuleCamera::init()
{
	Vector3 direction = cameraTarget - cameraPosition;
	cameraDistance = direction.Length();

	if (cameraDistance > 0.0001f)
	{
		direction.Normalize();
		cameraPitch = std::asin(direction.y);
		cameraYaw = std::atan2(direction.x, direction.z);
	}

	updateViewMatrix();
	return true;
}

Vector3 ModuleCamera::getForward() const
{
	const float cosPitch = std::cos(cameraPitch);
	return Vector3(std::sin(cameraYaw) * cosPitch, std::sin(cameraPitch), std::cos(cameraYaw) * cosPitch);
}

void ModuleCamera::updateViewMatrix()
{
	view = Matrix::CreateLookAt(cameraPosition, cameraTarget, Vector3::Up);
}

Matrix ModuleCamera::getPerspectiveProj(float aspect) const
{
	return Matrix::CreatePerspectiveFieldOfView(fov, aspect, nearPlane, farPlane);
}

void ModuleCamera::setFocus(Vector3 newTarget, float newRadius)
{
	focusTarget = newTarget;
	focusRadius = (std::max)(newRadius, 0.01f);
}

void ModuleCamera::focusOnTarget()
{
	cameraTarget = focusTarget;
	cameraDistance = focusRadius / std::sin(fov * 0.5f) * 1.1f;
	cameraPosition = cameraTarget - getForward() * cameraDistance;
}

void ModuleCamera::preRender()
{
	Keyboard::State keyboard = Keyboard::Get().GetState();
	Mouse& mouse = Mouse::Get();
	Mouse::State mouseState = mouse.GetState();
	const bool mouseCaptured = ImGui::GetIO().WantCaptureMouse;
	const bool keyboardCaptured = ImGui::GetIO().WantCaptureKeyboard;
	const bool rightDown = mouseState.rightButton && !mouseCaptured;

	if (rightDown != relativeMouseMode)
	{
		mouse.SetMode(rightDown ? Mouse::MODE_RELATIVE : Mouse::MODE_ABSOLUTE);
		mouse.SetVisible(!rightDown);
		relativeMouseMode = rightDown;
	}

	const bool focusDown = keyboard.IsKeyDown(Keyboard::F);
	if (focusDown && !focusKeyDown && !keyboardCaptured)
	{
		focusOnTarget();
	}
	focusKeyDown = focusDown;

	const float deltaSeconds = float(app->getElapsedMilis()) / 1000.0f;
	const float deltaTime = (std::max)(0.0f, (std::min)(deltaSeconds, 0.1f));
	const bool shiftDown = keyboard.IsKeyDown(Keyboard::LeftShift) || keyboard.IsKeyDown(Keyboard::RightShift);
	const float moveSpeed = (shiftDown ? 10.0f : 5.0f) * deltaTime;

	if (rightDown && !keyboardCaptured)
	{
		if (mouseState.positionMode == Mouse::MODE_RELATIVE)
		{
			cameraYaw -= float(mouseState.x) * 0.003f;
			cameraPitch -= float(mouseState.y) * 0.003f;
			cameraPitch = (std::max)(-XM_PIDIV2 + 0.01f, (std::min)(XM_PIDIV2 - 0.01f, cameraPitch));
		}
		cameraTarget = cameraPosition + getForward() * cameraDistance;

		Vector3 forward(std::sin(cameraYaw), 0.0f, std::cos(cameraYaw));
		Vector3 right(-std::cos(cameraYaw), 0.0f, std::sin(cameraYaw));
		Vector3 movement = Vector3::Zero;
		if (keyboard.IsKeyDown(Keyboard::W)) movement += forward;
		if (keyboard.IsKeyDown(Keyboard::S)) movement -= forward;
		if (keyboard.IsKeyDown(Keyboard::D)) movement += right;
		if (keyboard.IsKeyDown(Keyboard::A)) movement -= right;

		if (movement.LengthSquared() > 0.0f)
		{
			movement.Normalize();
			movement *= moveSpeed;
			cameraPosition += movement;
			cameraTarget += movement;
		}
		orbiting = false;
	}
	else
	{
		const bool altDown = keyboard.IsKeyDown(Keyboard::LeftAlt) || keyboard.IsKeyDown(Keyboard::RightAlt);
		const bool orbitNow = mouseState.leftButton && altDown && !mouseCaptured && !keyboardCaptured;
		if (orbitNow)
		{
			if (orbiting)
			{
				cameraYaw -= float(mouseState.x - lastMouseX) * 0.003f;
				cameraPitch -= float(mouseState.y - lastMouseY) * 0.003f;
				cameraPitch = (std::max)(-XM_PIDIV2 + 0.01f, (std::min)(XM_PIDIV2 - 0.01f, cameraPitch));
				cameraPosition = cameraTarget - getForward() * cameraDistance;
			}
			lastMouseX = mouseState.x;
			lastMouseY = mouseState.y;
		}
		orbiting = orbitNow;
	}

	if (mouseState.scrollWheelValue != 0)
	{
		if (!mouseCaptured)
		{
			cameraDistance *= std::exp(-float(mouseState.scrollWheelValue) / float(WHEEL_DELTA) * 0.12f);
			cameraDistance = (std::max)(0.1f, (std::min)(1000.0f, cameraDistance));
			cameraPosition = cameraTarget - getForward() * cameraDistance;
		}
		mouse.ResetScrollWheelValue();
	}

	mouse.EndOfInputFrame();
	updateViewMatrix();
}