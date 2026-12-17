#ifndef VEHICLECONSTRAINT_P_H
#define VEHICLECONSTRAINT_P_H

#include "abstractphysicsconstraint_p.h"
#include "body_p.h"
#include "wheel_p.h"
#include "wheelsettings_p.h"
#include "wheeledvehiclecontrollersettings_p.h"
#include "vehiclecontroller_p.h"

#include <QtQuick3DJoltPhysics/qtquick3djoltphysicsglobal.h>
#include <QtQml/QQmlEngine>
#include <QtQml/QQmlListProperty>

#include <Jolt/Jolt.h>
#include <Jolt/Physics/Vehicle/VehicleConstraint.h>
#include <Jolt/Physics/Vehicle/VehicleAntiRollBar.h>

#include <QList>
#include <QMatrix4x4>
#include <QQuaternion>
#include <QVector3D>

QT_BEGIN_NAMESPACE

class Q_QUICK3DJOLTPHYSICS_EXPORT VehicleAntiRollBarSettings : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int leftWheel READ leftWheel WRITE setLeftWheel NOTIFY leftWheelChanged)
    Q_PROPERTY(int rightWheel READ rightWheel WRITE setRightWheel NOTIFY rightWheelChanged)
    Q_PROPERTY(float stiffness READ stiffness WRITE setStiffness NOTIFY stiffnessChanged)
    QML_NAMED_ELEMENT(VehicleAntiRollBar)
public:
    explicit VehicleAntiRollBarSettings(QObject *parent = nullptr);

    int leftWheel() const;
    void setLeftWheel(int leftWheel);

    int rightWheel() const;
    void setRightWheel(int rightWheel);

    float stiffness() const;
    void setStiffness(float stiffness);

signals:
    void leftWheelChanged(int leftWheel);
    void rightWheelChanged(int rightWheel);
    void stiffnessChanged(float stiffness);
    void changed();

private:
    friend class VehicleConstraintSettings;

    JPH::VehicleAntiRollBar createJoltAntiRollBar() const;

    int m_leftWheel = 0;
    int m_rightWheel = 1;
    float m_stiffness = 1000.0f;
};

class Q_QUICK3DJOLTPHYSICS_EXPORT VehicleConstraintSettings : public AbstractPhysicsConstraintSettings
{
    Q_OBJECT
    Q_PROPERTY(QVector3D up READ up WRITE setUp NOTIFY upChanged)
    Q_PROPERTY(QVector3D forward READ forward WRITE setForward NOTIFY forwardChanged)
    Q_PROPERTY(float maxPitchRollAngle READ maxPitchRollAngle WRITE setMaxPitchRollAngle NOTIFY maxPitchRollAngleChanged)
    Q_PROPERTY(QQmlListProperty<WheelSettings> wheels READ wheels CONSTANT)
    Q_PROPERTY(QQmlListProperty<VehicleAntiRollBarSettings> antiRollBars READ antiRollBars CONSTANT)
    Q_PROPERTY(VehicleControllerSettings *controller READ controller WRITE setController NOTIFY controllerChanged)
    Q_CLASSINFO("DefaultProperty", "wheels")
    QML_NAMED_ELEMENT(VehicleConstraintSettings)
public:
    explicit VehicleConstraintSettings(QObject *parent = nullptr);

    QVector3D up() const;
    void setUp(const QVector3D &up);

    QVector3D forward() const;
    void setForward(const QVector3D &forward);

    float maxPitchRollAngle() const;
    void setMaxPitchRollAngle(float maxPitchRollAngle);

    QQmlListProperty<WheelSettings> wheels();
    QQmlListProperty<VehicleAntiRollBarSettings> antiRollBars();

    VehicleControllerSettings *controller() const;
    void setController(VehicleControllerSettings *controller);

signals:
    void upChanged(const QVector3D &up);
    void forwardChanged(const QVector3D &forward);
    void maxPitchRollAngleChanged(float maxPitchRollAngle);
    void controllerChanged(VehicleControllerSettings *controller);

private:
    friend class VehicleConstraint;

    JPH::Ref<JPH::ConstraintSettings> createJoltConstraintSettings() const override;
    JPH::Ref<JPH::VehicleConstraintSettings> createJoltVehicleConstraintSettings() const;

    void connectWheel(WheelSettings *wheel);
    void connectAntiRollBar(VehicleAntiRollBarSettings *bar);

    static void appendWheel(QQmlListProperty<WheelSettings> *list, WheelSettings *wheel);
    static qsizetype wheelCount(QQmlListProperty<WheelSettings> *list);
    static WheelSettings *wheelAt(QQmlListProperty<WheelSettings> *list, qsizetype index);
    static void clearWheels(QQmlListProperty<WheelSettings> *list);
    static void replaceWheel(QQmlListProperty<WheelSettings> *list, qsizetype index, WheelSettings *wheel);
    static void removeLastWheel(QQmlListProperty<WheelSettings> *list);

