#include "wheeledvehiclecontrollersettings_p.h"
#include "vehiclecontroller_p.h"
#include "wheel_p.h"

#include <QtMath>

QT_BEGIN_NAMESPACE

VehicleControllerSettings::VehicleControllerSettings(QObject *parent)
    : QObject(parent)
{
}

VehicleEngineSettings::VehicleEngineSettings(QObject *parent)
    : QObject(parent)
{
}

float VehicleEngineSettings::maxTorque() const
{
    return m_maxTorque;
}

void VehicleEngineSettings::setMaxTorque(float maxTorque)
{
    if (qFuzzyCompare(m_maxTorque, maxTorque))
        return;
    m_maxTorque = maxTorque;
    emit maxTorqueChanged(m_maxTorque);
    emit changed();
}

float VehicleEngineSettings::minRPM() const
{
    return m_minRPM;
}

void VehicleEngineSettings::setMinRPM(float minRPM)
{
    if (qFuzzyCompare(m_minRPM, minRPM))
        return;
    m_minRPM = minRPM;
    emit minRPMChanged(m_minRPM);
    emit changed();
}

float VehicleEngineSettings::maxRPM() const
{
    return m_maxRPM;
}

void VehicleEngineSettings::setMaxRPM(float maxRPM)
{
    if (qFuzzyCompare(m_maxRPM, maxRPM))
        return;
    m_maxRPM = maxRPM;
    emit maxRPMChanged(m_maxRPM);
    emit changed();
}

float VehicleEngineSettings::inertia() const
{
    return m_inertia;
}

void VehicleEngineSettings::setInertia(float inertia)
{
    if (qFuzzyCompare(m_inertia, inertia))
        return;
    m_inertia = inertia;
    emit inertiaChanged(m_inertia);
    emit changed();
}

float VehicleEngineSettings::angularDamping() const
{
    return m_angularDamping;
}

void VehicleEngineSettings::setAngularDamping(float angularDamping)
{
    if (qFuzzyCompare(m_angularDamping, angularDamping))
        return;
    m_angularDamping = angularDamping;
    emit angularDampingChanged(m_angularDamping);
    emit changed();
}

LinearCurve *VehicleEngineSettings::normalizedTorque() const
{
    return m_normalizedTorque;
}

void VehicleEngineSettings::setNormalizedTorque(LinearCurve *normalizedTorque)
{
    if (m_normalizedTorque == normalizedTorque)
        return;

    if (m_normalizedTorque != nullptr)
        m_normalizedTorque->disconnect(this);

    m_normalizedTorque = normalizedTorque;

    if (m_normalizedTorque != nullptr) {
        QObject::connect(m_normalizedTorque, &LinearCurve::changed, this, &VehicleEngineSettings::changed);
        QObject::connect(m_normalizedTorque, &QObject::destroyed, this, [this](QObject *obj) {
            if (m_normalizedTorque == obj)
                setNormalizedTorque(nullptr);
        });
    }

    emit normalizedTorqueChanged(m_normalizedTorque);
    emit changed();
}

JPH::VehicleEngineSettings VehicleEngineSettings::createJoltEngineSettings() const
{
    JPH::VehicleEngineSettings settings;
    settings.mMaxTorque = m_maxTorque;
    settings.mMinRPM = m_minRPM;
    settings.mMaxRPM = m_maxRPM;
    settings.mInertia = m_inertia;
    settings.mAngularDamping = m_angularDamping;
    if (m_normalizedTorque != nullptr)
        settings.mNormalizedTorque = m_normalizedTorque->toJoltCurve();
    return settings;
}

VehicleTransmissionSettings::VehicleTransmissionSettings(QObject *parent)
    : QObject(parent)
{
}

VehicleTransmissionSettings::Mode VehicleTransmissionSettings::mode() const
{
    return m_mode;
}

void VehicleTransmissionSettings::setMode(Mode mode)
{
    if (m_mode == mode)
        return;
    m_mode = mode;
    emit modeChanged(m_mode);
    emit changed();
}

QList<float> VehicleTransmissionSettings::gearRatios() const
{
    return m_gearRatios;
}

void VehicleTransmissionSettings::setGearRatios(const QList<float> &gearRatios)
{
    if (m_gearRatios == gearRatios)
        return;
    m_gearRatios = gearRatios;
    emit gearRatiosChanged(m_gearRatios);
    emit changed();
}

QList<float> VehicleTransmissionSettings::reverseGearRatios() const
{
    return m_reverseGearRatios;
}

