import QtQuick
import QtQuick3D
import QtQuick3D.JoltPhysics

Item {
    id: root

    property Camera camera
    property Body body
    property VehicleConstraint vehicleConstraint

    property bool motorcycle: false
    property real cameraDistance: 5
    property real cameraHeight: 2.5
    property real cameraLookAhead: 5
    property real steerSpeed: 4

    property bool moveForward: false
    property bool moveBack: false
    property bool moveLeft: false
    property bool moveRight: false
    property bool spaceDown: false

    property real forwardInput: 0
    property real previousForward: 1
    property real rightInput: 0
    property real brakeInput: 0
    property real handBrakeInput: 0

    readonly property bool hasDriverInput: forwardInput !== 0 || rightInput !== 0
                                           || brakeInput !== 0 || handBrakeInput !== 0

    implicitWidth: parent.width
    implicitHeight: parent.height
    focus: true

    Component.onCompleted: forceActiveFocus()

    TapHandler {
        onTapped: {
            root.forceActiveFocus()
            AppSettings.showSettingsView = false
        }
    }

    Keys.onPressed: (event) => { if (!event.isAutoRepeat) handleKeyPress(event) }
    Keys.onReleased: (event) => { if (!event.isAutoRepeat) handleKeyRelease(event) }

    function handleKeyPress(event) {
        switch (event.key) {
        case Qt.Key_Up:
            moveForward = true
            moveBack = false
            break
        case Qt.Key_Down:
            moveBack = true
            moveForward = false
            break
        case Qt.Key_Left:
            moveLeft = true
            moveRight = false
            break
        case Qt.Key_Right:
            moveRight = true
            moveLeft = false
            break
        case Qt.Key_Space:
            spaceDown = true
            break
        case Qt.Key_Escape:
            AppSettings.showSettingsView = true
            break
        case Qt.Key_P:
            AppSettings.playPhysics = !AppSettings.playPhysics
            break
        case Qt.Key_R:
            AppSettings.testRestartNeeded()
            break
        }
    }

    function handleKeyRelease(event) {
        switch (event.key) {
        case Qt.Key_Up:
            moveForward = false
            break
        case Qt.Key_Down:
            moveBack = false
            break
        case Qt.Key_Left:
            moveLeft = false
            break
        case Qt.Key_Right:
            moveRight = false
            break
        case Qt.Key_Space:
            spaceDown = false
            break
        }
    }

    function updateDriverInput(deltaTime) {
        var forward = 0
        var brake = 0
        var handBrake = 0

        if (motorcycle) {
            if (spaceDown)
                brake = 1
            else if (moveForward)
                forward = 1
            else if (moveBack)
                forward = -1
        } else {
            if (moveForward)
                forward = 1
            else if (moveBack)
                forward = -1
        }

        if (previousForward * forward < 0 && body) {
            var localVelocity = body.rotation.conjugated().times(body.getLinearVelocity())
            if ((forward > 0 && localVelocity.z < -0.1) || (forward < 0 && localVelocity.z > 0.1)) {
                forward = 0
                brake = 1
            } else {
                previousForward = forward
            }
        }

        if (!motorcycle && spaceDown) {
            forward = 0
            handBrake = 1
        }

        var targetRight = 0
        if (moveLeft)
            targetRight = -1
        else if (moveRight)
            targetRight = 1

        if (motorcycle) {
            if (targetRight > rightInput)
                rightInput = Math.min(rightInput + steerSpeed * deltaTime, targetRight)
            else if (targetRight < rightInput)
                rightInput = Math.max(rightInput - steerSpeed * deltaTime, targetRight)
        } else {
            rightInput = targetRight
        }

        if (motorcycle && brake > 0 && body && vehicleConstraint) {
            var worldUp = vehicleConstraint.getWorldUp()
            var up = body.rotation.times(vehicleConstraint.localUp)
            var fwd = body.rotation.times(vehicleConstraint.localForward)
            var sinLeanAngle = Math.abs(worldUp.crossProduct(up).dotProduct(fwd))
            var brakeMultiplier = (1.0 - sinLeanAngle) * (1.0 - sinLeanAngle)
            brake *= brakeMultiplier
        }

        forwardInput = forward
        brakeInput = brake
        handBrakeInput = handBrake
    }

    function prePhysicsUpdate(deltaTime) {
        updateDriverInput(deltaTime === undefined ? 0 : deltaTime)
        if (!body || !vehicleConstraint || !vehicleConstraint.controller)
            return
        if (hasDriverInput)
            body.activate()
        vehicleConstraint.controller.setDriverInput(forwardInput, rightInput, brakeInput, handBrakeInput)
    }

    function updateCamera() {
        if (!camera || !body)
            return

        var fwd = body.rotation.times(Qt.vector3d(0, 0, 1))
        fwd.y = 0
        var len = Math.sqrt(fwd.x * fwd.x + fwd.z * fwd.z)
        if (len > 0.0001) {
            fwd.x /= len
            fwd.z /= len
        } else {
            fwd = Qt.vector3d(0, 0, 1)
        }

        camera.position = body.position.minus(fwd.times(cameraDistance)).plus(Qt.vector3d(0, cameraHeight, 0))
        camera.lookAt(body.position.plus(fwd.times(cameraLookAhead)))
    }
}
