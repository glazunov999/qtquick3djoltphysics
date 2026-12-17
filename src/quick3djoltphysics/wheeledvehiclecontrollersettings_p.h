#ifndef WHEELEDVEHICLECONTROLLERSETTINGS_P_H
#define WHEELEDVEHICLECONTROLLERSETTINGS_P_H

#include "linearcurve_p.h"

#include <QtQuick3DJoltPhysics/qtquick3djoltphysicsglobal.h>
#include <QtQml/QQmlEngine>
#include <QtQml/QQmlListProperty>

#include <Jolt/Jolt.h>
#include <Jolt/Core/Reference.h>
#include <Jolt/Physics/Vehicle/VehicleController.h>
#include <Jolt/Physics/Vehicle/WheeledVehicleController.h>
#include <Jolt/Physics/Vehicle/MotorcycleController.h>

#include <QList>

QT_BEGIN_NAMESPACE

class VehicleController;
class Wheel;

class Q_QUICK3DJOLTPHYSICS_EXPORT VehicleControllerSettings : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(VehicleControllerSettings)
    QML_UNCREATABLE("abstract interface")
public:
    explicit VehicleControllerSettings(QObject *parent = nullptr);

signals:
    void changed();

protected:
    friend class VehicleConstraint;
    friend class VehicleConstraintSettings;

    virtual VehicleController *createController(QObject *parent) const = 0;
    virtual bool matchesController(const VehicleController *controller) const = 0;
    virtual Wheel *createWheel(QObject *parent) const = 0;

    virtual JPH::Ref<JPH::VehicleControllerSettings> createJoltControllerSettings() const = 0;
};

class Q_QUICK3DJOLTPHYSICS_EXPORT VehicleEngineSettings : public QObject
{
    Q_OBJECT
    Q_PROPERTY(float maxTorque READ maxTorque WRITE setMaxTorque NOTIFY maxTorqueChanged)
    Q_PROPERTY(float minRPM READ minRPM WRITE setMinRPM NOTIFY minRPMChanged)
    Q_PROPERTY(float maxRPM READ maxRPM WRITE setMaxRPM NOTIFY maxRPMChanged)
    Q_PROPERTY(float inertia READ inertia WRITE setInertia NOTIFY inertiaChanged)
    Q_PROPERTY(float angularDamping READ angularDamping WRITE setAngularDamping NOTIFY angularDampingChanged)
    Q_PROPERTY(LinearCurve *normalizedTorque READ normalizedTorque WRITE setNormalizedTorque NOTIFY normalizedTorqueChanged)
    QML_NAMED_ELEMENT(VehicleEngineSettings)
public:
    explicit VehicleEngineSettings(QObject *parent = nullptr);

    float maxTorque() const;
    void setMaxTorque(float maxTorque);

    float minRPM() const;
    void setMinRPM(float minRPM);

    float maxRPM() const;
    void setMaxRPM(float maxRPM);

    float inertia() const;
    void setInertia(float inertia);

    float angularDamping() const;
    void setAngularDamping(float angularDamping);

    LinearCurve *normalizedTorque() const;
    void setNormalizedTorque(LinearCurve *normalizedTorque);

signals:
    void maxTorqueChanged(float maxTorque);
    void minRPMChanged(float minRPM);
    void maxRPMChanged(float maxRPM);
    void inertiaChanged(float inertia);
    void angularDampingChanged(float angularDamping);
    void normalizedTorqueChanged(LinearCurve *normalizedTorque);
    void changed();

private:
    friend class WheeledVehicleControllerSettings;

    JPH::VehicleEngineSettings createJoltEngineSettings() const;

    float m_maxTorque = 500.0f;
    float m_minRPM = 1000.0f;
    float m_maxRPM = 6000.0f;
    float m_inertia = 0.5f;
    float m_angularDamping = 0.2f;
    LinearCurve *m_normalizedTorque = nullptr;
};

