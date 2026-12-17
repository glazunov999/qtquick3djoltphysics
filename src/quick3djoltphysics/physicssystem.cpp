#include "physicssystem_p.h"

#include "abstractphysicsnode_p.h"
#include "abstractphysicsconstraint_p.h"
#include "charactervirtual_p.h"
#include "debuggeometry_p.h"
#include "joltdebugrenderer_p.h"
#include "abstractphysicsmaterial.h"
#include "physicsutils_p.h"
#include "ragdoll_p.h"
#include "softbody_p.h"

#include <QtQuick/private/qquickframeanimation_p.h>
#include <QtQuick3D/private/qquick3dmaterial_p.h>
#include <QtQuick3D/private/qquick3dmodel_p.h>
#include <QtQuick3D/private/qquick3dprincipledmaterial_p.h>
#include <QtQml/qqmllist.h>
#include <QtQml/private/qqmlengine_p.h>
#include <QtCore/qmath.h>

#include <Jolt/Jolt.h>
#include <Jolt/RegisterTypes.h>
#include <Jolt/Core/Factory.h>
#include <Jolt/Core/TempAllocator.h>
#include <Jolt/Core/JobSystemThreadPool.h>
#include <Jolt/Physics/PhysicsSettings.h>
#include <Jolt/Physics/PhysicsSystem.h>
#include <Jolt/Physics/Collision/CastResult.h>
#include <Jolt/Physics/Collision/RayCast.h>
#include <Jolt/Physics/Collision/CollisionCollectorImpl.h>
#include <Jolt/Physics/Collision/CollidePointResult.h>
#include <Jolt/Physics/Collision/NarrowPhaseQuery.h>
#include <Jolt/Geometry/AABox.h>
#include <Jolt/Physics/Body/BodyLock.h>
#include <Jolt/Physics/Collision/CollideShape.h>
#include <Jolt/Physics/Collision/CollisionCollectorImpl.h>
#include <Jolt/Physics/Collision/ShapeCast.h>

QT_BEGIN_NAMESPACE

class FrameAnimator : public QQuickFrameAnimation
{
    Q_OBJECT
public:
    FrameAnimator() : QQuickFrameAnimation()
    {
        classBegin();
        componentComplete();
    }
};

Q_LOGGING_CATEGORY(lcQuick3dJoltPhysics, "qt.quick3d.joltphysics")

int g_factoryRefCount = 0;

struct PhysicsSystemManager
{
    QVector<PhysicsSystem *> physicsSystems;
    QVector<AbstractPhysicsNode *> orphanPhysicsNodes;
    QVector<AbstractPhysicsConstraint *> orphanConstraints;
};

static PhysicsSystemManager physicsSystemManager = PhysicsSystemManager {};

PhysicsSystem::PhysicsSystem(QObject *parent)
    : QObject(parent)
    , m_frameAnimator(new FrameAnimator)
{
    m_inDesignStudio = !qEnvironmentVariableIsEmpty("QML_PUPPET_MODE");
    if (!m_inDesignStudio) {
        if (auto *engine = qmlEngine(this))
            m_inDesignStudio = QQmlEnginePrivate::get(engine)->designerMode();
    }

    connect(m_frameAnimator, &QQuickFrameAnimation::triggered, this, &PhysicsSystem::simulateFrame);

    if (g_factoryRefCount == 0) {
        JPH::RegisterDefaultAllocator();
        JPH::Factory::sInstance = new JPH::Factory;
        JPH::RegisterTypes();
    }
    g_factoryRefCount++;
    m_tempAllocator = new JPH::TempAllocatorImpl(32 * 1024 * 1024);

    m_debugRenderer = std::make_unique<JoltDebugRenderer>();

    physicsSystemManager.physicsSystems.append(this);
}

PhysicsSystem::~PhysicsSystem()
{
    destroyDebugModel();

    if (m_frameAnimator) {
        m_frameAnimator->stop();
        delete m_frameAnimator;
    }

    for (auto *physicsNode : std::as_const(m_physicsNodes))
        physicsNode->cleanup();

    m_physicsNodes.clear();

    for (auto *constraint : std::as_const(m_constraints)) {
        constraint->cleanup();
        constraint->m_removed = true;
        constraint->m_joltObjectDirty = false;
        constraint->m_jolt = nullptr;
    }

    m_constraints.clear();

    g_factoryRefCount--;
    if (g_factoryRefCount == 0) {
        JPH::UnregisterTypes();
        delete JPH::Factory::sInstance;
        JPH::Factory::sInstance = nullptr;
    }

    delete m_jolt;
    m_jolt = nullptr;
    delete m_tempAllocator;
    m_tempAllocator = nullptr;

    physicsSystemManager.physicsSystems.removeAll(this);
}

void PhysicsSystem::refreshDesignStudioMode()
{
    if (m_inDesignStudio)
        return;

    if (!qEnvironmentVariableIsEmpty("QML_PUPPET_MODE")
        || !qEnvironmentVariableIsEmpty("QMLPUPPET_PROJECT_ROOT")) {
        m_inDesignStudio = true;
        return;
    }

    if (auto *engine = qmlEngine(this))
        m_inDesignStudio = QQmlEnginePrivate::get(engine)->designerMode();
}

void PhysicsSystem::componentComplete()
{
    refreshDesignStudioMode();

    if ((!m_running && !m_inDesignStudio) || m_physicsInitialized)
        return;

    initPhysics();

    matchOrphanPhysicsNodes();
    matchOrphanConstraints();
    initUninitializedConstraints();

    if (m_forceDebugDraw)
        updateDebugDraw();
}

PhysicsSystem *PhysicsSystem::getPhysicsSystem(QQuick3DNode *node)
{
    for (auto *physicsSystem : std::as_const(physicsSystemManager.physicsSystems)) {
        if (!physicsSystem->m_scene)
            continue;

        auto *nodeCurr = node;

        if (nodeCurr == physicsSystem->m_scene)
            return physicsSystem;

        while (nodeCurr->parentNode()) {
            nodeCurr = nodeCurr->parentNode();
            if (nodeCurr == physicsSystem->m_scene)
                return physicsSystem;
        }
    }

    return nullptr;
}

PhysicsSystem *PhysicsSystem::getPhysicsSystem(AbstractPhysicsConstraint *constraint)
{
    for (auto *physicsSystem : std::as_const(physicsSystemManager.physicsSystems)) {
        if (!physicsSystem->m_scene)
            continue;

        QObject *nodeCurr = constraint;

        while (nodeCurr->parent()) {
            nodeCurr = nodeCurr->parent();
            if (nodeCurr == physicsSystem->m_scene)
                return physicsSystem;
            else if (auto view3d = qobject_cast<QQuick3DViewport *>(nodeCurr);
                     view3d && view3d->scene() == physicsSystem->m_scene)
                return physicsSystem;
        }
    }

    return nullptr;
}

void PhysicsSystem::registerPhysicsNode(AbstractPhysicsNode *physicsNode)
{
    auto *physicsSystem = getPhysicsSystem(physicsNode);
    if (physicsSystem && physicsSystem->m_jolt) {
        if (!physicsSystem->m_physicsNodes.contains(physicsNode))
            physicsSystem->m_physicsNodes.push_back(physicsNode);
        physicsNode->init(physicsSystem->m_jolt, physicsSystem->m_tempAllocator);
    } else {
        physicsSystemManager.orphanPhysicsNodes.push_back(physicsNode);
    }
}

void PhysicsSystem::deregisterPhysicsNode(AbstractPhysicsNode *physicsNode)
{
    physicsNode->m_removed = true;
    physicsNode->m_joltObjectDirty = false;
    physicsNode->m_jolt = nullptr;
    physicsNode->m_bodyInterface = nullptr;
    physicsNode->m_tempAllocator = nullptr;

    for (auto *physicsSystem : std::as_const(physicsSystemManager.physicsSystems))
        physicsSystem->m_physicsNodes.removeAll(physicsNode);
    physicsSystemManager.orphanPhysicsNodes.removeAll(physicsNode);
}

void PhysicsSystem::registerConstraint(AbstractPhysicsConstraint *constraint)
{
    auto *physicsSystem = getPhysicsSystem(constraint);
    if (physicsSystem) {
        if (!physicsSystem->m_constraints.contains(constraint))
            physicsSystem->m_constraints.push_back(constraint);
    } else {
        physicsSystemManager.orphanConstraints.push_back(constraint);
    }
}

