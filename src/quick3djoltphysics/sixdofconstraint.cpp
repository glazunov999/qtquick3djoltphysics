#include "sixdofconstraint_p.h"
#include "physicsutils_p.h"

#include <Jolt/Physics/PhysicsSystem.h>

#include <QtMath>

QT_BEGIN_NAMESPACE

namespace {

using EAxis = JPH::SixDOFConstraintSettings::EAxis;

// Jolt recognizes a free axis by the exact -FLT_MAX/FLT_MAX sentinels, so those
// must survive the degrees to radians conversion untouched.
float angleLimitToRadians(float degrees)
{
    if (degrees == FLT_MAX || degrees == -FLT_MAX)
        return degrees;
    return qDegreesToRadians(degrees);
}

void applyTranslationLimits(float (&limits)[EAxis::Num], const QVector3D &value)
{
    limits[EAxis::TranslationX] = value.x();
    limits[EAxis::TranslationY] = value.y();
    limits[EAxis::TranslationZ] = value.z();
}

void applyRotationLimits(float (&limits)[EAxis::Num], const QVector3D &value)
{
    limits[EAxis::RotationX] = angleLimitToRadians(value.x());
    limits[EAxis::RotationY] = angleLimitToRadians(value.y());
    limits[EAxis::RotationZ] = angleLimitToRadians(value.z());
}

JPH::Vec3 toRotationLimitsVec3(const QVector3D &value)
{
    return JPH::Vec3(angleLimitToRadians(value.x()),
                     angleLimitToRadians(value.y()),
                     angleLimitToRadians(value.z()));
}

EAxis toJoltAxis(SixDOFConstraint::Axis axis)
{
    switch (axis) {
    case SixDOFConstraint::Axis::TranslationX:
        return EAxis::TranslationX;
    case SixDOFConstraint::Axis::TranslationY:
        return EAxis::TranslationY;
    case SixDOFConstraint::Axis::TranslationZ:
        return EAxis::TranslationZ;
    case SixDOFConstraint::Axis::RotationX:
        return EAxis::RotationX;
    case SixDOFConstraint::Axis::RotationY:
        return EAxis::RotationY;
    case SixDOFConstraint::Axis::RotationZ:
        return EAxis::RotationZ;
    }
    return EAxis::TranslationX;
}

} // namespace

SixDOFConstraintSettings::SixDOFConstraintSettings(QObject *parent)
    : AbstractTwoBodyPhysicsConstraintSettings(parent)
{
}

template<typename T>
bool SixDOFConstraintSettings::assignSubSettings(T *SixDOFConstraintSettings::*slot, T *settings)
{
    if (this->*slot == settings)
        return false;

    if (this->*slot)
        (this->*slot)->disconnect(this);

    this->*slot = settings;

    if (settings) {
        connect(settings, &T::changed, this, &AbstractPhysicsConstraintSettings::changed);
        connect(settings, &QObject::destroyed, this, [this, slot](QObject *obj) {
            if (static_cast<QObject *>(this->*slot) == obj) {
                this->*slot = nullptr;
                emit changed();
            }
        });
    }

    return true;
}

QVector3D SixDOFConstraintSettings::position1() const
{
    return m_position1;
}

void SixDOFConstraintSettings::setPosition1(const QVector3D &position1)
{
    if (m_position1 == position1)
        return;

    m_position1 = position1;
    emit position1Changed(m_position1);
    emit changed();
}

QVector3D SixDOFConstraintSettings::position2() const
{
    return m_position2;
}

void SixDOFConstraintSettings::setPosition2(const QVector3D &position2)
{
    if (m_position2 == position2)
        return;

    m_position2 = position2;
    emit position2Changed(m_position2);
    emit changed();
}

QVector3D SixDOFConstraintSettings::axisX1() const
{
    return m_axisX1;
}

void SixDOFConstraintSettings::setAxisX1(const QVector3D &axisX1)
{
    if (m_axisX1 == axisX1)
        return;

    m_axisX1 = axisX1;
    emit axisX1Changed(m_axisX1);
    emit changed();
}

QVector3D SixDOFConstraintSettings::axisY1() const
{
    return m_axisY1;
}

void SixDOFConstraintSettings::setAxisY1(const QVector3D &axisY1)
{
    if (m_axisY1 == axisY1)
        return;

    m_axisY1 = axisY1;
    emit axisY1Changed(m_axisY1);
    emit changed();
}

QVector3D SixDOFConstraintSettings::axisX2() const
{
    return m_axisX2;
}

