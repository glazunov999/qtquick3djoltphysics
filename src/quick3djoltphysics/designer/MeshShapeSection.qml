import QtQuick 2.15
import QtQuick.Layouts 1.15
import HelperWidgets 2.0
import StudioTheme 1.0 as StudioTheme

Section {
    caption: qsTr("Mesh Shape")
    width: parent.width

    SectionLayout {
            PropertyLabel {
                text: qsTr("Active Edge Cos Threshold Angle")
                tooltip: qsTr("Active Edge Cos Threshold Angle")
            }

            SecondColumnLayout {
                SpinBox {
                    minimumValue: -9999999
                    maximumValue: 9999999
                    decimals: 3
                    backendValue: backendValues.activeEdgeCosThresholdAngle
                    implicitWidth: StudioTheme.Values.singleControlColumnWidth
                                    + StudioTheme.Values.actionIndicatorWidth
                }

                ExpandingSpacer {}
            }

            PropertyLabel {
                text: qsTr("Per Triangle User Data")
                tooltip: qsTr("Store the original triangle index and expose it through getTriangleUserData and getTriangleAttribute.")
            }

            SecondColumnLayout {
                CheckBox {
                    text: backendValues.perTriangleUserData.valueToString
                    backendValue: backendValues.perTriangleUserData
                    implicitWidth: StudioTheme.Values.twoControlColumnWidth
                                    + StudioTheme.Values.actionIndicatorWidth
                }

                ExpandingSpacer {}
            }
        }
    
}