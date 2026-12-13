#include "ben_common.hpp"

CanopySettings core_config__canopy_default_settings() {
  BEN_TRACE_FN("core_config__canopy_default_settings", "src/core_config.ben", 75);
  BEN_TRACE_LINE(76);
  return CanopySettings{false, true, true, true, static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(4LL), CanopyProxy{ben::String("system"), ben::String("")}, ben::String(""), ben::String(""), static_cast<int64_t>(20LL), ben::String("auto"), true};
}

CanopyConflictPolicy core_config__canopy_default_conflict_policy() {
  BEN_TRACE_FN("core_config__canopy_default_conflict_policy", "src/core_config.ben", 92);
  BEN_TRACE_LINE(93);
  return CanopyConflictPolicy{ben::String("keep_both"), ben::String("keep_both"), ben::String("keep_both")};
}

bool core_config__canopy_root_selected(const CanopyRoot& root, const ben::String& rel) {
  BEN_TRACE_FN("core_config__canopy_root_selected", "src/core_config.ben", 99);
  BEN_TRACE_LINE(100);
  auto p = rel;
  BEN_TRACE_LINE(101);
  while (true) {
    { auto __ben_iter = root.selection;
    for (const auto& r : __ben_iter) {
      if ((r.path == p)) {
        return r.synced;
      }
    } }
    if (p.empty()) {
      return true;
    }
    int64_t last_slash = (-static_cast<int64_t>(1LL));
    int64_t i = static_cast<int64_t>(0LL);
    while ((i < __ben_field_or_len(p))) {
      if ((ben::str_byte_at(p, i) == static_cast<int64_t>(47LL))) {
        last_slash = i;
      }
      i += static_cast<int64_t>(1LL);
    }
    if ((last_slash >= static_cast<int64_t>(0LL))) {
      p = ben::ben_slice(p, static_cast<int64_t>(0LL), last_slash);
    } else {
      p = ben::String("");
    }
  }
  BEN_TRACE_LINE(117);
  return true;
}

bool core_config__canopy_root_selected_below(const CanopyRoot& root, const ben::String& rel) {
  BEN_TRACE_FN("core_config__canopy_root_selected_below", "src/core_config.ben", 119);
  BEN_TRACE_LINE(120);
  if (core_config__canopy_root_selected(root, rel)) {
    return true;
  }
  BEN_TRACE_LINE(122);
  auto pfx = (ben::to_str(rel) + ben::String("/"));
  BEN_TRACE_LINE(123);
  { auto __ben_iter = root.selection;
  for (const auto& r : __ben_iter) {
    if ((r.synced && (rel.empty() || ben::str_starts_with(r.path, pfx)))) {
      return true;
    }
  } }
  BEN_TRACE_LINE(126);
  return false;
}

