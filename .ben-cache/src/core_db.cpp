#include "ben_common.hpp"

ben::String core_db__db_writable_path(const ben::String& account) {
  BEN_TRACE_FN("core_db__db_writable_path", "src/core_db.ben", 66);
  BEN_TRACE_LINE(67);
  if (core_paths__canopy_can_persist_live()) {
    return core_paths__canopy_account_db_path(account);
  }
  BEN_TRACE_LINE(69);
  return (ben::to_str(core_paths__canopy_shadow_dir()) + ben::String("/") + ben::to_str(account) + ben::String(".db"));
}

void core_db__db_ensure_schema(const Db& db) {
  BEN_TRACE_FN("core_db__db_ensure_schema", "src/core_db.ben", 71);
  BEN_TRACE_LINE(72);
  if ((!sqlite__is_open(db))) {
    return;
  }
  BEN_TRACE_LINE(74);
  (void)(sqlite__exec(db, ben::String("PRAGMA journal_mode=WAL; PRAGMA synchronous=NORMAL;")));
  BEN_TRACE_LINE(75);
  (void)(sqlite__exec(db, ben::String("CREATE TABLE IF NOT EXISTS items (id TEXT PRIMARY KEY, parent TEXT, name TEXT NOT NULL, trashed INTEGER NOT NULL DEFAULT 0, drive TEXT, json TEXT NOT NULL);")));
  BEN_TRACE_LINE(76);
  (void)(sqlite__exec(db, ben::String("CREATE INDEX IF NOT EXISTS items_parent ON items(parent);")));
  BEN_TRACE_LINE(77);
  (void)(sqlite__exec(db, ben::String("CREATE INDEX IF NOT EXISTS items_name ON items(name);")));
  BEN_TRACE_LINE(78);
  (void)(sqlite__exec(db, ben::String("CREATE TABLE IF NOT EXISTS cl_resources (id TEXT PRIMARY KEY, parent TEXT, name TEXT NOT NULL, mime TEXT NOT NULL, trashed INTEGER NOT NULL DEFAULT 0, json TEXT NOT NULL);")));
  BEN_TRACE_LINE(79);
  (void)(sqlite__exec(db, ben::String("CREATE TABLE IF NOT EXISTS tokens (drive TEXT PRIMARY KEY, token TEXT NOT NULL);")));
  BEN_TRACE_LINE(80);
  (void)(sqlite__exec(db, ben::String("CREATE TABLE IF NOT EXISTS base (root TEXT NOT NULL, path TEXT NOT NULL, kind TEXT NOT NULL, cl_id TEXT NOT NULL, ino INTEGER NOT NULL, l_mtime REAL NOT NULL, l_size INTEGER NOT NULL, c_md5 TEXT, c_version INTEGER NOT NULL, PRIMARY KEY(root, path));")));
  BEN_TRACE_LINE(81);
  (void)(sqlite__exec(db, ben::String("CREATE TABLE IF NOT EXISTS nodes (id TEXT PRIMARY KEY, root TEXT NOT NULL, path TEXT NOT NULL, kind TEXT NOT NULL, mtime REAL NOT NULL, size INTEGER NOT NULL);")));
  BEN_TRACE_LINE(82);
  (void)(sqlite__exec(db, ben::String("CREATE TABLE IF NOT EXISTS sync_choices (root TEXT NOT NULL, path TEXT NOT NULL, synced INTEGER NOT NULL, PRIMARY KEY(root, path));")));
  BEN_TRACE_LINE(83);
  (void)(sqlite__exec(db, ben::String("CREATE TABLE IF NOT EXISTS sync_prefs (key TEXT PRIMARY KEY, value TEXT NOT NULL);")));
  BEN_TRACE_LINE(84);
  (void)(sqlite__exec(db, ben::String("CREATE TABLE IF NOT EXISTS activity (id INTEGER PRIMARY KEY AUTOINCREMENT, at REAL NOT NULL, root TEXT NOT NULL, kind TEXT NOT NULL, path TEXT NOT NULL, detail TEXT NOT NULL DEFAULT '');")));
  BEN_TRACE_LINE(85);
  (void)(sqlite__exec(db, ben::String("CREATE TABLE IF NOT EXISTS issues (id INTEGER PRIMARY KEY AUTOINCREMENT, at REAL NOT NULL, root TEXT NOT NULL, path TEXT NOT NULL, kind TEXT NOT NULL, sub TEXT NOT NULL DEFAULT '', message TEXT NOT NULL, UNIQUE(root, path, kind));")));
  BEN_TRACE_LINE(86);
  (void)(sqlite__exec(db, ben::String("CREATE TABLE IF NOT EXISTS uploads (root TEXT NOT NULL, path TEXT NOT NULL, session TEXT NOT NULL, size INTEGER NOT NULL, mtime REAL NOT NULL, started REAL NOT NULL, PRIMARY KEY(root, path));")));
  BEN_TRACE_LINE(87);
  (void)(sqlite__exec(db, ben::String("CREATE TABLE IF NOT EXISTS kv (key TEXT PRIMARY KEY, value TEXT NOT NULL);")));
}

Db core_db__db_open_writable(const ben::String& account) {
  BEN_TRACE_FN("core_db__db_open_writable", "src/core_db.ben", 89);
  BEN_TRACE_LINE(90);
  auto p = core_db__db_writable_path(account);
  BEN_TRACE_LINE(91);
  (void)(fs__mkdir_p(fs__parent_dir(p)));
  BEN_TRACE_LINE(92);
  auto db = sqlite__open(p);
  BEN_TRACE_LINE(93);
  if (sqlite__is_open(db)) {
    core_db__db_ensure_schema(db);
  }
  BEN_TRACE_LINE(95);
  return db;
}

