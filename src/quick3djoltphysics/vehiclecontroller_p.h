#ifndef VEHICLECONTROLLER_P_H
#define VEHICLECONTROLLER_P_H

#include "abstracttiremaximpulsecallback.h"

#include <QtQuick3DJoltPhysics/qtquick3djoltphysicsglobal.h>
#include <QtQml/QQmlEngine>
#include <QtQml/QQmlListProperty>

#include <Jolt/Jolt.h>
#include <Jolt/Physics/Vehicle/WheeledVehicleController.h>
#include <Jolt/Physics/Vehicle/MotorcycleController.h>

#include <QList>

QT_BEGIN_NAMESPACE

class WheeledVehicleController;

class Q_QUICK3DJOLTPHYSICS_EXPORT VehicleController : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(VehicleController)
    QML_UNCREATABLE("Created by VehicleConstraint")
public:
    explicit VehicleController(QObject *parent = nullptr);
    ~VehicleController() override;

protected:
    friend class VehicleConstraint;

    virtual void bindJoltController(JPH::VehicleController *controller) = 0;
    virtual void unbindJoltController() = 0;
    virtual void sync();
};

class Q_QUICK3DJOLTPHYSICS_EXPORT VehicleDifferential : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int leftWheel READ leftWheel WRITE setLeftWheel NOTIFY leftWheelChanged)
    Q_PROPERTY(int rightWheel READ rightWheel WRITE setRightWheel NOTIFY rightWheelChanged)
    Q_PROPERTY(float differentialRatio READ differentialRatio WRITE setDifferentialRatio NOTIFY differentialRatioChanged)
    Q_PROPERTY(float leftRightSplit READ leftRightSplit WRITE setLeftRightSplit NOTIFY leftRightSplitChanged)
    Q_PROPERTY(float limitedSlipRatio READ limitedSlipRatio WRITE setLimitedSlipRatio NOTIFY limitedSlipRatioChanged)
    Q_PROPERTY(float engineTorqueRatio READ engineTorqueRatio WRITE setEngineTorqueRatio NOTIFY engineTorqueRatioChanged)
    QML_NAMED_ELEMENT(VehicleDifferential)
    QML_UNCREATABLE("Created by WheeledVehicleController")
public:
    explicit VehicleDifferential(QObject *parent = nullptr);
    ~VehicleDifferential() override;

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

private:
    friend class WheeledVehicleController;

    void bind(WheeledVehicleController *controller, int index);
    void unbind();
    JPH::VehicleDifferentialSettings *settings() const;

    WheeledVehicleController *m_controller = nullptr;
    int m_index = -1;
    int m_leftWheel = -1;
    int m_rightWheel = -1;
    float m_differentialRatio = 3.42f;
    float m_leftRightSplit = 0.5f;
    float m_limitedSlipRatio = 1.4f;
    float m_engineTorqueRatio = 1.0f;
};

class Q_QUICK3DJOLTPHYSICS_EXPORT WheeledVehicleController : public VehicleController
{
    Q_OBJECT
    Q_PROPERTY(AbstractTireMaxImpulseCallback *tireMaxImpulseCallback READ tireMaxImpulseCallback
               WRITE setTireMaxImpulseCallback NOTIFY tireMaxImpulseCallbackChanged)
    Q_PROPERTY(float engineRPM READ engineRPM NOTIFY engineRPMChanged)
    Q_PROPERTY(int currentGear READ currentGear WRITE setCurrentGear NOTIFY currentGearChanged)
    Q_PROPERTY(float clutchFriction READ clutchFriction WRITE setClutchFriction NOTIFY clutchFrictionChanged)
    Q_PROPERTY(float wheelSpeedAtClutch READ wheelSpeedAtClutch NOTIFY wheelSpeedAtClutchChanged)
    Q_PROPERTY(float differentialLimitedSlipRatio READ differentialLimitedSlipRatio
               WRITE setDifferentialLimitedSlipRatio NOTIFY differentialLimitedSlipRatioChanged)
    Q_PROPERTY(QQmlListProperty<VehicleDifferential> differentials READ differentials NOTIFY differentialsChanged)
    QML_NAMED_ELEMENT(WheeledVehicleController)
    QML_UNCREATABLE("Created by VehicleConstraint")
public:
    explicit WheeledVehicleController(QObject *parent = nullptr);
    ~WheeledVehicleController() override;

    AbstractTireMaxImpulseCallback *tireMaxImpulseCallback() const;
    void setTireMaxImpulseCallback(AbstractTireMaxImpulseCallback *tireMaxImpulseCallback);

    float engineRPM() const { return m_engineRPM; }
    int currentGear() const { return m_currentGear; }
    void setCurrentGear(int currentGear);
    float clutchFriction() const { return m_clutchFriction; }
    void setClutchFriction(float clutchFriction);
    float wheelSpeedAtClutch() const { return m_wheelSpeedAtClutch; }

    float differentialLimitedSlipRatio() const;
    void setDifferentialLimitedSlipRatio(float differentialLimitedSlipRatio);

    QQmlListProperty<VehicleDifferential> differentials();

