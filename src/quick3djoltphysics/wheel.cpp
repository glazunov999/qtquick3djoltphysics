#include "wheel_p.h"
#include "physicsutils_p.h"

#include <QtMath>

QT_BEGIN_NAMESPACE

namespace {

template<typename Object, typename T, typename Signal>
void updateValue(Object *object, T &member, const T &value, Signal signal)
{
    if (member == value)
        return;
    member = value;
    emit (object->*signal)(member);
}

template<typename Object, typename Signal>
void updateFloat(Object *object, float &member, float value, Signal signal)
{
    if (qFuzzyCompare(member, value))
        return;
    member = value;
    emit (object->*signal)(member);
}

} // namespace

Wheel::Wheel(QObject *parent)
    : QObject(parent)
{
}

Wheel::~Wheel() = default;

void Wheel::bind(JPH::Wheel *wheel, JPH::VehicleConstraint *constraint, int index)
{
    m_wheel = wheel;
    m_constraint = constraint;
    m_index = index;
}

void Wheel::unbind()
{
    m_wheel = nullptr;
    m_constraint = nullptr;
    m_index = -1;
}

void Wheel::sync()
{
    if (m_wheel == nullptr)
        return;

    updateFloat(this, m_angularVelocity, m_wheel->GetAngularVelocity(), &Wheel::angularVelocityChanged);
    updateFloat(this, m_rotationAngle, qRadiansToDegrees(m_wheel->GetRotationAngle()), &Wheel::rotationAngleChanged);
    updateFloat(this, m_steerAngle, qRadiansToDegrees(m_wheel->GetSteerAngle()), &Wheel::steerAngleChanged);

    const bool hasContact = m_wheel->HasContact();
    updateValue(this, m_hasContact, hasContact, &Wheel::hasContactChanged);

    const quint32 contactBodyID = hasContact ? m_wheel->GetContactBodyID().GetIndexAndSequenceNumber() : 0;
    updateValue(this, m_contactBodyID, contactBodyID, &Wheel::contactBodyIDChanged);

    const quint32 contactSubShapeID = hasContact ? m_wheel->GetContactSubShapeID().GetValue() : ~quint32(0);
    updateValue(this, m_contactSubShapeID, contactSubShapeID, &Wheel::contactSubShapeIDChanged);

    if (hasContact) {
        updateValue(this, m_contactPosition, PhysicsUtils::toQtType(m_wheel->GetContactPosition()),
                    &Wheel::contactPositionChanged);
        updateValue(this, m_contactPointVelocity, PhysicsUtils::toQtType(m_wheel->GetContactPointVelocity()),
                    &Wheel::contactPointVelocityChanged);
        updateValue(this, m_contactNormal, PhysicsUtils::toQtType(m_wheel->GetContactNormal()),
                    &Wheel::contactNormalChanged);
        updateValue(this, m_contactLongitudinal, PhysicsUtils::toQtType(m_wheel->GetContactLongitudinal()),
                    &Wheel::contactLongitudinalChanged);
        updateValue(this, m_contactLateral, PhysicsUtils::toQtType(m_wheel->GetContactLateral()),
                    &Wheel::contactLateralChanged);
    } else {
        updateValue(this, m_contactPosition, QVector3D(), &Wheel::contactPositionChanged);
        updateValue(this, m_contactPointVelocity, QVector3D(), &Wheel::contactPointVelocityChanged);
        updateValue(this, m_contactNormal, QVector3D(), &Wheel::contactNormalChanged);
        updateValue(this, m_contactLongitudinal, QVector3D(), &Wheel::contactLongitudinalChanged);
        updateValue(this, m_contactLateral, QVector3D(), &Wheel::contactLateralChanged);
    }

    updateFloat(this, m_suspensionLength, m_wheel->GetSuspensionLength(), &Wheel::suspensionLengthChanged);
    updateValue(this, m_hasHitHardPoint, m_wheel->HasHitHardPoint(), &Wheel::hasHitHardPointChanged);
    updateFloat(this, m_suspensionLambda, m_wheel->GetSuspensionLambda(), &Wheel::suspensionLambdaChanged);
    updateFloat(this, m_longitudinalLambda, m_wheel->GetLongitudinalLambda(), &Wheel::longitudinalLambdaChanged);
    updateFloat(this, m_lateralLambda, m_wheel->GetLateralLambda(), &Wheel::lateralLambdaChanged);
}

