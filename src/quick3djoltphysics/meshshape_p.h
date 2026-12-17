#ifndef MESHSHAPE_P_H
#define MESHSHAPE_P_H

#include "abstractshape_p.h"
#include "abstractphysicsmaterial.h"

#include <QtQuick3D/QQuick3DGeometry>
#include <QList>
#include <QVector3D>
#include <QVector4D>

namespace JPH {
class MeshShapeSettings;
}

QT_BEGIN_NAMESPACE

class Mesh;

class Q_QUICK3DJOLTPHYSICS_EXPORT MeshShape : public AbstractShape
{
    Q_OBJECT
    Q_PROPERTY(QUrl source READ source WRITE setSource NOTIFY sourceChanged)
    Q_PROPERTY(QQuick3DGeometry *geometry READ geometry WRITE setGeometry NOTIFY geometryChanged)
    Q_PROPERTY(float activeEdgeCosThresholdAngle READ activeEdgeCosThresholdAngle WRITE setActiveEdgeCosThresholdAngle NOTIFY activeEdgeCosThresholdAngleChanged)
    Q_PROPERTY(bool perTriangleUserData READ perTriangleUserData WRITE setPerTriangleUserData NOTIFY perTriangleUserDataChanged)
    Q_PROPERTY(QList<AbstractPhysicsMaterial *> materials READ materials WRITE setMaterials NOTIFY materialsChanged)
    QML_NAMED_ELEMENT(MeshShape)
public:
    enum Attribute {
        Position = QQuick3DGeometry::Attribute::PositionSemantic,
        Normal = QQuick3DGeometry::Attribute::NormalSemantic,
        TexCoord0 = QQuick3DGeometry::Attribute::TexCoord0Semantic,
        TexCoord1 = QQuick3DGeometry::Attribute::TexCoord1Semantic,
        Tangent = QQuick3DGeometry::Attribute::TangentSemantic,
        Binormal = QQuick3DGeometry::Attribute::BinormalSemantic,
        Joint = QQuick3DGeometry::Attribute::JointSemantic,
        Weight = QQuick3DGeometry::Attribute::WeightSemantic,
        Color = QQuick3DGeometry::Attribute::ColorSemantic
    };
    Q_ENUM(Attribute)

    MeshShape(QQuick3DNode *parent = nullptr);
    ~MeshShape() override;

    const QUrl &source() const;
    void setSource(const QUrl &newSource);
    QQuick3DGeometry *geometry() const;
    void setGeometry(QQuick3DGeometry *newGeometry);
    float activeEdgeCosThresholdAngle() const;
    void setActiveEdgeCosThresholdAngle(float activeEdgeCosThresholdAngle);
    bool perTriangleUserData() const;
    void setPerTriangleUserData(bool perTriangleUserData);
    QList<AbstractPhysicsMaterial *> materials() const;
    void setMaterials(const QList<AbstractPhysicsMaterial *> &materials);

    Q_INVOKABLE quint32 getMaterialIndex(quint32 subShapeID) const;
    Q_INVOKABLE quint32 getTriangleUserData(quint32 subShapeID) const;
    Q_INVOKABLE QVector4D getTriangleAttribute(MeshShape::Attribute attribute, quint32 subShapeID,
                                               const QVector3D &hitPos) const;

signals:
    void sourceChanged();
    void geometryChanged();
    void activeEdgeCosThresholdAngleChanged();
    void perTriangleUserDataChanged();
    void materialsChanged();

protected:
    void createJoltShape() override;

    Mesh *m_mesh = nullptr;

private:
    void applyMaterials(JPH::MeshShapeSettings *settings) const;

    QUrl m_meshSource;
    QQuick3DGeometry *m_geometry = nullptr;
    float m_activeEdgeCosThresholdAngle = 0.996195f;
    bool m_perTriangleUserData = false;
    // one for each subset of the mesh, in its order; repeats are one Jolt material
    QList<AbstractPhysicsMaterial *> m_materials;
};

QT_END_NAMESPACE

#endif // MESHSHAPE_P_H
