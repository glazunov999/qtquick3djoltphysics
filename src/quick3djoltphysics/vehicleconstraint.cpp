#include "vehicleconstraint_p.h"
#include "physicsutils_p.h"

#include <QtMath>

#include <Jolt/Physics/PhysicsSystem.h>
#include <Jolt/Physics/Vehicle/VehicleCollisionTester.h>

QT_BEGIN_NAMESPACE

VehicleAntiRollBarSettings::VehicleAntiRollBarSettings(QObject *parent)
    : QObject(parent)
{
}

int VehicleAntiRollBarSettings::leftWheel() const
{
    return m_leftWheel;
}

void VehicleAntiRollBarSettings::setLeftWheel(int leftWheel)
{
    if (m_leftWheel == leftWheel)
        return;
    m_leftWheel = leftWheel;
    emit leftWheelChanged(m_leftWheel);
    emit changed();
}

int VehicleAntiRollBarSettings::rightWheel() const
{
    return m_rightWheel;
}

void VehicleAntiRollBarSettings::setRightWheel(int rightWheel)
{
    if (m_rightWheel == rightWheel)
        return;
    m_rightWheel = rightWheel;
    emit rightWheelChanged(m_rightWheel);
    emit changed();
}

float VehicleAntiRollBarSettings::stiffness() const
{
    return m_stiffness;
}

void VehicleAntiRollBarSettings::setStiffness(float stiffness)
{
    if (qFuzzyCompare(m_stiffness, stiffness))
        return;
    m_stiffness = stiffness;
    emit stiffnessChanged(m_stiffness);
    emit changed();
}

JPH::VehicleAntiRollBar VehicleAntiRollBarSettings::createJoltAntiRollBar() const
{
    JPH::VehicleAntiRollBar bar;
    bar.mLeftWheel = m_leftWheel;
    bar.mRightWheel = m_rightWheel;
    bar.mStiffness = m_stiffness;
    return bar;
}

VehicleConstraintSettings::VehicleConstraintSettings(QObject *parent)
    : AbstractPhysicsConstraintSettings(parent)
{
    setController(new WheeledVehicleControllerSettings(this));
}

QVector3D VehicleConstraintSettings::up() const
{
    return m_up;
}

void VehicleConstraintSettings::setUp(const QVector3D &up)
{
    if (m_up == up)
        return;
    m_up = up;
    emit upChanged(m_up);
    emit changed();
}

QVector3D VehicleConstraintSettings::forward() const
{
    return m_forward;
}

void VehicleConstraintSettings::setForward(const QVector3D &forward)
{
    if (m_forward == forward)
        return;
    m_forward = forward;
    emit forwardChanged(m_forward);
    emit changed();
}

float VehicleConstraintSettings::maxPitchRollAngle() const
{
    return m_maxPitchRollAngle;
}

void VehicleConstraintSettings::setMaxPitchRollAngle(float maxPitchRollAngle)
{
    if (qFuzzyCompare(m_maxPitchRollAngle, maxPitchRollAngle))
        return;
    m_maxPitchRollAngle = maxPitchRollAngle;
    emit maxPitchRollAngleChanged(m_maxPitchRollAngle);
}

QQmlListProperty<WheelSettings> VehicleConstraintSettings::wheels()
{
    return { this, nullptr, &VehicleConstraintSettings::appendWheel, &VehicleConstraintSettings::wheelCount,
             &VehicleConstraintSettings::wheelAt, &VehicleConstraintSettings::clearWheels,
             &VehicleConstraintSettings::replaceWheel, &VehicleConstraintSettings::removeLastWheel };
}

QQmlListProperty<VehicleAntiRollBarSettings> VehicleConstraintSettings::antiRollBars()
{
    return { this, nullptr, &VehicleConstraintSettings::appendAntiRollBar, &VehicleConstraintSettings::antiRollBarCount,
             &VehicleConstraintSettings::antiRollBarAt, &VehicleConstraintSettings::clearAntiRollBars,
             &VehicleConstraintSettings::replaceAntiRollBar, &VehicleConstraintSettings::removeLastAntiRollBar };
}

VehicleControllerSettings *VehicleConstraintSettings::controller() const
{
    return m_controller;
}

