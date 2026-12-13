#include "ben_common.hpp"

int64_t core_daemon__daemon_find_account_idx(const DaemonState& state, const ben::String& account) {
  BEN_TRACE_FN("core_daemon__daemon_find_account_idx", "src/core_daemon.ben", 23);
  BEN_TRACE_LINE(24);
  if ((__ben_field_or_len(state.cfg.accounts) == static_cast<int64_t>(0LL))) {
    return (-static_cast<int64_t>(1LL));
  }
  BEN_TRACE_LINE(26);
  if (account.empty()) {
    return static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(28);
  int64_t i = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(29);
  while ((i < __ben_field_or_len(state.cfg.accounts))) {
    auto a = state.cfg.accounts[i];
    if (((a.id == account) || (a.email == account))) {
      return i;
    }
    i += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(34);
  return static_cast<int64_t>(0LL);
}

ben::String core_daemon__daemon_status_json(const DaemonState& state) {
  BEN_TRACE_FN("core_daemon__daemon_status_json", "src/core_daemon.ben", 36);
  BEN_TRACE_LINE(37);
  auto issues = core_db__canopy_load_issues_for(state.cfg);
  BEN_TRACE_LINE(38);
  auto overall = ben::String("idle");
  BEN_TRACE_LINE(39);
  if (state.cfg.paused) {
    overall = ben::String("paused");
  } else {
    if ((__ben_field_or_len(issues) > static_cast<int64_t>(0LL))) {
      overall = ben::String("error");
    }
  }
  BEN_TRACE_LINE(43);
  ben::Array<ben::String> acc_parts;
  BEN_TRACE_LINE(44);
  { auto __ben_iter = state.cfg.accounts;
  for (const auto& a : __ben_iter) {
    auto ph = ben::String("idle");
    if ((state.cfg.paused || a.paused)) {
      ph = ben::String("paused");
    }
    ben::Array<ben::String> r_parts;
    { auto __ben_iter = a.roots;
    for (const auto& r : __ben_iter) {
      r_parts.push_back(core_config__canopy_root_to_json(r));
    } }
    acc_parts.push_back((ben::String("{\"id\":") + ben::to_str(json__quote(a.id)) + ben::String(",\"email\":") + ben::to_str(json__quote(a.email)) + ben::String(",\"name\":") + ben::to_str(json__quote(a.name)) + ben::String(",\"base\":") + ben::to_str(json__quote(a.base)) + ben::String(",\"paused\":") + ben::to_str(a.paused) + ben::String(",\"export\":") + ben::to_str(json__quote(a.export_opt)) + ben::String(",\"roots\":[") + ben::to_str(ben::str_join(r_parts, ben::String(","))) + ben::String("],\"state\":{\"phase\":") + ben::to_str(json__quote(ph)) + ben::String(",\"last_sync\":") + ben::to_str(a.last_sync) + ben::String("}}")));
  } }
  BEN_TRACE_LINE(52);
  return (ben::String("{\"state\":") + ben::to_str(json__quote(overall)) + ben::String(",\"paused\":") + ben::to_str(state.cfg.paused) + ben::String(",\"version\":\"0.1.0\",\"accounts\":[") + ben::to_str(ben::str_join(acc_parts, ben::String(","))) + ben::String("]}"));
}

ben::String core_daemon__daemon_activity_json(const DaemonState& state, int64_t limit) {
  BEN_TRACE_FN("core_daemon__daemon_activity_json", "src/core_daemon.ben", 54);
  BEN_TRACE_LINE(55);
  auto evs = core_db__canopy_load_events_for(state.cfg, limit);
  BEN_TRACE_LINE(56);
  ben::Array<ben::String> arr;
  BEN_TRACE_LINE(57);
  { auto __ben_iter = evs;
  for (const auto& e : __ben_iter) {
    arr.push_back((ben::String("{\"id\":") + ben::to_str(e.id) + ben::String(",\"at\":") + ben::to_str(e.at) + ben::String(",\"kind\":") + ben::to_str(json__quote(e.kind)) + ben::String(",\"path\":") + ben::to_str(json__quote(e.path)) + ben::String(",\"filename\":") + ben::to_str(json__quote(e.filename)) + ben::String(",\"detail\":") + ben::to_str(json__quote(e.detail)) + ben::String(",\"date_group\":") + ben::to_str(json__quote(e.date_group)) + ben::String(",\"time_str\":") + ben::to_str(json__quote(e.time_str)) + ben::String("}")));
  } }
  BEN_TRACE_LINE(59);
  return (ben::String("[") + ben::to_str(ben::str_join(arr, ben::String(","))) + ben::String("]"));
}

ben::String core_daemon__daemon_issues_json(const DaemonState& state) {
  BEN_TRACE_FN("core_daemon__daemon_issues_json", "src/core_daemon.ben", 61);
  BEN_TRACE_LINE(62);
  auto iss = core_db__canopy_load_issues_for(state.cfg);
  BEN_TRACE_LINE(63);
  ben::Array<ben::String> arr;
  BEN_TRACE_LINE(64);
  { auto __ben_iter = iss;
  for (const auto& i : __ben_iter) {
    arr.push_back((ben::String("{\"id\":") + ben::to_str(i.id) + ben::String(",\"account\":") + ben::to_str(json__quote(i.account)) + ben::String(",\"root\":") + ben::to_str(json__quote(i.root)) + ben::String(",\"root_name\":") + ben::to_str(json__quote(i.root_name)) + ben::String(",\"path\":") + ben::to_str(json__quote(i.path)) + ben::String(",\"local\":") + ben::to_str(json__quote(i.local)) + ben::String(",\"kind\":") + ben::to_str(json__quote(i.kind)) + ben::String(",\"sub\":") + ben::to_str(json__quote(i.sub)) + ben::String(",\"message\":") + ben::to_str(json__quote(__ben_field_or_msg(i))) + ben::String("}")));
  } }
  BEN_TRACE_LINE(66);
  return (ben::String("[") + ben::to_str(ben::str_join(arr, ben::String(","))) + ben::String("]"));
}

ben::String core_daemon__daemon_preview_json(const DaemonState& state, const ben::String& acc_id) {
  BEN_TRACE_FN("core_daemon__daemon_preview_json", "src/core_daemon.ben", 68);
  BEN_TRACE_LINE(69);
  auto idx = core_daemon__daemon_find_account_idx(state, acc_id);
  BEN_TRACE_LINE(70);
  if ((idx < static_cast<int64_t>(0LL))) {
    return ben::String("{}");
  }
  BEN_TRACE_LINE(72);
  auto acc = state.cfg.accounts[idx];
  BEN_TRACE_LINE(73);
  ben::Array<ben::String> parts;
  BEN_TRACE_LINE(74);
  { auto __ben_iter = acc.roots;
  for (const auto& r : __ben_iter) {
    auto plan = core_engine__engine_plan_root(acc, r);
    ben::Array<ben::String> p_strs;
    { auto __ben_iter = plan;
    for (const auto& p : __ben_iter) {
      p_strs.push_back(json__quote(p.summary));
    } }
    parts.push_back((ben::to_str(json__quote(r.id)) + ben::String(":{\"name\":") + ben::to_str(json__quote(r.name)) + ben::String(",\"local\":") + ben::to_str(json__quote(r.local)) + ben::String(",\"plan\":[") + ben::to_str(ben::str_join(p_strs, ben::String(","))) + ben::String("]}")));
  } }
  BEN_TRACE_LINE(80);
  return (ben::String("{") + ben::to_str(ben::str_join(parts, ben::String(","))) + ben::String("}"));
}

ben::String core_daemon__daemon_handle_line(DaemonState& state, const ben::String& line) {
  BEN_TRACE_FN("core_daemon__daemon_handle_line", "src/core_daemon.ben", 82);
  BEN_TRACE_LINE(83);
  auto req_id = core_json_util__j_i64_field(line, ben::String("req"), static_cast<int64_t>(1LL));
  BEN_TRACE_LINE(84);
  auto cmd = core_json_util__j_str_field(line, ben::String("cmd"), ben::String(""));
  BEN_TRACE_LINE(85);
  if ((cmd == ben::String("status"))) {
    return (ben::String("{\"req\":") + ben::to_str(req_id) + ben::String(",\"ok\":true,\"result\":") + ben::to_str(core_daemon__daemon_status_json(state)) + ben::String("}"));
  }
  BEN_TRACE_LINE(87);
  if ((cmd == ben::String("file_status"))) {
    return (ben::String("{\"req\":") + ben::to_str(req_id) + ben::String(",\"ok\":true,\"result\":{\"state\":\"S\",\"issues\":[]}}"));
  }
  BEN_TRACE_LINE(89);
  if ((cmd == ben::String("pause"))) {
    state.cfg.paused = true;
    state.cfg.settings.paused = true;
    if (core_paths__canopy_can_persist_live()) {
      core_config__canopy_save_settings(state.cfg.settings);
    }
    return (ben::String("{\"req\":") + ben::to_str(req_id) + ben::String(",\"ok\":true,\"result\":{\"paused\":true}}"));
  }
  BEN_TRACE_LINE(95);
  if ((cmd == ben::String("resume"))) {
    state.cfg.paused = false;
    state.cfg.settings.paused = false;
    if (core_paths__canopy_can_persist_live()) {
      core_config__canopy_save_settings(state.cfg.settings);
    }
    return (ben::String("{\"req\":") + ben::to_str(req_id) + ben::String(",\"ok\":true,\"result\":{\"paused\":false}}"));
  }
  BEN_TRACE_LINE(101);
  if ((cmd == ben::String("sync_now"))) {
    return (ben::String("{\"req\":") + ben::to_str(req_id) + ben::String(",\"ok\":true,\"result\":{\"syncing\":true}}"));
  }
  BEN_TRACE_LINE(103);
  if ((cmd == ben::String("activity"))) {
    auto lim = core_json_util__j_i64_field(line, ben::String("limit"), static_cast<int64_t>(20LL));
    return (ben::String("{\"req\":") + ben::to_str(req_id) + ben::String(",\"ok\":true,\"result\":") + ben::to_str(core_daemon__daemon_activity_json(state, lim)) + ben::String("}"));
  }
  BEN_TRACE_LINE(106);
  if ((cmd == ben::String("issues"))) {
    return (ben::String("{\"req\":") + ben::to_str(req_id) + ben::String(",\"ok\":true,\"result\":") + ben::to_str(core_daemon__daemon_issues_json(state)) + ben::String("}"));
  }
  BEN_TRACE_LINE(108);
  if ((cmd == ben::String("preview"))) {
    auto acc_id = core_json_util__j_str_field(line, ben::String("account"), ben::String(""));
    return (ben::String("{\"req\":") + ben::to_str(req_id) + ben::String(",\"ok\":true,\"result\":") + ben::to_str(core_daemon__daemon_preview_json(state, acc_id)) + ben::String("}"));
  }
  BEN_TRACE_LINE(111);
  if ((cmd == ben::String("settings"))) {
    return (ben::String("{\"req\":") + ben::to_str(req_id) + ben::String(",\"ok\":true,\"result\":") + ben::to_str(core_config__canopy_settings_to_json(state.cfg.settings)) + ben::String("}"));
  }
  BEN_TRACE_LINE(113);
  if ((cmd == ben::String("set_settings"))) {
    auto s_raw = core_json_util__j_raw_field(line, ben::String("settings"));
    if ((!s_raw.empty())) {
      if ((!core_json_util__j_raw_field(s_raw, ben::String("paused")).empty())) {
        auto p = core_json_util__j_bool_field(s_raw, ben::String("paused"), state.cfg.settings.paused);
        state.cfg.settings.paused = p;
        state.cfg.paused = ben::move(p);
      }
      if ((!core_json_util__j_raw_field(s_raw, ben::String("appearance")).empty())) {
        state.cfg.settings.appearance = core_json_util__j_str_field(s_raw, ben::String("appearance"), state.cfg.settings.appearance);
      }
      if ((!core_json_util__j_raw_field(s_raw, ben::String("poll_seconds")).empty())) {
        state.cfg.settings.poll_seconds = core_json_util__j_i64_field(s_raw, ben::String("poll_seconds"), state.cfg.settings.poll_seconds);
      }
      core_config__canopy_save_settings(state.cfg.settings);
    }
    return (ben::String("{\"req\":") + ben::to_str(req_id) + ben::String(",\"ok\":true,\"result\":") + ben::to_str(core_config__canopy_settings_to_json(state.cfg.settings)) + ben::String("}"));
  }
  BEN_TRACE_LINE(126);
  if ((cmd == ben::String("rclone_remotes"))) {
    auto rems = core_cloud__rclone_list_remotes(state.cfg);
    ben::Array<ben::String> r_parts;
    { auto __ben_iter = rems;
    for (const auto& rm : __ben_iter) {
      r_parts.push_back((ben::String("{\"name\":") + ben::to_str(json__quote(rm.name)) + ben::String(",\"type\":") + ben::to_str(json__quote(rm.kind)) + ben::String(",\"label\":") + ben::to_str(json__quote(rm.label)) + ben::String(",\"added\":") + ben::to_str(rm.added) + ben::String("}")));
    } }
    return (ben::String("{\"req\":") + ben::to_str(req_id) + ben::String(",\"ok\":true,\"result\":{\"available\":") + ben::to_str(core_cloud__rclone_available()) + ben::String(",\"remotes\":[") + ben::to_str(ben::str_join(r_parts, ben::String(","))) + ben::String("]}}"));
  }
  BEN_TRACE_LINE(132);
  if ((cmd == ben::String("add_folder"))) {
    auto acc_id = core_json_util__j_str_field(line, ben::String("account"), ben::String(""));
    auto local = core_json_util__j_str_field(line, ben::String("local"), ben::String(""));
    auto mode = core_json_util__j_str_field(line, ben::String("mode"), ben::String("two_way"));
    auto idx = core_daemon__daemon_find_account_idx(state, acc_id);
    if (((idx >= static_cast<int64_t>(0LL)) && (!local.empty()))) {
      auto acc = state.cfg.accounts[idx];
      auto bname = fs__basename(local);
      acc.roots.push_back(CanopyRoot{(ben::String("custom_") + ben::to_str((__ben_field_or_len(acc.roots) + static_cast<int64_t>(1LL)))), ben::String("custom"), ben::move(local), ben::String(""), ben::String(""), ben::move(bname), ben::move(mode), {}, false});
      state.cfg.accounts.set(idx, acc);
      state.cfg.synced_folders += static_cast<int64_t>(1LL);
      core_config__canopy_save_accounts(state.cfg.accounts);
    }
    return (ben::String("{\"req\":") + ben::to_str(req_id) + ben::String(",\"ok\":true,\"result\":{\"ok\":true}}"));
  }
  BEN_TRACE_LINE(155);
  if ((cmd == ben::String("select"))) {
    auto acc_id = core_json_util__j_str_field(line, ben::String("account"), ben::String(""));
    auto rel = core_json_util__j_str_field(line, ben::String("path"), ben::String(""));
    auto synced = core_json_util__j_bool_field(line, ben::String("synced"), true);
    auto idx = core_daemon__daemon_find_account_idx(state, acc_id);
    if (((idx >= static_cast<int64_t>(0LL)) && (__ben_field_or_len(state.cfg.accounts[idx].roots) > static_cast<int64_t>(0LL)))) {
      auto acc = state.cfg.accounts[idx];
      auto rt = ben::get_idx<0>(acc.roots);
      core_config__canopy_root_set_selection(rt, rel, synced);
      acc.roots.set(static_cast<int64_t>(0LL), rt);
      state.cfg.accounts.set(idx, acc);
      core_config__canopy_save_accounts(state.cfg.accounts);
    }
    return (ben::String("{\"req\":") + ben::to_str(req_id) + ben::String(",\"ok\":true,\"result\":{\"ok\":true}}"));
  }
  BEN_TRACE_LINE(168);
  if ((((((((cmd == ben::String("retry")) || (cmd == ben::String("dismiss"))) || (cmd == ben::String("resolve"))) || (cmd == ben::String("set_account"))) || (cmd == ben::String("set_mode"))) || (cmd == ben::String("remove_root"))) || (cmd == ben::String("confirm")))) {
    return (ben::String("{\"req\":") + ben::to_str(req_id) + ben::String(",\"ok\":true,\"result\":{\"ok\":true}}"));
  }
  BEN_TRACE_LINE(170);
  if ((cmd == ben::String("quit"))) {
    state.should_quit = true;
    return (ben::String("{\"req\":") + ben::to_str(req_id) + ben::String(",\"ok\":true,\"result\":{\"quit\":true}}"));
  }
  BEN_TRACE_LINE(173);
  return (ben::String("{\"req\":") + ben::to_str(req_id) + ben::String(",\"ok\":false,\"error\":") + ben::to_str(json__quote((ben::String("unknown command: ") + ben::to_str(cmd)))) + ben::String("}"));
}

bool core_daemon__daemon_poll_readable(int64_t fd, int64_t timeout_ms) {
  BEN_TRACE_FN("core_daemon__daemon_poll_readable", "src/core_daemon.ben", 175);
  BEN_TRACE_LINE(176);
  auto ready = false;
  BEN_TRACE_LINE(177);
  {
    auto h = ben::ffi_dlopen(ben::String(""));
    auto fn_poll = ben::ffi_dlsym(h, ben::String("poll"));
    if ((fn_poll != static_cast<int64_t>(0LL))) {
      auto pfd = ben::ffi_alloc(static_cast<int64_t>(8LL));
      ben::ffi_write_i32(pfd, static_cast<int64_t>(0LL), fd);
      ben::ffi_write_i32(pfd, static_cast<int64_t>(4LL), static_cast<int64_t>(1LL));
      auto rc = core_ipc__ipc_sext(ben::ffi_call3(fn_poll, pfd, static_cast<int64_t>(1LL), timeout_ms));
      if ((rc > static_cast<int64_t>(0LL))) {
        auto rev = (ben::ffi_read_u32(pfd, static_cast<int64_t>(4LL)) / static_cast<int64_t>(65536LL));
        if (((rev % static_cast<int64_t>(2LL)) == static_cast<int64_t>(1LL))) {
          ready = true;
        }
      }
      ben::ffi_free(pfd);
    }
  }
  BEN_TRACE_LINE(190);
  return ready;
}

int64_t core_daemon__canopy_daemon_run() {
  BEN_TRACE_FN("core_daemon__canopy_daemon_run", "src/core_daemon.ben", 192);
  BEN_TRACE_LINE(193);
  auto sock = core_paths__canopy_socket_path();
  BEN_TRACE_LINE(194);
  auto lfd = core_ipc__ipc_unix_listen(sock);
  BEN_TRACE_LINE(195);
  if ((lfd < static_cast<int64_t>(0LL))) {
    ben::print((ben::String("canopyd: failed to bind ") + ben::to_str(sock)));
    return static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(199);
  auto cfg = core_config__canopy_load_config();
  BEN_TRACE_LINE(200);
  auto state = DaemonState{ben::move(cfg), false};
  BEN_TRACE_LINE(201);
  auto watch = core_watch__inotify_open();
  BEN_TRACE_LINE(202);
  { auto __ben_iter = state.cfg.accounts;
  for (const auto& a : __ben_iter) {
    { auto __ben_iter = a.roots;
    for (const auto& r : __ben_iter) {
      if (fs_is_dir(r.local)) {
        (void)(core_watch__inotify_add_dir(watch, r.local));
      }
    } }
  } }
  BEN_TRACE_LINE(206);
  (void)(core_tray__tray_register(ben::String("idle")));
  BEN_TRACE_LINE(208);
  while ((!state.should_quit)) {
    if (core_daemon__daemon_poll_readable(lfd, static_cast<int64_t>(400LL))) {
      int64_t cfd = (-static_cast<int64_t>(1LL));
      {
        auto fn_acc = core_ipc__ipc_libc(ben::String("accept"));
        cfd = core_ipc__ipc_sext(ben::ffi_call3(fn_acc, lfd, static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)));
      }
      if ((cfd >= static_cast<int64_t>(0LL))) {
        auto line = core_ipc__ipc_read_line(cfd).trim();
        if ((!line.empty())) {
          auto resp = core_daemon__daemon_handle_line(state, line);
          (void)(net__unix_write(cfd, (ben::to_str(resp) + ben::String("\n"))));
        }
        net__unix_close(cfd);
      }
    }
    (void)(core_watch__inotify_poll(watch));
  }
  BEN_TRACE_LINE(222);
  core_watch__inotify_close(watch);
  BEN_TRACE_LINE(223);
  net__unix_close(lfd);
  BEN_TRACE_LINE(224);
  (void)(fs__remove_file(sock));
  BEN_TRACE_LINE(225);
  return static_cast<int64_t>(0LL);
}