    static void appendAntiRollBar(QQmlListProperty<VehicleAntiRollBarSettings> *list, VehicleAntiRollBarSettings *bar);
    static qsizetype antiRollBarCount(QQmlListProperty<VehicleAntiRollBarSettings> *list);
    static VehicleAntiRollBarSettings *antiRollBarAt(QQmlListProperty<VehicleAntiRollBarSettings> *list, qsizetype index);
    static void clearAntiRollBars(QQmlListProperty<VehicleAntiRollBarSettings> *list);
    static void replaceAntiRollBar(QQmlListProperty<VehicleAntiRollBarSettings> *list, qsizetype index,
                                   VehicleAntiRollBarSettings *bar);
    static void removeLastAntiRollBar(QQmlListProperty<VehicleAntiRollBarSettings> *list);

    QVector3D m_up = QVector3D(0, 1, 0);
    QVector3D m_forward = QVector3D(0, 0, 1);
    float m_maxPitchRollAngle = 180.0f;
    QList<WheelSettings *> m_wheels;
    QList<VehicleAntiRollBarSettings *> m_antiRollBars;
    VehicleControllerSettings *m_controller = nullptr;
};

class Q_QUICK3DJOLTPHYSICS_EXPORT VehicleConstraint : public AbstractPhysicsConstraint
{
    Q_OBJECT
    Q_PROPERTY(Body *body READ body WRITE setBody NOTIFY bodyChanged)
    Q_PROPERTY(VehicleConstraintSettings *settings READ settings WRITE setSettings NOTIFY settingsChanged)
    Q_PROPERTY(VehicleController *controller READ controller NOTIFY controllerChanged)
    Q_PROPERTY(QQmlListProperty<Wheel> wheels READ wheels NOTIFY wheelsChanged)
    Q_PROPERTY(int collisionTesterObjectLayer READ collisionTesterObjectLayer WRITE setCollisionTesterObjectLayer NOTIFY collisionTesterObjectLayerChanged)
    Q_PROPERTY(CollisionTester collisionTester READ collisionTester WRITE setCollisionTester NOTIFY collisionTesterChanged)
    Q_PROPERTY(float collisionTesterDiameter READ collisionTesterDiameter WRITE setCollisionTesterDiameter NOTIFY collisionTesterDiameterChanged)
    Q_PROPERTY(float collisionTesterConvexRadiusFraction READ collisionTesterConvexRadiusFraction WRITE setCollisionTesterConvexRadiusFraction NOTIFY collisionTesterConvexRadiusFractionChanged)
    Q_PROPERTY(QVector3D collisionTesterUp READ collisionTesterUp WRITE setCollisionTesterUp NOTIFY collisionTesterUpChanged)
    Q_PROPERTY(float collisionTesterMaxSlopeAngle READ collisionTesterMaxSlopeAngle WRITE setCollisionTesterMaxSlopeAngle NOTIFY collisionTesterMaxSlopeAngleChanged)
    Q_PROPERTY(QVector3D localForward READ localForward CONSTANT)
    Q_PROPERTY(QVector3D localUp READ localUp CONSTANT)
    Q_PROPERTY(int wheelCount READ wheelCount NOTIFY wheelCountChanged)
    Q_PROPERTY(QVector3D gravityOverride READ gravityOverride WRITE setGravityOverride RESET resetGravityOverride NOTIFY gravityOverrideChanged)
    Q_PROPERTY(bool gravityOverridden READ gravityOverridden NOTIFY gravityOverriddenChanged)
    QML_NAMED_ELEMENT(VehicleConstraint)
public:
    enum class CollisionTester {
        Ray,
        CastSphere,
        CastCylinder,
    };
    Q_ENUM(CollisionTester)

    explicit VehicleConstraint(QObject *parent = nullptr);
    ~VehicleConstraint() override;

    Body *body() const;
    void setBody(Body *body);

    VehicleConstraintSettings *settings() const;
    void setSettings(VehicleConstraintSettings *settings);

    VehicleController *controller() const;

    QQmlListProperty<Wheel> wheels();

    int collisionTesterObjectLayer() const;
    void setCollisionTesterObjectLayer(int collisionTesterObjectLayer);

    CollisionTester collisionTester() const;
    void setCollisionTester(CollisionTester collisionTester);

    float collisionTesterDiameter() const;
    void setCollisionTesterDiameter(float collisionTesterDiameter);

    float collisionTesterConvexRadiusFraction() const;
    void setCollisionTesterConvexRadiusFraction(float collisionTesterConvexRadiusFraction);