void VehicleConstraintSettings::setController(VehicleControllerSettings *controller)
{
    if (m_controller == controller)
        return;
    if (m_controller != nullptr)
        m_controller->disconnect(this);
    m_controller = controller;
    if (m_controller != nullptr) {
        QObject::connect(m_controller, &VehicleControllerSettings::changed, this, &VehicleConstraintSettings::changed);
        QObject::connect(m_controller, &QObject::destroyed, this, [this](QObject *obj) {
            if (m_controller == obj)
                setController(nullptr);
        });
    }
    emit controllerChanged(m_controller);
    emit changed();
}

JPH::Ref<JPH::ConstraintSettings> VehicleConstraintSettings::createJoltConstraintSettings() const
{
    return static_cast<JPH::ConstraintSettings *>(createJoltVehicleConstraintSettings().GetPtr());
}

JPH::Ref<JPH::VehicleConstraintSettings> VehicleConstraintSettings::createJoltVehicleConstraintSettings() const
{
    auto *settings = new JPH::VehicleConstraintSettings;
    applyBaseSettings(*settings);
    settings->mUp = PhysicsUtils::toJoltType(m_up);
    settings->mForward = PhysicsUtils::toJoltType(m_forward);
    settings->mMaxPitchRollAngle = qDegreesToRadians(m_maxPitchRollAngle);
    settings->mWheels.clear();
    for (WheelSettings *wheel : m_wheels) {
        if (wheel != nullptr)
            settings->mWheels.push_back(wheel->createJoltWheelSettings());
    }
    settings->mAntiRollBars.clear();
    for (VehicleAntiRollBarSettings *bar : m_antiRollBars) {
        if (bar != nullptr)
            settings->mAntiRollBars.push_back(bar->createJoltAntiRollBar());
    }
    if (m_controller != nullptr)
        settings->mController = m_controller->createJoltControllerSettings();
    return settings;
}

void VehicleConstraintSettings::connectWheel(WheelSettings *wheel)
{
    if (wheel == nullptr)
        return;
    QObject::connect(wheel, &WheelSettings::changed, this, &VehicleConstraintSettings::changed);
    QObject::connect(wheel, &QObject::destroyed, this, [this](QObject *obj) {
        if (m_wheels.removeAll(static_cast<WheelSettings *>(obj)) > 0)
            emit changed();
    });
}

void VehicleConstraintSettings::connectAntiRollBar(VehicleAntiRollBarSettings *bar)
{
    if (bar == nullptr)
        return;
    QObject::connect(bar, &VehicleAntiRollBarSettings::changed, this, &VehicleConstraintSettings::changed);
    QObject::connect(bar, &QObject::destroyed, this, [this](QObject *obj) {
        if (m_antiRollBars.removeAll(static_cast<VehicleAntiRollBarSettings *>(obj)) > 0)
            emit changed();
    });
}

void VehicleConstraintSettings::appendWheel(QQmlListProperty<WheelSettings> *list, WheelSettings *wheel)
{
    auto *self = static_cast<VehicleConstraintSettings *>(list->object);
    if (wheel == nullptr)
        return;
    self->m_wheels.append(wheel);
    self->connectWheel(wheel);
    emit self->changed();
}

qsizetype VehicleConstraintSettings::wheelCount(QQmlListProperty<WheelSettings> *list)
{
    return static_cast<VehicleConstraintSettings *>(list->object)->m_wheels.size();
}

WheelSettings *VehicleConstraintSettings::wheelAt(QQmlListProperty<WheelSettings> *list, qsizetype index)
{
    return static_cast<VehicleConstraintSettings *>(list->object)->m_wheels.at(index);
}

void VehicleConstraintSettings::clearWheels(QQmlListProperty<WheelSettings> *list)
{
    auto *self = static_cast<VehicleConstraintSettings *>(list->object);
    for (WheelSettings *wheel : std::as_const(self->m_wheels)) {
        if (wheel != nullptr)
            wheel->disconnect(self);
    }
    self->m_wheels.clear();
    emit self->changed();
}

void VehicleConstraintSettings::replaceWheel(QQmlListProperty<WheelSettings> *list, qsizetype index,
                                             WheelSettings *wheel)
{
    auto *self = static_cast<VehicleConstraintSettings *>(list->object);
    if (index < 0 || index >= self->m_wheels.size())
        return;
    WheelSettings *previous = self->m_wheels.at(index);
    if (previous == wheel)
        return;
    if (previous != nullptr)
        previous->disconnect(self);
    self->m_wheels[index] = wheel;
    self->connectWheel(wheel);
    emit self->changed();
}

