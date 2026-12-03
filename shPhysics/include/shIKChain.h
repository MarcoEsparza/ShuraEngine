/*****************************************************************************/
/*
*  @file    shIKChain.h
*  @author  MarcoEsparza <maeafinn14@gmail.com>
*  @date    2026/12/02
*  @brief   Planar arm with a fixed shoulder, an elbow, and a wrist.
*
*  Planar arm with a fixed shoulder, an elbow, and a wrist.
*
* @bug      No bug known
*/
/*****************************************************************************/
#pragma once

/*****************************************************************************/
/*
*  Includes
*/
/*****************************************************************************/
#include "shPrerequisitesPhysics.h"
#include <shQuaternion.h>
#include <shVector3.h>

namespace shEngineSDK {
/**
 * @brief World-space pose of one point in the arm.
 */
struct IKPoint
{
  /**
   * @brief Position of the point in world space.
   */
  Vector3 position = Vector3::ZERO;

  /**
   * @brief Orientation of the point in world space.
   */
  Quaternion rotation = Quaternion::IDENTITY;
};

/** @brief World-space rotation around a unit axis. */
struct AxisAngle
{
  /** @brief Unit rotation axis. */
  Vector3 axis;

  /** @brief Rotation in radians. */
  float angle;
};

/**
 * @brief Planar arm with a fixed shoulder, an elbow, and a wrist.
 */
class SH_PHYSICS_EXPORT IKChain
{
 public:
  /**
  * @brief Default constructor for the IK chain.
  */
  IKChain() = default;

  /**
  * @brief Default destructor for the IK chain.
  */
  ~IKChain() = default;

  /**
   * @brief Points alias as in shoulder, elbow, wrist order.
   */
  using Points = Array<IKPoint, 3>;

  /***************************************************************************/
  /*
  *  Functions
  */
  /***************************************************************************/
 public:
  /**
   * @brief Initializes the chain from a world-space pose.
   * @return True if both segments have nonzero length in XY.
   */
  bool
  initialize(const Points& points);

  /**
   * @brief Sets the local joint angles in radians.
   * @param shoulderAngle Rotation from world +X around +Z.
   * @param elbowAngle Rotation relative to the shoulder.
   */
  void
  solveFK(float shoulderAngle, float elbowAngle);

  /**
   * @brief Reaches toward a world-space target using FABRIK.
   * @return True if the wrist reaches the target's XY projection.
   */
  bool
  solveFABRIK(const Vector3& target);

  /**
   * @brief Reaches toward a world-space target using CCD.
   * @return True if the wrist reaches the target's XY projection.
   */
  bool
  solveCCD(const Vector3& target);

  /**
   * @brief Returns the current world-space pose.
   */
  const Points&
  getPoints() const;

 private:
  /**
   * @brief Rebuilds the orientations from the current point positions.
   */
  void
  updateRotations();

  /**
   * @brief Projects the target onto the arm plane.
   * @return True if a fully extended or folded pose was applied directly.
   */
  bool
  prepareTarget(const Vector3& target);

  /***************************************************************************/
  /*
  *  Private data members
  */
  /***************************************************************************/
 private:
  /**
   * @brief Current pose in shoulder, elbow, wrist order
   */
  Points m_points{};

  /**
   * @brief Fixed lengths of the upper arm and forearm.
   */
  Array<float, 2> m_lengths{};

  /**
   * @brief Whether initialization produced two valid segments.
   */
  bool m_bInitialized = false;
};
}
