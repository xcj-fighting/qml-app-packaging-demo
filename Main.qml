import QtQuick
import QtQuick.Controls

ApplicationWindow {
    width: 480
    height: 320
    visible: true

    title: "QML 应用打包示例"

    Button {
        anchors.centerIn: parent

        property int count: 0

        text: "已点击 " + count + " 次"

        onClicked: count++
    }
}