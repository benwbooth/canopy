#include "ben_common.hpp"

ben::String core_gdocs__gdoc_ga_prefix() {
  BEN_TRACE_FN("core_gdocs__gdoc_ga_prefix", "src/core_gdocs.ben", 19);
  BEN_TRACE_LINE(20);
  return ben::String("application/vnd.google-apps.");
}

ben::Array<GdocFmt> core_gdocs__gdoc_formats() {
  BEN_TRACE_FN("core_gdocs__gdoc_formats", "src/core_gdocs.ben", 22);
  BEN_TRACE_LINE(23);
  return ben::make_arr_or_tup(GdocFmt{ben::String("document"), ben::String("gddoc"), ben::String("docx"), ben::String("application/vnd.openxmlformats-officedocument.wordprocessingml.document"), ben::String("odt"), ben::String("application/vnd.oasis.opendocument.text")}, GdocFmt{ben::String("spreadsheet"), ben::String("gdsheet"), ben::String("xlsx"), ben::String("application/vnd.openxmlformats-officedocument.spreadsheetml.sheet"), ben::String("ods"), ben::String("application/vnd.oasis.opendocument.spreadsheet")}, GdocFmt{ben::String("presentation"), ben::String("gdslides"), ben::String("pptx"), ben::String("application/vnd.openxmlformats-officedocument.presentationml.presentation"), ben::String("odp"), ben::String("application/vnd.oasis.opendocument.presentation")}, GdocFmt{ben::String("drawing"), ben::String("gddraw"), ben::String("svg"), ben::String("image/svg+xml"), ben::String("svg"), ben::String("image/svg+xml")}, GdocFmt{ben::String("form"), ben::String("gdform"), ben::String(""), ben::String(""), ben::String(""), ben::String("")}, GdocFmt{ben::String("script"), ben::String("gdscript"), ben::String(""), ben::String(""), ben::String(""), ben::String("")}, GdocFmt{ben::String("map"), ben::String("gdmap"), ben::String(""), ben::String(""), ben::String(""), ben::String("")}, GdocFmt{ben::String("fusiontable"), ben::String("gdtable"), ben::String(""), ben::String(""), ben::String(""), ben::String("")}, GdocFmt{ben::String("jam"), ben::String("gdjam"), ben::String(""), ben::String(""), ben::String(""), ben::String("")}, GdocFmt{ben::String("site"), ben::String("gdsite"), ben::String(""), ben::String(""), ben::String(""), ben::String("")}, GdocFmt{ben::String("shortcut"), ben::String("gdlink"), ben::String(""), ben::String(""), ben::String(""), ben::String("")});
}

bool core_gdocs__gdoc_is_link_name(const ben::String& name) {
  BEN_TRACE_FN("core_gdocs__gdoc_is_link_name", "src/core_gdocs.ben", 37);
  BEN_TRACE_LINE(38);
  { auto __ben_iter = core_gdocs__gdoc_formats();
  for (const auto& f : __ben_iter) {
    if (ben::str_ends_with(name, (ben::String(".") + ben::to_str(f.link_ext)))) {
      return true;
    }
  } }
  BEN_TRACE_LINE(41);
  return false;
}

ben::String core_gdocs__gdoc_local_ext(const ben::String& mime, const ben::String& export_opt) {
  BEN_TRACE_FN("core_gdocs__gdoc_local_ext", "src/core_gdocs.ben", 43);
  BEN_TRACE_LINE(44);
  auto pfx = core_gdocs__gdoc_ga_prefix();
  BEN_TRACE_LINE(45);
  if ((!ben::str_starts_with(mime, pfx))) {
    return ben::String("");
  }
  BEN_TRACE_LINE(47);
  auto kind = ben::ben_slice(mime, __ben_field_or_len(pfx), static_cast<int64_t>(mime.size()));
  BEN_TRACE_LINE(48);
  auto opt = string__to_ascii_lower(export_opt);
  BEN_TRACE_LINE(49);
  { auto __ben_iter = core_gdocs__gdoc_formats();
  for (const auto& f : __ben_iter) {
    if ((f.kind == kind)) {
      if (((opt == ben::String("ms_office")) && (!f.office_ext.empty()))) {
        return f.office_ext;
      }
      if (((opt == ben::String("open_document")) && (!f.odf_ext.empty()))) {
        return f.odf_ext;
      }
      return f.link_ext;
    }
  } }
  BEN_TRACE_LINE(56);
  return ben::String("gdlink");
}