class Q_QUICK3DJOLTPHYSICS_EXPORT VehicleTransmissionSettings : public QObject
{
    Q_OBJECT
    Q_PROPERTY(Mode mode READ mode WRITE setMode NOTIFY modeChanged)
    Q_PROPERTY(QList<float> gearRatios READ gearRatios WRITE setGearRatios NOTIFY gearRatiosChanged)
    Q_PROPERTY(QList<float> reverseGearRatios READ reverseGearRatios WRITE setReverseGearRatios NOTIFY reverseGearRatiosChanged)
    Q_PROPERTY(float switchTime READ switchTime WRITE setSwitchTime NOTIFY switchTimeChanged)
    Q_PROPERTY(float clutchReleaseTime READ clutchReleaseTime WRITE setClutchReleaseTime NOTIFY clutchReleaseTimeChanged)
    Q_PROPERTY(float switchLatency READ switchLatency WRITE setSwitchLatency NOTIFY switchLatencyChanged)
    Q_PROPERTY(float shiftUpRPM READ shiftUpRPM WRITE setShiftUpRPM NOTIFY shiftUpRPMChanged)
    Q_PROPERTY(float shiftDownRPM READ shiftDownRPM WRITE setShiftDownRPM NOTIFY shiftDownRPMChanged)
    Q_PROPERTY(float clutchStrength READ clutchStrength WRITE setClutchStrength NOTIFY clutchStrengthChanged)
    QML_NAMED_ELEMENT(VehicleTransmissionSettings)
public:
    enum class Mode {
        Auto,
        Manual,
    };
    Q_ENUM(Mode)

    explicit VehicleTransmissionSettings(QObject *parent = nullptr);

    Mode mode() const;
    void setMode(Mode mode);

    QList<float> gearRatios() const;
    void setGearRatios(const QList<float> &gearRatios);

    QList<float> reverseGearRatios() const;
    void setReverseGearRatios(const QList<float> &reverseGearRatios);

    float switchTime() const;
    void setSwitchTime(float switchTime);

    float clutchReleaseTime() const;
    void setClutchReleaseTime(float clutchReleaseTime);

    float switchLatency() const;
    void setSwitchLatency(float switchLatency);

    float shiftUpRPM() const;
    void setShiftUpRPM(float shiftUpRPM);

    float shiftDownRPM() const;
    void setShiftDownRPM(float shiftDownRPM);

    float clutchStrength() const;
    void setClutchStrength(float clutchStrength);

signals:
    void modeChanged(Mode mode);
    void gearRatiosChanged(const QList<float> &gearRatios);
    void reverseGearRatiosChanged(const QList<float> &reverseGearRatios);
    void switchTimeChanged(float switchTime);
    void clutchReleaseTimeChanged(float clutchReleaseTime);
    void switchLatencyChanged(float switchLatency);
    void shiftUpRPMChanged(float shiftUpRPM);
    void shiftDownRPMChanged(float shiftDownRPM);
    void clutchStrengthChanged(float clutchStrength);
    void changed();

private:
    friend class WheeledVehicleControllerSettings;

    JPH::VehicleTransmissionSettings createJoltTransmissionSettings() const;

    Mode m_mode = Mode::Auto;
    QList<float> m_gearRatios { 2.66f, 1.78f, 1.3f, 1.0f, 0.74f };
    QList<float> m_reverseGearRatios { -2.90f };
    float m_switchTime = 0.5f;
    float m_clutchReleaseTime = 0.3f;
    float m_switchLatency = 0.5f;
    float m_shiftUpRPM = 4000.0f;
    float m_shiftDownRPM = 2000.0f;
    float m_clutchStrength = 10.0f;
};

class Q_QUICK3DJOLTPHYSICS_EXPORT VehicleDifferentialSettings : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int leftWheel READ leftWheel WRITE setLeftWheel NOTIFY leftWheelChanged)
    Q_PROPERTY(int rightWheel READ rightWheel WRITE setRightWheel NOTIFY rightWheelChanged)
    Q_PROPERTY(float differentialRatio READ differentialRatio WRITE setDifferentialRatio NOTIFY differentialRatioChanged)
    Q_PROPERTY(float leftRightSplit READ leftRightSplit WRITE setLeftRightSplit NOTIFY leftRightSplitChanged)
    Q_PROPERTY(float limitedSlipRatio READ limitedSlipRatio WRITE setLimitedSlipRatio NOTIFY limitedSlipRatioChanged)
    Q_PROPERTY(float engineTorqueRatio READ engineTorqueRatio WRITE setEngineTorqueRatio NOTIFY engineTorqueRatioChanged)
    QML_NAMED_ELEMENT(VehicleDifferentialSettings)
