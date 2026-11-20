#pragma once

#include <btBulletDynamicsCommon.h>

#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>

inline btVector3 ToBt(const glm::vec3& v) { return { v.x, v.y, v.z }; }
inline glm::vec3 ToGlm(const btVector3& v) { return { v.x(), v.y(), v.z() }; }

inline btQuaternion ToBt(const glm::quat& q) { return { q.x, q.y, q.z, q.w }; }
inline glm::quat ToGlm(const btQuaternion& q) { return { q.w(), q.x(), q.y(), q.z() }; } //glm: w first