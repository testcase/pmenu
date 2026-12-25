# pmenu

### License 
This project is released under the MIT License

### Description
Pop-up menu for Max/MSP/Jitter with hierarchical listings.

### Installation
This is setup in a package structure. Clone or unzip in your Max Package folder.

### Building from source

Requires CMake 3.21+, the git submodules (`git submodule update --init --recursive`), and:

- **macOS**: Xcode 12+ — `cmake --preset macos && cmake --build --preset macos-release`
  (builds a universal x86_64 + arm64 external)
- **Windows**: Visual Studio 2022 — `cmake --preset windows && cmake --build --preset windows-release`
  (builds an x64 external)

The built external lands in `externals/`. Run the headless unit test with
`ctest --test-dir build -C Release`.

Pushing a `v*` tag builds both platforms on GitHub Actions and attaches the
zipped packages to a GitHub release; manual workflow runs upload build
artifacts.

### Details
Displays a pop-up menu. Selections will be output the first outlet and optional data can be attached to each entry.

The object must be initialized with a dict. Once initialized the menu items are saved with the patch. The pmenu can also be copied and retains menu entries. The dictionary needs to have at the top level a name key which is a string and a contents key which points to an array. the array can hold strings, other dictionaries with name and content keys (for submenus). Entries in the menu can also be a dictionary with a name key and data key. The values in the data key are ouput the 3rd outlet when the menu item is selected.

Sending an int selects an item by index; the object's `value` attribute is
hooked into Max's pattr, preset and parameter systems. The source is written
against the [min-api](https://github.com/Cycling74/min-api) (v0.6.11) and
builds on macOS (universal) and Windows (x64).


todd ingalls - testcase@asu.edu
