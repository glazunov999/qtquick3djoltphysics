#include "meshshape_p.h"
#include "physicsmeshutils_p_p.h"
#include "physicsutils_p.h"
#include "physicssystem_p.h"

#include <QFile>
#include <QFileInfo>
#include <QtQuick3D/QQuick3DGeometry>

#include <Jolt/Jolt.h>
#include <Jolt/Physics/Collision/Shape/MeshShape.h>
#include <Jolt/Physics/Collision/Shape/ConvexHullShape.h>
#include <Jolt/Physics/Collision/Shape/DecoratedShape.h>
#include <Jolt/Physics/Collision/Shape/ScaledShape.h>
#include <Jolt/Physics/Collision/Shape/SubShapeID.h>

#include <QDebug>

QT_BEGIN_NAMESPACE

static QQuick3DGeometry::Attribute
attributeBySemantic(const QQuick3DGeometry *geometry,
                    QQuick3DGeometry::Attribute::Semantic semantic)
{
    for (int i = 0; i < geometry->attributeCount(); i++) {
        const auto attr = geometry->attribute(i);
        if (attr.semantic == semantic)
            return attr;
    }

    Q_UNREACHABLE();
    return QQuick3DGeometry::Attribute();
}

static bool findAttribute(const QQuick3DGeometry *geometry,
                          QQuick3DGeometry::Attribute::Semantic semantic,
                          QQuick3DGeometry::Attribute *out)
{
    for (int i = 0; i < geometry->attributeCount(); i++) {
        const auto attr = geometry->attribute(i);
        if (attr.semantic == semantic) {
            *out = attr;
            return true;
        }
    }
    return false;
}

static std::optional<QVector3D> barycentric(const QVector3D &p0, const QVector3D &p1,
                                            const QVector3D &p2, const QVector3D &p)
{
    const QVector3D v0 = p1 - p0;
    const QVector3D v1 = p2 - p0;
    const QVector3D v2 = p - p0;
    const float d00 = QVector3D::dotProduct(v0, v0);
    const float d01 = QVector3D::dotProduct(v0, v1);
    const float d11 = QVector3D::dotProduct(v1, v1);
    const float d20 = QVector3D::dotProduct(v2, v0);
    const float d21 = QVector3D::dotProduct(v2, v1);
    const float denom = d00 * d11 - d01 * d01;
    if (qFuzzyIsNull(denom))
        return std::nullopt;
    const float v = (d11 * d20 - d01 * d21) / denom;
    const float w = (d00 * d21 - d01 * d20) / denom;
    return QVector3D(1.0f - v - w, v, w);
}

static const char *ssgAttributeName(QQuick3DGeometry::Attribute::Semantic semantic)
{
    switch (semantic) {
    case QQuick3DGeometry::Attribute::PositionSemantic:
        return QSSGMesh::MeshInternal::getPositionAttrName();
    case QQuick3DGeometry::Attribute::NormalSemantic:
        return QSSGMesh::MeshInternal::getNormalAttrName();
    case QQuick3DGeometry::Attribute::TexCoord0Semantic:
        return QSSGMesh::MeshInternal::getUV0AttrName();
    case QQuick3DGeometry::Attribute::TexCoord1Semantic:
        return QSSGMesh::MeshInternal::getUV1AttrName();
    case QQuick3DGeometry::Attribute::TangentSemantic:
        return QSSGMesh::MeshInternal::getTexTanAttrName();
    case QQuick3DGeometry::Attribute::BinormalSemantic:
        return QSSGMesh::MeshInternal::getTexBinormalAttrName();
    case QQuick3DGeometry::Attribute::JointSemantic:
        return QSSGMesh::MeshInternal::getJointAttrName();
    case QQuick3DGeometry::Attribute::WeightSemantic:
        return QSSGMesh::MeshInternal::getWeightAttrName();
    case QQuick3DGeometry::Attribute::ColorSemantic:
        return QSSGMesh::MeshInternal::getColorAttrName();
    default:
        return nullptr;
    }
}

static int geometryComponentCount(QQuick3DGeometry::Attribute::Semantic semantic)
{
    switch (semantic) {
    case QQuick3DGeometry::Attribute::TexCoord0Semantic:
    case QQuick3DGeometry::Attribute::TexCoord1Semantic:
        return 2;
    case QQuick3DGeometry::Attribute::JointSemantic:
    case QQuick3DGeometry::Attribute::WeightSemantic:
    case QQuick3DGeometry::Attribute::ColorSemantic:
        return 4;
    default:
        return 3;
    }
}

