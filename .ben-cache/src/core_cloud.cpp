#include "ben_common.hpp"

ben::String core_cloud__google_auth_endpoint() {
  BEN_TRACE_FN("core_cloud__google_auth_endpoint", "src/core_cloud.ben", 22);
  BEN_TRACE_LINE(23);
  return ben::String("https://accounts.google.com/o/oauth2/v2/auth");
}

ben::String core_cloud__google_token_endpoint() {
  BEN_TRACE_FN("core_cloud__google_token_endpoint", "src/core_cloud.ben", 25);
  BEN_TRACE_LINE(26);
  return ben::String("https://oauth2.googleapis.com/token");
}

ben::String core_cloud__google_drive_api() {
  BEN_TRACE_FN("core_cloud__google_drive_api", "src/core_cloud.ben", 28);
  BEN_TRACE_LINE(29);
  return ben::String("https://www.googleapis.com/drive/v3");
}

ben::Array<ben::String> core_cloud__cloud_curl_proxy_args(const CanopySettings& cfg) {
  BEN_TRACE_FN("core_cloud__cloud_curl_proxy_args", "src/core_cloud.ben", 31);
  BEN_TRACE_LINE(32);
  ben::Array<ben::String> args = ben::make_arr_or_tup(ben::String("-sS"), ben::String("--max-time"), ben::String("15"));
  BEN_TRACE_LINE(33);
  if ((cfg.proxy.mode == ben::String("none"))) {
    args.push_back(ben::String("--noproxy"));
    args.push_back(ben::String("*"));
  } else {
    if (((cfg.proxy.mode == ben::String("manual")) && (!cfg.proxy.url.empty()))) {
      args.push_back(ben::String("--proxy"));
      args.push_back(cfg.proxy.url);
    }
  }
  BEN_TRACE_LINE(39);
  return args;
}

ben::String core_cloud__cloud_http_get(const CanopySettings& cfg, const ben::String& target_url, const ben::String& bearer_token) {
  BEN_TRACE_FN("core_cloud__cloud_http_get", "src/core_cloud.ben", 41);
  BEN_TRACE_LINE(42);
  auto args = core_cloud__cloud_curl_proxy_args(cfg);
  BEN_TRACE_LINE(43);
  if ((!bearer_token.empty())) {
    args.push_back(ben::String("-H"));
    args.push_back((ben::String("Authorization: Bearer ") + ben::to_str(bearer_token)));
  }
  BEN_TRACE_LINE(46);
  args.push_back(target_url);
  BEN_TRACE_LINE(47);
  return ben::or_else(ben::proc_exec(ben::String("curl"), args).ok(), ben::String(""));
}

ben::String core_cloud__keyring_get(const ben::String& account) {
  BEN_TRACE_FN("core_cloud__keyring_get", "src/core_cloud.ben", 49);
  BEN_TRACE_LINE(50);
  auto out = ben::String("");
  BEN_TRACE_LINE(51);
  {
    auto h = ben::ffi_dlopen(ben::String("libsecret-1.so.0"));
    if ((h != static_cast<int64_t>(0LL))) {
      out = ben::String("");
    }
  }
  BEN_TRACE_LINE(55);
  if ((!process__which(ben::String("secret-tool")).empty())) {
    auto res = ben::proc_exec(ben::String("secret-tool"), ben::make_arr_or_tup(ben::String("lookup"), ben::String("service"), ben::String("canopy"), ben::String("account"), account));
    if (static_cast<bool>(res)) {
      out = ben::or_else(res.ok(), ben::String("")).trim();
    }
  }
  BEN_TRACE_LINE(59);
  return out;
}

bool core_cloud__keyring_store(const ben::String& account, const ben::String& token_json) {
  BEN_TRACE_FN("core_cloud__keyring_store", "src/core_cloud.ben", 61);
  BEN_TRACE_LINE(62);
  if (process__which(ben::String("secret-tool")).empty()) {
    return false;
  }
  BEN_TRACE_LINE(64);
  auto p = (ben::to_str(core_paths__canopy_runtime_dir()) + ben::String("/kr_") + ben::to_str(account) + ben::String(".tmp"));
  BEN_TRACE_LINE(65);
  (void)(fs__mkdir_p(core_paths__canopy_runtime_dir()));
  BEN_TRACE_LINE(66);
  (void)(fs__write_text(p, token_json));
  BEN_TRACE_LINE(67);
  auto r = ben::proc_exec(ben::String("/bin/sh"), ben::make_arr_or_tup(ben::String("-c"), ben::String("secret-tool store --label='Canopy' service canopy account '$1' < '$2'"), ben::String("sh"), account, p));
  BEN_TRACE_LINE(68);
  (void)(fs__remove_file(p));
  BEN_TRACE_LINE(69);
  return static_cast<bool>(r);
}