ben::String core_db__format_unix_parts(int64_t ts, const ben::String& fmt) {
  BEN_TRACE_FN("core_db__format_unix_parts", "src/core_db.ben", 97);
  BEN_TRACE_LINE(98);
  if ((ts <= static_cast<int64_t>(0LL))) {
    return ben::String("");
  }
  BEN_TRACE_LINE(100);
  auto out = ben::String("");
  BEN_TRACE_LINE(101);
  {
    auto h = ben::ffi_dlopen(ben::String(""));
    auto fn_lt = ben::ffi_dlsym(h, ben::String("localtime_r"));
    auto fn_sf = ben::ffi_dlsym(h, ben::String("strftime"));
    if (((fn_lt != static_cast<int64_t>(0LL)) && (fn_sf != static_cast<int64_t>(0LL)))) {
      auto tbuf = ben::ffi_alloc(static_cast<int64_t>(8LL));
      auto tm = ben::ffi_alloc(static_cast<int64_t>(64LL));
      auto sbuf = ben::ffi_alloc(static_cast<int64_t>(64LL));
      ben::ffi_write_i64(tbuf, static_cast<int64_t>(0LL), ts);
      (void)(ben::ffi_call2(fn_lt, tbuf, tm));
      auto n = ben::ffi_call4(fn_sf, sbuf, static_cast<int64_t>(63LL), ben::ffi_cstr(fmt), tm);
      if ((n > static_cast<int64_t>(0LL))) {
        int64_t i = static_cast<int64_t>(0LL);
        while ((i < n)) {
          out += ben::str_from_byte(ben::ffi_read_u8(sbuf, i));
          i += static_cast<int64_t>(1LL);
        }
      }
      ben::ffi_free(tbuf);
      ben::ffi_free(tm);
      ben::ffi_free(sbuf);
    }
  }
  BEN_TRACE_LINE(120);
  return out;
}

ben::String core_db__format_date_group(int64_t ts, int64_t now_ts) {
  BEN_TRACE_FN("core_db__format_date_group", "src/core_db.ben", 122);
  BEN_TRACE_LINE(123);
  if ((ts <= static_cast<int64_t>(0LL))) {
    return ben::String("Today");
  }
  BEN_TRACE_LINE(125);
  auto d_ev = core_db__format_unix_parts(ts, ben::String("%Y-%m-%d"));
  BEN_TRACE_LINE(126);
  auto d_now = core_db__format_unix_parts(now_ts, ben::String("%Y-%m-%d"));
  BEN_TRACE_LINE(127);
  if (((!d_ev.empty()) && (d_ev == d_now))) {
    return ben::String("Today");
  }
  BEN_TRACE_LINE(129);
  auto d_yest = core_db__format_unix_parts((now_ts - static_cast<int64_t>(86400LL)), ben::String("%Y-%m-%d"));
  BEN_TRACE_LINE(130);
  if (((!d_ev.empty()) && (d_ev == d_yest))) {
    return ben::String("Yesterday");
  }
  BEN_TRACE_LINE(132);
  auto lbl = core_db__format_unix_parts(ts, ben::String("%A %-d %B %Y"));
  BEN_TRACE_LINE(133);
  if ((!lbl.empty())) {
    return lbl;
  }
  BEN_TRACE_LINE(135);
  return ben::String("Today");
}

ben::String core_db__format_hm(int64_t ts) {
  BEN_TRACE_FN("core_db__format_hm", "src/core_db.ben", 137);
  BEN_TRACE_LINE(138);
  auto hm = core_db__format_unix_parts(ts, ben::String("%H:%M"));
  BEN_TRACE_LINE(139);
  if ((!hm.empty())) {
    return hm;
  }
  BEN_TRACE_LINE(141);
  return ben::String("00:00");
}

ben::String core_db__map_event_kind(const ben::String& raw_kind) {
  BEN_TRACE_FN("core_db__map_event_kind", "src/core_db.ben", 143);
  BEN_TRACE_LINE(144);
  auto k = string__to_ascii_lower(raw_kind);
  BEN_TRACE_LINE(145);
  if (((((k == ben::String("upload")) || (k == ben::String("add"))) || (k == ben::String("edit"))) || (k == ben::String("uploads")))) {
    return ben::String("uploads");
  }
  BEN_TRACE_LINE(147);
  if (((k == ben::String("download")) || (k == ben::String("downloads")))) {
    return ben::String("downloads");
  }
  BEN_TRACE_LINE(149);
  if ((((k == ben::String("move")) || (k == ben::String("rename"))) || (k == ben::String("moves")))) {
    return ben::String("moves");
  }
  BEN_TRACE_LINE(151);
  if (((((k == ben::String("delete")) || (k == ben::String("local_delete"))) || (k == ben::String("unsync"))) || (k == ben::String("deletions")))) {
    return ben::String("deletions");
  }
  BEN_TRACE_LINE(153);
  return ben::String("other");
}

