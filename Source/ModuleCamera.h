#pragma once

#include "Module.h"

class ModuleCamera : public Module
{
public:
	ModuleCamera() = default;
	~ModuleCamera() override;

	void preRender() override;

	const Matrix& getViewMatrix() const { return view; }
	const Vector3& getPosition() const { return cameraPosition; }
	const Vector3& getTarget() const { return cameraTarget; }
	Matrix getPerspectiveProj(float aspect) const;

	void setFocus(Vector3 center, float maxRadius);

private:
	float cameraDistance = 1.0f;
	Vector3 cameraPosition = Vector3(0.0f, 10.0f, 10.0f);
	Vector3 cameraTarget = Vector3::Zero;
	float cameraYaw = XM_PI;
	float cameraPitch = -XM_PIDIV4;

	float focusRadius = 1.0f;
	Vector3 focusTarget = Vector3::Zero;

	float fov = XM_PIDIV4;
	float nearPlane = 0.1f;
	float farPlane = 1000.0f;
	Matrix view = Matrix::Identity;	

	bool relativeMouseMode = false;
	bool orbiting = false;
	bool focusKeyDown = false;
	int lastMouseX = 0;
	int lastMouseY = 0;

	bool init() override;
	Vector3 getForward() const;
	void updateViewMatrix();
	void focusOnTarget();
};