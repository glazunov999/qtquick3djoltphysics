#include "vehiclecontroller_p.h"
#include "vehicleconstraint_p.h"
#include "body_p.h"

QT_BEGIN_NAMESPACE

VehicleController::VehicleController(QObject *parent)
    : QObject(parent)
{
}

VehicleController::~VehicleController() = default;

void VehicleController::sync() { }

VehicleDifferential::VehicleDifferential(QObject *parent)
    : QObject(parent)
{
}

VehicleDifferential::~VehicleDifferential() = default;

void VehicleDifferential::bind(WheeledVehicleController *controller, int index)
{
    m_controller = controller;
    m_index = index;
    if (const JPH::VehicleDifferentialSettings *s = settings()) {
        m_leftWheel = s->mLeftWheel;
        m_rightWheel = s->mRightWheel;
        m_differentialRatio = s->mDifferentialRatio;
        m_leftRightSplit = s->mLeftRightSplit;
        m_limitedSlipRatio = s->mLimitedSlipRatio;
        m_engineTorqueRatio = s->mEngineTorqueRatio;
    }
}

void VehicleDifferential::unbind()
{
    m_controller = nullptr;
    m_index = -1;
}

JPH::VehicleDifferentialSettings *VehicleDifferential::settings() const
{
    if (m_controller == nullptr || m_controller->m_controller == nullptr || m_index < 0)
        return nullptr;
    auto &differentials = m_controller->m_controller->GetDifferentials();
    if (m_index >= int(differentials.size()))
        return nullptr;
    return &differentials[uint(m_index)];
}

int VehicleDifferential::leftWheel() const
{
    return m_leftWheel;
}

void VehicleDifferential::setLeftWheel(int leftWheel)
{
    if (m_leftWheel == leftWheel)
        return;
    m_leftWheel = leftWheel;
    if (JPH::VehicleDifferentialSettings *s = settings())
        s->mLeftWheel = m_leftWheel;
    emit leftWheelChanged(m_leftWheel);
}

int VehicleDifferential::rightWheel() const
{
    return m_rightWheel;
}

void VehicleDifferential::setRightWheel(int rightWheel)
{
    if (m_rightWheel == rightWheel)
        return;
    m_rightWheel = rightWheel;
    if (JPH::VehicleDifferentialSettings *s = settings())
        s->mRightWheel = m_rightWheel;
    emit rightWheelChanged(m_rightWheel);
}

float VehicleDifferential::differentialRatio() const
{
    return m_differentialRatio;
}

void VehicleDifferential::setDifferentialRatio(float differentialRatio)
{
    if (qFuzzyCompare(m_differentialRatio, differentialRatio))
        return;
    m_differentialRatio = differentialRatio;
    if (JPH::VehicleDifferentialSettings *s = settings())
        s->mDifferentialRatio = m_differentialRatio;
    emit differentialRatioChanged(m_differentialRatio);
}

float VehicleDifferential::leftRightSplit() const
{
    return m_leftRightSplit;
}

void VehicleDifferential::setLeftRightSplit(float leftRightSplit)
{
    if (qFuzzyCompare(m_leftRightSplit, leftRightSplit))
        return;
    m_leftRightSplit = leftRightSplit;
    if (JPH::VehicleDifferentialSettings *s = settings())
        s->mLeftRightSplit = m_leftRightSplit;
    emit leftRightSplitChanged(m_leftRightSplit);
}

float VehicleDifferential::limitedSlipRatio() const
{
    return m_limitedSlipRatio;
}

void VehicleDifferential::setLimitedSlipRatio(float limitedSlipRatio)
{
    if (qFuzzyCompare(m_limitedSlipRatio, limitedSlipRatio))
        return;
    m_limitedSlipRatio = limitedSlipRatio;
    if (JPH::VehicleDifferentialSettings *s = settings())
        s->mLimitedSlipRatio = m_limitedSlipRatio;
    emit limitedSlipRatioChanged(m_limitedSlipRatio);
}

float VehicleDifferential::engineTorqueRatio() const
{
    return m_engineTorqueRatio;
}

