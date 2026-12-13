#include "ben_common.hpp"

ben::String core_trash__trash_home_dir() {
  BEN_TRACE_FN("core_trash__trash_home_dir", "src/core_trash.ben", 8);
  BEN_TRACE_LINE(9);
  auto x = ben::or_else(ben::env_get(ben::String("XDG_DATA_HOME")), ben::String(""));
  BEN_TRACE_LINE(10);
  if ((!x.empty())) {
    return (ben::to_str(x) + ben::String("/Trash"));
  }
  BEN_TRACE_LINE(12);
  return (ben::to_str(core_paths__canopy_home()) + ben::String("/.local/share/Trash"));
}

ben::String core_trash__trash_escape_path(const ben::String& p) {
  BEN_TRACE_FN("core_trash__trash_escape_path", "src/core_trash.ben", 14);
  BEN_TRACE_LINE(15);
  auto out = ben::String("");
  BEN_TRACE_LINE(16);
  auto n = __ben_field_or_len(p);
  BEN_TRACE_LINE(17);
  int64_t i = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(18);
  while ((i < n)) {
    auto b = ben::str_byte_at(p, i);
    if ((b == static_cast<int64_t>(32LL))) {
      out += ben::String("%20");
    } else {
      if ((b == static_cast<int64_t>(37LL))) {
        out += ben::String("%25");
      } else {
        if ((b == static_cast<int64_t>(35LL))) {
          out += ben::String("%23");
        } else {
          if ((b == static_cast<int64_t>(63LL))) {
            out += ben::String("%3F");
          } else {
            if ((b == static_cast<int64_t>(34LL))) {
              out += ben::String("%22");
            } else {
              out += ben::str_from_byte(b);
            }
          }
        }
      }
    }
    i += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(33);
  return out;
}

ben::String core_trash__trash_move(const ben::String& path) {
  BEN_TRACE_FN("core_trash__trash_move", "src/core_trash.ben", 35);
  BEN_TRACE_LINE(36);
  if ((!ben::fs_exists(path))) {
    return ben::String("");
  }
  BEN_TRACE_LINE(38);
  auto tdir = core_trash__trash_home_dir();
  BEN_TRACE_LINE(39);
  auto files_dir = (ben::to_str(tdir) + ben::String("/files"));
  BEN_TRACE_LINE(40);
  auto info_dir = (ben::to_str(tdir) + ben::String("/info"));
  BEN_TRACE_LINE(41);
  (void)(fs__mkdir_p(files_dir));
  BEN_TRACE_LINE(42);
  (void)(fs__mkdir_p(info_dir));
  BEN_TRACE_LINE(43);
  auto name = fs__basename(path);
  BEN_TRACE_LINE(44);
  auto stem = name;
  BEN_TRACE_LINE(45);
  auto ext = ben::String("");
  BEN_TRACE_LINE(46);
  int64_t dot_pos = (-static_cast<int64_t>(1LL));
  BEN_TRACE_LINE(47);
  int64_t k = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(48);
  while ((k < __ben_field_or_len(name))) {
    if (((ben::str_byte_at(name, k) == static_cast<int64_t>(46LL)) && (k > static_cast<int64_t>(0LL)))) {
      dot_pos = k;
    }
    k += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(52);
  if ((dot_pos > static_cast<int64_t>(0LL))) {
    stem = ben::ben_slice(name, static_cast<int64_t>(0LL), dot_pos);
    ext = ben::ben_slice(name, dot_pos, static_cast<int64_t>(name.size()));
  }
  BEN_TRACE_LINE(55);
  int64_t n = static_cast<int64_t>(1LL);
  BEN_TRACE_LINE(56);
  while ((n < static_cast<int64_t>(1000LL))) {
    auto id = name;
    if ((n > static_cast<int64_t>(1LL))) {
      id = (ben::to_str(stem) + ben::String(".") + ben::to_str(n) + ben::to_str(ext));
    }
    auto target = (ben::to_str(files_dir) + ben::String("/") + ben::to_str(id));
    auto info_p = (ben::to_str(info_dir) + ben::String("/") + ben::to_str(id) + ben::String(".trashinfo"));
    if (((!ben::fs_exists(target)) && (!ben::fs_exists(info_p)))) {
      auto info = (ben::String("[Trash Info]\nPath=") + ben::to_str(core_trash__trash_escape_path(path)) + ben::String("\nDeletionDate=") + ben::to_str(ben::time_unix_secs()) + ben::String("\n"));
      (void)(fs__write_text(info_p, info));
      (void)(fs__move_path(path, target));
      return target;
    }
    n += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(68);
  return ben::String("");
}

