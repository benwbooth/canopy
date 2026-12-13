#include "ben_common.hpp"

void core_engine__scan_local_tree(const ben::String& base_dir, const ben::String& rel_pfx, const ben::Array<ben::String>& rules, ben::Array<LocalEntry>& out) {
  BEN_TRACE_FN("core_engine__scan_local_tree", "src/core_engine.ben", 19);
  BEN_TRACE_LINE(20);
  if ((!ben::fs_exists(base_dir))) {
    return;
  }
  BEN_TRACE_LINE(22);
  { auto __ben_iter = fs__list_dir(base_dir);
  for (const auto& name : __ben_iter) {
    if (((name == ben::String(".")) || (name == ben::String("..")))) {
      continue;
    }
    auto rel = name;
    if ((!rel_pfx.empty())) {
      rel = (ben::to_str(rel_pfx) + ben::String("/") + ben::to_str(name));
    }
    auto full = (ben::to_str(base_dir) + ben::String("/") + ben::to_str(name));
    auto is_d = fs_is_dir(full);
    if (core_ignore__ignore_is_ignored(rules, rel, is_d)) {
      continue;
    }
    out.push_back(LocalEntry{rel, is_d});
    if ((is_d && (__ben_field_or_len(out) < static_cast<int64_t>(2000LL)))) {
      core_engine__scan_local_tree(full, rel, rules, out);
    }
  } }
}

bool core_engine__has_base_path(const ben::Array<CanopyBaseRow>& base_rows, const ben::String& rel) {
  BEN_TRACE_FN("core_engine__has_base_path", "src/core_engine.ben", 36);
  BEN_TRACE_LINE(37);
  { auto __ben_iter = base_rows;
  for (const auto& b : __ben_iter) {
    if ((b.path == rel)) {
      return true;
    }
  } }
  BEN_TRACE_LINE(40);
  return false;
}

bool core_engine__has_local_path(const ben::Array<LocalEntry>& entries, const ben::String& rel) {
  BEN_TRACE_FN("core_engine__has_local_path", "src/core_engine.ben", 42);
  BEN_TRACE_LINE(43);
  { auto __ben_iter = entries;
  for (const auto& e : __ben_iter) {
    if ((e.rel == rel)) {
      return true;
    }
  } }
  BEN_TRACE_LINE(46);
  return false;
}

ben::Array<PlanAction> core_engine__engine_plan_root(const CanopyAccount& acc, const CanopyRoot& rt) {
  BEN_TRACE_FN("core_engine__engine_plan_root", "src/core_engine.ben", 49);
  BEN_TRACE_LINE(50);
  ben::Array<PlanAction> plan;
  BEN_TRACE_LINE(51);
  auto base_rows = core_db__canopy_db_base_all(acc.id, rt.id);
  BEN_TRACE_LINE(52);
  ben::Array<LocalEntry> locals;
  BEN_TRACE_LINE(53);
  if (ben::fs_exists(rt.local)) {
    core_engine__scan_local_tree(rt.local, ben::String(""), acc.ignore_rules, locals);
  }
  BEN_TRACE_LINE(56);
  { auto __ben_iter = locals;
  for (const auto& le : __ben_iter) {
    if ((!core_config__canopy_root_selected(rt, le.rel))) {
      if ((rt.mode != ben::String("local_to_cloud"))) {
        plan.push_back(PlanAction{ben::String("unsync"), le.rel, (ben::String("stop syncing ") + ben::to_str(le.rel) + ben::String(" (deselected)"))});
      }
      continue;
    }
    if ((!core_engine__has_base_path(base_rows, le.rel))) {
      if ((rt.mode != ben::String("cloud_to_local"))) {
        plan.push_back(PlanAction{ben::String("upload"), le.rel, (ben::String("upload ") + ben::to_str(le.rel))});
      }
    }
  } }
  BEN_TRACE_LINE(65);
  { auto __ben_iter = base_rows;
  for (const auto& br : __ben_iter) {
    if ((!core_config__canopy_root_selected(rt, br.path))) {
      continue;
    }
    if ((!core_engine__has_local_path(locals, br.path))) {
      if ((rt.mode == ben::String("cloud_to_local"))) {
        plan.push_back(PlanAction{ben::String("download"), br.path, (ben::String("download ") + ben::to_str(br.path))});
      } else {
        if ((rt.mode == ben::String("two_way"))) {
          plan.push_back(PlanAction{ben::String("delete_cloud"), br.path, (ben::String("move ") + ben::to_str(br.path) + ben::String(" to trash in cloud"))});
        }
      }
    }
  } }
  BEN_TRACE_LINE(73);
  return plan;
}

