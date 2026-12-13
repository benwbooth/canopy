#include "ben_common.hpp"

ben::String core_paths__env_nonempty(const ben::String& key) {
  BEN_TRACE_FN("core_paths__env_nonempty", "src/core_paths.ben", 6);
  BEN_TRACE_LINE(7);
  return ben::or_else(ben::env_get(key), ben::String(""));
}

ben::String core_paths__canopy_home() {
  BEN_TRACE_FN("core_paths__canopy_home", "src/core_paths.ben", 9);
  BEN_TRACE_LINE(10);
  auto h = core_paths__env_nonempty(ben::String("HOME"));
  BEN_TRACE_LINE(11);
  if ((!h.empty())) {
    return h;
  }
  BEN_TRACE_LINE(13);
  return ben::String("/home/ben");
}

ben::String core_paths__canopy_config_home() {
  BEN_TRACE_FN("core_paths__canopy_config_home", "src/core_paths.ben", 15);
  BEN_TRACE_LINE(16);
  auto x = core_paths__env_nonempty(ben::String("XDG_CONFIG_HOME"));
  BEN_TRACE_LINE(17);
  if ((!x.empty())) {
    return x;
  }
  BEN_TRACE_LINE(19);
  return (ben::to_str(core_paths__canopy_home()) + ben::String("/.config"));
}

ben::String core_paths__canopy_config_dir() {
  BEN_TRACE_FN("core_paths__canopy_config_dir", "src/core_paths.ben", 21);
  BEN_TRACE_LINE(22);
  auto c = core_paths__env_nonempty(ben::String("CANOPY_CONFIG_DIR"));
  BEN_TRACE_LINE(23);
  if ((!c.empty())) {
    return c;
  }
  BEN_TRACE_LINE(25);
  return (ben::to_str(core_paths__canopy_config_home()) + ben::String("/canopy"));
}

ben::String core_paths__canopy_data_dir() {
  BEN_TRACE_FN("core_paths__canopy_data_dir", "src/core_paths.ben", 27);
  BEN_TRACE_LINE(28);
  auto d = core_paths__env_nonempty(ben::String("CANOPY_DATA_DIR"));
  BEN_TRACE_LINE(29);
  if ((!d.empty())) {
    return d;
  }
  BEN_TRACE_LINE(31);
  auto x = core_paths__env_nonempty(ben::String("XDG_DATA_HOME"));
  BEN_TRACE_LINE(32);
  if ((!x.empty())) {
    return (ben::to_str(x) + ben::String("/canopy"));
  }
  BEN_TRACE_LINE(34);
  return (ben::to_str(core_paths__canopy_home()) + ben::String("/.local/share/canopy"));
}

int64_t core_paths__canopy_uid() {
  BEN_TRACE_FN("core_paths__canopy_uid", "src/core_paths.ben", 36);
  BEN_TRACE_LINE(37);
  auto h = ben::ffi_dlopen(ben::String(""));
  auto fn_getuid = ben::ffi_dlsym(h, ben::String("getuid"));
  return ben::ffi_call0(fn_getuid);
}

ben::String core_paths__canopy_runtime_dir() {
  BEN_TRACE_FN("core_paths__canopy_runtime_dir", "src/core_paths.ben", 42);
  BEN_TRACE_LINE(43);
  auto r = core_paths__env_nonempty(ben::String("CANOPY_RUNTIME_DIR"));
  BEN_TRACE_LINE(44);
  if ((!r.empty())) {
    return r;
  }
  BEN_TRACE_LINE(46);
  auto x = core_paths__env_nonempty(ben::String("XDG_RUNTIME_DIR"));
  BEN_TRACE_LINE(47);
  if ((!x.empty())) {
    return (ben::to_str(x) + ben::String("/canopy-ben"));
  }
  BEN_TRACE_LINE(49);
  return (ben::String("/tmp/canopy-ben-") + ben::to_str(core_paths__canopy_uid()));
}

ben::String core_paths__canopy_socket_path() {
  BEN_TRACE_FN("core_paths__canopy_socket_path", "src/core_paths.ben", 51);
  BEN_TRACE_LINE(52);
  return (ben::to_str(core_paths__canopy_runtime_dir()) + ben::String("/canopy.sock"));
}

