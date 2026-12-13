#include "ben_common.hpp"

ben::String core_ignore__canopy_part_dir() {
  BEN_TRACE_FN("core_ignore__canopy_part_dir", "src/core_ignore.ben", 4);
  BEN_TRACE_LINE(5);
  return ben::String(".canopy-part");
}

bool core_ignore__ignore_builtin(const ben::String& name, bool is_dir) {
  BEN_TRACE_FN("core_ignore__ignore_builtin", "src/core_ignore.ben", 7);
  BEN_TRACE_LINE(8);
  if ((name == ben::String(".canopy-part"))) {
    return true;
  }
  BEN_TRACE_LINE(10);
  if ((is_dir && (ben::str_starts_with(name, ben::String(".Trash-")) || (name == ben::String(".Trash"))))) {
    return true;
  }
  BEN_TRACE_LINE(12);
  if ((((((ben::str_starts_with(name, ben::String(".~lock")) || ben::str_starts_with(name, ben::String("~$"))) || ben::str_starts_with(name, ben::String(".~$"))) || ben::str_starts_with(name, ben::String("._"))) || ben::str_starts_with(name, ben::String("#"))) || ben::str_starts_with(name, ben::String(".trash-")))) {
    return true;
  }
  BEN_TRACE_LINE(14);
  if ((((((((ben::str_ends_with(name, ben::String(".tmp")) || ben::str_ends_with(name, ben::String(".swp"))) || ben::str_ends_with(name, ben::String("~"))) || ben::str_ends_with(name, ben::String("___jb_tmp___"))) || ben::str_ends_with(name, ben::String("___jb_old___"))) || ben::str_ends_with(name, ben::String(".asta.bak"))) || ben::str_ends_with(name, ben::String(".idlk"))) || ben::str_ends_with(name, ben::String(".insyncdl")))) {
    return true;
  }
  BEN_TRACE_LINE(16);
  return ben::contains_any(name, ben::String("(autosaved)"));
}