public:
    explicit VehicleDifferentialSettings(QObject *parent = nullptr);

    int leftWheel() const;
    void setLeftWheel(int leftWheel);

    int rightWheel() const;
    void setRightWheel(int rightWheel);

    float differentialRatio() const;
    void setDifferentialRatio(float differentialRatio);

    float leftRightSplit() const;
    void setLeftRightSplit(float leftRightSplit);

    float limitedSlipRatio() const;
    void setLimitedSlipRatio(float limitedSlipRatio);

    float engineTorqueRatio() const;
    void setEngineTorqueRatio(float engineTorqueRatio);

signals:
    void leftWheelChanged(int leftWheel);
    void rightWheelChanged(int rightWheel);
    void differentialRatioChanged(float differentialRatio);
    void leftRightSplitChanged(float leftRightSplit);
    void limitedSlipRatioChanged(float limitedSlipRatio);
    void engineTorqueRatioChanged(float engineTorqueRatio);
    void changed();

private:
    friend class WheeledVehicleControllerSettings;

    JPH::VehicleDifferentialSettings createJoltDifferentialSettings() const;

    int m_leftWheel = -1;
    int m_rightWheel = -1;
    float m_differentialRatio = 3.42f;
    float m_leftRightSplit = 0.5f;
    float m_limitedSlipRatio = 1.4f;
    float m_engineTorqueRatio = 1.0f;
};

class Q_QUICK3DJOLTPHYSICS_EXPORT WheeledVehicleControllerSettings : public VehicleControllerSettings
{
    Q_OBJECT
    Q_PROPERTY(VehicleEngineSettings *engine READ engine WRITE setEngine NOTIFY engineChanged)
    Q_PROPERTY(VehicleTransmissionSettings *transmission READ transmission WRITE setTransmission NOTIFY transmissionChanged)
    Q_PROPERTY(QQmlListProperty<VehicleDifferentialSettings> differentials READ differentials CONSTANT)
    Q_PROPERTY(float differentialLimitedSlipRatio READ differentialLimitedSlipRatio WRITE setDifferentialLimitedSlipRatio NOTIFY differentialLimitedSlipRatioChanged)
    Q_CLASSINFO("DefaultProperty", "differentials")
    QML_NAMED_ELEMENT(WheeledVehicleControllerSettings)
public:
    explicit WheeledVehicleControllerSettings(QObject *parent = nullptr);

    VehicleEngineSettings *engine() const;
    void setEngine(VehicleEngineSettings *engine);

    VehicleTransmissionSettings *transmission() const;
    void setTransmission(VehicleTransmissionSettings *transmission);

    QQmlListProperty<VehicleDifferentialSettings> differentials();

    float differentialLimitedSlipRatio() const;
    void setDifferentialLimitedSlipRatio(float differentialLimitedSlipRatio);

signals:
    void engineChanged(VehicleEngineSettings *engine);
    void transmissionChanged(VehicleTransmissionSettings *transmission);
    void differentialLimitedSlipRatioChanged(float differentialLimitedSlipRatio);

protected:
    VehicleController *createController(QObject *parent) const override;
    bool matchesController(const VehicleController *controller) const override;
    Wheel *createWheel(QObject *parent) const override;
    JPH::Ref<JPH::VehicleControllerSettings> createJoltControllerSettings() const override;
    void applyToJoltControllerSettings(JPH::WheeledVehicleControllerSettings &settings) const;

private:
    static void appendDifferential(QQmlListProperty<VehicleDifferentialSettings> *list, VehicleDifferentialSettings *differential);
    static qsizetype differentialCount(QQmlListProperty<VehicleDifferentialSettings> *list);
    static VehicleDifferentialSettings *differentialAt(QQmlListProperty<VehicleDifferentialSettings> *list, qsizetype index);
    static void clearDifferentials(QQmlListProperty<VehicleDifferentialSettings> *list);
    static void replaceDifferential(QQmlListProperty<VehicleDifferentialSettings> *list, qsizetype index,
                                    VehicleDifferentialSettings *differential);
    static void removeLastDifferential(QQmlListProperty<VehicleDifferentialSettings> *list);