void PhysicsSystem::deregisterConstraint(AbstractPhysicsConstraint *constraint)
{
    constraint->m_removed = true;
    constraint->m_joltObjectDirty = false;
    constraint->m_jolt = nullptr;

    for (auto *physicsSystem : std::as_const(physicsSystemManager.physicsSystems))
        physicsSystem->m_constraints.removeAll(constraint);
    physicsSystemManager.orphanConstraints.removeAll(constraint);
}

void PhysicsSystem::addToCharacterVsCharacterCollision(CharacterVirtual *character)
{
    auto *physicsSystem = getPhysicsSystem(character);
    if (physicsSystem) {
        character->m_character->SetCharacterVsCharacterCollision(
            &physicsSystem->m_characterVsCharacterCollision);
        physicsSystem->m_characterVsCharacterCollision.Add(character->m_character);
    } else {
        qWarning() << "No physics system found, cannot add to character vs character collision.";
    }
}

void PhysicsSystem::removeFromCharacterVsCharacterCollision(CharacterVirtual *character)
{
    for (auto *physicsSystem : std::as_const(physicsSystemManager.physicsSystems))
        physicsSystem->m_characterVsCharacterCollision.Remove(character->m_character);
}

PhysicsSettings *PhysicsSystem::settings() const
{
    return m_settings;
}

void PhysicsSystem::setSettings(PhysicsSettings *settings)
{
    if (m_settings == settings)
        return;

    if (m_settings)
        m_settings->disconnect(this);

    m_settings = settings;

    if (m_settings) {
        QObject::connect(m_settings, &PhysicsSettings::changed, this,
                         [this] { m_settingsDirty = true; });
        QObject::connect(m_settings, &QObject::destroyed, this,
                         [this](QObject *obj)
                         {
                             if (m_settings == obj)
                                 setSettings(nullptr);
                         });
    }

    m_settingsDirty = true;
    emit settingsChanged(m_settings);
}

QVector3D PhysicsSystem::gravity() const
{
    return m_gravity;
}

void PhysicsSystem::setGravity(QVector3D gravity)
{
    if (m_gravity == gravity)
        return;

    m_gravity = gravity;
    if (m_physicsInitialized)
        m_jolt->SetGravity(PhysicsUtils::toJoltType(m_gravity));

    emit gravityChanged(m_gravity);
}

bool PhysicsSystem::running() const
{
    return m_running;
}

void PhysicsSystem::setRunning(bool running)
{
    if (m_running == running)
        return;

    m_running = running;
    if (!m_inDesignStudio && m_running && !m_physicsInitialized)
        initPhysics();

    if (m_running) {
        m_frameTimer.start();
        m_frameTimerStarted = true;
        m_frameAnimator->start();
    } else {
        m_frameTimerStarted = false;
        m_frameAnimator->stop();
    }

    emit runningChanged(m_running);
}

int PhysicsSystem::collisionSteps() const
{
    return m_collisionSteps;
}

void PhysicsSystem::setCollisionSteps(int collisionSteps)
{
    if (m_collisionSteps == collisionSteps)
        return;

    m_collisionSteps = collisionSteps;
    emit collisionStepsChanged(m_collisionSteps);
}

float PhysicsSystem::minimumTimestep() const
{
    return m_minimumTimestep;
}

void PhysicsSystem::setMinimumTimestep(float minimumTimestep)
{
    if (minimumTimestep < 0.f)
        minimumTimestep = 0.f;

    if (minimumTimestep > m_maximumTimestep) {
        qWarning() << "minimumTimestep cannot be greater than maximumTimestep. Clamping.";
        minimumTimestep = m_maximumTimestep;
    }

    if (qFuzzyCompare(m_minimumTimestep, minimumTimestep))
        return;

    m_minimumTimestep = minimumTimestep;
    emit minimumTimestepChanged(m_minimumTimestep);
}

float PhysicsSystem::maximumTimestep() const
{
    return m_maximumTimestep;
}

void PhysicsSystem::setMaximumTimestep(float maximumTimestep)
{
    if (maximumTimestep < 0.f)
        maximumTimestep = 0.f;

    if (qFuzzyCompare(m_maximumTimestep, maximumTimestep))
        return;

    m_maximumTimestep = maximumTimestep;
    emit maximumTimestepChanged(m_maximumTimestep);

    if (m_minimumTimestep > m_maximumTimestep) {
        m_minimumTimestep = m_maximumTimestep;
        emit minimumTimestepChanged(m_minimumTimestep);
    }
}

quint32 PhysicsSystem::numBodies() const
{
    return m_numBodies;
}

void PhysicsSystem::setNumBodies(quint32 maxBodies)
{
    if (m_numBodies == maxBodies)
        return;

    if (m_physicsInitialized) {
        qWarning() << "Warning: Changing 'maxBodies' after physics is initialized will have "
                      "no effect";
        return;
    }

    m_numBodies = maxBodies;

    emit numBodiesChanged(maxBodies);
}

quint32 PhysicsSystem::numBodyMutexes() const
{
    return m_numBodyMutexes;
}

void PhysicsSystem::setNumBodyMutexes(quint32 numBodyMutexes)
{
    if (m_numBodyMutexes == numBodyMutexes)
        return;

    if (m_physicsInitialized) {
        qWarning() << "Warning: Changing 'numBodyMutexes' after physics is initialized will have "
                      "no effect";
        return;
    }

    m_numBodyMutexes = numBodyMutexes;
    emit numBodyMutexesChanged(numBodyMutexes);
}

quint32 PhysicsSystem::maxBodyPairs() const
{
    return m_maxBodyPairs;
}

void PhysicsSystem::setMaxBodyPairs(quint32 maxBodyPairs)
{
    if (m_maxBodyPairs == maxBodyPairs)
        return;

    if (m_physicsInitialized) {
        qWarning() << "Warning: Changing 'maxBodyPairs' after physics is initialized will have "
                      "no effect";
        return;
    }

    m_maxBodyPairs = maxBodyPairs;
    emit maxBodyPairsChanged(maxBodyPairs);
}

quint32 PhysicsSystem::maxContactConstraints() const
{
    return m_maxContactConstraints;
}

void PhysicsSystem::setMaxContactConstraints(quint32 maxContactConstraints)
{
    if (m_maxContactConstraints == maxContactConstraints)
        return;

    if (m_physicsInitialized) {
        qWarning() << "Warning: Changing 'maxContactConstraints' after physics is initialized will have "
                      "no effect";
        return;
    }

    m_maxContactConstraints = maxContactConstraints;
    emit maxContactConstraintsChanged(maxContactConstraints);
}

int PhysicsSystem::numThreads() const
{
    return m_numThreads;
}

void PhysicsSystem::setNumThreads(int numThreads)
{
    if (m_numThreads == numThreads)
        return;

    if (m_physicsInitialized) {
        qWarning() << "Warning: Changing 'numThreads' after physics is initialized will have "
                      "no effect";
        return;
    }

    m_numThreads = numThreads;
    emit numThreadsChanged(numThreads);
}

AbstractObjectLayerPairFilter *PhysicsSystem::objectLayerPairFilter() const
{
    return m_objectLayerPairFilter;
}

void PhysicsSystem::setObjectLayerPairFilter(AbstractObjectLayerPairFilter *objectLayerPairFilter)
{
    if (m_objectLayerPairFilter == objectLayerPairFilter)
        return;

    if (m_physicsInitialized) {
        qWarning() << "Warning: Changing 'objectLayerPairFilter' after physics is initialized will have "
                      "no effect";
        return;
    }

    m_objectLayerPairFilter = objectLayerPairFilter;
    emit objectLayerPairFilterChanged(objectLayerPairFilter);
}

AbstractBroadPhaseLayer *PhysicsSystem::broadPhaseLayer() const
{
    return m_broadPhaseLayer;
}

void PhysicsSystem::setBroadPhaseLayer(AbstractBroadPhaseLayer *broadPhaseLayer)
{
    if (m_broadPhaseLayer == broadPhaseLayer)
        return;

    if (m_physicsInitialized) {
        qWarning() << "Warning: Changing 'broadPhaseLayer' after physics is initialized will have "
                      "no effect";
        return;
    }

    m_broadPhaseLayer = broadPhaseLayer;
    emit broadPhaseLayerChanged(broadPhaseLayer);
}