void SixDOFConstraintSettings::setAxisX2(const QVector3D &axisX2)
{
    if (m_axisX2 == axisX2)
        return;

    m_axisX2 = axisX2;
    emit axisX2Changed(m_axisX2);
    emit changed();
}

QVector3D SixDOFConstraintSettings::axisY2() const
{
    return m_axisY2;
}

void SixDOFConstraintSettings::setAxisY2(const QVector3D &axisY2)
{
    if (m_axisY2 == axisY2)
        return;

    m_axisY2 = axisY2;
    emit axisY2Changed(m_axisY2);
    emit changed();
}

SixDOFConstraintSettings::SwingType SixDOFConstraintSettings::swingType() const
{
    return m_swingType;
}

void SixDOFConstraintSettings::setSwingType(SwingType swingType)
{
    if (m_swingType == swingType)
        return;

    m_swingType = swingType;
    emit swingTypeChanged(m_swingType);
    emit changed();
}

QVector3D SixDOFConstraintSettings::translationLimitsMin() const
{
    return m_translationLimitsMin;
}

void SixDOFConstraintSettings::setTranslationLimitsMin(const QVector3D &translationLimitsMin)
{
    if (m_translationLimitsMin == translationLimitsMin)
        return;

    m_translationLimitsMin = translationLimitsMin;
    emit translationLimitsMinChanged(m_translationLimitsMin);
    emit changed();
}

QVector3D SixDOFConstraintSettings::translationLimitsMax() const
{
    return m_translationLimitsMax;
}

void SixDOFConstraintSettings::setTranslationLimitsMax(const QVector3D &translationLimitsMax)
{
    if (m_translationLimitsMax == translationLimitsMax)
        return;

    m_translationLimitsMax = translationLimitsMax;
    emit translationLimitsMaxChanged(m_translationLimitsMax);
    emit changed();
}

QVector3D SixDOFConstraintSettings::rotationLimitsMin() const
{
    return m_rotationLimitsMin;
}

void SixDOFConstraintSettings::setRotationLimitsMin(const QVector3D &rotationLimitsMin)
{
    if (m_rotationLimitsMin == rotationLimitsMin)
        return;

    m_rotationLimitsMin = rotationLimitsMin;
    emit rotationLimitsMinChanged(m_rotationLimitsMin);
    emit changed();
}

QVector3D SixDOFConstraintSettings::rotationLimitsMax() const
{
    return m_rotationLimitsMax;
}

void SixDOFConstraintSettings::setRotationLimitsMax(const QVector3D &rotationLimitsMax)
{
    if (m_rotationLimitsMax == rotationLimitsMax)
        return;

    m_rotationLimitsMax = rotationLimitsMax;
    emit rotationLimitsMaxChanged(m_rotationLimitsMax);
    emit changed();
}

QVector3D SixDOFConstraintSettings::maxFrictionForce() const
{
    return m_maxFrictionForce;
}

void SixDOFConstraintSettings::setMaxFrictionForce(const QVector3D &maxFrictionForce)
{
    if (m_maxFrictionForce == maxFrictionForce)
        return;

    m_maxFrictionForce = maxFrictionForce;
    emit maxFrictionForceChanged(m_maxFrictionForce);
    emit changed();
}

QVector3D SixDOFConstraintSettings::maxFrictionTorque() const
{
    return m_maxFrictionTorque;
}

void SixDOFConstraintSettings::setMaxFrictionTorque(const QVector3D &maxFrictionTorque)
{
    if (m_maxFrictionTorque == maxFrictionTorque)
        return;

    m_maxFrictionTorque = maxFrictionTorque;
    emit maxFrictionTorqueChanged(m_maxFrictionTorque);
    emit changed();
}

SpringSettings *SixDOFConstraintSettings::limitsSpringSettingsX() const
{
    return m_limitsSpringSettingsX;
}

void SixDOFConstraintSettings::setLimitsSpringSettingsX(SpringSettings *limitsSpringSettings)
{
    if (!assignSubSettings(&SixDOFConstraintSettings::m_limitsSpringSettingsX, limitsSpringSettings))
        return;

    emit limitsSpringSettingsXChanged(m_limitsSpringSettingsX);
    emit changed();
}

SpringSettings *SixDOFConstraintSettings::limitsSpringSettingsY() const
{
    return m_limitsSpringSettingsY;
}

void SixDOFConstraintSettings::setLimitsSpringSettingsY(SpringSettings *limitsSpringSettings)
{
    if (!assignSubSettings(&SixDOFConstraintSettings::m_limitsSpringSettingsY, limitsSpringSettings))
        return;

    emit limitsSpringSettingsYChanged(m_limitsSpringSettingsY);
    emit changed();
}

