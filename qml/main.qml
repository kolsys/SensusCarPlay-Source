import QtQuick 2.0
import "actions.js" as Action

Item {
    id: root
    width: 768; height: 1024
    property int placeX: 0
    property int placeY: 0
    property int placeWidth: 0
    property int placeHeight: 0
    property int banner: 0
    property int full: 0
    property int resizeEnabled: 0
    property int tileVideo: 0
    property int touchWide: 748                          // what the right edge of the picture is for the phone
    property int videoWidth: 0
    property int videoHeight: 0
    property int videoY: 0
    // The radio keeps the touches in the upper part of the open tile (banner), but its own titles are only 66 high. Ours is too, and
    // what is below it begins 6 lines later: so much higher than the part that can be touched. Buttons stay in that part.
    property string version: "2.0.21 beta"
    property int activePane: 0
    property int nativeHost: 0
    property int running: 0
    property int ms: 0
    property int step: 0
    property int problem: 0
    property int wall: 0
    property int shownToPhone: 0
    property int phone: 0
    property int asked: 0
    property int joined: 0
    property int paired: 0
    property int verified: 0
    property int chip: 0
    property int session: 0
    property int offers: 0
    property int live: 0
    property int mainPictures: 0
    property int mainWidth: 0
    property int mainHeight: 0
    property int mapPictures: 0
    property int mapWidth: 0
    property int mapHeight: 0
    property int exported: 0
    property int now: 0
    property int playing: 0
    property int mainError: 0
    property int mapDecoder: 0
    property int mapDrawn: 0
    property int mapDisplay: 0
    property int soundKind: 0
    property int sounded: 0
    property int soundError: 0
    property int wiped: 0
    property int sure: 0
    // Copying the radio's libraries: 1 it goes on, 2 done, 3 no stick, 4 failed
    property int libraries: 0
    property int libraryDone: 0
    property int libraryCount: 0
    property int libraryKept: 0
    property int libraryCopying: 0
    property string libraryGuide: libraries===1 ? (libraryCopying ? "Copying to the USB stick" : "Reading the radio programs")+(libraryCount ? ": "+libraryDone+" of "+libraryCount : "")+". Keep the stick in and this screen open." :
        libraries===2 ? "Saved "+libraryKept+" of "+libraryCount+" files. You can remove the USB stick." :
        libraries===3 ? "No USB stick found. Plug one in and tap again." : "The radio programs could not be copied. The report on the USB stick says why."
    // CarPlay without a cable: 1 it works, 2 it is over, 3 it broke off. How far it came over Bluetooth;
    // the car's hotspot: 1 ready, 2 not told, 3 it does not go on; knocks: 1 our answer is lost, 2 the phone got through;
    // far: 1 a guest of the hotspot answers the radio, 2 the iPhone was found there, 4 it agreed to connect
    property int blue: 0
    property int blueStep: 0
    property int blueError: 0
    property int hotspot: 0
    property int knocks: 0
    property int far: 0
    property string blueGuide: "Wireless test: "+(blue===1 ?
        (now ? (mainPictures ? "it works, CarPlay runs without a cable." : "the iPhone is connected, waiting for the picture.") : live ? "the iPhone disconnected. It may come again." : joined ? "the iPhone has reached us over Wi-Fi. Unlock it and allow CarPlay." :
         blueStep<2 ? "starting." : blueStep===2 ? "on the iPhone turn Bluetooth off and on. If nothing happens in a minute, remove the car there and pair it again." :
         blueStep<7 ? "the iPhone is talking to us. Please wait." :
         blueStep===7 ? (hotspot===2 || hotspot===3 ? "please open the car’s Wi-Fi hotspot settings and turn the hotspot on." : "the iPhone wants the Wi-Fi, getting the car’s hotspot ready.") :
         far>=4 ? "the iPhone agreed to connect. Unlock it and wait." : far>=2 ? "the iPhone was found on the hotspot, asking it to connect." : "check that the iPhone is on the car’s hotspot, then wait.") :
        (mainPictures ? "success, CarPlay ran without a cable." : live ? "the iPhone connected, but no picture came." : joined ? "the iPhone reached us over Wi-Fi, but did not finish." :
         blue===3 ? "it stopped unexpectedly." :
         blueStep<2 ? "the car did not let us in, error "+blueError+"." : blueStep===2 ? "the iPhone did not come." :
         blueStep<5 ? "the iPhone came, but did not accept us." : blueStep===5 ? "the iPhone accepted us, but not the signature." :
         blueStep===6 ? "the iPhone accepted us, but did not ask for CarPlay." : blueStep===7 ? "the car did not give us its hotspot." :
         knocks===1 ? "the iPhone called us over Wi-Fi, but our answer did not get back." : far>=4 ? "the iPhone agreed to connect, but did not reach us." : far>=2 ? "the iPhone was found on the hotspot, but did not agree to connect." : far===1 ? "a device on the hotspot answered, but no iPhone with CarPlay." : "nothing on the hotspot answered the radio.")+(exported===1 ? " The report is on the USB stick." : " Save the report to a USB stick (Settings, Test)."))
    // The wireless test, line by line: lineCount goes up when another one is there. line: what <<24 | a number (bluetooth.cpp, lever.h, watch.h)
    // CarPlay without a cable for the driver: what is done now and what to do. Each single step is in the report, and on the screen of the test
    property int wireless: 0                             // the switch in the settings
    property int details: 0                              // the test was started, not Connect
    property int stage: 0                                // steps.h
    property int lineUp: 0
    property int pairAgain: 0
    property int calls: 0                                // the car calls an iPhone that has been here before
    property int waited: 0                               // seconds in this stage
    property int trouble: 0                              // a line of the test that the driver has to hear of
    property bool air: !!blue && !details
    property bool ready: !!wireless && !blue && running!==1
    onStageChanged: waited=0
    Timer { running: blue===1; repeat: true; interval: 1000; onTriggered: waited+=1 }
    property var airSays: blue===1 ?
        (stopping ? ["Disconnecting", "The car gets its internet back. This takes a few seconds."] :
         now ? (mainError ? ["Display unavailable", "The iPhone is connected, but its picture cannot be shown. Tap Disconnect and try again."] : ["Connected", "CarPlay runs without a cable."]) :
         trouble===41 || trouble===45 ? ["Check the car’s internet", "Someone changed the source of the car’s internet. Tap Cancel, set it to the SIM card and connect again."] :
         live ? ["Disconnected", "The iPhone may come back by itself. If not, tap Disconnect and connect again."] :
         joined ? ["Almost there", "Unlock the iPhone and allow CarPlay if it asks."] :
         !stage ? (hotspot>1 ? ["Turn on the hotspot", "Open the car’s Wi-Fi hotspot settings and turn the hotspot on."] : ["Getting ready", "This takes a few seconds."]) :
         stage<3 ? ["Preparing the hotspot", "The iPhone leaves the car’s Wi-Fi for a moment and comes back by itself."] :
         stage===3 ? ["Restart the iPhone’s Wi-Fi", "On the iPhone open Settings > Wi-Fi. Turn it off, wait 5 seconds and turn it on. Then tap the button below."] :
         stage===4 && !lineUp ? (pairAgain ? ["Pair the iPhone again", "The iPhone did not answer. On it open Settings > Bluetooth, choose the car’s details and Forget This Device. Then pair it with the car again."] :
             calls ? ["Looking for your iPhone", "The car calls it by itself. Keep Bluetooth and Wi-Fi on. If nothing happens, tap the car in the iPhone’s Bluetooth settings."] :
             ["Connect the iPhone", "On the iPhone open Settings > Bluetooth and tap the car. If it is connected already, disconnect it and tap it again."]) :
         waited>60 ? ["Still connecting", "Check that the iPhone is on the car’s Wi-Fi hotspot, and unlock it."] : ["iPhone found", "Connecting now. Keep the iPhone unlocked with Wi-Fi on."]) :
        stopping || mainPictures ? ["Disconnected", "Tap Connect to use CarPlay again."] :
        blue===3 ? ["Connection failed", "The app stopped unexpectedly. Tap Try again."] :
        blueStep<2 ? ["Connection failed", "Bluetooth in the car did not start. Try again, or restart the radio."] :
        blueStep===2 ? ["Pair the iPhone again", "The iPhone did not answer. Forget the car in its Bluetooth settings, pair it again and tap Try again."] :
        ["Connection failed", "The iPhone did not finish connecting. Check that its Wi-Fi is on and it uses the car’s hotspot. Then tap Try again."]
    // Name and whether it is done. The first one that is not is what goes on now
    property var airSteps: [["Car hotspot", stage>3], ["iPhone on Bluetooth", !!lineUp || stage===5 || !!joined], ["iPhone on Wi-Fi", !!joined], ["CarPlay", !!now]]
    property int airNow: { for(var i=0;i<4;i++) if(!airSteps[i][1]) return i; return 4 }
    property int lineAt: 0
    property int line: 0
    property int lineCount: 0
    property int testSeconds: 0
    property int stopping: 0
    property int asksWifi: 0                             // the driver is to switch the phone's Wi-Fi off and on, and to say so
    property int lineShut: 0
    property bool terminal: big && !!blue && !!details && lineCount>0 && !lineShut
    function clock(s) { return Math.floor(s/60)+":"+(s%60<10 ? "0" : "")+s%60 }
    function way(v) { return ["none","the radio","the car's Wi-Fi","the SIM card"][v&3] }
    // text, and its colour: 0 plain, 1 good, 2 bad, 3 the car's own words
    function sentence(what,v) {
        var about=v>>8&255, data=v&255;
        var subject=about===8 ? "internet through "+way(data) : (about===15 ? "internet source" : about===16 ? "Bluetooth internet" : "USB internet")+", value "+data;
        switch(what) {
        case 1: return ["Test started",0];
        case 2: return [["Starting Bluetooth","Bluetooth is starting","Waiting for the iPhone","iPhone is connected over Bluetooth","iPhone accepted us","iPhone accepted us","Signature accepted","iPhone wants the Wi-Fi","iPhone has the hotspot's name","iPhone is told to connect"][Math.min(v,9)],v>2 ? 1 : 0];
        case 4: return ["The car's hotspot is ready",1];
        case 5: return v ? ["Car internet is switched to Bluetooth for this test",0] : ["The internet source could not be changed",2];
        case 6: return ["Radio has a way to the hotspot",1];
        case 7: return v ? ["Hotspot answers the radio",1] : ["Hotspot does not answer the radio",2];
        case 8: return ["iPhone is told: come to 10.77.55.1, try "+v,0];
        case 9: return ["Nobody has come yet, trying the second way",0];
        case 10: return v ? ["Module is told: internet over Bluetooth works",1] : ["The module could not be told about Bluetooth",2];
        case 11: return v ? ["Module is told: internet over Bluetooth is over",0] : ["The module could not be told that it is over",2];
        case 12: return ["SOMEBODY REACHED THE RADIO OVER WI-FI",1];
        case 13: return ["Bringing the car's internet back, please wait",0];
        case 14: return v ? ["The car's internet is back",1] : ["The car's internet is NOT back. Restart the radio",2];
        case 15: return ["This car is set up differently, nothing was changed",2];
        case 16: return ["Test finished",1];
        case 20: return ["Module asks: "+subject,3];
        case 21: return ["Radio answers: "+subject,3];
        case 22: return ["Radio refuses: "+(about===8 ? "to be the way for the internet" : subject),3];
        case 23: return ["The talk with the module cannot be read",2];
        case 26: return ["THE WAY IS OPEN: the module sends guests to the radio",1];
        case 27: return ["The way is closed again",2];
        case 28: return v ? ["IPHONE TALKS TO THE RADIO: "+["","pairing","checking the pairing","proof of the chip","asks about the car","sets up CarPlay","CarPlay starts","another question"][v&7],1] : ["Somebody asks who we are (the Mac does this too)",3];
        case 29: return ["NOW set the car's internet to Bluetooth, on the car's screen",3];
        case 30: return v ? ["Radio has the address 10.77.55.1",1] : ["The radio does not take the address",2];
        case 31: return v ? ["Radio is on the iPhone's Bluetooth internet",1] : ["No internet over Bluetooth right now",0];
        case 32: return v ? ["iPhone opened its CarPlay line over Bluetooth",1] : ["iPhone closed its CarPlay line over Bluetooth",2];
        case 33: return ["Waiting until the car's internet over Bluetooth is up",3];
        case 34: return ["NOW disconnect the iPhone from Bluetooth and connect it again",3];
        case 35: case 36: case 37: case 38: return ["Radio's address: "+[10,172,192,198][what-35]+"."+(v>>16)+"."+about+"."+data+(what===35 ? " (this one is for the iPhone)" : what===36 ? " (given by the iPhone)" : what===38 ? " (inside the car)" : ""),3];
        case 39: return ["The way is open, waiting for the internet over Bluetooth",0];
        case 40: return ["Ready: the iPhone has to find the radio in the hotspot, the Mac announces it",3];
        case 41: return ["SET THE CAR'S INTERNET BACK TO ITS SIM CARD, then start the test again",2];
        case 42: return ["iPhone has the hotspot's name, 12 seconds for it to join",0];
        case 43: return ["The module has not opened the way yet",2];
        case 44: return ["NOW, on the iPhone: Settings > Bluetooth, tap the car. There is no need to forget it",3];
        case 45: return ["The car's internet was changed: CarPlay without a cable needs it on Bluetooth. Press Stop test",2];
        case 46: return ["The car calls the paired iPhone over Bluetooth, call "+v+". Keep it unlocked",0];
        case 48: return ["The hotspot does not go off by itself. ON THE IPHONE: Settings > Wi-Fi, turn it OFF, wait 5 seconds, turn it ON. Then press the button below",3];
        case 49: return ["Thank you. The iPhone gets 12 seconds to join the hotspot",0];
        case 50: return ["The hotspot is switched off and on, so that the iPhone joins it anew",0];
        case 51: return ["The hotspot is on again, the iPhone should join it by itself",1];
        case 25: return ["Told: "+subject,3];
        case 24: return ["Listening to the radio and the module",0];
        }
        return ["Event "+what+", "+v,0];
    }
    property var lines: []
    onLineCountChanged: {
        if(!lineCount) { lines=[]; stopping=0; lineShut=0; trouble=0; return }
        var s=sentence(line>>24&127,line&0xffffff);
        if((line>>24&127)===41 || (line>>24&127)===45) trouble=line>>24&127;
        lines=lines.concat([[clock(lineAt),s[0],s[1]]]);
        log.positionViewAtEnd();
    }
    Timer { running: !!sure; interval: 5000; onTriggered: sure=0 }
    onRunningChanged: sure=0
    signal wantsFullScreen()
    signal probe(int what)
    property bool over: running>1
    property string guide: running===4 ? "The receiver did not start." :
        running===3 ? "The receiver stopped unexpectedly. Save the report to a USB stick (Settings, Test)." :
        running===2 ? (problem ? "The receiver could not begin." : live ? "Disconnected." : joined ? "The iPhone joined but did not finish connecting." : phone ? "The iPhone was found but did not connect." : "The car did not see the iPhone.")+(exported===1 ? " The report is on the USB stick." : " Save the report to a USB stick (Settings, Test).") :
        running===1 ? (step<2 ? "Preparing the receiver. Do not plug in the iPhone yet." :
                       now ? (mainError ? "iPhone connected, but the centre picture does not work. Stop and save the report (Settings, Test)." : soundError ? "iPhone connected, but the car's sound output does not work. Trying again." : "iPhone connected.") :
                       live ? "The iPhone disconnected. Plug it in again or stop the receiver." :
                       joined ? "The iPhone is connecting. Unlock it and allow CarPlay." :
                       phone ? "Calling the iPhone. Unlock it and allow CarPlay." :
                               "Now unlock the iPhone and plug it in with a cable.") :
        "Unplug the iPhone, then tap Connect."
    // 0 waiting, 1 good, 2 bad
    function none(text) { return over ? text : "waiting" }
    function row(name,good,bad,yes,no) { return [name, good ? yes : bad ? no : none("not reached"), good ? 1 : bad ? 2 : 0] }
    property var rows: [
        row("Car firewall", wall===1, wall, "open", "error "+(wall&65535)),
        row("Our receiver", shownToPhone===1, shownToPhone || problem, "announced", "error "+(problem || (shownToPhone&65535))),
        row("iPhone", asked>=200 && asked<300, asked, "accepted the call", asked===1 ? "no answer" : "refused: "+asked),
        row("Connection to us", joined, false, "yes", ""),
        row("Pairing", verified===1, verified===2 || paired===2, "done", "rejected"),
        row("Apple authorisation", chip>0 && chip<65536, chip>=65536, "signed", "chip did not sign"),
        row("Sound", sounded, false, soundKind===1 ? "music" : soundKind===2 ? "speech" : "received", ""),
        row("Centre picture", mainPictures && !mainError, mainError, mainWidth+" × "+mainHeight+"   •   "+mainPictures, "error "+mainError),
        row("Driver display map", mapDrawn && !mapDecoder && !mapDisplay, mapDecoder || mapDisplay, "drawn   •   "+mapDrawn, mapDisplay ? "display error "+mapDisplay : "decoder error "+(mapDecoder&65535))
    ]
    // What the driver display shows of the phone's map (cluster.h)
    property int mapView: 0
    property int mapSide: 0
    property int mapEta: 1
    property int mapSize: 0
    property int mapZoom: 5
    property int mapSong: 0
    property int theme: 0                                 // CarPlay: auto, light, dark
    property int autoStart: 0
    property int oldMusic: 0                             // music goes the way it did before 1.0.7
    property int hudGuidance: 0                          // the iPhone's turns go to the driver display and the windshield (under.h)
    property int autoFailed: 0                           // 1 it could not be changed, 2 it went off by itself
    property bool big: !!full || !nativeHost
    property int page: 0                                 // 0 the first screen, 1 settings, 2 test, 3 driver display
    property bool settings: big && page>0
    onSettingsChanged: {
        if(settings) finger.lift()
        root.probe(settings ? Action.ShowSettings : Action.HideSettings)
    }
    onNowChanged: page=0
    onFullChanged: if(!full && now) page=0
    onActivePaneChanged: if(!activePane && now) page=0
    property int hud: 0                                  // the test of the turn arrows runs
    property string words: hud && running===1 ? "HUD test: stay parked and look at the driver display and the windshield. It ends by itself after about a minute." : libraries && running!==1 && blue!==1 ? libraryGuide : air ? airSays[1] : blue ? blueGuide : ready ? "Keep Bluetooth and Wi-Fi on in the iPhone, then tap Connect. No cable is needed." : guide
    // Keep graphics static and use the system font on the head unit.
    property color surface: "#1c1c1e"
    property color secondary: "#b1b1ba"
    property color accent: "#64b2ff"
    property color warning: "#ffb340"
    property color positive: "#42df80"
    property bool failed: libraries>=3 || !!mainError || (air ? blue===3 || !!trouble || !!pairAgain || (blue===2 && !stopping && !mainPictures) :
                          !ready && (running===3 || running===4 || (running===2 && !live) || blue===3))
    property string headline: libraries && running!==1 && blue!==1 ?
                                  ["", "Saving files", "Files saved", "USB drive needed", "Copy failed"][libraries] :
                              air ? airSays[0] : ready ? "Connect wirelessly" :
                              blue ? (blue===1 ? "Wireless test" : "Test complete") :
                              running===1 ? (step<2 ? "Getting ready" :
                                  now ? (mainError ? "Display unavailable" : "Connected") :
                                  live ? "Disconnected" : joined || phone ? "Connecting" : "Plug in your iPhone") :
                              failed ? "Connection failed" : running ? "Disconnected" : "Connect your iPhone"
    property string actionText: running===1 ? "Stop" : running ? "Reconnect" : "Connect"
    property bool canConnect: libraries!==1 && exported!==4 && blue!==1 && (running!==1 || step>1)

    // The radio owns this part of the tile. All controls stay below it.
    Rectangle {
        objectName: "header"
        visible: !!activePane && banner>0
        // All of the part where the touches are the radio's. Icon and words stand in line with those of the radio's tiles above
        x: placeX; y: placeY-banner; width: placeWidth; height: Math.max(0,banner-6)
        color: "#17171d"; clip: true
        Rectangle { objectName: "logoField"; width: 160; height: parent.height; color: "#2a2c34" }
        Image { objectName: "logo"; x: 80-width/2; anchors.verticalCenter: parent.verticalCenter; width: Math.min(106,parent.height-8); height: width; smooth: true; source: "logo.png" }
        Text {
            objectName: "headerText"
            x: 172; anchors.verticalCenter: parent.verticalCenter
            font.pixelSize: 40; color: "white"; text: "SensusCarPlay"
        }
    }
    Rectangle {
        id: pane
        visible: activePane || !nativeHost
        x: placeX; y: placeY
        width: placeWidth || root.width; height: placeHeight || root.height
        color: !big && banner && !tileVideo ? "#17171d" : "#09090b"; radius: !big && banner ? 26 : 0; clip: true
        Item {
            visible: big
            width: parent.width; height: 100
            Image { visible: !settings; x: 22; y: 10; width: 80; height: 80; source: "logo.png" }
            Text {
                x: settings ? 36 : 104; anchors.verticalCenter: parent.verticalCenter
                font.pixelSize: settings ? 40 : 30; font.bold: true; color: "white"
                text: settings ? "Settings" : "SensusCarPlay"
            }
            Item {
                objectName: "gear"
                visible: !now || !!mainError || page>0
                width: 178; height: parent.height; anchors.right: parent.right
                Text {
                    anchors.right: parent.right; anchors.rightMargin: 36; anchors.verticalCenter: parent.verticalCenter
                    font.pixelSize: 28; font.bold: settings; color: gearTap.pressed ? "white" : accent
                    text: settings ? "Done" : "Settings"
                }
                MouseArea { id: gearTap; anchors.fill: parent; onClicked: page=page ? 0 : 1 }
            }
        }
        Column {
            visible: !big && !tileVideo
            anchors.centerIn: parent; width: parent.width-72; spacing: pane.height>440 ? 18 : 22
            Image { visible: pane.height>440; anchors.horizontalCenter: parent.horizontalCenter; height: 150; width: Math.round(150*sourceSize.width/sourceSize.height); smooth: true; source: "devices.png" }
            Text {
                visible: pane.height>300
                width: parent.width; horizontalAlignment: Text.AlignHCenter; font.pixelSize: pane.height>440 ? 40 : 36
                font.bold: true; color: "white"; text: banner ? headline : "SensusCarPlay"
            }
            Text {
                objectName: "tileWords"
                width: parent.width; horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap; maximumLineCount: 3; elide: Text.ElideRight
                font.pixelSize: pane.height>440 ? 28 : 26; color: failed ? warning : secondary
                text: banner && now && !mainError && !blue ? "Open CarPlay on the centre display." :
                      running || blue || libraries ? words : "Open full screen to get started."
            }
            Rectangle {
                objectName: "wide"
                anchors.horizontalCenter: parent.horizontalCenter
                width: 352; height: 86; radius: 43; color: larger.pressed ? "#0055b7" : "#076bdf"
                Text { objectName: "wideText"; anchors.centerIn: parent; font.pixelSize: 29; font.bold: true; color: "white"; text: "Full screen" }
            }
        }
        Item {
            visible: big && page===0
            anchors.fill: parent
            Image {
                id: illustration; visible: !air || blue!==1
                anchors.horizontalCenter: parent.horizontalCenter
                // Leave room for multiline diagnostics without moving the button.
                y: Math.min(Math.round(parent.height*0.19), connectButton.y-illustration.height-heading.height-instructions.height-84)
                source: "devices.png"
            }
            Text {
                id: heading
                anchors.horizontalCenter: parent.horizontalCenter; y: air && blue===1 ? 140 : illustration.y+illustration.height+42
                color: "white"; font.pixelSize: 46; font.bold: true; text: headline
            }
            Text {
                id: instructions; objectName: "words"
                anchors.horizontalCenter: parent.horizontalCenter; y: heading.y+heading.height+14
                width: parent.width-88; horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap; font.pixelSize: 27
                color: failed ? warning : secondary; text: words
            }
            Rectangle {
                objectName: "airSteps"; visible: air && blue===1 && !asksWifi && !stopping
                x: 64; y: 366; width: parent.width-128; height: 222; radius: 24; color: surface
                Repeater {
                    model: 4
                    Item {
                        x: 28; y: 11+index*50; width: parent.width-56; height: 50
                        Rectangle { width: parent.width; height: 1; visible: index>0; color: "#35353a" }
                        Rectangle {
                            anchors.verticalCenter: parent.verticalCenter; width: 18; height: 18; radius: 9
                            color: airSteps[index][1] ? positive : "transparent"; border.width: airSteps[index][1] ? 0 : 3; border.color: index===airNow ? accent : "#5b5b63"
                        }
                        Text { x: 40; anchors.verticalCenter: parent.verticalCenter; font.pixelSize: 25; font.bold: index===airNow; color: index>airNow && !airSteps[index][1] ? secondary : "white"; text: airSteps[index][0] }
                        Text {
                            anchors.right: parent.right; anchors.verticalCenter: parent.verticalCenter; font.pixelSize: 22
                            color: airSteps[index][1] ? positive : accent; text: airSteps[index][1] ? "Ready" : index===airNow ? "In progress" : ""
                        }
                    }
                }
            }
            Rectangle {
                objectName: "airWifi"; visible: air && blue===1 && !stopping && !!asksWifi
                x: 64; y: 450; width: parent.width-128; height: 96; radius: 48; color: airWifiTap.pressed ? "#0055b7" : "#076bdf"
                Text { anchors.centerIn: parent; font.pixelSize: 32; font.bold: true; color: "white"; text: "iPhone Wi-Fi is on again" }
                MouseArea { id: airWifiTap; anchors.fill: parent; onClicked: { asksWifi=0; root.probe(Action.PhoneWifiOn) } }
            }
            Rectangle {
                id: connectButton; objectName: "connect"
                property bool red: running===1 || (air && blue===1)
                anchors.horizontalCenter: parent.horizontalCenter; anchors.bottom: parent.bottom; anchors.bottomMargin: 102
                width: parent.width-128; height: 96; radius: 48
                color: !start.enabled ? surface : connectButton.red ? (start.pressed ? "#652527" : "#3e1a1e") :
                       start.pressed ? "#0055b7" : "#076bdf"
                Text {
                    anchors.centerIn: parent; font.pixelSize: 32; font.bold: true
                    color: !start.enabled ? secondary : connectButton.red ? "#ff7572" : "white"
                    text: air ? (blue===1 ? (stopping ? "Please wait…" : now || live ? "Disconnect" : "Cancel") : stopping || mainPictures ? "Connect" : "Try again") : ready ? "Connect" : actionText
                }
                MouseArea {
                    id: start
                    anchors.fill: parent; enabled: air && blue===1 ? !stopping : canConnect
                    onClicked: {
                        libraries=0;
                        if(air && blue===1) { stopping=1; root.probe(Action.WirelessTest); return }
                        details=0; stopping=0; root.probe(running===1 ? Action.Stop : Action.Connect)
                    }
                }
            }
            Row {
                anchors.horizontalCenter: parent.horizontalCenter; anchors.bottom: parent.bottom; anchors.bottomMargin: 34
                spacing: 12
                Rectangle {
                    anchors.verticalCenter: parent.verticalCenter; width: 14; height: 14; radius: 7
                    color: now ? positive : running===1 || blue===1 ? accent : "#85858f"
                }
                Text {
                    font.pixelSize: 22; color: secondary
                    text: (blue===1 || ready || air ? "Wireless" : "USB") + (now ? " connected" : running===1 || blue===1 ? " active" : " idle") +
                          (autoStart ? "   •   Auto-start on" : "")
                }
            }
        }
        Rectangle {
            visible: settings
            x: 32; y: 102; width: parent.width-64; height: 72; radius: 20; color: surface
            Repeater {
                model: 3
                Rectangle {
                    property int leads: [1,3,2][index]
                    objectName: "tab"+(leads-1)
                    width: (parent.width-14)/3; height: 62; radius: 16; x: 5+index*(width+2); y: 5
                    color: page===leads ? "#444449" : tabTap.pressed ? "#303034" : "transparent"
                    Text {
                        anchors.centerIn: parent; width: parent.width-16; horizontalAlignment: Text.AlignHCenter; fontSizeMode: Text.HorizontalFit; minimumPixelSize: 14; font.pixelSize: 25; font.bold: page===leads
                        color: "white"; text: ["General","Driver display","Test"][index]
                    }
                    MouseArea { id: tabTap; anchors.fill: parent; onClicked: page=leads }
                }
            }
        }
        Column {
            visible: big && page===1
            x: 32; y: 194; width: parent.width-64; spacing: 12
            Rectangle {
                id: themeRow
                width: parent.width; height: 104; radius: 22; color: surface
                enabled: libraries!==1 && exported!==4; opacity: enabled ? 1 : 0.5
                Text { x: 22; y: 7; font.pixelSize: 24; color: "white"; text: "CarPlay theme" }
                Text { anchors.right: parent.right; anchors.rightMargin: 22; y: 10; font.pixelSize: 20; color: secondary; text: "Auto follows the car" }
                Repeater {
                    model: 3
                    Rectangle {
                        objectName: "theme"+index
                        width: (themeRow.width-36)/3; height: 54; radius: 16
                        x: 10+index*(width+8); y: 42
                        color: theme===index ? "#076bdf" : themeTap.pressed ? "#39393d" : "#2c2c30"
                        Text { anchors.centerIn: parent; font.pixelSize: 23; font.bold: theme===index; color: "white"; text: ["Auto","Light","Dark"][index] }
                        MouseArea { id: themeTap; anchors.fill: parent; onClicked: root.probe([Action.ThemeAuto,Action.ThemeLight,Action.ThemeDark][index]) }
                    }
                }
            }
            Rectangle {
                width: parent.width; height: 66; radius: 22; color: surface
                Text { x: 22; anchors.verticalCenter: parent.verticalCenter; font.pixelSize: 24; color: "white"; text: "Wireless CarPlay" }
                Rectangle {
                    objectName: "airSwitch"
                    property bool may: libraries!==1 && blue!==1 && !(running===1 && joined)
                    anchors.right: parent.right; anchors.rightMargin: 24; y: 5; width: 98; height: 56; radius: 28
                    color: wireless ? positive : "#525257"; opacity: may ? 1 : 0.5
                    Rectangle { x: wireless ? 46 : 4; y: 4; width: 48; height: 48; radius: 24; color: "white" }
                    MouseArea { anchors.fill: parent; anchors.margins: -5; enabled: parent.may; onClicked: root.probe(wireless ? Action.DisableWireless : Action.EnableWireless) }
                }
            }
            Text {
                objectName: "airExplain"
                x: 22; width: parent.width-44; wrapMode: Text.WordWrap; font.pixelSize: 20; color: secondary
                text: blue===1 || (running===1 && joined) ? "Disconnect CarPlay first to change this." :
                      wireless ? "Connects over Bluetooth and the car’s Wi-Fi hotspot, not the cable. The car’s own internet then comes from the iPhone." :
                                 "CarPlay uses the cable. Turn this on to connect over Bluetooth and the car’s Wi-Fi hotspot."
            }
            Repeater {
                model: 2
                Rectangle {
                    property bool startup: index===1
                    property bool checked: startup ? !!autoStart : !!resizeEnabled
                    objectName: startup ? "switch" : "resizeSwitch"
                    width: parent.width; height: 66; radius: 22; color: surface
                    enabled: libraries!==1 && (startup || (running!==1 && blue!==1)); opacity: enabled ? 1 : 0.5
                    Text { x: 22; anchors.verticalCenter: parent.verticalCenter; font.pixelSize: 24; color: "white"; text: startup ? "Start with the car (experimental)" : "Live CarPlay tile (experimental)" }
                    Rectangle {
                        anchors.right: parent.right; anchors.rightMargin: 24; y: 5; width: 98; height: 56; radius: 28
                        color: checked ? positive : "#525257"
                        Rectangle { x: checked ? 46 : 4; y: 4; width: 48; height: 48; radius: 24; color: "white" }
                    }
                    MouseArea {
                        anchors.fill: parent
                        onClicked: root.probe(startup ? (checked ? Action.DisableAutoStart : Action.EnableAutoStart) :
                                                       (checked ? Action.DisableLiveTile : Action.EnableLiveTile))
                    }
                }
            }
            Text {
                objectName: "explain"
                x: 22; width: parent.width-44; wrapMode: Text.WordWrap; font.pixelSize: 20; color: autoFailed ? warning : secondary
                text: autoFailed===2 ? "It went off by itself: the app did not open the last two times it was started with the car. You can turn it on again." :
                          autoFailed ? "The setting could not be changed. Close the app, open it and try again." :
                          wireless && autoStart ? "The app looks for your iPhone about a minute after the car is started. Connect once by hand first, and open the app once after the next start: only then does it stay on." :
                          wireless ? "Turn this on to have the car look for your iPhone by itself when you get in." :
                          autoStart ? "SensusCarPlay gets ready about a minute after the car is started. Open the app once after the next start: only then does it stay on. If it does not open, restart the car again, or plug in a USB stick with a file named SensusCarPlay-off." :
                                      "Turn this on to open CarPlay automatically when you plug in your iPhone."
            }
        }
        Text {
            visible: big && page===1
            objectName: "credits"
            x: 54; anchors.bottom: parent.bottom; anchors.bottomMargin: 40; width: parent.width-108
            wrapMode: Text.WordWrap; font.pixelSize: 20; color: secondary
            text: "SensusCarPlay "+root.version+"\nBased on LIVI by Lasse Heitgres (https://github.com/f-io/LIVI). GPL-3.0, no warranty."
        }
        // ---- the map on the driver display. Each setting has room for 16 choices
        Item {
            visible: big && page===3
            x: 32; y: 194; width: parent.width-64; height: parent.height-194
            Column {
                width: parent.width; spacing: 8
                Repeater {
                    model: 3
                    Rectangle {
                        id: choice
                        property int action: [Action.MapView,Action.MapSide,Action.MapSize][index]
                        property int chosen: [mapView,mapSide,mapSize][index]
                        property var words: [["Map + directions","Map only","Directions"],["Auto","Left","Right","Top"],["640 × 480","720 × 540","800 × 600"]][index]
                        property bool can: libraries!==1 && (index!==1 || mapView===0)
                        width: parent.width; height: 104; radius: 22; color: surface; opacity: can ? 1 : 0.5
                        Text { x: 22; y: 7; font.pixelSize: 24; color: "white"; text: ["Show","Position of directions","Resolution"][index] }
                        Text { visible: index===2; anchors.right: parent.right; anchors.rightMargin: 22; y: 10; width: parent.width-210; horizontalAlignment: Text.AlignRight; fontSizeMode: Text.HorizontalFit; minimumPixelSize: 14; font.pixelSize: 20; color: secondary; text: "higher: smaller directions, more map" }
                        Repeater {
                            model: choice.words.length
                            Rectangle {
                                objectName: "map"+((choice.action-Action.DriverDisplay)>>4)+index
                                width: (choice.width-20-(choice.words.length-1)*8)/choice.words.length; height: 54; radius: 16
                                x: 10+index*(width+8); y: 42
                                color: choice.chosen===index ? "#076bdf" : pick.pressed ? "#39393d" : "#2c2c30"
                                Text { anchors.centerIn: parent; width: parent.width-16; horizontalAlignment: Text.AlignHCenter; fontSizeMode: Text.HorizontalFit; minimumPixelSize: 14; font.pixelSize: 23; font.bold: choice.chosen===index; color: "white"; text: choice.words[index] }
                                MouseArea { id: pick; anchors.fill: parent; enabled: choice.can; onClicked: root.probe(choice.action+index) }
                            }
                        }
                    }
                }
                Rectangle {
                    objectName: "mapZoom"
                    width: parent.width; height: 70; radius: 22; color: surface; opacity: libraries===1 ? 0.5 : 1
                    Text { x: 22; anchors.verticalCenter: parent.verticalCenter; font.pixelSize: 24; color: "white"; text: "Map zoom" }
                    Text {
                        objectName: "zoomWords"
                        anchors.right: parent.right; anchors.rightMargin: 104; width: 200; horizontalAlignment: Text.AlignHCenter; fontSizeMode: Text.HorizontalFit; minimumPixelSize: 14
                        anchors.verticalCenter: parent.verticalCenter; font.pixelSize: 23; color: mapZoom===5 ? secondary : "white"
                        text: mapZoom===5 ? "Standard" : mapZoom<5 ? (5-mapZoom)+" further away" : (mapZoom-5)+" closer"
                    }
                    Repeater {
                        model: 2
                        Rectangle {
                            objectName: "zoom"+index
                            width: 84; height: 54; radius: 18; y: 8; x: index ? parent.width-width-10 : parent.width-408
                            color: zoomTap.pressed ? "#39393d" : "#2c2c30"
                            Text { anchors.centerIn: parent; font.pixelSize: 36; color: zoomTap.enabled ? "white" : "#85858f"; text: index ? "+" : "−" }
                            MouseArea { id: zoomTap; anchors.fill: parent; enabled: libraries!==1 && (index ? mapZoom<10 : mapZoom>0); onClicked: root.probe(Action.MapZoom+mapZoom+(index ? 1 : -1)) }
                        }
                    }
                }
                Rectangle {
                    objectName: "mapEta"
                    width: parent.width; height: 70; radius: 22; color: surface; opacity: libraries===1 ? 0.5 : 1
                    Text { x: 22; anchors.verticalCenter: parent.verticalCenter; font.pixelSize: 24; color: "white"; text: "Arrival time" }
                    Rectangle {
                        anchors.right: parent.right; anchors.rightMargin: 24; y: 7; width: 98; height: 56; radius: 28
                        color: mapEta ? positive : "#525257"
                        Rectangle { x: mapEta ? 46 : 4; y: 4; width: 48; height: 48; radius: 24; color: "white" }
                    }
                    MouseArea { anchors.fill: parent; enabled: libraries!==1; onClicked: root.probe(Action.MapEta+(mapEta ? 0 : 1)) }
                }
                Rectangle {
                    objectName: "mapSong"
                    width: parent.width; height: 70; radius: 22; color: surface; opacity: libraries===1 ? 0.5 : 1
                    Text { x: 22; anchors.verticalCenter: parent.verticalCenter; font.pixelSize: 24; color: "white"; text: "Song under the map" }
                    Repeater {
                        model: [3,0,1]
                        Rectangle {
                            objectName: "map5"+modelData
                            width: 130; height: 54; radius: 16; y: 8; x: parent.width-10-(3-index)*width-(2-index)*8
                            color: mapSong===modelData ? "#076bdf" : songTap.pressed ? "#39393d" : "#2c2c30"
                            Text { anchors.centerIn: parent; width: parent.width-12; horizontalAlignment: Text.AlignHCenter; fontSizeMode: Text.HorizontalFit; minimumPixelSize: 14; font.pixelSize: 23; font.bold: mapSong===modelData; color: "white"; text: ["Off","On change","Always"][index] }
                            MouseArea { id: songTap; anchors.fill: parent; enabled: libraries!==1; onClicked: root.probe(Action.Song+modelData) }
                        }
                    }
                }
                Rectangle {
                    objectName: "mapTurns"
                    width: parent.width; height: 70; radius: 22; color: surface; opacity: libraries===1 ? 0.5 : 1
                    Text { x: 22; anchors.verticalCenter: parent.verticalCenter; font.pixelSize: 24; color: "white"; text: "Turns from the iPhone (experimental)" }
                    Rectangle {
                        anchors.right: parent.right; anchors.rightMargin: 24; y: 7; width: 98; height: 56; radius: 28
                        color: hudGuidance ? positive : "#525257"
                        Rectangle { x: hudGuidance ? 46 : 4; y: 4; width: 48; height: 48; radius: 24; color: "white" }
                    }
                    MouseArea { anchors.fill: parent; enabled: libraries!==1; onClicked: root.probe(hudGuidance ? Action.DisableTurns : Action.EnableTurns) }
                }
                Text {
                    objectName: "mapWords"
                    x: 22; width: parent.width-44; wrapMode: Text.WordWrap; font.pixelSize: 19; color: secondary
                    text: "The song changes at once, the rest the next time the iPhone connects. Waze ignores the zoom."
                }
            }
        }
        // ---- the test: how far it has come, and the reports
        Item {
            visible: big && page===2
            anchors.fill: parent
            Text {
                id: help; objectName: "testGuide"
                x: 36; y: 189; width: parent.width-(running===1 && !blue ? 160 : 72); height: 108; verticalAlignment: Text.AlignVCenter
                wrapMode: Text.WordWrap; font.pixelSize: 21; color: failed ? warning : secondary; text: words
            }
            Text {
                anchors.right: parent.right; anchors.rightMargin: 52; anchors.verticalCenter: help.verticalCenter
                font.pixelSize: 19; color: secondary; text: running===1 && !blue ? Math.floor(ms/1000)+" s" : ""
            }
            Rectangle {
                x: 32; y: 306; width: parent.width-64; height: 376; radius: 22; color: surface
            }
            Column {
                id: rowsList
                x: 54; y: 314; width: parent.width-108
                Repeater {
                    model: 9
                    Item {
                        width: parent.width; height: 40
                        Rectangle { width: parent.width; height: 1; visible: index>0; color: "#35353a" }
                        Text { anchors.verticalCenter: parent.verticalCenter; font.pixelSize: 23; color: "white"; text: rows[index][0] }
                        Text {
                            objectName: "row"+index
                            anchors.verticalCenter: parent.verticalCenter; anchors.right: parent.right; font.pixelSize: 24
                            color: [secondary,positive,warning][rows[index][2]]; text: rows[index][1]
                        }
                    }
                }
            }
            Rectangle {
                objectName: "button4"
                anchors.bottom: parent.bottom; anchors.bottomMargin: 92; x: 32; width: 246; height: 66; radius: 18
                color: copying.pressed ? "#39393d" : surface
                Text {
                    anchors.centerIn: parent; font.pixelSize: 21; color: copying.enabled ? accent : "#85858f"
                    text: libraries===1 ? "Copying…" : "Copy programs to USB"
                }
                MouseArea { id: copying; anchors.fill: parent; enabled: running!==1 && blue!==1 && libraries!==1; onClicked: root.probe(Action.CopyPrograms) }
            }
            Rectangle {
                objectName: "button5"
                anchors.bottom: parent.bottom; anchors.bottomMargin: 92; x: 290; width: 246; height: 66; radius: 18
                color: musicTap.pressed ? "#39393d" : surface
                Text { anchors.centerIn: parent; font.pixelSize: 21; color: !musicTap.enabled ? "#85858f" : oldMusic ? warning : accent; text: oldMusic ? "Music output: old way" : "Music output: media" }
                MouseArea { id: musicTap; anchors.fill: parent; enabled: libraries!==1; onClicked: root.probe(oldMusic ? Action.MediaOutput : Action.LegacyOutput) }
            }
            Rectangle {
                objectName: "button6"
                anchors.bottom: parent.bottom; anchors.bottomMargin: 92; x: 548; width: parent.width-580; height: 66; radius: 18
                property bool goes: hud && running===1
                color: hudTap.pressed ? "#39393d" : surface
                Text { anchors.centerIn: parent; font.pixelSize: 21; color: !hudTap.enabled ? "#85858f" : parent.goes ? "#ff716c" : accent; text: parent.goes ? "Stop HUD test" : "HUD test" }
                MouseArea { id: hudTap; anchors.fill: parent; enabled: libraries!==1; onClicked: root.probe(Action.HudTest) }
            }
            Row {
                anchors.bottom: parent.bottom; anchors.bottomMargin: 16; x: 32; spacing: 12
                Repeater {
                    model: 4
                    Rectangle {
                        objectName: "button"+index
                        width: (pane.width-100)/4; height: 66; radius: 18
                        color: tap.pressed ? "#39393d" : index===2 && sure ? "#9d2226" : surface
                        Text {
                            anchors.centerIn: parent; font.pixelSize: 20
                            color: !tap.enabled ? "#85858f" : index===2 ? (sure ? "white" : "#ff716c") :
                                   (!index && running===1) || (index===3 && blue===1) ? "#ff716c" : accent
                            text: index===3 ? (blue===1 ? "Stop test" : "Wireless test") : index===2 ? (sure ? "Delete?" : ["Clear data","Data deleted","Incomplete"][wiped]) : index ? ["Save to USB","Saved","No drive","Save failed","Saving"][exported] : actionText
                        }
                        MouseArea { id: tap; anchors.fill: parent;
                            enabled: libraries!==1 && exported!==4 && (index===3 ? running!==1 || blue===1 : blue!==1 && (index===2 ? running!==1 : index ? over || blue>1 : canConnect))
                            onClicked: {
                                if(index!==1) libraries=0;
                                if(index===3) { if(blue===1) stopping=1; else { details=1; stopping=0 } root.probe(Action.WirelessTest) }
                                else if(index!==2) { if(!index) { details=0; stopping=0 } root.probe(index ? Action.SaveReport : running===1 ? Action.Stop : Action.Connect) }
                                else if(sure) { sure=0; root.probe(Action.ClearData) }
                                else sure=1;
                            }
                        }
                    }
                }
            }
        }
        Rectangle {
            objectName: "terminal"
            anchors.fill: parent; visible: terminal; color: "#050806"
            MouseArea { anchors.fill: parent }           // nothing below is touched
            Text { x: 32; y: 28; font.pixelSize: 32; font.bold: true; color: "white"; text: blue===1 ? (stopping ? "Finishing the test" : "Wireless test is running") : "Wireless test is over" }
            Text { objectName: "terminalClock"; anchors.right: parent.right; anchors.rightMargin: 32; y: 28; font.pixelSize: 32; font.bold: true; color: positive; text: clock(testSeconds) }
            Text {
                x: 32; y: 78; width: parent.width-64; height: 92; wrapMode: Text.WordWrap; maximumLineCount: 3; elide: Text.ElideRight
                font.pixelSize: 22; color: secondary; text: words
            }
            Rectangle { x: 32; y: 178; width: parent.width-64; height: 1; color: "#2c4a35" }
            ListView {
                id: log; objectName: "terminalLines"
                x: 32; y: 192; width: parent.width-64; height: parent.height-192-136-(goOn.visible ? 100 : 0); clip: true
                onHeightChanged: positionViewAtEnd()
                model: lines.length
                delegate: Item {
                    width: log.width; height: said.height+10
                    Text { font.pixelSize: 23; font.family: "Courier New"; color: "#5f7f69"; text: lines[index] ? lines[index][0] : "" }
                    Text { id: said; x: 84; width: parent.width-84; wrapMode: Text.WordWrap; font.pixelSize: 23; font.family: "Courier New"; color: ["#c9d6cd",positive,warning,accent][lines[index] ? lines[index][2] : 0]; text: lines[index] ? lines[index][1] : "" }
                }
            }
            Rectangle {
                id: goOn; objectName: "wifiButton"; visible: blue===1 && !stopping && !!asksWifi
                x: 64; anchors.bottom: parent.bottom; anchors.bottomMargin: 128; width: parent.width-128; height: 84; radius: 42
                color: goOnTap.pressed ? "#0055b7" : "#076bdf"
                Text { anchors.centerIn: parent; font.pixelSize: 30; font.bold: true; color: "white"; text: "iPhone Wi-Fi is on again" }
                MouseArea { id: goOnTap; anchors.fill: parent; onClicked: { asksWifi=0; root.probe(Action.PhoneWifiOn) } }
            }
            Rectangle {
                objectName: "terminalButton"
                x: 64; anchors.bottom: parent.bottom; anchors.bottomMargin: 28; width: parent.width-128; height: 84; radius: 42
                color: blue===1 ? (stopTap.pressed ? "#652527" : "#3e1a1e") : stopTap.pressed ? "#0055b7" : "#076bdf"
                Text { anchors.centerIn: parent; font.pixelSize: 30; font.bold: true; color: blue!==1 ? "white" : stopping ? secondary : "#ff7572"; text: blue!==1 ? "Close" : stopping ? "Please wait…" : "Stop test" }
                MouseArea { id: stopTap; anchors.fill: parent; enabled: blue!==1 || !stopping; onClicked: { if(blue===1) { stopping=1; root.probe(Action.WirelessTest) } else lineShut=1 } }
            }
        }
        // The host draws the phone's picture over this.
        Rectangle {
            objectName: "carplay"
            x: Math.floor((parent.width-width)/2); y: tileVideo ? videoY : 0
            width: tileVideo ? videoWidth : parent.width; height: tileVideo ? videoHeight : parent.height
            visible: !!playing && !settings && (big || !!tileVideo); z: 1; color: "black"
            Text { visible: !resizeEnabled || !mainPictures; anchors.centerIn: parent; font.pixelSize: 26; color: secondary; text: "Waiting for CarPlay…" }
            // As Qt 5.1 has it. It says nothing of a finger that leaves while there are more than maximumTouchPoints,
            // so let them all in and choose here which two go to the phone.
            MultiPointTouchArea {
                id: finger; objectName: "fingers"
                anchors.fill: parent; enabled: !!full || !!tileVideo
                minimumTouchPoints: 1; maximumTouchPoints: 10
                property var slots: ({})                 // phone slot and last position of each finger
                // The icon request can arrive while a finger is still on the picture.
                function lift() {
                    for(var held in slots) root.probe(slots[held].up);
                    slots=({});
                }
                // One number for one finger: x, y, 1 down and 3 moves, and which of the two it is.
                function tell(points,bits) {
                    for(var i=0;i<points.length;i++) {
                        var p=points[i], id=p.pointId;
                        if(slots[id]===undefined) {
                            var used=0;
                            for(var k in slots) used|=1<<slots[k].index;
                            if(!bits || used===3) continue;
                            slots[id]={index:used&1};
                        }
                        var rows=tileVideo ? 484 : 856;
                        var x=Math.max(0,Math.min(touchWide-1,Math.floor(p.x*touchWide/width))), y=Math.max(0,Math.min(rows-1,Math.floor(p.y*rows/height)));
                        slots[id].up=Action.Touch+x+y*1024+slots[id].index*0x800000;
                        root.probe(slots[id].up+bits*0x100000);
                        if(!bits) delete slots[id];
                    }
                }
                onPressed: tell(touchPoints,1)
                onUpdated: tell(touchPoints,3)
                onReleased: tell(touchPoints,0)
                onCanceled: tell(touchPoints,0)
            }
        }
        // A touch outside live video still opens the whole screen.
        MouseArea { id: larger; anchors.fill: parent; z: tileVideo ? 0 : 3; enabled: !full && !!nativeHost; onClicked: root.wantsFullScreen() }
    }
}