bool core_ignore__glob_match_pat(const ben::String& pat, const ben::String& text) {
  BEN_TRACE_FN("core_ignore__glob_match_pat", "src/core_ignore.ben", 18);
  BEN_TRACE_LINE(19);
  auto pn = __ben_field_or_len(pat);
  BEN_TRACE_LINE(20);
  auto tn = __ben_field_or_len(text);
  BEN_TRACE_LINE(21);
  int64_t pi = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(22);
  int64_t ti = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(23);
  int64_t star_p = (-static_cast<int64_t>(1LL));
  BEN_TRACE_LINE(24);
  int64_t star_t = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(25);
  while ((ti < tn)) {
    if (((pi < pn) && (ben::str_byte_at(pat, pi) == static_cast<int64_t>(42LL)))) {
      star_p = pi;
      star_t = ti;
      pi += static_cast<int64_t>(1LL);
    } else {
      if (((pi < pn) && ((ben::str_byte_at(pat, pi) == static_cast<int64_t>(63LL)) || (ben::str_byte_at(pat, pi) == ben::str_byte_at(text, ti))))) {
        pi += static_cast<int64_t>(1LL);
        ti += static_cast<int64_t>(1LL);
      } else {
        if ((star_p >= static_cast<int64_t>(0LL))) {
          pi = (star_p + static_cast<int64_t>(1LL));
          star_t += static_cast<int64_t>(1LL);
          ti = star_t;
        } else {
          return false;
        }
      }
    }
  }
  BEN_TRACE_LINE(39);
  while (((pi < pn) && (ben::str_byte_at(pat, pi) == static_cast<int64_t>(42LL)))) {
    pi += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(41);
  return (pi == pn);
}

bool core_ignore__match_single_rule(const ben::String& rule, const ben::String& rel, bool is_dir) {
  BEN_TRACE_FN("core_ignore__match_single_rule", "src/core_ignore.ben", 43);
  BEN_TRACE_LINE(44);
  auto r = rule.trim();
  BEN_TRACE_LINE(45);
  if ((r.empty() || ben::str_starts_with(r, ben::String("#")))) {
    return false;
  }
  BEN_TRACE_LINE(47);
  auto dir_only = false;
  BEN_TRACE_LINE(48);
  if (ben::str_ends_with(r, ben::String("/"))) {
    dir_only = true;
    r = ben::ben_slice(r, static_cast<int64_t>(0LL), (__ben_field_or_len(r) - static_cast<int64_t>(1LL)));
  }
  BEN_TRACE_LINE(51);
  if (ben::str_starts_with(r, ben::String("/"))) {
    r = ben::ben_slice(r, static_cast<int64_t>(1LL), static_cast<int64_t>(r.size()));
  }
  BEN_TRACE_LINE(53);
  if ((dir_only && (!is_dir))) {
    if (ben::contains_any(rel, ben::String("/"))) {
      auto seg = rel;
      while (ben::contains_any(seg, ben::String("/"))) {
        int64_t idx = (-static_cast<int64_t>(1LL));
        int64_t k = static_cast<int64_t>(0LL);
        while ((k < __ben_field_or_len(seg))) {
          if ((ben::str_byte_at(seg, k) == static_cast<int64_t>(47LL))) {
            idx = k;
          }
          k += static_cast<int64_t>(1LL);
        }
        if ((idx < static_cast<int64_t>(0LL))) {
          break;
        }
        seg = ben::ben_slice(seg, static_cast<int64_t>(0LL), idx);
        if (core_ignore__glob_match_pat(r, seg)) {
          return true;
        }
      }
    }
    return false;
  }
  BEN_TRACE_LINE(70);
  if (ben::contains_any(r, ben::String("/"))) {
    if (core_ignore__glob_match_pat(r, rel)) {
      return true;
    }
    return ben::str_starts_with(rel, (ben::to_str(r) + ben::String("/")));
  }
  BEN_TRACE_LINE(75);
  auto segs = ben::str_split(rel, ben::String("/"));
  BEN_TRACE_LINE(76);
  { auto __ben_iter = segs;
  for (const auto& s : __ben_iter) {
    if (core_ignore__glob_match_pat(r, s)) {
      return true;
    }
  } }
  BEN_TRACE_LINE(79);
  return false;
}

bool core_ignore__ignore_is_ignored(const ben::Array<ben::String>& rules, const ben::String& rel, bool is_dir) {
  BEN_TRACE_FN("core_ignore__ignore_is_ignored", "src/core_ignore.ben", 81);
  BEN_TRACE_LINE(82);
  auto segs = ben::str_split(rel, ben::String("/"));
  BEN_TRACE_LINE(83);
  auto name = rel;
  BEN_TRACE_LINE(84);
  if ((__ben_field_or_len(segs) > static_cast<int64_t>(0LL))) {
    name = segs[(__ben_field_or_len(segs) - static_cast<int64_t>(1LL))];
  }
  BEN_TRACE_LINE(86);
  if (core_ignore__ignore_builtin(name, is_dir)) {
    return true;
  }
  BEN_TRACE_LINE(88);
  auto ignored = false;
  BEN_TRACE_LINE(89);
  { auto __ben_iter = rules;
  for (const auto& raw : __ben_iter) {
    auto t = raw.trim();
    if ((t.empty() || ben::str_starts_with(t, ben::String("#")))) {
      continue;
    }
    if (ben::str_starts_with(t, ben::String("!"))) {
      auto neg = ben::ben_slice(t, static_cast<int64_t>(1LL), static_cast<int64_t>(t.size()));
      if (core_ignore__match_single_rule(neg, rel, is_dir)) {
        ignored = false;
      }
    } else {
      if (core_ignore__match_single_rule(t, rel, is_dir)) {
        ignored = true;
      }
    }
  } }
  BEN_TRACE_LINE(100);
  return ignored;
}