SpringSettings *SixDOFConstraintSettings::limitsSpringSettingsZ() const
{
    return m_limitsSpringSettingsZ;
}

void SixDOFConstraintSettings::setLimitsSpringSettingsZ(SpringSettings *limitsSpringSettings)
{
    if (!assignSubSettings(&SixDOFConstraintSettings::m_limitsSpringSettingsZ, limitsSpringSettings))
        return;

    emit limitsSpringSettingsZChanged(m_limitsSpringSettingsZ);
    emit changed();
}

MotorSettings *SixDOFConstraintSettings::translationMotorSettingsX() const
{
    return m_translationMotorSettingsX;
}

void SixDOFConstraintSettings::setTranslationMotorSettingsX(MotorSettings *motorSettings)
{
    if (!assignSubSettings(&SixDOFConstraintSettings::m_translationMotorSettingsX, motorSettings))
        return;

    emit translationMotorSettingsXChanged(m_translationMotorSettingsX);
    emit changed();
}

MotorSettings *SixDOFConstraintSettings::translationMotorSettingsY() const
{
    return m_translationMotorSettingsY;
}

void SixDOFConstraintSettings::setTranslationMotorSettingsY(MotorSettings *motorSettings)
{
    if (!assignSubSettings(&SixDOFConstraintSettings::m_translationMotorSettingsY, motorSettings))
        return;

    emit translationMotorSettingsYChanged(m_translationMotorSettingsY);
    emit changed();
}

MotorSettings *SixDOFConstraintSettings::translationMotorSettingsZ() const
{
    return m_translationMotorSettingsZ;
}

void SixDOFConstraintSettings::setTranslationMotorSettingsZ(MotorSettings *motorSettings)
{
    if (!assignSubSettings(&SixDOFConstraintSettings::m_translationMotorSettingsZ, motorSettings))
        return;

    emit translationMotorSettingsZChanged(m_translationMotorSettingsZ);
    emit changed();
}

MotorSettings *SixDOFConstraintSettings::rotationMotorSettingsX() const
{
    return m_rotationMotorSettingsX;
}

void SixDOFConstraintSettings::setRotationMotorSettingsX(MotorSettings *motorSettings)
{
    if (!assignSubSettings(&SixDOFConstraintSettings::m_rotationMotorSettingsX, motorSettings))
        return;

    emit rotationMotorSettingsXChanged(m_rotationMotorSettingsX);
    emit changed();
}

MotorSettings *SixDOFConstraintSettings::rotationMotorSettingsY() const
{
    return m_rotationMotorSettingsY;
}

void SixDOFConstraintSettings::setRotationMotorSettingsY(MotorSettings *motorSettings)
{
    if (!assignSubSettings(&SixDOFConstraintSettings::m_rotationMotorSettingsY, motorSettings))
        return;

    emit rotationMotorSettingsYChanged(m_rotationMotorSettingsY);
    emit changed();
}

MotorSettings *SixDOFConstraintSettings::rotationMotorSettingsZ() const
{
    return m_rotationMotorSettingsZ;
}

void SixDOFConstraintSettings::setRotationMotorSettingsZ(MotorSettings *motorSettings)
{
    if (!assignSubSettings(&SixDOFConstraintSettings::m_rotationMotorSettingsZ, motorSettings))
        return;

    emit rotationMotorSettingsZChanged(m_rotationMotorSettingsZ);
    emit changed();
}