QMatrix4x4 Wheel::getLocalTransform(const QVector3D &wheelRight, const QVector3D &wheelUp) const
{
    if (m_constraint == nullptr || m_index < 0)
        return {};
    return PhysicsUtils::toQtType(m_constraint->GetWheelLocalTransform(
            uint(m_index), PhysicsUtils::toJoltType(wheelRight), PhysicsUtils::toJoltType(wheelUp)));
}

QVector3D Wheel::getLocalPosition(const QVector3D &wheelRight, const QVector3D &wheelUp) const
{
    if (m_constraint == nullptr || m_index < 0)
        return {};
    const JPH::Mat44 transform = m_constraint->GetWheelLocalTransform(
            uint(m_index), PhysicsUtils::toJoltType(wheelRight), PhysicsUtils::toJoltType(wheelUp));
    return PhysicsUtils::toQtType(transform.GetTranslation());
}

QQuaternion Wheel::getLocalRotation(const QVector3D &wheelRight, const QVector3D &wheelUp) const
{
    if (m_constraint == nullptr || m_index < 0)
        return {};
    const JPH::Mat44 transform = m_constraint->GetWheelLocalTransform(
            uint(m_index), PhysicsUtils::toJoltType(wheelRight), PhysicsUtils::toJoltType(wheelUp));
    return PhysicsUtils::toQtType(transform.GetQuaternion());
}

QList<QVector3D> Wheel::getLocalBasis() const
{
    if (m_constraint == nullptr || m_wheel == nullptr)
        return {};
    JPH::Vec3 forward, up, right;
    m_constraint->GetWheelLocalBasis(m_wheel, forward, up, right);
    return { PhysicsUtils::toQtType(forward), PhysicsUtils::toQtType(up), PhysicsUtils::toQtType(right) };
}

QMatrix4x4 Wheel::getWorldTransform(const QVector3D &wheelRight, const QVector3D &wheelUp) const
{
    if (m_constraint == nullptr || m_index < 0)
        return {};
    return PhysicsUtils::toQtType(m_constraint->GetWheelWorldTransform(
            uint(m_index), PhysicsUtils::toJoltType(wheelRight), PhysicsUtils::toJoltType(wheelUp)));
}

QVector3D Wheel::getWorldPosition(const QVector3D &wheelRight, const QVector3D &wheelUp) const
{
    if (m_constraint == nullptr || m_index < 0)
        return {};
    const JPH::RMat44 transform = m_constraint->GetWheelWorldTransform(
            uint(m_index), PhysicsUtils::toJoltType(wheelRight), PhysicsUtils::toJoltType(wheelUp));
    return PhysicsUtils::toQtType(transform.GetTranslation());
}

QQuaternion Wheel::getWorldRotation(const QVector3D &wheelRight, const QVector3D &wheelUp) const
{
    if (m_constraint == nullptr || m_index < 0)
        return {};
    const JPH::RMat44 transform = m_constraint->GetWheelWorldTransform(
            uint(m_index), PhysicsUtils::toJoltType(wheelRight), PhysicsUtils::toJoltType(wheelUp));
    return PhysicsUtils::toQtType(transform.GetQuaternion());
}

WheelWV::WheelWV(QObject *parent)
    : Wheel(parent)
{
}

WheelWV::~WheelWV() = default;

void WheelWV::bind(JPH::Wheel *wheel, JPH::VehicleConstraint *constraint, int index)
{
    Wheel::bind(wheel, constraint, index);
    m_wheelWV = static_cast<JPH::WheelWV *>(wheel);
}

void WheelWV::sync()
{
    Wheel::sync();
    if (m_wheelWV == nullptr)
        return;

    updateFloat(this, m_longitudinalSlip, m_wheelWV->mLongitudinalSlip, &WheelWV::longitudinalSlipChanged);
    updateFloat(this, m_lateralSlip, qRadiansToDegrees(m_wheelWV->mLateralSlip), &WheelWV::lateralSlipChanged);
    updateFloat(this, m_combinedLongitudinalFriction, m_wheelWV->mCombinedLongitudinalFriction,
                &WheelWV::combinedLongitudinalFrictionChanged);
    updateFloat(this, m_combinedLateralFriction, m_wheelWV->mCombinedLateralFriction,
                &WheelWV::combinedLateralFrictionChanged);
    updateFloat(this, m_brakeImpulse, m_wheelWV->mBrakeImpulse, &WheelWV::brakeImpulseChanged);
}

QT_END_NAMESPACE