void VehicleTransmissionSettings::setReverseGearRatios(const QList<float> &reverseGearRatios)
{
    if (m_reverseGearRatios == reverseGearRatios)
        return;
    m_reverseGearRatios = reverseGearRatios;
    emit reverseGearRatiosChanged(m_reverseGearRatios);
    emit changed();
}

float VehicleTransmissionSettings::switchTime() const
{
    return m_switchTime;
}

void VehicleTransmissionSettings::setSwitchTime(float switchTime)
{
    if (qFuzzyCompare(m_switchTime, switchTime))
        return;
    m_switchTime = switchTime;
    emit switchTimeChanged(m_switchTime);
    emit changed();
}

float VehicleTransmissionSettings::clutchReleaseTime() const
{
    return m_clutchReleaseTime;
}

void VehicleTransmissionSettings::setClutchReleaseTime(float clutchReleaseTime)
{
    if (qFuzzyCompare(m_clutchReleaseTime, clutchReleaseTime))
        return;
    m_clutchReleaseTime = clutchReleaseTime;
    emit clutchReleaseTimeChanged(m_clutchReleaseTime);
    emit changed();
}

float VehicleTransmissionSettings::switchLatency() const
{
    return m_switchLatency;
}

void VehicleTransmissionSettings::setSwitchLatency(float switchLatency)
{
    if (qFuzzyCompare(m_switchLatency, switchLatency))
        return;
    m_switchLatency = switchLatency;
    emit switchLatencyChanged(m_switchLatency);
    emit changed();
}

float VehicleTransmissionSettings::shiftUpRPM() const
{
    return m_shiftUpRPM;
}

void VehicleTransmissionSettings::setShiftUpRPM(float shiftUpRPM)
{
    if (qFuzzyCompare(m_shiftUpRPM, shiftUpRPM))
        return;
    m_shiftUpRPM = shiftUpRPM;
    emit shiftUpRPMChanged(m_shiftUpRPM);
    emit changed();
}

float VehicleTransmissionSettings::shiftDownRPM() const
{
    return m_shiftDownRPM;
}

void VehicleTransmissionSettings::setShiftDownRPM(float shiftDownRPM)
{
    if (qFuzzyCompare(m_shiftDownRPM, shiftDownRPM))
        return;
    m_shiftDownRPM = shiftDownRPM;
    emit shiftDownRPMChanged(m_shiftDownRPM);
    emit changed();
}

float VehicleTransmissionSettings::clutchStrength() const
{
    return m_clutchStrength;
}

void VehicleTransmissionSettings::setClutchStrength(float clutchStrength)
{
    if (qFuzzyCompare(m_clutchStrength, clutchStrength))
        return;
    m_clutchStrength = clutchStrength;
    emit clutchStrengthChanged(m_clutchStrength);
    emit changed();
}

JPH::VehicleTransmissionSettings VehicleTransmissionSettings::createJoltTransmissionSettings() const
{
    JPH::VehicleTransmissionSettings settings;
    settings.mMode = m_mode == Mode::Manual ? JPH::ETransmissionMode::Manual : JPH::ETransmissionMode::Auto;
    settings.mGearRatios.clear();
    for (float ratio : m_gearRatios)
        settings.mGearRatios.push_back(ratio);
    settings.mReverseGearRatios.clear();
    for (float ratio : m_reverseGearRatios)
        settings.mReverseGearRatios.push_back(ratio);
    settings.mSwitchTime = m_switchTime;
    settings.mClutchReleaseTime = m_clutchReleaseTime;
    settings.mSwitchLatency = m_switchLatency;
    settings.mShiftUpRPM = m_shiftUpRPM;
    settings.mShiftDownRPM = m_shiftDownRPM;
    settings.mClutchStrength = m_clutchStrength;
    return settings;
}

VehicleDifferentialSettings::VehicleDifferentialSettings(QObject *parent)
    : QObject(parent)
{
}

int VehicleDifferentialSettings::leftWheel() const
{
    return m_leftWheel;
}

void VehicleDifferentialSettings::setLeftWheel(int leftWheel)
{
    if (m_leftWheel == leftWheel)
        return;
    m_leftWheel = leftWheel;
    emit leftWheelChanged(m_leftWheel);
    emit changed();
}

int VehicleDifferentialSettings::rightWheel() const
{
    return m_rightWheel;
}

void VehicleDifferentialSettings::setRightWheel(int rightWheel)
{
    if (m_rightWheel == rightWheel)
        return;
    m_rightWheel = rightWheel;
    emit rightWheelChanged(m_rightWheel);
    emit changed();
}

float VehicleDifferentialSettings::differentialRatio() const
{
    return m_differentialRatio;
}

