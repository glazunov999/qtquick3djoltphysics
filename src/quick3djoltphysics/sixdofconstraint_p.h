#ifndef SIXDOFCONSTRAINT_P_H
#define SIXDOFCONSTRAINT_P_H

#include "abstracttwobodyphysicsconstraint_p.h"
#include "motorsettings_p.h"
#include "springsettings_p.h"

#include <QtQuick3DJoltPhysics/qtquick3djoltphysicsglobal.h>
#include <QtQuick3D/private/qquick3dnode_p.h>
#include <QtQml/QQmlEngine>

#include <Jolt/Jolt.h>
#include <Jolt/Physics/Constraints/SixDOFConstraint.h>

#include <QQuaternion>
#include <QVector3D>

#include <cfloat>

QT_BEGIN_NAMESPACE

class Q_QUICK3DJOLTPHYSICS_EXPORT SixDOFConstraintSettings : public AbstractTwoBodyPhysicsConstraintSettings
{
    Q_OBJECT
    Q_PROPERTY(QVector3D position1 READ position1 WRITE setPosition1 NOTIFY position1Changed)
    Q_PROPERTY(QVector3D position2 READ position2 WRITE setPosition2 NOTIFY position2Changed)
    Q_PROPERTY(QVector3D axisX1 READ axisX1 WRITE setAxisX1 NOTIFY axisX1Changed)
    Q_PROPERTY(QVector3D axisY1 READ axisY1 WRITE setAxisY1 NOTIFY axisY1Changed)
    Q_PROPERTY(QVector3D axisX2 READ axisX2 WRITE setAxisX2 NOTIFY axisX2Changed)
    Q_PROPERTY(QVector3D axisY2 READ axisY2 WRITE setAxisY2 NOTIFY axisY2Changed)
    Q_PROPERTY(SwingType swingType READ swingType WRITE setSwingType NOTIFY swingTypeChanged)
    Q_PROPERTY(QVector3D translationLimitsMin READ translationLimitsMin WRITE setTranslationLimitsMin NOTIFY translationLimitsMinChanged)
    Q_PROPERTY(QVector3D translationLimitsMax READ translationLimitsMax WRITE setTranslationLimitsMax NOTIFY translationLimitsMaxChanged)
    Q_PROPERTY(QVector3D rotationLimitsMin READ rotationLimitsMin WRITE setRotationLimitsMin NOTIFY rotationLimitsMinChanged)
    Q_PROPERTY(QVector3D rotationLimitsMax READ rotationLimitsMax WRITE setRotationLimitsMax NOTIFY rotationLimitsMaxChanged)
    Q_PROPERTY(QVector3D maxFrictionForce READ maxFrictionForce WRITE setMaxFrictionForce NOTIFY maxFrictionForceChanged)
    Q_PROPERTY(QVector3D maxFrictionTorque READ maxFrictionTorque WRITE setMaxFrictionTorque NOTIFY maxFrictionTorqueChanged)
    Q_PROPERTY(SpringSettings *limitsSpringSettingsX READ limitsSpringSettingsX WRITE setLimitsSpringSettingsX NOTIFY limitsSpringSettingsXChanged)
    Q_PROPERTY(SpringSettings *limitsSpringSettingsY READ limitsSpringSettingsY WRITE setLimitsSpringSettingsY NOTIFY limitsSpringSettingsYChanged)
    Q_PROPERTY(SpringSettings *limitsSpringSettingsZ READ limitsSpringSettingsZ WRITE setLimitsSpringSettingsZ NOTIFY limitsSpringSettingsZChanged)
    Q_PROPERTY(MotorSettings *translationMotorSettingsX READ translationMotorSettingsX WRITE setTranslationMotorSettingsX NOTIFY translationMotorSettingsXChanged)
    Q_PROPERTY(MotorSettings *translationMotorSettingsY READ translationMotorSettingsY WRITE setTranslationMotorSettingsY NOTIFY translationMotorSettingsYChanged)
    Q_PROPERTY(MotorSettings *translationMotorSettingsZ READ translationMotorSettingsZ WRITE setTranslationMotorSettingsZ NOTIFY translationMotorSettingsZChanged)
    Q_PROPERTY(MotorSettings *rotationMotorSettingsX READ rotationMotorSettingsX WRITE setRotationMotorSettingsX NOTIFY rotationMotorSettingsXChanged)
    Q_PROPERTY(MotorSettings *rotationMotorSettingsY READ rotationMotorSettingsY WRITE setRotationMotorSettingsY NOTIFY rotationMotorSettingsYChanged)
    Q_PROPERTY(MotorSettings *rotationMotorSettingsZ READ rotationMotorSettingsZ WRITE setRotationMotorSettingsZ NOTIFY rotationMotorSettingsZChanged)
    QML_NAMED_ELEMENT(SixDOFConstraintSettings)
public:
    enum class SwingType {
        Cone,
        Pyramid,
    };
    Q_ENUM(SwingType)