void core_config__canopy_root_set_selection(CanopyRoot& root, const ben::String& rel, bool synced) {
  BEN_TRACE_FN("core_config__canopy_root_set_selection", "src/core_config.ben", 128);
  BEN_TRACE_LINE(129);
  auto found = false;
  BEN_TRACE_LINE(130);
  int64_t i = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(131);
  while ((i < __ben_field_or_len(root.selection))) {
    if ((root.selection[i].path == rel)) {
      auto item = root.selection[i];
      item.synced = synced;
      root.selection.set(i, item);
      found = true;
      break;
    }
    i += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(139);
  if ((!found)) {
    root.selection.push_back(CanopySelRule{rel, synced});
  }
}

CanopyRoot core_config__parse_root_obj(const ben::String& raw) {
  BEN_TRACE_FN("core_config__parse_root_obj", "src/core_config.ben", 142);
  BEN_TRACE_LINE(143);
  ben::Array<CanopySelRule> sel;
  BEN_TRACE_LINE(144);
  auto sel_raw = core_json_util__j_raw_field(raw, ben::String("selection"));
  BEN_TRACE_LINE(145);
  if ((!sel_raw.empty())) {
    { auto __ben_iter = core_json_util__j_obj_entries(sel_raw);
    for (const auto& entry : __ben_iter) {
      auto parts = ben::str_split(entry, ben::String("\t"));
      if ((__ben_field_or_len(parts) >= static_cast<int64_t>(2LL))) {
        sel.push_back(CanopySelRule{ben::get_idx<0>(parts), (ben::get_idx<1>(parts).trim() == ben::String("true"))});
      }
    } }
  }
  BEN_TRACE_LINE(150);
  return CanopyRoot{core_json_util__j_str_field(raw, ben::String("id"), ben::String("mydrive")), core_json_util__j_str_field(raw, ben::String("kind"), ben::String("my_drive")), core_json_util__j_str_field(raw, ben::String("local"), (ben::to_str(core_paths__canopy_default_base()) + ben::String("/My Drive"))), core_json_util__j_str_field(raw, ben::String("cloud_id"), ben::String("")), core_json_util__j_str_field(raw, ben::String("drive_id"), ben::String("")), core_json_util__j_str_field(raw, ben::String("name"), ben::String("My Drive")), core_json_util__j_str_field(raw, ben::String("mode"), ben::String("two_way")), ben::move(sel), core_json_util__j_bool_field(raw, ben::String("paused"), false)};
}

CanopyAccount core_config__parse_account_obj(const ben::String& raw) {
  BEN_TRACE_FN("core_config__parse_account_obj", "src/core_config.ben", 162);
  BEN_TRACE_LINE(163);
  auto id = core_json_util__j_str_field(raw, ben::String("id"), ben::String(""));
  BEN_TRACE_LINE(164);
  auto email = core_json_util__j_str_field(raw, ben::String("email"), id);
  BEN_TRACE_LINE(165);
  if (email.empty()) {
    email = ben::String("benwbooth@gmail.com");
  }
  BEN_TRACE_LINE(167);
  auto acc_id = ben::move(id);
  BEN_TRACE_LINE(168);
  if (acc_id.empty()) {
    acc_id = email;
  }
  BEN_TRACE_LINE(170);
  auto base = core_json_util__j_str_field(raw, ben::String("base"), (ben::to_str(core_paths__canopy_default_base()) + ben::String("/") + ben::to_str(email)));
  BEN_TRACE_LINE(171);
  ben::Array<CanopyRoot> roots;
  BEN_TRACE_LINE(172);
  auto roots_raw = core_json_util__j_raw_field(raw, ben::String("roots"));
  BEN_TRACE_LINE(173);
  if ((!roots_raw.empty())) {
    { auto __ben_iter = core_json_util__j_array_elems(roots_raw);
    for (const auto& re : __ben_iter) {
      roots.push_back(core_config__parse_root_obj(re));
    } }
  }
  BEN_TRACE_LINE(176);
  if (roots.empty()) {
    roots.push_back(CanopyRoot{ben::String("mydrive"), ben::String("my_drive"), (ben::to_str(base) + ben::String("/My Drive")), ben::String(""), ben::String(""), ben::String("My Drive"), ben::String("two_way"), {}, false});
  }
  BEN_TRACE_LINE(188);
  auto conf_raw = core_json_util__j_raw_field(raw, ben::String("conflicts"));
  BEN_TRACE_LINE(189);
  auto cp = core_config__canopy_default_conflict_policy();
  BEN_TRACE_LINE(190);
  if ((!conf_raw.empty())) {
    cp = CanopyConflictPolicy{core_json_util__j_str_field(conf_raw, ben::String("edit_edit"), ben::String("keep_both")), core_json_util__j_str_field(conf_raw, ben::String("local_edit_cloud_delete"), ben::String("keep_both")), core_json_util__j_str_field(conf_raw, ben::String("local_delete_cloud_edit"), ben::String("keep_both"))};
  }
  BEN_TRACE_LINE(196);
  ben::Array<ben::String> ig;
  BEN_TRACE_LINE(197);
  auto ig_raw = core_json_util__j_raw_field(raw, ben::String("ignore_rules"));
  BEN_TRACE_LINE(198);
  if ((!ig_raw.empty())) {
    { auto __ben_iter = core_json_util__j_array_elems(ig_raw);
    for (const auto& ir : __ben_iter) {
      if ((!ir.empty())) {
        ig.push_back(ir);
      }
    } }
  }
  BEN_TRACE_LINE(202);
  auto name = core_json_util__j_str_field(raw, ben::String("name"), ben::String(""));
  BEN_TRACE_LINE(203);
  if (name.empty()) {
    name = email;
  }
  BEN_TRACE_LINE(205);
  return CanopyAccount{ben::move(acc_id), ben::move(email), ben::move(name), core_json_util__j_str_field(raw, ben::String("photo"), ben::String("")), ben::move(base), ben::move(roots), core_json_util__j_str_field(raw, ben::String("export"), ben::String("link")), ben::move(cp), ben::move(ig), core_json_util__j_bool_field(raw, ben::String("paused"), false), core_json_util__j_bool_field(raw, ben::String("sync_shared_with_me"), false), core_json_util__j_bool_field(raw, ben::String("sync_shared_drives"), true), core_json_util__j_str_field(raw, ben::String("hearth_id"), ben::String("")), core_json_util__j_str_field(raw, ben::String("rclone"), ben::String("")), ben::String("idle"), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)};
}