ben::String core_paths__canopy_accounts_path() {
  BEN_TRACE_FN("core_paths__canopy_accounts_path", "src/core_paths.ben", 54);
  BEN_TRACE_LINE(55);
  return (ben::to_str(core_paths__canopy_config_dir()) + ben::String("/accounts.json"));
}

ben::String core_paths__canopy_settings_path() {
  BEN_TRACE_FN("core_paths__canopy_settings_path", "src/core_paths.ben", 57);
  BEN_TRACE_LINE(58);
  return (ben::to_str(core_paths__canopy_config_dir()) + ben::String("/settings.json"));
}

ben::String core_paths__canopy_hearth_settings_path() {
  BEN_TRACE_FN("core_paths__canopy_hearth_settings_path", "src/core_paths.ben", 60);
  BEN_TRACE_LINE(61);
  return (ben::to_str(core_paths__canopy_config_home()) + ben::String("/hearth/settings.json"));
}

ben::String core_paths__canopy_account_dir(const ben::String& account) {
  BEN_TRACE_FN("core_paths__canopy_account_dir", "src/core_paths.ben", 63);
  BEN_TRACE_LINE(64);
  return (ben::to_str(core_paths__canopy_data_dir()) + ben::String("/accounts/") + ben::to_str(account));
}

ben::String core_paths__canopy_account_db_path(const ben::String& account) {
  BEN_TRACE_FN("core_paths__canopy_account_db_path", "src/core_paths.ben", 66);
  BEN_TRACE_LINE(67);
  return (ben::to_str(core_paths__canopy_account_dir(account)) + ben::String("/state.db"));
}

ben::String core_paths__canopy_default_base() {
  BEN_TRACE_FN("core_paths__canopy_default_base", "src/core_paths.ben", 69);
  BEN_TRACE_LINE(70);
  return (ben::to_str(core_paths__canopy_home()) + ben::String("/Canopy"));
}

ben::String core_paths__canopy_hostname() {
  BEN_TRACE_FN("core_paths__canopy_hostname", "src/core_paths.ben", 72);
  BEN_TRACE_LINE(73);
  auto raw = ben::or_else(fs__read_text(ben::String("/etc/hostname")), ben::String("")).trim();
  BEN_TRACE_LINE(74);
  if ((!raw.empty())) {
    return raw;
  }
  BEN_TRACE_LINE(76);
  return ben::String("this computer");
}

bool core_paths__canopy_can_persist_live() {
  BEN_TRACE_FN("core_paths__canopy_can_persist_live", "src/core_paths.ben", 79);
  BEN_TRACE_LINE(80);
  if ((!core_paths__env_nonempty(ben::String("CANOPY_CONFIG_DIR")).empty())) {
    return true;
  }
  BEN_TRACE_LINE(82);
  if ((!core_paths__env_nonempty(ben::String("CANOPY_DATA_DIR")).empty())) {
    return true;
  }
  BEN_TRACE_LINE(84);
  if ((!core_paths__env_nonempty(ben::String("CANOPY_SAVE_LIVE")).empty())) {
    return true;
  }
  BEN_TRACE_LINE(86);
  return (core_paths__canopy_home() != ben::String("/home/ben"));
}

ben::String core_paths__canopy_shadow_dir() {
  BEN_TRACE_FN("core_paths__canopy_shadow_dir", "src/core_paths.ben", 88);
  BEN_TRACE_LINE(89);
  return (ben::to_str(core_paths__canopy_runtime_dir()) + ben::String("/state"));
}

ben::String core_paths__canopy_shadow_accounts_path() {
  BEN_TRACE_FN("core_paths__canopy_shadow_accounts_path", "src/core_paths.ben", 91);
  BEN_TRACE_LINE(92);
  return (ben::to_str(core_paths__canopy_shadow_dir()) + ben::String("/accounts.json"));
}

ben::String core_paths__canopy_shadow_settings_path() {
  BEN_TRACE_FN("core_paths__canopy_shadow_settings_path", "src/core_paths.ben", 94);
  BEN_TRACE_LINE(95);
  return (ben::to_str(core_paths__canopy_shadow_dir()) + ben::String("/settings.json"));
}