void VehicleConstraintSettings::removeLastWheel(QQmlListProperty<WheelSettings> *list)
{
    auto *self = static_cast<VehicleConstraintSettings *>(list->object);
    if (self->m_wheels.isEmpty())
        return;
    WheelSettings *wheel = self->m_wheels.takeLast();
    if (wheel != nullptr)
        wheel->disconnect(self);
    emit self->changed();
}

void VehicleConstraintSettings::appendAntiRollBar(QQmlListProperty<VehicleAntiRollBarSettings> *list,
                                                  VehicleAntiRollBarSettings *bar)
{
    auto *self = static_cast<VehicleConstraintSettings *>(list->object);
    if (bar == nullptr)
        return;
    self->m_antiRollBars.append(bar);
    self->connectAntiRollBar(bar);
    emit self->changed();
}

qsizetype VehicleConstraintSettings::antiRollBarCount(QQmlListProperty<VehicleAntiRollBarSettings> *list)
{
    return static_cast<VehicleConstraintSettings *>(list->object)->m_antiRollBars.size();
}

VehicleAntiRollBarSettings *VehicleConstraintSettings::antiRollBarAt(
        QQmlListProperty<VehicleAntiRollBarSettings> *list, qsizetype index)
{
    return static_cast<VehicleConstraintSettings *>(list->object)->m_antiRollBars.at(index);
}

void VehicleConstraintSettings::clearAntiRollBars(QQmlListProperty<VehicleAntiRollBarSettings> *list)
{
    auto *self = static_cast<VehicleConstraintSettings *>(list->object);
    for (VehicleAntiRollBarSettings *bar : std::as_const(self->m_antiRollBars)) {
        if (bar != nullptr)
            bar->disconnect(self);
    }
    self->m_antiRollBars.clear();
    emit self->changed();
}

void VehicleConstraintSettings::replaceAntiRollBar(QQmlListProperty<VehicleAntiRollBarSettings> *list,
                                                   qsizetype index, VehicleAntiRollBarSettings *bar)
{
    auto *self = static_cast<VehicleConstraintSettings *>(list->object);
    if (index < 0 || index >= self->m_antiRollBars.size())
        return;
    VehicleAntiRollBarSettings *previous = self->m_antiRollBars.at(index);
    if (previous == bar)
        return;
    if (previous != nullptr)
        previous->disconnect(self);
    self->m_antiRollBars[index] = bar;
    self->connectAntiRollBar(bar);
    emit self->changed();
}

void VehicleConstraintSettings::removeLastAntiRollBar(QQmlListProperty<VehicleAntiRollBarSettings> *list)
{
    auto *self = static_cast<VehicleConstraintSettings *>(list->object);
    if (self->m_antiRollBars.isEmpty())
        return;
    VehicleAntiRollBarSettings *bar = self->m_antiRollBars.takeLast();
    if (bar != nullptr)
        bar->disconnect(self);
    emit self->changed();
}

VehicleConstraint::VehicleConstraint(QObject *parent)
    : AbstractPhysicsConstraint(parent)
{
    setSettings(new VehicleConstraintSettings(this));
}

VehicleConstraint::~VehicleConstraint()
{
    cleanup();
}

Body *VehicleConstraint::body() const
{
    return m_body;
}

void VehicleConstraint::setBody(Body *body)
{
    if (m_body == body)
        return;

    if (m_body)
        m_body->disconnect(this);
    if (body)
        connect(body, &QObject::destroyed, this, &VehicleConstraint::onBodyDestroyed);

    m_body = body;
    if (m_body != nullptr) {
        QObject::connect(m_body, &Body::bodyIDChanged, this, [this] { markJoltObjectDirty(); });
    }

    markJoltObjectDirty();
    emit bodyChanged(m_body);
}

void VehicleConstraint::onBodyDestroyed(QObject *body)
{
    if (!body)
        return;
    body->disconnect(this);
    if (m_body == body)
        setBody(nullptr);
}

VehicleConstraintSettings *VehicleConstraint::settings() const
{
    return m_settings;
}