ben::String core_config__read_cfg_file(const ben::String& live_path, const ben::String& shadow_path) {
  BEN_TRACE_FN("core_config__read_cfg_file", "src/core_config.ben", 226);
  BEN_TRACE_LINE(227);
  if (((!core_paths__canopy_can_persist_live()) && ben::fs_exists(shadow_path))) {
    return ben::or_else(fs__read_text(shadow_path), ben::String(""));
  }
  BEN_TRACE_LINE(229);
  return ben::or_else(fs__read_text(live_path), ben::String(""));
}

CanopySettings core_config__canopy_load_settings() {
  BEN_TRACE_FN("core_config__canopy_load_settings", "src/core_config.ben", 231);
  BEN_TRACE_LINE(232);
  auto raw = core_config__read_cfg_file(core_paths__canopy_settings_path(), core_paths__canopy_shadow_settings_path()).trim();
  BEN_TRACE_LINE(233);
  auto s = core_config__canopy_default_settings();
  BEN_TRACE_LINE(234);
  if (raw.empty()) {
    return s;
  }
  BEN_TRACE_LINE(236);
  s.paused = core_json_util__j_bool_field(raw, ben::String("paused"), false);
  BEN_TRACE_LINE(237);
  s.notifications = core_json_util__j_bool_field(raw, ben::String("notifications"), true);
  BEN_TRACE_LINE(238);
  s.symlink_warnings = core_json_util__j_bool_field(raw, ben::String("symlink_warnings"), true);
  BEN_TRACE_LINE(239);
  s.sync_offline_deletions = core_json_util__j_bool_field(raw, ben::String("sync_offline_deletions"), true);
  BEN_TRACE_LINE(240);
  s.upload_limit = core_json_util__j_i64_field(raw, ben::String("upload_limit"), static_cast<int64_t>(0LL));
  BEN_TRACE_LINE(241);
  s.download_limit = core_json_util__j_i64_field(raw, ben::String("download_limit"), static_cast<int64_t>(0LL));
  BEN_TRACE_LINE(242);
  s.transfers = core_json_util__j_i64_field(raw, ben::String("transfers"), static_cast<int64_t>(4LL));
  BEN_TRACE_LINE(243);
  if ((s.transfers <= static_cast<int64_t>(0LL))) {
    s.transfers = static_cast<int64_t>(4LL);
  }
  BEN_TRACE_LINE(245);
  auto p_raw = core_json_util__j_raw_field(raw, ben::String("proxy"));
  BEN_TRACE_LINE(246);
  if ((!p_raw.empty())) {
    s.proxy = CanopyProxy{core_json_util__j_str_field(p_raw, ben::String("mode"), ben::String("system")), core_json_util__j_str_field(p_raw, ben::String("url"), ben::String(""))};
  }
  BEN_TRACE_LINE(251);
  s.client_id = core_json_util__j_str_field(raw, ben::String("client_id"), ben::String(""));
  BEN_TRACE_LINE(252);
  s.client_secret = core_json_util__j_str_field(raw, ben::String("client_secret"), ben::String(""));
  BEN_TRACE_LINE(253);
  s.poll_seconds = core_json_util__j_i64_field(raw, ben::String("poll_seconds"), static_cast<int64_t>(20LL));
  BEN_TRACE_LINE(254);
  if ((s.poll_seconds <= static_cast<int64_t>(0LL))) {
    s.poll_seconds = static_cast<int64_t>(20LL);
  }
  BEN_TRACE_LINE(256);
  s.appearance = core_json_util__j_str_field(raw, ben::String("appearance"), ben::String("auto"));
  BEN_TRACE_LINE(257);
  s.start_at_login = core_json_util__j_bool_field(raw, ben::String("start_at_login"), true);
  BEN_TRACE_LINE(258);
  return s;
}