void VehicleDifferentialSettings::setDifferentialRatio(float differentialRatio)
{
    if (qFuzzyCompare(m_differentialRatio, differentialRatio))
        return;
    m_differentialRatio = differentialRatio;
    emit differentialRatioChanged(m_differentialRatio);
    emit changed();
}

float VehicleDifferentialSettings::leftRightSplit() const
{
    return m_leftRightSplit;
}

void VehicleDifferentialSettings::setLeftRightSplit(float leftRightSplit)
{
    if (qFuzzyCompare(m_leftRightSplit, leftRightSplit))
        return;
    m_leftRightSplit = leftRightSplit;
    emit leftRightSplitChanged(m_leftRightSplit);
    emit changed();
}

float VehicleDifferentialSettings::limitedSlipRatio() const
{
    return m_limitedSlipRatio;
}

void VehicleDifferentialSettings::setLimitedSlipRatio(float limitedSlipRatio)
{
    if (qFuzzyCompare(m_limitedSlipRatio, limitedSlipRatio))
        return;
    m_limitedSlipRatio = limitedSlipRatio;
    emit limitedSlipRatioChanged(m_limitedSlipRatio);
    emit changed();
}

float VehicleDifferentialSettings::engineTorqueRatio() const
{
    return m_engineTorqueRatio;
}

void VehicleDifferentialSettings::setEngineTorqueRatio(float engineTorqueRatio)
{
    if (qFuzzyCompare(m_engineTorqueRatio, engineTorqueRatio))
        return;
    m_engineTorqueRatio = engineTorqueRatio;
    emit engineTorqueRatioChanged(m_engineTorqueRatio);
    emit changed();
}

JPH::VehicleDifferentialSettings VehicleDifferentialSettings::createJoltDifferentialSettings() const
{
    JPH::VehicleDifferentialSettings settings;
    settings.mLeftWheel = m_leftWheel;
    settings.mRightWheel = m_rightWheel;
    settings.mDifferentialRatio = m_differentialRatio;
    settings.mLeftRightSplit = m_leftRightSplit;
    settings.mLimitedSlipRatio = m_limitedSlipRatio;
    settings.mEngineTorqueRatio = m_engineTorqueRatio;
    return settings;
}

WheeledVehicleControllerSettings::WheeledVehicleControllerSettings(QObject *parent)
    : VehicleControllerSettings(parent)
{
    setEngine(new VehicleEngineSettings(this));
    setTransmission(new VehicleTransmissionSettings(this));
}

VehicleEngineSettings *WheeledVehicleControllerSettings::engine() const
{
    return m_engine;
}

void WheeledVehicleControllerSettings::setEngine(VehicleEngineSettings *engine)
{
    if (m_engine == engine)
        return;
    if (m_engine != nullptr)
        m_engine->disconnect(this);
    m_engine = engine;
    connectChild(m_engine);
    emit engineChanged(m_engine);
    emit changed();
}

VehicleTransmissionSettings *WheeledVehicleControllerSettings::transmission() const
{
    return m_transmission;
}

void WheeledVehicleControllerSettings::setTransmission(VehicleTransmissionSettings *transmission)
{
    if (m_transmission == transmission)
        return;
    if (m_transmission != nullptr)
        m_transmission->disconnect(this);
    m_transmission = transmission;
    connectChild(m_transmission);
    emit transmissionChanged(m_transmission);
    emit changed();
}

QQmlListProperty<VehicleDifferentialSettings> WheeledVehicleControllerSettings::differentials()
{
    return { this, nullptr, &WheeledVehicleControllerSettings::appendDifferential,
             &WheeledVehicleControllerSettings::differentialCount,
             &WheeledVehicleControllerSettings::differentialAt,
             &WheeledVehicleControllerSettings::clearDifferentials,
             &WheeledVehicleControllerSettings::replaceDifferential,
             &WheeledVehicleControllerSettings::removeLastDifferential };
}

float WheeledVehicleControllerSettings::differentialLimitedSlipRatio() const
{
    return m_differentialLimitedSlipRatio;
}

void WheeledVehicleControllerSettings::setDifferentialLimitedSlipRatio(float differentialLimitedSlipRatio)
{
    if (qFuzzyCompare(m_differentialLimitedSlipRatio, differentialLimitedSlipRatio))
        return;
    m_differentialLimitedSlipRatio = differentialLimitedSlipRatio;
    emit differentialLimitedSlipRatioChanged(m_differentialLimitedSlipRatio);
    emit changed();
}

