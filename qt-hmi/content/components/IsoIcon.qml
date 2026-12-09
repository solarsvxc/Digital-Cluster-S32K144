import QtQuick
import QtQuick.Shapes

Item {
    id: root

    property string iconName: "alertTriangle"
    property color color: "#f8fafc"
    property real size: 24

    readonly property bool isTurnIcon: iconName === "turnLeft" || iconName === "turnRight"
    readonly property real baseWidth: isTurnIcon ? 28 : 24
    readonly property real baseHeight: 24

    readonly property var spec: iconSpec(iconName)

    function iconSpec(name) {
        switch (name) {
        case "turnLeft":
            return {
                fill: "M 12.5 3 L 3 12 L 12.5 21 L 12.5 15.5 L 25 15.5 L 25 8.5 L 12.5 8.5 Z",
                s1: "", w1: 1.8, cap1: ShapePath.RoundCap, join1: ShapePath.RoundJoin,
                s2: "", w2: 1.6, cap2: ShapePath.RoundCap, join2: ShapePath.RoundJoin,
                s3: "", w3: 1.5, cap3: ShapePath.FlatCap,  join3: ShapePath.MiterJoin
            }
        case "turnRight":
            return {
                fill: "M 15.5 3 L 25 12 L 15.5 21 L 15.5 15.5 L 3 15.5 L 3 8.5 L 15.5 8.5 Z",
                s1: "", w1: 1.8, cap1: ShapePath.RoundCap, join1: ShapePath.RoundJoin,
                s2: "", w2: 1.6, cap2: ShapePath.RoundCap, join2: ShapePath.RoundJoin,
                s3: "", w3: 1.5, cap3: ShapePath.FlatCap,  join3: ShapePath.MiterJoin
            }
        case "hazard":
            return {
                fill: "",
                s1: "M 12 3.2 L 21.5 19.8 L 2.5 19.8 Z", w1: 1.9, cap1: ShapePath.FlatCap, join1: ShapePath.RoundJoin,
                s2: "M 12 8.2 L 16.6 16.5 L 7.4 16.5 Z", w2: 1.4, cap2: ShapePath.FlatCap, join2: ShapePath.RoundJoin,
                s3: "", w3: 1.5, cap3: ShapePath.FlatCap, join3: ShapePath.MiterJoin
            }
        case "seatbelt":
            return {
                fill: "M 12 3.2 A 2.3 2.3 0 1 1 11.99 3.2 Z",
                s1: "M 8 10.5 C 8 9.4 8.9 8.5 10 8.5 L 14 8.5 C 15.1 8.5 16 9.4 16 10.5 L 16 15 L 17.5 15 L 17.5 20 L 15.5 20 L 15.5 17 L 8.5 17 L 8.5 20 L 6.5 20 L 6.5 15 L 8 15 Z",
                w1: 1.6, cap1: ShapePath.FlatCap, join1: ShapePath.RoundJoin,
                s2: "M 7.5 9.2 L 16.2 17", w2: 2.1, cap2: ShapePath.RoundCap, join2: ShapePath.MiterJoin,
                s3: "", w3: 1.5, cap3: ShapePath.FlatCap, join3: ShapePath.MiterJoin
            }
        case "door":
            return {
                fill: "",
                s1: "M 11 4 L 13 4 A 2.5 2.5 0 0 1 15.5 6.5 L 15.5 17.5 A 2.5 2.5 0 0 1 13 20 L 11 20 A 2.5 2.5 0 0 1 8.5 17.5 L 8.5 6.5 A 2.5 2.5 0 0 1 11 4 Z",
                w1: 1.7, cap1: ShapePath.FlatCap, join1: ShapePath.MiterJoin,
                s2: "M 8.5 9 L 4 6.5 M 15.5 9 L 20 6.5 M 9.5 14.5 L 14.5 14.5",
                w2: 1.9, cap2: ShapePath.RoundCap, join2: ShapePath.MiterJoin,
                s3: "", w3: 1.5, cap3: ShapePath.FlatCap, join3: ShapePath.MiterJoin
            }
        case "fuel":
            return {
                fill: "",
                s1: "M 5 19 L 5 5.5 C 5 4.7 5.7 4 6.5 4 L 13.5 4 C 14.3 4 15 4.7 15 5.5 L 15 19 M 4 19 L 16 19",
                w1: 1.8, cap1: ShapePath.RoundCap, join1: ShapePath.RoundJoin,
                s2: "M 15 9 L 17.2 9 C 18 9 18.6 9.6 18.6 10.4 L 18.6 15.4 C 18.6 16.2 19.2 16.8 20 16.8 C 20.8 16.8 21.4 16.2 21.4 15.4 L 21.4 9.2 L 19 6.5",
                w2: 1.7, cap2: ShapePath.RoundCap, join2: ShapePath.RoundJoin,
                s3: "M 7.5 6.8 L 12.5 6.8 L 12.5 10.6 L 7.5 10.6 Z",
                w3: 1.5, cap3: ShapePath.FlatCap, join3: ShapePath.MiterJoin
            }
        case "coolant":
            return {
                fill: "M 12 13.3 A 2.2 2.2 0 1 1 11.99 13.3 Z",
                s1: "M 12 4 L 12 14 M 12 6.5 L 15.5 6.5 M 12 9.5 L 15.5 9.5 M 12 12.5 L 15.5 12.5",
                w1: 2.0, cap1: ShapePath.RoundCap, join1: ShapePath.MiterJoin,
                s2: "M 4.5 18.5 C 6 17.4 7.5 17.4 9 18.5 C 10.5 19.6 13.5 19.6 15 18.5 C 16.5 17.4 18 17.4 19.5 18.5",
                w2: 1.7, cap2: ShapePath.RoundCap, join2: ShapePath.MiterJoin,
                s3: "", w3: 1.5, cap3: ShapePath.FlatCap, join3: ShapePath.MiterJoin
            }
        case "battery":
            return {
                fill: "",
                s1: "M 5 7 L 19 7 A 1.5 1.5 0 0 1 20.5 8.5 L 20.5 17 A 1.5 1.5 0 0 1 19 18.5 L 5 18.5 A 1.5 1.5 0 0 1 3.5 17 L 3.5 8.5 A 1.5 1.5 0 0 1 5 7 Z M 7 7 L 7 5 L 9.5 5 L 9.5 7 M 14.5 7 L 14.5 5 L 17 5 L 17 7",
                w1: 1.8, cap1: ShapePath.FlatCap, join1: ShapePath.RoundJoin,
                s2: "M 6.8 12.8 L 10.2 12.8 M 14.2 12.8 L 17.6 12.8 M 15.9 11.1 L 15.9 14.5",
                w2: 1.6, cap2: ShapePath.RoundCap, join2: ShapePath.MiterJoin,
                s3: "", w3: 1.5, cap3: ShapePath.FlatCap, join3: ShapePath.MiterJoin
            }
        case "parkingBrake":
            return {
                fill: "",
                s1: "M 12 5.2 A 6.8 6.8 0 1 1 11.99 5.2 Z M 4.2 7.5 C 2.8 9.8 2.8 14.2 4.2 16.5 M 19.8 7.5 C 21.2 9.8 21.2 14.2 19.8 16.5 M 10.2 15.2 L 10.2 8.8 L 12.8 8.8 C 13.9 8.8 14.6 9.5 14.6 10.6 C 14.6 11.7 13.9 12.4 12.8 12.4 L 10.2 12.4",
                w1: 1.8, cap1: ShapePath.RoundCap, join1: ShapePath.RoundJoin,
                s2: "", w2: 1.6, cap2: ShapePath.RoundCap, join2: ShapePath.RoundJoin,
                s3: "", w3: 1.5, cap3: ShapePath.FlatCap, join3: ShapePath.MiterJoin
            }
        case "tpms":
            return {
                fill: "M 12 13.5 A 1.1 1.1 0 1 1 11.99 13.5 Z",
                s1: "M 6.5 6.5 C 4.5 9.2 4.5 14 6.8 17 L 17.2 17 C 19.5 14 19.5 9.2 17.5 6.5 M 8.2 17 L 8.2 19 M 12 17 L 12 19 M 15.8 17 L 15.8 19 M 12 8.2 L 12 12.2",
                w1: 1.8, cap1: ShapePath.RoundCap, join1: ShapePath.RoundJoin,
                s2: "", w2: 1.6, cap2: ShapePath.RoundCap, join2: ShapePath.RoundJoin,
                s3: "", w3: 1.5, cap3: ShapePath.FlatCap, join3: ShapePath.MiterJoin
            }
        case "alertTriangle":
        default:
            return {
                fill: "M 12 15.8 A 1.0 1.0 0 1 1 11.99 15.8 Z",
                s1: "M 12 3.5 L 21 19.5 L 3 19.5 Z M 12 9.5 L 12 13.8",
                w1: 1.9, cap1: ShapePath.RoundCap, join1: ShapePath.RoundJoin,
                s2: "", w2: 1.6, cap2: ShapePath.RoundCap, join2: ShapePath.RoundJoin,
                s3: "", w3: 1.5, cap3: ShapePath.FlatCap, join3: ShapePath.MiterJoin
            }
        }
    }

    implicitWidth: isTurnIcon ? size * (28.0 / 24.0) : size
    implicitHeight: size
    width: implicitWidth
    height: implicitHeight

    Shape {
        width: root.baseWidth
        height: root.baseHeight
        transformOrigin: Item.TopLeft
        scale: root.size / root.baseHeight

        ShapePath {
            fillColor: root.spec.fill !== "" ? root.color : "transparent"
            strokeColor: "transparent"
            PathSvg { path: root.spec.fill }
        }
        ShapePath {
            fillColor: "transparent"
            strokeColor: root.spec.s1 !== "" ? root.color : "transparent"
            strokeWidth: root.spec.w1
            capStyle: root.spec.cap1
            joinStyle: root.spec.join1
            PathSvg { path: root.spec.s1 }
        }
        ShapePath {
            fillColor: "transparent"
            strokeColor: root.spec.s2 !== "" ? root.color : "transparent"
            strokeWidth: root.spec.w2
            capStyle: root.spec.cap2
            joinStyle: root.spec.join2
            PathSvg { path: root.spec.s2 }
        }
        ShapePath {
            fillColor: "transparent"
            strokeColor: root.spec.s3 !== "" ? root.color : "transparent"
            strokeWidth: root.spec.w3
            capStyle: root.spec.cap3
            joinStyle: root.spec.join3
            PathSvg { path: root.spec.s3 }
        }
    }
}
