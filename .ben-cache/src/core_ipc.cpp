#include "ben_common.hpp"

int64_t core_ipc__ipc_libc(const ben::String& sym) {
  BEN_TRACE_FN("core_ipc__ipc_libc", "src/core_ipc.ben", 11);
  BEN_TRACE_LINE(12);
  auto h = ben::ffi_dlopen(ben::String(""));
  return ben::ffi_dlsym(h, sym);
}

int64_t core_ipc__ipc_sext(int64_t v) {
  BEN_TRACE_FN("core_ipc__ipc_sext", "src/core_ipc.ben", 16);
  BEN_TRACE_LINE(17);
  auto u = (v & static_cast<int64_t>(4294967295LL));
  BEN_TRACE_LINE(18);
  if ((u >= static_cast<int64_t>(2147483648LL))) {
    return (u - static_cast<int64_t>(4294967296LL));
  }
  BEN_TRACE_LINE(20);
  return u;
}

int64_t core_ipc__ipc_unix_listen(const ben::String& sock_path) {
  BEN_TRACE_FN("core_ipc__ipc_unix_listen", "src/core_ipc.ben", 22);
  BEN_TRACE_LINE(23);
  (void)(fs__mkdir_p(fs__parent_dir(sock_path)));
  BEN_TRACE_LINE(24);
  (void)(fs__remove_file(sock_path));
  BEN_TRACE_LINE(25);
  auto fn_socket = core_ipc__ipc_libc(ben::String("socket"));
  auto fn_bind = core_ipc__ipc_libc(ben::String("bind"));
  auto fn_listen = core_ipc__ipc_libc(ben::String("listen"));
  auto fn_close = core_ipc__ipc_libc(ben::String("close"));
  auto fd = core_ipc__ipc_sext(ben::ffi_call3(fn_socket, static_cast<int64_t>(1LL), static_cast<int64_t>(524289LL), static_cast<int64_t>(0LL)));
  if ((fd < static_cast<int64_t>(0LL))) {
    return (-static_cast<int64_t>(1LL));
  }
  auto addr = ben::ffi_alloc(static_cast<int64_t>(110LL));
  ben::ffi_memset(addr, static_cast<int64_t>(0LL), static_cast<int64_t>(110LL));
  ben::ffi_write_u8(addr, static_cast<int64_t>(0LL), static_cast<int64_t>(1LL));
  ben::ffi_write_u8(addr, static_cast<int64_t>(1LL), static_cast<int64_t>(0LL));
  auto plen = __ben_field_or_len(sock_path);
  if ((plen > static_cast<int64_t>(107LL))) {
    plen = static_cast<int64_t>(107LL);
  }
  int64_t i = static_cast<int64_t>(0LL);
  while ((i < plen)) {
    ben::ffi_write_u8(addr, (static_cast<int64_t>(2LL) + i), ben::str_byte_at(sock_path, i));
    i += static_cast<int64_t>(1LL);
  }
  auto br = core_ipc__ipc_sext(ben::ffi_call3(fn_bind, fd, addr, static_cast<int64_t>(110LL)));
  ben::ffi_free(addr);
  if ((br != static_cast<int64_t>(0LL))) {
    (void)(ben::ffi_call1(fn_close, fd));
    return (-static_cast<int64_t>(1LL));
  }
  auto lr = core_ipc__ipc_sext(ben::ffi_call2(fn_listen, fd, static_cast<int64_t>(32LL)));
  if ((lr != static_cast<int64_t>(0LL))) {
    (void)(ben::ffi_call1(fn_close, fd));
    return (-static_cast<int64_t>(1LL));
  }
  return fd;
}

ben::String core_ipc__ipc_read_line(int64_t fd) {
  BEN_TRACE_FN("core_ipc__ipc_read_line", "src/core_ipc.ben", 55);
  BEN_TRACE_LINE(56);
  auto out = ben::String("");
  BEN_TRACE_LINE(57);
  {
    auto fn_read = core_ipc__ipc_libc(ben::String("read"));
    auto buf = ben::ffi_alloc(static_cast<int64_t>(1LL));
    while ((__ben_field_or_len(out) < static_cast<int64_t>(65536LL))) {
      auto n = core_ipc__ipc_sext(ben::ffi_call3(fn_read, fd, buf, static_cast<int64_t>(1LL)));
      if ((n <= static_cast<int64_t>(0LL))) {
        break;
      }
      auto b = ben::ffi_read_u8(buf, static_cast<int64_t>(0LL));
      if ((b == static_cast<int64_t>(10LL))) {
        break;
      }
      out += ben::str_from_byte(b);
    }
    ben::ffi_free(buf);
  }
  BEN_TRACE_LINE(69);
  return out;
}