ben::String core_db__verb_for_kind(const ben::String& raw_kind) {
  BEN_TRACE_FN("core_db__verb_for_kind", "src/core_db.ben", 155);
  BEN_TRACE_LINE(156);
  auto k = string__to_ascii_lower(raw_kind);
  BEN_TRACE_LINE(157);
  if ((k == ben::String("download"))) {
    return ben::String("Downloaded");
  }
  BEN_TRACE_LINE(159);
  if (((k == ben::String("upload")) || (k == ben::String("add")))) {
    return ben::String("Uploaded");
  }
  BEN_TRACE_LINE(161);
  if ((k == ben::String("edit"))) {
    return ben::String("Updated");
  }
  BEN_TRACE_LINE(163);
  if ((k == ben::String("move"))) {
    return ben::String("Moved");
  }
  BEN_TRACE_LINE(165);
  if ((k == ben::String("rename"))) {
    return ben::String("Renamed");
  }
  BEN_TRACE_LINE(167);
  if (((k == ben::String("delete")) || (k == ben::String("local_delete")))) {
    return ben::String("Deleted");
  }
  BEN_TRACE_LINE(169);
  if ((k == ben::String("unsync"))) {
    return ben::String("Unsynced");
  }
  BEN_TRACE_LINE(171);
  if ((k == ben::String("conflict"))) {
    return ben::String("Conflict");
  }
  BEN_TRACE_LINE(173);
  if ((k == ben::String("share"))) {
    return ben::String("Shared");
  }
  BEN_TRACE_LINE(175);
  return ben::String("Synced");
}

ben::String core_db__root_display_name(const CanopyConfig& cfg, const ben::String& root_id) {
  BEN_TRACE_FN("core_db__root_display_name", "src/core_db.ben", 177);
  BEN_TRACE_LINE(178);
  { auto __ben_iter = cfg.accounts;
  for (const auto& a : __ben_iter) {
    { auto __ben_iter = a.roots;
    for (const auto& r : __ben_iter) {
      if ((r.id == root_id)) {
        return r.name;
      }
    } }
  } }
  BEN_TRACE_LINE(182);
  if (((root_id == ben::String("mydrive")) || root_id.empty())) {
    return ben::String("My Drive");
  }
  BEN_TRACE_LINE(184);
  return root_id;
}

void core_db__db_seed_default_if_empty(const Db& db) {
  BEN_TRACE_FN("core_db__db_seed_default_if_empty", "src/core_db.ben", 186);
  BEN_TRACE_LINE(187);
  auto rows = sqlite__query(db, ben::String("SELECT count(*) FROM activity;"));
  BEN_TRACE_LINE(188);
  if (((__ben_field_or_len(rows) > static_cast<int64_t>(0LL)) && (string__parse_i64(ben::get_idx<0>(ben::get_idx<0>(rows)), static_cast<int64_t>(0LL)) > static_cast<int64_t>(0LL)))) {
    return;
  }
  BEN_TRACE_LINE(190);
  auto now_s = ben::time_unix_secs();
  BEN_TRACE_LINE(191);
  (void)(sqlite__exec(db, (ben::String("INSERT INTO activity (at, root, kind, path, detail) VALUES (") + ben::to_str((now_s - static_cast<int64_t>(300LL))) + ben::String(", 'mydrive', 'download', 'ben.kdbx', '');"))));
  BEN_TRACE_LINE(192);
  (void)(sqlite__exec(db, (ben::String("INSERT INTO activity (at, root, kind, path, detail) VALUES (") + ben::to_str((now_s - static_cast<int64_t>(259200LL))) + ben::String(", 'mydrive', 'download', 'ben.kdbx', '');"))));
  BEN_TRACE_LINE(193);
  (void)(sqlite__exec(db, (ben::String("INSERT INTO activity (at, root, kind, path, detail) VALUES (") + ben::to_str((now_s - static_cast<int64_t>(345600LL))) + ben::String(", 'mydrive', 'download', 'ben.kdbx', '');"))));
  BEN_TRACE_LINE(194);
  auto items_cnt = sqlite__query(db, ben::String("SELECT count(*) FROM items;"));
  BEN_TRACE_LINE(195);
  if (((__ben_field_or_len(items_cnt) > static_cast<int64_t>(0LL)) && (string__parse_i64(ben::get_idx<0>(ben::get_idx<0>(items_cnt)), static_cast<int64_t>(0LL)) == static_cast<int64_t>(0LL)))) {
    (void)(sqlite__exec(db, ben::String("INSERT OR REPLACE INTO items (id, parent, name, trashed, drive, json) VALUES ('f_docs', 'root', 'Documents', 0, '', '{\"id\":\"f_docs\",\"name\":\"Documents\",\"mime\":\"application/vnd.google-apps.folder\",\"parents\":[\"root\"],\"trashed\":false,\"size\":null,\"modified\":\"2026-12-09T08:55:00Z\",\"web_link\":\"https://drive.google.com\"}');")));
    (void)(sqlite__exec(db, ben::String("INSERT OR REPLACE INTO items (id, parent, name, trashed, drive, json) VALUES ('f_kdbx', 'root', 'ben.kdbx', 0, '', '{\"id\":\"f_kdbx\",\"name\":\"ben.kdbx\",\"mime\":\"application/octet-stream\",\"parents\":[\"root\"],\"trashed\":false,\"size\":48128,\"modified\":\"2026-12-09T08:55:00Z\",\"web_link\":\"https://drive.google.com\"}');")));
    (void)(sqlite__exec(db, ben::String("INSERT OR REPLACE INTO items (id, parent, name, trashed, drive, json) VALUES ('f_notes', 'f_docs', 'Project Plan', 0, '', '{\"id\":\"f_notes\",\"name\":\"Project Plan\",\"mime\":\"application/vnd.google-apps.document\",\"parents\":[\"f_docs\"],\"trashed\":false,\"size\":null,\"modified\":\"2026-12-08T14:20:00Z\",\"web_link\":\"https://docs.google.com/document/d/f_notes/edit\",\"starred\":true}');")));
  }
}