void VehicleConstraint::setSettings(VehicleConstraintSettings *settings)
{
    if (m_settings == settings)
        return;

    if (m_settings != nullptr)
        m_settings->disconnect(this);

    m_settings = settings;

    if (m_settings != nullptr) {
        QObject::connect(m_settings, &AbstractPhysicsConstraintSettings::changed, this,
                         [this] { markJoltObjectDirty(); });
        QObject::connect(m_settings, &VehicleConstraintSettings::maxPitchRollAngleChanged, this,
                         [this] { applyMaxPitchRollAngle(); });
        QObject::connect(m_settings, &QObject::destroyed, this, [this](QObject *obj) {
            if (m_settings == obj)
                setSettings(nullptr);
        });
    }

    markJoltObjectDirty();
    emit settingsChanged(m_settings);
}

int VehicleConstraint::collisionTesterObjectLayer() const
{
    return m_collisionTesterObjectLayer;
}

void VehicleConstraint::setCollisionTesterObjectLayer(int collisionTesterObjectLayer)
{
    if (m_collisionTesterObjectLayer == collisionTesterObjectLayer)
        return;
    m_collisionTesterObjectLayer = collisionTesterObjectLayer;
    updateCollisionTester();
    emit collisionTesterObjectLayerChanged(m_collisionTesterObjectLayer);
}

VehicleConstraint::CollisionTester VehicleConstraint::collisionTester() const
{
    return m_collisionTester;
}

void VehicleConstraint::setCollisionTester(CollisionTester collisionTester)
{
    if (m_collisionTester == collisionTester)
        return;
    m_collisionTester = collisionTester;
    updateCollisionTester();
    emit collisionTesterChanged(m_collisionTester);
}

float VehicleConstraint::collisionTesterDiameter() const
{
    return m_collisionTesterDiameter;
}

void VehicleConstraint::setCollisionTesterDiameter(float collisionTesterDiameter)
{
    if (qFuzzyCompare(m_collisionTesterDiameter, collisionTesterDiameter))
        return;
    m_collisionTesterDiameter = collisionTesterDiameter;
    updateCollisionTester();
    emit collisionTesterDiameterChanged(m_collisionTesterDiameter);
}

float VehicleConstraint::collisionTesterConvexRadiusFraction() const
{
    return m_collisionTesterConvexRadiusFraction;
}

void VehicleConstraint::setCollisionTesterConvexRadiusFraction(float collisionTesterConvexRadiusFraction)
{
    if (qFuzzyCompare(m_collisionTesterConvexRadiusFraction, collisionTesterConvexRadiusFraction))
        return;
    m_collisionTesterConvexRadiusFraction = collisionTesterConvexRadiusFraction;
    updateCollisionTester();
    emit collisionTesterConvexRadiusFractionChanged(m_collisionTesterConvexRadiusFraction);
}

QVector3D VehicleConstraint::collisionTesterUp() const
{
    return m_collisionTesterUp;
}

void VehicleConstraint::setCollisionTesterUp(const QVector3D &collisionTesterUp)
{
    if (m_collisionTesterUp == collisionTesterUp)
        return;
    m_collisionTesterUp = collisionTesterUp;
    updateCollisionTester();
    emit collisionTesterUpChanged(m_collisionTesterUp);
}

float VehicleConstraint::collisionTesterMaxSlopeAngle() const
{
    return m_collisionTesterMaxSlopeAngle;
}

void VehicleConstraint::setCollisionTesterMaxSlopeAngle(float collisionTesterMaxSlopeAngle)
{
    if (qFuzzyCompare(m_collisionTesterMaxSlopeAngle, collisionTesterMaxSlopeAngle))
        return;
    m_collisionTesterMaxSlopeAngle = collisionTesterMaxSlopeAngle;
    updateCollisionTester();
    emit collisionTesterMaxSlopeAngleChanged(m_collisionTesterMaxSlopeAngle);
}

VehicleController *VehicleConstraint::controller() const
{
    return m_controller;
}

QQmlListProperty<Wheel> VehicleConstraint::wheels()
{
    return { this, nullptr, &VehicleConstraint::wheelsCount, &VehicleConstraint::wheelsAt };
}

qsizetype VehicleConstraint::wheelsCount(QQmlListProperty<Wheel> *list)
{
    return static_cast<VehicleConstraint *>(list->object)->m_wheels.size();
}

Wheel *VehicleConstraint::wheelsAt(QQmlListProperty<Wheel> *list, qsizetype index)
{
    return static_cast<VehicleConstraint *>(list->object)->m_wheels.at(index);
}