JPH::Ref<JPH::TwoBodyConstraintSettings> SixDOFConstraintSettings::createJoltTwoBodyConstraintSettings(
        const QQuick3DNode *localFrame) const
{
    auto *settings = new JPH::SixDOFConstraintSettings;
    applyBaseSettings(*settings);
    settings->mSpace = static_cast<JPH::EConstraintSpace>(m_space);
    settings->mPosition1 = PhysicsUtils::toJoltType(m_position1);
    settings->mPosition2 = PhysicsUtils::toJoltType(m_position2);
    settings->mAxisX1 = PhysicsUtils::toJoltType(m_axisX1);
    settings->mAxisY1 = PhysicsUtils::toJoltType(m_axisY1);
    settings->mAxisX2 = PhysicsUtils::toJoltType(m_axisX2);
    settings->mAxisY2 = PhysicsUtils::toJoltType(m_axisY2);
    settings->mSwingType = static_cast<JPH::ESwingType>(m_swingType);

    applyTranslationLimits(settings->mLimitMin, m_translationLimitsMin);
    applyTranslationLimits(settings->mLimitMax, m_translationLimitsMax);
    applyRotationLimits(settings->mLimitMin, m_rotationLimitsMin);
    applyRotationLimits(settings->mLimitMax, m_rotationLimitsMax);

    settings->mMaxFriction[EAxis::TranslationX] = m_maxFrictionForce.x();
    settings->mMaxFriction[EAxis::TranslationY] = m_maxFrictionForce.y();
    settings->mMaxFriction[EAxis::TranslationZ] = m_maxFrictionForce.z();
    settings->mMaxFriction[EAxis::RotationX] = m_maxFrictionTorque.x();
    settings->mMaxFriction[EAxis::RotationY] = m_maxFrictionTorque.y();
    settings->mMaxFriction[EAxis::RotationZ] = m_maxFrictionTorque.z();

    if (m_limitsSpringSettingsX)
        settings->mLimitsSpringSettings[EAxis::TranslationX] = m_limitsSpringSettingsX->getJoltSpringSettings();
    if (m_limitsSpringSettingsY)
        settings->mLimitsSpringSettings[EAxis::TranslationY] = m_limitsSpringSettingsY->getJoltSpringSettings();
    if (m_limitsSpringSettingsZ)
        settings->mLimitsSpringSettings[EAxis::TranslationZ] = m_limitsSpringSettingsZ->getJoltSpringSettings();

    if (m_translationMotorSettingsX)
        settings->mMotorSettings[EAxis::TranslationX] = m_translationMotorSettingsX->getJoltMotorSettings();
    if (m_translationMotorSettingsY)
        settings->mMotorSettings[EAxis::TranslationY] = m_translationMotorSettingsY->getJoltMotorSettings();
    if (m_translationMotorSettingsZ)
        settings->mMotorSettings[EAxis::TranslationZ] = m_translationMotorSettingsZ->getJoltMotorSettings();
    if (m_rotationMotorSettingsX)
        settings->mMotorSettings[EAxis::RotationX] = m_rotationMotorSettingsX->getJoltMotorSettings();
    if (m_rotationMotorSettingsY)
        settings->mMotorSettings[EAxis::RotationY] = m_rotationMotorSettingsY->getJoltMotorSettings();
    if (m_rotationMotorSettingsZ)
        settings->mMotorSettings[EAxis::RotationZ] = m_rotationMotorSettingsZ->getJoltMotorSettings();

    mapToWorld(settings, localFrame);
    return settings;
}

void SixDOFConstraintSettings::mapToWorld(JPH::TwoBodyConstraintSettings *settings,
                                          const QQuick3DNode *localFrame) const
{
    if (settings == nullptr || !canMapToWorld(localFrame))
        return;

    auto *sixDOF = JPH::DynamicCast<JPH::SixDOFConstraintSettings>(settings);
    if (sixDOF == nullptr)
        return;

    const QQuaternion rotation = localFrame->sceneRotation();
    mapPositionToWorld(sixDOF->mPosition1, localFrame);
    mapPositionToWorld(sixDOF->mPosition2, localFrame);
    mapDirectionToWorld(sixDOF->mAxisX1, rotation);
    mapDirectionToWorld(sixDOF->mAxisY1, rotation);
    mapDirectionToWorld(sixDOF->mAxisX2, rotation);
    mapDirectionToWorld(sixDOF->mAxisY2, rotation);
}

SixDOFConstraint::SixDOFConstraint(QObject *parent)
    : AbstractTwoBodyPhysicsConstraint(parent)
{
    setSettings(new SixDOFConstraintSettings(this));
}

SixDOFConstraint::~SixDOFConstraint() = default;

SixDOFConstraintSettings *SixDOFConstraint::settings() const
{
    return m_settings;
}

void SixDOFConstraint::setSettings(SixDOFConstraintSettings *settings)
{
    if (m_settings == settings)
        return;

    if (m_settings != nullptr)
        m_settings->disconnect(this);

    m_settings = settings;

    if (m_settings != nullptr) {
        QObject::connect(m_settings, &AbstractPhysicsConstraintSettings::changed, this,
                         [this] { markJoltObjectDirty(); });
        QObject::connect(m_settings, &QObject::destroyed, this, [this](QObject *obj) {
            if (m_settings == obj)
                setSettings(nullptr);
        });
    }

    markJoltObjectDirty();
    emit settingsChanged(m_settings);
}

JPH::SixDOFConstraint *SixDOFConstraint::joltConstraint() const
{
    return static_cast<JPH::SixDOFConstraint *>(m_constraint);
}

void SixDOFConstraint::setTranslationLimits(const QVector3D &limitsMin, const QVector3D &limitsMax)
{
    if (auto *constraint = joltConstraint()) {
        constraint->SetTranslationLimits(PhysicsUtils::toJoltType(limitsMin),
                                         PhysicsUtils::toJoltType(limitsMax));
    }
}