static QVector4D readVertexValue(const char *vertices, int stride, quint32 vertex, int offset,
                                 int componentCount)
{
    const float *data = reinterpret_cast<const float *>(vertices + vertex * stride + offset);
    QVector4D value;
    for (int i = 0; i < componentCount && i < 4; ++i)
        value[i] = data[i];
    return value;
}

Mesh::~Mesh()
{
    delete m_convexHullShapeSettings;
    m_convexHullShapeSettings = nullptr;
    delete m_meshShapeSettings;
    m_meshShapeSettings = nullptr;
}

bool Mesh::findVertexAttribute(QQuick3DGeometry::Attribute::Semantic semantic, int *offset,
                               int *componentCount) const
{
    if (m_meshGeometry) {
        QQuick3DGeometry::Attribute attribute;
        if (!findAttribute(m_meshGeometry, semantic, &attribute)
            || attribute.componentType != QQuick3DGeometry::Attribute::F32Type)
            return false;
        *offset = attribute.offset;
        *componentCount = geometryComponentCount(semantic);
        return true;
    }

    const char *name = ssgAttributeName(semantic);
    if (name == nullptr)
        return false;
    const auto entries = m_ssgMesh.vertexBuffer().entries;
    for (const auto &entry : entries) {
        if (entry.name == name) {
            *offset = int(entry.offset);
            *componentCount = int(entry.componentCount);
            return true;
        }
    }
    return false;
}

QVector4D Mesh::triangleAttribute(QQuick3DGeometry::Attribute::Semantic semantic,
                                  quint32 triangleIndex, const QVector3D &position) const
{
    QByteArray vertexBuffer;
    QByteArray indexBuffer;
    int stride = 0;
    bool u16IndexType = false;
    if (m_meshGeometry) {
        vertexBuffer = m_meshGeometry->vertexData();
        indexBuffer = m_meshGeometry->indexData();
        stride = m_meshGeometry->stride();
        QQuick3DGeometry::Attribute indexAttribute;
        if (findAttribute(m_meshGeometry, QQuick3DGeometry::Attribute::IndexSemantic, &indexAttribute))
            u16IndexType = indexAttribute.componentType == QQuick3DGeometry::Attribute::U16Type;
    } else if (m_ssgMesh.isValid()) {
        vertexBuffer = m_ssgMesh.vertexBuffer().data;
        indexBuffer = m_ssgMesh.indexBuffer().data;
        stride = int(m_ssgMesh.vertexBuffer().stride);
        u16IndexType = m_ssgMesh.indexBuffer().componentType
                == QSSGMesh::Mesh::ComponentType::UnsignedInt16;
    }
    if (stride == 0)
        return {};

    int positionOffset = 0;
    int positionCount = 0;
    int offset = 0;
    int componentCount = 0;
    if (!findVertexAttribute(QQuick3DGeometry::Attribute::PositionSemantic, &positionOffset, &positionCount)
        || !findVertexAttribute(semantic, &offset, &componentCount))
        return {};

    const quint32 numVertices = quint32(vertexBuffer.size() / stride);
    quint32 vertices[3];
    for (int i = 0; i < 3; ++i) {
        const quint32 corner = triangleIndex * 3 + quint32(i);
        if (indexBuffer.isEmpty()) {
            vertices[i] = corner;
        } else if (u16IndexType) {
            if (corner >= quint32(indexBuffer.size() / sizeof(quint16)))
                return {};
            vertices[i] = reinterpret_cast<const quint16 *>(indexBuffer.constData())[corner];
        } else {
            if (corner >= quint32(indexBuffer.size() / sizeof(quint32)))
                return {};
            vertices[i] = reinterpret_cast<const quint32 *>(indexBuffer.constData())[corner];
        }
        if (vertices[i] >= numVertices)
            return {};
    }

    const char *data = vertexBuffer.constData();
    const auto weights = barycentric(
        readVertexValue(data, stride, vertices[0], positionOffset, 3).toVector3D(),
        readVertexValue(data, stride, vertices[1], positionOffset, 3).toVector3D(),
        readVertexValue(data, stride, vertices[2], positionOffset, 3).toVector3D(), position);
    if (!weights)
        return {};

    return readVertexValue(data, stride, vertices[0], offset, componentCount) * weights->x()
            + readVertexValue(data, stride, vertices[1], offset, componentCount) * weights->y()
            + readVertexValue(data, stride, vertices[2], offset, componentCount) * weights->z();
}

