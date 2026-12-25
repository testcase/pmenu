/// @file
///	@ingroup 	pmenu
///	@copyright	Copyright 2026 Todd Ingalls. All rights reserved.
///	@license	Use of this source code is governed by the MIT License found in the LICENSE file.

/// All-platform link-completion stubs for the headless tools (the unit
/// test and the reference page generator).
///
/// Both run against the min-api mock kernel. The kernel and its
/// c74_mock.cpp cover the standard class/box/graphics calls the min
/// wrapper references, but pmenu also uses the popup menu, font,
/// dictionary-inspection and string APIs that have no mock and no
/// framework to resolve against headlessly (the external links the
/// real Max API; the headless tools do not). These no-op inline
/// definitions complete the link -- the same role mlmat's
/// docgen_win_stubs.cpp plays for its reference page generators, but
/// needed on every platform here. Include after c74_min.h (the stub
/// signatures come from the SDK headers it pulls in) and in exactly
/// one translation unit per tool.

#pragma once

#include "c74_min.h"

namespace c74 {
namespace max {

// --- atom / string inspection (ext_obex_util.h, ext_obstring.h) ------

inline long atomisstring(const t_atom* a) {
    return 0;
}

inline long atomisdictionary(t_atom* a) {
    return 0;
}

inline const char* string_getptr(t_string* x) {
    return "";
}

// --- dictionary inspection (ext_dictionary.h) ------------------------

inline t_max_err dictionary_getdictionary(C74_CONST t_dictionary* d, t_symbol* key, t_object** value) {
    return MAX_ERR_GENERIC;
}

inline t_max_err dictionary_getstring(C74_CONST t_dictionary* d, t_symbol* key, const char** value) {
    return MAX_ERR_GENERIC;
}

inline t_max_err dictionary_getsym(C74_CONST t_dictionary* d, t_symbol* key, t_symbol** value) {
    return MAX_ERR_GENERIC;
}

inline long dictionary_entryisatomarray(C74_CONST t_dictionary* d, t_symbol* key) {
    return 0;
}

inline long dictionary_entryisdictionary(C74_CONST t_dictionary* d, t_symbol* key) {
    return 0;
}

inline t_max_err dictionary_clear(t_dictionary* d) {
    return MAX_ERR_NONE;
}

inline t_max_err dictionary_copyatoms(C74_CONST t_dictionary* d, t_symbol* key, long* argc, t_atom** argv) {
    if (argc)
        *argc = 0;
    if (argv)
        *argv = nullptr;
    return MAX_ERR_GENERIC;
}

inline t_max_err dictionary_getatomarray(C74_CONST t_dictionary* d, t_symbol* key, t_object** value) {
    return MAX_ERR_GENERIC;
}

// --- atomarray traversal (ext_atomarray.h) ----------------------------

inline t_atom_long atomarray_getsize(t_atomarray* x) {
    return 0;
}

inline t_max_err atomarray_getindex(t_atomarray* x, long index, t_atom* av) {
    return MAX_ERR_GENERIC;
}

// --- jfont (jgraphics.h) ----------------------------------------------

inline t_jfont* jfont_create(const char* family, t_jgraphics_font_slant slant, t_jgraphics_font_weight weight, double size) {
    return nullptr;
}

inline void jfont_destroy(t_jfont* font) {
}

// --- jpopupmenu (jgraphics.h) -----------------------------------------

inline t_jpopupmenu* jpopupmenu_create() {
    return nullptr;
}

inline void jpopupmenu_destroy(t_jpopupmenu* menu) {
}

inline void jpopupmenu_clear(t_jpopupmenu* menu) {
}

inline void jpopupmenu_setcolors(t_jpopupmenu* menu, t_jrgba text, t_jrgba bg, t_jrgba highlightedtext, t_jrgba highlightedbg) {
}

inline void jpopupmenu_setfont(t_jpopupmenu* menu, t_jfont* font) {
}

inline void jpopupmenu_additem(t_jpopupmenu* menu, int itemid, const char* utf8Text, t_jrgba* textColor, int checked, int disabled, t_jsurface* icon) {
}

inline void jpopupmenu_addsubmenu(t_jpopupmenu* menu, const char* utf8Name, t_jpopupmenu* submenu, int disabled) {
}

inline int jpopupmenu_popup_nearbox(t_jpopupmenu* menu, t_object* box, t_object* view, int defitemid) {
    return 0;
}

// --- jgraphics text drawing (used by the min ui::text element) --------

inline void jgraphics_select_font_face(t_jgraphics* g, const char* family, t_jgraphics_font_slant slant, t_jgraphics_font_weight weight) {
}

inline void jgraphics_set_font_size(t_jgraphics* g, double size) {
}

inline void jgraphics_show_text(t_jgraphics* g, const char* utf8) {
}

// --- style mapping (ext_boxstyle.h) ----------------------------------

inline void class_attr_stylemap(t_class* c, const char* attrname, const char* mapname) {
}

}    // namespace max
}    // namespace c74
