pragma Singleton
import QtQuick

QtObject {
    // Core Cockpit Palette (matched 1:1 with front-end/src/styles/tokens.css)
    readonly property color cockpitVoid: "#06090f"
    readonly property color instrumentSlate: "#0e141f"
    readonly property color instrumentRecess: "#090d16"
    readonly property color alertCalmBg: "#0a101a"
    readonly property color hairlineBezel: "#1e293b"
    readonly property color hairlineSubtle: "#141d2b"
    readonly property color gaugeTrack: "#172233"
    readonly property color telltaleDim: "#253349"
    readonly property color turnDim: "#243247"

    readonly property color primaryReadout: "#f8fafc"
    readonly property color secondaryReadout: "#94a3b8"
    readonly property color mutedLabel: "#64748b"

    readonly property color telemetryCyan: "#38bdf8"
    readonly property color telemetryCyanLight: "#7dd3fc"
    readonly property color telemetryCyanDim: "#2938bdf8"

    // ISO Automotive Telltale Colors
    readonly property color isoEmerald: "#22c55e"
    readonly property color isoEmeraldLight: "#86efac"
    readonly property color isoEmeraldBg: "#2422c55e"

    readonly property color isoAmber: "#f59e0b"
    readonly property color isoAmberLight: "#fcd34d"
    readonly property color isoAmberBg: "#24f59e0b"
    readonly property color isoAmberTileBg: "#17f59e0b"

    readonly property color isoCrimson: "#ef4444"
    readonly property color isoCrimsonLight: "#fca5a5"
    readonly property color isoCrimsonBg: "#29ef4444"
    readonly property color isoCrimsonTileBg: "#24ef4444"

    // Typography (with deterministic monospace fallback on Raspberry Pi OS)
    readonly property var _installedFonts: Qt.fontFamilies()
    readonly property string fontSans: _installedFonts.indexOf("Barlow") !== -1
                                       ? "Barlow"
                                       : (Qt.platform.os === "linux" ? "DejaVu Sans" : "Segoe UI")
    readonly property string fontMono: _installedFonts.indexOf("JetBrains Mono") !== -1
                                       ? "JetBrains Mono"
                                       : (Qt.platform.os === "linux" ? "DejaVu Sans Mono" : "Consolas")

    // Shared Radii & Spacing
    readonly property int bezelRadius: 18
    readonly property int panelRadius: 10
    readonly property int tileRadius: 8
    readonly property int pillRadius: 6
}
