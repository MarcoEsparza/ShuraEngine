/*****************************************************************************/
/*
*  @file    shSpringObject.h
*  @author  MarcoEsparza <maeafinn14@gmail.com>
*  @date    2026/12/02
*  @brief   Simulates a linear spring between two rigidbody centers.
*
*  Simulates a linear spring between two rigidbody centers.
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

namespace shEngineSDK {
class Rigidbody;

/**
 * @brief Simulates a linear spring between two rigidbody centers.
 */
class SH_PHYSICS_EXPORT SpringObject
{
 public:
  /**
  *  @brief Default constructor for the spring object.
  */
  SpringObject() = default;

  /**
  *  @brief Connects two rigidbodies that must outlive the spring.
  *  @param pAnchor First endpoint. Use zero inverse mass for a fixed anchor.
  *  @param pBody Second endpoint.
  *  @param restLength Natural length of the spring.
  *  @param stiffness Hooke stiffness.
  *  @param damping Viscous damping along the spring axis.
  */
  SpringObject(Rigidbody* pAnchor,
               Rigidbody* pBody,
               float restLength,
               float stiffness,
               float damping = 0.0f);

  /**
  *  @brief Default destructor for the spring object.
  */
  ~SpringObject() = default;

  /***************************************************************************/
  /*
  *  Functions
  */
  /***************************************************************************/
 public:
  /**
  *  @brief Accumulates the spring forces on both endpoints.
  */
  void
  applyForces() const;

  /***************************************************************************/
  /*
  *  Variables
  */
  /***************************************************************************/
 private:
  /** @brief
   * Non-owning pointer to the first endpoint.
   */
  Rigidbody* m_pAnchor;

  /**
   * @brief Non-owning pointer to the second endpoint.
   */
  Rigidbody* m_pBody;

  /**
   * @brief Natural length in world units.
   */
  float m_restLength;

  /**
   * @brief Force per unit of extension.
   */
  float m_stiffness;

  /**
   * @brief Damping force per unit of axial relative speed.
   */
  float m_damping;
};
}