AbstractObjectVsBroadPhaseLayerFilter *PhysicsSystem::objectVsBroadPhaseLayerFilter() const
{
    return m_objectVsBroadPhaseLayerFilter;
}

void PhysicsSystem::setObjectVsBroadPhaseLayerFilter(AbstractObjectVsBroadPhaseLayerFilter *objectVsBroadPhaseLayerFilter)
{
    if (m_objectVsBroadPhaseLayerFilter == objectVsBroadPhaseLayerFilter)
        return;

    if (m_physicsInitialized) {
        qWarning() << "Warning: Changing 'objectVsBroadPhaseLayerFilter' after physics is initialized will have "
                      "no effect";
        return;
    }

    m_objectVsBroadPhaseLayerFilter = objectVsBroadPhaseLayerFilter;
    emit objectVsBroadPhaseLayerFilterChanged(objectVsBroadPhaseLayerFilter);
}

AbstractContactListener *PhysicsSystem::contactListener() const
{
    return m_contactListener;
}

void PhysicsSystem::setContactListener(AbstractContactListener *contactListener)
{
    if (m_contactListener == contactListener)
        return;

    if (m_contactListener)
        m_contactListener->disconnect(this);

    m_contactListener = contactListener;

    if (m_contactListener) {
        QObject::connect(m_contactListener, &QObject::destroyed, this,
                         [this](QObject *obj)
                         {
                             if (m_contactListener == obj)
                                 setContactListener(nullptr);
                         });
    }

    if (m_jolt) {
        if (m_contactListener)
            m_jolt->SetContactListener(m_contactListener->getJoltContactListener());
        else
            m_jolt->SetContactListener(nullptr);
    }

    emit contactListenerChanged(m_contactListener);
}

AbstractSoftBodyContactListener *PhysicsSystem::softBodyContactListener() const
{
    return m_softBodyContactListener;
}

void PhysicsSystem::setSoftBodyContactListener(AbstractSoftBodyContactListener *listener)
{
    if (m_softBodyContactListener == listener)
        return;

    if (m_softBodyContactListener)
        m_softBodyContactListener->disconnect(this);

    m_softBodyContactListener = listener;

    if (m_softBodyContactListener) {
        QObject::connect(m_softBodyContactListener, &QObject::destroyed, this,
                         [this](QObject *obj)
                         {
                             if (m_softBodyContactListener == obj)
                                 setSoftBodyContactListener(nullptr);
                         });
    }

    if (m_jolt) {
        if (m_softBodyContactListener)
            m_jolt->SetSoftBodyContactListener(m_softBodyContactListener->getJoltSoftBodyContactListener());
        else
            m_jolt->SetSoftBodyContactListener(nullptr);
    }

    emit softBodyContactListenerChanged(m_softBodyContactListener);
}

QQuick3DNode *PhysicsSystem::scene() const
{
    return m_scene;
}

void PhysicsSystem::setScene(QQuick3DNode *scene)
{
    if (m_scene == scene)
        return;

    m_scene = scene;

    if (m_physicsInitialized) {
        auto physicsNodes = m_physicsNodes;
        for (auto node : std::as_const(physicsNodes))
            deregisterPhysicsNode(node);

        m_physicsNodes.clear();

        bool sceneOK = true;
        for (auto *physicsSystem : std::as_const(physicsSystemManager.physicsSystems)) {
            if (physicsSystem != this && physicsSystem->scene() == scene) {
                sceneOK = false;
                qWarning() << "Warning: scene already associated with physics world";
            }
        }

        if (sceneOK)
            findPhysicsNodes();
    }

    destroyDebugModel();
    if (m_forceDebugDraw)
        updateDebugDraw();

    emit sceneChanged(m_scene);
}

QQuick3DNode *PhysicsSystem::viewport() const
{
    return m_viewport;
}

void PhysicsSystem::setViewport(QQuick3DNode *viewport)
{
    if (m_viewport == viewport)
        return;

    m_viewport = viewport;
    destroyDebugModel();

    if (m_forceDebugDraw)
        updateDebugDraw();

    emit viewportChanged(m_viewport);
}

bool PhysicsSystem::forceDebugDraw() const
{
    return m_forceDebugDraw;
}

void PhysicsSystem::setForceDebugDraw(bool forceDebugDraw)
{
    if (m_forceDebugDraw == forceDebugDraw)
        return;

    m_forceDebugDraw = forceDebugDraw;
    if (!m_forceDebugDraw)
        disableDebugDraw();
    else
        updateDebugDraw();
    emit forceDebugDrawChanged(m_forceDebugDraw);
}

void PhysicsSystem::setupDebugModel(QQuick3DNode *sceneNode)
{
    if (!m_debugGeometry)
        m_debugGeometry = new DebugGeometry();

    if (!m_debugMaterial) {
        m_debugMaterial = new QQuick3DPrincipledMaterial();
        m_debugMaterial->setParentItem(sceneNode);
        m_debugMaterial->setParent(sceneNode);
        m_debugMaterial->setBaseColor(QColorConstants::White);
        m_debugMaterial->setLighting(QQuick3DPrincipledMaterial::NoLighting);
        m_debugMaterial->setVertexColorsEnabled(true);
        m_debugMaterial->setCullMode(QQuick3DMaterial::NoCulling);
        m_debugMaterial->setLineWidth(3);
    }

    if (!m_debugModel) {
        m_debugModel = new QQuick3DModel();
        m_debugModel->setParentItem(sceneNode);
        m_debugModel->setParent(sceneNode);
        m_debugModel->setCastsShadows(false);
        m_debugModel->setReceivesShadows(false);
        m_debugModel->setCastsReflections(false);
        m_debugGeometry->setParent(m_debugModel);
        m_debugModel->setGeometry(m_debugGeometry);

        QQmlListReference materialsRef(m_debugModel, "materials");
        materialsRef.append(m_debugMaterial);
    }

    m_debugModel->setVisible(true);
}

void PhysicsSystem::disableDebugDraw()
{
    if (m_debugModel)
        m_debugModel->setVisible(false);

    if (m_debugGeometry)
        m_debugGeometry->updateVertices({});
}

void PhysicsSystem::destroyDebugModel()
{
    if (m_debugGeometry)
        m_debugGeometry->setParent(nullptr);

    delete m_debugModel;
    m_debugModel = nullptr;
    delete m_debugMaterial;
    m_debugMaterial = nullptr;
    delete m_debugGeometry;
    m_debugGeometry = nullptr;
}

static AbstractPhysicsNode *physicsNodeFromJoltBody(const JPH::Body &joltBody)
{
    return reinterpret_cast<AbstractPhysicsNode *>(joltBody.GetUserData());
}

static AbstractPhysicsBody *physicsBodyFromJoltBody(const JPH::Body &joltBody)
{
    return qobject_cast<AbstractPhysicsBody *>(physicsNodeFromJoltBody(joltBody));
}

static SoftBody *softBodyFromJoltBody(const JPH::Body &joltBody)
{
    return qobject_cast<SoftBody *>(physicsNodeFromJoltBody(joltBody));
}

AbstractPhysicsMaterial *PhysicsSystem::materialFromJoltBody(const JPH::Body &joltBody, const JPH::SubShapeID &subShapeID)
{
    return AbstractPhysicsMaterial::fromJolt(joltBody.GetShape()->GetMaterial(subShapeID));
}