    QVector3D collisionTesterUp() const;
    void setCollisionTesterUp(const QVector3D &collisionTesterUp);

    float collisionTesterMaxSlopeAngle() const;
    void setCollisionTesterMaxSlopeAngle(float collisionTesterMaxSlopeAngle);

    QVector3D localForward() const;
    QVector3D localUp() const;

    QVector3D gravityOverride() const;
    void setGravityOverride(const QVector3D &gravityOverride);
    Q_INVOKABLE void resetGravityOverride();
    bool gravityOverridden() const;

    Q_INVOKABLE QVector3D getWorldUp() const;
    Q_INVOKABLE QMatrix4x4 getWheelLocalTransform(int wheelIndex,
                                                  const QVector3D &wheelRight = QVector3D(0, 1, 0),
                                                  const QVector3D &wheelUp = QVector3D(1, 0, 0)) const;
    Q_INVOKABLE QVector3D getWheelLocalPosition(int wheelIndex,
                                                const QVector3D &wheelRight = QVector3D(0, 1, 0),
                                                const QVector3D &wheelUp = QVector3D(1, 0, 0)) const;
    Q_INVOKABLE QQuaternion getWheelLocalRotation(int wheelIndex,
                                                  const QVector3D &wheelRight = QVector3D(0, 1, 0),
                                                  const QVector3D &wheelUp = QVector3D(1, 0, 0)) const;
    Q_INVOKABLE QList<QVector3D> getWheelLocalBasis(int wheelIndex) const;
    Q_INVOKABLE QMatrix4x4 getWheelWorldTransform(int wheelIndex,
                                                  const QVector3D &wheelRight = QVector3D(0, 1, 0),
                                                  const QVector3D &wheelUp = QVector3D(1, 0, 0)) const;
    Q_INVOKABLE QVector3D getWheelPosition(int wheelIndex,
                                           const QVector3D &wheelRight = QVector3D(0, 1, 0),
                                           const QVector3D &wheelUp = QVector3D(1, 0, 0)) const;
    Q_INVOKABLE QQuaternion getWheelRotation(int wheelIndex,
                                             const QVector3D &wheelRight = QVector3D(0, 1, 0),
                                             const QVector3D &wheelUp = QVector3D(1, 0, 0)) const;
    Q_INVOKABLE float getWheelRotationAngle(int wheelIndex) const;
    Q_INVOKABLE float getWheelSteerAngle(int wheelIndex) const;
    Q_INVOKABLE bool isWheelInContact(int wheelIndex) const;
    int wheelCount() const;

signals:
    void bodyChanged(Body *body);
    void settingsChanged(VehicleConstraintSettings *settings);
    void controllerChanged(VehicleController *controller);
    void wheelsChanged();
    void collisionTesterObjectLayerChanged(int collisionTesterObjectLayer);
    void collisionTesterChanged(CollisionTester collisionTester);
    void collisionTesterDiameterChanged(float collisionTesterDiameter);
    void collisionTesterConvexRadiusFractionChanged(float collisionTesterConvexRadiusFraction);
    void collisionTesterUpChanged(const QVector3D &collisionTesterUp);
    void collisionTesterMaxSlopeAngleChanged(float collisionTesterMaxSlopeAngle);
    void wheelCountChanged(int wheelCount);
    void gravityOverrideChanged(const QVector3D &gravityOverride);
    void gravityOverriddenChanged(bool gravityOverridden);

protected:
    void updateJoltObject() override;
    void cleanup() override;
    void sync() override;

private:
    void recreateController();
    void recreateWheels();
    void clearWheels();
    void updateCollisionTester();
    void applyMaxPitchRollAngle();
    void onBodyDestroyed(QObject *body);
    JPH::RefConst<JPH::VehicleCollisionTester> createCollisionTester() const;

    static qsizetype wheelsCount(QQmlListProperty<Wheel> *list);
    static Wheel *wheelsAt(QQmlListProperty<Wheel> *list, qsizetype index);

    Body *m_body = nullptr;
    VehicleConstraintSettings *m_settings = nullptr;
    VehicleController *m_controller = nullptr;
    QList<Wheel *> m_wheels;
    JPH::VehicleConstraint *m_vehicleConstraint = nullptr;
    int m_collisionTesterObjectLayer = 1;
    CollisionTester m_collisionTester = CollisionTester::Ray;
    float m_collisionTesterDiameter = 0.1f;
    float m_collisionTesterConvexRadiusFraction = 0.1f;
    QVector3D m_collisionTesterUp = QVector3D(0, 1, 0);
    float m_collisionTesterMaxSlopeAngle = 80.0f;
};

QT_END_NAMESPACE

#endif // VEHICLECONSTRAINT_P_H
