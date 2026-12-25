/// @file
///	@ingroup 	pmenu
///	@copyright	Copyright 2026 Todd Ingalls. All rights reserved.
///	@license	Use of this source code is governed by the MIT License found in the LICENSE file.

/// Reference-page generator for pmenu.
///
/// Runs outside of Max against the min-api mock kernel (the object unit
/// test pattern): constructs the object, calls stock
/// c74::min::doc_generate() to write the base page, then enhances it
/// (attribute defaults, enum lists, class discussion -- see
/// pmenu_docgen.hpp) without any modification to min-api. Wired as a
/// POST_BUILD step of the external so the refpage always ends up newer
/// than the .mxo: doc_update inside Max then leaves the enhanced page
/// alone.

#include "c74_min.h"

#include "pmenu_docgen.hpp"

// link completion for the popup menu / dictionary inspection APIs the
// mock kernel does not provide (the unit test pulls in the same header)
#include "pmenu_mock_stubs.h"

#include "../../projects/pmenu/pmenu.cpp"

#include <filesystem>

int main(int argc, char** argv)
{
    std::string refpage = argc > 1 ? argv[1] : "docs/pmenu.maxref.xml";

    // a fresh checkout has no docs/ (it is generated, not tracked)
    if (const size_t slash = refpage.rfind('/'); slash != std::string::npos) {
        std::error_code ec;
        std::filesystem::create_directories(refpage.substr(0, slash), ec);
    }

    pmenu instance;

    // stock generation writes the base page ...
    c74::min::doc_generate(instance, refpage, "pmenu", "pmenu");

    // ... and this adds the parts the old min-api patch used to emit
    pmenu_docgen::doc_enhance(instance, refpage);

    return 0;
}