RayCastResult PhysicsSystem::castRay_helper(JPH::PhysicsSystem *jolt, const QVector3D &origin, const QVector3D &direction, const JPH::BroadPhaseLayerFilter &broadPhaseLayerFilter, const JPH::ObjectLayerFilter &objectLayerFilter, const QVector<AbstractPhysicsBody *> &bodyFilter, bool collideWithBackFaces)
{
    JPH::RRayCast ray {
        PhysicsUtils::toJoltType(origin),
        PhysicsUtils::toJoltType(direction)
    };

    JPH::IgnoreMultipleBodiesFilter bf;
    for (const auto &body : bodyFilter) {
        if (body != nullptr)
            bf.IgnoreBody(JPH::BodyID(body->bodyID()));
    }

    JPH::RayCastSettings settings;
    if (collideWithBackFaces)
        settings.SetBackFaceMode(JPH::EBackFaceMode::CollideWithBackFaces);
    JPH::ClosestHitCollisionCollector<JPH::CastRayCollector> collector;
    jolt->GetNarrowPhaseQuery().CastRay(ray, settings, collector, broadPhaseLayerFilter, objectLayerFilter, bf);
    const bool hadHit = collector.HadHit();
    const auto &hit = collector.mHit;

    AbstractPhysicsBody *body = nullptr;
    SoftBody *softBody = nullptr;
    AbstractPhysicsMaterial *material = nullptr;
    bool resolved = false;
    JPH::Vec3 position = ray.GetPointOnRay(hit.mFraction);
    JPH::Vec3 normal;

    if (hadHit) {
        JPH::BodyLockRead lock(jolt->GetBodyLockInterface(), hit.mBodyID);
        if (lock.Succeeded()) {
            const auto &joltBody = lock.GetBody();
            body = physicsBodyFromJoltBody(joltBody);
            softBody = softBodyFromJoltBody(joltBody);
            material = materialFromJoltBody(joltBody, hit.mSubShapeID2);
            normal = joltBody.GetWorldSpaceSurfaceNormal(hit.mSubShapeID2, position);
            resolved = true;
        }
    }

    return RayCastResult(
        body,
        softBody,
        resolved ? PhysicsUtils::toQtType(position) : QVector3D(),
        resolved ? PhysicsUtils::toQtType(normal) : QVector3D(),
        hit.mFraction,
        hadHit ? hit.mSubShapeID2.GetValue() : ~quint32(0),
        material);
}

QVector<RayCastResult> PhysicsSystem::collectRay_helper(JPH::PhysicsSystem *jolt, const QVector3D &origin, const QVector3D &direction, const JPH::BroadPhaseLayerFilter &broadPhaseLayerFilter, const JPH::ObjectLayerFilter &objectLayerFilter, const QVector<AbstractPhysicsBody *> &bodyFilter, int maxHits, bool collideWithBackFaces)
{
    JPH::RRayCast ray {
        PhysicsUtils::toJoltType(origin),
        PhysicsUtils::toJoltType(direction)
    };

    JPH::IgnoreMultipleBodiesFilter bf;
    for (const auto &body : bodyFilter) {
        if (body != nullptr)
            bf.IgnoreBody(JPH::BodyID(body->bodyID()));
    }

    JPH::RayCastSettings settings;
    if (collideWithBackFaces)
        settings.SetBackFaceMode(JPH::EBackFaceMode::CollideWithBackFaces);
    JPH::Array<JPH::RayCastResult> hits;

    if (maxHits == 0) {
        JPH::AnyHitCollisionCollector<JPH::CastRayCollector> collector;
        jolt->GetNarrowPhaseQuery().CastRay(ray, settings, collector, broadPhaseLayerFilter, objectLayerFilter, bf);
        if (collector.HadHit())
            hits.push_back(collector.mHit);
    } else if (maxHits == 1) {
        JPH::ClosestHitCollisionCollector<JPH::CastRayCollector> collector;
        jolt->GetNarrowPhaseQuery().CastRay(ray, settings, collector, broadPhaseLayerFilter, objectLayerFilter, bf);
        if (collector.HadHit())
            hits.push_back(collector.mHit);
    } else {
        JPH::AllHitCollisionCollector<JPH::CastRayCollector> collector;
        jolt->GetNarrowPhaseQuery().CastRay(ray, settings, collector, broadPhaseLayerFilter, objectLayerFilter, bf);
        collector.Sort();
        hits.insert(hits.end(), collector.mHits.begin(), collector.mHits.end());
        if ((int)hits.size() > maxHits)
            hits.resize(maxHits);
    }

    QVector<RayCastResult> results;

    for (const auto &hit : hits) {
        JPH::BodyLockRead lock(jolt->GetBodyLockInterface(), hit.mBodyID);
        if (lock.Succeeded()) {
            const auto &joltBody = lock.GetBody();
            JPH::Vec3 position = ray.GetPointOnRay(hit.mFraction);
            JPH::Vec3 normal = joltBody.GetWorldSpaceSurfaceNormal(hit.mSubShapeID2, position);
            results.push_back(RayCastResult(
                physicsBodyFromJoltBody(joltBody),
                softBodyFromJoltBody(joltBody),
                PhysicsUtils::toQtType(position),
                PhysicsUtils::toQtType(normal),
                hit.mFraction,
                hit.mSubShapeID2.GetValue(),
                materialFromJoltBody(joltBody, hit.mSubShapeID2)));
        }
    }

    return results;
}

QVector<CollidePointResult> PhysicsSystem::collidePoint_helper(JPH::PhysicsSystem *jolt, const QVector3D &point, const JPH::BroadPhaseLayerFilter &broadPhaseLayerFilter, const JPH::ObjectLayerFilter &objectLayerFilter, const QVector<AbstractPhysicsBody *> &bodyFilter)
{
    JPH::IgnoreMultipleBodiesFilter bf;
    for (const auto &body : bodyFilter) {
        if (body != nullptr)
            bf.IgnoreBody(JPH::BodyID(body->bodyID()));
    }

    JPH::AllHitCollisionCollector<JPH::CollidePointCollector> collector;
    jolt->GetNarrowPhaseQuery().CollidePoint(PhysicsUtils::toJoltType(point), collector, broadPhaseLayerFilter, objectLayerFilter, bf);

    QVector<CollidePointResult> hits;
    for (const auto &hit : collector.mHits) {
        JPH::BodyLockRead lock(jolt->GetBodyLockInterface(), hit.mBodyID);
        if (!lock.Succeeded())
            continue;

        const auto &joltBody = lock.GetBody();
        hits.push_back(CollidePointResult(physicsBodyFromJoltBody(joltBody),
                                          softBodyFromJoltBody(joltBody),
                                          hit.mSubShapeID2.GetValue(),
                                          materialFromJoltBody(joltBody, hit.mSubShapeID2)));
    }

    return hits;
}

QVector<CollideShapeResult> PhysicsSystem::collideShape_helper(JPH::PhysicsSystem *jolt, const JPH::Ref<JPH::Shape> &shape, const QMatrix4x4 &transform, const QVector3D &baseOffset, const JPH::BroadPhaseLayerFilter &broadPhaseLayerFilter, const JPH::ObjectLayerFilter &objectLayerFilter, const QVector<AbstractPhysicsBody *> &bodyFilter, int maxHits, float maxSeparationDistance)
{
    JPH::IgnoreMultipleBodiesFilter bf;
    for (const auto &body : bodyFilter) {
        if (body != nullptr)
            bf.IgnoreBody(JPH::BodyID(body->bodyID()));
    }

    JPH::CollideShapeSettings settings;
    settings.mMaxSeparationDistance = maxSeparationDistance;
    JPH::Array<JPH::CollideShapeResult> hits;

    if (maxHits == 0) {
        JPH::AnyHitCollisionCollector<JPH::CollideShapeCollector> collector;
        jolt->GetNarrowPhaseQuery().CollideShape(shape,
                                                 JPH::Vec3::sReplicate(1.0f),
                                                 PhysicsUtils::toJoltType(transform),
                                                 settings,
                                                 PhysicsUtils::toJoltType(baseOffset),
                                                 collector,
                                                 broadPhaseLayerFilter,
                                                 objectLayerFilter,
                                                 bf);
        if (collector.HadHit())
            hits.push_back(collector.mHit);
    } else if (maxHits == 1) {
        JPH::ClosestHitCollisionCollector<JPH::CollideShapeCollector> collector;
        jolt->GetNarrowPhaseQuery().CollideShape(shape,
                                                 JPH::Vec3::sReplicate(1.0f),
                                                 PhysicsUtils::toJoltType(transform),
                                                 settings,
                                                 PhysicsUtils::toJoltType(baseOffset),
                                                 collector,
                                                 broadPhaseLayerFilter,
                                                 objectLayerFilter,
                                                 bf);
        if (collector.HadHit())
            hits.push_back(collector.mHit);
    } else {
        JPH::AllHitCollisionCollector<JPH::CollideShapeCollector> collector;
        jolt->GetNarrowPhaseQuery().CollideShape(shape,
                                                 JPH::Vec3::sReplicate(1.0f),
                                                 PhysicsUtils::toJoltType(transform),
                                                 settings,
                                                 PhysicsUtils::toJoltType(baseOffset),
                                                 collector,
                                                 broadPhaseLayerFilter,
                                                 objectLayerFilter,
                                                 bf);
        collector.Sort();
        hits.insert(hits.end(), collector.mHits.begin(), collector.mHits.end());
        if ((int)hits.size() > maxHits)
            hits.resize(maxHits);
    }

    QVector<CollideShapeResult> results;

    for (const auto &hit : hits) {
        JPH::BodyLockRead lock(jolt->GetBodyLockInterface(), hit.mBodyID2);
        if (lock.Succeeded()) {
            const auto &joltBody = lock.GetBody();
            const auto &surfaceNormal = joltBody.GetWorldSpaceSurfaceNormal(hit.mSubShapeID2, hit.mContactPointOn2);
            results.push_back(CollideShapeResult(PhysicsUtils::toQtType(hit.mContactPointOn1),
                                                 PhysicsUtils::toQtType(hit.mContactPointOn2),
                                                 PhysicsUtils::toQtType(hit.mPenetrationAxis),
                                                 hit.mPenetrationDepth,
                                                 PhysicsUtils::toQtType(surfaceNormal),
                                                 physicsBodyFromJoltBody(joltBody),
                                                 softBodyFromJoltBody(joltBody),
                                                 hit.mSubShapeID1.GetValue(),
                                                 hit.mSubShapeID2.GetValue(),
                                                 materialFromJoltBody(joltBody, hit.mSubShapeID2)));
        }
    }

    return results;
}

