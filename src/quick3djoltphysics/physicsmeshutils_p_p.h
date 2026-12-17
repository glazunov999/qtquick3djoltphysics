#ifndef PHYSICSMESHUTILS_P_P_H
#define PHYSICSMESHUTILS_P_P_H

#include <QtQuick3DJoltPhysics/qtquick3djoltphysicsglobal.h>
#include <QtQuick3DUtils/private/qssgmesh_p.h>
#include <QtQuick3D/QQuick3DGeometry>

#include <QVector3D>
#include <QVector4D>
#include <QHash>
#include <QVector>

#include <Jolt/Jolt.h>
#include <Jolt/Geometry/Triangle.h>

#include <optional>

namespace JPH {
class ConvexHullShapeSettings;
class MeshShapeSettings;
}

QT_BEGIN_NAMESPACE

class Mesh
{
public:
    Mesh(const QString &qmlSource) : m_meshPath(qmlSource) { }
    Mesh(const QQuick3DGeometry *geometrySource) : m_meshGeometry(geometrySource) {}
    ~Mesh();

    void ref() { ++m_refCount; }
    int deref() { return --m_refCount; }

    JPH::ConvexHullShapeSettings *convexHullShapeSettings();
    JPH::MeshShapeSettings *meshShapeSettings();
    QVector4D triangleAttribute(QQuick3DGeometry::Attribute::Semantic semantic, quint32 triangleIndex,
                                const QVector3D &position) const;
    const QVector<quint32> &triangleSubsets() const { return m_triangleSubsets; }

private:
    void loadSsgMesh();
    void loadTriangleSubsets(quint32 triangleCount);
    bool findVertexAttribute(QQuick3DGeometry::Attribute::Semantic semantic, int *offset,
                             int *componentCount) const;
    JPH::ConvexHullShapeSettings *convexHullShapeSettingsSource();
    JPH::ConvexHullShapeSettings *convexHullShapeSettingsGeometrySource();
    JPH::MeshShapeSettings *meshShapeSettingsSource();
    JPH::MeshShapeSettings *meshShapeSettingsGeometrySource();

    QString m_meshPath;
    const QQuick3DGeometry *m_meshGeometry = nullptr;
    QSSGMesh::Mesh m_ssgMesh;
    int m_posOffset = 0;

    JPH::ConvexHullShapeSettings *m_convexHullShapeSettings = nullptr;
    JPH::MeshShapeSettings *m_meshShapeSettings = nullptr;
    QVector<quint32> m_triangleSubsets;
    int m_refCount = 0;
};

class MeshManager
{
public:
    static Mesh *getMesh(const QUrl &source, const QObject *contextObject);
    static Mesh *getMesh(QQuick3DGeometry *source);
    static void releaseMesh(Mesh *mesh);

private:
    static QHash<QString, Mesh *> g_sourceMeshHash;
    static QHash<QQuick3DGeometry *, Mesh *> m_geometryMeshHash;
};

QT_END_NAMESPACE

#endif // PHYSICSMESHUTILS_P_P_H
