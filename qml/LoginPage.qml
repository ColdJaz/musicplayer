import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// The first page of the app. "loginController" is a C++ object that
// MainWindow makes available to this file.
Rectangle {
    id: page

    // Default look. Change these to restyle the page.
    readonly property color textColor: "#2b2b2b"
    readonly property color errorColor: "#c0392b"
    color: "#f4f1ec"

    // Colors for the fields and the button. Without these they follow the
    // computer's light or dark mode, and turn black in dark mode.
    palette.base: "white"
    palette.text: textColor
    palette.placeholderText: "#8a8a8a"
    palette.button: "#e0dbd2"
    palette.buttonText: textColor
    palette.mid: "#b8b2a7"

    // true when we remember someone, so they only need to type their password
    readonly property bool knownUser: loginController.savedUsername !== ""

    function submit() {
        loginController.login(serverField.text, usernameField.text, passwordField.text)
    }

    ColumnLayout {
        anchors.centerIn: parent
        width: 320
        spacing: 8

        Label {
            text: "Music Player"
            color: page.textColor
            font.pixelSize: 32
            font.bold: true
            Layout.alignment: Qt.AlignHCenter
        }
        Label {
            text: "Log in to enter your room"
            color: page.textColor
            Layout.alignment: Qt.AlignHCenter
            Layout.bottomMargin: 12
        }

        Label { text: "Server address"; color: page.textColor }
        TextField {
            id: serverField
            placeholderText: "https://music.example.com"
            text: loginController.savedServer
            focus: !page.knownUser
            inputMethodHints: Qt.ImhUrlCharactersOnly | Qt.ImhNoAutoUppercase
            Layout.fillWidth: true
            onAccepted: page.submit()   // Enter key
        }

        Label { text: "Username"; color: page.textColor }
        TextField {
            id: usernameField
            text: loginController.savedUsername
            inputMethodHints: Qt.ImhNoAutoUppercase | Qt.ImhNoPredictiveText
            Layout.fillWidth: true
            onAccepted: page.submit()
        }

        Label { text: "Password"; color: page.textColor }
        TextField {
            id: passwordField
            echoMode: TextInput.Password
            focus: page.knownUser
            Layout.fillWidth: true
            onAccepted: page.submit()
        }

        Label {
            text: loginController.errorMessage
            textFormat: Text.PlainText
            visible: text !== ""
            color: page.errorColor
            wrapMode: Text.WordWrap
            Layout.fillWidth: true
        }

        Button {
            text: loginController.busy ? "Logging in..." : "Log In"
            enabled: !loginController.busy   // no second click while waiting for the server
            Layout.fillWidth: true
            Layout.topMargin: 8
            onClicked: page.submit()
        }
    }

    // Don't leave the password sitting in the field after a successful login
    Connections {
        target: loginController
        function onLoggedIn() { passwordField.clear() }
        function onLoggedOut() { passwordField.forceActiveFocus() }
    }
}