void VehicleDifferential::setEngineTorqueRatio(float engineTorqueRatio)
{
    if (qFuzzyCompare(m_engineTorqueRatio, engineTorqueRatio))
        return;
    m_engineTorqueRatio = engineTorqueRatio;
    if (JPH::VehicleDifferentialSettings *s = settings())
        s->mEngineTorqueRatio = m_engineTorqueRatio;
    emit engineTorqueRatioChanged(m_engineTorqueRatio);
}

WheeledVehicleController::WheeledVehicleController(QObject *parent)
    : VehicleController(parent)
{
}

WheeledVehicleController::~WheeledVehicleController()
{
    clearDifferentials();
}

AbstractTireMaxImpulseCallback *WheeledVehicleController::tireMaxImpulseCallback() const
{
    return m_tireMaxImpulseCallback;
}

void WheeledVehicleController::setTireMaxImpulseCallback(AbstractTireMaxImpulseCallback *tireMaxImpulseCallback)
{
    if (m_tireMaxImpulseCallback == tireMaxImpulseCallback)
        return;

    if (m_tireMaxImpulseCallback != nullptr)
        m_tireMaxImpulseCallback->disconnect(this);

    m_tireMaxImpulseCallback = tireMaxImpulseCallback;

    if (m_tireMaxImpulseCallback != nullptr) {
        connect(m_tireMaxImpulseCallback, &QObject::destroyed, this, [this](QObject *obj) {
            if (m_tireMaxImpulseCallback == obj)
                setTireMaxImpulseCallback(nullptr);
        });
    }

    applyTireMaxImpulseCallback();
    emit tireMaxImpulseCallbackChanged(m_tireMaxImpulseCallback);
}

void WheeledVehicleController::setCurrentGear(int currentGear)
{
    if (m_currentGear == currentGear)
        return;
    m_currentGear = currentGear;
    applyTransmission();
    emit currentGearChanged(m_currentGear);
}

void WheeledVehicleController::setClutchFriction(float clutchFriction)
{
    if (qFuzzyCompare(m_clutchFriction, clutchFriction))
        return;
    m_clutchFriction = clutchFriction;
    applyTransmission();
    emit clutchFrictionChanged(m_clutchFriction);
}

void WheeledVehicleController::setTransmission(int gear, float clutchFriction)
{
    const bool gearChanged = m_currentGear != gear;
    const bool clutchChanged = !qFuzzyCompare(m_clutchFriction, clutchFriction);
    if (!gearChanged && !clutchChanged)
        return;

    m_currentGear = gear;
    m_clutchFriction = clutchFriction;
    applyTransmission();
    if (gearChanged)
        emit currentGearChanged(m_currentGear);
    if (clutchChanged)
        emit clutchFrictionChanged(m_clutchFriction);
}

float WheeledVehicleController::differentialLimitedSlipRatio() const
{
    return m_differentialLimitedSlipRatio;
}

void WheeledVehicleController::setDifferentialLimitedSlipRatio(float differentialLimitedSlipRatio)
{
    if (qFuzzyCompare(m_differentialLimitedSlipRatio, differentialLimitedSlipRatio))
        return;
    m_differentialLimitedSlipRatio = differentialLimitedSlipRatio;
    if (m_controller != nullptr)
        m_controller->SetDifferentialLimitedSlipRatio(m_differentialLimitedSlipRatio);
    emit differentialLimitedSlipRatioChanged(m_differentialLimitedSlipRatio);
}

QQmlListProperty<VehicleDifferential> WheeledVehicleController::differentials()
{
    return { this, nullptr, &WheeledVehicleController::differentialCount,
             &WheeledVehicleController::differentialAt };
}

void WheeledVehicleController::resizeDifferentials(int count)
{
    if (m_controller == nullptr || count < 0)
        return;
    if (int(m_controller->GetDifferentials().size()) == count)
        return;
    m_controller->GetDifferentials().resize(uint(count));
    recreateDifferentials();
}

void WheeledVehicleController::setDriverInput(float forward, float right, float brake, float handBrake)
{
    m_forwardInput = forward;
    m_rightInput = right;
    m_brakeInput = brake;
    m_handBrakeInput = handBrake;
    applyDriverInput();
}

