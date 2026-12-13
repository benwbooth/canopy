#include "ben_common.hpp"

bool core_json_util__j_is_ws(int64_t b) {
  BEN_TRACE_FN("core_json_util__j_is_ws", "src/core_json_util.ben", 5);
  BEN_TRACE_LINE(6);
  return ((((b == static_cast<int64_t>(32LL)) || (b == static_cast<int64_t>(9LL))) || (b == static_cast<int64_t>(10LL))) || (b == static_cast<int64_t>(13LL)));
}

int64_t core_json_util__j_skip_ws(const ben::String& s, int64_t pos) {
  BEN_TRACE_FN("core_json_util__j_skip_ws", "src/core_json_util.ben", 8);
  BEN_TRACE_LINE(9);
  auto n = __ben_field_or_len(s);
  BEN_TRACE_LINE(10);
  auto i = pos;
  BEN_TRACE_LINE(11);
  while (((i < n) && core_json_util__j_is_ws(ben::str_byte_at(s, i)))) {
    i += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(13);
  return i;
}

int64_t core_json_util__j_find_matching(const ben::String& s, int64_t start, int64_t open_b, int64_t close_b) {
  BEN_TRACE_FN("core_json_util__j_find_matching", "src/core_json_util.ben", 15);
  BEN_TRACE_LINE(16);
  auto n = __ben_field_or_len(s);
  BEN_TRACE_LINE(17);
  if (((start >= n) || (ben::str_byte_at(s, start) != open_b))) {
    return (-static_cast<int64_t>(1LL));
  }
  BEN_TRACE_LINE(19);
  int64_t depth = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(20);
  auto in_str = false;
  BEN_TRACE_LINE(21);
  auto esc = false;
  BEN_TRACE_LINE(22);
  auto i = start;
  BEN_TRACE_LINE(23);
  while ((i < n)) {
    auto b = ben::str_byte_at(s, i);
    if (in_str) {
      if (esc) {
        esc = false;
      } else {
        if ((b == static_cast<int64_t>(92LL))) {
          esc = true;
        } else {
          if ((b == static_cast<int64_t>(34LL))) {
            in_str = false;
          }
        }
      }
    } else {
      if ((b == static_cast<int64_t>(34LL))) {
        in_str = true;
      } else {
        if ((b == open_b)) {
          depth += static_cast<int64_t>(1LL);
        } else {
          if ((b == close_b)) {
            depth -= static_cast<int64_t>(1LL);
            if ((depth == static_cast<int64_t>(0LL))) {
              return i;
            }
          }
        }
      }
    }
    i += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(42);
  return (-static_cast<int64_t>(1LL));
}

ben::Array<ben::String> core_json_util__j_read_string(const ben::String& s, int64_t start) {
  BEN_TRACE_FN("core_json_util__j_read_string", "src/core_json_util.ben", 44);
  BEN_TRACE_LINE(45);
  auto n = __ben_field_or_len(s);
  BEN_TRACE_LINE(46);
  if (((start >= n) || (ben::str_byte_at(s, start) != static_cast<int64_t>(34LL)))) {
    return ben::make_arr_or_tup(ben::String(""), ben::to_str(start));
  }
  BEN_TRACE_LINE(48);
  auto i = (start + static_cast<int64_t>(1LL));
  BEN_TRACE_LINE(49);
  auto out = ben::String("");
  BEN_TRACE_LINE(50);
  while ((i < n)) {
    auto b = ben::str_byte_at(s, i);
    if ((b == static_cast<int64_t>(34LL))) {
      return ben::make_arr_or_tup(out, ben::to_str((i + static_cast<int64_t>(1LL))));
    }
    if (((b == static_cast<int64_t>(92LL)) && ((i + static_cast<int64_t>(1LL)) < n))) {
      i += static_cast<int64_t>(1LL);
      auto c = ben::str_byte_at(s, i);
      if ((c == static_cast<int64_t>(110LL))) {
        out += ben::String("\n");
      } else {
        if ((c == static_cast<int64_t>(114LL))) {
          out += ben::String("\r");
        } else {
          if ((c == static_cast<int64_t>(116LL))) {
            out += ben::String("\t");
          } else {
            out += ben::str_from_byte(c);
          }
        }
      }
    } else {
      out += ben::str_from_byte(b);
    }
    i += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(68);
  return ben::make_arr_or_tup(ben::move(out), ben::to_str(n));
}

ben::String core_json_util__j_raw_field(const ben::String& obj, const ben::String& key) {
  BEN_TRACE_FN("core_json_util__j_raw_field", "src/core_json_util.ben", 71);
  BEN_TRACE_LINE(72);
  auto n = __ben_field_or_len(obj);
  BEN_TRACE_LINE(73);
  auto i = core_json_util__j_skip_ws(obj, static_cast<int64_t>(0LL));
  BEN_TRACE_LINE(74);
  if (((i >= n) || (ben::str_byte_at(obj, i) != static_cast<int64_t>(123LL)))) {
    return ben::String("");
  }
  BEN_TRACE_LINE(76);
  i += static_cast<int64_t>(1LL);
  BEN_TRACE_LINE(77);
  while ((i < n)) {
    i = core_json_util__j_skip_ws(obj, i);
    if (((i >= n) || (ben::str_byte_at(obj, i) == static_cast<int64_t>(125LL)))) {
      break;
    }
    if ((ben::str_byte_at(obj, i) == static_cast<int64_t>(44LL))) {
      i += static_cast<int64_t>(1LL);
      continue;
    }
    if ((ben::str_byte_at(obj, i) != static_cast<int64_t>(34LL))) {
      break;
    }
    auto kr = core_json_util__j_read_string(obj, i);
    auto k = ben::get_idx<0>(kr);
    i = string__parse_i64(ben::get_idx<1>(kr), n);
    i = core_json_util__j_skip_ws(obj, i);
    if (((i >= n) || (ben::str_byte_at(obj, i) != static_cast<int64_t>(58LL)))) {
      break;
    }
    i = core_json_util__j_skip_ws(obj, (i + static_cast<int64_t>(1LL)));
    if ((i >= n)) {
      break;
    }
    auto vb = ben::str_byte_at(obj, i);
    auto val_start = i;
    auto val_end = i;
    if ((vb == static_cast<int64_t>(34LL))) {
      auto sr = core_json_util__j_read_string(obj, i);
      val_end = string__parse_i64(ben::get_idx<1>(sr), n);
      if ((k == key)) {
        return ben::ben_slice(obj, val_start, val_end);
      }
      i = val_end;
    } else {
      if ((vb == static_cast<int64_t>(123LL))) {
        val_end = core_json_util__j_find_matching(obj, i, static_cast<int64_t>(123LL), static_cast<int64_t>(125LL));
        if ((val_end < static_cast<int64_t>(0LL))) {
          break;
        }
        val_end += static_cast<int64_t>(1LL);
        if ((k == key)) {
          return ben::ben_slice(obj, val_start, val_end);
        }
        i = val_end;
      } else {
        if ((vb == static_cast<int64_t>(91LL))) {
          val_end = core_json_util__j_find_matching(obj, i, static_cast<int64_t>(91LL), static_cast<int64_t>(93LL));
          if ((val_end < static_cast<int64_t>(0LL))) {
            break;
          }
          val_end += static_cast<int64_t>(1LL);
          if ((k == key)) {
            return ben::ben_slice(obj, val_start, val_end);
          }
          i = val_end;
        } else {
          while ((i < n)) {
            auto c = ben::str_byte_at(obj, i);
            if ((((c == static_cast<int64_t>(44LL)) || (c == static_cast<int64_t>(125LL))) || core_json_util__j_is_ws(c))) {
              break;
            }
            i += static_cast<int64_t>(1LL);
          }
          if ((k == key)) {
            return ben::ben_slice(obj, val_start, i);
          }
        }
      }
    }
  }
  BEN_TRACE_LINE(128);
  return ben::String("");
}

ben::String core_json_util__j_str_field(const ben::String& obj, const ben::String& key, const ben::String& def_val) {
  BEN_TRACE_FN("core_json_util__j_str_field", "src/core_json_util.ben", 130);
  BEN_TRACE_LINE(131);
  auto raw = core_json_util__j_raw_field(obj, key);
  BEN_TRACE_LINE(132);
  if ((raw.empty() || (raw == ben::String("null")))) {
    return def_val;
  }
  BEN_TRACE_LINE(134);
  if ((ben::str_byte_at(raw, static_cast<int64_t>(0LL)) == static_cast<int64_t>(34LL))) {
    auto sr = core_json_util__j_read_string(raw, static_cast<int64_t>(0LL));
    return ben::get_idx<0>(sr);
  }
  BEN_TRACE_LINE(137);
  return raw;
}

bool core_json_util__j_bool_field(const ben::String& obj, const ben::String& key, bool def_val) {
  BEN_TRACE_FN("core_json_util__j_bool_field", "src/core_json_util.ben", 139);
  BEN_TRACE_LINE(140);
  auto raw = core_json_util__j_raw_field(obj, key).trim();
  BEN_TRACE_LINE(141);
  if ((raw == ben::String("true"))) {
    return true;
  }
  BEN_TRACE_LINE(143);
  if ((raw == ben::String("false"))) {
    return false;
  }
  BEN_TRACE_LINE(145);
  return def_val;
}

int64_t core_json_util__j_i64_field(const ben::String& obj, const ben::String& key, int64_t def_val) {
  BEN_TRACE_FN("core_json_util__j_i64_field", "src/core_json_util.ben", 147);
  BEN_TRACE_LINE(148);
  auto raw = core_json_util__j_raw_field(obj, key).trim();
  BEN_TRACE_LINE(149);
  if ((raw.empty() || (raw == ben::String("null")))) {
    return def_val;
  }
  BEN_TRACE_LINE(151);
  return string__parse_i64(raw, def_val);
}

ben::Array<ben::String> core_json_util__j_array_elems(const ben::String& arr_raw) {
  BEN_TRACE_FN("core_json_util__j_array_elems", "src/core_json_util.ben", 154);
  BEN_TRACE_LINE(155);
  ben::Array<ben::String> out;
  BEN_TRACE_LINE(156);
  auto s = arr_raw.trim();
  BEN_TRACE_LINE(157);
  auto n = __ben_field_or_len(s);
  BEN_TRACE_LINE(158);
  if (((n < static_cast<int64_t>(2LL)) || (ben::str_byte_at(s, static_cast<int64_t>(0LL)) != static_cast<int64_t>(91LL)))) {
    return out;
  }
  BEN_TRACE_LINE(160);
  auto i = core_json_util__j_skip_ws(s, static_cast<int64_t>(1LL));
  BEN_TRACE_LINE(161);
  while ((i < n)) {
    i = core_json_util__j_skip_ws(s, i);
    if (((i >= n) || (ben::str_byte_at(s, i) == static_cast<int64_t>(93LL)))) {
      break;
    }
    if ((ben::str_byte_at(s, i) == static_cast<int64_t>(44LL))) {
      i += static_cast<int64_t>(1LL);
      continue;
    }
    auto b = ben::str_byte_at(s, i);
    if ((b == static_cast<int64_t>(34LL))) {
      auto sr = core_json_util__j_read_string(s, i);
      auto end_i = string__parse_i64(ben::get_idx<1>(sr), n);
      out.push_back(ben::get_idx<0>(sr));
      i = end_i;
    } else {
      if ((b == static_cast<int64_t>(123LL))) {
        auto end_i = core_json_util__j_find_matching(s, i, static_cast<int64_t>(123LL), static_cast<int64_t>(125LL));
        if ((end_i < static_cast<int64_t>(0LL))) {
          break;
        }
        out.push_back(ben::ben_slice(s, i, (end_i + static_cast<int64_t>(1LL))));
        i = (end_i + static_cast<int64_t>(1LL));
      } else {
        if ((b == static_cast<int64_t>(91LL))) {
          auto end_i = core_json_util__j_find_matching(s, i, static_cast<int64_t>(91LL), static_cast<int64_t>(93LL));
          if ((end_i < static_cast<int64_t>(0LL))) {
            break;
          }
          out.push_back(ben::ben_slice(s, i, (end_i + static_cast<int64_t>(1LL))));
          i = (end_i + static_cast<int64_t>(1LL));
        } else {
          auto st = i;
          while ((i < n)) {
            auto c = ben::str_byte_at(s, i);
            if ((((c == static_cast<int64_t>(44LL)) || (c == static_cast<int64_t>(93LL))) || core_json_util__j_is_ws(c))) {
              break;
            }
            i += static_cast<int64_t>(1LL);
          }
          out.push_back(ben::ben_slice(s, st, i));
        }
      }
    }
  }
  BEN_TRACE_LINE(194);
  return out;
}

ben::Array<ben::String> core_json_util__j_obj_entries(const ben::String& obj_raw) {
  BEN_TRACE_FN("core_json_util__j_obj_entries", "src/core_json_util.ben", 197);
  BEN_TRACE_LINE(198);
  ben::Array<ben::String> out;
  BEN_TRACE_LINE(199);
  auto s = obj_raw.trim();
  BEN_TRACE_LINE(200);
  auto n = __ben_field_or_len(s);
  BEN_TRACE_LINE(201);
  auto i = core_json_util__j_skip_ws(s, static_cast<int64_t>(0LL));
  BEN_TRACE_LINE(202);
  if (((i >= n) || (ben::str_byte_at(s, i) != static_cast<int64_t>(123LL)))) {
    return out;
  }
  BEN_TRACE_LINE(204);
  i += static_cast<int64_t>(1LL);
  BEN_TRACE_LINE(205);
  while ((i < n)) {
    i = core_json_util__j_skip_ws(s, i);
    if (((i >= n) || (ben::str_byte_at(s, i) == static_cast<int64_t>(125LL)))) {
      break;
    }
    if ((ben::str_byte_at(s, i) == static_cast<int64_t>(44LL))) {
      i += static_cast<int64_t>(1LL);
      continue;
    }
    if ((ben::str_byte_at(s, i) != static_cast<int64_t>(34LL))) {
      break;
    }
    auto kr = core_json_util__j_read_string(s, i);
    auto k = ben::get_idx<0>(kr);
    i = string__parse_i64(ben::get_idx<1>(kr), n);
    i = core_json_util__j_skip_ws(s, i);
    if (((i >= n) || (ben::str_byte_at(s, i) != static_cast<int64_t>(58LL)))) {
      break;
    }
    i = core_json_util__j_skip_ws(s, (i + static_cast<int64_t>(1LL)));
    if ((i >= n)) {
      break;
    }
    auto vb = ben::str_byte_at(s, i);
    if ((vb == static_cast<int64_t>(34LL))) {
      auto sr = core_json_util__j_read_string(s, i);
      out.push_back((ben::to_str(k) + ben::String("\t") + ben::to_str(ben::get_idx<0>(sr))));
      i = string__parse_i64(ben::get_idx<1>(sr), n);
    } else {
      if ((vb == static_cast<int64_t>(123LL))) {
        auto e = core_json_util__j_find_matching(s, i, static_cast<int64_t>(123LL), static_cast<int64_t>(125LL));
        if ((e < static_cast<int64_t>(0LL))) {
          break;
        }
        out.push_back((ben::to_str(k) + ben::String("\t") + ben::to_str(ben::ben_slice(s, i, (e + static_cast<int64_t>(1LL))))));
        i = (e + static_cast<int64_t>(1LL));
      } else {
        if ((vb == static_cast<int64_t>(91LL))) {
          auto e = core_json_util__j_find_matching(s, i, static_cast<int64_t>(91LL), static_cast<int64_t>(93LL));
          if ((e < static_cast<int64_t>(0LL))) {
            break;
          }
          out.push_back((ben::to_str(k) + ben::String("\t") + ben::to_str(ben::ben_slice(s, i, (e + static_cast<int64_t>(1LL))))));
          i = (e + static_cast<int64_t>(1LL));
        } else {
          auto st = i;
          while ((i < n)) {
            auto c = ben::str_byte_at(s, i);
            if ((((c == static_cast<int64_t>(44LL)) || (c == static_cast<int64_t>(125LL))) || core_json_util__j_is_ws(c))) {
              break;
            }
            i += static_cast<int64_t>(1LL);
          }
          out.push_back((ben::to_str(k) + ben::String("\t") + ben::to_str(ben::ben_slice(s, st, i))));
        }
      }
    }
  }
  BEN_TRACE_LINE(248);
  return out;
}

