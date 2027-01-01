# Release packaging

The Windows workflow builds the package, runs CTest, checks startup and shader compilation, and creates a draft only after the Windows job succeeds. The packaging script also runs CTest before creating the ZIP. An empty test suite is treated as a failure.

## Package contents

- The executable, data directory, license and launch utilities.
- All tracked Markdown guides under `docs` and images displayed directly in the README.
- Third-party notices and license texts for the bundled native components and resolved Rust dependencies.

README links to large originals and other files omitted from the ZIP point to the exact Git revision used to build the package. These links require internet access. The inline images remain available locally.

## Gallery storage

Full-resolution gallery GIFs are retained in the repository for existing links and 4K access. The README displays smaller previews where available. Duplicate unreferenced animation files should be removed when replaced.

The largest remaining GIFs still contribute to clone history. Moving originals to versioned release assets or Git LFS would require an explicit storage and link migration. Removing files from the current tree alone does not shrink existing Git history. No history was rewritten.
