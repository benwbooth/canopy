#!/usr/bin/env python3
"""Repeatable end-to-end feature test suite for Canopy (CLI + GUI via UIPROBE_SCRIPT).

Runs in a fully isolated temporary XDG + CANOPY_RUNTIME_DIR environment with
BEN_NO_CRASH_UI=1 and BEN_UI_PERF=1 so it never touches the user's live config,
data, or running canopyd daemon.
"""

from __future__ import annotations

import json
import os
import socket
import subprocess
import sys
import tempfile
import threading
from pathlib import Path
from typing import Any

REPO_ROOT = Path(__file__).resolve().parent.parent
CANOPY_BIN = REPO_ROOT / "out" / "canopy"


def collect_texts(dump_json: list[dict[str, Any]]) -> list[str]:
    texts: list[str] = []

    def walk(node: Any) -> None:
        if isinstance(node, dict):
            txt = node.get("text")
            if isinstance(txt, str) and txt:
                texts.append(txt)
            for child in node.get("c", []):
                walk(child)

    for win in dump_json:
        walk(win.get("root", {}))
    return texts


def collect_types(dump_json: list[dict[str, Any]]) -> list[str]:
    types: list[str] = []

    def walk(node: Any) -> None:
        if isinstance(node, dict):
            t = node.get("t")
            if isinstance(t, str) and t:
                types.append(t)
            for child in node.get("c", []):
                walk(child)

    for win in dump_json:
        walk(win.get("root", {}))
    return types


def find_text_item(dump_json: list[dict[str, Any]], label: str) -> tuple[int, int] | None:
    found: tuple[int, int] | None = None

    def walk(node: Any) -> None:
        nonlocal found
        if found is not None or not isinstance(node, dict):
            return
        if node.get("text") == label:
            x = float(node.get("x", 0))
            y = float(node.get("y", 0))
            w = float(node.get("w", 0))
            h = float(node.get("h", 0))
            found = (int(round(x + max(w, 20.0) / 2.0)), int(round(y + max(h, 16.0) / 2.0)))
            return
        for child in node.get("c", []):
            walk(child)

    for win in dump_json:
        walk(win.get("root", {}))
    return found


def find_clickable(clickables: list[dict[str, Any]], *, label_contains: str | None = None, path_contains: str | None = None) -> tuple[int, int] | None:
    for item in clickables:
        lbl = str(item.get("label", ""))
        pth = str(item.get("path", ""))
        if label_contains is not None and label_contains not in lbl:
            continue
        if path_contains is not None and path_contains not in pth:
            continue
        return (int(item["x"]), int(item["y"]))
    return None