JPH::ConvexHullShapeSettings *Mesh::convexHullShapeSettings()
{
    if (m_convexHullShapeSettings)
        return m_convexHullShapeSettings;

    if (m_meshGeometry)
        return convexHullShapeSettingsGeometrySource();
    if (!m_meshPath.isEmpty())
        return convexHullShapeSettingsSource();
    return nullptr;
}

JPH::MeshShapeSettings *Mesh::meshShapeSettings()
{
    if (m_meshShapeSettings)
        return m_meshShapeSettings;

    if (m_meshGeometry)
        return meshShapeSettingsGeometrySource();
    if (!m_meshPath.isEmpty())
        return meshShapeSettingsSource();
    return nullptr;
}

void Mesh::loadSsgMesh()
{
    if (m_ssgMesh.isValid())
        return;

    static const char *compTypes[] = { "Null",  "UnsignedInt8",  "Int8",    "UnsignedInt16",
                                       "Int16", "UnsignedInt32", "Int32",   "UnsignedInt64",
                                       "Int64", "Float16",       "Float32", "Float64" };

    QFileInfo fileInfo = QFileInfo(m_meshPath);
    if (fileInfo.exists()) {
        QFile file(fileInfo.absoluteFilePath());
        if (file.open(QFile::ReadOnly))
            m_ssgMesh = QSSGMesh::Mesh::loadMesh(&file);
    }

    qCDebug(lcQuick3dJoltPhysics) << "Loaded SSG mesh from" << m_meshPath << m_ssgMesh.isValid()
                                  << "draw" << int(m_ssgMesh.drawMode()) << "wind"
                                  << int(m_ssgMesh.winding()) << "subs" << m_ssgMesh.subsets().count()
                                  << "attrs" << m_ssgMesh.vertexBuffer().entries.count()
                                  << m_ssgMesh.vertexBuffer().data.size() << "stride"
                                  << m_ssgMesh.vertexBuffer().stride << "verts"
                                  << m_ssgMesh.vertexBuffer().data.size()
                        / m_ssgMesh.vertexBuffer().stride;

    for (auto &v : m_ssgMesh.vertexBuffer().entries) {
        qCDebug(lcQuick3dJoltPhysics) << "  attr" << v.name << compTypes[int(v.componentType)] << "cc"
                                      << v.componentCount << "offs" << v.offset;
        Q_ASSERT(v.componentType == QSSGMesh::Mesh::ComponentType::Float32);
        if (v.name == QSSGMesh::MeshInternal::getPositionAttrName())
            m_posOffset = int(v.offset);
    }

    if (m_ssgMesh.isValid()) {
        auto sub = m_ssgMesh.subsets().constFirst();
        qCDebug(lcQuick3dJoltPhysics) << "..." << sub.name << "count" << sub.count << "bounds"
                                      << sub.bounds.min << sub.bounds.max << "offset" << sub.offset;
    }

    if (!m_ssgMesh.isValid())
        qCWarning(lcQuick3dJoltPhysics) << "Could not read mesh from" << m_meshPath;
}

JPH::ConvexHullShapeSettings *Mesh::convexHullShapeSettingsSource()
{
    delete m_convexHullShapeSettings;
    m_convexHullShapeSettings = nullptr;

    loadSsgMesh();

    if (!m_ssgMesh.isValid())
        return nullptr;

    const auto stride = m_ssgMesh.vertexBuffer().stride;
    const auto numVertices = m_ssgMesh.vertexBuffer().data.size() / stride;
    const auto vStride = stride / sizeof(float);
    const auto vertexData = reinterpret_cast<const float *>(m_ssgMesh.vertexBuffer().data.constData() + m_posOffset);

    if (stride == 0) {
        qWarning() << "Mesh: Invalid geometry, stride is zero.";
        return nullptr;
    }

    // NOTE: Since we are making a mesh for the convex hull and are only
    // interested in the positions we can Skip the index array.

    JPH::Array<JPH::Vec3> points;

    for (int i = 0; i < numVertices / 3; ++i) {
        auto i0 = i * 3;
        auto i1 = i * 3 + 1;
        auto i2 = i * 3 + 2;

        if (i2 >= numVertices) {
            qWarning() << "Mesh: Invalid geometry, not enough vertices to form a triangle.";
            return nullptr;
        }

        auto p0 = JPH::Vec3(vertexData[i0 * vStride], vertexData[i0 * vStride + 1], vertexData[i0 * vStride + 2]);
        auto p1 = JPH::Vec3(vertexData[i1 * vStride], vertexData[i1 * vStride + 1], vertexData[i1 * vStride + 2]);
        auto p2 = JPH::Vec3(vertexData[i2 * vStride], vertexData[i2 * vStride + 1], vertexData[i2 * vStride + 2]);

        points.push_back(p0);
        points.push_back(p1);
        points.push_back(p2);
    }

    m_convexHullShapeSettings = new JPH::ConvexHullShapeSettings(points);
    return m_convexHullShapeSettings;
}