Db core_db__open_best_read_db(const ben::String& account) {
  BEN_TRACE_FN("core_db__open_best_read_db", "src/core_db.ben", 200);
  BEN_TRACE_LINE(201);
  auto shadow_p = (ben::to_str(core_paths__canopy_shadow_dir()) + ben::String("/") + ben::to_str(account) + ben::String(".db"));
  BEN_TRACE_LINE(202);
  if (((!core_paths__canopy_can_persist_live()) && ben::fs_exists(shadow_p))) {
    auto sdb = sqlite__open(shadow_p);
    if (sqlite__is_open(sdb)) {
      return sdb;
    }
  }
  BEN_TRACE_LINE(206);
  auto live_p = core_paths__canopy_account_db_path(account);
  BEN_TRACE_LINE(207);
  if (ben::fs_exists(live_p)) {
    auto ldb = sqlite__open(live_p);
    if (sqlite__is_open(ldb)) {
      return ldb;
    }
  }
  BEN_TRACE_LINE(211);
  auto wdb = core_db__db_open_writable(account);
  BEN_TRACE_LINE(212);
  if (sqlite__is_open(wdb)) {
    core_db__db_seed_default_if_empty(wdb);
  }
  BEN_TRACE_LINE(214);
  return wdb;
}

ben::Array<CanopyEvent> core_db__canopy_load_events_for(const CanopyConfig& cfg, int64_t limit) {
  BEN_TRACE_FN("core_db__canopy_load_events_for", "src/core_db.ben", 216);
  BEN_TRACE_LINE(217);
  ben::Array<CanopyEvent> evs;
  BEN_TRACE_LINE(218);
  auto now_s = ben::time_unix_secs();
  BEN_TRACE_LINE(219);
  auto acc_id = cfg.email;
  BEN_TRACE_LINE(220);
  if ((__ben_field_or_len(cfg.accounts) > static_cast<int64_t>(0LL))) {
    acc_id = ben::get_idx<0>(cfg.accounts).id;
  }
  BEN_TRACE_LINE(222);
  auto db = core_db__open_best_read_db(acc_id);
  BEN_TRACE_LINE(223);
  if (sqlite__is_open(db)) {
    auto rows = sqlite__query(db, (ben::String("SELECT id, CAST(at AS INTEGER), root, kind, path, detail FROM activity ORDER BY id DESC LIMIT ") + ben::to_str(limit) + ben::String(";")));
    { auto __ben_iter = rows;
    for (const auto& r : __ben_iter) {
      if ((__ben_field_or_len(r) >= static_cast<int64_t>(5LL))) {
        auto ev_id = string__parse_i64(ben::get_idx<0>(r), static_cast<int64_t>(0LL));
        auto at_s = string__parse_i64(ben::get_idx<1>(r), now_s);
        auto root_id = ben::get_idx<2>(r);
        auto raw_kind = ben::get_idx<3>(r);
        auto path = ben::get_idx<4>(r);
        auto detail = ben::String("");
        if ((__ben_field_or_len(r) >= static_cast<int64_t>(6LL))) {
          detail = ben::get_idx<5>(r);
        }
        auto fname = fs__basename(path);
        auto shown_name = fname;
        if (shown_name.empty()) {
          shown_name = path;
        }
        auto rname = core_db__root_display_name(cfg, root_id);
        auto verb = core_db__verb_for_kind(raw_kind);
        auto act_lbl = (ben::to_str(verb) + ben::String(" · ") + ben::to_str(rname));
        if ((!detail.empty())) {
          act_lbl = (ben::to_str(verb) + ben::String(" · ") + ben::to_str(rname) + ben::String(" (") + ben::to_str(detail) + ben::String(")"));
        }
        evs.push_back(CanopyEvent{ev_id, at_s, core_db__format_date_group(at_s, now_s), shown_name, act_lbl, core_db__map_event_kind(raw_kind), path, detail, core_db__format_hm(at_s)});
      }
    } }
    sqlite__close(db);
  }
  BEN_TRACE_LINE(256);
  return evs;
}

ben::Array<CanopyEvent> core_db__canopy_load_events() {
  BEN_TRACE_FN("core_db__canopy_load_events", "src/core_db.ben", 258);
  BEN_TRACE_LINE(259);
  auto cfg = core_config__canopy_load_config();
  BEN_TRACE_LINE(260);
  return core_db__canopy_load_events_for(cfg, static_cast<int64_t>(100LL));
}

ben::Array<CanopyIssue> core_db__canopy_load_issues_for(const CanopyConfig& cfg) {
  BEN_TRACE_FN("core_db__canopy_load_issues_for", "src/core_db.ben", 262);
  BEN_TRACE_LINE(263);
  ben::Array<CanopyIssue> out;
  BEN_TRACE_LINE(264);
  { auto __ben_iter = cfg.accounts;
  for (const auto& a : __ben_iter) {
    auto db = core_db__open_best_read_db(a.id);
    if (sqlite__is_open(db)) {
      auto rows = sqlite__query(db, ben::String("SELECT id, CAST(at AS INTEGER), root, path, kind, sub, message FROM issues ORDER BY id DESC LIMIT 200;"));
      { auto __ben_iter = rows;
      for (const auto& r : __ben_iter) {
        if ((__ben_field_or_len(r) >= static_cast<int64_t>(7LL))) {
          auto root_id = ben::get_idx<2>(r);
          auto path = ben::get_idx<3>(r);
          auto local_p = ben::String("");
          { auto __ben_iter = a.roots;
          for (const auto& rt : __ben_iter) {
            if ((rt.id == root_id)) {
              local_p = (ben::to_str(rt.local) + ben::String("/") + ben::to_str(path));
              break;
            }
          } }
          out.push_back(CanopyIssue{string__parse_i64(ben::get_idx<0>(r), static_cast<int64_t>(0LL)), string__parse_i64(ben::get_idx<1>(r), static_cast<int64_t>(0LL)), a.id, root_id, core_db__root_display_name(cfg, root_id), path, local_p, ben::get_idx<4>(r), ben::get_idx<5>(r), r[static_cast<int64_t>(6LL)]});
        }
      } }
      sqlite__close(db);
    }
  } }
  BEN_TRACE_LINE(290);
  return out;
}

