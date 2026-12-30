import QtQuick
import QtQuick.Controls as C

C.Dialog {
    id: root
    modal: true
    onAboutToShow: {
        if (standardButtons & C.Dialog.Ok)
            standardButton(C.Dialog.Ok).text = Qt.binding(() => qsTr("OK"));
        if (standardButtons & C.Dialog.Cancel)
            standardButton(C.Dialog.Cancel).text = Qt.binding(() => qsTr("Cancel"));
        if (standardButtons & C.Dialog.Close)
            standardButton(C.Dialog.Close).text = Qt.binding(() => qsTr("Close"));
    }
    padding: 20
    background: Rectangle {
        color: Theme.surface
        border.color: Theme.border
        radius: 8
    }
    header: Label {
        text: root.title
        font.pixelSize: 16
        font.bold: true
        padding: 20
        bottomPadding: 12
    }
    footer: C.DialogButtonBox {
        padding: 16
        spacing: 8
        background: Rectangle {
            color: Theme.surface
        }
        delegate: Button {
            primary: C.DialogButtonBox.buttonRole === C.DialogButtonBox.AcceptRole
        }
    }
    C.Overlay.modal: Rectangle {
        color: Theme.dark ? "#88000000" : "#440F172A"
    }
}