void WheeledVehicleControllerSettings::applyToJoltControllerSettings(JPH::WheeledVehicleControllerSettings &settings) const
{
    if (m_engine != nullptr)
        settings.mEngine = m_engine->createJoltEngineSettings();
    if (m_transmission != nullptr)
        settings.mTransmission = m_transmission->createJoltTransmissionSettings();
    settings.mDifferentials.clear();
    for (VehicleDifferentialSettings *differential : m_differentials) {
        if (differential != nullptr)
            settings.mDifferentials.push_back(differential->createJoltDifferentialSettings());
    }
    settings.mDifferentialLimitedSlipRatio = m_differentialLimitedSlipRatio;
}

VehicleController *WheeledVehicleControllerSettings::createController(QObject *parent) const
{
    return new WheeledVehicleController(parent);
}

bool WheeledVehicleControllerSettings::matchesController(const VehicleController *controller) const
{
    return controller != nullptr
            && controller->metaObject() == &WheeledVehicleController::staticMetaObject;
}

Wheel *WheeledVehicleControllerSettings::createWheel(QObject *parent) const
{
    return new WheelWV(parent);
}

JPH::Ref<JPH::VehicleControllerSettings> WheeledVehicleControllerSettings::createJoltControllerSettings() const
{
    auto *settings = new JPH::WheeledVehicleControllerSettings;
    applyToJoltControllerSettings(*settings);
    return settings;
}

MotorcycleControllerSettings::MotorcycleControllerSettings(QObject *parent)
    : WheeledVehicleControllerSettings(parent)
{
}

float MotorcycleControllerSettings::maxLeanAngle() const
{
    return m_maxLeanAngle;
}

void MotorcycleControllerSettings::setMaxLeanAngle(float maxLeanAngle)
{
    if (qFuzzyCompare(m_maxLeanAngle, maxLeanAngle))
        return;
    m_maxLeanAngle = maxLeanAngle;
    emit maxLeanAngleChanged(m_maxLeanAngle);
    emit changed();
}

float MotorcycleControllerSettings::leanSpringConstant() const
{
    return m_leanSpringConstant;
}

void MotorcycleControllerSettings::setLeanSpringConstant(float leanSpringConstant)
{
    if (qFuzzyCompare(m_leanSpringConstant, leanSpringConstant))
        return;
    m_leanSpringConstant = leanSpringConstant;
    emit leanSpringConstantChanged(m_leanSpringConstant);
    emit changed();
}

float MotorcycleControllerSettings::leanSpringDamping() const
{
    return m_leanSpringDamping;
}

void MotorcycleControllerSettings::setLeanSpringDamping(float leanSpringDamping)
{
    if (qFuzzyCompare(m_leanSpringDamping, leanSpringDamping))
        return;
    m_leanSpringDamping = leanSpringDamping;
    emit leanSpringDampingChanged(m_leanSpringDamping);
    emit changed();
}

float MotorcycleControllerSettings::leanSpringIntegrationCoefficient() const
{
    return m_leanSpringIntegrationCoefficient;
}

void MotorcycleControllerSettings::setLeanSpringIntegrationCoefficient(float leanSpringIntegrationCoefficient)
{
    if (qFuzzyCompare(m_leanSpringIntegrationCoefficient, leanSpringIntegrationCoefficient))
        return;
    m_leanSpringIntegrationCoefficient = leanSpringIntegrationCoefficient;
    emit leanSpringIntegrationCoefficientChanged(m_leanSpringIntegrationCoefficient);
    emit changed();
}

float MotorcycleControllerSettings::leanSpringIntegrationCoefficientDecay() const
{
    return m_leanSpringIntegrationCoefficientDecay;
}

void MotorcycleControllerSettings::setLeanSpringIntegrationCoefficientDecay(float leanSpringIntegrationCoefficientDecay)
{
    if (qFuzzyCompare(m_leanSpringIntegrationCoefficientDecay, leanSpringIntegrationCoefficientDecay))
        return;
    m_leanSpringIntegrationCoefficientDecay = leanSpringIntegrationCoefficientDecay;
    emit leanSpringIntegrationCoefficientDecayChanged(m_leanSpringIntegrationCoefficientDecay);
    emit changed();
}

float MotorcycleControllerSettings::leanSmoothingFactor() const
{
    return m_leanSmoothingFactor;
}

void MotorcycleControllerSettings::setLeanSmoothingFactor(float leanSmoothingFactor)
{
    if (qFuzzyCompare(m_leanSmoothingFactor, leanSmoothingFactor))
        return;
    m_leanSmoothingFactor = leanSmoothingFactor;
    emit leanSmoothingFactorChanged(m_leanSmoothingFactor);
    emit changed();
}

VehicleController *MotorcycleControllerSettings::createController(QObject *parent) const
{
    return new MotorcycleController(parent);
}