JPH::ConvexHullShapeSettings *Mesh::convexHullShapeSettingsGeometrySource()
{
    delete m_convexHullShapeSettings;
    m_convexHullShapeSettings = nullptr;

    auto vertexBuffer = m_meshGeometry->vertexData();

    if (m_meshGeometry->primitiveType() != QQuick3DGeometry::PrimitiveType::Triangles) {
        qWarning() << "Mesh: Invalid geometry primitive type, must be Triangles. ";
        return nullptr;
    }

    if (!vertexBuffer.size()) {
        qWarning() << "Mesh: Invalid geometry, vertexData is empty. ";
        return nullptr;
    }

    const auto vertexAttribute =
        attributeBySemantic(m_meshGeometry, QQuick3DGeometry::Attribute::PositionSemantic);
    Q_ASSERT(vertexAttribute.componentType == QQuick3DGeometry::Attribute::F32Type);

    const auto stride = m_meshGeometry->stride();
    const auto numVertices = vertexBuffer.size() / stride;
    const auto vStride = stride / sizeof(float);
    const auto vertexData = reinterpret_cast<const float *>(vertexBuffer.constData() + vertexAttribute.offset);

    if (stride == 0) {
        qWarning() << "Mesh: Invalid geometry, stride is zero.";
        return nullptr;
    }

    // NOTE: Since we are making a mesh for the convex hull and are only
    // interested in the positions we can Skip the index array.

    JPH::Array<JPH::Vec3> points;

    for (int i = 0; i < numVertices / 3; ++i) {
        auto i0 = i * 3;
        auto i1 = i * 3 + 1;
        auto i2 = i * 3 + 2;

        if (i2 >= numVertices) {
            qWarning() << "Mesh: Invalid geometry, not enough vertices to form a triangle.";
            return nullptr;
        }

        auto p0 = JPH::Vec3(vertexData[i0 * vStride], vertexData[i0 * vStride + 1], vertexData[i0 * vStride + 2]);
        auto p1 = JPH::Vec3(vertexData[i1 * vStride], vertexData[i1 * vStride + 1], vertexData[i1 * vStride + 2]);
        auto p2 = JPH::Vec3(vertexData[i2 * vStride], vertexData[i2 * vStride + 1], vertexData[i2 * vStride + 2]);

        points.push_back(p0);
        points.push_back(p1);
        points.push_back(p2);
    }

    m_convexHullShapeSettings = new JPH::ConvexHullShapeSettings(points);
    return m_convexHullShapeSettings;
}

