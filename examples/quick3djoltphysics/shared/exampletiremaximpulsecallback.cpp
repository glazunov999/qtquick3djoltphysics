#include "exampletiremaximpulsecallback.h"

ExampleTireMaxImpulseCallback::ExampleTireMaxImpulseCallback(QObject *parent)
    : AbstractTireMaxImpulseCallback(parent)
{
}

float ExampleTireMaxImpulseCallback::longitudinalFrictionScale() const
{
    return m_longitudinalFrictionScale;
}

void ExampleTireMaxImpulseCallback::setLongitudinalFrictionScale(float longitudinalFrictionScale)
{
    if (qFuzzyCompare(m_longitudinalFrictionScale, longitudinalFrictionScale))
        return;
    m_longitudinalFrictionScale = longitudinalFrictionScale;
    emit longitudinalFrictionScaleChanged(m_longitudinalFrictionScale);
}

float ExampleTireMaxImpulseCallback::lateralFrictionScale() const
{
    return m_lateralFrictionScale;
}

void ExampleTireMaxImpulseCallback::setLateralFrictionScale(float lateralFrictionScale)
{
    if (qFuzzyCompare(m_lateralFrictionScale, lateralFrictionScale))
        return;
    m_lateralFrictionScale = lateralFrictionScale;
    emit lateralFrictionScaleChanged(m_lateralFrictionScale);
}

void ExampleTireMaxImpulseCallback::calculate(int, float suspensionImpulse, float longitudinalFriction,
                                              float lateralFriction, float, float, float,
                                              float &longitudinalImpulse, float &lateralImpulse)
{
    longitudinalImpulse = m_longitudinalFrictionScale * longitudinalFriction * suspensionImpulse;
    lateralImpulse = m_lateralFrictionScale * lateralFriction * suspensionImpulse;
}
