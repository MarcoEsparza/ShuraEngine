#include "shIKChain.h"
/*****************************************************************************/
/*
*  @file    shIKChain.cpp
*  @author  MarcoEsparza <maeafinn14@gmail.com>
*  @date    2026/12/02
*  @brief   Planar arm with a fixed shoulder, an elbow, and a wrist.
*
*  Planar arm with a fixed shoulder, an elbow, and a wrist.
*
* @bug      No bug known
*/
/*****************************************************************************/

/*****************************************************************************/
/*
*  Includes
*/
/*****************************************************************************/
#include "shIKChain.h"
#include <shMath.h>
#include <shRadian.h>
#include <shDegree.h>

namespace shEngineSDK {
namespace {
constexpr float DIRECTION_EPSILON = 0.000001f;
constexpr float TARGET_TOLERANCE = 0.001f;
constexpr int MAX_ITERATIONS = 32;

/**
 * @brief Returns a unit vector in the XY plane at the specified angle.
 */
Vector3
directionXY(float angle)
{
  return Vector3(Math::cos(angle), Math::sin(angle), 0.0f);
}

/**
 * @brief Returns the angle of the specified vector in the XY plane.
 */
float
angleXY(const Vector3& dir)
{
  return Math::atan2(dir.y, dir.x);
}

/**
 * @brief Returns a quaternion representing a rotation around the Z axis.
 */
Quaternion
rotationZ(float angle)
{
  const float halfAngle = angle * 0.5f;
  return Quaternion(Vector3(0.0f, 0.0f, Math::sin(halfAngle)), Math::cos(halfAngle));
}

/**
 * @brief Returns a point at a specified distance along the line from pivot to point.
 * If the distance is greater than the length of the line, returns point.
 * If the distance is less than zero, returns pivot.
 */
Vector3
pointAtDistance(const Vector3& pivot,
                const Vector3& point,
                float distance,
                const Vector3& fallbackDirection)
{
  const Vector3 offset = point - pivot;
  const float length = offset.mag();

  if (length < DIRECTION_EPSILON)
  {
    return pivot + fallbackDirection * distance;
  }

  return pivot + offset * (distance / length);
}

/**
 * @brief Returns the signed angle between two vectors in the XY plane.
 */
float
signedAngleXY(const Vector3& from, const Vector3& to)
{
  if (from.mag() <= DIRECTION_EPSILON || to.mag() <= DIRECTION_EPSILON) {
    return 0.0f;
  }

  const float crossZ = from.x * to.y - from.y * to.x;
  return Math::atan2(crossZ, from.dot(to));
}

Vector3
perpendicularTo(const Vector3& unitDirection) {
  const Vector3 reference = Math::abs(unitDirection.z) < 0.9f
                            ? Vector3(0.0f, 0.0f, 1.0f)
                            : Vector3(0.0f, 1.0f, 0.0f);

  const Vector3 perpendicular =
    reference - unitDirection * reference.dot(unitDirection);

  return perpendicular / perpendicular.mag();
}

AxisAngle
rotationBetween(const Vector3& from, const Vector3& to)
{
  const float fromLength = from.mag();
  const float toLength = to.mag();
  const Vector3 defaultAxis(0.0f, 0.0f, 1.0f);

  if (fromLength <= DIRECTION_EPSILON ||
    toLength <= DIRECTION_EPSILON) {
    return { defaultAxis, 0.0f };
  }

  const Vector3 a = from / fromLength;
  const Vector3 b = to / toLength;
  const Vector3 cross = a.cross(b);
  const float sine = cross.mag();
  const float cosine = a.dot(b);

  if (sine <= DIRECTION_EPSILON) {
    if (cosine < 0.0f) {
      return { perpendicularTo(a), Math::PI };
    }
    return { defaultAxis, 0.0f };
  }

  return { cross / sine, std::atan2(sine, cosine) };
}

Vector3
rotateAround(const Vector3& point,
  const Vector3& pivot,
  const AxisAngle& rotation)
{
  const Vector3 offset = point - pivot;
  const Vector3& axis = rotation.axis;
  const float sine = std::sin(rotation.angle);
  const float cosine = std::cos(rotation.angle);

  return pivot + offset * cosine + axis.cross(offset) * sine +
         axis * (axis.dot(offset) * (1.0f - cosine));
}
}

bool
shEngineSDK::IKChain::initialize(const Points& points)
{
  Points planarPoints = points;
  const float planeZ = planarPoints[0].position.z;
  planarPoints[1].position.z = planeZ;
  planarPoints[2].position.z = planeZ;

  const float upperLength = (planarPoints[1].position - planarPoints[0].position).mag();
  const float lowerLength = (planarPoints[2].position - planarPoints[1].position).mag();

  if (upperLength <= DIRECTION_EPSILON || lowerLength <= DIRECTION_EPSILON) {
    return false;
  }

  m_points = planarPoints;
  m_lengths = { upperLength, lowerLength };
  m_bInitialized = true;
  updateRotations();
  return true;
}

void
IKChain::solveFK(float shoulderAngle, float elbowAngle)
{
  if (!m_bInitialized) {
    return;
  }

  const float forearmAngle = shoulderAngle + elbowAngle;
  m_points[1].position = m_points[0].position + directionXY(shoulderAngle) * m_lengths[0];
  m_points[2].position = m_points[1].position + directionXY(forearmAngle) * m_lengths[1];

  updateRotations();
}

bool
IKChain::solveFABRIK(const Vector3 & target)
{
  if (!m_bInitialized) {
    return false;
  }

  const bool bAppliedLimitPose = prepareTarget(target);
  const Vector3 shoulder = m_points[0].position;
  Vector3& elbow = m_points[1].position;
  Vector3& wrist = m_points[2].position;

  if (!bAppliedLimitPose) {
    for (int iteration = 0; iteration < MAX_ITERATIONS; ++iteration) {
      if ((wrist - target).mag() <= TARGET_TOLERANCE) {
        break;
      }

      const Vector3 upperDirection = (elbow - shoulder) / m_lengths[0];
      const Vector3 lowerDirection = (wrist - elbow) / m_lengths[1];

      wrist = target;
      elbow = pointAtDistance(wrist, elbow, m_lengths[1], -lowerDirection);

      const Vector3 temporaryShoulder =
        pointAtDistance(elbow, shoulder, m_lengths[0], -upperDirection);

      const Vector3 backwardUpper =
        (elbow - temporaryShoulder) / m_lengths[0];
      const Vector3 backwardLower = (wrist - elbow) / m_lengths[1];

      elbow = pointAtDistance(shoulder, elbow, m_lengths[0], backwardUpper);
      wrist = pointAtDistance(elbow, wrist, m_lengths[1], backwardLower);
    }
  }

  updateRotations();
  return (wrist - target).mag() <= TARGET_TOLERANCE;
}

bool
IKChain::solveCCD(const Vector3& target)
{
  if (!m_bInitialized) {
    return false;
  }

  const bool bAppliedLimitPose = prepareTarget(target);
  const Vector3 shoulder = m_points[0].position;
  Vector3& elbow = m_points[1].position;
  Vector3& wrist = m_points[2].position;

  if (!bAppliedLimitPose) {
    for (int32 iteration = 0; iteration < MAX_ITERATIONS; ++iteration) {
      if ((wrist - target).mag() <= TARGET_TOLERANCE) {
        break;
      }

      const AxisAngle elbowRotation = rotationBetween(wrist - elbow, target - elbow);
      wrist = rotateAround(wrist, elbow, elbowRotation);

      const AxisAngle shoulderRotation = rotationBetween(wrist - shoulder, target - shoulder);
      elbow = rotateAround(elbow, shoulder, shoulderRotation);
      wrist = rotateAround(wrist, shoulder, shoulderRotation);
    }
  }

  updateRotations();
  return (wrist - target).mag() <= TARGET_TOLERANCE;
}

const IKChain::Points&
IKChain::getPoints() const
{
  return m_points;
}

void
IKChain::updateRotations()
{
  const Vector3 localForward(1.0f, 0.0f, 0.0f);

  for (SIZE_T i = 0; i < m_lengths.size(); ++i) {
    const Vector3 direction = m_points[i + 1].position - m_points[i].position;
    const AxisAngle rotation = rotationBetween(localForward, direction);
    const float halfAngle = rotation.angle * 0.5f;

    m_points[i].rotation = Quaternion(rotation.axis * std::sin(halfAngle),
                                      Math::cos(halfAngle));
  }

  m_points[2].rotation = m_points[1].rotation;
}

bool
IKChain::prepareTarget(const Vector3& target)
{
  const Vector3 shoulder = m_points[0].position;
  Vector3& elbow = m_points[1].position;
  Vector3& wrist = m_points[2].position;

  const Vector3 offset = target - shoulder;
  const float distance = offset.mag();
  const Vector3 upper = elbow - shoulder;
  const Vector3 axis = distance > DIRECTION_EPSILON ?
    offset / distance : upper / upper.mag();

  const float maxReach = m_lengths[0] + m_lengths[1];
  const float minReach = std::abs(m_lengths[0] - m_lengths[1]);

  if (distance >= maxReach) {
    elbow = shoulder + axis * m_lengths[0];
    wrist = shoulder + axis * maxReach;
    return true;
  }

  if (distance <= minReach) {
    const float upperSign = m_lengths[0] >= m_lengths[1] ? 1.0f : -1.0f;
    elbow = shoulder + axis * (upperSign * m_lengths[0]);
    wrist = shoulder + axis * minReach;
    return true;
  }

  const Vector3 upperDirection = upper / upper.mag();
  if (axis.cross(upperDirection).mag() <= DIRECTION_EPSILON) {
    // Give the solvers a bend when the arm is aligned with the target.
    const Vector3 forearm = wrist - elbow;
    const Vector3 bend = perpendicularTo(axis) * (m_lengths[0] * 0.15f);
    elbow = pointAtDistance(shoulder, elbow + bend, m_lengths[0], axis);
    wrist = elbow + forearm;
  }

  return false;
}
}