    Q_INVOKABLE void setDriverInput(float forward, float right, float brake, float handBrake);
    Q_INVOKABLE void setTransmission(int gear, float clutchFriction);
    Q_INVOKABLE void resizeDifferentials(int count);

signals:
    void tireMaxImpulseCallbackChanged(AbstractTireMaxImpulseCallback *tireMaxImpulseCallback);
    void engineRPMChanged(float engineRPM);
    void currentGearChanged(int currentGear);
    void clutchFrictionChanged(float clutchFriction);
    void wheelSpeedAtClutchChanged(float wheelSpeedAtClutch);
    void differentialLimitedSlipRatioChanged(float differentialLimitedSlipRatio);
    void differentialsChanged();

protected:
    void bindJoltController(JPH::VehicleController *controller) override;
    void unbindJoltController() override;
    void sync() override;

    JPH::WheeledVehicleController *wheeledController() const { return m_controller; }

private:
    friend class VehicleDifferential;

    static qsizetype differentialCount(QQmlListProperty<VehicleDifferential> *list);
    static VehicleDifferential *differentialAt(QQmlListProperty<VehicleDifferential> *list, qsizetype index);

    void applyDriverInput() const;
    void applyTireMaxImpulseCallback() const;
    void applyTransmission() const;
    void clearDifferentials();
    void recreateDifferentials();

    JPH::WheeledVehicleController *m_controller = nullptr;
    AbstractTireMaxImpulseCallback *m_tireMaxImpulseCallback = nullptr;
    QList<VehicleDifferential *> m_differentials;
    float m_forwardInput = 0.0f;
    float m_rightInput = 0.0f;
    float m_brakeInput = 0.0f;
    float m_handBrakeInput = 0.0f;
    float m_engineRPM = 0.0f;
    int m_currentGear = 0;
    float m_clutchFriction = 1.0f;
    float m_wheelSpeedAtClutch = 0.0f;
    float m_differentialLimitedSlipRatio = 1.4f;
};

class Q_QUICK3DJOLTPHYSICS_EXPORT MotorcycleController : public WheeledVehicleController
{
    Q_OBJECT
    Q_PROPERTY(bool leanControllerEnabled READ leanControllerEnabled WRITE setLeanControllerEnabled NOTIFY leanControllerEnabledChanged)
    Q_PROPERTY(bool leanSteeringLimitEnabled READ leanSteeringLimitEnabled WRITE setLeanSteeringLimitEnabled NOTIFY leanSteeringLimitEnabledChanged)
    Q_PROPERTY(float wheelBase READ wheelBase NOTIFY wheelBaseChanged)
    Q_PROPERTY(float leanSpringConstant READ leanSpringConstant WRITE setLeanSpringConstant NOTIFY leanSpringConstantChanged)
    Q_PROPERTY(float leanSpringDamping READ leanSpringDamping WRITE setLeanSpringDamping NOTIFY leanSpringDampingChanged)
    Q_PROPERTY(float leanSpringIntegrationCoefficient READ leanSpringIntegrationCoefficient
               WRITE setLeanSpringIntegrationCoefficient NOTIFY leanSpringIntegrationCoefficientChanged)
    Q_PROPERTY(float leanSpringIntegrationCoefficientDecay READ leanSpringIntegrationCoefficientDecay
               WRITE setLeanSpringIntegrationCoefficientDecay NOTIFY leanSpringIntegrationCoefficientDecayChanged)
    Q_PROPERTY(float leanSmoothingFactor READ leanSmoothingFactor WRITE setLeanSmoothingFactor NOTIFY leanSmoothingFactorChanged)
    QML_NAMED_ELEMENT(MotorcycleController)
    QML_UNCREATABLE("Created by VehicleConstraint")
public:
    explicit MotorcycleController(QObject *parent = nullptr);
    ~MotorcycleController() override;

    bool leanControllerEnabled() const;
    void setLeanControllerEnabled(bool leanControllerEnabled);

    bool leanSteeringLimitEnabled() const;
    void setLeanSteeringLimitEnabled(bool leanSteeringLimitEnabled);

    float wheelBase() const { return m_wheelBase; }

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
    void leanControllerEnabledChanged(bool leanControllerEnabled);
    void leanSteeringLimitEnabledChanged(bool leanSteeringLimitEnabled);
    void wheelBaseChanged(float wheelBase);
    void leanSpringConstantChanged(float leanSpringConstant);
    void leanSpringDampingChanged(float leanSpringDamping);
    void leanSpringIntegrationCoefficientChanged(float leanSpringIntegrationCoefficient);
    void leanSpringIntegrationCoefficientDecayChanged(float leanSpringIntegrationCoefficientDecay);
    void leanSmoothingFactorChanged(float leanSmoothingFactor);

protected:
    void bindJoltController(JPH::VehicleController *controller) override;
    void sync() override;

private:
    JPH::MotorcycleController *motorcycleController() const;
    void applyLeanControllerFlags() const;

    bool m_leanControllerEnabled = true;
    bool m_leanSteeringLimitEnabled = true;
    float m_wheelBase = 0.0f;
    float m_leanSpringConstant = 5000.0f;
    float m_leanSpringDamping = 1000.0f;
    float m_leanSpringIntegrationCoefficient = 0.0f;
    float m_leanSpringIntegrationCoefficientDecay = 4.0f;
    float m_leanSmoothingFactor = 0.8f;
};

QT_END_NAMESPACE

#endif // VEHICLECONTROLLER_P_H
