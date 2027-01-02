# Build and installation

Install Visual Studio 2022 C++ desktop tools, Windows SDK, CMake and Rust Cargo. Run build.bat from the source root. Cargo builds locked native dependencies. Set BUILD_DIR to a separate build directory and VICEWALKER_NO_COPY=1 to leave the root executable untouched.

Run ctest --test-dir <build-directory> -C Release --output-on-failure --no-tests=error.

Extract the complete private ZIP into a new folder and launch ViceWalker.exe. Keep the previous installation intact for rollback. Configure your own authorized game resources in settings. Never copy game archives or keys into a release package. See LIMITATIONS.md and BETA_SECURITY.md for restrictions.

For troubleshooting, inspect Tools > Jobs and use the sanitized diagnostic export. Report the workspace, steps, expected result, actual result and version. Remove private paths and project data from attachments.