    void connectChild(QObject *child);
    void connectDifferential(VehicleDifferentialSettings *differential);

    VehicleEngineSettings *m_engine = nullptr;
    VehicleTransmissionSettings *m_transmission = nullptr;
    QList<VehicleDifferentialSettings *> m_differentials;
    float m_differentialLimitedSlipRatio = 1.4f;
};

class Q_QUICK3DJOLTPHYSICS_EXPORT MotorcycleControllerSettings : public WheeledVehicleControllerSettings
{
    Q_OBJECT
    Q_PROPERTY(float maxLeanAngle READ maxLeanAngle WRITE setMaxLeanAngle NOTIFY maxLeanAngleChanged)
    Q_PROPERTY(float leanSpringConstant READ leanSpringConstant WRITE setLeanSpringConstant NOTIFY leanSpringConstantChanged)
    Q_PROPERTY(float leanSpringDamping READ leanSpringDamping WRITE setLeanSpringDamping NOTIFY leanSpringDampingChanged)
    Q_PROPERTY(float leanSpringIntegrationCoefficient READ leanSpringIntegrationCoefficient WRITE setLeanSpringIntegrationCoefficient NOTIFY leanSpringIntegrationCoefficientChanged)
    Q_PROPERTY(float leanSpringIntegrationCoefficientDecay READ leanSpringIntegrationCoefficientDecay WRITE setLeanSpringIntegrationCoefficientDecay NOTIFY leanSpringIntegrationCoefficientDecayChanged)
    Q_PROPERTY(float leanSmoothingFactor READ leanSmoothingFactor WRITE setLeanSmoothingFactor NOTIFY leanSmoothingFactorChanged)
    QML_NAMED_ELEMENT(MotorcycleControllerSettings)
public:
    explicit MotorcycleControllerSettings(QObject *parent = nullptr);

    float maxLeanAngle() const;
    void setMaxLeanAngle(float maxLeanAngle);

    float leanSpringConstant() const;
    void setLeanSpringConstant(float leanSpringConstant);

    float leanSpringDamping() const;
    void setLeanSpringDamping(float leanSpringDamping);

    float leanSpringIntegrationCoefficient() const;
    void setLeanSpringIntegrationCoefficient(float leanSpringIntegrationCoefficient);

    float leanSpringIntegrationCoefficientDecay() const;
    void setLeanSpringIntegrationCoefficientDecay(float leanSpringIntegrationCoefficientDecay);

    float leanSmoothingFactor() const;
    void setLeanSmoothingFactor(float leanSmoothingFactor);

signals:
    void maxLeanAngleChanged(float maxLeanAngle);
    void leanSpringConstantChanged(float leanSpringConstant);
    void leanSpringDampingChanged(float leanSpringDamping);
    void leanSpringIntegrationCoefficientChanged(float leanSpringIntegrationCoefficient);
    void leanSpringIntegrationCoefficientDecayChanged(float leanSpringIntegrationCoefficientDecay);
    void leanSmoothingFactorChanged(float leanSmoothingFactor);

protected:
    VehicleController *createController(QObject *parent) const override;
    bool matchesController(const VehicleController *controller) const override;
    JPH::Ref<JPH::VehicleControllerSettings> createJoltControllerSettings() const override;

private:
    float m_maxLeanAngle = 45.0f;
    float m_leanSpringConstant = 5000.0f;
    float m_leanSpringDamping = 1000.0f;
    float m_leanSpringIntegrationCoefficient = 0.0f;
    float m_leanSpringIntegrationCoefficientDecay = 4.0f;
    float m_leanSmoothingFactor = 0.8f;
};

QT_END_NAMESPACE

#endif // WHEELEDVEHICLECONTROLLERSETTINGS_P_H
