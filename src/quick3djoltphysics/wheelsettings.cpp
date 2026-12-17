#include "wheelsettings_p.h"
#include "physicsutils_p.h"

#include <QtMath>

QT_BEGIN_NAMESPACE

WheelSettings::WheelSettings(QObject *parent)
    : QObject(parent)
{
    auto *spring = new SpringSettings(this);
    spring->setMode(SpringSettings::SpringMode::FrequencyAndDamping);
    spring->setFrequency(1.5f);
    spring->setDamping(0.5f);
    setSuspensionSpring(spring);
}

WheelSettings::~WheelSettings() = default;

QVector3D WheelSettings::position() const
{
    return m_position;
}

void WheelSettings::setPosition(const QVector3D &position)
{
    if (m_position == position)
        return;
    m_position = position;
    emit positionChanged(m_position);
    emit changed();
}

QVector3D WheelSettings::suspensionForcePoint() const
{
    return m_suspensionForcePoint;
}

void WheelSettings::setSuspensionForcePoint(const QVector3D &suspensionForcePoint)
{
    if (m_suspensionForcePoint == suspensionForcePoint)
        return;
    m_suspensionForcePoint = suspensionForcePoint;
    emit suspensionForcePointChanged(m_suspensionForcePoint);
    emit changed();
}

QVector3D WheelSettings::suspensionDirection() const
{
    return m_suspensionDirection;
}

void WheelSettings::setSuspensionDirection(const QVector3D &suspensionDirection)
{
    if (m_suspensionDirection == suspensionDirection)
        return;
    m_suspensionDirection = suspensionDirection;
    emit suspensionDirectionChanged(m_suspensionDirection);
    emit changed();
}

QVector3D WheelSettings::steeringAxis() const
{
    return m_steeringAxis;
}

void WheelSettings::setSteeringAxis(const QVector3D &steeringAxis)
{
    if (m_steeringAxis == steeringAxis)
        return;
    m_steeringAxis = steeringAxis;
    emit steeringAxisChanged(m_steeringAxis);
    emit changed();
}

QVector3D WheelSettings::wheelUp() const
{
    return m_wheelUp;
}

void WheelSettings::setWheelUp(const QVector3D &wheelUp)
{
    if (m_wheelUp == wheelUp)
        return;
    m_wheelUp = wheelUp;
    emit wheelUpChanged(m_wheelUp);
    emit changed();
}

QVector3D WheelSettings::wheelForward() const
{
    return m_wheelForward;
}

void WheelSettings::setWheelForward(const QVector3D &wheelForward)
{
    if (m_wheelForward == wheelForward)
        return;
    m_wheelForward = wheelForward;
    emit wheelForwardChanged(m_wheelForward);
    emit changed();
}

float WheelSettings::suspensionMinLength() const
{
    return m_suspensionMinLength;
}

void WheelSettings::setSuspensionMinLength(float suspensionMinLength)
{
    if (qFuzzyCompare(m_suspensionMinLength, suspensionMinLength))
        return;
    m_suspensionMinLength = suspensionMinLength;
    emit suspensionMinLengthChanged(m_suspensionMinLength);
    emit changed();
}

float WheelSettings::suspensionMaxLength() const
{
    return m_suspensionMaxLength;
}

void WheelSettings::setSuspensionMaxLength(float suspensionMaxLength)
{
    if (qFuzzyCompare(m_suspensionMaxLength, suspensionMaxLength))
        return;
    m_suspensionMaxLength = suspensionMaxLength;
    emit suspensionMaxLengthChanged(m_suspensionMaxLength);
    emit changed();
}

float WheelSettings::suspensionPreloadLength() const
{
    return m_suspensionPreloadLength;
}

void WheelSettings::setSuspensionPreloadLength(float suspensionPreloadLength)
{
    if (qFuzzyCompare(m_suspensionPreloadLength, suspensionPreloadLength))
        return;
    m_suspensionPreloadLength = suspensionPreloadLength;
    emit suspensionPreloadLengthChanged(m_suspensionPreloadLength);
    emit changed();
}