JPH::MeshShapeSettings *Mesh::meshShapeSettingsSource()
{
    delete m_meshShapeSettings;
    m_meshShapeSettings = nullptr;

    loadSsgMesh();

    if (!m_ssgMesh.isValid())
        return nullptr;

    const auto stride = m_ssgMesh.vertexBuffer().stride;
    const auto numVertices = m_ssgMesh.vertexBuffer().data.size() / stride;
    const auto vStride = stride / sizeof(float);
    const auto vertexData = reinterpret_cast<const float *>(m_ssgMesh.vertexBuffer().data.constData() + m_posOffset);
    const auto indexBuffer = m_ssgMesh.indexBuffer().data;

    if (stride == 0) {
        qWarning() << "Mesh: Invalid geometry, stride is zero.";
        return nullptr;
    }

    if (indexBuffer.size()) {
        const bool u16IndexType =
            m_ssgMesh.indexBuffer().componentType == QSSGMesh::Mesh::ComponentType::UnsignedInt16;

        Q_ASSERT(m_ssgMesh.indexBuffer().componentType
                        == QSSGMesh::Mesh::ComponentType::UnsignedInt16
                 || m_ssgMesh.indexBuffer().componentType
                        == QSSGMesh::Mesh::ComponentType::UnsignedInt32);

        JPH::VertexList vertices;
        JPH::IndexedTriangleList indexes;

        for (int i = 0; i < numVertices; ++i) {
            auto v = JPH::Float3(vertexData[i * vStride], vertexData[i * vStride + 1], vertexData[i * vStride + 2]);
            vertices.push_back(v);
        }

        if (u16IndexType) {
            const auto indexData16 = reinterpret_cast<const unsigned short *>(indexBuffer.constData());
            for (int i = 0; i < indexBuffer.size() / sizeof(unsigned short); i += 3) {
                auto i0 = indexData16[i];
                auto i1 = indexData16[i + 1];
                auto i2 = indexData16[i + 2];

                auto index = JPH::IndexedTriangle(i0, i1, i2, 0, uint32_t(i / 3));
                indexes.push_back(index);
            }
        } else {
            const auto indexData32 = reinterpret_cast<const quint32 *>(indexBuffer.constData());
            for (int i = 0; i < indexBuffer.size() / sizeof(quint32); i += 3) {
                auto i0 = indexData32[i];
                auto i1 = indexData32[i + 1];
                auto i2 = indexData32[i + 2];

                auto index = JPH::IndexedTriangle(i0, i1, i2, 0, uint32_t(i / 3));
                indexes.push_back(index);
            }
        }

        loadTriangleSubsets(static_cast<quint32>(indexes.size()));
        m_meshShapeSettings = new JPH::MeshShapeSettings(std::move(vertices), std::move(indexes));
    } else {
        JPH::TriangleList triangles;
        for (int i = 0; i < numVertices / 3; ++i) {
            auto i0 = i * 3;
            auto i1 = i * 3 + 1;
            auto i2 = i * 3 + 2;

            if (i2 >= numVertices) {
                qWarning() << "Mesh: Invalid geometry, not enough vertices to form a triangle.";
                return nullptr;
            }

            auto triangle = JPH::Triangle(
                JPH::Vec3(vertexData[i0 * vStride], vertexData[i0 * vStride + 1], vertexData[i0 * vStride + 2]),
                JPH::Vec3(vertexData[i1 * vStride], vertexData[i1 * vStride + 1], vertexData[i1 * vStride + 2]),
                JPH::Vec3(vertexData[i2 * vStride], vertexData[i2 * vStride + 1], vertexData[i2 * vStride + 2]),
                0, uint32_t(i));

            triangles.push_back(triangle);
        }

        loadTriangleSubsets(static_cast<quint32>(triangles.size()));
        m_meshShapeSettings = new JPH::MeshShapeSettings(triangles);
    }

    return m_meshShapeSettings;
}

static void fillTriangleSubset(QVector<quint32> &triangleSubsets, quint32 subset, quint32 offset, quint32 count)
{
    const quint32 end = qMin((offset + count) / 3, static_cast<quint32>(triangleSubsets.size()));
    for (quint32 triangle = offset / 3; triangle < end; ++triangle)
        triangleSubsets[triangle] = subset;
}

void Mesh::loadTriangleSubsets(quint32 triangleCount)
{
    m_triangleSubsets.fill(0, triangleCount);

    if (m_meshGeometry) {
        for (int i = 0; i < m_meshGeometry->subsetCount(); ++i) {
            fillTriangleSubset(m_triangleSubsets, static_cast<quint32>(i),
                               static_cast<quint32>(m_meshGeometry->subsetOffset(i)),
                               static_cast<quint32>(m_meshGeometry->subsetCount(i)));
        }
        return;
    }

    const auto subsets = m_ssgMesh.subsets();
    for (qsizetype i = 0; i < subsets.size(); ++i)
        fillTriangleSubset(m_triangleSubsets, static_cast<quint32>(i), subsets.at(i).offset, subsets.at(i).count);
}

