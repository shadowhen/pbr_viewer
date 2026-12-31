#include "camera.h"

#include <glm/ext.hpp>

Camera::Camera(const glm::vec3& position, const glm::vec3& up, float yaw, float pitch) : 
	position{position}, worldUp{up}, front{ 0.0f, 0.0f, -1.0f }, movementSpeed{ SPEED }, mouseSensitivity{ SENSITIVITY }, yaw { yaw }, pitch{ pitch }, zoom{ ZOOM }
{
	updateCameraVectors();
}

Camera::Camera(float posX, float posY, float posZ, float upX, float upY, float upZ, float yaw, float pitch) :
	position{ posX, posY, posZ }, worldUp{ upX, upY, upZ }, front{ 0.0f, 0.0f, -1.0f }, movementSpeed{ SPEED }, mouseSensitivity{ SENSITIVITY }, yaw{ yaw }, pitch{ pitch }, zoom{ ZOOM }
{
	updateCameraVectors();
}

glm::mat4 Camera::viewMatrix()
{
	return glm::lookAt(position, position + front, up);
}

void Camera::processKeyboard(CameraMovement direction, float deltaTime)
{
	float velocity = movementSpeed * deltaTime;
	switch (direction)
	{
		case CameraMovement::FORWARD:
			position += front * velocity;
			break;
		case CameraMovement::BACKWARD:
			position -= front * velocity;
			break;
		case CameraMovement::LEFT:
			position -= right * velocity;
			break;
		case CameraMovement::RIGHT:
			position += right * velocity;
			break;
	}
}

void Camera::processMouseMovement(float xoffset, float yoffset, bool constrainPitch)
{
	xoffset *= mouseSensitivity;
	yoffset *= mouseSensitivity;

	yaw += xoffset;
	pitch += yoffset;

	if (constrainPitch)
	{
		if (pitch > 89.0f)
			pitch = 89.0f;
		if (pitch < -89.0f)
			pitch = -89.0f;
	}

	updateCameraVectors();
}

void Camera::processScrollWheel(float yoffset)
{
	zoom -= yoffset;
	if (zoom < 1.0f)
		zoom = 1.0f;
	if (zoom > 45.0f)
		zoom = 45.0f;
}

void Camera::updateCameraVectors()
{
	front.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
	front.y = sin(glm::radians(pitch));
	front.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));
	front = glm::normalize(front);
	right = glm::normalize(glm::cross(front, worldUp));
	up = glm::normalize(glm::cross(right, front));
}
