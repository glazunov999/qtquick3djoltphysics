#ifndef EXAMPLETIREMAXIMPULSECALLBACK_H
#define EXAMPLETIREMAXIMPULSECALLBACK_H

#include <QtQuick3DJoltPhysics/abstracttiremaximpulsecallback.h>

class ExampleTireMaxImpulseCallback : public AbstractTireMaxImpulseCallback
{
    Q_OBJECT
    Q_PROPERTY(float longitudinalFrictionScale READ longitudinalFrictionScale
               WRITE setLongitudinalFrictionScale NOTIFY longitudinalFrictionScaleChanged)
    Q_PROPERTY(float lateralFrictionScale READ lateralFrictionScale
               WRITE setLateralFrictionScale NOTIFY lateralFrictionScaleChanged)
public:
    explicit ExampleTireMaxImpulseCallback(QObject *parent = nullptr);

    float longitudinalFrictionScale() const;
    void setLongitudinalFrictionScale(float longitudinalFrictionScale);

    float lateralFrictionScale() const;
    void setLateralFrictionScale(float lateralFrictionScale);

    void calculate(int wheelIndex,
                   float suspensionImpulse,
                   float longitudinalFriction,
                   float lateralFriction,
                   float longitudinalSlip,
                   float lateralSlip,
                   float deltaTime,
                   float &longitudinalImpulse,
                   float &lateralImpulse) override;

signals:
    void longitudinalFrictionScaleChanged(float longitudinalFrictionScale);
    void lateralFrictionScaleChanged(float lateralFrictionScale);

private:
    float m_longitudinalFrictionScale = 10.0f;
    float m_lateralFrictionScale = 1.0f;
};

#endif // EXAMPLETIREMAXIMPULSECALLBACK_H