JPH::MeshShapeSettings *Mesh::meshShapeSettingsGeometrySource()
{
    delete m_meshShapeSettings;
    m_meshShapeSettings = nullptr;

    auto vertexBuffer = m_meshGeometry->vertexData();

    if (m_meshGeometry->primitiveType() != QQuick3DGeometry::PrimitiveType::Triangles) {
        qWarning() << "Mesh: Invalid geometry primitive type, must be Triangles. ";
        return nullptr;
    }

    if (!vertexBuffer.size()) {
        qWarning() << "Mesh: Invalid geometry, vertexData is empty. ";
        return nullptr;
    }

    const auto vertexAttribute =
        attributeBySemantic(m_meshGeometry, QQuick3DGeometry::Attribute::PositionSemantic);
    Q_ASSERT(vertexAttribute.componentType == QQuick3DGeometry::Attribute::F32Type);

    const auto stride = m_meshGeometry->stride();
    const auto numVertices = vertexBuffer.size() / stride;
    const auto vStride = stride / sizeof(float);
    const auto vertexData = reinterpret_cast<const float *>(vertexBuffer.constData() + vertexAttribute.offset);
    const auto indexBuffer = m_meshGeometry->indexData();

    m_posOffset = int(vertexAttribute.offset);

    if (stride == 0) {
        qWarning() << "Mesh: Invalid geometry, stride is zero.";
        return nullptr;
    }

    if (indexBuffer.size()) {
        const auto indexAttribute =
            attributeBySemantic(m_meshGeometry, QQuick3DGeometry::Attribute::IndexSemantic);
        const bool u16IndexType =
            indexAttribute.componentType == QQuick3DGeometry::Attribute::U16Type;

        Q_ASSERT(indexAttribute.componentType == QQuick3DGeometry::Attribute::U16Type
                 || indexAttribute.componentType == QQuick3DGeometry::Attribute::U32Type);

        JPH::VertexList vertices;
        JPH::IndexedTriangleList indexes;

        for (int i = 0; i < numVertices; ++i) {
            auto v = JPH::Float3(vertexData[i * vStride], vertexData[i * vStride + 1], vertexData[i * vStride + 2]);
            vertices.push_back(v);
        }

        if (u16IndexType) {
            const auto indexData16 = reinterpret_cast<const unsigned short *>(indexBuffer.constData());
            for (int i = 0; i < indexBuffer.size() / sizeof(unsigned short); i += 3) {
                auto i0 = indexData16[i];
                auto i1 = indexData16[i + 1];
                auto i2 = indexData16[i + 2];

                auto index = JPH::IndexedTriangle(i0, i1, i2, 0, uint32_t(i / 3));
                indexes.push_back(index);
            }
        } else {
            const auto indexData32 = reinterpret_cast<const quint32 *>(indexBuffer.constData());
            for (int i = 0; i < indexBuffer.size() / sizeof(quint32); i += 3) {
                auto i0 = indexData32[i];
                auto i1 = indexData32[i + 1];
                auto i2 = indexData32[i + 2];

                auto index = JPH::IndexedTriangle(i0, i1, i2, 0, uint32_t(i / 3));
                indexes.push_back(index);
            }
        }

        loadTriangleSubsets(static_cast<quint32>(indexes.size()));
        m_meshShapeSettings = new JPH::MeshShapeSettings(std::move(vertices), std::move(indexes));
    } else {
        JPH::TriangleList triangles;

        for (int i = 0; i < numVertices / 3; ++i) {
            auto i0 = i * 3;
            auto i1 = i * 3 + 1;
            auto i2 = i * 3 + 2;

            if (i2 >= numVertices) {
                qWarning() << "Mesh: Invalid geometry, not enough vertices to form a triangle.";
                return nullptr;
            }

            auto triangle = JPH::Triangle(
                JPH::Vec3(vertexData[i0 * vStride], vertexData[i0 * vStride + 1], vertexData[i0 * vStride + 2]),
                JPH::Vec3(vertexData[i1 * vStride], vertexData[i1 * vStride + 1], vertexData[i1 * vStride + 2]),
                JPH::Vec3(vertexData[i2 * vStride], vertexData[i2 * vStride + 1], vertexData[i2 * vStride + 2]),
                0, uint32_t(i));

            triangles.push_back(triangle);
        }

        loadTriangleSubsets(static_cast<quint32>(triangles.size()));
        m_meshShapeSettings = new JPH::MeshShapeSettings(triangles);
    }

    return m_meshShapeSettings;
}

QHash<QString, Mesh *> MeshManager::g_sourceMeshHash;
QHash<QQuick3DGeometry *, Mesh *> MeshManager::m_geometryMeshHash;

Mesh *MeshManager::getMesh(const QUrl &source, const QObject *contextObject)
{
    const QQmlContext *context = qmlContext(contextObject);
    const auto resolvedUrl = context ? context->resolvedUrl(source) : source;
    const auto qmlSource = QQmlFile::urlToLocalFileOrQrc(resolvedUrl);
    auto *mesh = g_sourceMeshHash.value(qmlSource);
    if (!mesh) {
        mesh = new Mesh(qmlSource);
        g_sourceMeshHash[qmlSource] = mesh;
    }
    mesh->ref();
    return mesh;
}

Mesh *MeshManager::getMesh(QQuick3DGeometry *source)
{
    auto *mesh = m_geometryMeshHash.value(source);
    if (!mesh) {
        mesh = new Mesh(source);
        m_geometryMeshHash.insert(source, mesh);
    }
    mesh->ref();
    return mesh;
}

