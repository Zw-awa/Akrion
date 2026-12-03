import QtQuick

Canvas {
    id: root
    property string name: "grid"
    property color color: Theme.text
    implicitWidth: 20
    implicitHeight: 20
    onNameChanged: requestPaint()
    onColorChanged: requestPaint()
    onWidthChanged: requestPaint()
    onHeightChanged: requestPaint()
    onPaint: {
        const c = getContext("2d");
        c.reset();
        c.scale(width / 24, height / 24);
        c.strokeStyle = color;
        c.lineWidth = 1.6;
        c.lineCap = "round";
        c.lineJoin = "round";
        c.beginPath();
        if (name === "wave" || name === "pulse") {
            c.moveTo(2, 12);
            c.lineTo(6, 12);
            c.lineTo(9, 5);
            c.lineTo(13, 19);
            c.lineTo(17, 9);
            c.lineTo(20, 12);
            c.lineTo(22, 12);
        } else if (name === "plug") {
            c.moveTo(8, 3);
            c.lineTo(8, 8);
            c.moveTo(16, 3);
            c.lineTo(16, 8);
            c.moveTo(5, 8);
            c.lineTo(19, 8);
            c.lineTo(19, 11);
            c.quadraticCurveTo(19, 16, 12, 16);
            c.quadraticCurveTo(5, 16, 5, 11);
            c.closePath();
            c.moveTo(12, 16);
            c.lineTo(12, 21);
        } else if (name === "record") {
            c.arc(12, 12, 8, 0, Math.PI * 2);
            c.moveTo(15, 12);
            c.arc(12, 12, 3, 0, Math.PI * 2);
        } else if (name === "settings") {
            for (let i = 0; i < 3; i++) {
                let y = 6 + i * 6;
                c.moveTo(3, y);
                c.lineTo(21, y);
            }
            c.stroke();
            c.beginPath();
            c.fillStyle = Theme.sidebar;
            c.rect(7, 3, 4, 6);
            c.rect(14, 9, 4, 6);
            c.rect(6, 15, 4, 6);
            c.fill();
        } else if (name === "sidebar") {
            c.rect(3, 4, 18, 16);
            c.moveTo(9, 4);
            c.lineTo(9, 20);
        } else if (name === "chevron") {
            c.moveTo(8, 5);
            c.lineTo(15, 12);
            c.lineTo(8, 19);
        } else if (name === "minimize") {
            c.moveTo(6, 13);
            c.lineTo(18, 13);
        } else if (name === "maximize") {
            c.rect(6, 6, 12, 12);
        } else if (name === "restore") {
            c.rect(5, 8, 11, 11);
            c.moveTo(8, 8);
            c.lineTo(8, 5);
            c.lineTo(19, 5);
            c.lineTo(19, 16);
            c.lineTo(16, 16);
        } else if (name === "close") {
            c.moveTo(6, 6);
            c.lineTo(18, 18);
            c.moveTo(18, 6);
            c.lineTo(6, 18);
        } else if (name === "play") {
            c.moveTo(7, 4);
            c.lineTo(20, 12);
            c.lineTo(7, 20);
            c.closePath();
        } else if (name === "info") {
            c.arc(12, 12, 9, 0, Math.PI * 2);
            c.moveTo(12, 11);
            c.lineTo(12, 17);
            c.moveTo(12, 7);
            c.lineTo(12, 7.2);
        } else {
            c.rect(3, 3, 7, 7);
            c.rect(14, 3, 7, 7);
            c.rect(3, 14, 7, 7);
            c.rect(14, 14, 7, 7);
        }
        c.stroke();
    }
}
