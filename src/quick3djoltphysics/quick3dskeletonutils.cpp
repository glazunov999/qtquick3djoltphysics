#include "quick3dskeletonutils_p.h"
#include "physicsutils_p.h"

#include <QtQml/QQmlListReference>

#include <Jolt/Jolt.h>

#include <QSet>

QT_BEGIN_NAMESPACE

namespace {

void decomposeMatrix(const QMatrix4x4 &matrix, QVector3D &position, QQuaternion &rotation,
                     QVector3D &scale)
{
    position = matrix.column(3).toVector3D();

    QVector3D columns[3] = {
        matrix.column(0).toVector3D(),
        matrix.column(1).toVector3D(),
        matrix.column(2).toVector3D(),
    };

    scale = QVector3D(columns[0].length(), columns[1].length(), columns[2].length());

    const auto det = QVector3D::dotProduct(columns[0],
                                           QVector3D::crossProduct(columns[1], columns[2]));
    if (det < 0.0f)
        scale.setX(-scale.x());

    QMatrix3x3 rotationMatrix;
    for (int col = 0; col < 3; ++col) {
        const auto s = scale[col];
        const auto column = qFuzzyIsNull(s) ? columns[col] : columns[col] / s;
        for (int row = 0; row < 3; ++row)
            rotationMatrix(row, col) = column[row];
    }
    rotation = QQuaternion::fromRotationMatrix(rotationMatrix);
}

void collectJoints(QQuick3DObject *object, int parentIndex, const QSet<QQuick3DNode *> &skinJoints,
                   QVector<Quick3DSkeletonUtils::RenderJoint> &joints)
{
    auto childParentIndex = parentIndex;
    auto *node = qobject_cast<QQuick3DNode *>(object);
    if (node != nullptr && skinJoints.contains(node)) {
        Quick3DSkeletonUtils::RenderJoint entry;
        entry.joint = node;
        entry.name = Quick3DSkeletonUtils::jointName(node, joints.size());
        entry.parentIndex = parentIndex;
        childParentIndex = joints.size();
        joints.append(entry);
    }

    const auto children = object->childItems();
    for (auto *child : children)
        collectJoints(child, childParentIndex, skinJoints, joints);
}

} // namespace

namespace Quick3DSkeletonUtils {

QString jointName(const QQuick3DNode *joint, int fallbackIndex)
{
    if (joint == nullptr)
        return QString();

    if (!joint->objectName().isEmpty())
        return joint->objectName();

    return QStringLiteral("Joint_%1").arg(fallbackIndex);
}

QVector<RenderJoint> collectRenderJoints(QQuick3DSkin *skin)
{
    QVector<RenderJoint> joints;
    if (skin == nullptr)
        return joints;

    QQmlListReference jointsRef(skin, "joints");
    if (!jointsRef.isValid())
        return joints;

    QList<QQuick3DNode *> skinJointList;
    skinJointList.reserve(jointsRef.count());
    for (qsizetype i = 0; i < jointsRef.count(); ++i) {
        if (auto *joint = qobject_cast<QQuick3DNode *>(jointsRef.at(i)))
            skinJointList.append(joint);
    }

    const auto skinJoints = QSet<QQuick3DNode *>(skinJointList.cbegin(), skinJointList.cend());
    joints.reserve(skinJoints.size());
    for (auto *joint : std::as_const(skinJointList)) {
        auto *parent = joint->parentNode();
        while (parent != nullptr && !skinJoints.contains(parent))
            parent = parent->parentNode();
        if (parent == nullptr)
            collectJoints(joint, -1, skinJoints, joints);
    }

    return joints;
}

JPH::Ref<JPH::Skeleton> createJoltSkeleton(const QVector<RenderJoint> &joints)
{
    if (joints.isEmpty())
        return nullptr;

    auto skeleton = new JPH::Skeleton;
    for (const auto &joint : joints) {
        const auto name = joint.name.toUtf8();
        if (joint.parentIndex < 0)
            skeleton->AddJoint(name.constData());
        else
            skeleton->AddJoint(name.constData(), joints.at(joint.parentIndex).name.toUtf8().constData());
    }

    skeleton->CalculateParentJointIndices();
    return skeleton;
}

JPH::SkeletonPose::Mat44Vector getModelSpacePose(QQuick3DNode *modelNode,
                                                     const QVector<RenderJoint> &joints)
{
    JPH::SkeletonPose::Mat44Vector pose;
    pose.resize(joints.size());
    if (joints.isEmpty())
        return pose;

    QMatrix4x4 toModelSpace;
    if (modelNode != nullptr)
        toModelSpace = modelNode->sceneTransform().inverted();

    for (int i = 0; i < joints.size(); ++i)
        pose[i] = PhysicsUtils::toJoltType(toModelSpace * joints.at(i).joint->sceneTransform());

    return pose;
}

JPH::SkeletonPose::Mat44Vector getLocalSpacePose(const QVector<RenderJoint> &joints,
                                                 const JPH::SkeletonPose::Mat44Vector &modelSpacePose)
{
    JPH::SkeletonPose::Mat44Vector pose;
    pose.resize(joints.size());
    if (modelSpacePose.size() != static_cast<size_t>(joints.size()))
        return pose;

    for (int i = 0; i < joints.size(); ++i) {
        const auto parentIndex = joints.at(i).parentIndex;
        if (parentIndex >= 0)
            pose[i] = modelSpacePose[parentIndex].Inversed() * modelSpacePose[i];
        else
            pose[i] = modelSpacePose[i];
    }

    return pose;
}

JPH::SkeletonPose::Mat44Vector worldToModelSpace(QQuick3DNode *modelNode,
                                                 const JPH::SkeletonPose::Mat44Vector &worldPose)
{
    auto modelPose = worldPose;
    if (modelNode == nullptr || worldPose.empty())
        return modelPose;

    const auto worldToModel = PhysicsUtils::toJoltType(modelNode->sceneTransform().inverted());
    for (size_t i = 0; i < modelPose.size(); ++i)
        modelPose[i] = worldToModel * modelPose[i];

    return modelPose;
}

void applyModelSpacePose(QQuick3DNode *modelNode, const QVector<RenderJoint> &joints,
                         const JPH::SkeletonPose::Mat44Vector &modelSpacePose)
{
    if (joints.isEmpty() || modelSpacePose.size() != static_cast<size_t>(joints.size()))
        return;

    QMatrix4x4 toModelSpace;
    if (modelNode != nullptr)
        toModelSpace = modelNode->sceneTransform().inverted();

    for (int i = 0; i < joints.size(); ++i) {
        auto *joint = joints.at(i).joint;
        if (joint == nullptr)
            continue;

        const auto model = PhysicsUtils::toQtType(modelSpacePose[i]);

        auto *parentNode = joint->parentNode();
        const auto parentIndex = joints.at(i).parentIndex;
        QMatrix4x4 parentModel;
        if (parentIndex >= 0 && joints.at(parentIndex).joint == parentNode)
            parentModel = PhysicsUtils::toQtType(modelSpacePose[parentIndex]);
        else if (parentNode != nullptr && parentNode != modelNode)
            parentModel = toModelSpace * parentNode->sceneTransform();

        const auto local = parentModel.inverted() * model;

        QVector3D position;
        QQuaternion rotation;
        QVector3D scale;
        decomposeMatrix(local, position, rotation, scale);
        if (joint->position() != position)
            joint->setPosition(position);
        if (joint->rotation() != rotation)
            joint->setRotation(rotation);
        if (joint->scale() != scale)
            joint->setScale(scale);
    }
}

} // namespace Quick3DSkeletonUtils

QT_END_NAMESPACE
