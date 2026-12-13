#include "ben_common.hpp"

ben::String core_tray__tray_icon_name(const ben::String& state) {
  BEN_TRACE_FN("core_tray__tray_icon_name", "src/core_tray.ben", 11);
  BEN_TRACE_LINE(12);
  if ((state == ben::String("syncing"))) {
    return ben::String("canopy-tray-syncing-dark");
  }
  BEN_TRACE_LINE(14);
  if ((state == ben::String("paused"))) {
    return ben::String("canopy-tray-paused-dark");
  }
  BEN_TRACE_LINE(16);
  if ((state == ben::String("offline"))) {
    return ben::String("canopy-tray-offline-dark");
  }
  BEN_TRACE_LINE(18);
  if (((state == ben::String("error")) || (state == ben::String("signed_out")))) {
    return ben::String("canopy-tray-error-dark");
  }
  BEN_TRACE_LINE(20);
  return ben::String("canopy-tray-synced-dark");
}

ben::String core_tray__tray_status_label(const ben::String& state) {
  BEN_TRACE_FN("core_tray__tray_status_label", "src/core_tray.ben", 22);
  BEN_TRACE_LINE(23);
  if ((state == ben::String("syncing"))) {
    return ben::String("Syncing…");
  }
  BEN_TRACE_LINE(25);
  if ((state == ben::String("paused"))) {
    return ben::String("Paused");
  }
  BEN_TRACE_LINE(27);
  if ((state == ben::String("offline"))) {
    return ben::String("Offline: waiting for the network");
  }
  BEN_TRACE_LINE(29);
  if ((state == ben::String("error"))) {
    return ben::String("Some items need attention");
  }
  BEN_TRACE_LINE(31);
  if ((state == ben::String("signed_out"))) {
    return ben::String("Sign in again to keep syncing");
  }
  BEN_TRACE_LINE(33);
  return ben::String("Up to date");
}

ben::String core_tray__tray_build_menu_spec(bool paused, const ben::String& state) {
  BEN_TRACE_FN("core_tray__tray_build_menu_spec", "src/core_tray.ben", 35);
  BEN_TRACE_LINE(36);
  auto lbl = core_tray__tray_status_label(state);
  BEN_TRACE_LINE(37);
  auto p_lbl = ben::String("Pause Syncing");
  BEN_TRACE_LINE(38);
  if (paused) {
    p_lbl = ben::String("Resume Syncing");
  }
  BEN_TRACE_LINE(40);
  return (ben::String("M\tCanopy\nI\t") + ben::to_str(lbl) + ben::String("\tnoop\t0\nS\nI\t") + ben::to_str(p_lbl) + ben::String("\taction:toggle_pause\t1\nI\tLook for Changes Now\taction:sync_now\t1\nS\nI\tOpen Canopy\taction:show_window\t1\nI\tQuit Canopy\taction:quit\t1\n"));
}

TrayService core_tray__tray_register(const ben::String& state) {
  BEN_TRACE_FN("core_tray__tray_register", "src/core_tray.ben", 43);
  BEN_TRACE_LINE(44);
  int64_t conn = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(45);
  auto ok = false;
  BEN_TRACE_LINE(46);
  {
    auto h = ben::ffi_dlopen(ben::String("libdbus-1.so.3"));
    if ((h != static_cast<int64_t>(0LL))) {
      auto fn_bus = ben::ffi_dlsym(h, ben::String("dbus_bus_get"));
      auto fn_name = ben::ffi_dlsym(h, ben::String("dbus_bus_request_name"));
      if ((fn_bus != static_cast<int64_t>(0LL))) {
        auto err = ben::ffi_alloc(static_cast<int64_t>(64LL));
        ben::ffi_memset(err, static_cast<int64_t>(0LL), static_cast<int64_t>(64LL));
        conn = ben::ffi_call2(fn_bus, static_cast<int64_t>(0LL), err);
        ben::ffi_free(err);
        if (((conn != static_cast<int64_t>(0LL)) && (fn_name != static_cast<int64_t>(0LL)))) {
          (void)(ben::ffi_call4(fn_name, conn, ben::ffi_cstr(ben::String("org.kde.StatusNotifierItem-canopy-ben")), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)));
          ok = true;
        }
      }
    }
  }
  BEN_TRACE_LINE(59);
  return TrayService{conn, ok, state};
}

bool core_tray__tray_notify(const ben::String& summary, const ben::String& body) {
  BEN_TRACE_FN("core_tray__tray_notify", "src/core_tray.ben", 61);
  BEN_TRACE_LINE(62);
  auto sent = false;
  BEN_TRACE_LINE(63);
  {
    auto h = ben::ffi_dlopen(ben::String("libdbus-1.so.3"));
    if ((h != static_cast<int64_t>(0LL))) {
      auto fn_bus = ben::ffi_dlsym(h, ben::String("dbus_bus_get"));
      auto fn_new_call = ben::ffi_dlsym(h, ben::String("dbus_message_new_method_call"));
      auto fn_send = ben::ffi_dlsym(h, ben::String("dbus_connection_send"));
      auto fn_flush = ben::ffi_dlsym(h, ben::String("dbus_connection_flush"));
      auto fn_unref = ben::ffi_dlsym(h, ben::String("dbus_message_unref"));
      if ((((fn_bus != static_cast<int64_t>(0LL)) && (fn_new_call != static_cast<int64_t>(0LL))) && (fn_send != static_cast<int64_t>(0LL)))) {
        auto err = ben::ffi_alloc(static_cast<int64_t>(64LL));
        ben::ffi_memset(err, static_cast<int64_t>(0LL), static_cast<int64_t>(64LL));
        auto conn = ben::ffi_call2(fn_bus, static_cast<int64_t>(0LL), err);
        ben::ffi_free(err);
        if ((conn != static_cast<int64_t>(0LL))) {
          auto msg = ben::ffi_call4(fn_new_call, ben::ffi_cstr(ben::String("org.freedesktop.Notifications")), ben::ffi_cstr(ben::String("/org/freedesktop/Notifications")), ben::ffi_cstr(ben::String("org.freedesktop.Notifications")), ben::ffi_cstr(ben::String("Notify")));
          if ((msg != static_cast<int64_t>(0LL))) {
            (void)(ben::ffi_call3(fn_send, conn, msg, static_cast<int64_t>(0LL)));
            if ((fn_flush != static_cast<int64_t>(0LL))) {
              (void)(ben::ffi_call1(fn_flush, conn));
            }
            if ((fn_unref != static_cast<int64_t>(0LL))) {
              (void)(ben::ffi_call1(fn_unref, msg));
            }
            sent = true;
          }
        }
      }
    }
  }
  BEN_TRACE_LINE(85);
  return sent;
}

