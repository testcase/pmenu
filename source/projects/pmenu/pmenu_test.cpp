/// @file
///	@ingroup 	pmenu
///	@copyright	Copyright 2026 Todd Ingalls. All rights reserved.
///	@license	Use of this source code is governed by the MIT License found in the LICENSE file.

#include "c74_min_unittest.h"    // required unit test header
#include "pmenu.cpp"             // need the source of our object so that we can access it

// Link completion for the popup menu / dictionary inspection APIs the
// mock kernel does not provide (shared with the reference page
// generator -- see the file for the rationale).
#include "../../tools/docgen/pmenu_mock_stubs.h"

// Unit tests are written using the Catch framework as described at
// https://github.com/philsquared/Catch/blob/master/docs/tutorial.md

SCENARIO("object instantiates and responds to messages") {
    ext_main(nullptr);    // every unit test must call ext_main() once to configure the class

    GIVEN("An instance of pmenu") {
        test_wrapper<pmenu> an_instance;
        pmenu&              my_object = an_instance;

        // the object instantiated with the expected ports
        REQUIRE(my_object.inlets().size() == 1);
        REQUIRE(my_object.outlets().size() == 3);

        // attribute defaults survive the construction-time setter pass
        const long   default_value  = my_object.m_value;
        const symbol default_prefix = my_object.m_prefix;
        const double default_size   = my_object.m_fontsize;
        REQUIRE(default_value == 1);
        REQUIRE(default_prefix == symbol(""));
        REQUIRE(default_size == 13.0);

        // selecting an item that does not exist is a no-op
        my_object.m_int(atoms { 5L });
        const long still_default = my_object.m_value;
        REQUIRE(still_default == 1);

        // setting the value attribute directly must not recurse (the
        // min attribute::set() always re-runs the setter; the guard in
        // the setter breaks the feedback loop -- the headless object
        // has no items so assign early-returns, but the setter path
        // itself is exercised)
        my_object.m_value.set(atoms { 1L }, false);
        REQUIRE(true);    // reaching here means no stack overflow

        // clear leaves the object in a usable state
        my_object.m_clear(atoms {});

        // an unregistered dictionary name posts an error and does not crash
        my_object.m_dictionary(atoms { symbol("no_such_dictionary") });
    }
}
