#ifndef ABSTRACTSHAPE_P_H
#define ABSTRACTSHAPE_P_H

#include <QtQuick3DJoltPhysics/qtquick3djoltphysicsglobal.h>
#include <QtQuick3D/private/qquick3dnode_p.h>
#include <QtQml/QQmlEngine>
#include <QtGlobal>
#include <QList>
#include <QMatrix4x4>
#include <QVector3D>

#include <Jolt/Jolt.h>
#include <Jolt/Core/Reference.h>
#include <Jolt/Physics/Collision/Shape/Shape.h>

QT_BEGIN_NAMESPACE

class AbstractPhysicsMaterial;

class Q_QUICK3DJOLTPHYSICS_EXPORT AbstractShape : public QQuick3DNode
{
    Q_OBJECT
    Q_PROPERTY(float density READ density WRITE setDensity NOTIFY densityChanged)
    Q_PROPERTY(AbstractPhysicsMaterial *material READ material WRITE setMaterial NOTIFY materialChanged)
    Q_PROPERTY(quint64 userData READ userData WRITE setUserData NOTIFY userDataChanged)
    QML_NAMED_ELEMENT(Shape)
    QML_UNCREATABLE("abstract interface")
public:
    explicit AbstractShape(QQuick3DNode *parent = nullptr);
    virtual ~AbstractShape();

    float density() const;
    void setDensity(float density);

    AbstractPhysicsMaterial *material() const;
    void setMaterial(AbstractPhysicsMaterial *material);

    quint64 userData() const;
    void setUserData(quint64 userData);

    virtual JPH::Ref<JPH::Shape> getJoltShape();
    Q_INVOKABLE AbstractPhysicsMaterial *getMaterial(quint32 subShapeID = ~quint32(0)) const;
    Q_INVOKABLE QVector3D getSurfaceNormal(quint32 subShapeID, const QVector3D &localSurfacePosition) const;
    Q_INVOKABLE QList<QVector3D> getSupportingFace(quint32 subShapeID,
                                                   const QVector3D &direction,
                                                   const QVector3D &scale = QVector3D(1, 1, 1),
                                                   const QMatrix4x4 &centerOfMassTransform = QMatrix4x4()) const;
    Q_INVOKABLE quint64 getSubShapeUserData(quint32 subShapeID = ~quint32(0)) const;

signals:
    void changed();
    void transformChanged();
    void densityChanged(float density);
    void materialChanged(AbstractPhysicsMaterial *material);
    void userDataChanged(quint64 userData);

protected:
    virtual void createJoltShape() = 0;
    void updateJoltShape();
    virtual void handleShapeChange();
    void componentComplete() override;

    QVector3D physicsScale() const;
    const JPH::PhysicsMaterial *joltMaterial() const;
    static const JPH::PhysicsMaterial *joltMaterial(const AbstractPhysicsMaterial *material);

    JPH::Ref<JPH::Shape> m_joltShape = nullptr;

private:
    void handleSceneScaleChange();
    void updateJoltShapeDensity();
    void updateJoltShapeMaterial();
    bool isCompoundChild() const;

    float m_density = 1000.0f;
    AbstractPhysicsMaterial *m_material = nullptr;
    quint64 m_userData = 0;
    QVector3D m_prevPhysicsScale;
    QMetaObject::Connection m_materialConnection;

    friend class Body;
};

QT_END_NAMESPACE

#endif // ABSTRACTSHAPE_P_H