QVector3D VehicleConstraint::localForward() const
{
    if (m_vehicleConstraint == nullptr)
        return m_settings != nullptr ? m_settings->forward() : QVector3D(0, 0, 1);
    return PhysicsUtils::toQtType(m_vehicleConstraint->GetLocalForward());
}

QVector3D VehicleConstraint::localUp() const
{
    if (m_vehicleConstraint == nullptr)
        return m_settings != nullptr ? m_settings->up() : QVector3D(0, 1, 0);
    return PhysicsUtils::toQtType(m_vehicleConstraint->GetLocalUp());
}

QVector3D VehicleConstraint::getWorldUp() const
{
    if (m_vehicleConstraint == nullptr)
        return QVector3D(0, 1, 0);
    return PhysicsUtils::toQtType(m_vehicleConstraint->GetWorldUp());
}

QVector3D VehicleConstraint::gravityOverride() const
{
    if (m_vehicleConstraint == nullptr)
        return {};
    return PhysicsUtils::toQtType(m_vehicleConstraint->GetGravityOverride());
}

void VehicleConstraint::setGravityOverride(const QVector3D &gravityOverride)
{
    if (m_vehicleConstraint == nullptr)
        return;

    const bool wasOverridden = m_vehicleConstraint->IsGravityOverridden();
    const QVector3D previousOverride = PhysicsUtils::toQtType(m_vehicleConstraint->GetGravityOverride());

    m_vehicleConstraint->OverrideGravity(PhysicsUtils::toJoltType(gravityOverride));

    const QVector3D currentOverride = PhysicsUtils::toQtType(m_vehicleConstraint->GetGravityOverride());
    if (previousOverride != currentOverride)
        emit gravityOverrideChanged(currentOverride);

    const bool isOverridden = m_vehicleConstraint->IsGravityOverridden();
    if (wasOverridden != isOverridden)
        emit gravityOverriddenChanged(isOverridden);
}

void VehicleConstraint::resetGravityOverride()
{
    if (m_vehicleConstraint == nullptr || !m_vehicleConstraint->IsGravityOverridden())
        return;

    const QVector3D previousOverride = PhysicsUtils::toQtType(m_vehicleConstraint->GetGravityOverride());

    m_vehicleConstraint->ResetGravityOverride();

    const QVector3D currentOverride = PhysicsUtils::toQtType(m_vehicleConstraint->GetGravityOverride());
    if (previousOverride != currentOverride)
        emit gravityOverrideChanged(currentOverride);

    if (!m_vehicleConstraint->IsGravityOverridden())
        emit gravityOverriddenChanged(false);
}

bool VehicleConstraint::gravityOverridden() const
{
    if (m_vehicleConstraint == nullptr)
        return false;
    return m_vehicleConstraint->IsGravityOverridden();
}

QMatrix4x4 VehicleConstraint::getWheelLocalTransform(int wheelIndex, const QVector3D &wheelRight,
                                                     const QVector3D &wheelUp) const
{
    if (m_vehicleConstraint == nullptr || wheelIndex < 0
        || wheelIndex >= int(m_vehicleConstraint->GetWheels().size())) {
        return {};
    }

    return PhysicsUtils::toQtType(m_vehicleConstraint->GetWheelLocalTransform(
            uint(wheelIndex), PhysicsUtils::toJoltType(wheelRight), PhysicsUtils::toJoltType(wheelUp)));
}

QVector3D VehicleConstraint::getWheelLocalPosition(int wheelIndex, const QVector3D &wheelRight,
                                                   const QVector3D &wheelUp) const
{
    if (m_vehicleConstraint == nullptr || wheelIndex < 0
        || wheelIndex >= int(m_vehicleConstraint->GetWheels().size())) {
        return {};
    }

    const JPH::Mat44 transform = m_vehicleConstraint->GetWheelLocalTransform(
            uint(wheelIndex), PhysicsUtils::toJoltType(wheelRight), PhysicsUtils::toJoltType(wheelUp));
    return PhysicsUtils::toQtType(transform.GetTranslation());
}

QQuaternion VehicleConstraint::getWheelLocalRotation(int wheelIndex, const QVector3D &wheelRight,
                                                     const QVector3D &wheelUp) const
{
    if (m_vehicleConstraint == nullptr || wheelIndex < 0
        || wheelIndex >= int(m_vehicleConstraint->GetWheels().size())) {
        return {};
    }

    const JPH::Mat44 transform = m_vehicleConstraint->GetWheelLocalTransform(
            uint(wheelIndex), PhysicsUtils::toJoltType(wheelRight), PhysicsUtils::toJoltType(wheelUp));
    return PhysicsUtils::toQtType(transform.GetQuaternion());
}