SpringSettings *WheelSettings::suspensionSpring() const
{
    return m_suspensionSpring;
}

void WheelSettings::setSuspensionSpring(SpringSettings *suspensionSpring)
{
    if (m_suspensionSpring == suspensionSpring)
        return;

    if (m_suspensionSpring != nullptr)
        m_suspensionSpring->disconnect(this);

    m_suspensionSpring = suspensionSpring;

    if (m_suspensionSpring != nullptr) {
        QObject::connect(m_suspensionSpring, &SpringSettings::changed, this, &WheelSettings::changed);
        QObject::connect(m_suspensionSpring, &QObject::destroyed, this, [this](QObject *obj) {
            if (m_suspensionSpring == obj)
                setSuspensionSpring(nullptr);
        });
    }

    emit suspensionSpringChanged(m_suspensionSpring);
    emit changed();
}

float WheelSettings::radius() const
{
    return m_radius;
}

void WheelSettings::setRadius(float radius)
{
    if (qFuzzyCompare(m_radius, radius))
        return;
    m_radius = radius;
    emit radiusChanged(m_radius);
    emit changed();
}

float WheelSettings::width() const
{
    return m_width;
}

void WheelSettings::setWidth(float width)
{
    if (qFuzzyCompare(m_width, width))
        return;
    m_width = width;
    emit widthChanged(m_width);
    emit changed();
}

bool WheelSettings::enableSuspensionForcePoint() const
{
    return m_enableSuspensionForcePoint;
}

void WheelSettings::setEnableSuspensionForcePoint(bool enableSuspensionForcePoint)
{
    if (m_enableSuspensionForcePoint == enableSuspensionForcePoint)
        return;
    m_enableSuspensionForcePoint = enableSuspensionForcePoint;
    emit enableSuspensionForcePointChanged(m_enableSuspensionForcePoint);
    emit changed();
}

void WheelSettings::applyToJoltWheelSettings(JPH::WheelSettings &settings) const
{
    settings.mPosition = PhysicsUtils::toJoltType(m_position);
    settings.mSuspensionForcePoint = PhysicsUtils::toJoltType(m_suspensionForcePoint);
    settings.mSuspensionDirection = PhysicsUtils::toJoltType(m_suspensionDirection);
    settings.mSteeringAxis = PhysicsUtils::toJoltType(m_steeringAxis);
    settings.mWheelUp = PhysicsUtils::toJoltType(m_wheelUp);
    settings.mWheelForward = PhysicsUtils::toJoltType(m_wheelForward);
    settings.mSuspensionMinLength = m_suspensionMinLength;
    settings.mSuspensionMaxLength = m_suspensionMaxLength;
    settings.mSuspensionPreloadLength = m_suspensionPreloadLength;
    if (m_suspensionSpring != nullptr)
        settings.mSuspensionSpring = m_suspensionSpring->getJoltSpringSettings();
    settings.mRadius = m_radius;
    settings.mWidth = m_width;
    settings.mEnableSuspensionForcePoint = m_enableSuspensionForcePoint;
}

JPH::Ref<JPH::WheelSettings> WheelSettings::createJoltWheelSettings() const
{
    auto *settings = new JPH::WheelSettings;
    applyToJoltWheelSettings(*settings);
    return settings;
}

WheelSettingsWV::WheelSettingsWV(QObject *parent)
    : WheelSettings(parent)
{
}

WheelSettingsWV::~WheelSettingsWV() = default;

float WheelSettingsWV::inertia() const
{
    return m_inertia;
}

void WheelSettingsWV::setInertia(float inertia)
{
    if (qFuzzyCompare(m_inertia, inertia))
        return;
    m_inertia = inertia;
    emit inertiaChanged(m_inertia);
    emit changed();
}

float WheelSettingsWV::angularDamping() const
{
    return m_angularDamping;
}

void WheelSettingsWV::setAngularDamping(float angularDamping)
{
    if (qFuzzyCompare(m_angularDamping, angularDamping))
        return;
    m_angularDamping = angularDamping;
    emit angularDampingChanged(m_angularDamping);
    emit changed();
}