void WheeledVehicleController::bindJoltController(JPH::VehicleController *controller)
{
    m_controller = static_cast<JPH::WheeledVehicleController *>(controller);
    m_differentialLimitedSlipRatio = m_controller->GetDifferentialLimitedSlipRatio();
    m_engineRPM = m_controller->GetEngine().GetCurrentRPM();
    m_currentGear = m_controller->GetTransmission().GetCurrentGear();
    m_clutchFriction = m_controller->GetTransmission().GetClutchFriction();
    m_wheelSpeedAtClutch = m_controller->GetWheelSpeedAtClutch();
    recreateDifferentials();
    applyTireMaxImpulseCallback();
    applyDriverInput();
    emit differentialLimitedSlipRatioChanged(m_differentialLimitedSlipRatio);
    emit engineRPMChanged(m_engineRPM);
    emit currentGearChanged(m_currentGear);
    emit clutchFrictionChanged(m_clutchFriction);
    emit wheelSpeedAtClutchChanged(m_wheelSpeedAtClutch);
}

void WheeledVehicleController::unbindJoltController()
{
    clearDifferentials();
    m_controller = nullptr;
}

void WheeledVehicleController::sync()
{
    if (m_controller == nullptr)
        return;

    const float engineRPM = m_controller->GetEngine().GetCurrentRPM();
    if (!qFuzzyCompare(m_engineRPM, engineRPM)) {
        m_engineRPM = engineRPM;
        emit engineRPMChanged(m_engineRPM);
    }

    const int currentGear = m_controller->GetTransmission().GetCurrentGear();
    if (m_currentGear != currentGear) {
        m_currentGear = currentGear;
        emit currentGearChanged(m_currentGear);
    }

    const float clutchFriction = m_controller->GetTransmission().GetClutchFriction();
    if (!qFuzzyCompare(m_clutchFriction, clutchFriction)) {
        m_clutchFriction = clutchFriction;
        emit clutchFrictionChanged(m_clutchFriction);
    }

    const float wheelSpeedAtClutch = m_controller->GetWheelSpeedAtClutch();
    if (!qFuzzyCompare(m_wheelSpeedAtClutch, wheelSpeedAtClutch)) {
        m_wheelSpeedAtClutch = wheelSpeedAtClutch;
        emit wheelSpeedAtClutchChanged(m_wheelSpeedAtClutch);
    }
}

void WheeledVehicleController::applyDriverInput() const
{
    if (m_controller == nullptr)
        return;

    m_controller->SetDriverInput(m_forwardInput, m_rightInput, m_brakeInput, m_handBrakeInput);

    if (m_forwardInput == 0.0f && m_rightInput == 0.0f && m_brakeInput == 0.0f && m_handBrakeInput == 0.0f)
        return;

    const auto *constraint = qobject_cast<const VehicleConstraint *>(parent());
    if (Body *body = constraint != nullptr ? constraint->body() : nullptr)
        body->activate();
}

void WheeledVehicleController::applyTireMaxImpulseCallback() const
{
    if (m_controller == nullptr)
        return;

    if (m_tireMaxImpulseCallback == nullptr) {
        m_controller->SetTireMaxImpulseCallback(
                [](uint, float &outLongitudinalImpulse, float &outLateralImpulse, float inSuspensionImpulse,
                   float inLongitudinalFriction, float inLateralFriction, float, float, float) {
                    outLongitudinalImpulse = inLongitudinalFriction * inSuspensionImpulse;
                    outLateralImpulse = inLateralFriction * inSuspensionImpulse;
                });
        return;
    }

    AbstractTireMaxImpulseCallback *callback = m_tireMaxImpulseCallback;
    m_controller->SetTireMaxImpulseCallback(
            [callback](uint inWheelIndex, float &outLongitudinalImpulse, float &outLateralImpulse,
                       float inSuspensionImpulse, float inLongitudinalFriction, float inLateralFriction,
                       float inLongitudinalSlip, float inLateralSlip, float inDeltaTime) {
                callback->calculate(int(inWheelIndex), inSuspensionImpulse, inLongitudinalFriction,
                                    inLateralFriction, inLongitudinalSlip, inLateralSlip, inDeltaTime,
                                    outLongitudinalImpulse, outLateralImpulse);
            });
}