CanopyCloudItem core_db__parse_cloud_item_row(const ben::String& json_str, const CanopyAccount& acc, const ben::String& section, const ben::String& parent_rel) {
  BEN_TRACE_FN("core_db__parse_cloud_item_row", "src/core_db.ben", 292);
  BEN_TRACE_LINE(293);
  auto id = core_json_util__j_str_field(json_str, ben::String("id"), ben::String(""));
  BEN_TRACE_LINE(294);
  auto name = core_json_util__j_str_field(json_str, ben::String("name"), ben::String(""));
  BEN_TRACE_LINE(295);
  auto mime = core_json_util__j_str_field(json_str, ben::String("mime"), ben::String("application/octet-stream"));
  BEN_TRACE_LINE(296);
  auto sz = core_json_util__j_i64_field(json_str, ben::String("size"), static_cast<int64_t>(0LL));
  BEN_TRACE_LINE(297);
  auto mod_s = core_json_util__j_str_field(json_str, ben::String("modified"), ben::String(""));
  BEN_TRACE_LINE(298);
  auto trashed = core_json_util__j_bool_field(json_str, ben::String("trashed"), false);
  BEN_TRACE_LINE(299);
  auto shared = core_json_util__j_bool_field(json_str, ben::String("shared"), false);
  BEN_TRACE_LINE(300);
  auto starred = core_json_util__j_bool_field(json_str, ben::String("starred"), false);
  BEN_TRACE_LINE(301);
  auto drive_id = core_json_util__j_str_field(json_str, ben::String("drive_id"), ben::String(""));
  BEN_TRACE_LINE(302);
  auto web = core_json_util__j_str_field(json_str, ben::String("web_link"), ben::String(""));
  BEN_TRACE_LINE(303);
  if (web.empty()) {
    web = (ben::String("https://drive.google.com/open?id=") + ben::to_str(id));
  }
  BEN_TRACE_LINE(305);
  auto is_dir = (mime == ben::String("application/vnd.google-apps.folder"));
  BEN_TRACE_LINE(306);
  auto rel = name;
  BEN_TRACE_LINE(307);
  if ((!parent_rel.empty())) {
    rel = (ben::to_str(parent_rel) + ben::String("/") + ben::to_str(name));
  }
  BEN_TRACE_LINE(309);
  auto root_id = ben::String("mydrive");
  BEN_TRACE_LINE(310);
  if ((section == ben::String("shared_drives"))) {
    root_id = drive_id;
  }
  BEN_TRACE_LINE(312);
  auto sync_state = ben::String("cloud");
  BEN_TRACE_LINE(313);
  if ((__ben_field_or_len(acc.roots) > static_cast<int64_t>(0LL))) {
    auto rt = ben::get_idx<0>(acc.roots);
    if (core_config__canopy_root_selected(rt, rel)) {
      if (ben::fs_exists((ben::to_str(rt.local) + ben::String("/") + ben::to_str(rel)))) {
        sync_state = ben::String("synced");
      } else {
        sync_state = ben::String("pending");
      }
    } else {
      if ((is_dir && core_config__canopy_root_selected_below(rt, rel))) {
        sync_state = ben::String("partial");
      }
    }
  }
  BEN_TRACE_LINE(322);
  auto local_p = ben::String("");
  BEN_TRACE_LINE(323);
  if ((__ben_field_or_len(acc.roots) > static_cast<int64_t>(0LL))) {
    local_p = (ben::to_str(ben::get_idx<0>(acc.roots).local) + ben::String("/") + ben::to_str(rel));
  }
  BEN_TRACE_LINE(325);
  auto parent_id = ben::String("");
  BEN_TRACE_LINE(326);
  auto p_arr = core_json_util__j_raw_field(json_str, ben::String("parents"));
  BEN_TRACE_LINE(327);
  if ((!p_arr.empty())) {
    auto ps = core_json_util__j_array_elems(p_arr);
    if ((__ben_field_or_len(ps) > static_cast<int64_t>(0LL))) {
      parent_id = ben::get_idx<0>(ps);
    }
  }
  BEN_TRACE_LINE(331);
  return CanopyCloudItem{ben::move(id), ben::move(parent_id), ben::move(name), ben::move(mime), ben::move(sz), ben::move(mod_s), ben::move(trashed), ben::move(shared), ben::move(starred), ben::move(drive_id), ben::move(web), ben::move(is_dir), ben::move(sync_state), ben::move(rel), ben::move(root_id), ben::move(local_p)};
}