void SixDOFConstraint::setRotationLimits(const QVector3D &limitsMin, const QVector3D &limitsMax)
{
    if (auto *constraint = joltConstraint()) {
        constraint->SetRotationLimits(toRotationLimitsVec3(limitsMin),
                                      toRotationLimitsVec3(limitsMax));
    }
}

bool SixDOFConstraint::isFixedAxis(Axis axis) const
{
    auto *constraint = joltConstraint();
    return constraint ? constraint->IsFixedAxis(toJoltAxis(axis)) : false;
}

bool SixDOFConstraint::isFreeAxis(Axis axis) const
{
    auto *constraint = joltConstraint();
    return constraint ? constraint->IsFreeAxis(toJoltAxis(axis)) : false;
}

void SixDOFConstraint::setMaxFriction(Axis axis, float friction)
{
    if (auto *constraint = joltConstraint())
        constraint->SetMaxFriction(toJoltAxis(axis), friction);
}

float SixDOFConstraint::getMaxFriction(Axis axis) const
{
    auto *constraint = joltConstraint();
    return constraint ? constraint->GetMaxFriction(toJoltAxis(axis)) : 0.0f;
}

void SixDOFConstraint::setMotorState(Axis axis, MotorState state)
{
    if (auto *constraint = joltConstraint())
        constraint->SetMotorState(toJoltAxis(axis), static_cast<JPH::EMotorState>(state));
}

SixDOFConstraint::MotorState SixDOFConstraint::getMotorState(Axis axis) const
{
    auto *constraint = joltConstraint();
    if (constraint == nullptr)
        return MotorState::Off;
    return static_cast<MotorState>(constraint->GetMotorState(toJoltAxis(axis)));
}

void SixDOFConstraint::setTargetVelocityCS(const QVector3D &velocity)
{
    if (auto *constraint = joltConstraint())
        constraint->SetTargetVelocityCS(PhysicsUtils::toJoltType(velocity));
}

QVector3D SixDOFConstraint::getTargetVelocityCS() const
{
    auto *constraint = joltConstraint();
    return constraint ? PhysicsUtils::toQtType(constraint->GetTargetVelocityCS()) : QVector3D();
}

void SixDOFConstraint::setTargetAngularVelocityCS(const QVector3D &angularVelocity)
{
    if (auto *constraint = joltConstraint())
        constraint->SetTargetAngularVelocityCS(PhysicsUtils::toJoltType(angularVelocity));
}

QVector3D SixDOFConstraint::getTargetAngularVelocityCS() const
{
    auto *constraint = joltConstraint();
    return constraint ? PhysicsUtils::toQtType(constraint->GetTargetAngularVelocityCS()) : QVector3D();
}

void SixDOFConstraint::setTargetPositionCS(const QVector3D &position)
{
    if (auto *constraint = joltConstraint())
        constraint->SetTargetPositionCS(PhysicsUtils::toJoltType(position));
}

QVector3D SixDOFConstraint::getTargetPositionCS() const
{
    auto *constraint = joltConstraint();
    return constraint ? PhysicsUtils::toQtType(constraint->GetTargetPositionCS()) : QVector3D();
}

void SixDOFConstraint::setTargetOrientationCS(const QQuaternion &orientation)
{
    if (auto *constraint = joltConstraint())
        constraint->SetTargetOrientationCS(PhysicsUtils::toJoltType(orientation));
}

QQuaternion SixDOFConstraint::getTargetOrientationCS() const
{
    auto *constraint = joltConstraint();
    return constraint ? PhysicsUtils::toQtType(constraint->GetTargetOrientationCS()) : QQuaternion();
}

void SixDOFConstraint::setTargetOrientationBS(const QQuaternion &orientation)
{
    if (auto *constraint = joltConstraint())
        constraint->SetTargetOrientationBS(PhysicsUtils::toJoltType(orientation));
}

QQuaternion SixDOFConstraint::getRotationInConstraintSpace() const
{
    auto *constraint = joltConstraint();
    return constraint ? PhysicsUtils::toQtType(constraint->GetRotationInConstraintSpace()) : QQuaternion();
}

void SixDOFConstraint::updateJoltObject()
{
    cleanup();

    if (m_jolt == nullptr || !joltBodiesReady() || m_settings == nullptr)
        return;

    const JPH::Ref<JPH::TwoBodyConstraintSettings> settings =
            m_settings->createJoltTwoBodyConstraintSettings();
    m_constraint = settings->Create(*joltBody1(), *joltBody2());
    m_jolt->AddConstraint(m_constraint);
}

QT_END_NAMESPACE
