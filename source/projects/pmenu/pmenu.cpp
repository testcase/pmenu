/// @file
///	@ingroup 	pmenu
///	@copyright	Copyright 2026 Todd Ingalls. All rights reserved.
///	@license	Use of this source code is governed by the MIT License found in the LICENSE file.

/**
	@file pmenu
	@author todd ingalls - testcase@asu.edu

	Ported to the min-api from the original Max-SDK implementation.
	The object is a dictionary-driven pop-up menu. Contents live in a
	dictionary with a "name" key and a "contents" key holding an array.
	Array entries may be strings (menu items), dictionaries with "name"
	and "contents" keys (submenus), or dictionaries with "name" and
	"data" keys (items that emit the data on the third outlet when
	selected). The menu contents are saved with the patcher.
*/

#include <map>

#include "c74_min.h"

namespace max = c74::max; // the Max C API, which has no min wrappers (popup menu, dictionaries)

using namespace c74::min;
using namespace c74::min::ui;

// Class discussion marker for the reference page generator (see the
// MIN_DISCUSSION member in the class below).
#ifndef MIN_DISCUSSION
	#define MIN_DISCUSSION static constexpr const char* class_discussion
#endif

// Box-save hook (defined after the class): Max calls "jsave" on a UI
// object with the box's save dictionary when the patcher is saved.
// Forward-declared here because the maxclass_setup handler in the
// class registers it.
static void pmenu_jsave(max::t_object* x, max::t_dictionary* d);

class pmenu : public object<pmenu>, public ui_operator<80, 20> {
private:
	// --- state ---------------------------------------------------------
	// Everything a setter touches is declared (and initialized) before
	// the attributes: min runs each attribute's default through its
	// setter at member-construction time, before the constructor body.

	max::t_jpopupmenu* m_menu { nullptr };
	max::t_dictionary* m_dict { nullptr };   // our own clone of the menu contents
	long               m_next_id { 1 };

	struct item_info {
		string             name;             // displayed menu item text
		max::t_dictionary* data { nullptr }; // the item's dict (owned by m_dict)
	};
	std::map<long, item_info> m_items;        // menu id -> info

	string m_display_text { " " };            // text drawn in the box

	// Re-entry guard for the "value" attribute's setter: min's
	// attribute::set() ALWAYS runs the setter function (the notify flag
	// only chooses whether Max's object_attr_setvalueof or the helper
	// calls it), so a setter that feeds back into its own attribute
	// through set() recurses forever -- assign() syncs m_value at its
	// end, and the value setter calls assign(). The guard breaks the
	// loop (the min.textslider m_bang_on_change pattern).
	bool m_in_value_setter { false };

	// --- constants -----------------------------------------------------

	static const symbol k_name()       { return symbol("name"); }
	static const symbol k_contents()   { return symbol("contents"); }
	static const symbol k_data()       { return symbol("data"); }
	static const symbol k_pmenu_dict() { return symbol("pmenu_dict"); }

	static max::t_jrgba jrgba(const ui::color& c) {
		return max::t_jrgba { c.red(), c.green(), c.blue(), c.alpha() };
	}

	// --- helpers -------------------------------------------------------

	// Drop all parsed item records. The data dicts are owned by m_dict's
	// atom arrays, so this must be called before m_dict is cleared or
	// freed (the stored pointers are read back into the menu's clones).
	void clear_items() {
		m_items.clear();
	}

	// Set the box's display text from the current dictionary's "name" key.
	void set_title_from_dict() {
		if (!m_dict || !max::dictionary_hasentry(m_dict, k_name()))
			return;

		const char* title { "" };
		max::dictionary_getstring(m_dict, k_name(), &title);
		m_display_text = title ? title : "";
	}

	// Colors and font of the popup menu (from our attributes).
	void apply_menu_appearance(max::t_jpopupmenu* menu) {
		const symbol fontname = m_fontname;
		const double fontsize = m_fontsize;

		max::jpopupmenu_setcolors(menu,
			jrgba(m_textcolor), jrgba(m_bgfillcolor),
			jrgba(m_highlightedtext), jrgba(m_highlightedbgcolor));

		auto* font = max::jfont_create(fontname.c_str(),
			max::JGRAPHICS_FONT_SLANT_NORMAL, max::JGRAPHICS_FONT_WEIGHT_NORMAL,
			fontsize);
		max::jpopupmenu_setfont(menu, font);
		max::jfont_destroy(font);
	}