void MeshManager::releaseMesh(Mesh *mesh)
{
    if (mesh == nullptr || mesh->deref() > 0)
        return;

    qCDebug(lcQuick3dJoltPhysics()) << "deleting mesh" << mesh;
    erase_if(g_sourceMeshHash, [mesh](std::pair<const QString &, Mesh *&> h) {
        return h.second == mesh;
    });
    erase_if(m_geometryMeshHash, [mesh](std::pair<QQuick3DGeometry *, Mesh *&> h) {
        return h.second == mesh;
    });
    delete mesh;
}

MeshShape::MeshShape(QQuick3DNode *parent) : AbstractShape(parent)
{
}

MeshShape::~MeshShape()
{
    if (m_mesh)
        MeshManager::releaseMesh(m_mesh);

    m_mesh = nullptr;
}

const QUrl &MeshShape::source() const
{
    return m_meshSource;
}

void MeshShape::setSource(const QUrl &newSource)
{
    if (m_meshSource == newSource)
        return;
    m_meshSource = newSource;

    // If we get a new source and our mesh was from the old source
    // (meaning it was NOT from a geometry) we deref
    if (m_geometry == nullptr) {
        MeshManager::releaseMesh(m_mesh);
        m_mesh = nullptr;
    }

    if (m_geometry == nullptr && !newSource.isEmpty())
        m_mesh = MeshManager::getMesh(m_meshSource, this);

    updateJoltShape();

    emit sourceChanged();
    emit changed();
}

QQuick3DGeometry *MeshShape::geometry() const
{
    return m_geometry;
}

void MeshShape::setGeometry(QQuick3DGeometry *newGeometry)
{
    if (m_geometry == newGeometry)
        return;
    if (m_geometry)
        m_geometry->disconnect(this);

    m_geometry = newGeometry;

    if (m_geometry != nullptr) {
        connect(m_geometry, &QObject::destroyed, this,
                [this](QObject *obj)
        {
            if (m_geometry == obj)
                setGeometry(nullptr);
        });
        connect(m_geometry, &QQuick3DGeometry::geometryChanged, this,
                [this]
        {
            updateJoltShape();
            emit changed();
        });
    }

    // New geometry means we get a new mesh so deref the old one
    MeshManager::releaseMesh(m_mesh);
    m_mesh = nullptr;
    if (m_geometry != nullptr)
        m_mesh = MeshManager::getMesh(m_geometry);

    updateJoltShape();

    emit geometryChanged();
    emit changed();
}

float MeshShape::activeEdgeCosThresholdAngle() const
{
    return m_activeEdgeCosThresholdAngle;
}

void MeshShape::setActiveEdgeCosThresholdAngle(float activeEdgeCosThresholdAngle)
{
    if (qFuzzyCompare(activeEdgeCosThresholdAngle, m_activeEdgeCosThresholdAngle))
        return;

    m_activeEdgeCosThresholdAngle = activeEdgeCosThresholdAngle;

    updateJoltShape();

    emit activeEdgeCosThresholdAngleChanged();
    emit changed();
}

bool MeshShape::perTriangleUserData() const
{
    return m_perTriangleUserData;
}

void MeshShape::setPerTriangleUserData(bool perTriangleUserData)
{
    if (m_perTriangleUserData == perTriangleUserData)
        return;

    m_perTriangleUserData = perTriangleUserData;

    updateJoltShape();

    emit perTriangleUserDataChanged();
    emit changed();
}

QList<AbstractPhysicsMaterial *> MeshShape::materials() const
{
    return m_materials;
}

void MeshShape::setMaterials(const QList<AbstractPhysicsMaterial *> &materials)
{
    if (m_materials == materials)
        return;

    for (auto *material : std::as_const(m_materials)) {
        if (material != nullptr)
            material->disconnect(this);
    }

    m_materials = materials;

    for (qsizetype i = 0; i < m_materials.size(); ++i) {
        auto *material = m_materials.at(i);
        if (material == nullptr || m_materials.indexOf(material) < i)
            continue;

        connect(material, &AbstractPhysicsMaterial::changed, this, [this] { handleShapeChange(); });
        connect(material, &QObject::destroyed, this, [this](QObject *obj) {
            auto materials = m_materials;
            for (auto *&material : materials) {
                if (material == obj)
                    material = nullptr;
            }
            setMaterials(materials);
        });
    }

    updateJoltShape();

    emit materialsChanged();
    emit changed();
}

static quint32 getJoltMaterialIndex(JPH::PhysicsMaterialList &materials, const JPH::PhysicsMaterial *material)
{
    if (material == nullptr)
        return 0;

    for (quint32 i = 0; i < materials.size(); ++i) {
        if (materials[i] == material)
            return i;
    }

    materials.push_back(material);
    return static_cast<quint32>(materials.size() - 1);
}

