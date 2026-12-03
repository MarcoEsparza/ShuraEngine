/*****************************************************************************/
/*
*  @file    shSpringObject.cpp
*  @author  MarcoEsparza <maeafinn14@gmail.com>
*  @date    2026/12/02
*  @brief   Simulates a linear spring between two rigidbody centers.
*
*  Simulates a linear spring between two rigidbody centers.
*
* @bug      No bug known
*/
/*****************************************************************************/

/*****************************************************************************/
/*
*  Includes
*/
/*****************************************************************************/
#include "shSpringObject.h"
#include "shMath.h"
#include "shRigidbody.h"

namespace shEngineSDK {
SpringObject::SpringObject(Rigidbody* pAnchor,
                           Rigidbody* pBody,
                           float restLength,
                           float stiffness,
                           float damping)
{
  m_pAnchor = pAnchor;
  m_pBody = pBody;
  m_restLength = Math::max(0.0f, restLength);
  m_stiffness = Math::max(0.0f, stiffness);
  m_damping = Math::max(0.0f, damping);
}

void
SpringObject::applyForces() const
{
  if (!m_pAnchor || !m_pBody || m_pAnchor == m_pBody) {
    return;
  }

  const Vector3 offset = m_pBody->getWorldPosition() -
                         m_pAnchor->getWorldPosition();
  const float length = offset.mag();
  if (length <= Math::SMALL_NUMBER) {
    return;
  }

  const Vector3 axis = offset / length;
  const Vector3 relativeVelocity = m_pBody->m_linearVelocity -
                                   m_pAnchor->m_linearVelocity;
  const float extension = length - m_restLength;
  const float axialSpeed = relativeVelocity.dot(axis);
  const Vector3 forceOnAnchor = axis * (m_stiffness * extension + m_damping * axialSpeed);

  m_pAnchor->addForce(forceOnAnchor);
  m_pBody->addForce(-forceOnAnchor);
}
}