ben::Array<CanopyAccount> core_config__canopy_load_accounts() {
  BEN_TRACE_FN("core_config__canopy_load_accounts", "src/core_config.ben", 260);
  BEN_TRACE_LINE(261);
  auto raw = core_config__read_cfg_file(core_paths__canopy_accounts_path(), core_paths__canopy_shadow_accounts_path()).trim();
  BEN_TRACE_LINE(262);
  ben::Array<CanopyAccount> out;
  BEN_TRACE_LINE(263);
  if ((!raw.empty())) {
    auto arr_raw = core_json_util__j_raw_field(raw, ben::String("accounts"));
    if ((!arr_raw.empty())) {
      { auto __ben_iter = core_json_util__j_array_elems(arr_raw);
      for (const auto& elem : __ben_iter) {
        out.push_back(core_config__parse_account_obj(elem));
      } }
    } else {
      if ((!core_json_util__j_str_field(raw, ben::String("email"), ben::String("")).empty())) {
        out.push_back(core_config__parse_account_obj(raw));
      }
    }
  }
  BEN_TRACE_LINE(270);
  if (out.empty()) {
    out.push_back(core_config__parse_account_obj(ben::String("{\"id\":\"benwbooth@gmail.com\",\"email\":\"benwbooth@gmail.com\",\"name\":\"Ben Booth\"}")));
  }
  BEN_TRACE_LINE(272);
  return out;
}

ben::String core_config__canopy_settings_to_json(const CanopySettings& s) {
  BEN_TRACE_FN("core_config__canopy_settings_to_json", "src/core_config.ben", 274);
  BEN_TRACE_LINE(275);
  auto p_json = (ben::String("{\"mode\":") + ben::to_str(json__quote(s.proxy.mode)) + ben::String(",\"url\":") + ben::to_str(json__quote(s.proxy.url)) + ben::String("}"));
  BEN_TRACE_LINE(276);
  ben::Array<ben::String> parts = ben::make_arr_or_tup(json__kv_bool(ben::String("paused"), s.paused), json__kv_bool(ben::String("notifications"), s.notifications), json__kv_bool(ben::String("symlink_warnings"), s.symlink_warnings), json__kv_bool(ben::String("sync_offline_deletions"), s.sync_offline_deletions), json__kv_int(ben::String("upload_limit"), s.upload_limit), json__kv_int(ben::String("download_limit"), s.download_limit), json__kv_int(ben::String("transfers"), s.transfers), (ben::String("\"proxy\":") + ben::to_str(p_json)), json__kv(ben::String("client_id"), s.client_id), json__kv(ben::String("client_secret"), s.client_secret), json__kv_int(ben::String("poll_seconds"), s.poll_seconds), json__kv(ben::String("appearance"), s.appearance), json__kv_bool(ben::String("start_at_login"), s.start_at_login));
  BEN_TRACE_LINE(291);
  return (ben::String("{") + ben::to_str(ben::str_join(parts, ben::String(","))) + ben::String("}"));
}

