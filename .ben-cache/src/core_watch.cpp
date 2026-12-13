#include "ben_common.hpp"

int64_t core_watch__inotify_libc(const ben::String& sym) {
  BEN_TRACE_FN("core_watch__inotify_libc", "src/core_watch.ben", 10);
  BEN_TRACE_LINE(11);
  auto h = ben::ffi_dlopen(ben::String(""));
  return ben::ffi_dlsym(h, sym);
}

int64_t core_watch__inotify_sext(int64_t v) {
  BEN_TRACE_FN("core_watch__inotify_sext", "src/core_watch.ben", 15);
  BEN_TRACE_LINE(16);
  auto u = (v & static_cast<int64_t>(4294967295LL));
  BEN_TRACE_LINE(17);
  if ((u >= static_cast<int64_t>(2147483648LL))) {
    return (u - static_cast<int64_t>(4294967296LL));
  }
  BEN_TRACE_LINE(19);
  return u;
}

InotifyWatch core_watch__inotify_open() {
  BEN_TRACE_FN("core_watch__inotify_open", "src/core_watch.ben", 21);
  BEN_TRACE_LINE(22);
  int64_t fd = (-static_cast<int64_t>(1LL));
  BEN_TRACE_LINE(23);
  {
    auto fn_init = core_watch__inotify_libc(ben::String("inotify_init1"));
    if ((fn_init != static_cast<int64_t>(0LL))) {
      fd = core_watch__inotify_sext(ben::ffi_call1(fn_init, static_cast<int64_t>(526336LL)));
    }
  }
  BEN_TRACE_LINE(28);
  return InotifyWatch{fd, {}};
}

int64_t core_watch__inotify_add_dir(InotifyWatch& w, const ben::String& dir) {
  BEN_TRACE_FN("core_watch__inotify_add_dir", "src/core_watch.ben", 30);
  BEN_TRACE_LINE(31);
  if (((w.fd < static_cast<int64_t>(0LL)) || (!fs_is_dir(dir)))) {
    return (-static_cast<int64_t>(1LL));
  }
  BEN_TRACE_LINE(33);
  int64_t wd = (-static_cast<int64_t>(1LL));
  BEN_TRACE_LINE(34);
  {
    auto fn_add = core_watch__inotify_libc(ben::String("inotify_add_watch"));
    if ((fn_add != static_cast<int64_t>(0LL))) {
      wd = core_watch__inotify_sext(ben::ffi_call3(fn_add, w.fd, ben::ffi_cstr(dir), static_cast<int64_t>(972LL)));
    }
  }
  BEN_TRACE_LINE(39);
  if ((wd >= static_cast<int64_t>(0LL))) {
    w.wd_paths.push_back((ben::to_str(wd) + ben::String("\t") + ben::to_str(dir)));
  }
  BEN_TRACE_LINE(41);
  return wd;
}

int64_t core_watch__inotify_poll(const InotifyWatch& w) {
  BEN_TRACE_FN("core_watch__inotify_poll", "src/core_watch.ben", 43);
  BEN_TRACE_LINE(44);
  if ((w.fd < static_cast<int64_t>(0LL))) {
    return static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(46);
  int64_t count = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(47);
  {
    auto fn_read = core_watch__inotify_libc(ben::String("read"));
    auto buf = ben::ffi_alloc(static_cast<int64_t>(4096LL));
    auto n = core_watch__inotify_sext(ben::ffi_call3(fn_read, w.fd, buf, static_cast<int64_t>(4096LL)));
    if ((n > static_cast<int64_t>(0LL))) {
      int64_t off = static_cast<int64_t>(0LL);
      while (((off + static_cast<int64_t>(16LL)) <= n)) {
        auto name_len = ben::ffi_read_u32(buf, (off + static_cast<int64_t>(12LL)));
        count += static_cast<int64_t>(1LL);
        off += (static_cast<int64_t>(16LL) + name_len);
      }
    }
    ben::ffi_free(buf);
  }
  BEN_TRACE_LINE(58);
  return count;
}

void core_watch__inotify_close(InotifyWatch& w) {
  BEN_TRACE_FN("core_watch__inotify_close", "src/core_watch.ben", 60);
  BEN_TRACE_LINE(61);
  if ((w.fd >= static_cast<int64_t>(0LL))) {
    {
      auto fn_close = core_watch__inotify_libc(ben::String("close"));
      (void)(ben::ffi_call1(fn_close, w.fd));
    }
    w.fd = (-static_cast<int64_t>(1LL));
  }
}