float WheelSettingsWV::maxSteerAngle() const
{
    return m_maxSteerAngle;
}

void WheelSettingsWV::setMaxSteerAngle(float maxSteerAngle)
{
    if (qFuzzyCompare(m_maxSteerAngle, maxSteerAngle))
        return;
    m_maxSteerAngle = maxSteerAngle;
    emit maxSteerAngleChanged(m_maxSteerAngle);
    emit changed();
}

LinearCurve *WheelSettingsWV::longitudinalFriction() const
{
    return m_longitudinalFriction;
}

void WheelSettingsWV::setLongitudinalFriction(LinearCurve *longitudinalFriction)
{
    if (m_longitudinalFriction == longitudinalFriction)
        return;

    if (m_longitudinalFriction != nullptr)
        m_longitudinalFriction->disconnect(this);

    m_longitudinalFriction = longitudinalFriction;
    connectCurve(m_longitudinalFriction);

    emit longitudinalFrictionChanged(m_longitudinalFriction);
    emit changed();
}

LinearCurve *WheelSettingsWV::lateralFriction() const
{
    return m_lateralFriction;
}

void WheelSettingsWV::setLateralFriction(LinearCurve *lateralFriction)
{
    if (m_lateralFriction == lateralFriction)
        return;

    if (m_lateralFriction != nullptr)
        m_lateralFriction->disconnect(this);

    m_lateralFriction = lateralFriction;
    connectCurve(m_lateralFriction);

    emit lateralFrictionChanged(m_lateralFriction);
    emit changed();
}

float WheelSettingsWV::maxBrakeTorque() const
{
    return m_maxBrakeTorque;
}

void WheelSettingsWV::setMaxBrakeTorque(float maxBrakeTorque)
{
    if (qFuzzyCompare(m_maxBrakeTorque, maxBrakeTorque))
        return;
    m_maxBrakeTorque = maxBrakeTorque;
    emit maxBrakeTorqueChanged(m_maxBrakeTorque);
    emit changed();
}

float WheelSettingsWV::maxHandBrakeTorque() const
{
    return m_maxHandBrakeTorque;
}

void WheelSettingsWV::setMaxHandBrakeTorque(float maxHandBrakeTorque)
{
    if (qFuzzyCompare(m_maxHandBrakeTorque, maxHandBrakeTorque))
        return;
    m_maxHandBrakeTorque = maxHandBrakeTorque;
    emit maxHandBrakeTorqueChanged(m_maxHandBrakeTorque);
    emit changed();
}

void WheelSettingsWV::connectCurve(LinearCurve *curve)
{
    if (curve == nullptr)
        return;
    QObject::connect(curve, &LinearCurve::changed, this, &WheelSettings::changed);
    QObject::connect(curve, &QObject::destroyed, this, [this, curve](QObject *obj) {
        if (obj != curve)
            return;
        if (m_longitudinalFriction == curve)
            setLongitudinalFriction(nullptr);
        else if (m_lateralFriction == curve)
            setLateralFriction(nullptr);
    });
}

JPH::Ref<JPH::WheelSettings> WheelSettingsWV::createJoltWheelSettings() const
{
    auto *settings = new JPH::WheelSettingsWV;
    applyToJoltWheelSettings(*settings);
    settings->mInertia = m_inertia;
    settings->mAngularDamping = m_angularDamping;
    settings->mMaxSteerAngle = qDegreesToRadians(m_maxSteerAngle);
    if (m_longitudinalFriction != nullptr)
        settings->mLongitudinalFriction = m_longitudinalFriction->toJoltCurve();
    if (m_lateralFriction != nullptr)
        settings->mLateralFriction = m_lateralFriction->toJoltCurve();
    settings->mMaxBrakeTorque = m_maxBrakeTorque;
    settings->mMaxHandBrakeTorque = m_maxHandBrakeTorque;
    return settings;
}

QT_END_NAMESPACE