OAuthLogin core_cloud__oauth_begin_pkce(const CanopySettings& cfg) {
  BEN_TRACE_FN("core_cloud__oauth_begin_pkce", "src/core_cloud.ben", 71);
  BEN_TRACE_LINE(72);
  auto cid = cfg.client_id;
  BEN_TRACE_LINE(73);
  if (cid.empty()) {
    cid = ben::String("canopy-desktop-client");
  }
  BEN_TRACE_LINE(75);
  auto state = ben::String("canopy_pkce_state");
  BEN_TRACE_LINE(76);
  auto verifier = ben::String("canopy_pkce_verifier_0123456789abcdef");
  BEN_TRACE_LINE(77);
  auto redir = ben::String("http://127.0.0.1:49152");
  BEN_TRACE_LINE(78);
  auto q = (ben::String("client_id=") + ben::to_str(cid) + ben::String("&redirect_uri=") + ben::to_str(redir) + ben::String("&response_type=code&scope=https://www.googleapis.com/auth/drive&access_type=offline&prompt=consent&state=") + ben::to_str(state));
  BEN_TRACE_LINE(79);
  return OAuthLogin{ben::move(state), (ben::to_str(core_cloud__google_auth_endpoint()) + ben::String("?") + ben::to_str(q)), ben::move(verifier), static_cast<int64_t>(49152LL)};
}

bool core_cloud__rclone_available() {
  BEN_TRACE_FN("core_cloud__rclone_available", "src/core_cloud.ben", 86);
  BEN_TRACE_LINE(87);
  return (!process__which(ben::String("rclone")).empty());
}

ben::Array<RcloneRemote> core_cloud__rclone_list_remotes(const CanopyConfig& cfg) {
  BEN_TRACE_FN("core_cloud__rclone_list_remotes", "src/core_cloud.ben", 89);
  BEN_TRACE_LINE(90);
  ben::Array<RcloneRemote> out;
  BEN_TRACE_LINE(91);
  if ((!core_cloud__rclone_available())) {
    return out;
  }
  BEN_TRACE_LINE(93);
  auto res = ben::proc_exec(ben::String("rclone"), ben::make_arr_or_tup(ben::String("listremotes"), ben::String("--long")));
  BEN_TRACE_LINE(94);
  auto raw = ben::or_else(res.ok(), ben::String(""));
  BEN_TRACE_LINE(95);
  { auto __ben_iter = ben::RsValue::field_or_lines(raw);
  for (const auto& ln : __ben_iter) {
    auto t = ln.trim();
    if (t.empty()) {
      continue;
    }
    auto colon = string__index_of(t, ben::String(":"));
    if ((colon <= static_cast<int64_t>(0LL))) {
      continue;
    }
    auto rname = ben::ben_slice(t, static_cast<int64_t>(0LL), colon).trim();
    auto rtype = ben::ben_slice(t, (colon + static_cast<int64_t>(1LL)), static_cast<int64_t>(t.size())).trim();
    auto added = false;
    { auto __ben_iter = cfg.accounts;
    for (const auto& a : __ben_iter) {
      if (ben::str_starts_with(a.rclone, (ben::to_str(rname) + ben::String(":")))) {
        added = true;
        break;
      }
    } }
    auto lbl = rname;
    if ((!rtype.empty())) {
      lbl = (ben::to_str(rname) + ben::String(" (") + ben::to_str(rtype) + ben::String(")"));
    }
    out.push_back(RcloneRemote{rname, rtype, lbl, added});
  } }
  BEN_TRACE_LINE(113);
  return out;
}

bool core_cloud__cloud_open_uri(const ben::String& uri) {
  BEN_TRACE_FN("core_cloud__cloud_open_uri", "src/core_cloud.ben", 115);
  BEN_TRACE_LINE(116);
  if (uri.empty()) {
    return false;
  }
  BEN_TRACE_LINE(118);
  auto res = ben::proc_exec(ben::String("xdg-open"), [&]() { auto _v0 = uri; ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }());
  BEN_TRACE_LINE(119);
  return static_cast<bool>(res);
}