	// Add a leaf item to a menu, recording it under the next sequential id.
	void add_item(max::t_jpopupmenu* menu, const char* name, max::t_dictionary* data) {
		const long id = m_next_id++;
		max::jpopupmenu_additem(menu, static_cast<int>(id), name, nullptr, 0, 0, nullptr);
		m_items[id] = item_info { string{ name }, data };
	}

	// One entry of a "contents" array that is a dictionary: either a
	// submenu (name + contents) or a data item (name + data).
	void parse_entry(max::t_dictionary* d, max::t_jpopupmenu* menu) {
		const bool has_name = max::dictionary_hasentry(d, k_name()) != 0;

		if (has_name && max::dictionary_hasentry(d, k_contents())) {
			// a submenu: contents must be an array
			if (!max::dictionary_entryisatomarray(d, k_contents()))
				return;

			auto*       submenu = max::jpopupmenu_create();
			const char* title { "" };
			max::dictionary_getstring(d, k_name(), &title);

			parse_contents(d, submenu);
			apply_menu_appearance(submenu);

			// jpopupmenu_addsubmenu copies the submenu contents, so the
			// temporary can be destroyed immediately afterwards.
			max::jpopupmenu_addsubmenu(menu, title, submenu, 0);
			max::jpopupmenu_destroy(submenu);
		}
		else if (has_name && max::dictionary_hasentry(d, k_data())) {
			// a data item: the name must be a plain symbol
			if (max::dictionary_entryisdictionary(d, k_name())
				|| max::dictionary_entryisatomarray(d, k_name()))
				return;

			max::t_symbol* name_sym { nullptr };
			max::dictionary_getsym(d, k_name(), &name_sym);
			if (!name_sym)
				return;

			add_item(menu, name_sym->s_name, d);
		}
	}

	// Walk a "contents" array of a dictionary with "name" and "contents" keys.
	// NB: the array is walked through its raw atomarray (atomarray_getindex)
	// and NOT through dictionary_getatoms(): the latter converts boxed string
	// objects to plain symbols, and then atomisstring() no longer matches --
	// every bare-string menu entry silently vanished, and a menu whose
	// leaves are all strings (the help patch's "Examples": submenus of
	// file names) parsed to zero items. The original object walked the
	// raw atomarray (atomarray_funall) for exactly this reason.
	void parse_contents(max::t_dictionary* d, max::t_jpopupmenu* menu) {
		max::t_object* ap { nullptr };

		if (max::dictionary_getatomarray(d, k_contents(), &ap) || !ap)
			return;

		auto*      aa = reinterpret_cast<max::t_atomarray*>(ap);
		const long ac = static_cast<long>(max::atomarray_getsize(aa));

		for (long i = 0; i < ac; ++i) {
			max::t_atom a;
			if (max::atomarray_getindex(aa, i, &a))
				continue;

			if (max::atomisdictionary(&a)) {
				parse_entry(static_cast<max::t_dictionary*>(max::atom_getobj(&a)), menu);
			}
			else if (max::atomisstring(&a)) {
				auto* s = static_cast<max::t_string*>(max::atom_getobj(&a));
				add_item(menu, max::string_getptr(s), nullptr);
			}
		}
	}

	// Rebuild the popup menu from our cloned dictionary.
	void rebuild_menu() {
		if (!m_menu || !m_dict)
			return;
		if (!max::dictionary_hasentry(m_dict, k_name())
			|| !max::dictionary_hasentry(m_dict, k_contents()))
			return;
		if (!max::dictionary_entryisatomarray(m_dict, k_contents()))
			return;

		max::jpopupmenu_clear(m_menu);
		clear_items();
		m_next_id = 1;

		parse_contents(m_dict, m_menu);
		redraw();
	}