QVector<ShapeCastResult> PhysicsSystem::castShape_helper(JPH::PhysicsSystem *jolt, const JPH::Ref<JPH::Shape> &shape, const QMatrix4x4 &transform, const QVector3D &direction, const QVector3D &baseOffset, const JPH::BroadPhaseLayerFilter &broadPhaseLayerFilter, const JPH::ObjectLayerFilter &objectLayerFilter, const QVector<AbstractPhysicsBody *> &bodyFilter, int maxHits)
{
    JPH::RShapeCast shapeCast = JPH::RShapeCast::sFromWorldTransform(shape,
                                                                     JPH::Vec3::sReplicate(1.0f),
                                                                     PhysicsUtils::toJoltType(transform),
                                                                     PhysicsUtils::toJoltType(direction));

    JPH::IgnoreMultipleBodiesFilter bf;
    for (const auto &body : bodyFilter) {
        if (body != nullptr)
            bf.IgnoreBody(JPH::BodyID(body->bodyID()));
    }

    JPH::ShapeCastSettings settings;
    JPH::Array<JPH::ShapeCastResult> hits;

    if (maxHits == 0) {
        JPH::AnyHitCollisionCollector<JPH::CastShapeCollector> collector;
        jolt->GetNarrowPhaseQuery().CastShape(shapeCast,
                                              settings,
                                              PhysicsUtils::toJoltType(baseOffset),
                                              collector,
                                              broadPhaseLayerFilter,
                                              objectLayerFilter,
                                              bf);
        if (collector.HadHit())
            hits.push_back(collector.mHit);
    } else if (maxHits == 1) {
        JPH::ClosestHitCollisionCollector<JPH::CastShapeCollector> collector;
        jolt->GetNarrowPhaseQuery().CastShape(shapeCast,
                                              settings,
                                              PhysicsUtils::toJoltType(baseOffset),
                                              collector,
                                              broadPhaseLayerFilter,
                                              objectLayerFilter,
                                              bf);
        if (collector.HadHit())
            hits.push_back(collector.mHit);
    } else {
        JPH::AllHitCollisionCollector<JPH::CastShapeCollector> collector;
        jolt->GetNarrowPhaseQuery().CastShape(shapeCast,
                                              settings,
                                              PhysicsUtils::toJoltType(baseOffset),
                                              collector,
                                              broadPhaseLayerFilter,
                                              objectLayerFilter,
                                              bf);
        collector.Sort();
        hits.insert(hits.end(), collector.mHits.begin(), collector.mHits.end());
        if ((int)hits.size() > maxHits)
            hits.resize(maxHits);
    }

    QVector<ShapeCastResult> results;

    for (const auto &hit : hits) {
        JPH::BodyLockRead lock(jolt->GetBodyLockInterface(), hit.mBodyID2);
        if (lock.Succeeded()) {
            const auto &position = shapeCast.GetPointOnRay(hit.mFraction);
            const auto &joltBody = lock.GetBody();
            const auto &surfaceNormal = joltBody.GetWorldSpaceSurfaceNormal(hit.mSubShapeID2, hit.mContactPointOn2);
            results.push_back(ShapeCastResult(PhysicsUtils::toQtType(hit.mContactPointOn1),
                                              PhysicsUtils::toQtType(hit.mContactPointOn2),
                                              PhysicsUtils::toQtType(hit.mPenetrationAxis),
                                              hit.mPenetrationDepth,
                                              PhysicsUtils::toQtType(surfaceNormal),
                                              physicsBodyFromJoltBody(joltBody),
                                              softBodyFromJoltBody(joltBody),
                                              PhysicsUtils::toQtType(position),
                                              hit.mFraction,
                                              hit.mIsBackFaceHit,
                                              hit.mSubShapeID1.GetValue(),
                                              hit.mSubShapeID2.GetValue(),
                                              materialFromJoltBody(joltBody, hit.mSubShapeID2)));
        }
    }

    return results;
}

RayCastResult PhysicsSystem::castRay(const QVector3D &origin, const QVector3D &direction, const QVector<AbstractPhysicsBody *> &bodyFilter, bool collideWithBackFaces) const
{
    if (!m_jolt) {
        qWarning() << "PhysicsSystem: castRay ignored, physics is not initialized";
        return {};
    }
    return castRay_helper(m_jolt,
                          origin,
                          direction,
                          {},
                          {},
                          bodyFilter,
                          collideWithBackFaces);
}

RayCastResult PhysicsSystem::castRay(const QVector3D &origin, const QVector3D &direction, quint32 objectLayerFilter, const QVector<AbstractPhysicsBody *> &bodyFilter, bool collideWithBackFaces) const
{
    if (!m_jolt) {
        qWarning() << "PhysicsSystem: castRay ignored, physics is not initialized";
        return {};
    }
    return castRay_helper(m_jolt,
                          origin,
                          direction,
                          m_jolt->GetDefaultBroadPhaseLayerFilter(objectLayerFilter),
                          m_jolt->GetDefaultLayerFilter(objectLayerFilter),
                          bodyFilter,
                          collideWithBackFaces);
}

RayCastResult PhysicsSystem::castRay(const QVector3D &origin, const QVector3D &direction, quint32 broadPhaseLayerFilter, quint32 objectLayerFilter, const QVector<AbstractPhysicsBody *> &bodyFilter, bool collideWithBackFaces) const
{
    if (!m_jolt) {
        qWarning() << "PhysicsSystem: castRay ignored, physics is not initialized";
        return {};
    }
    return castRay_helper(m_jolt,
                          origin,
                          direction,
                          JPH::SpecifiedBroadPhaseLayerFilter(JPH::BroadPhaseLayer(broadPhaseLayerFilter)),
                          JPH::SpecifiedObjectLayerFilter(JPH::ObjectLayer(objectLayerFilter)),
                          bodyFilter,
                          collideWithBackFaces);
}

QVector<RayCastResult> PhysicsSystem::collectRay(const QVector3D &origin, const QVector3D &direction, const QVector<AbstractPhysicsBody *> &bodyFilter, int maxHits, bool collideWithBackFaces) const
{
    if (!m_jolt) {
        qWarning() << "PhysicsSystem: collectRay ignored, physics is not initialized";
        return {};
    }
    return collectRay_helper(m_jolt,
                             origin,
                             direction,
                             {},
                             {},
                             bodyFilter,
                             maxHits,
                             collideWithBackFaces);
}

QVector<RayCastResult> PhysicsSystem::collectRay(const QVector3D &origin, const QVector3D &direction, quint32 objectLayerFilter, const QVector<AbstractPhysicsBody *> &bodyFilter, int maxHits, bool collideWithBackFaces) const
{
    if (!m_jolt) {
        qWarning() << "PhysicsSystem: collectRay ignored, physics is not initialized";
        return {};
    }
    return collectRay_helper(m_jolt,
                             origin,
                             direction,
                             m_jolt->GetDefaultBroadPhaseLayerFilter(objectLayerFilter),
                             m_jolt->GetDefaultLayerFilter(objectLayerFilter),
                             bodyFilter,
                             maxHits,
                             collideWithBackFaces);
}

