cmake_minimum_required(VERSION 3.19)
project(pmenu)

enable_testing()

string(REGEX REPLACE "(.*)/" "" THIS_PACKAGE_NAME "${CMAKE_CURRENT_SOURCE_DIR}")

if (APPLE)
    if (${CMAKE_GENERATOR} MATCHES "Xcode")
            if (${XCODE_VERSION} VERSION_LESS 10)
                message(STATUS "Xcode 10 or higher is required. Please install from the Mac App Store.")
                return ()
            elseif(${XCODE_VERSION} VERSION_GREATER_EQUAL 12)
                set(C74_BUILD_FAT YES)
            endif ()
    endif ()

    if (NOT CMAKE_OSX_ARCHITECTURES)
        if(C74_BUILD_FAT)
            set(CMAKE_OSX_ARCHITECTURES "x86_64;arm64" CACHE STRING "macOS architecture" FORCE)
        else()
            set(CMAKE_OSX_ARCHITECTURES ${CMAKE_SYSTEM_PROCESSOR} CACHE STRING "macOS architecture" FORCE)
        endif()
        message("CMAKE_OSX_ARCHITECTURES set to ${CMAKE_OSX_ARCHITECTURES}")
    endif()
endif()


# Package version and metadata: max-package.cmake only reads these from
# package-info.json when a package-info.json.in template exists. This
# repo keeps a static package-info.json instead (the release workflows
# stamp the version into it from the pushed v* tag), so supply the
# values here from the single source of truth. Without PACKAGE_VERSION
# the Windows verinfo generation in max-package.cmake would see an
# empty version.
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/package-info.json" PKGINFOFILE)
string(JSON PACKAGE_VERSION ERROR_VARIABLE PKG_ERROR GET ${PKGINFOFILE} "version")
if (PACKAGE_VERSION MATCHES "-NOTFOUND")
    set(PACKAGE_VERSION "0.0.0")
endif ()
string(JSON PKG_EXTRA_STR ERROR_VARIABLE PKG_ERROR GET ${PKGINFOFILE} "package_extra")
string(JSON AUTHOR_DOMAIN ERROR_VARIABLE PKG_ERROR GET ${PKG_EXTRA_STR} "reverse_domain")
if (AUTHOR_DOMAIN MATCHES "-NOTFOUND")
    set(AUTHOR_DOMAIN "org.tenuous")
endif ()
string(JSON COPYRIGHT_STRING ERROR_VARIABLE PKG_ERROR GET ${PKG_EXTRA_STR} "copyright")
if (COPYRIGHT_STRING MATCHES "-NOTFOUND")
    set(COPYRIGHT_STRING "Copyright (c) 2026 Todd Ingalls")
endif ()

# Misc setup and subroutines
include(${CMAKE_CURRENT_SOURCE_DIR}/source/min-api/script/min-package.cmake)


# Generate a project for every folder in the "source/projects" folder
SUBDIRLIST(PROJECT_DIRS ${CMAKE_CURRENT_SOURCE_DIR}/source/projects)
foreach (project_dir ${PROJECT_DIRS})
    if (EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/source/projects/${project_dir}/CMakeLists.txt")
        message("Generating: ${project_dir}")
        add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/source/projects/${project_dir})
    endif ()
endforeach ()

# Keep the deployment target modern even though min-pretarget.cmake
# force-sets 10.11 in each project subdirectory.
if (APPLE)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "10.15" CACHE STRING "Minimum OS X deployment version" FORCE)
endif ()

# Comment the line below if you want automatic cmake regeneration enabled
set(CMAKE_SUPPRESS_REGENERATION true)