	// Send the "data" atoms of an item's dict out the third outlet.
	// Dictionaries are emitted in the registered-name form ("dictionary"
	// followed by the name) so that patcher-level dict objects parse them.
	void emit_data(max::t_dictionary* data) {
		long         ac { 0 };
		max::t_atom* av { nullptr };

		const auto err = max::dictionary_copyatoms(data, k_data(), &ac, &av);
		if (err || !ac || !av) {
			if (av)
				max::sysmem_freeptr(av);
			return;
		}

		atoms as;
		for (long i = 0; i < ac; ++i) {
			max::t_atom* a = av + i;

			if (max::atomisdictionary(a)) {
				auto* d    = static_cast<max::t_dictionary*>(max::atom_getobj(a));
				auto* name = max::dictobj_namefromptr(d);
				if (!name) {
					max::t_symbol* s { nullptr };
					max::dictobj_register(d, &s);
					name = s;
				}
				if (name) {
					as.push_back(symbol("dictionary"));
					as.push_back(symbol(name));
				}
			}
			else if (max::atomisstring(a)) {
				auto* s = static_cast<max::t_string*>(max::atom_getobj(a));
				as.push_back(symbol(max::string_getptr(s)));
			}
			else if (a->a_type == max::A_LONG) {
				as.push_back(max::atom_getlong(a));
			}
			else if (a->a_type == max::A_FLOAT) {
				as.push_back(max::atom_getfloat(a));
			}
			else if (a->a_type == max::A_SYM) {
				as.push_back(max::atom_getsym(a));
			}
		}
		max::sysmem_freeptr(av);

		if (as.empty())
			return;

		if (as.size() == 1 && as[0].a_type == max::A_LONG)
			m_data_outlet.send(static_cast<long>(as[0]));
		else if (as.size() == 1 && as[0].a_type == max::A_FLOAT)
			m_data_outlet.send(static_cast<double>(as[0]));
		else
			m_data_outlet.send(as);
	}

	// Select an item: update the display text, fire the outlets and sync
	// the value attribute. Outputs always fire; the notify flag only
	// controls the modified notification to the Max environment.
	void assign(long item, bool notify) {
		auto it = m_items.find(item);
		if (it == m_items.end())
			return;

		m_display_text = it->second.name;

		if (it->second.data)
			emit_data(it->second.data);

		m_id_outlet.send(item);

		const symbol name = it->second.name;
		const symbol prefix = m_prefix;
		if (prefix.empty())
			m_item_outlet.send(atoms { name });            // item name as the message
		else
			m_item_outlet.send(atoms { prefix, name });    // prefix <item>

		// sync the attribute without re-running the setter; only when the
		// stored value actually changes, so loading a patch does not fire
		// a modified notification that would dirty the patcher
		if (long(m_value) != item)
			m_value.set(atoms { item }, false);

		if (notify)
			max::object_notify(maxobj(), symbol("modified"), nullptr);

		redraw();
	}

public:
	MIN_DESCRIPTION { "A pop-up menu with hierarchical listings and per-item data, driven by a dictionary." };
	MIN_TAGS		{ "ui, menu, dictionary" };
	MIN_AUTHOR		{ "Todd Ingalls" };
	MIN_RELATED		{ "umenu, dict, jit.cellblock" };

	// Class discussion for the generated reference page (consumed by the
	// pmenu_docgen tool). MIN_DISCUSSION never feeds the refpage digest
	// so long text is safe here -- but no raw angle brackets: they would
	// be embedded verbatim in the refpage XML as mismatched tags.
	MIN_DISCUSSION {
		"The pmenu object clones the dictionaries it receives and will not "
		"update based on later changes to the original dictionary."
		" The dictionary must contain a name key holding a string and a "
		"contents key holding an array."
		" Array entries may be strings, which become menu items, or "
		"dictionaries with a name key and a contents key, which become "
		"submenus, or dictionaries with a name key and a data key, whose "
		"data values are output on the third outlet when the item is "
		"selected."
		" Menu contents are saved with the patcher, so menus survive "
		"saving, loading and copy-paste."
		" Sending an int selects an item by index, and the value attribute "
		"is the object's value for the pattr, preset and parameter systems."
	};

	inlet<>  m_input		 { this, "(symbol) dictionary name; (int) item to select; clear" };
	outlet<> m_item_outlet	 { this, "(symbol) selected item" };
	outlet<> m_id_outlet	 { this, "(int) selected item index" };
	outlet<> m_data_outlet	 { this, "(anything) data associated with the selected item" };