QList<QVector3D> VehicleConstraint::getWheelLocalBasis(int wheelIndex) const
{
    if (m_vehicleConstraint == nullptr || wheelIndex < 0
        || wheelIndex >= int(m_vehicleConstraint->GetWheels().size())) {
        return {};
    }

    JPH::Vec3 forward, up, right;
    m_vehicleConstraint->GetWheelLocalBasis(m_vehicleConstraint->GetWheel(uint(wheelIndex)), forward, up, right);
    return { PhysicsUtils::toQtType(forward), PhysicsUtils::toQtType(up), PhysicsUtils::toQtType(right) };
}

QMatrix4x4 VehicleConstraint::getWheelWorldTransform(int wheelIndex, const QVector3D &wheelRight,
                                                     const QVector3D &wheelUp) const
{
    if (m_vehicleConstraint == nullptr || wheelIndex < 0
        || wheelIndex >= int(m_vehicleConstraint->GetWheels().size())) {
        return {};
    }

    return PhysicsUtils::toQtType(m_vehicleConstraint->GetWheelWorldTransform(
            uint(wheelIndex), PhysicsUtils::toJoltType(wheelRight), PhysicsUtils::toJoltType(wheelUp)));
}

QVector3D VehicleConstraint::getWheelPosition(int wheelIndex, const QVector3D &wheelRight,
                                              const QVector3D &wheelUp) const
{
    if (m_vehicleConstraint == nullptr || wheelIndex < 0
        || wheelIndex >= int(m_vehicleConstraint->GetWheels().size())) {
        return {};
    }

    const JPH::RMat44 transform = m_vehicleConstraint->GetWheelWorldTransform(
            uint(wheelIndex), PhysicsUtils::toJoltType(wheelRight), PhysicsUtils::toJoltType(wheelUp));
    return PhysicsUtils::toQtType(transform.GetTranslation());
}

QQuaternion VehicleConstraint::getWheelRotation(int wheelIndex, const QVector3D &wheelRight,
                                                const QVector3D &wheelUp) const
{
    if (m_vehicleConstraint == nullptr || wheelIndex < 0
        || wheelIndex >= int(m_vehicleConstraint->GetWheels().size())) {
        return {};
    }

    const JPH::RMat44 transform = m_vehicleConstraint->GetWheelWorldTransform(
            uint(wheelIndex), PhysicsUtils::toJoltType(wheelRight), PhysicsUtils::toJoltType(wheelUp));
    return PhysicsUtils::toQtType(transform.GetQuaternion());
}

float VehicleConstraint::getWheelRotationAngle(int wheelIndex) const
{
    if (m_vehicleConstraint == nullptr || wheelIndex < 0
        || wheelIndex >= int(m_vehicleConstraint->GetWheels().size())) {
        return 0.0f;
    }
    return qRadiansToDegrees(m_vehicleConstraint->GetWheel(uint(wheelIndex))->GetRotationAngle());
}

float VehicleConstraint::getWheelSteerAngle(int wheelIndex) const
{
    if (m_vehicleConstraint == nullptr || wheelIndex < 0
        || wheelIndex >= int(m_vehicleConstraint->GetWheels().size())) {
        return 0.0f;
    }
    return qRadiansToDegrees(m_vehicleConstraint->GetWheel(uint(wheelIndex))->GetSteerAngle());
}

bool VehicleConstraint::isWheelInContact(int wheelIndex) const
{
    if (m_vehicleConstraint == nullptr || wheelIndex < 0
        || wheelIndex >= int(m_vehicleConstraint->GetWheels().size())) {
        return false;
    }
    return m_vehicleConstraint->GetWheel(uint(wheelIndex))->HasContact();
}

int VehicleConstraint::wheelCount() const
{
    return m_wheels.size();
}