bool MotorcycleControllerSettings::matchesController(const VehicleController *controller) const
{
    return controller != nullptr
            && controller->metaObject() == &MotorcycleController::staticMetaObject;
}

JPH::Ref<JPH::VehicleControllerSettings> MotorcycleControllerSettings::createJoltControllerSettings() const
{
    auto *settings = new JPH::MotorcycleControllerSettings;
    applyToJoltControllerSettings(*settings);
    settings->mMaxLeanAngle = qDegreesToRadians(m_maxLeanAngle);
    settings->mLeanSpringConstant = m_leanSpringConstant;
    settings->mLeanSpringDamping = m_leanSpringDamping;
    settings->mLeanSpringIntegrationCoefficient = m_leanSpringIntegrationCoefficient;
    settings->mLeanSpringIntegrationCoefficientDecay = m_leanSpringIntegrationCoefficientDecay;
    settings->mLeanSmoothingFactor = m_leanSmoothingFactor;
    return settings;
}

void WheeledVehicleControllerSettings::appendDifferential(QQmlListProperty<VehicleDifferentialSettings> *list,
                                                          VehicleDifferentialSettings *differential)
{
    auto *self = static_cast<WheeledVehicleControllerSettings *>(list->object);
    if (differential == nullptr)
        return;
    self->m_differentials.append(differential);
    self->connectDifferential(differential);
    emit self->changed();
}

qsizetype WheeledVehicleControllerSettings::differentialCount(QQmlListProperty<VehicleDifferentialSettings> *list)
{
    return static_cast<WheeledVehicleControllerSettings *>(list->object)->m_differentials.size();
}

VehicleDifferentialSettings *WheeledVehicleControllerSettings::differentialAt(
        QQmlListProperty<VehicleDifferentialSettings> *list, qsizetype index)
{
    return static_cast<WheeledVehicleControllerSettings *>(list->object)->m_differentials.at(index);
}

void WheeledVehicleControllerSettings::clearDifferentials(QQmlListProperty<VehicleDifferentialSettings> *list)
{
    auto *self = static_cast<WheeledVehicleControllerSettings *>(list->object);
    for (VehicleDifferentialSettings *differential : std::as_const(self->m_differentials)) {
        if (differential != nullptr)
            differential->disconnect(self);
    }
    self->m_differentials.clear();
    emit self->changed();
}

void WheeledVehicleControllerSettings::replaceDifferential(QQmlListProperty<VehicleDifferentialSettings> *list,
                                                           qsizetype index,
                                                           VehicleDifferentialSettings *differential)
{
    auto *self = static_cast<WheeledVehicleControllerSettings *>(list->object);
    if (index < 0 || index >= self->m_differentials.size())
        return;
    VehicleDifferentialSettings *previous = self->m_differentials.at(index);
    if (previous == differential)
        return;
    if (previous != nullptr)
        previous->disconnect(self);
    self->m_differentials[index] = differential;
    self->connectDifferential(differential);
    emit self->changed();
}

void WheeledVehicleControllerSettings::removeLastDifferential(QQmlListProperty<VehicleDifferentialSettings> *list)
{
    auto *self = static_cast<WheeledVehicleControllerSettings *>(list->object);
    if (self->m_differentials.isEmpty())
        return;
    VehicleDifferentialSettings *differential = self->m_differentials.takeLast();
    if (differential != nullptr)
        differential->disconnect(self);
    emit self->changed();
}

void WheeledVehicleControllerSettings::connectChild(QObject *child)
{
    if (child == nullptr)
        return;
    if (auto *engine = qobject_cast<VehicleEngineSettings *>(child))
        QObject::connect(engine, &VehicleEngineSettings::changed, this, &WheeledVehicleControllerSettings::changed);
    else if (auto *transmission = qobject_cast<VehicleTransmissionSettings *>(child))
        QObject::connect(transmission, &VehicleTransmissionSettings::changed, this, &WheeledVehicleControllerSettings::changed);
    else if (auto *differential = qobject_cast<VehicleDifferentialSettings *>(child))
        QObject::connect(differential, &VehicleDifferentialSettings::changed, this, &WheeledVehicleControllerSettings::changed);
}

void WheeledVehicleControllerSettings::connectDifferential(VehicleDifferentialSettings *differential)
{
    if (differential == nullptr)
        return;
    connectChild(differential);
    QObject::connect(differential, &QObject::destroyed, this, [this](QObject *obj) {
        if (m_differentials.removeAll(static_cast<VehicleDifferentialSettings *>(obj)) > 0)
            emit changed();
    });
}

QT_END_NAMESPACE