    explicit SixDOFConstraintSettings(QObject *parent = nullptr);

    QVector3D position1() const;
    void setPosition1(const QVector3D &position1);

    QVector3D position2() const;
    void setPosition2(const QVector3D &position2);

    QVector3D axisX1() const;
    void setAxisX1(const QVector3D &axisX1);

    QVector3D axisY1() const;
    void setAxisY1(const QVector3D &axisY1);

    QVector3D axisX2() const;
    void setAxisX2(const QVector3D &axisX2);

    QVector3D axisY2() const;
    void setAxisY2(const QVector3D &axisY2);

    SwingType swingType() const;
    void setSwingType(SwingType swingType);

    QVector3D translationLimitsMin() const;
    void setTranslationLimitsMin(const QVector3D &translationLimitsMin);

    QVector3D translationLimitsMax() const;
    void setTranslationLimitsMax(const QVector3D &translationLimitsMax);

    QVector3D rotationLimitsMin() const;
    void setRotationLimitsMin(const QVector3D &rotationLimitsMin);

    QVector3D rotationLimitsMax() const;
    void setRotationLimitsMax(const QVector3D &rotationLimitsMax);

    QVector3D maxFrictionForce() const;
    void setMaxFrictionForce(const QVector3D &maxFrictionForce);

    QVector3D maxFrictionTorque() const;
    void setMaxFrictionTorque(const QVector3D &maxFrictionTorque);

    SpringSettings *limitsSpringSettingsX() const;
    void setLimitsSpringSettingsX(SpringSettings *limitsSpringSettings);

    SpringSettings *limitsSpringSettingsY() const;
    void setLimitsSpringSettingsY(SpringSettings *limitsSpringSettings);

    SpringSettings *limitsSpringSettingsZ() const;
    void setLimitsSpringSettingsZ(SpringSettings *limitsSpringSettings);

    MotorSettings *translationMotorSettingsX() const;
    void setTranslationMotorSettingsX(MotorSettings *motorSettings);

    MotorSettings *translationMotorSettingsY() const;
    void setTranslationMotorSettingsY(MotorSettings *motorSettings);

    MotorSettings *translationMotorSettingsZ() const;
    void setTranslationMotorSettingsZ(MotorSettings *motorSettings);

    MotorSettings *rotationMotorSettingsX() const;
    void setRotationMotorSettingsX(MotorSettings *motorSettings);

    MotorSettings *rotationMotorSettingsY() const;
    void setRotationMotorSettingsY(MotorSettings *motorSettings);

    MotorSettings *rotationMotorSettingsZ() const;
    void setRotationMotorSettingsZ(MotorSettings *motorSettings);

    JPH::Ref<JPH::TwoBodyConstraintSettings> createJoltTwoBodyConstraintSettings(const QQuick3DNode *localFrame = nullptr) const override;
    void mapToWorld(JPH::TwoBodyConstraintSettings *settings,
                    const QQuick3DNode *localFrame) const override;

signals:
    void position1Changed(const QVector3D &position1);
    void position2Changed(const QVector3D &position2);
    void axisX1Changed(const QVector3D &axisX1);
    void axisY1Changed(const QVector3D &axisY1);
    void axisX2Changed(const QVector3D &axisX2);
    void axisY2Changed(const QVector3D &axisY2);
    void swingTypeChanged(SwingType swingType);
    void translationLimitsMinChanged(const QVector3D &translationLimitsMin);
    void translationLimitsMaxChanged(const QVector3D &translationLimitsMax);
    void rotationLimitsMinChanged(const QVector3D &rotationLimitsMin);
    void rotationLimitsMaxChanged(const QVector3D &rotationLimitsMax);
    void maxFrictionForceChanged(const QVector3D &maxFrictionForce);
    void maxFrictionTorqueChanged(const QVector3D &maxFrictionTorque);
    void limitsSpringSettingsXChanged(SpringSettings *limitsSpringSettings);
    void limitsSpringSettingsYChanged(SpringSettings *limitsSpringSettings);
    void limitsSpringSettingsZChanged(SpringSettings *limitsSpringSettings);
    void translationMotorSettingsXChanged(MotorSettings *motorSettings);
    void translationMotorSettingsYChanged(MotorSettings *motorSettings);
    void translationMotorSettingsZChanged(MotorSettings *motorSettings);
    void rotationMotorSettingsXChanged(MotorSettings *motorSettings);
    void rotationMotorSettingsYChanged(MotorSettings *motorSettings);
    void rotationMotorSettingsZChanged(MotorSettings *motorSettings);

private:
    template<typename T>
    bool assignSubSettings(T *SixDOFConstraintSettings::*slot, T *settings);