class MockCanopyDaemon:
    """Minimal AF_UNIX JSON-line mock canopyd for deterministic isolated GUI/CLI tests."""

    def __init__(self, sock_path: Path, sync_dir: Path) -> None:
        self.sock_path = sock_path
        self.sync_dir = sync_dir
        self._stop = threading.Event()
        self._srv: socket.socket | None = None
        self._thread: threading.Thread | None = None

    def start(self) -> None:
        self.sock_path.parent.mkdir(parents=True, exist_ok=True)
        if self.sock_path.exists():
            self.sock_path.unlink()
        self._srv = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
        self._srv.bind(str(self.sock_path))
        self._srv.listen(16)
        self._srv.settimeout(0.2)
        self._thread = threading.Thread(target=self._serve, daemon=True)
        self._thread.start()

    def stop(self) -> None:
        self._stop.set()
        if self._srv is not None:
            try:
                self._srv.close()
            except OSError:
                pass
        if self._thread is not None:
            self._thread.join(timeout=2.0)

    def _handle_req(self, req: dict[str, Any]) -> dict[str, Any]:
        req_id = req.get("req", 1)
        cmd = req.get("cmd", "")
        local_root = str(self.sync_dir)
        if cmd == "status":
            return {
                "req": req_id,
                "ok": True,
                "result": {
                    "state": "error",
                    "paused": False,
                    "version": "0.1.0",
                    "accounts": [
                        {
                            "id": "acct-test",
                            "email": "test@example.com",
                            "name": "Test User",
                            "kind": "google",
                            "base": local_root,
                            "paused": False,
                            "export": "link",
                            "errors": 1,
                            "conflicts_count": 1,
                            "roots": [
                                {
                                    "id": "root",
                                    "kind": "my_drive",
                                    "local": local_root,
                                    "cloud_id": "root",
                                    "drive_id": "",
                                    "name": "My Drive",
                                    "mode": "two_way",
                                    "selection": [],
                                    "paused": False,
                                }
                            ],
                            "state": {
                                "phase": "idle",
                                "message": "",
                                "last_sync": 1735400000,
                            },
                        }
                    ],
                },
            }
        if cmd == "activity":
            return {
                "req": req_id,
                "ok": True,
                "result": [
                    {
                        "id": 1,
                        "at": 1735400000,
                        "kind": "download",
                        "path": "notes.txt",
                        "filename": "notes.txt",
                        "detail": "Downloaded",
                        "date_group": "Today",
                        "time_str": "10:00",
                    }
                ],
            }
        if cmd == "issues":
            return {
                "req": req_id,
                "ok": True,
                "result": [
                    {
                        "id": 10,
                        "account": "acct-test",
                        "root": "root",
                        "root_name": "My Drive",
                        "path": "broken.pdf",
                        "local": f"{local_root}/broken.pdf",
                        "kind": "error",
                        "sub": "permission",
                        "message": "Permission denied reading file",
                    },
                    {
                        "id": 11,
                        "account": "acct-test",
                        "root": "root",
                        "root_name": "My Drive",
                        "path": "budget.xlsx",
                        "local": f"{local_root}/budget.xlsx",
                        "kind": "conflict",
                        "sub": "both_modified",
                        "message": "Changed both locally and in the cloud",
                    },
                ],
            }
        if cmd == "settings":
            return {
                "req": req_id,
                "ok": True,
                "result": {
                    "paused": False,
                    "notifications": True,
                    "poll_seconds": 30,
                    "appearance": "system",
                },
            }
        if cmd == "preview":
            return {
                "req": req_id,
                "ok": True,
                "result": {"root": {"name": "My Drive", "local": local_root, "plan": []}},
            }
        return {"req": req_id, "ok": True, "result": {}}

    def _serve(self) -> None:
        assert self._srv is not None
        while not self._stop.is_set():
            try:
                conn, _ = self._srv.accept()
            except socket.timeout:
                continue
            except OSError:
                break
            try:
                conn.settimeout(1.0)
                data = b""
                while b"\n" not in data:
                    chunk = conn.recv(4096)
                    if not chunk:
                        break
                    data += chunk
                if data:
                    line = data.split(b"\n", 1)[0].decode("utf-8", errors="replace").strip()
                    req = json.loads(line) if line else {}
                    resp = self._handle_req(req)
                    conn.sendall((json.dumps(resp) + "\n").encode("utf-8"))
            except Exception:
                pass
            finally:
                try:
                    conn.close()
                except OSError:
                    pass


def make_env(tmp_dir: Path, extra: dict[str, str] | None = None) -> dict[str, str]:
    env = os.environ.copy()
    env.update(
        {
            "XDG_CONFIG_HOME": str(tmp_dir / "config"),
            "XDG_DATA_HOME": str(tmp_dir / "data"),
            "XDG_CACHE_HOME": str(tmp_dir / "cache"),
            "XDG_STATE_HOME": str(tmp_dir / "state"),
            "CANOPY_RUNTIME_DIR": str(tmp_dir / "run"),
            "BEN_NO_CRASH_UI": "1",
            "BEN_UI_PERF": "1",
        }
    )
    for k in ("UIPROBE_SCRIPT", "UIPROBE_OUT", "CANOPY_TEST", "CANOPY_SCREENSHOT", "BENUI_SCREENSHOT"):
        env.pop(k, None)
    if extra:
        env.update(extra)
    return env


def run_cli(args: list[str], env: dict[str, str]) -> subprocess.CompletedProcess[str]:
    return subprocess.run(
        [str(CANOPY_BIN), *args],
        env=env,
        capture_output=True,
        text=True,
        timeout=20,
    )


