pragma Singleton
pragma ComponentBehavior: Bound

import QtQuick

QtObject {
    id: theme

    readonly property SystemPalette palette: SystemPalette {
        colorGroup: SystemPalette.Active
    }

    // Spacing & sizing
    readonly property int tinySpacing: 2
    readonly property int smallSpacing: 4
    readonly property int mediumSpacing: 8
    readonly property int largeSpacing: 16
    readonly property int gridUnit: 18

    // Radii
    readonly property int cornerRadius: 6
    readonly property int pillRadius: 12

    // Typography
    readonly property int titleFontSize: 18
    readonly property int headingFontSize: 14
    readonly property int bodyFontSize: 13
    readonly property int smallFontSize: 11

    // Animation durations (ms)
    readonly property int shortDuration: 150
    readonly property int mediumDuration: 220

    // Semantic colors derived from SystemPalette
    readonly property color windowBg: palette.window
    readonly property color baseBg: palette.base
    readonly property color alternateBg: palette.alternateBase
    readonly property color buttonBg: palette.button
    readonly property color textColor: palette.text
    readonly property color mutedTextColor: Qt.rgba(palette.text.r, palette.text.g, palette.text.b, 0.6)
    readonly property color borderColor: Qt.rgba(palette.text.r, palette.text.g, palette.text.b, 0.14)
    readonly property color hoverBg: Qt.rgba(palette.highlight.r, palette.highlight.g, palette.highlight.b, 0.10)
    readonly property color selectedBg: Qt.rgba(palette.highlight.r, palette.highlight.g, palette.highlight.b, 0.18)
    readonly property color accentColor: palette.highlight
    readonly property color dangerColor: "#ef4444"
}
