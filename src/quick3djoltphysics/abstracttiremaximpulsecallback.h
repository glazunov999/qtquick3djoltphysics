#ifndef ABSTRACTTIREMAXIMPULSECALLBACK_H
#define ABSTRACTTIREMAXIMPULSECALLBACK_H

#include <QtQuick3DJoltPhysics/qtquick3djoltphysicsglobal.h>
#include <QtQml/QQmlEngine>
#include <QObject>

QT_BEGIN_NAMESPACE

class Q_QUICK3DJOLTPHYSICS_EXPORT AbstractTireMaxImpulseCallback : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(TireMaxImpulseCallback)
    QML_UNCREATABLE("abstract interface")
public:
    explicit AbstractTireMaxImpulseCallback(QObject *parent = nullptr);
    ~AbstractTireMaxImpulseCallback() override;

    virtual void calculate(int wheelIndex,
                           float suspensionImpulse,
                           float longitudinalFriction,
                           float lateralFriction,
                           float longitudinalSlip,
                           float lateralSlip,
                           float deltaTime,
                           float &longitudinalImpulse,
                           float &lateralImpulse) = 0;
};

QT_END_NAMESPACE

#endif // ABSTRACTTIREMAXIMPULSECALLBACK_H