int64_t core_ipc__ipc_connect() {
  BEN_TRACE_FN("core_ipc__ipc_connect", "src/core_ipc.ben", 71);
  BEN_TRACE_LINE(72);
  return net__unix_connect(core_paths__canopy_socket_path(), static_cast<int64_t>(2500LL));
}

bool core_ipc__ipc_start_daemon() {
  BEN_TRACE_FN("core_ipc__ipc_start_daemon", "src/core_ipc.ben", 74);
  BEN_TRACE_LINE(75);
  auto d_bin = ben::String("/home/ben/src/canopy-ben/out/canopyd");
  BEN_TRACE_LINE(76);
  if ((!ben::fs_exists(d_bin))) {
    if ((!process__which(ben::String("canopyd")).empty())) {
      d_bin = process__which(ben::String("canopyd"));
    } else {
      return false;
    }
  }
  BEN_TRACE_LINE(81);
  (void)(fs__mkdir_p(core_paths__canopy_runtime_dir()));
  BEN_TRACE_LINE(82);
  (void)(ben::proc_exec(ben::String("/bin/sh"), ben::make_arr_or_tup(ben::String("-c"), ben::String("nohup '$1' >/dev/null 2>&1 </dev/null &"), ben::String("sh"), ben::move(d_bin))));
  BEN_TRACE_LINE(83);
  int64_t i = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(84);
  {
    auto h = ben::ffi_dlopen(ben::String(""));
    auto fn_usleep = ben::ffi_dlsym(h, ben::String("usleep"));
    while ((i < static_cast<int64_t>(25LL))) {
      if ((fn_usleep != static_cast<int64_t>(0LL))) {
        (void)(ben::ffi_call1(fn_usleep, static_cast<int64_t>(60000LL)));
      }
      auto fd = core_ipc__ipc_connect();
      if ((fd >= static_cast<int64_t>(0LL))) {
        net__unix_close(fd);
        return true;
      }
      i += static_cast<int64_t>(1LL);
    }
  }
  BEN_TRACE_LINE(95);
  return false;
}

ben::String core_ipc__ipc_call(const ben::String& cmd, const ben::String& args_json) {
  BEN_TRACE_FN("core_ipc__ipc_call", "src/core_ipc.ben", 97);
  BEN_TRACE_LINE(98);
  auto fd = core_ipc__ipc_connect();
  BEN_TRACE_LINE(99);
  if ((fd < static_cast<int64_t>(0LL))) {
    (void)(core_ipc__ipc_start_daemon());
    fd = core_ipc__ipc_connect();
  }
  BEN_TRACE_LINE(102);
  if ((fd < static_cast<int64_t>(0LL))) {
    return ben::String("");
  }
  BEN_TRACE_LINE(104);
  auto payload = args_json.trim();
  BEN_TRACE_LINE(105);
  if ((payload.empty() || (payload == ben::String("{}")))) {
    payload = (ben::String("{\"req\":1,\"cmd\":") + ben::to_str(json__quote(cmd)) + ben::String("}"));
  } else {
    if (ben::str_starts_with(payload, ben::String("{"))) {
      auto inner = ben::ben_slice(payload, static_cast<int64_t>(1LL), (__ben_field_or_len(payload) - static_cast<int64_t>(1LL))).trim();
      if (inner.empty()) {
        payload = (ben::String("{\"req\":1,\"cmd\":") + ben::to_str(json__quote(cmd)) + ben::String("}"));
      } else {
        payload = (ben::String("{\"req\":1,\"cmd\":") + ben::to_str(json__quote(cmd)) + ben::String(",") + ben::to_str(inner) + ben::String("}"));
      }
    }
  }
  BEN_TRACE_LINE(113);
  (void)(net__unix_write(fd, (ben::to_str(payload) + ben::String("\n"))));
  BEN_TRACE_LINE(114);
  auto resp = core_ipc__ipc_read_line(fd);
  BEN_TRACE_LINE(115);
  net__unix_close(fd);
  BEN_TRACE_LINE(116);
  return resp;
}