QVector<RayCastResult> PhysicsSystem::collectRay(const QVector3D &origin, const QVector3D &direction, quint32 broadPhaseLayerFilter, quint32 objectLayerFilter, const QVector<AbstractPhysicsBody *> &bodyFilter, int maxHits, bool collideWithBackFaces) const
{
    if (!m_jolt) {
        qWarning() << "PhysicsSystem: collectRay ignored, physics is not initialized";
        return {};
    }
    return collectRay_helper(m_jolt,
                             origin,
                             direction,
                             JPH::SpecifiedBroadPhaseLayerFilter(JPH::BroadPhaseLayer(broadPhaseLayerFilter)),
                             JPH::SpecifiedObjectLayerFilter(JPH::ObjectLayer(objectLayerFilter)),
                             bodyFilter,
                             maxHits,
                             collideWithBackFaces);
}

QVector<CollidePointResult> PhysicsSystem::collidePoint(const QVector3D &point, const QVector<AbstractPhysicsBody *> &bodyFilter) const
{
    if (!m_jolt) {
        qWarning() << "PhysicsSystem: collidePoint ignored, physics is not initialized";
        return {};
    }
    return collidePoint_helper(m_jolt,
                               point,
                               {},
                               {},
                               bodyFilter);
}

QVector<CollidePointResult> PhysicsSystem::collidePoint(const QVector3D &point, quint32 objectLayerFilter, const QVector<AbstractPhysicsBody *> &bodyFilter) const
{
    if (!m_jolt) {
        qWarning() << "PhysicsSystem: collidePoint ignored, physics is not initialized";
        return {};
    }
    return collidePoint_helper(m_jolt,
                               point,
                               m_jolt->GetDefaultBroadPhaseLayerFilter(objectLayerFilter),
                               m_jolt->GetDefaultLayerFilter(objectLayerFilter),
                               bodyFilter);
}

QVector<CollidePointResult> PhysicsSystem::collidePoint(const QVector3D &point, quint32 broadPhaseLayerFilter, quint32 objectLayerFilter, const QVector<AbstractPhysicsBody *> &bodyFilter) const
{
    if (!m_jolt) {
        qWarning() << "PhysicsSystem: collidePoint ignored, physics is not initialized";
        return {};
    }
    return collidePoint_helper(m_jolt,
                               point,
                               JPH::SpecifiedBroadPhaseLayerFilter(JPH::BroadPhaseLayer(broadPhaseLayerFilter)),
                               JPH::SpecifiedObjectLayerFilter(JPH::ObjectLayer(objectLayerFilter)),
                               bodyFilter);
}

QVector<CollideShapeResult> PhysicsSystem::collideShape(AbstractShape *shape, const QMatrix4x4 &transform, const QVector3D &baseOffset, const QVector<AbstractPhysicsBody *> &bodyFilter, int maxHits, float maxSeparationDistance) const
{
    if (!m_jolt) {
        qWarning() << "PhysicsSystem: collideShape ignored, physics is not initialized";
        return {};
    }
    return collideShape_helper(m_jolt,
                               shape->getJoltShape(),
                               transform,
                               baseOffset,
                               {},
                               {},
                               bodyFilter,
                               maxHits,
                               maxSeparationDistance);
}

QVector<CollideShapeResult> PhysicsSystem::collideShape(AbstractShape *shape, const QMatrix4x4 &transform, const QVector3D &baseOffset, quint32 objectLayerFilter, const QVector<AbstractPhysicsBody *> &bodyFilter, int maxHits, float maxSeparationDistance) const
{
    if (!m_jolt) {
        qWarning() << "PhysicsSystem: collideShape ignored, physics is not initialized";
        return {};
    }
    return collideShape_helper(m_jolt,
                               shape->getJoltShape(),
                               transform,
                               baseOffset,
                               m_jolt->GetDefaultBroadPhaseLayerFilter(objectLayerFilter),
                               m_jolt->GetDefaultLayerFilter(objectLayerFilter),
                               bodyFilter,
                               maxHits,
                               maxSeparationDistance);
}

QVector<CollideShapeResult> PhysicsSystem::collideShape(AbstractShape *shape, const QMatrix4x4 &transform, const QVector3D &baseOffset, quint32 broadPhaseLayerFilter, quint32 objectLayerFilter, const QVector<AbstractPhysicsBody *> &bodyFilter, int maxHits, float maxSeparationDistance) const
{
    if (!m_jolt) {
        qWarning() << "PhysicsSystem: collideShape ignored, physics is not initialized";
        return {};
    }
    return collideShape_helper(m_jolt,
                               shape->getJoltShape(),
                               transform,
                               baseOffset,
                               JPH::SpecifiedBroadPhaseLayerFilter(JPH::BroadPhaseLayer(broadPhaseLayerFilter)),
                               JPH::SpecifiedObjectLayerFilter(JPH::ObjectLayer(objectLayerFilter)),
                               bodyFilter,
                               maxHits,
                               maxSeparationDistance);
}

QVector<ShapeCastResult> PhysicsSystem::castShape(AbstractShape *shape, const QMatrix4x4 &transform, const QVector3D &direction, const QVector3D &baseOffset, const QVector<AbstractPhysicsBody *> &bodyFilter, int maxHits) const
{
    if (!m_jolt) {
        qWarning() << "PhysicsSystem: castShape ignored, physics is not initialized";
        return {};
    }
    return castShape_helper(m_jolt,
                            shape->getJoltShape(),
                            transform,
                            direction,
                            baseOffset,
                            {},
                            {},
                            bodyFilter,
                            maxHits);
}

QVector<ShapeCastResult> PhysicsSystem::castShape(AbstractShape *shape, const QMatrix4x4 &transform, const QVector3D &direction, const QVector3D &baseOffset, quint32 objectLayerFilter, const QVector<AbstractPhysicsBody *> &bodyFilter, int maxHits) const
{
    if (!m_jolt) {
        qWarning() << "PhysicsSystem: castShape ignored, physics is not initialized";
        return {};
    }
    return castShape_helper(m_jolt,
                            shape->getJoltShape(),
                            transform,
                            direction,
                            baseOffset,
                            m_jolt->GetDefaultBroadPhaseLayerFilter(objectLayerFilter),
                            m_jolt->GetDefaultLayerFilter(objectLayerFilter),
                            bodyFilter,
                            maxHits);
}

QVector<ShapeCastResult> PhysicsSystem::castShape(AbstractShape *shape, const QMatrix4x4 &transform, const QVector3D &direction, const QVector3D &baseOffset, quint32 broadPhaseLayerFilter, quint32 objectLayerFilter, const QVector<AbstractPhysicsBody *> &bodyFilter, int maxHits) const
{
    if (!m_jolt) {
        qWarning() << "PhysicsSystem: castShape ignored, physics is not initialized";
        return {};
    }
    return castShape_helper(m_jolt,
                            shape->getJoltShape(),
                            transform,
                            direction,
                            baseOffset,
                            JPH::SpecifiedBroadPhaseLayerFilter(JPH::BroadPhaseLayer(broadPhaseLayerFilter)),
                            JPH::SpecifiedObjectLayerFilter(JPH::ObjectLayer(objectLayerFilter)),
                            bodyFilter,
                            maxHits);
}