void WheeledVehicleController::applyTransmission() const
{
    if (m_controller == nullptr)
        return;
    m_controller->GetTransmission().Set(m_currentGear, m_clutchFriction);
}

void WheeledVehicleController::clearDifferentials()
{
    if (m_differentials.isEmpty())
        return;

    for (VehicleDifferential *differential : std::as_const(m_differentials)) {
        differential->unbind();
        delete differential;
    }
    m_differentials.clear();
    emit differentialsChanged();
}

void WheeledVehicleController::recreateDifferentials()
{
    clearDifferentials();

    if (m_controller == nullptr)
        return;

    const auto &joltDifferentials = m_controller->GetDifferentials();
    m_differentials.reserve(int(joltDifferentials.size()));
    for (uint i = 0; i < joltDifferentials.size(); ++i) {
        auto *differential = new VehicleDifferential(this);
        differential->bind(this, int(i));
        m_differentials.append(differential);
    }

    if (!m_differentials.isEmpty())
        emit differentialsChanged();
}

qsizetype WheeledVehicleController::differentialCount(QQmlListProperty<VehicleDifferential> *list)
{
    return static_cast<WheeledVehicleController *>(list->object)->m_differentials.size();
}

VehicleDifferential *WheeledVehicleController::differentialAt(QQmlListProperty<VehicleDifferential> *list,
                                                              qsizetype index)
{
    return static_cast<WheeledVehicleController *>(list->object)->m_differentials.at(index);
}

MotorcycleController::MotorcycleController(QObject *parent)
    : WheeledVehicleController(parent)
{
}

MotorcycleController::~MotorcycleController() = default;

bool MotorcycleController::leanControllerEnabled() const
{
    return m_leanControllerEnabled;
}

void MotorcycleController::setLeanControllerEnabled(bool leanControllerEnabled)
{
    if (m_leanControllerEnabled == leanControllerEnabled)
        return;
    m_leanControllerEnabled = leanControllerEnabled;
    applyLeanControllerFlags();
    emit leanControllerEnabledChanged(m_leanControllerEnabled);
}

bool MotorcycleController::leanSteeringLimitEnabled() const
{
    return m_leanSteeringLimitEnabled;
}

void MotorcycleController::setLeanSteeringLimitEnabled(bool leanSteeringLimitEnabled)
{
    if (m_leanSteeringLimitEnabled == leanSteeringLimitEnabled)
        return;
    m_leanSteeringLimitEnabled = leanSteeringLimitEnabled;
    applyLeanControllerFlags();
    emit leanSteeringLimitEnabledChanged(m_leanSteeringLimitEnabled);
}

float MotorcycleController::leanSpringConstant() const
{
    return m_leanSpringConstant;
}

void MotorcycleController::setLeanSpringConstant(float leanSpringConstant)
{
    if (qFuzzyCompare(m_leanSpringConstant, leanSpringConstant))
        return;
    m_leanSpringConstant = leanSpringConstant;
    if (JPH::MotorcycleController *controller = motorcycleController())
        controller->SetLeanSpringConstant(m_leanSpringConstant);
    emit leanSpringConstantChanged(m_leanSpringConstant);
}

float MotorcycleController::leanSpringDamping() const
{
    return m_leanSpringDamping;
}

void MotorcycleController::setLeanSpringDamping(float leanSpringDamping)
{
    if (qFuzzyCompare(m_leanSpringDamping, leanSpringDamping))
        return;
    m_leanSpringDamping = leanSpringDamping;
    if (JPH::MotorcycleController *controller = motorcycleController())
        controller->SetLeanSpringDamping(m_leanSpringDamping);
    emit leanSpringDampingChanged(m_leanSpringDamping);
}

float MotorcycleController::leanSpringIntegrationCoefficient() const
{
    return m_leanSpringIntegrationCoefficient;
}

