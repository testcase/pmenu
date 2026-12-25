/// @file
///	@ingroup 	pmenu
///	@copyright	Copyright 2026 Todd Ingalls. All rights reserved.
///	@license	Use of this source code is governed by the MIT License found in the LICENSE file.

/// Windows-only linker stubs for the reference page generator.
///
/// The docgen constructs the min object headlessly against the min-api
/// mock kernel: the compiled-in object/wrap code references kernel
/// symbols that are never actually called while generating a reference
/// page. On macOS those resolve weakly against the SDK's frameworks.
/// On Windows they would have to come from the SDK import libraries
/// (MaxAPI.lib), but import libraries create hard DLL dependencies at
/// process start, and the docgen executables run on machines without
/// Max installed. Instead the mock kernel provides what it implements,
/// and the kernel residue (determined over the mlmat docgen builds,
/// which compile the same wrapper code) is stubbed here. The popup
/// menu / dictionary inspection APIs are covered by the shared
/// pmenu_mock_stubs.h on all platforms. This TU is empty elsewhere.
///
/// Ported from mlmat's source/tools/docgen/docgen_win_stubs.cpp (the
/// jit and modal sections are dropped: pmenu compiles no jitter or
/// audio wrapper code).

#ifdef _WIN32

extern "C" {

// --- Max kernel (normally MaxAPI.lib) ---
extern "C" void* linklist_new() { return nullptr; }
extern "C" void linklist_chuck() { }
extern "C" void* linklist_getindex() { return nullptr; }
extern "C" long linklist_append() { return 0; }
extern "C" long object_method_typed() { return 0; }
extern "C" long object_obex_lookup() { return 0; }
extern "C" long object_obex_storeflags() { return 0; }
extern "C" void* outlet_new() { return nullptr; }
extern "C" void* object_attr_getsym() { return nullptr; }
extern "C" long attr_args_process() { return 0; }
extern "C" long binbuf_insert() { return 0; }
extern "C" long class_attr_addattr_atoms() { return 0; }
extern "C" long class_attr_setstyle() { return 0; }
extern "C" long class_dspinit() { return 0; }
extern "C" long class_findbyname() { return 0; }
extern "C" long class_parameter_register_default_color() { return 0; }
extern "C" void* clock_new() { return nullptr; }
extern "C" void clock_fdelay() { }
extern "C" void* object_alloc() { return nullptr; }
extern "C" long object_attach_byptr_register() { return 0; }
extern "C" long object_attr_getvalueof() { return 0; }
extern "C" long object_attr_setvalueof() { return 0; }
extern "C" void* object_method_direct_getmethod() { return nullptr; }
extern "C" void* object_method_direct_getobject() { return nullptr; }
extern "C" void* object_parameter_color_get() { return nullptr; }
extern "C" void scheduler_fromobject() { }
extern "C" double sys_getblksize() { return 512.0; }
extern "C" void z_dsp_free() { }
extern "C" void z_dsp_setup() { }
extern "C" long path_getdefault() { return 0; }
extern "C" void* quittask_install() { return nullptr; }
extern "C" void quittask_remove2() { }
extern "C" long open_dialog() { return 0; }
extern "C" long saveas_dialog() { return 0; }
extern "C" char* strncpy_zero() { return nullptr; }

} // extern "C"

#endif // _WIN32