QVector<TriangleResult> PhysicsSystem::getTriangles_helper(JPH::PhysicsSystem *jolt, const QVector3D &position, const QVector3D &scale, const QVector3D &baseOffset, const JPH::BroadPhaseLayerFilter &broadPhaseLayerFilter, const JPH::ObjectLayerFilter &objectLayerFilter, const QVector<AbstractPhysicsBody *> &bodyFilter)
{
    JPH::IgnoreMultipleBodiesFilter bf;
    for (const auto &body : bodyFilter) {
        if (body != nullptr)
            bf.IgnoreBody(JPH::BodyID(body->bodyID()));
    }

    const JPH::Vec3 &min = PhysicsUtils::toJoltType(position - scale / 2);
    const JPH::Vec3 &max = PhysicsUtils::toJoltType(position + scale / 2);
    JPH::AABox box(min, max);

    JPH::AllHitCollisionCollector<JPH::TransformedShapeCollector> collector;

    jolt->GetNarrowPhaseQuery().CollectTransformedShapes(box, collector, broadPhaseLayerFilter, objectLayerFilter, bf);

    constexpr int maxTriangles = 32;
    QVector<TriangleResult> allTriangles;
    for (const JPH::TransformedShape &ts : collector.mHits) {
        JPH::Float3 vertices[maxTriangles * 3];
        JPH::Shape::GetTrianglesContext ctx;

        AbstractPhysicsBody *qtBody = nullptr;
        SoftBody *qtSoftBody = nullptr;
        JPH::BodyLockRead bodyLock(jolt->GetBodyLockInterface(), JPH::BodyID(ts.mBodyID));
        if (bodyLock.Succeeded()) {
            const auto &joltBody = bodyLock.GetBody();
            qtBody = physicsBodyFromJoltBody(joltBody);
            qtSoftBody = softBodyFromJoltBody(joltBody);
        }

        ts.GetTrianglesStart(ctx, box, PhysicsUtils::toJoltType(baseOffset));
        while (true) {
            const JPH::PhysicsMaterial *materials[maxTriangles];
            int count = ts.GetTrianglesNext(ctx, maxTriangles, vertices, materials);
            if (count == 0)
                break;

            for (int i = 0; i < count; ++i) {
                const auto &v0 = vertices[i * 3];
                const auto &v1 = vertices[i * 3 + 1];
                const auto &v2 = vertices[i * 3 + 2];
                allTriangles.push_back(TriangleResult(
                    baseOffset + QVector3D(v0.x, v0.y, v0.z),
                    baseOffset + QVector3D(v1.x, v1.y, v1.z),
                    baseOffset + QVector3D(v2.x, v2.y, v2.z),
                    qtBody,
                    qtSoftBody,
                    AbstractPhysicsMaterial::fromJolt(materials[i])));
            }
        }
    }

    return allTriangles;
}

QVector<TriangleResult> PhysicsSystem::getTriangles(const QVector3D &position, const QVector3D &scale, const QVector3D &baseOffset, const QVector<AbstractPhysicsBody *> &bodyFilter) const
{
    if (!m_jolt) {
        qWarning() << "PhysicsSystem: getTriangles ignored, physics is not initialized";
        return {};
    }
    return getTriangles_helper(m_jolt,
                               position,
                               scale,
                               baseOffset,
                               {},
                               {},
                               bodyFilter);
}

QVector<TriangleResult> PhysicsSystem::getTriangles(const QVector3D &position, const QVector3D &scale, const QVector3D &baseOffset, quint32 objectLayerFilter, const QVector<AbstractPhysicsBody *> &bodyFilter) const
{
    if (!m_jolt) {
        qWarning() << "PhysicsSystem: getTriangles ignored, physics is not initialized";
        return {};
    }
    return getTriangles_helper(m_jolt,
                               position,
                               scale,
                               baseOffset,
                               m_jolt->GetDefaultBroadPhaseLayerFilter(objectLayerFilter),
                               m_jolt->GetDefaultLayerFilter(objectLayerFilter),
                               bodyFilter);
}

QVector<TriangleResult> PhysicsSystem::getTriangles(const QVector3D &position, const QVector3D &scale, const QVector3D &baseOffset, quint32 broadPhaseLayerFilter, quint32 objectLayerFilter, const QVector<AbstractPhysicsBody *> &bodyFilter) const
{
    if (!m_jolt) {
        qWarning() << "PhysicsSystem: getTriangles ignored, physics is not initialized";
        return {};
    }
    return getTriangles_helper(m_jolt,
                               position,
                               scale,
                               baseOffset,
                               JPH::SpecifiedBroadPhaseLayerFilter(JPH::BroadPhaseLayer(broadPhaseLayerFilter)),
                               JPH::SpecifiedObjectLayerFilter(JPH::ObjectLayer(objectLayerFilter)),
                               bodyFilter);
}

void PhysicsSystem::initPhysics()
{
    if (m_objectLayerPairFilter == nullptr) {
        qWarning() << "Warning: Object 'objectLayerPairFilter' must be provided";
        return;
    }

    if (m_broadPhaseLayer == nullptr) {
        qWarning() << "Warning: Object 'broadPhaseLayer' must be provided";
        return;
    }

    if (m_objectVsBroadPhaseLayerFilter == nullptr) {
        qWarning() << "Warning: Object 'objectVsBroadPhaseLayerFilter must be provided";
        return;
    }

    const quint32 numThreads = m_numThreads >= 0 ? m_numThreads : qMax(0, QThread::idealThreadCount());
    m_jobSystem = new JPH::JobSystemThreadPool(JPH::cMaxPhysicsJobs, JPH::cMaxPhysicsBarriers, numThreads);

    m_jolt = new JPH::PhysicsSystem();

    m_jolt->Init(m_numBodies,
                 m_numBodyMutexes,
                 m_maxBodyPairs,
                 m_maxContactConstraints,
                 m_broadPhaseLayer->impl(),
                 m_objectVsBroadPhaseLayerFilter->impl(),
                 m_objectLayerPairFilter->impl());

    if (m_settings)
        m_jolt->SetPhysicsSettings(m_settings->getJoltPhysicsSettings());

    if (m_contactListener)
        m_jolt->SetContactListener(m_contactListener->getJoltContactListener());

    if (m_softBodyContactListener)
        m_jolt->SetSoftBodyContactListener(m_softBodyContactListener->getJoltSoftBodyContactListener());

    m_jolt->SetGravity(PhysicsUtils::toJoltType(m_gravity));

    m_physicsInitialized = true;

    m_frameAnimator->start();
}

void PhysicsSystem::matchOrphanPhysicsNodes()
{
    if (physicsSystemManager.orphanPhysicsNodes.isEmpty())
        return;

    qsizetype numNodes = physicsSystemManager.orphanPhysicsNodes.length();
    qsizetype idx = 0;

    while (idx < numNodes) {
        auto node = physicsSystemManager.orphanPhysicsNodes[idx];
        auto physicsSystem = getPhysicsSystem(node);
        if (physicsSystem == this) {
            physicsSystem->m_physicsNodes.push_back(node);
            node->init(m_jolt, m_tempAllocator);
            // swap-erase
            physicsSystemManager.orphanPhysicsNodes.swapItemsAt(idx, numNodes - 1);
            physicsSystemManager.orphanPhysicsNodes.pop_back();
            numNodes--;
        } else {
            idx++;
        }
    }
}

void PhysicsSystem::matchOrphanConstraints()
{
    if (physicsSystemManager.orphanConstraints.isEmpty())
        return;

    qsizetype numConstraints = physicsSystemManager.orphanConstraints.length();
    qsizetype idx = 0;

    while (idx < numConstraints) {
        auto constraint = physicsSystemManager.orphanConstraints[idx];
        auto physicsSystem = getPhysicsSystem(constraint);
        if (physicsSystem == this) {
            physicsSystem->m_constraints.push_back(constraint);
            physicsSystemManager.orphanConstraints.swapItemsAt(idx, numConstraints - 1);
            physicsSystemManager.orphanConstraints.pop_back();
            numConstraints--;
        } else {
            idx++;
        }
    }
}

void PhysicsSystem::initUninitializedConstraints()
{
    if (!m_jolt)
        return;

    for (auto *constraint : std::as_const(m_constraints)) {
        if (constraint->m_jolt == nullptr)
            constraint->init(m_jolt);
    }
}

void PhysicsSystem::findPhysicsNodes()
{
    if (m_scene == nullptr)
        return;

    QList<QQuick3DObject *> children = m_scene->childItems();
    while (!children.empty()) {
        auto child = children.takeFirst();
        if (auto converted = qobject_cast<AbstractPhysicsNode *>(child); converted != nullptr) {
            if (!m_physicsNodes.contains(converted))
                m_physicsNodes.push_back(converted);
            converted->init(m_jolt, m_tempAllocator);
            physicsSystemManager.orphanPhysicsNodes.removeAll(converted);
        }
        children.append(child->childItems());
    }
}