void MotorcycleController::setLeanSpringIntegrationCoefficient(float leanSpringIntegrationCoefficient)
{
    if (qFuzzyCompare(m_leanSpringIntegrationCoefficient, leanSpringIntegrationCoefficient))
        return;
    m_leanSpringIntegrationCoefficient = leanSpringIntegrationCoefficient;
    if (JPH::MotorcycleController *controller = motorcycleController())
        controller->SetLeanSpringIntegrationCoefficient(m_leanSpringIntegrationCoefficient);
    emit leanSpringIntegrationCoefficientChanged(m_leanSpringIntegrationCoefficient);
}

float MotorcycleController::leanSpringIntegrationCoefficientDecay() const
{
    return m_leanSpringIntegrationCoefficientDecay;
}

void MotorcycleController::setLeanSpringIntegrationCoefficientDecay(float leanSpringIntegrationCoefficientDecay)
{
    if (qFuzzyCompare(m_leanSpringIntegrationCoefficientDecay, leanSpringIntegrationCoefficientDecay))
        return;
    m_leanSpringIntegrationCoefficientDecay = leanSpringIntegrationCoefficientDecay;
    if (JPH::MotorcycleController *controller = motorcycleController())
        controller->SetLeanSpringIntegrationCoefficientDecay(m_leanSpringIntegrationCoefficientDecay);
    emit leanSpringIntegrationCoefficientDecayChanged(m_leanSpringIntegrationCoefficientDecay);
}

float MotorcycleController::leanSmoothingFactor() const
{
    return m_leanSmoothingFactor;
}

void MotorcycleController::setLeanSmoothingFactor(float leanSmoothingFactor)
{
    if (qFuzzyCompare(m_leanSmoothingFactor, leanSmoothingFactor))
        return;
    m_leanSmoothingFactor = leanSmoothingFactor;
    if (JPH::MotorcycleController *controller = motorcycleController())
        controller->SetLeanSmoothingFactor(m_leanSmoothingFactor);
    emit leanSmoothingFactorChanged(m_leanSmoothingFactor);
}

void MotorcycleController::bindJoltController(JPH::VehicleController *controller)
{
    WheeledVehicleController::bindJoltController(controller);

    if (JPH::MotorcycleController *motorcycle = motorcycleController()) {
        m_leanSpringConstant = motorcycle->GetLeanSpringConstant();
        m_leanSpringDamping = motorcycle->GetLeanSpringDamping();
        m_leanSpringIntegrationCoefficient = motorcycle->GetLeanSpringIntegrationCoefficient();
        m_leanSpringIntegrationCoefficientDecay = motorcycle->GetLeanSpringIntegrationCoefficientDecay();
        m_leanSmoothingFactor = motorcycle->GetLeanSmoothingFactor();
        m_wheelBase = motorcycle->GetWheelBase();
        emit leanSpringConstantChanged(m_leanSpringConstant);
        emit leanSpringDampingChanged(m_leanSpringDamping);
        emit leanSpringIntegrationCoefficientChanged(m_leanSpringIntegrationCoefficient);
        emit leanSpringIntegrationCoefficientDecayChanged(m_leanSpringIntegrationCoefficientDecay);
        emit leanSmoothingFactorChanged(m_leanSmoothingFactor);
        emit wheelBaseChanged(m_wheelBase);
    }

    applyLeanControllerFlags();
}

void MotorcycleController::sync()
{
    WheeledVehicleController::sync();

    JPH::MotorcycleController *controller = motorcycleController();
    if (controller == nullptr)
        return;

    const float wheelBase = controller->GetWheelBase();
    if (!qFuzzyCompare(m_wheelBase, wheelBase)) {
        m_wheelBase = wheelBase;
        emit wheelBaseChanged(m_wheelBase);
    }
}

JPH::MotorcycleController *MotorcycleController::motorcycleController() const
{
    return static_cast<JPH::MotorcycleController *>(wheeledController());
}

void MotorcycleController::applyLeanControllerFlags() const
{
    JPH::MotorcycleController *controller = motorcycleController();
    if (controller == nullptr)
        return;
    controller->EnableLeanController(m_leanControllerEnabled);
    controller->EnableLeanSteeringLimit(m_leanSteeringLimitEnabled);
}

QT_END_NAMESPACE
