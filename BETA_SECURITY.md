# Beta security review

World index rebuilds stage a new generation under a pinned cache directory and publish the generation pointer only after a successful build. Existing generations remain available for rollback. Buffered cache output, thumbnail cache output, pattern learning and recovery copies use the shared secure output API. Bounded input reads reject redirected paths.

The Windows writer pins directories and exclusively creates temporary files. Replacement is explicit. Native archive writing remains disabled. Failed generation directories may require manual cleanup after closing ViceWalker. Do not delete the generation referenced by world-current.txt.

Automatic atlas, shader and D3D12 diagnostic writes to predictable temporary files were removed. Diagnostics now use the debugger output channel. Raw atlas dumps are disabled. A failed world build was run against an empty test input and returned failure without changing the existing generation pointer.

Remaining risks include incomplete concurrent mutation and disk-full fault injection, test-only diagnostic writers, nontransactional multi-file exports and external helper confinement. Blender execution, streaming MP4 and persistent thumbnail append remain disabled where confinement is unverified. The optional archive reader source and license are absent from this checkout. No private keys or game archives belong in a package.

See SECURITY_OUTPUT_VALIDATION.md for the previous audit and VALIDATION.md for current test coverage.
