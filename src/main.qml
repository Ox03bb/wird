import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ApplicationWindow {
    id: window
    width: 420
    height: 760
    minimumWidth: 340
    minimumHeight: 580
    visible: true
    title: "وِرْد"
    color: themeColors.paper

    QtObject {
        id: themeColors
        readonly property color paper: "#f0e2b8"
        readonly property color paperLight: "#f8edca"
        readonly property color paperCard: "#fbf2d8"
        readonly property color ink: "#392716"
        readonly property color brown: "#5b3214"
        readonly property color brownSoft: "#805323"
        readonly property color gold: "#a47a32"
        readonly property color line: "#d6c18c"
        readonly property color muted: "#8b7653"
    }

    property int selectedSuraIndex: 1
    property int currentAyahIndex: 0
    property string currentPage: "ayah"
    property string searchText: ""
    property bool pendingLastAyah: false

    property var surahModel: quran.surahs
    property var ayahModel: quran.ayahs

    function selectSura(index) {
        selectedSuraIndex = index
        currentAyahIndex = 0
        currentPage = "ayah"
    }

    function moveAyah(step) {
        if (ayahModel.length === 0)
            return

        var nextIndex = currentAyahIndex + step
        if (nextIndex >= 0 && nextIndex < ayahModel.length) {
            currentAyahIndex = nextIndex
        } else if (step > 0 && selectedSuraIndex < surahModel.length) {
            selectSura(selectedSuraIndex + 1)
        } else if (step < 0 && selectedSuraIndex > 1) {
            pendingLastAyah = true
            selectedSuraIndex -= 1
            currentPage = "ayah"
        }
    }

    function toArabicNumber(value) {
        var digits = ["٠", "١", "٢", "٣", "٤", "٥", "٦", "٧", "٨", "٩"]
        return String(value).replace(/[0-9]/g, function(d) { return digits[Number(d)] })
    }

    onSelectedSuraIndexChanged: {
        if (!pendingLastAyah)
            currentAyahIndex = 0
        quran.selectedSuraIndex = selectedSuraIndex
    }

    Connections {
        target: quran
        function onAyahsChanged() {
            currentAyahIndex = pendingLastAyah ? ayahModel.length - 1 : 0
            pendingLastAyah = false
        }
    }

    header: ColumnLayout {
        spacing: 10
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.topMargin: 12
        anchors.leftMargin: 18
        anchors.rightMargin: 18

        RowLayout {
            Layout.fillWidth: true
            Layout.topMargin: 10
            Layout.bottomMargin: 1
            spacing: 8

            Rectangle {
                radius: 22
                color: themeColors.paperLight
                border.color: themeColors.line
                Layout.preferredWidth: 112
                Layout.preferredHeight: 38
                Row {
                    anchors.centerIn: parent
                    spacing: 7
                    Text { text: "♨"; color: themeColors.gold; font.pixelSize: 17 }
                    Text { text: "12 يوماً"; color: themeColors.ink; font.pixelSize: 13; font.bold: true }
                }
            }
            Item { Layout.fillWidth: true }
            Text {
                text: "وِرْد"
                color: themeColors.brown
                font.family: "Noto Naskh Arabic"
                font.pixelSize: 29
                font.bold: true
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 44
            radius: 24
            color: themeColors.paperLight
            border.color: "#eadbb4"
            RowLayout {
                anchors.fill: parent
                anchors.margins: 4
                spacing: 3
                Repeater {
                    model: [ {label: "السور", page: "suras"},
                             {label: "الآية", page: "ayah"},
                             {label: "الإحصائيات", page: "stats"} ]
                    delegate: Rectangle {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        radius: 17
                        color: window.currentPage === modelData.page ? themeColors.brown : "transparent"
                        Text {
                            anchors.centerIn: parent
                            text: modelData.label
                            color: window.currentPage === modelData.page ? themeColors.paperLight : themeColors.muted
                            font.family: "Noto Naskh Arabic"
                            font.pixelSize: 14
                            font.bold: true
                        }
                        MouseArea {
                            anchors.fill: parent
                            onClicked: window.currentPage = modelData.page
                        }
                    }
                }
            }
        }
    }

    footer: Item {
        implicitHeight: window.currentPage === "ayah" ? 78 : 12
        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 18
            anchors.rightMargin: 18
            anchors.topMargin: 4
            anchors.bottomMargin: 14
            visible: window.currentPage === "ayah"
            spacing: 12

            Button {
                Layout.fillWidth: true
                Layout.fillHeight: true
                text: "←   التالية"
                font.family: "Noto Naskh Arabic"
                font.pixelSize: 15
                font.bold: true
                onClicked: window.moveAyah(1)
                background: Rectangle { radius: 16; color: themeColors.brown }
                contentItem: Text {
                    text: parent.text
                    color: themeColors.paperLight
                    font: parent.font
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
            }
            Button {
                Layout.fillWidth: true
                Layout.fillHeight: true
                text: "السابقة   →"
                font.family: "Noto Naskh Arabic"
                font.pixelSize: 15
                font.bold: true
                onClicked: window.moveAyah(-1)
                background: Rectangle { radius: 16; color: themeColors.paperLight; border.color: themeColors.line }
                contentItem: Text {
                    text: parent.text
                    color: themeColors.ink
                    font: parent.font
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
            }
        }
    }

    StackLayout {
        anchors.fill: parent
        anchors.bottomMargin: window.currentPage === "ayah" ? 82 : 12
        currentIndex: window.currentPage === "ayah" ? 0 : window.currentPage === "suras" ? 1 : 2

        // Reading view
        Item {
            ColumnLayout {
                anchors.fill: parent
                anchors.leftMargin: 18
                anchors.rightMargin: 18
                spacing: 12

                RowLayout {
                    Layout.fillWidth: true
                    Layout.topMargin: 3
                    spacing: 10
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 1
                        Text {
                            Layout.fillWidth: true
                            text: "سورة " + (surahModel.length > 0 && surahModel[window.selectedSuraIndex - 1] ? surahModel[window.selectedSuraIndex - 1].suraName : "...")
                            color: themeColors.ink
                            font.family: "Noto Naskh Arabic"
                            font.pixelSize: 22
                            font.bold: true
                            horizontalAlignment: Text.AlignHCenter
                        }
                        Text {
                            Layout.fillWidth: true
                            text: "الآية " + (ayahModel.length > 0 && ayahModel[window.currentAyahIndex] ? window.toArabicNumber(ayahModel[window.currentAyahIndex].ayahIndex) : "—") + " من " + window.toArabicNumber(ayahModel.length)
                            color: themeColors.muted
                            font.family: "Noto Naskh Arabic"
                            font.pixelSize: 13
                            horizontalAlignment: Text.AlignHCenter
                        }
                    }
                    Rectangle {
                        Layout.preferredWidth: 46
                        Layout.preferredHeight: 40
                        radius: 13
                        color: themeColors.paperLight
                        border.color: themeColors.line
                        Text { anchors.centerIn: parent; text: "→"; color: themeColors.ink; font.pixelSize: 20 }
                        MouseArea { anchors.fill: parent; onClicked: window.currentPage = "suras" }
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 3
                    radius: 2
                    color: themeColors.line
                    Rectangle {
                        width: parent.width * (ayahModel.length > 0 ? (window.currentAyahIndex + 1) / ayahModel.length : 0)
                        height: parent.height
                        radius: 2
                        color: themeColors.brownSoft
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.minimumHeight: 240
                    radius: 22
                    color: themeColors.paperCard
                    border.color: themeColors.line
                    border.width: 1

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 22
                        spacing: 12

                        Text {
                            Layout.fillWidth: true
                            visible: ayahModel.length > 0 && window.currentAyahIndex === 0 && ayahModel[0] && ayahModel[0].bismillah !== ""
                            text: visible ? ayahModel[0].bismillah : ""
                            color: themeColors.brownSoft
                            font.family: "Noto Naskh Arabic"
                            font.pixelSize: 20
                            horizontalAlignment: Text.AlignHCenter
                            wrapMode: Text.WordWrap
                        }
                        Item { Layout.fillHeight: true }
                        Text {
                            id: ayahText
                            Layout.fillWidth: true
                            text: quran.error.length > 0 ? "تعذّر تحميل القرآن: " + quran.error : (ayahModel.length > 0 && ayahModel[window.currentAyahIndex] ? ayahModel[window.currentAyahIndex].ayahText : "لا توجد آيات متاحة لهذه السورة.")
                            color: themeColors.ink
                            font.family: "Noto Naskh Arabic"
                            font.pixelSize: 29
                            lineHeight: 1.55
                            wrapMode: Text.WordWrap
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                            textFormat: Text.PlainText
                        }
                        Item { Layout.fillHeight: true }
                        Rectangle {
                            Layout.alignment: Qt.AlignHCenter
                            width: 54
                            height: 40
                            color: "transparent"
                            Text {
                                anchors.centerIn: parent
                                text: ayahModel.length > 0 && ayahModel[window.currentAyahIndex] ? window.toArabicNumber(ayahModel[window.currentAyahIndex].ayahIndex) : ""
                                color: themeColors.brownSoft
                                font.family: "Noto Naskh Arabic"
                                font.pixelSize: 19
                                font.bold: true
                            }
                            Rectangle { anchors.centerIn: parent; width: 43; height: 28; color: "transparent"; border.color: themeColors.gold; border.width: 1; rotation: 45 }
                            Rectangle { anchors.centerIn: parent; width: 43; height: 28; color: "transparent"; border.color: themeColors.gold; border.width: 1; rotation: -45 }
                        }
                    }
                }
            }
        }

        // Surah browser
        Item {
            ColumnLayout {
                anchors.fill: parent
                anchors.leftMargin: 18
                anchors.rightMargin: 18
                spacing: 10
                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 54
                    radius: 15
                    color: themeColors.paperLight
                    border.color: themeColors.line
                    TextField {
                        anchors.fill: parent
                        anchors.margins: 8
                        placeholderText: "ابحث عن سورة بالاسم أو الرقم"
                        placeholderTextColor: themeColors.muted
                        horizontalAlignment: Text.AlignRight
                        color: themeColors.ink
                        font.family: "Noto Naskh Arabic"
                        font.pixelSize: 14
                        background: Item {}
                        onTextChanged: window.searchText = text
                    }
                }
                ListView {
                    id: surahList
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    spacing: 2
                    model: surahModel
                    delegate: Item {
                        width: surahList.width
                        height: visible ? 76 : 0
                        visible: window.searchText.trim() === "" || modelData.suraName.indexOf(window.searchText.trim()) >= 0 || String(modelData.suraIndex) === window.searchText.trim()
                        Rectangle {
                            anchors.fill: parent
                            color: "transparent"
                            RowLayout {
                                anchors.fill: parent
                                anchors.leftMargin: 8
                                anchors.rightMargin: 8
                                spacing: 12
                                Rectangle {
                                    Layout.preferredWidth: 42
                                    Layout.preferredHeight: 42
                                    color: "transparent"
                                    Text { anchors.centerIn: parent; text: window.toArabicNumber(modelData.suraIndex); color: themeColors.brown; font.pixelSize: 16; font.bold: true }
                                    Rectangle { anchors.centerIn: parent; width: 31; height: 23; color: "transparent"; border.color: themeColors.gold; rotation: 45 }
                                    Rectangle { anchors.centerIn: parent; width: 31; height: 23; color: "transparent"; border.color: themeColors.gold; rotation: -45 }
                                }
                                ColumnLayout {
                                    Layout.fillWidth: true
                                    spacing: 2
                                    Text { text: modelData.suraName; color: themeColors.ink; font.family: "Noto Naskh Arabic"; font.pixelSize: 19; font.bold: true; Layout.alignment: Qt.AlignRight }
                                    Text { text: "سورة رقم " + window.toArabicNumber(modelData.suraIndex); color: themeColors.muted; font.family: "Noto Naskh Arabic"; font.pixelSize: 12; Layout.alignment: Qt.AlignRight }
                                }
                                Text { text: "٪٠"; color: themeColors.brownSoft; font.pixelSize: 12 }
                            }
                            Rectangle { anchors.bottom: parent.bottom; anchors.left: parent.left; anchors.right: parent.right; height: 1; color: themeColors.line }
                            MouseArea { anchors.fill: parent; onClicked: window.selectSura(Number(modelData.suraIndex)) }
                        }
                    }
                }
            }
        }

        // A lightweight placeholder for the statistics tab
        Item {
            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 20
                spacing: 16
                Text { text: "إحصائيات القراءة"; color: themeColors.ink; font.family: "Noto Naskh Arabic"; font.pixelSize: 24; font.bold: true; Layout.alignment: Qt.AlignRight }
                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 130
                    radius: 20
                    color: themeColors.paperLight
                    border.color: themeColors.line
                    Column {
                        anchors.centerIn: parent
                        spacing: 8
                        Text { text: "تقدّم الختمة"; color: themeColors.ink; font.family: "Noto Naskh Arabic"; font.pixelSize: 18; anchors.horizontalCenter: parent.horizontalCenter }
                        Text { text: "٠٪"; color: themeColors.brown; font.pixelSize: 30; font.bold: true; anchors.horizontalCenter: parent.horizontalCenter }
                    }
                }
                Text { text: "ستظهر إحصائيات القراءة هنا لاحقاً."; color: themeColors.muted; font.family: "Noto Naskh Arabic"; font.pixelSize: 14; Layout.alignment: Qt.AlignRight }
                Item { Layout.fillHeight: true }
            }
        }
    }
}
