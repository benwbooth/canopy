import QtQuick

// Momentum scrolling for any Flickable/ListView/ScrollView: attach directly inside
// the scrollable (or its parent container) with `flickable` set. Because this is
// a WheelHandler (PointerHandler, not a visual child Item), it stays pinned to
// the Flickable's viewport and never scrolls off-screen as contentY advances.
WheelHandler {
    id: kw
    property Flickable flickable
    property bool horizontal: false
    property real notch: 60
    orientation: horizontal ? Qt.Horizontal : Qt.Vertical
    acceptedDevices: PointerDevice.AllDevices
    acceptedModifiers: Qt.NoModifier
    Kinetic { id: k; target: kw.flickable; horizontal: kw.horizontal; notch: kw.notch }
    onWheel: (e) => k.wheel(e)
    onFlickableChanged: if (flickable) flickable.interactive = false
}