def run_uiprobe(script_lines: list[str], tmp_dir: Path, name: str) -> tuple[subprocess.CompletedProcess[str], Path]:
    out_dir = tmp_dir / f"probe_{name}"
    out_dir.mkdir(parents=True, exist_ok=True)
    script_path = tmp_dir / f"script_{name}.txt"
    script_path.write_text("\n".join(script_lines) + "\n", encoding="utf-8")
    env = make_env(
        tmp_dir,
        {
            "UIPROBE_SCRIPT": str(script_path),
            "UIPROBE_OUT": str(out_dir),
        },
    )
    res = subprocess.run(
        [str(CANOPY_BIN)],
        env=env,
        capture_output=True,
        text=True,
        timeout=45,
    )
    return res, out_dir


def main() -> int:
    if not CANOPY_BIN.exists():
        print(f"FAIL: binary not found: {CANOPY_BIN}", file=sys.stderr)
        return 1

    results: list[tuple[str, bool, str]] = []

    def check(name: str, cond: bool, detail: str = "") -> None:
        results.append((name, cond, detail))
        status = "PASS" if cond else "FAIL"
        suffix = f" ({detail})" if detail else ""
        print(f"  [{status}] {name}{suffix}")

    with tempfile.TemporaryDirectory(prefix="canopy_features_") as td_str:
        td = Path(td_str)
        env_empty = make_env(td)

        print("=== Canopy CLI Feature Tests ===")

        # 1. --help
        r_help = run_cli(["--help"], env_empty)
        help_ok = (
            r_help.returncode == 0
            and "canopy:" in r_help.stdout
            and "canopy status" in r_help.stdout
            and "canopy preview" in r_help.stdout
            and "canopy activity" in r_help.stdout
            and "canopy config [-l]" in r_help.stdout
        )
        check("CLI --help", help_ok, f"rc={r_help.returncode}")

        # 2. config -l
        r_cfg = run_cli(["config", "-l"], env_empty)
        cfg_ok = (
            r_cfg.returncode == 0
            and "poll_seconds =" in r_cfg.stdout
            and "appearance =" in r_cfg.stdout
            and "proxy.mode =" in r_cfg.stdout
        )
        check("CLI config -l", cfg_ok, f"rc={r_cfg.returncode}")

        # 3. status (empty isolated state)
        r_status_empty = run_cli(["status"], env_empty)
        check(
            "CLI status (isolated empty)",
            r_status_empty.returncode == 0 and "empty" in r_status_empty.stdout,
            f"rc={r_status_empty.returncode}, out={r_status_empty.stdout.strip()!r}",
        )

        # 4. activity (isolated)
        r_act = run_cli(["activity", "5"], env_empty)
        check("CLI activity", r_act.returncode == 0, f"rc={r_act.returncode}")

        # 5. preview (isolated empty)
        r_prev_empty = run_cli(["preview"], env_empty)
        check(
            "CLI preview (isolated empty)",
            r_prev_empty.returncode == 0 and "No accounts configured." in r_prev_empty.stdout,
            f"rc={r_prev_empty.returncode}, out={r_prev_empty.stdout.strip()!r}",
        )

        print("\n=== Canopy GUI Feature Tests (First-Run Add Account Sheet) ===")

        # 6. First-run launch shows Add Account sheet; Escape dismisses it cleanly
        res_empty, out_empty = run_uiprobe(
            [
                "wait 300",
                "dump init",
                "key Escape",
                "wait 200",
                "dump after_esc",
                "quit",
            ],
            td,
            "empty_signin",
        )
        init_dump = json.loads((out_empty / "init.json").read_text()) if (out_empty / "init.json").exists() else []
        esc_dump = json.loads((out_empty / "after_esc.json").read_text()) if (out_empty / "after_esc.json").exists() else []
        init_texts = collect_texts(init_dump)
        esc_texts = collect_texts(esc_dump)

        check(
            "GUI Add Account sheet shown on first run",
            res_empty.returncode == 0 and "Add an Account" in init_texts and "Google Drive" in init_texts,
            f"rc={res_empty.returncode}",
        )
        check(
            "GUI Dismiss Add Account sheet (Escape)",
            res_empty.returncode == 0
            and "Add an Account" not in esc_texts
            and "Your clouds on this computer" in esc_texts,
            f"rc={res_empty.returncode}",
        )

        print("\n=== Canopy CLI + GUI Feature Tests (Connected Account State) ===")

        # Start isolated mock canopyd with a synthetic account, activity event, error, and conflict
        td_conn = td / "connected"
        td_conn.mkdir(parents=True, exist_ok=True)
        sync_dir = td_conn / "MyDrive"
        sync_dir.mkdir(parents=True, exist_ok=True)
        # Seed accounts.json so local CLI preview also sees the synthetic account
        cfg_dir = td_conn / "config" / "canopy"
        cfg_dir.mkdir(parents=True, exist_ok=True)
        (cfg_dir / "accounts.json").write_text(
            json.dumps(
                {
                    "accounts": [
                        {
                            "id": "acct-test",
                            "email": "test@example.com",
                            "name": "Test User",
                            "base": str(sync_dir),
                            "roots": [
                                {
                                    "id": "root",
                                    "kind": "my_drive",
                                    "local": str(sync_dir),
                                    "cloud_id": "root",
                                    "drive_id": "",
                                    "name": "My Drive",
                                    "mode": "two_way",
                                    "selection": [],
                                    "paused": False,
                                }
                            ],
                        }
                    ]
                }
            ),
            encoding="utf-8",
        )

        mock_daemon = MockCanopyDaemon(td_conn / "run" / "canopy.sock", sync_dir)
        mock_daemon.start()
        try:
            env_conn = make_env(td_conn)

            # 7. CLI status with connected daemon
            r_status_conn = run_cli(["status"], env_conn)
            check(
                "CLI status (connected daemon)",
                r_status_conn.returncode == 0
                and "test@example.com" in r_status_conn.stdout
                and "My Drive" in r_status_conn.stdout
                and "two_way" in r_status_conn.stdout,
                f"rc={r_status_conn.returncode}",
            )

            # 8. CLI preview with configured account
            r_prev_conn = run_cli(["preview"], env_conn)
            check(
                "CLI preview (configured account)",
                r_prev_conn.returncode == 0 and "My Drive" in r_prev_conn.stdout,
                f"rc={r_prev_conn.returncode}",
            )

            # Discover exact clickables first so coordinates never drift
            res_disc, out_disc = run_uiprobe(
                [
                    "wait 300",
                    "dump conn_init",
                    "clickables conn_clicks",
                    "quit",
                ],
                td_conn,
                "discover",
            )
            disc_dump = json.loads((out_disc / "conn_init.json").read_text()) if (out_disc / "conn_init.json").exists() else []
            disc_clicks = json.loads((out_disc / "conn_clicks.json").read_text()) if (out_disc / "conn_clicks.json").exists() else []

            act_pos = find_text_item(disc_dump, "Activity") or (130, 114)
            att_pos = find_text_item(disc_dump, "Needs Attention") or (130, 143)
            conf_pos = find_text_item(disc_dump, "Conflicts") or (130, 172)
            help_pos = find_clickable(disc_clicks, label_contains="Canopy Help") or (1000, 30)
            menu_pos = find_clickable(disc_clicks, label_contains="All menus") or (956, 30)
            drag_pos = find_clickable(disc_clicks, path_contains="ChromeTitleArea") or (550, 30)

            res_gui, out_gui = run_uiprobe(
                [
                    "wait 300",
                    f"click {act_pos[0]} {act_pos[1]}",
                    "wait 200",
                    "dump view_activity",
                    f"click {att_pos[0]} {att_pos[1]}",
                    "wait 200",
                    "dump view_attention",
                    f"click {conf_pos[0]} {conf_pos[1]}",
                    "wait 200",
                    "dump view_conflicts",
                    f"click {act_pos[0]} {act_pos[1]}",
                    "wait 150",
                    "dump view_activity_return",
                    f"click {help_pos[0]} {help_pos[1]}",
                    "wait 200",
                    "dump modal_help",
                    "key Escape",
                    "wait 200",
                    "dump modal_help_closed",
                    f"click {menu_pos[0]} {menu_pos[1]}",
                    "wait 200",
                    "dump app_menu_open",
                    "key Escape",
                    "wait 150",
                    "dump app_menu_closed",
                    f"press {drag_pos[0]} {drag_pos[1]}",
                    f"move {drag_pos[0] + 50} {drag_pos[1] + 15}",
                    f"release {drag_pos[0] + 50} {drag_pos[1] + 15}",
                    "wait 150",
                    "dump after_titlebar_drag",
                    "quit",
                ],
                td_conn,
                "connected_gui",
            )

            def load_texts(fname: str) -> tuple[list[str], list[str]]:
                p = out_gui / f"{fname}.json"
                if not p.exists():
                    return [], []
                d = json.loads(p.read_text())
                return collect_texts(d), collect_types(d)

            act_t, act_types = load_texts("view_activity")
            att_t, att_types = load_texts("view_attention")
            conf_t, conf_types = load_texts("view_conflicts")
            act_ret_t, act_ret_types = load_texts("view_activity_return")
            help_t, _ = load_texts("modal_help")
            help_closed_t, _ = load_texts("modal_help_closed")
            menu_t, _ = load_texts("app_menu_open")
            menu_closed_t, _ = load_texts("app_menu_closed")
            drag_t, _ = load_texts("after_titlebar_drag")

            # 9. Activity view renders
            check(
                "GUI Activity view renders",
                res_gui.returncode == 0
                and "ActivityView" in act_types
                and "EmptyState" not in act_types
                and any("notes.txt" in t or "Activity" in t for t in act_t),
                f"ActivityView={'ActivityView' in act_types}",
            )

            # 10. Needs Attention view switches & renders
            check(
                "GUI Needs Attention view switches & renders",
                res_gui.returncode == 0
                and "IssuesView" in att_types
                and any("broken.pdf" in t or "Permission denied" in t or "Needs Attention" in t for t in att_t),
                f"IssuesView={'IssuesView' in att_types}",
            )

            # 11. Conflicts view switches & renders
            check(
                "GUI Conflicts view switches & renders",
                res_gui.returncode == 0
                and "IssuesView" in conf_types
                and any("budget.xlsx" in t or "Conflicts" in t for t in conf_t)
                and conf_t != att_t,
                f"IssuesView={'IssuesView' in conf_types}, distinct_from_attention={conf_t != att_t}",
            )

            # 12. Return to Activity view cleanly
            check(
                "GUI Switch back to Activity view",
                res_gui.returncode == 0 and "ActivityView" in act_ret_types,
                f"ActivityView={'ActivityView' in act_ret_types}",
            )

            # 13. Canopy Help modal opens and closes cleanly
            check(
                "GUI Canopy Help modal opens",
                res_gui.returncode == 0
                and "Canopy Help" in help_t
                and "Keyboard Shortcuts" in help_t
                and "What canopy does" in help_t,
                f"texts={len(help_t)}",
            )
            check(
                "GUI Canopy Help modal closes cleanly (Escape)",
                res_gui.returncode == 0 and "What canopy does" not in help_closed_t,
                f"texts={len(help_closed_t)}",
            )

            # 14. AppMenu opens and closes cleanly
            check(
                "GUI AppMenu opens",
                res_gui.returncode == 0 and all(lbl in menu_t for lbl in ("Canopy", "Sync", "Go", "Help")),
                f"menu_items_present={all(lbl in menu_t for lbl in ('Canopy', 'Sync', 'Go', 'Help'))}",
            )
            check(
                "GUI AppMenu closes cleanly (Escape)",
                res_gui.returncode == 0 and "Sync" not in menu_closed_t,
                f"texts={len(menu_closed_t)}",
            )

            # 15. Titlebar drag keeps window intact and responsive
            check(
                "GUI Titlebar drag",
                res_gui.returncode == 0 and len(drag_t) > 0 and "Activity" in drag_t,
                f"texts={len(drag_t)}",
            )

            # 16. Clean close
            check(
                "GUI Clean close",
                res_empty.returncode == 0 and res_disc.returncode == 0 and res_gui.returncode == 0,
                f"rcs=({res_empty.returncode}, {res_disc.returncode}, {res_gui.returncode})",
            )
        finally:
            mock_daemon.stop()

    passed = sum(1 for _, ok, _ in results if ok)
    total = len(results)
    print(f"\nSUMMARY: {passed}/{total} checks passed")
    return 0 if passed == total else 1


if __name__ == "__main__":
    sys.exit(main())