	pmenu(const atoms& args = {})
	: ui_operator::ui_operator { this, args }
	{
		m_menu = max::jpopupmenu_create();
		m_dict = max::dictionary_new();

		// For a box loaded from a patcher the min wrapper passes the box
		// dictionary (CLASS_FLAG_NEWDICTIONARY) as the first constructor
		// argument. The menu contents we appended under "pmenu_dict" in
		// the jsave hook are restored from it, so menus survive
		// saving, loading, and copy-paste.
		for (const auto& arg : args) {
			auto* a = const_cast<max::t_atom*>(static_cast<const max::t_atom*>(&arg));
			if (!max::atomisdictionary(a))
				continue;

			auto*         box_dict = static_cast<max::t_dictionary*>(max::atom_getobj(a));
			max::t_object* saved { nullptr };

			if (box_dict && !max::dictionary_getdictionary(box_dict, k_pmenu_dict(), &saved) && saved) {
				max::dictionary_clone_to_existing(reinterpret_cast<max::t_dictionary*>(saved), m_dict);
				set_title_from_dict();
				rebuild_menu();
			}
			break; // only the first dictionary argument is the box dictionary
		}
	}

	~pmenu() {
		clear_items();
		if (m_menu)
			max::jpopupmenu_destroy(m_menu);
		if (m_dict)
			max::object_free(m_dict);
	}


	// --- messages ------------------------------------------------------

	message<> m_dictionary { this, "dictionary",
		"the name of a registered dictionary to build the menu from",
		MIN_FUNCTION {
			if (args.empty()) {
				cerr << "no dictionary given" << endl;
				return {};
			}

			// The dictionary arrives in EITHER form (the same dual convention
			// documented for mlmat.modal~'s dict intake): a registered NAME
			// symbol (from patcher-level dict objects), or the dictionary
			// itself as an atom (from senders that pass embedded/anonymous
			// dictionaries). The atom is held by the sender for the duration
			// of the call, so it can be cloned directly without retaining.
			max::t_dictionary* src { nullptr };
			bool               by_name { false };

			auto* a0 = const_cast<max::t_atom*>(static_cast<const max::t_atom*>(&args[0]));
			if (max::atomisdictionary(a0)) {
				src = static_cast<max::t_dictionary*>(max::atom_getobj(a0));
			}
			else {
				const symbol dict_name { args[0] };
				src = max::dictobj_findregistered_retain(dict_name);
				by_name = true;
				if (!src) {
					cerr << "no dictionary named " << dict_name << endl;
					return {};
				}
			}

			if (!max::dictionary_hasentry(src, k_name()) || !max::dictionary_hasentry(src, k_contents())) {
				cerr << "dictionary does not contain both name and contents keys" << endl;
				if (by_name)
					max::dictobj_release(src);
				return {};
			}

			clear_items();
			max::dictionary_clear(m_dict);
			max::dictionary_clone_to_existing(src, m_dict);
			if (by_name)
				max::dictobj_release(src);

			set_title_from_dict();
			rebuild_menu();
			return {};
		}
	};

	message<> m_int { this, "int",
		"select the menu item with the given index",
		MIN_FUNCTION {
			const long item { args[0] };
			if (item > 0)
				assign(item, true);
			return {};
		}
	};

	message<> m_clear { this, "clear",
		"remove all menu items",
		MIN_FUNCTION {
			if (m_menu)
				max::jpopupmenu_clear(m_menu);
			clear_items();
			redraw();
			return {};
		}
	};

	message<> m_mousedown { this, "mousedown",
		MIN_FUNCTION {
			event e { args };

			rebuild_menu(); // fresh menu from the current dictionary on every popup
			apply_menu_appearance(m_menu);

			const int selected = max::jpopupmenu_popup_nearbox(m_menu, maxobj(),
				e.target().view(), static_cast<int>(long(m_value)));
			if (selected > 0)
				assign(selected, true);
			return {};
		}
	};

	message<> m_paint { this, "paint",
		MIN_FUNCTION {
			target t { args };
			const double font_size { m_fontsize }; // NB: not named 'fontsize' (shadows the ui::fontsize property)

			rect<fill> { // background
				t,
				color { m_bgfillcolor }
			};

			text { // current item text
				t,
				color { m_textcolor },
				position { 4.0, (t.height() + font_size * 0.5) * 0.5 },
				fontface { m_fontname },
				fontsize { m_fontsize },
				content { m_display_text }
			};
			return {};
		}
	};

