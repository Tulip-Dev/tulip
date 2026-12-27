TODO — Tulip 7.0.0 Release Checklist


1. High-Priority Graphics & Text Rendering (tulip-ogl)

• [ ] Replace FTGL with FreeType + HarfBuzz:
	• [ ] Add pkg_check_modules(HarfBuzz REQUIRED IMPORTED_TARGET harfbuzz) (or find_package(harfbuzz)) in root CMakeLists.txt.
	• [ ] Implement Unicode text shaping with HarfBuzz and glyph atlas rasterization/rendering with FreeType + OpenGL (glad) in library/tulip-ogl (replacing GlLabel / FTGL font rendering).
	• [ ] Remove bundled thirdparty/ftgl and legacy FTGL references from CMake files and Windows/macOS dependency deploy scripts.

2. macOS Validation (Apple Silicon arm64 only, macOS 15+)

• [ ] Full build on macOS (M1 / Apple Silicon) with CMake 3.30+, Qt 6.8+, and CMAKE_OSX_DEPLOYMENT_TARGET=15.0 (drop legacy Intel x86_64 / universal2 support; verify INSTALL_RPATH and Python.org / Homebrew / Conda framework detection).
• [ ] OpenGL & glad initialization on macOS: verify glad loader compilation, OpenGL context creation, and 3D graph rendering (tulip-ogl / GlMainView) with Qt 6 on Apple Silicon (arm64).
• [ ] Unit tests (ninja runTests / ctest --output-on-failure): validate both C++ (CppUnit) and Python (unittest) test suites.
• [ ] Local installation & bundle launch: verify cmake --install and launching Tulip.app directly from Finder (without DYLD_LIBRARY_PATH or terminal environment variables).
• [ ] macOS Python wheels (arm64, Python 3.11–3.15): verify macosx_15_0_arm64 tagging, delocate-wheel repair, and from tulip import tlp across all supported versions.

3. Packaging & Installers (bundlers/)

• [ ] Windows (migrate from NSIS to CPack INNOSETUP):
	• [ ] Replace legacy NSIS scripts with CMake/CPack INNOSETUP generator (using qt_generate_deploy_app_script and file(GET_RUNTIME_DEPENDENCIES)).
	• [ ] Implement Inno Setup [Code] check to detect an existing official Python installation in the Windows Registry, and download/run the official python-3.x.x-amd64.exe installer (with pip enabled) if missing.
	• [ ] Configure Start Menu shortcuts and .tlp / .tlpx file associations, then remove legacy NSIS files once validated.
	• [ ] Verify installation and launch from Windows Explorer on a clean machine (without MSYS2 in PATH and without Python pre-installed).
• [ ] macOS (.dmg, Apple Silicon arm64):
	• [ ] Migrate .dmg packaging scripts to qt_generate_deploy_app_script (replacing legacy manual macdeployqt calls).
	• [ ] Verify bundling of internal libraries (libtulip-*, libglad), plugins, and resources inside Tulip.app/Contents/.
• [ ] Linux (AppImage & Wheels):
    [ ] Drop legacy AppImage bundler (TULIP_BUILD_FOR_APPIMAGE) and evaluate lightweight alternatives if needed (e.g., Flatpak with KDE/Qt 6 runtime or CPack DEB/RPM).

4. Documentation (doc/)

• [ ] Remove all obsolete references to tulip-config across developer (doc/developer/), user (doc/user/), and Python (doc/python/) documentation.
• [ ] Update build & external plugin guides:
	• [ ] Document modern CMake package usage (find_package(Tulip REQUIRED) and target_link_libraries(... Tulip::Core Tulip::OGL Tulip::GUI)).
• [ ] Verify warning-free documentation builds (userDoc, devDoc, pythonBindingsDoc, doxydoc).

5. CMake & Test Suite Cleanup

• [ ] Validate the uninstall target on Linux (sudo ninja uninstall) and confirm complete cleanup under /usr/local.
• [ ] Verify exported CMake config files (TulipConfig.cmake / TulipTargets.cmake) for third-party / external plugin builds.

6. Pre-Release Checks (7.0.0)

• [ ] Review compiler warnings on GCC 16, AppleClang, and MinGW-w64.
• [ ] Update release notes (CHANGELOG / NEWS): Qt 6 migration, glad replacement for GLEW, FreeType + HarfBuzz replacement for FTGL, Apple Silicon (arm64) macOS 15+ baseline, removal of tulip-config, performance improvements).