void VehicleConstraint::updateJoltObject()
{
    const int previousWheelCount = wheelCount();
    cleanup();

    if (m_jolt == nullptr || m_body == nullptr || m_body->m_body == nullptr || m_settings == nullptr) {
        if (previousWheelCount != 0)
            emit wheelCountChanged(0);
        return;
    }

    const JPH::Ref<JPH::VehicleConstraintSettings> settings = m_settings->createJoltVehicleConstraintSettings();
    m_vehicleConstraint = new JPH::VehicleConstraint(*m_body->m_body, *settings);
    m_constraint = m_vehicleConstraint;
    m_vehicleConstraint->SetVehicleCollisionTester(createCollisionTester());
    recreateController();
    recreateWheels();

    m_jolt->AddConstraint(m_vehicleConstraint);
    m_jolt->AddStepListener(m_vehicleConstraint);

    const int currentWheelCount = wheelCount();
    if (previousWheelCount != currentWheelCount)
        emit wheelCountChanged(currentWheelCount);
}

void VehicleConstraint::cleanup()
{
    if (m_controller != nullptr)
        m_controller->unbindJoltController();

    clearWheels();

    if (m_vehicleConstraint != nullptr && m_jolt != nullptr) {
        m_jolt->RemoveStepListener(m_vehicleConstraint);
        m_jolt->RemoveConstraint(m_vehicleConstraint);
    }
    m_vehicleConstraint = nullptr;
    m_constraint = nullptr;
}

void VehicleConstraint::sync()
{
    for (Wheel *wheel : std::as_const(m_wheels))
        wheel->sync();
    if (m_controller != nullptr)
        m_controller->sync();
}

void VehicleConstraint::clearWheels()
{
    if (m_wheels.isEmpty())
        return;

    for (Wheel *wheel : std::as_const(m_wheels)) {
        wheel->unbind();
        delete wheel;
    }
    m_wheels.clear();
    emit wheelsChanged();
}

void VehicleConstraint::recreateWheels()
{
    clearWheels();

    VehicleControllerSettings *controllerSettings = m_settings->controller();
    if (controllerSettings == nullptr || m_vehicleConstraint == nullptr)
        return;

    const JPH::Wheels &joltWheels = m_vehicleConstraint->GetWheels();
    m_wheels.reserve(int(joltWheels.size()));
    for (uint i = 0; i < joltWheels.size(); ++i) {
        Wheel *wheel = controllerSettings->createWheel(this);
        wheel->bind(joltWheels[i], m_vehicleConstraint, int(i));
        m_wheels.append(wheel);
    }

    if (!m_wheels.isEmpty())
        emit wheelsChanged();
}

void VehicleConstraint::recreateController()
{
    VehicleControllerSettings *controllerSettings = m_settings->controller();
    if (controllerSettings == nullptr) {
        if (m_controller != nullptr) {
            delete m_controller;
            m_controller = nullptr;
            emit controllerChanged(m_controller);
        }
        return;
    }

    const bool recreated = m_controller == nullptr || !controllerSettings->matchesController(m_controller);
    if (recreated) {
        delete m_controller;
        m_controller = controllerSettings->createController(this);
    }

    m_controller->bindJoltController(m_vehicleConstraint->GetController());

    if (recreated)
        emit controllerChanged(m_controller);
}

void VehicleConstraint::updateCollisionTester()
{
    if (m_vehicleConstraint == nullptr)
        return;
    m_vehicleConstraint->SetVehicleCollisionTester(createCollisionTester());
}

void VehicleConstraint::applyMaxPitchRollAngle()
{
    if (m_vehicleConstraint == nullptr || m_settings == nullptr)
        return;
    m_vehicleConstraint->SetMaxPitchRollAngle(qDegreesToRadians(m_settings->maxPitchRollAngle()));
}

JPH::RefConst<JPH::VehicleCollisionTester> VehicleConstraint::createCollisionTester() const
{
    const JPH::ObjectLayer layer = JPH::ObjectLayer(m_collisionTesterObjectLayer);
    const JPH::Vec3 up = PhysicsUtils::toJoltType(m_collisionTesterUp);
    const float maxSlopeAngle = qDegreesToRadians(m_collisionTesterMaxSlopeAngle);

    switch (m_collisionTester) {
    case CollisionTester::CastSphere:
        return new JPH::VehicleCollisionTesterCastSphere(layer, 0.5f * m_collisionTesterDiameter, up, maxSlopeAngle);
    case CollisionTester::CastCylinder:
        return new JPH::VehicleCollisionTesterCastCylinder(
                layer, qBound(0.0f, m_collisionTesterConvexRadiusFraction, 1.0f));
    case CollisionTester::Ray:
    default:
        return new JPH::VehicleCollisionTesterRay(layer, up, maxSlopeAngle);
    }
}

QT_END_NAMESPACE