	// Append the menu contents to the box's save dictionary under
	// "pmenu_dict". Called by Max through the classic "jsave" box-save
	// hook (registered in the maxclass_setup handler below) when the
	// patcher is saved.
	//
	// NB: min's "savestate" message (appendtodictionary) is NOT usable
	// here: for jbox objects its output REPLACES the box's serialized
	// state instead of merging into it -- every pmenu box in a saved
	// patcher degenerated to {"pmenu_dict": ...} (no maxclass, no rect),
	// the boxes vanished on reload, and Max's documentation database
	// harvester (maxdb_harvest_json_subpatchers) crashed walking the
	// gutted entries. The original object used "jsave" for years; this
	// is the same mechanism, registered on the min class via
	// maxclass_setup because min has no message<> binding for it.
	void save_state_to(max::t_dictionary* d) {
		if (m_dict && d) {
			auto* copy = max::dictionary_new();
			max::dictionary_clone_to_existing(m_dict, copy);
			max::dictionary_appenddictionary(d, k_pmenu_dict(), reinterpret_cast<max::t_object*>(copy));
		}
	}

	// The two highlight colors are not in min's style-mapped name list, so
	// map them by hand to the same style roles the original object used;
	// and register the classic "jsave" box-save hook (see save_state_to).
	message<> m_maxclass_setup { this, "maxclass_setup",
		MIN_FUNCTION {
			auto* c = static_cast<max::t_class*>(static_cast<void*>(args[0]));
			max::class_attr_stylemap(c, "highlightedbgcolor", "selectioncolor");
			max::class_attr_stylemap(c, "highlightedtext", "elementcolor");
			max::class_addmethod(c, reinterpret_cast<max::method>(&pmenu_jsave), "jsave", max::A_CANT, 0);
			return {};
		}
	};


	// --- attributes ----------------------------------------------------

	// An attribute named "value" is treated as a special property of the
	// object: Max's preset, pattr and parameter systems save and recall
	// the object state through it (getvalueof/setvalueof/preset are wired
	// automatically by the min wrapper).
	attribute<int> m_value { this, "value", 1,
		setter {
			MIN_FUNCTION {
				if (!args.empty() && !m_in_value_setter) {
					const long item { args[0] };
					if (item > 0) {
						m_in_value_setter = true;
						assign(item, false);
						m_in_value_setter = false;
					}
				}
				return args;
			}
		},
		title { "Value" },
		description { "Currently selected item." }
	};

	attribute<symbol> m_prefix { this, "prefix", symbol { "" },
		title { "Prefix" },
		description { "Optional symbol prepended to the selected item, sent as a message with the item as its argument." }
	};

	attribute<color> m_bgfillcolor { this, "bgfillcolor", color { 0.4, 0.4, 0.4, 1.0 },
		title { "Background Color" },
		description { "The background color of the menu." }
	};

	attribute<color> m_textcolor { this, "textcolor", color { 1.0, 1.0, 1.0, 1.0 },
		title { "Text Color" },
		description { "The text color of the menu." }
	};

	attribute<color> m_highlightedbgcolor { this, "highlightedbgcolor",
		color { 0.3764705882, 0.3843137255, 0.4, 1.0 },
		title { "Highlighted Background Color" },
		description { "The background color of the selected menu item." }
	};

	attribute<color> m_highlightedtext { this, "highlightedtext", color { 1.0, 1.0, 1.0, 1.0 },
		title { "Highlighted Text Color" },
		description { "The text color of the selected menu item." }
	};

	attribute<symbol> m_fontname { this, "fontname", symbol { "lato-light" },
		title { "Font Name" },
		description { "The font used for the menu and the box text." }
	};

	attribute<number> m_fontsize { this, "fontsize", 13.0,
		title { "Font Size" },
		description { "The size of the font used for the menu and the box text." }
	};
};


// The classic box-save hook, registered on the class in the
// maxclass_setup handler: Max passes the box's save dictionary (already
// containing the standard entries and attributes) and the object
// appends its custom state -- the exact mechanism the original
// Max-SDK object used, which merges correctly into the saved box.
static void pmenu_jsave(max::t_object* x, max::t_dictionary* d)
{
	auto* wrapper = c74::min::wrapper_find_self<pmenu>(x);
	wrapper->m_min_object.save_state_to(d);
}


MIN_EXTERNAL(pmenu);
