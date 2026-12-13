#include "ben_common.hpp"

int64_t main_daemon(const ben::Array<ben::String>& args) {
  BEN_TRACE_FN("main_daemon", "src/daemon_main.ben", 6);
  BEN_TRACE_LINE(7);
  { auto __ben_iter = args;
  for (const auto& a : __ben_iter) {
    if ((a == ben::String("--version"))) {
      ben::print(ben::String("canopyd 0.1.0"));
      return static_cast<int64_t>(0LL);
    }
    if (((a == ben::String("--help")) || (a == ben::String("-h")))) {
      ben::print(ben::String("canopyd: keeps Google Drive and your folders in sync.\n\nUsually started by canopy. Talk to it with `canopy status`, `canopy pause`..."));
      return static_cast<int64_t>(0LL);
    }
  } }
  BEN_TRACE_LINE(14);
  return core_daemon__canopy_daemon_run();
}

int64_t run_daemon(const ben::Array<ben::String>& raw_args) {
  BEN_TRACE_FN("run_daemon", "src/daemon_main.ben", 16);
  BEN_TRACE_LINE(17);
  ben::Array<ben::String> args;
  BEN_TRACE_LINE(18);
  int64_t ai = static_cast<int64_t>(1LL);
  BEN_TRACE_LINE(19);
  while ((ai < __ben_field_or_len(raw_args))) {
    args.push_back(raw_args[ai]);
    ai += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(22);
  return main_daemon(args);
}

