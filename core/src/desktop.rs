//! The desktop over D-Bus, in process (no systemctl, systemd-run, xdg-open):
//! systemd's user manager, the OpenURI portal, the file manager.

use std::collections::HashMap;
use zbus::zvariant::Value;

fn session() -> zbus::Result<zbus::blocking::Connection> { zbus::blocking::Connection::session() }

/// `systemctl --user start UNIT` (queued; true when systemd took it).
pub fn start_unit(unit: &str) -> bool {
    session().and_then(|c| c.call_method(Some("org.freedesktop.systemd1"), "/org/freedesktop/systemd1",
        Some("org.freedesktop.systemd1.Manager"), "StartUnit", &(unit, "replace"))).is_ok()
}

/// `systemd-run --user --collect --slice=app.slice -- EXE`: `exe` in a
/// transient service of its own. True when systemd started it.
pub fn run_in_unit(exe: &std::path::Path) -> bool {
    let path = exe.to_string_lossy().into_owned();
    let name = exe.file_name().map(|n| n.to_string_lossy().into_owned()).unwrap_or_else(|| "app".into());
    let unit = format!("app-{name}-{}.service", std::process::id());
    let exec: Vec<(String, Vec<String>, bool)> = vec![(path.clone(), vec![path], false)];
    let props: Vec<(&str, Value)> = vec![
        ("ExecStart", Value::from(exec)),
        ("Slice", Value::from("app.slice")),
        ("CollectMode", Value::from("inactive-or-failed")),
    ];
    let aux: Vec<(String, Vec<(String, Value)>)> = Vec::new();
    session().and_then(|c| c.call_method(Some("org.freedesktop.systemd1"), "/org/freedesktop/systemd1",
        Some("org.freedesktop.systemd1.Manager"), "StartTransientUnit", &(unit.as_str(), "fail", props, aux))).is_ok()
}

/// Opens a web address with the default browser (the OpenURI portal).
pub fn open_uri(uri: &str) -> bool {
    let opts: HashMap<&str, Value> = HashMap::new();
    session().and_then(|c| c.call_method(Some("org.freedesktop.portal.Desktop"), "/org/freedesktop/portal/desktop",
        Some("org.freedesktop.portal.OpenURI"), "OpenURI", &("", uri, opts))).is_ok()
}

/// Opens a folder in the file manager (FileManager1.ShowFolders).
pub fn show_folder(path: &std::path::Path) -> bool {
    let uri = format!("file://{}", path.display());
    session().and_then(|c| c.call_method(Some("org.freedesktop.FileManager1"), "/org/freedesktop/FileManager1",
        Some("org.freedesktop.FileManager1"), "ShowFolders", &(vec![uri.as_str()], ""))).is_ok()
}