void MeshShape::applyMaterials(JPH::MeshShapeSettings *settings) const
{
    settings->mMaterials.clear();

    if (m_materials.isEmpty()) {
        if (joltMaterial() != nullptr)
            settings->mMaterials.push_back(joltMaterial());
        for (auto &triangle : settings->mIndexedTriangles)
            triangle.mMaterialIndex = 0;
        return;
    }

    settings->mMaterials.push_back(joltMaterial() != nullptr ? joltMaterial()
                                                             : JPH::PhysicsMaterial::sDefault.GetPtr());
    QVector<quint32> subsetMaterials;
    for (const auto *material : m_materials)
        subsetMaterials.push_back(getJoltMaterialIndex(settings->mMaterials, joltMaterial(material)));

    constexpr quint32 maxMaterials = 32;
    if (settings->mMaterials.size() > maxMaterials) {
        qWarning() << "MeshShape: more than" << maxMaterials << "different materials, the shape's material for all";
        settings->mMaterials.resize(1);
        subsetMaterials.fill(0);
    }

    const auto &triangleSubsets = m_mesh->triangleSubsets();
    for (auto &triangle : settings->mIndexedTriangles) {
        const quint32 subset = triangle.mUserData < static_cast<quint32>(triangleSubsets.size())
                ? triangleSubsets.at(triangle.mUserData)
                : 0;
        triangle.mMaterialIndex =
                subset < static_cast<quint32>(subsetMaterials.size()) ? subsetMaterials.at(subset) : 0;
    }
}

static JPH::MeshShape *innerMeshShape(JPH::Shape *shape)
{
    while (shape != nullptr && shape->GetType() == JPH::EShapeType::Decorated)
        shape = const_cast<JPH::Shape *>(static_cast<JPH::DecoratedShape *>(shape)->GetInnerShape());

    if (shape != nullptr && shape->GetSubType() == JPH::EShapeSubType::Mesh)
        return static_cast<JPH::MeshShape *>(shape);

    return nullptr;
}

quint32 MeshShape::getMaterialIndex(quint32 subShapeID) const
{
    auto *meshShape = innerMeshShape(m_joltShape.GetPtr());
    if (meshShape == nullptr)
        return 0;

    JPH::SubShapeID joltSubShapeID;
    joltSubShapeID.SetValue(subShapeID);
    return meshShape->GetMaterialIndex(joltSubShapeID);
}

quint32 MeshShape::getTriangleUserData(quint32 subShapeID) const
{
    auto *meshShape = innerMeshShape(m_joltShape.GetPtr());
    if (meshShape == nullptr || !m_perTriangleUserData)
        return 0;

    JPH::SubShapeID joltSubShapeID;
    joltSubShapeID.SetValue(subShapeID);
    return meshShape->GetTriangleUserData(joltSubShapeID);
}

QVector4D MeshShape::getTriangleAttribute(Attribute attribute, quint32 subShapeID,
                                          const QVector3D &hitPos) const
{
    if (m_mesh == nullptr || m_joltShape == nullptr || !m_perTriangleUserData)
        return {};

    const QVector3D scale = physicsScale();
    if (qFuzzyIsNull(scale.x()) || qFuzzyIsNull(scale.y()) || qFuzzyIsNull(scale.z()))
        return {};

    const QVector3D meshPos(hitPos.x() / scale.x(), hitPos.y() / scale.y(), hitPos.z() / scale.z());
    return m_mesh->triangleAttribute(QQuick3DGeometry::Attribute::Semantic(attribute),
                                     getTriangleUserData(subShapeID), meshPos);
}

void MeshShape::createJoltShape()
{
    if (m_mesh == nullptr)
        return;

    auto meshShapeSettings = m_mesh->meshShapeSettings();
    if (!meshShapeSettings)
        return;

    meshShapeSettings->mActiveEdgeCosThresholdAngle = m_activeEdgeCosThresholdAngle;
    meshShapeSettings->mPerTriangleUserData = m_perTriangleUserData;
    meshShapeSettings->ClearCachedResult();
    applyMaterials(meshShapeSettings);

    auto shapeResult = meshShapeSettings->Create();
    if (shapeResult.HasError())
        return;
    
    m_joltShape = shapeResult.Get();
    m_joltShape = new JPH::ScaledShape(m_joltShape, PhysicsUtils::toJoltType(physicsScale()));
}

QT_END_NAMESPACE