void PhysicsSystem::simulateStep(float step)
{
    emitContactCallbacks();

    emit beforeStep(step);

    for (auto physicsNode : std::as_const(m_physicsNodes))
        physicsNode->rebuildJoltObjectIfDirty();

    for (auto constraint : std::as_const(m_constraints))
        constraint->rebuildJoltObjectIfDirty();

    QHash<QQuick3DNode *, QMatrix4x4> transformCache;

    for (auto physicsNode : std::as_const(m_physicsNodes))
        physicsNode->preSync(step, transformCache);

    const int collisionSteps = qMax(m_collisionSteps, qCeil(step * 60.0f - 0.1f));
    m_jolt->Update(step, collisionSteps, m_tempAllocator, m_jobSystem);

    for (auto physicsNode : std::as_const(m_physicsNodes))
        physicsNode->sync();

    for (auto constraint : std::as_const(m_constraints))
        constraint->sync();

    emit frameDone(step);
}

void PhysicsSystem::simulateFrame()
{
    if (m_inDesignStudio) {
        frameFinishedDesignStudio();
        return;
    }

    if (!m_frameTimerStarted) {
        m_frameTimer.start();
        m_frameTimerStarted = true;
        return;
    }

    const float deltaTime = m_frameTimer.nsecsElapsed() / 1000000000.0f;

    const float minTimestepSecs = m_minimumTimestep / 1000.0f;
    if (deltaTime < minTimestepSecs)
        return;

    m_frameTimer.restart();

    float step = deltaTime;
    const float maxTimestepSecs = m_maximumTimestep / 1000.0f;
    if (step > maxTimestepSecs)
        step = maxTimestepSecs;

    matchOrphanPhysicsNodes();
    matchOrphanConstraints();
    initUninitializedConstraints();

    if (m_settingsDirty) {
        m_settingsDirty = false;
        m_jolt->SetPhysicsSettings(m_settings ? m_settings->getJoltPhysicsSettings() : JPH::PhysicsSettings());
    }

    simulateStep(step);

    updateDebugDraw();
}

void PhysicsSystem::frameFinishedDesignStudio()
{
    matchOrphanPhysicsNodes();
    matchOrphanConstraints();
    initUninitializedConstraints();
    emitContactCallbacks();

    for (auto physicsNode : std::as_const(m_physicsNodes))
        physicsNode->rebuildJoltObjectIfDirty();

    for (auto constraint : std::as_const(m_constraints))
        constraint->rebuildJoltObjectIfDirty();

    updateDebugDraw();
}

class EnabledDebugDrawFilter final : public JPH::BodyDrawFilter
{
public:
    explicit EnabledDebugDrawFilter(const QList<AbstractPhysicsNode *> &physicsNodes)
    {
        for (auto *physicsNode : physicsNodes) {
            if (physicsNode->enableDebugDraw())
                m_hasEnabledBodies = true;

            auto *ragdoll = qobject_cast<Ragdoll *>(physicsNode);
            if (!ragdoll)
                continue;

            for (auto *part : ragdoll->partsList()) {
                auto *body = part->body();
                if (!body)
                    continue;

                if (ragdoll->enableDebugDraw())
                    m_ragdollBodyIDs.insert(body->bodyID());
                else if (body->enableDebugDraw())
                    m_hasEnabledBodies = true;
            }
        }
    }

    bool ShouldDraw(const JPH::Body &inBody) const override
    {
        if (m_ragdollBodyIDs.contains(inBody.GetID().GetIndexAndSequenceNumber()))
            return true;

        auto *physicsNode = physicsNodeFromJoltBody(inBody);
        return physicsNode && physicsNode->enableDebugDraw();
    }

    bool m_hasEnabledBodies = false;

private:
    QSet<quint32> m_ragdollBodyIDs;
};

void PhysicsSystem::updateDebugDraw()
{
    if (!m_jolt) {
        disableDebugDraw();
        return;
    }

    EnabledDebugDrawFilter drawFilter(m_physicsNodes);
    if (!m_forceDebugDraw && !drawFilter.m_hasEnabledBodies) {
        disableDebugDraw();
        return;
    }

    QQuick3DNode *sceneNode = m_viewport ? m_viewport : m_scene;
    if (!sceneNode) {
        disableDebugDraw();
        return;
    }

    setupDebugModel(sceneNode);

    m_debugRenderer->clear();

    JPH::BodyManager::DrawSettings drawSettings;
    drawSettings.mDrawShape = true;
    drawSettings.mDrawShapeWireframe = true;

    m_jolt->DrawBodies(drawSettings, m_debugRenderer.get(), m_forceDebugDraw ? nullptr : &drawFilter);

    m_debugGeometry->updateVertices(m_debugRenderer->vertices());
}

void PhysicsSystem::emitContactCallbacks()
{
    if (m_contactListener == nullptr)
        return;

    for (const auto &bodyContact : std::as_const(m_contactListener->m_bodyContacts)) {
        AbstractPhysicsBody *qtBody1 = nullptr;
        {
            JPH::BodyLockRead bodyLock(m_jolt->GetBodyLockInterface(), JPH::BodyID(bodyContact.bodyID1));
            if (bodyLock.Succeeded()) {
                qtBody1 = physicsBodyFromJoltBody(bodyLock.GetBody());
            }
        }

        AbstractPhysicsBody *qtBody2 = nullptr;
        {
            JPH::BodyLockRead bodyLock(m_jolt->GetBodyLockInterface(), JPH::BodyID(bodyContact.bodyID2));
            if (bodyLock.Succeeded()) {
                qtBody2 = physicsBodyFromJoltBody(bodyLock.GetBody());
            }
        }

        if (qtBody1 && qtBody2) {
            emit qtBody1->bodyContact(qtBody2, bodyContact.manifold.baseOffset, bodyContact.manifold.relativeContactPointsOn1, bodyContact.manifold.worldSpaceNormal, bodyContact.manifold.penetrationDepth);
            emit qtBody2->bodyContact(qtBody1, bodyContact.manifold.baseOffset, bodyContact.manifold.relativeContactPointsOn2, -bodyContact.manifold.worldSpaceNormal, bodyContact.manifold.penetrationDepth);
        }
    }

    for (const auto &bodyContact : std::as_const(m_contactListener->m_enteredBodyContacts)) {
        AbstractPhysicsBody *qtBody1 = nullptr;
        {
            JPH::BodyLockRead bodyLock(m_jolt->GetBodyLockInterface(), JPH::BodyID(bodyContact.bodyID1));
            if (bodyLock.Succeeded()) {
                qtBody1 = physicsBodyFromJoltBody(bodyLock.GetBody());
            }
        }

        AbstractPhysicsBody *qtBody2 = nullptr;
        {
            JPH::BodyLockRead bodyLock(m_jolt->GetBodyLockInterface(), JPH::BodyID(bodyContact.bodyID2));
            if (bodyLock.Succeeded()) {
                qtBody2 = physicsBodyFromJoltBody(bodyLock.GetBody());
            }
        }

        if (qtBody1 && qtBody2) {
            emit qtBody1->bodyEntered(qtBody2);
            emit qtBody2->bodyEntered(qtBody1);
        }
    }

    for (const auto &bodyContact : std::as_const(m_contactListener->m_exitedBodyContacts)) {
        AbstractPhysicsBody *qtBody1 = nullptr;
        {
            JPH::BodyLockRead bodyLock(m_jolt->GetBodyLockInterface(), JPH::BodyID(bodyContact.bodyID1));
            if (bodyLock.Succeeded()) {
                qtBody1 = physicsBodyFromJoltBody(bodyLock.GetBody());
            }
        }

        AbstractPhysicsBody *qtBody2 = nullptr;
        {
            JPH::BodyLockRead bodyLock(m_jolt->GetBodyLockInterface(), JPH::BodyID(bodyContact.bodyID2));
            if (bodyLock.Succeeded()) {
                qtBody2 = physicsBodyFromJoltBody(bodyLock.GetBody());
            }
        }

        if (qtBody1 && qtBody2) {
            emit qtBody1->bodyExited(qtBody2);
            emit qtBody2->bodyExited(qtBody1);
        }
    }

    m_contactListener->m_bodyContacts.clear();
    m_contactListener->m_enteredBodyContacts.clear();
    m_contactListener->m_exitedBodyContacts.clear();
}

QT_END_NAMESPACE

#include "physicssystem.moc"
