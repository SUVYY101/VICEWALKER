# Beta security review

World index rebuilds stage a new generation under a pinned cache directory and publish the generation pointer only after a successful build. Existing generations remain available for rollback. Buffered cache output, thumbnail cache output, pattern learning and recovery copies use the shared secure output API. Bounded input reads reject redirected paths.

The Windows writer pins directories and exclusively creates temporary files. Replacement is explicit. Native archive writing remains disabled. A failed world build against an empty test input returned failure without changing the existing generation pointer. Failed generation directories may require manual cleanup after closing ViceWalker. Do not delete the generation referenced by world-current.txt.

Automatic atlas, shader and D3D12 diagnostic writes to predictable temporary files were removed. Diagnostics use debugger output. Raw atlas dumps are disabled.

Remaining risks include incomplete concurrent mutation and disk-full fault injection, test-only diagnostic writers, nontransactional multi-file exports and external helper confinement. Blender execution, streaming MP4 and persistent thumbnail append remain disabled where confinement is unverified. The optional archive reader source and license are absent from this checkout. No private keys or game archives are included.

Public distribution requires confirmation of the scope of the OpenVI permission described in docs/NOTICES.md. Retain attribution and upstream notices.