ben::String core_gdocs__gdoc_local_name(const ben::String& name, const ben::String& mime, const ben::String& export_opt) {
  BEN_TRACE_FN("core_gdocs__gdoc_local_name", "src/core_gdocs.ben", 58);
  BEN_TRACE_LINE(59);
  auto ext = core_gdocs__gdoc_local_ext(mime, export_opt);
  BEN_TRACE_LINE(60);
  if (ext.empty()) {
    return name;
  }
  BEN_TRACE_LINE(62);
  auto sfx = (ben::String(".") + ben::to_str(ext));
  BEN_TRACE_LINE(63);
  if (ben::str_ends_with(name, sfx)) {
    return name;
  }
  BEN_TRACE_LINE(65);
  return (ben::to_str(name) + ben::to_str(sfx));
}

ben::String core_gdocs__gdoc_web_url(const ben::String& id, const ben::String& mime, const ben::String& web_link) {
  BEN_TRACE_FN("core_gdocs__gdoc_web_url", "src/core_gdocs.ben", 67);
  BEN_TRACE_LINE(68);
  if ((!web_link.empty())) {
    return web_link;
  }
  BEN_TRACE_LINE(70);
  auto pfx = core_gdocs__gdoc_ga_prefix();
  BEN_TRACE_LINE(71);
  auto kind = ben::String("");
  BEN_TRACE_LINE(72);
  if (ben::str_starts_with(mime, pfx)) {
    kind = ben::ben_slice(mime, __ben_field_or_len(pfx), static_cast<int64_t>(mime.size()));
  }
  BEN_TRACE_LINE(74);
  if ((kind == ben::String("document"))) {
    return (ben::String("https://docs.google.com/document/d/") + ben::to_str(id) + ben::String("/edit"));
  }
  BEN_TRACE_LINE(76);
  if ((kind == ben::String("spreadsheet"))) {
    return (ben::String("https://docs.google.com/spreadsheets/d/") + ben::to_str(id) + ben::String("/edit"));
  }
  BEN_TRACE_LINE(78);
  if ((kind == ben::String("presentation"))) {
    return (ben::String("https://docs.google.com/presentation/d/") + ben::to_str(id) + ben::String("/edit"));
  }
  BEN_TRACE_LINE(80);
  if ((kind == ben::String("folder"))) {
    return (ben::String("https://drive.google.com/drive/folders/") + ben::to_str(id));
  }
  BEN_TRACE_LINE(82);
  return (ben::String("https://drive.google.com/open?id=") + ben::to_str(id));
}

ben::Option<GdocLinkFile> core_gdocs__gdoc_read_link(const ben::String& path) {
  BEN_TRACE_FN("core_gdocs__gdoc_read_link", "src/core_gdocs.ben", 84);
  BEN_TRACE_LINE(85);
  auto raw = ben::or_else(fs__read_text(path), ben::String(""));
  BEN_TRACE_LINE(86);
  if ((raw.empty() || (__ben_field_or_len(raw) > static_cast<int64_t>(65536LL)))) {
    return ben::None;
  }
  BEN_TRACE_LINE(88);
  auto url = core_json_util__j_str_field(raw, ben::String("url"), ben::String(""));
  BEN_TRACE_LINE(89);
  auto fid = core_json_util__j_str_field(raw, ben::String("file_id"), ben::String(""));
  BEN_TRACE_LINE(90);
  auto email = core_json_util__j_str_field(raw, ben::String("account_email"), ben::String(""));
  BEN_TRACE_LINE(91);
  if ((url.empty() && fid.empty())) {
    return ben::None;
  }
  BEN_TRACE_LINE(93);
  return ben::some(GdocLinkFile{ben::move(url), ben::move(fid), ben::move(email)});
}