ben::String core_config__canopy_root_to_json(const CanopyRoot& r) {
  BEN_TRACE_FN("core_config__canopy_root_to_json", "src/core_config.ben", 293);
  BEN_TRACE_LINE(294);
  ben::Array<ben::String> sel_parts;
  BEN_TRACE_LINE(295);
  { auto __ben_iter = r.selection;
  for (const auto& sr : __ben_iter) {
    sel_parts.push_back((ben::to_str(json__quote(sr.path)) + ben::String(":") + ben::to_str(sr.synced)));
  } }
  BEN_TRACE_LINE(297);
  auto sel_json = (ben::String("{") + ben::to_str(ben::str_join(sel_parts, ben::String(","))) + ben::String("}"));
  BEN_TRACE_LINE(298);
  ben::Array<ben::String> parts = ben::make_arr_or_tup(json__kv(ben::String("id"), r.id), json__kv(ben::String("kind"), r.kind), json__kv(ben::String("local"), r.local), json__kv(ben::String("cloud_id"), r.cloud_id), json__kv(ben::String("name"), r.name), json__kv(ben::String("mode"), r.mode), (ben::String("\"selection\":") + ben::to_str(sel_json)), json__kv_bool(ben::String("paused"), r.paused));
  BEN_TRACE_LINE(308);
  if ((!r.drive_id.empty())) {
    parts.push_back(json__kv(ben::String("drive_id"), r.drive_id));
  }
  BEN_TRACE_LINE(310);
  return (ben::String("{") + ben::to_str(ben::str_join(parts, ben::String(","))) + ben::String("}"));
}

ben::String core_config__canopy_account_to_json(const CanopyAccount& a) {
  BEN_TRACE_FN("core_config__canopy_account_to_json", "src/core_config.ben", 312);
  BEN_TRACE_LINE(313);
  ben::Array<ben::String> r_parts;
  BEN_TRACE_LINE(314);
  { auto __ben_iter = a.roots;
  for (const auto& r : __ben_iter) {
    r_parts.push_back(core_config__canopy_root_to_json(r));
  } }
  BEN_TRACE_LINE(316);
  ben::Array<ben::String> ig_parts;
  BEN_TRACE_LINE(317);
  { auto __ben_iter = a.ignore_rules;
  for (const auto& ig : __ben_iter) {
    ig_parts.push_back(json__quote(ig));
  } }
  BEN_TRACE_LINE(319);
  auto conf_json = (ben::String("{\"edit_edit\":") + ben::to_str(json__quote(a.conflicts.edit_edit)) + ben::String(",\"local_edit_cloud_delete\":") + ben::to_str(json__quote(a.conflicts.local_edit_cloud_delete)) + ben::String(",\"local_delete_cloud_edit\":") + ben::to_str(json__quote(a.conflicts.local_delete_cloud_edit)) + ben::String("}"));
  BEN_TRACE_LINE(320);
  ben::Array<ben::String> parts = ben::make_arr_or_tup(json__kv(ben::String("id"), a.id), json__kv(ben::String("email"), a.email), json__kv(ben::String("name"), a.name), json__kv(ben::String("photo"), a.photo), json__kv(ben::String("base"), a.base), (ben::String("\"roots\":[") + ben::to_str(ben::str_join(r_parts, ben::String(","))) + ben::String("]")), json__kv(ben::String("export"), a.export_opt), (ben::String("\"conflicts\":") + ben::to_str(conf_json)), (ben::String("\"ignore_rules\":[") + ben::to_str(ben::str_join(ig_parts, ben::String(","))) + ben::String("]")), json__kv_bool(ben::String("paused"), a.paused), json__kv_bool(ben::String("sync_shared_with_me"), a.sync_shared_with_me), json__kv_bool(ben::String("sync_shared_drives"), a.sync_shared_drives), json__kv(ben::String("hearth_id"), a.hearth_id), json__kv(ben::String("rclone"), a.rclone));
  BEN_TRACE_LINE(336);
  return (ben::String("{") + ben::to_str(ben::str_join(parts, ben::String(","))) + ben::String("}"));
}