    QVector3D m_position1;
    QVector3D m_position2;
    QVector3D m_axisX1 = QVector3D(1, 0, 0);
    QVector3D m_axisY1 = QVector3D(0, 1, 0);
    QVector3D m_axisX2 = QVector3D(1, 0, 0);
    QVector3D m_axisY2 = QVector3D(0, 1, 0);
    SwingType m_swingType = SwingType::Cone;
    QVector3D m_translationLimitsMin = QVector3D(-FLT_MAX, -FLT_MAX, -FLT_MAX);
    QVector3D m_translationLimitsMax = QVector3D(FLT_MAX, FLT_MAX, FLT_MAX);
    QVector3D m_rotationLimitsMin = QVector3D(-FLT_MAX, -FLT_MAX, -FLT_MAX);
    QVector3D m_rotationLimitsMax = QVector3D(FLT_MAX, FLT_MAX, FLT_MAX);
    QVector3D m_maxFrictionForce;
    QVector3D m_maxFrictionTorque;
    SpringSettings *m_limitsSpringSettingsX = nullptr;
    SpringSettings *m_limitsSpringSettingsY = nullptr;
    SpringSettings *m_limitsSpringSettingsZ = nullptr;
    MotorSettings *m_translationMotorSettingsX = nullptr;
    MotorSettings *m_translationMotorSettingsY = nullptr;
    MotorSettings *m_translationMotorSettingsZ = nullptr;
    MotorSettings *m_rotationMotorSettingsX = nullptr;
    MotorSettings *m_rotationMotorSettingsY = nullptr;
    MotorSettings *m_rotationMotorSettingsZ = nullptr;
};

class Q_QUICK3DJOLTPHYSICS_EXPORT SixDOFConstraint : public AbstractTwoBodyPhysicsConstraint
{
    Q_OBJECT
    Q_PROPERTY(SixDOFConstraintSettings *settings READ settings WRITE setSettings NOTIFY settingsChanged)
    QML_NAMED_ELEMENT(SixDOFConstraint)
public:
    enum class Axis {
        TranslationX,
        TranslationY,
        TranslationZ,
        RotationX,
        RotationY,
        RotationZ,
    };
    Q_ENUM(Axis)

    enum class MotorState {
        Off,
        Velocity,
        Position,
    };
    Q_ENUM(MotorState)

    explicit SixDOFConstraint(QObject *parent = nullptr);
    ~SixDOFConstraint() override;

    SixDOFConstraintSettings *settings() const;
    void setSettings(SixDOFConstraintSettings *settings);

    Q_INVOKABLE void setTranslationLimits(const QVector3D &limitsMin, const QVector3D &limitsMax);
    Q_INVOKABLE void setRotationLimits(const QVector3D &limitsMin, const QVector3D &limitsMax);

    Q_INVOKABLE bool isFixedAxis(Axis axis) const;
    Q_INVOKABLE bool isFreeAxis(Axis axis) const;

    Q_INVOKABLE void setMaxFriction(Axis axis, float friction);
    Q_INVOKABLE float getMaxFriction(Axis axis) const;

    Q_INVOKABLE void setMotorState(Axis axis, MotorState state);
    Q_INVOKABLE MotorState getMotorState(Axis axis) const;

    Q_INVOKABLE void setTargetVelocityCS(const QVector3D &velocity);
    Q_INVOKABLE QVector3D getTargetVelocityCS() const;

    Q_INVOKABLE void setTargetAngularVelocityCS(const QVector3D &angularVelocity);
    Q_INVOKABLE QVector3D getTargetAngularVelocityCS() const;

    Q_INVOKABLE void setTargetPositionCS(const QVector3D &position);
    Q_INVOKABLE QVector3D getTargetPositionCS() const;

    Q_INVOKABLE void setTargetOrientationCS(const QQuaternion &orientation);
    Q_INVOKABLE QQuaternion getTargetOrientationCS() const;

    Q_INVOKABLE void setTargetOrientationBS(const QQuaternion &orientation);

    Q_INVOKABLE QQuaternion getRotationInConstraintSpace() const;

signals:
    void settingsChanged(SixDOFConstraintSettings *settings);

protected:
    void updateJoltObject() override;

private:
    JPH::SixDOFConstraint *joltConstraint() const;

    SixDOFConstraintSettings *m_settings = nullptr;
};

QT_END_NAMESPACE

#endif // SIXDOFCONSTRAINT_P_H
