#ifndef ABSTRACTPHYSICSMATERIAL_H
#define ABSTRACTPHYSICSMATERIAL_H

#include <QtQuick3DJoltPhysics/qtquick3djoltphysicsglobal.h>
#include <QtQml/QQmlEngine>
#include <QColor>
#include <QObject>
#include <QString>

namespace JPH {
class PhysicsMaterial;
}

QT_BEGIN_NAMESPACE

class Q_QUICK3DJOLTPHYSICS_EXPORT AbstractPhysicsMaterial : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString debugName READ debugName WRITE setDebugName NOTIFY debugNameChanged)
    Q_PROPERTY(QColor debugColor READ debugColor WRITE setDebugColor NOTIFY debugColorChanged)
    QML_NAMED_ELEMENT(PhysicsMaterial)
    QML_UNCREATABLE("abstract interface")
public:
    explicit AbstractPhysicsMaterial(QObject *parent = nullptr);
    ~AbstractPhysicsMaterial() override;

    QString debugName() const;
    void setDebugName(const QString &debugName);

    QColor debugColor() const;
    void setDebugColor(const QColor &debugColor);

signals:
    void debugNameChanged(const QString &debugName);
    void debugColorChanged(const QColor &debugColor);
    void changed();

private:
    const JPH::PhysicsMaterial *getJoltMaterial() const;
    static AbstractPhysicsMaterial *fromJolt(const JPH::PhysicsMaterial *material);
    void updateJoltMaterial();

    QString m_debugName = QStringLiteral("Unknown");
    QColor m_debugColor = QColor(128, 128, 128);
    JPH::PhysicsMaterial *m_joltMaterial = nullptr;

    friend class AbstractShape;
    friend class AbstractPhysicsCharacter;
    friend class Body;
    friend class CharacterContactListenerImpl;
    friend class PhysicsSystem;
};

QT_END_NAMESPACE

#endif // ABSTRACTPHYSICSMATERIAL_H