ben::String core_config__canopy_accounts_to_json(const ben::Array<CanopyAccount>& accts) {
  BEN_TRACE_FN("core_config__canopy_accounts_to_json", "src/core_config.ben", 338);
  BEN_TRACE_LINE(339);
  ben::Array<ben::String> items;
  BEN_TRACE_LINE(340);
  { auto __ben_iter = accts;
  for (const auto& a : __ben_iter) {
    items.push_back(core_config__canopy_account_to_json(a));
  } }
  BEN_TRACE_LINE(342);
  return (ben::String("{\"accounts\":[") + ben::to_str(ben::str_join(items, ben::String(","))) + ben::String("]}"));
}

void core_config__canopy_save_settings(const CanopySettings& s) {
  BEN_TRACE_FN("core_config__canopy_save_settings", "src/core_config.ben", 344);
  BEN_TRACE_LINE(345);
  auto dst = core_paths__canopy_settings_path();
  BEN_TRACE_LINE(346);
  if ((!core_paths__canopy_can_persist_live())) {
    dst = core_paths__canopy_shadow_settings_path();
  }
  BEN_TRACE_LINE(348);
  (void)(fs__mkdir_p(fs__parent_dir(dst)));
  BEN_TRACE_LINE(349);
  (void)(fs__write_text(dst, core_config__canopy_settings_to_json(s)));
}

void core_config__canopy_save_accounts(const ben::Array<CanopyAccount>& accts) {
  BEN_TRACE_FN("core_config__canopy_save_accounts", "src/core_config.ben", 351);
  BEN_TRACE_LINE(352);
  auto dst = core_paths__canopy_accounts_path();
  BEN_TRACE_LINE(353);
  if ((!core_paths__canopy_can_persist_live())) {
    dst = core_paths__canopy_shadow_accounts_path();
  }
  BEN_TRACE_LINE(355);
  (void)(fs__mkdir_p(fs__parent_dir(dst)));
  BEN_TRACE_LINE(356);
  (void)(fs__write_text(dst, core_config__canopy_accounts_to_json(accts)));
}

CanopyConfig core_config__canopy_load_config() {
  BEN_TRACE_FN("core_config__canopy_load_config", "src/core_config.ben", 358);
  BEN_TRACE_LINE(359);
  auto s = core_config__canopy_load_settings();
  BEN_TRACE_LINE(360);
  auto accts = core_config__canopy_load_accounts();
  BEN_TRACE_LINE(361);
  auto email = ben::String("benwbooth@gmail.com");
  BEN_TRACE_LINE(362);
  int64_t total_roots = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(363);
  if ((__ben_field_or_len(accts) > static_cast<int64_t>(0LL))) {
    email = ben::get_idx<0>(accts).email;
    { auto __ben_iter = accts;
    for (const auto& a : __ben_iter) {
      total_roots += __ben_field_or_len(a.roots);
    } }
  }
  BEN_TRACE_LINE(367);
  if ((total_roots <= static_cast<int64_t>(0LL))) {
    total_roots = static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(369);
  return CanopyConfig{ben::move(email), s.paused, total_roots, s.poll_seconds, s, ben::move(accts)};
}

