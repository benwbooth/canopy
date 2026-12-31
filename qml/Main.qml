import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Window
import QtCore as QC
import GlobalMenu
import Canopy

// canopy's window: the sidebar (activity, attention, conflicts, and each
// account's My Drive / Shared with me / Shared drives / Starred / synced
// folders), the page in the middle, transfers in a popover. Everything
// comes from canopyd; closing the window doesn't stop syncing.
ApplicationWindow {
    id: win

    // The window's size, maximized state, and sidebar layout come back at the
    // next start (where it goes is arbor's: Wayland apps can't place themselves).
    property bool _windowRestored: false
    property bool _maximizeWhenShown: false
    property bool _sidebarReady: false
    QC.Settings {
        id: windowPlace
        category: "window"
        location: {
            const base = QC.StandardPaths.writableLocation(QC.StandardPaths.AppConfigLocation)
            return (base.endsWith("/canopy") ? base : base + "/canopy") + "/window.ini"
        }
        property int width: 0
        property int height: 0
        property bool maximized: false
        property bool sidebarShown: true
        property int sidebarWidth: 0
        function note() {
            if (!win._windowRestored) return
            if (win.visibility === Window.Maximized || win.visibility === Window.FullScreen) maximized = true
            else if (win.visibility === Window.Windowed) { maximized = false; width = win.width; height = win.height }
        }
        Component.onCompleted: {
            if (width >= win.minimumWidth && height >= win.minimumHeight) { win.width = width; win.height = height }
            if (maximized) { if (win.visible) win.showMaximized(); else win._maximizeWhenShown = true }
            if (!win.testing || canopy.env("BEN_TEST_RESTORE") === "1") {
                win.sidebarShown = sidebarShown
                if (sidebarWidth > 0) win.sidebarWidth = win.clampSidebarWidth(sidebarWidth)
            }
            win._windowRestored = true
            win._sidebarReady = true
        }
    }
    Connections {
        target: win
        function onWidthChanged() {
            windowPlace.note()
            if (win._sidebarReady && win.width >= win.minimumWidth) {
                const clamped = win.clampSidebarWidth(win.sidebarWidth)
                if (clamped !== win.sidebarWidth) win.sidebarWidth = clamped
            }
        }
        function onHeightChanged() { windowPlace.note() }
        function onVisibilityChanged() { windowPlace.note() }
        function onVisibleChanged() {
            if (win.visible && win._maximizeWhenShown) { win._maximizeWhenShown = false; win.showMaximized() }
        }
    }
    // The toolbar is the title bar (the shared window chrome from
    // hearth/shared/app-menus, as in all of Ben's apps).
    flags: Qt.Window | Qt.FramelessWindowHint
    // Shown once canopyd's first status is in, so the window never opens on
    // a placeholder ("no account", "connecting") that a moment later turns
    // into the real state. If canopyd can't be reached it shows anyway.
    // Closing only hides the window: the process stays, so the tray and
    // the launcher bring it back at once (Quit Canopy quits). At login it
    // starts hidden (`canopy --background`).
    visible: wanted && (loaded || showAnyway)
    property bool wanted: canopy.env("CANOPY_BACKGROUND") === ""
    onClosing: close => {
        close.accepted = false
        for (const sh of [previewSheet, settingsSheet, accountSheet, signIn, shareSheet, addFolder, progress]) sh.close()
        wanted = false
    }
    property bool showAnyway: false
    Timer { interval: 3000; running: !win.loaded; onTriggered: win.showAnyway = true }
    width: 1100
    height: 740
    minimumWidth: 760
    minimumHeight: 520
    title: "Canopy"
    color: Theme.window

    Canopy {
        id: canopy
        onActivateRequested: json => win.activateFrom(json)
    }
    // Another `canopy` was started (one window at a time): come forward, and
    // open the sheet it asked for. Before the first status the window isn't
    // shown yet; it comes up on its own then, the request kept till then.
    property var queuedOpen: null
    function activateFrom(json) {
        let r = {}
        try { r = JSON.parse(json) || {} } catch (e) {}
        if (r.background) return
        wanted = true
        if (!loaded && !showAnyway) { if (r.share || r.add) queuedOpen = r; return }
        if (visibility === Window.Minimized) showNormal()
        raise()
        requestActivate()
        openRequested(r)
    }
    function openRequested(r) {
        if (r.share) shareSheet.openFor({ path: r.share })
        else if (r.add) addFolder.openWith(r.add)
    }
    // For the pages and sheets (files of their own can't see ids here).
    readonly property var cn: canopy
    readonly property alias toast: toast

    // ---- state ----
    readonly property var status: { try { return JSON.parse(canopy.statusJson || "{}") } catch (e) { return {} } }
    readonly property var accounts: status.accounts || []
    // The first real status has arrived (before it, status is a placeholder).
    readonly property bool loaded: status.accounts !== undefined
    // Keys that change only when something structural does (string/bool
    // properties notify only on a real change): menus and list rows hang on
    // these, so a status update while syncing doesn't rebuild them.
    readonly property string accountKey: accounts.map(a => a.id).join("\n")
    readonly property var accountIds: accountKey ? accountKey.split("\n") : []
    readonly property bool hasAccounts: accountKey !== ""
    readonly property bool hasAcct: acct !== null
    readonly property string overall: status.state || (canopy.connected ? "" : "connecting")
    readonly property bool paused: status.paused === true
    property var settings: ({})
    property string page: "activity"          // activity, attention, conflicts, browse, folders, search
    property string account: ""               // the account of browse/folders pages
    property string section: "my_drive"       // my_drive, shared, shared_drives, starred
    readonly property int defaultSidebarWidth: Math.round(230 * Theme.pt)
    property bool sidebarShown: true
    property int sidebarWidth: defaultSidebarWidth
    property real sidebarReveal: win.sidebarShown ? 1.0 : 0.0
    Behavior on sidebarReveal {
        enabled: win._sidebarReady && !Theme.reduceMotion
        NumberAnimation { duration: 200; easing.type: Easing.OutCubic }
    }
    onSidebarShownChanged: if (win._sidebarReady) win.saveSidebarState()
    function clampSidebarWidth(w) {
        const lo = Math.round(170 * Theme.pt)
        const hi = Math.max(lo, Math.min(Math.round(420 * Theme.pt), Math.round(win.width * 0.45)))
        return Math.max(lo, Math.min(hi, Math.round(w)))
    }
    function saveSidebarState() {
        if (!win._sidebarReady) return
        windowPlace.sidebarShown = win.sidebarShown
        windowPlace.sidebarWidth = Math.round(win.sidebarWidth)
        windowPlace.sync()
    }
    property var transfers: ({})              // "account/root/path" -> transfer
    readonly property int transferCount: Object.keys(transfers).length
    readonly property var acct: accounts.find(a => a.id === account) || accounts[0] || null
    readonly property int errorCount: accounts.reduce((n, a) => n + (a.errors || 0) + Object.keys((a.state || {}).held || {}).length, 0)
    readonly property int conflictCount: accounts.reduce((n, a) => n + (a.conflicts_count || 0), 0)
    readonly property bool anySheet: previewSheet.visible || settingsSheet.visible || accountSheet.visible || signIn.visible || shareSheet.visible || addFolder.visible || helpWindow.visible || confirm.visible || progress.visible

    Binding { target: Theme; property: "mode"; value: win.settings.appearance || "auto" }

    Component.onCompleted: {
        try { Theme.hearth = JSON.parse(canopy.env("CANOPY_HEARTH") || "{}") || {} } catch (e) {}
        Theme.wheelDebug = canopy.env("CANOPY_WHEEL_DEBUG") !== ""
        canopy.setIconTheme(Theme.dark)
        canopy.start()
        if (testing) testTimer.start()
    }
    Connections { target: Theme; function onDarkChanged() { canopy.setIconTheme(Theme.dark) } }

    // First status: settings, deep links (--share / --add-folder), welcome.
    property bool firstStatus: true
    onStatusChanged: {
        if (!firstStatus || !status.accounts) return
        firstStatus = false
        api("settings", {}, s => win.settings = s || {})
        if (!account && status.accounts.length) account = status.accounts[0].id
        const share = canopy.env("CANOPY_OPEN_SHARE")
        const add = canopy.env("CANOPY_OPEN_ADD")
        if (share) shareSheet.openFor({ path: share })
        else if (add) addFolder.openWith(add)
        else if (queuedOpen) openRequested(queuedOpen)
        else if (status.accounts.length === 0 && !testing) signIn.open()
    }

    // canopyd: call(cmd, args, done(result), failed(error)); errors go to a
    // toast unless `failed` handles them.
    function api(cmd, args, done, failed) {
        Async.call(canopy, k => canopy.call(k, cmd, JSON.stringify(args || {})), r => {
            if (r && r.ok) { if (done) done(r.result) }
            else if (failed) failed(r ? r.error : "canopy isn't answering")
            else toast.show(r ? r.error : "canopy isn't answering", [], true)
        })
    }

    Connections {
        target: canopy
        function onEvent(json) {
            const e = JSON.parse(json)
            if (e.event === "transfer") {
                const t = Object.assign({}, win.transfers)
                t[e.account + "/" + e.root + "/" + e.path] = e
                win.transfers = t
            } else if (e.event === "transfer_done") {
                const t = Object.assign({}, win.transfers)
                delete t[e.account + "/" + e.root + "/" + e.path]
                win.transfers = t
            }
            if (e.event === "activity" || e.event === "changed") reloadTimer.restart()
        }
    }
    // Pages reload a moment after changes (bursts make one reload).
    Timer { id: reloadTimer; interval: 600; onTriggered: pageStack.reload() }

    function go(p, acc, sec) {
        page = p
        if (acc !== undefined) account = acc
        if (sec !== undefined) section = sec
    }
    function confirmSheet(title, message, okText, run) { confirm.ask(title, message, okText, run) }
    function askName(title, def, run) { confirm.askName(title, def, run) }
    function openShare(target) { shareSheet.openFor(target) }
    function openPreview(acc, root) { previewSheet.openFor(acc, root) }
    function pauseResume() { api(paused ? "resume" : "pause", {}, () => canopy.refresh()) }
    function openBase() {
        const a = acct
        if (a && a.roots && a.roots.length) canopy.openPath(a.roots[0].local)
    }

    // ---- actions (menus, shortcuts) ----
    function act(id) {
        switch (id) {
        case "activity": go("activity"); break
        case "attention": go("attention"); break
        case "conflicts": go("conflicts"); break
        case "mydrive": go("browse", account, "my_drive"); break
        case "folders": go("folders"); break
        case "search": searchField.forceActiveFocus(); break
        case "back": if (page === "browse") pageStack.browseUp(); break
        case "pause": pauseResume(); break
        case "syncnow": api("sync_now", {}, () => toast.show("Looking for changes…")); break
        case "progress": progress.open(); break
        case "addfolder": addFolder.openWith(""); break
        case "openbase": openBase(); break
        case "addaccount": addAccount(0); break
        case "accountsettings": if (acct) accountSheet.openFor(acct.id); break
        case "settings": settingsSheet.open(); break
        case "sidebar": sidebarShown = !sidebarShown; break
        case "close": win.close(); break
        case "quit": api("quit", {}, () => Qt.quit(), () => Qt.quit()); break
        case "help": helpWindow.openAt(0); break
        case "shortcutlist": helpWindow.openAt(1); break
        case "about": toast.show("Canopy " + (status.version || "") + ": cloud sync for Linux (Google Drive, and Dropbox, OneDrive, S3… through rclone). Open source (MIT)."); break
        }
    }
    // Same content as before (no reload, no rebuild).
    function same(a, b) { return JSON.stringify(a) === JSON.stringify(b) }
    function mk(id, text, icon, enabled) {
        return { id: id, text: text, icon: icon, shortcut: Help.key(id), enabled: enabled !== false }
    }
    readonly property var menuModel: [
        { title: "Canopy", items: [
            mk("about", "About Canopy", "help-about"),
            { separator: true },
            mk("settings", "Settings…", "preferences-system|configure"),
            mk("accountsettings", "Account Settings…", "user-identity|preferences-desktop-user", hasAcct),
            mk("addaccount", "Add Account…", "list-add-user|contact-new"),
            { separator: true },
            mk("close", "Close Window", "window-close"),
            mk("quit", "Quit Canopy", "application-exit")
        ] },
        { title: "Sync", items: [
            mk("pause", paused ? "Resume Syncing" : "Pause Syncing", paused ? "media-playback-start" : "media-playback-pause", hasAccounts),
            mk("syncnow", "Look for Changes Now", "view-refresh", hasAccounts && !paused),
            mk("progress", "Transfers…", "folder-download|download"),
            { separator: true },
            mk("addfolder", "Sync a Folder…", "folder-new|folder-add", hasAccounts),
            mk("openbase", "Open Synced Folder", "folder-open", hasAcct)
        ] },
        { title: "Go", items: [
            mk("activity", "Activity", "view-history|document-open-recent"),
            mk("attention", "Needs Attention", "dialog-warning"),
            mk("conflicts", "Conflicts", "dialog-question|vcs-conflicting"),
            { separator: true },
            mk("mydrive", acct && acct.kind === "rclone" ? "All Files" : "My Drive", "folder-cloud|folder-remote", hasAcct),
            mk("folders", "Synced Folders", "folder-sync|folder", hasAcct),
            mk("search", "Search", "edit-find|system-search", hasAccounts),
            { separator: true },
            mk("sidebar", sidebarShown ? "Hide Sidebar" : "Show Sidebar", "sidebar-show-symbolic")
        ] },
        { title: "Help", items: [
            mk("help", "Canopy Help", "help-about"),
            mk("shortcutlist", "Keyboard Shortcuts", "input-keyboard|preferences-desktop-keyboard")
        ] }
    ]
    GlobalMenuBar { id: globalMenu; window: win; model: win.menuModel; onTriggered: id => win.act(id) }
    onVisibleChanged: if (visible) Qt.callLater(globalMenu.attach)
    AppMenu {
        id: appMenu
        model: win.menuModel
        onTriggered: id => win.act(id)
        accent: Theme.accent
        dark: Theme.dark
        popupType: Popup.Item
    }

    // ---- keyboard ----
    Repeater {
        model: ["activity", "attention", "conflicts", "mydrive", "folders", "search", "pause", "syncnow", "progress", "addfolder", "openbase",
                "accountsettings", "settings", "sidebar", "close", "quit", "help", "shortcutlist"]
        delegate: Item {
            required property string modelData
            Shortcut {
                sequences: (Help.entry(parent.modelData) || { keys: [] }).keys
                enabled: !win.anySheet
                onActivated: win.act(parent.modelData)
            }
        }
    }
    Shortcut { sequences: ["Alt+Up"]; enabled: !win.anySheet && win.page === "browse"; onActivated: pageStack.browseUp() }

    // ---- the window ----
    Item {
        id: shell
        anchors.fill: parent
        // A thousandth of a pixel: text never lands exactly on a half
        // device pixel at 130% (round letters dropped a pixel).
        anchors.topMargin: 0.001
        transform: Translate { x: 0.001 }

        Rectangle {
            id: toolbar
            width: parent.width
            height: Theme.toolbarHeight
            color: Theme.toolbar
            Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 1; color: Theme.separator }
            // Drag to move, double-click to maximize, right-click for the
            // window menu; minimize, maximize and close at the right end.
            ChromeTitleArea { anchors.fill: parent; window: win; menuDark: Theme.dark; menuAccent: Theme.accent }
            ChromeButtons {
                id: winButtons
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                window: win
                fg: Theme.fg
                bg: Theme.toolbar
            }

            Row {
                anchors.left: parent.left
                anchors.leftMargin: 10
                anchors.verticalCenter: parent.verticalCenter
                spacing: 10
                GButton {
                    iconName: "sidebar-show-symbolic"
                    checked: win.sidebarShown
                    tip: Help.tip("Show or hide the sidebar", "sidebar")
                    onClicked: win.sidebarShown = !win.sidebarShown
                    anchors.verticalCenter: parent.verticalCenter
                }
                SyncBadge {
                    sync: win.overall
                    size: 22
                    anchors.verticalCenter: parent.verticalCenter
                }
                Column {
                    anchors.verticalCenter: parent.verticalCenter
                    GLabel { text: win.headline(); font.weight: Font.DemiBold; width: Math.min(implicitWidth, 300) }
                    GLabel { text: win.subline(); font.pixelSize: Theme.caption; color: Theme.fgSecondary; width: Math.min(implicitWidth, 300) }
                }
                PushButton {
                    visible: canopy.connected && win.overall === "signed_out"
                    primary: true
                    text: "Sign In Again…"
                    tip: "Google access stopped working: sign in to continue syncing"
                    anchors.verticalCenter: parent.verticalCenter
                    onClicked: win.signInAgain("")
                }
            }
            GField {
                id: searchField
                anchors.centerIn: parent
                width: Math.min(Math.round(300 * Theme.pt), parent.width - 640)
                visible: win.accounts.length > 0 && width > 120
                iconName: "edit-find|system-search"
                placeholderText: win.accounts.length && win.accounts.every(a => a.kind !== "rclone") ? "Search Google Drive" : "Search"
                clearable: true
                tip: Help.tip("Find files by name or by the words in them, in every account", "search")
                onAccepted: if (text.trim()) win.go("search")
                onTextChanged: if (!text && win.page === "search") win.go("activity")
            }
            Row {
                anchors.right: winButtons.left
                anchors.rightMargin: 10
                anchors.verticalCenter: parent.verticalCenter
                spacing: 8
                GButton {
                    id: progressButton
                    iconName: "folder-download|download|go-down"
                    text: win.transferCount > 0 ? String(win.transferCount) : ""
                    visible: win.accounts.length > 0
                    tip: Help.tip(win.transferCount ? win.transferCount + " transfer(s) in progress" : "Transfers (nothing moving right now)", "progress")
                    onClicked: progress.visible ? progress.close() : progress.open()
                }
                GButton {
                    text: win.paused ? "Resume" : "Pause"
                    iconName: win.paused ? "media-playback-start" : "media-playback-pause"
                    visible: win.accounts.length > 0
                    flat: false
                    tip: Help.tip(win.paused ? "Start syncing again" : "Stop syncing for now; changes are synced when you resume", "pause")
                    onClicked: win.pauseResume()
                }
                // The ⋮ menu button every one of Ben's apps shares.
                MacMenuButton {
                    id: menuButton
                    dark: Theme.dark
                    menu: appMenu
                    tip: "All menus (also in the menu bar at the top of the screen)"
                    anchors.verticalCenter: parent.verticalCenter
                }
                GButton {
                    iconName: "help-about"
                    tip: Help.tip("Canopy Help", "help")
                    onClicked: helpWindow.openAt(0)
                }
            }
        }

        Item {
            id: sidebarWrap
            anchors.top: toolbar.bottom
            anchors.bottom: parent.bottom
            anchors.left: parent.left
            width: visible ? Math.round(win.sidebarWidth * win.sidebarReveal) : 0
            visible: win.sidebarReveal > 0.005
            clip: true

            Sidebar {
                id: sidebar
                x: parent.width - width
                width: win.sidebarWidth
                height: parent.height
                win: win
            }
        }

        Rectangle {
            id: sidebarDivider
            visible: sidebarWrap.visible
            x: Math.max(0, sidebarWrap.width - width)
            anchors.top: toolbar.bottom
            anchors.bottom: parent.bottom
            width: (sidebarResizeHandle.containsMouse || sidebarResizeHandle.dragging) ? 2 : 1
            color: sidebarResizeHandle.dragging
                ? Theme.accent
                : sidebarResizeHandle.containsMouse
                    ? Qt.rgba(Theme.accent.r, Theme.accent.g, Theme.accent.b, 0.7)
                    : Theme.separator
            z: 999
            Behavior on color { ColorAnimation { duration: 100 } }
        }

        MouseArea {
            id: sidebarResizeHandle
            visible: win.sidebarShown && win.sidebarReveal > 0.95
            x: Math.max(0, sidebarWrap.width - 5)
            anchors.top: toolbar.bottom
            anchors.bottom: parent.bottom
            width: 10
            z: 1000
            hoverEnabled: true
            preventStealing: true
            cursorShape: Qt.SplitHCursor
            acceptedButtons: Qt.LeftButton
            property bool dragging: false
            property real startX: 0
            property int startW: 0
            onPressed: mouse => {
                if (mouse.button !== Qt.LeftButton) return
                const p = mapToItem(null, mouse.x, mouse.y)
                if (!p || !isFinite(p.x) || !isFinite(p.y)) return
                dragging = true
                startX = p.x
                startW = win.sidebarWidth
            }
            onPositionChanged: mouse => {
                if (!dragging) return
                const p = mapToItem(null, mouse.x, mouse.y)
                if (!p || !isFinite(p.x)) return
                win.sidebarWidth = win.clampSidebarWidth(startW + (p.x - startX))
            }
            onReleased: mouse => {
                if (!dragging) return
                dragging = false
                win.saveSidebarState()
            }
            onCanceled: {
                if (!dragging) return
                dragging = false
                win.saveSidebarState()
            }
            onDoubleClicked: mouse => {
                dragging = false
                win.sidebarWidth = win.defaultSidebarWidth
                win.saveSidebarState()
            }
            GTip {
                visible: sidebarResizeHandle.containsMouse && !sidebarResizeHandle.dragging
                text: "Drag to resize · double-click to reset"
                x: 12
                y: Math.min(Math.max(12, sidebarResizeHandle.mouseY + 14), Math.max(12, sidebarResizeHandle.height - 36))
            }
        }

        PageStack {
            id: pageStack
            anchors.top: toolbar.bottom
            anchors.bottom: parent.bottom
            anchors.left: sidebarWrap.right
            anchors.right: parent.right
            win: win
            searchText: searchField.text
        }

        Toast {
            id: toast
            anchors.horizontalCenter: pageStack.horizontalCenter
            anchors.bottom: parent.bottom
            anchors.bottomMargin: 18
            z: 20
        }
    }

    // Sign the signed-out accounts in again: Internet Accounts ones through
    // hearth (the browser opens), canopy's own through the sign-in sheet.
    function signInAgain(account) {
        const out = accounts.filter(a => (account ? a.id === account : true) && (a.state || {}).phase === "signed_out")
        let own = false
        for (const a of (out.length ? out : accounts.filter(x => !account || x.id === account))) {
            if (a.hearth_id) api("hearth_signin", { id: a.hearth_id }, () => toast.show("Finish signing in in your browser."))
            else own = true
        }
        if (own) act("addaccount")
    }

    function headline() {
        if (!canopy.connected) return "Starting canopy…"
        switch (overall) {
        case "syncing": return transferCount ? "Syncing " + transferCount + " file" + (transferCount === 1 ? "" : "s") + "…" : "Syncing…"
        case "paused": return "Paused"
        case "offline": return "Offline"
        case "error": return "Needs attention"
        case "signed_out": return "Sign in again"
        case "empty": return "No account yet"
        default: return "Up to date"
        }
    }
    function subline() {
        if (!canopy.connected) return "Connecting to the sync service"
        if (overall === "empty") return "Add a cloud account to start"
        if (overall === "offline") return "Waiting for the network; nothing is lost"
        if (overall === "signed_out") return "Cloud access stopped: sign in again"
        if (overall === "error") return (errorCount + conflictCount) + " item(s) to look at"
        const last = accounts.reduce((m, a) => Math.max(m, (a.state || {}).last_sync || 0), 0)
        return last ? "Checked " + ago(last) : accounts.map(a => a.email).join(", ")
    }
    function ago(t) {
        const s = Date.now() / 1000 - t
        if (s < 60) return "just now"
        if (s < 3600) return Math.round(s / 60) + " min ago"
        if (s < 86400) return Math.round(s / 3600) + " h ago"
        return new Date(t * 1000).toLocaleDateString()
    }
    function size(n) {
        if (n === null || n === undefined) return ""
        if (n < 1000) return n + " bytes"
        const u = ["KB", "MB", "GB", "TB"]
        let i = -1
        do { n /= 1000; i++ } while (n >= 1000 && i < u.length - 1)
        return (n < 10 ? n.toFixed(1) : Math.round(n)) + " " + u[i]
    }

    // ---- sheets ----
    ProgressPopup { id: progress; win: win; anchorItem: progressButton }
    SettingsSheet { id: settingsSheet; win: win }
    AccountSheet { id: accountSheet; win: win }
    SignInSheet { id: signIn; win: win }
    // An account's cloud in words: "Google Drive", or the rclone cloud's
    // name ("Dropbox"); its name in lists; where its deletions go.
    function cloudName(id) { const a = accounts.find(x => x.id === id); return a && a.kind === "rclone" ? (a.name || "the cloud") : "Google Drive" }
    function accountLabel(a) { return a && a.kind === "rclone" ? (a.name || a.email) : (a ? a.email : "") }
    function trashName(id) { const a = accounts.find(x => x.id === id); return a && a.kind === "rclone" ? (a.trash_label || "the cloud's trash") : "Google Drive's trash (kept 30 days)" }
    // Add Account: 0 Google, 1 another cloud (rclone).
    function addAccount(tab) { signIn.tab = tab; signIn.open() }
    ShareSheet { id: shareSheet; win: win }
    AddFolderSheet { id: addFolder; win: win }
    ConfirmSheet { id: confirm }
    PreviewSheet { id: previewSheet; win: win }
    HelpWindow { id: helpWindow }

    // ---- test hook: CANOPY_TEST steps, then --screenshot ----
    readonly property string testSpec: canopy.env("CANOPY_TEST")
    readonly property string shotPath: canopy.env("CANOPY_SCREENSHOT")
    readonly property bool testing: testSpec !== "" || shotPath !== ""
    property var testSteps: testSpec ? testSpec.split(";").filter(s => s) : []
    property int testWait: 8
    Timer {
        id: testTimer
        interval: 250
        repeat: true
        onTriggered: {
            if (win.testWait > 0) { win.testWait--; return }
            if (!canopy.connected) return
            if (!win.testSteps.length) {
                stop()
                if (win.shotPath) canopy.grabWindows(win.shotPath)
                Qt.quit()
                return
            }
            const s = win.testSteps.shift()
            const cmd = s.split("=")[0], arg = s.split("=").slice(1).join("=")
            console.log("canopy test:", s)
            win.testWait = 4
            switch (cmd) {
            case "page": { const p = arg.split(":"); win.go(p[0], undefined, p[1]); break }
            case "folder": pageStack.openFolderNamed(arg); break
            case "search": searchField.text = arg; win.go("search"); break
            case "wait": win.testWait = Number(arg || 8); break
            case "shot": canopy.grabWindows(win.shotPath.replace(".png", "-" + arg + ".png")); break
            case "light": win.settings = Object.assign({}, win.settings, { appearance: "light" }); break
            case "dark": win.settings = Object.assign({}, win.settings, { appearance: "dark" }); break
            case "sheet": {
                const m = { settings: settingsSheet, signin: signIn, help: helpWindow, progress: progress, add: addFolder }
                if (arg === "account") accountSheet.openFor(win.acct.id)
                else if (arg === "share") shareSheet.openFor({ account: win.acct.id, id: pageStack.firstItemId() })
                else m[arg].open()
                break
            }
            case "newmenu": pageStack.openNewMenu(); break
            case "appmenu": menuButton.toggle(); break
            case "addcloud": addAccount(1); break
            case "helptopic": helpWindow.current = Number(arg); break
            case "helppage": helpWindow.page = Number(arg); break
            case "review": win.openPreview(win.acct.id, ""); win.testWait = 10; break
            case "close": for (const sh of [previewSheet, settingsSheet, accountSheet, signIn, shareSheet, addFolder, helpWindow, progress]) sh.close(); break
            }
        }
    }

    // Resizing from the edges (no system frame).
    ChromeResizeEdges { anchors.fill: parent; z: 10000; window: win }
}