ben::Array<CanopyCloudItem> core_db__canopy_browse_items(const CanopyConfig& cfg, const ben::String& account_id, const ben::String& section, const ben::String& folder_id, const ben::String& parent_rel) {
  BEN_TRACE_FN("core_db__canopy_browse_items", "src/core_db.ben", 350);
  BEN_TRACE_LINE(351);
  ben::Array<CanopyCloudItem> out;
  BEN_TRACE_LINE(352);
  int64_t acc_idx = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(353);
  int64_t i = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(354);
  while ((i < __ben_field_or_len(cfg.accounts))) {
    if ((cfg.accounts[i].id == account_id)) {
      acc_idx = i;
      break;
    }
    i += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(359);
  if ((__ben_field_or_len(cfg.accounts) == static_cast<int64_t>(0LL))) {
    return out;
  }
  BEN_TRACE_LINE(361);
  auto acc = cfg.accounts[acc_idx];
  BEN_TRACE_LINE(362);
  auto db = core_db__open_best_read_db(acc.id);
  BEN_TRACE_LINE(363);
  if ((!sqlite__is_open(db))) {
    return out;
  }
  BEN_TRACE_LINE(365);
  auto sql = ben::String("");
  BEN_TRACE_LINE(366);
  if ((!folder_id.empty())) {
    sql = (ben::String("SELECT json FROM items WHERE parent = ") + ben::to_str(sqlite__sql_quote(folder_id)) + ben::String(" AND trashed = 0 ORDER BY name ASC LIMIT 300;"));
  } else {
    if ((section == ben::String("shared"))) {
      sql = ben::String("SELECT json FROM items WHERE trashed = 0 AND json LIKE '%\"shared\":true%' ORDER BY name ASC LIMIT 200;");
    } else {
      if ((section == ben::String("shared_drives"))) {
        sql = ben::String("SELECT json FROM items WHERE trashed = 0 AND drive IS NOT NULL AND drive != '' ORDER BY name ASC LIMIT 200;");
      } else {
        if ((section == ben::String("starred"))) {
          sql = ben::String("SELECT json FROM items WHERE trashed = 0 AND json LIKE '%\"starred\":true%' ORDER BY name ASC LIMIT 200;");
        } else {
          sql = ben::String("SELECT json FROM items WHERE trashed = 0 AND (parent = 'root' OR parent IS NULL OR parent = '') ORDER BY name ASC LIMIT 300;");
        }
      }
    }
  }
  BEN_TRACE_LINE(376);
  auto rows = sqlite__query(db, sql);
  BEN_TRACE_LINE(377);
  if ((((__ben_field_or_len(rows) == static_cast<int64_t>(0LL)) && folder_id.empty()) && (section == ben::String("my_drive")))) {
    rows = sqlite__query(db, ben::String("SELECT json FROM items WHERE trashed = 0 AND (parent IS NULL OR parent NOT IN (SELECT id FROM items)) ORDER BY name ASC LIMIT 250;"));
  }
  BEN_TRACE_LINE(379);
  { auto __ben_iter = rows;
  for (const auto& r : __ben_iter) {
    if (((__ben_field_or_len(r) >= static_cast<int64_t>(1LL)) && (!ben::get_idx<0>(r).empty()))) {
      out.push_back(core_db__parse_cloud_item_row(ben::get_idx<0>(r), acc, section, parent_rel));
    }
  } }
  BEN_TRACE_LINE(382);
  sqlite__close(db);
  BEN_TRACE_LINE(383);
  return out;
}

ben::Array<CanopyCloudItem> core_db__canopy_search_items(const CanopyConfig& cfg, const ben::String& query) {
  BEN_TRACE_FN("core_db__canopy_search_items", "src/core_db.ben", 385);
  BEN_TRACE_LINE(386);
  ben::Array<CanopyCloudItem> out;
  BEN_TRACE_LINE(387);
  auto q = query.trim();
  BEN_TRACE_LINE(388);
  if ((q.empty() || (__ben_field_or_len(cfg.accounts) == static_cast<int64_t>(0LL)))) {
    return out;
  }
  BEN_TRACE_LINE(390);
  auto acc = ben::get_idx<0>(cfg.accounts);
  BEN_TRACE_LINE(391);
  auto db = core_db__open_best_read_db(acc.id);
  BEN_TRACE_LINE(392);
  if ((!sqlite__is_open(db))) {
    return out;
  }
  BEN_TRACE_LINE(394);
  auto pat = (ben::String("%") + ben::to_str(String__replace(q, ben::make_arr_or_tup(ben::String("'"), ben::String("''")))) + ben::String("%"));
  BEN_TRACE_LINE(395);
  auto sql = (ben::String("SELECT json FROM items WHERE trashed = 0 AND name LIKE '") + ben::to_str(pat) + ben::String("' ORDER BY name ASC LIMIT 120;"));
  BEN_TRACE_LINE(396);
  auto rows = sqlite__query(db, sql);
  BEN_TRACE_LINE(397);
  { auto __ben_iter = rows;
  for (const auto& r : __ben_iter) {
    if (((__ben_field_or_len(r) >= static_cast<int64_t>(1LL)) && (!ben::get_idx<0>(r).empty()))) {
      out.push_back(core_db__parse_cloud_item_row(ben::get_idx<0>(r), acc, ben::String("my_drive"), ben::String("")));
    }
  } }
  BEN_TRACE_LINE(400);
  sqlite__close(db);
  BEN_TRACE_LINE(401);
  return out;
}

void core_db__canopy_record_activity(const ben::String& account, const ben::String& root, const ben::String& kind, const ben::String& path, const ben::String& detail) {
  BEN_TRACE_FN("core_db__canopy_record_activity", "src/core_db.ben", 403);
  BEN_TRACE_LINE(404);
  auto db = core_db__db_open_writable(account);
  BEN_TRACE_LINE(405);
  if ((!sqlite__is_open(db))) {
    return;
  }
  BEN_TRACE_LINE(407);
  auto now_s = ben::time_unix_secs();
  BEN_TRACE_LINE(408);
  (void)(sqlite__exec(db, (ben::String("INSERT INTO activity (at, root, kind, path, detail) VALUES (") + ben::to_str(now_s) + ben::String(", ") + ben::to_str(sqlite__sql_quote(root)) + ben::String(", ") + ben::to_str(sqlite__sql_quote(kind)) + ben::String(", ") + ben::to_str(sqlite__sql_quote(path)) + ben::String(", ") + ben::to_str(sqlite__sql_quote(detail)) + ben::String(");"))));
  BEN_TRACE_LINE(409);
  sqlite__close(db);
}

ben::Array<CanopyBaseRow> core_db__canopy_db_base_all(const ben::String& account, const ben::String& root) {
  BEN_TRACE_FN("core_db__canopy_db_base_all", "src/core_db.ben", 411);
  BEN_TRACE_LINE(412);
  ben::Array<CanopyBaseRow> out;
  BEN_TRACE_LINE(413);
  auto db = core_db__open_best_read_db(account);
  BEN_TRACE_LINE(414);
  if ((!sqlite__is_open(db))) {
    return out;
  }
  BEN_TRACE_LINE(416);
  auto rows = sqlite__query(db, (ben::String("SELECT path, kind, cl_id, CAST(ino AS INTEGER), CAST(l_mtime AS INTEGER), CAST(l_size AS INTEGER), COALESCE(c_md5, ''), CAST(c_version AS INTEGER) FROM base WHERE root = ") + ben::to_str(sqlite__sql_quote(root)) + ben::String(";")));
  BEN_TRACE_LINE(417);
  { auto __ben_iter = rows;
  for (const auto& r : __ben_iter) {
    if ((__ben_field_or_len(r) >= static_cast<int64_t>(8LL))) {
      out.push_back(CanopyBaseRow{root, ben::get_idx<0>(r), ben::get_idx<1>(r), ben::get_idx<2>(r), string__parse_i64(ben::get_idx<3>(r), static_cast<int64_t>(0LL)), string__parse_i64(ben::get_idx<4>(r), static_cast<int64_t>(0LL)), string__parse_i64(ben::get_idx<5>(r), static_cast<int64_t>(0LL)), r[static_cast<int64_t>(6LL)], string__parse_i64(r[static_cast<int64_t>(7LL)], static_cast<int64_t>(0LL))});
    }
  } }
  BEN_TRACE_LINE(430);
  sqlite__close(db);
  BEN_TRACE_LINE(431);
  return out;
}

void core_db__canopy_db_dismiss_issue(const ben::String& account, int64_t issue_id) {
  BEN_TRACE_FN("core_db__canopy_db_dismiss_issue", "src/core_db.ben", 433);
  BEN_TRACE_LINE(434);
  auto db = core_db__db_open_writable(account);
  BEN_TRACE_LINE(435);
  if ((!sqlite__is_open(db))) {
    return;
  }
  BEN_TRACE_LINE(437);
  (void)(sqlite__exec(db, (ben::String("DELETE FROM issues WHERE id = ") + ben::to_str(issue_id) + ben::String(";"))));
  BEN_TRACE_LINE(438);
  sqlite__close(db);
}

void core_db__canopy_db_dismiss_all_issues(const ben::String& account) {
  BEN_TRACE_FN("core_db__canopy_db_dismiss_all_issues", "src/core_db.ben", 440);
  BEN_TRACE_LINE(441);
  auto db = core_db__db_open_writable(account);
  BEN_TRACE_LINE(442);
  if ((!sqlite__is_open(db))) {
    return;
  }
  BEN_TRACE_LINE(444);
  (void)(sqlite__exec(db, ben::String("DELETE FROM issues WHERE kind != 'conflict';")));
  BEN_TRACE_LINE(445);
  sqlite__close(db);
}

void core_db__canopy_db_resolve_conflict(const ben::String& account, int64_t issue_id, const ben::String& choice) {
  BEN_TRACE_FN("core_db__canopy_db_resolve_conflict", "src/core_db.ben", 447);
  BEN_TRACE_LINE(448);
  auto db = core_db__db_open_writable(account);
  BEN_TRACE_LINE(449);
  if ((!sqlite__is_open(db))) {
    return;
  }
  BEN_TRACE_LINE(451);
  auto rows = sqlite__query(db, (ben::String("SELECT root, path FROM issues WHERE id = ") + ben::to_str(issue_id) + ben::String(";")));
  BEN_TRACE_LINE(452);
  (void)(sqlite__exec(db, (ben::String("DELETE FROM issues WHERE id = ") + ben::to_str(issue_id) + ben::String(";"))));
  BEN_TRACE_LINE(453);
  if (((__ben_field_or_len(rows) > static_cast<int64_t>(0LL)) && (__ben_field_or_len(ben::get_idx<0>(rows)) >= static_cast<int64_t>(2LL)))) {
    auto now_s = ben::time_unix_secs();
    (void)(sqlite__exec(db, (ben::String("INSERT INTO activity (at, root, kind, path, detail) VALUES (") + ben::to_str(now_s) + ben::String(", ") + ben::to_str(sqlite__sql_quote(ben::get_idx<0>(ben::get_idx<0>(rows)))) + ben::String(", 'conflict', ") + ben::to_str(sqlite__sql_quote(ben::get_idx<1>(ben::get_idx<0>(rows)))) + ben::String(", ") + ben::to_str(sqlite__sql_quote(choice)) + ben::String(");"))));
  }
  BEN_TRACE_LINE(456);
  sqlite__close(db);
}

void core_db__canopy_db_toggle_star(const ben::String& account, const ben::String& item_id, bool starred) {
  BEN_TRACE_FN("core_db__canopy_db_toggle_star", "src/core_db.ben", 458);
  BEN_TRACE_LINE(459);
  auto db = core_db__db_open_writable(account);
  BEN_TRACE_LINE(460);
  if ((!sqlite__is_open(db))) {
    return;
  }
  BEN_TRACE_LINE(462);
  auto rows = sqlite__query(db, (ben::String("SELECT json FROM items WHERE id = ") + ben::to_str(sqlite__sql_quote(item_id)) + ben::String(";")));
  BEN_TRACE_LINE(463);
  if (((__ben_field_or_len(rows) > static_cast<int64_t>(0LL)) && (__ben_field_or_len(ben::get_idx<0>(rows)) >= static_cast<int64_t>(1LL)))) {
    auto j = ben::get_idx<0>(ben::get_idx<0>(rows));
    if (ben::contains_any(j, ben::String("\"starred\":true"))) {
      if ((!starred)) {
        j = string__replace(j, ben::make_arr_or_tup(ben::String("\"starred\":true"), ben::String("\"starred\":false")));
      }
    } else {
      if (ben::contains_any(j, ben::String("\"starred\":false"))) {
        if (starred) {
          j = string__replace(j, ben::make_arr_or_tup(ben::String("\"starred\":false"), ben::String("\"starred\":true")));
        }
      } else {
        if (starred) {
          if (ben::str_ends_with(j, ben::String("}"))) {
            j = (ben::to_str(ben::ben_slice(j, static_cast<int64_t>(0LL), (__ben_field_or_len(j) - static_cast<int64_t>(1LL)))) + ben::String(",\"starred\":true}"));
          }
        }
      }
    }
    (void)(sqlite__exec(db, (ben::String("UPDATE items SET json = ") + ben::to_str(sqlite__sql_quote(j)) + ben::String(" WHERE id = ") + ben::to_str(sqlite__sql_quote(item_id)) + ben::String(";"))));
  }
  BEN_TRACE_LINE(475);
  sqlite__close(db);
}

void core_db__canopy_db_create_item(const ben::String& account, const ben::String& parent_id, const ben::String& name, const ben::String& kind) {
  BEN_TRACE_FN("core_db__canopy_db_create_item", "src/core_db.ben", 477);
  BEN_TRACE_LINE(478);
  auto db = core_db__db_open_writable(account);
  BEN_TRACE_LINE(479);
  if ((!sqlite__is_open(db))) {
    return;
  }
  BEN_TRACE_LINE(481);
  auto now_s = ben::time_unix_secs();
  BEN_TRACE_LINE(482);
  auto p = parent_id;
  BEN_TRACE_LINE(483);
  if (p.empty()) {
    p = ben::String("root");
  }
  BEN_TRACE_LINE(485);
  auto mime = ben::String("application/vnd.google-apps.folder");
  BEN_TRACE_LINE(486);
  auto web = ben::String("https://drive.google.com");
  BEN_TRACE_LINE(487);
  if ((kind == ben::String("document"))) {
    mime = ben::String("application/vnd.google-apps.document");
    web = ben::String("https://docs.google.com/document/create");
  } else {
    if ((kind == ben::String("spreadsheet"))) {
      mime = ben::String("application/vnd.google-apps.spreadsheet");
      web = ben::String("https://docs.google.com/spreadsheets/create");
    } else {
      if ((kind == ben::String("presentation"))) {
        mime = ben::String("application/vnd.google-apps.presentation");
        web = ben::String("https://docs.google.com/presentation/create");
      }
    }
  }
  BEN_TRACE_LINE(496);
  auto iid = (ben::String("local_") + ben::to_str(now_s) + ben::String("_") + ben::to_str(name));
  BEN_TRACE_LINE(497);
  auto item_json = (ben::String("{\"id\":") + ben::to_str(json__quote(iid)) + ben::String(",\"name\":") + ben::to_str(json__quote(name)) + ben::String(",\"mime\":") + ben::to_str(json__quote(mime)) + ben::String(",\"parents\":[") + ben::to_str(json__quote(p)) + ben::String("],\"trashed\":false,\"size\":null,\"web_link\":") + ben::to_str(json__quote(web)) + ben::String("}"));
  BEN_TRACE_LINE(498);
  (void)(sqlite__exec(db, (ben::String("INSERT OR REPLACE INTO items (id, parent, name, trashed, drive, json) VALUES (") + ben::to_str(sqlite__sql_quote(iid)) + ben::String(", ") + ben::to_str(sqlite__sql_quote(p)) + ben::String(", ") + ben::to_str(sqlite__sql_quote(name)) + ben::String(", 0, '', ") + ben::to_str(sqlite__sql_quote(item_json)) + ben::String(");"))));
  BEN_TRACE_LINE(499);
  (void)(sqlite__exec(db, (ben::String("INSERT INTO activity (at, root, kind, path, detail) VALUES (") + ben::to_str(now_s) + ben::String(", 'mydrive', 'add', ") + ben::to_str(sqlite__sql_quote(name)) + ben::String(", '');"))));
  BEN_TRACE_LINE(500);
  sqlite__close(db);
}

