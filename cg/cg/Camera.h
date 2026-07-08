#pragma once
#include<glm/glm.hpp>
#include <GL/glew.h>

enum Camera_Movement {
	FORWARD,
	BACKWARD,
	LEFT,
	RIGHT
};
const GLfloat  PITCH = 0.0f;
const GLfloat  YAW = -90.0f;
const GLfloat SPEED = 6.0f;
class Camera
{
public:
	Camera(glm::vec3 position = glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3 up = glm::vec3(0.0f, 1.0f, 0.0f), GLfloat yaw = YAW, GLfloat picth = PITCH)
		:front(glm::vec3(0.0f, 0.0f, -1.0f)), speed(SPEED)
	{
		this->position = position;
		this->worldUp = up;
		this->yaw = yaw;
		this->picth = picth;
		updateCameraVectors();

	}
	Camera(GLfloat posX, GLfloat posY, GLfloat posZ, GLfloat upX, GLfloat upY, GLfloat upZ, GLfloat yaw, GLfloat picth = PITCH)
		:front(glm::vec3(0.0f, 0.0f, -1.0f)), speed(SPEED)
	{
		this->position = glm::vec3(posX, posY, posZ);
		this->worldUp = glm::vec3(upX, upY, upZ);
		this->yaw = yaw;
		this->picth = picth;
		updateCameraVectors();

	}
	glm::mat4 GetViewMatrix()
	{
		return glm::lookAt(this->position, this->position + this->front, this->up);
	}
	void ProcessKeyboard(Camera_Movement direction, GLfloat deltaTime)
	{

		GLfloat velocity = speed * deltaTime;
		if (direction == Camera_Movement::FORWARD) {
			this->position += this->front * velocity;
		}
		else if (direction == Camera_Movement::BACKWARD) {
			this->position -= this->front * velocity;
		}
		else if (direction == Camera_Movement::LEFT) {
			this->position -= this->right * velocity;
		}
		else if (direction == Camera_Movement::RIGHT) {
			this->position += this->right * velocity;
		}
	}
private:
	GLfloat yaw, picth;
	GLfloat speed;
	glm::vec3 position, front, up, right, worldUp;
	void updateCameraVectors()
	{
		glm::vec3 front;
		front.x = cos(glm::radians(this->picth)) * cos(glm::radians(this->yaw));
		front.y = sin(glm::radians(this->picth));
		front.z = cos(glm::radians(this->picth)) * sin(glm::radians(this->yaw));
		this->front = glm::normalize(front);
		this->right = glm::normalize(glm::cross(this->front, this->worldUp));
		this->up = glm::normalize(glm::cross(this->right, this->front));
	}
};