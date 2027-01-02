# Beta security review

World index rebuilds now stage a new generation under a pinned cache directory and publish a validated generation pointer only after completion. Existing generations remain available for rollback. Buffered cache output, thumbnail cache output, pattern learning and recovery copies use the shared secure output API. Bounded input reads reject redirected paths.

The Windows secure writer pins directories and exclusively creates temporary files. User-selected replacement and application-owned cache replacement are explicit. Native archive writing remains disabled. Failed generation directories may require manual cleanup after closing ViceWalker. Do not delete the generation referenced by world-current.txt.

Remaining risks include incomplete concurrent mutation and disk-full fault injection, test-only diagnostic writers, nontransactional multi-file exports and external helper confinement. Blender execution, streaming MP4 and persistent thumbnail append remain disabled where confinement is unverified. Existing archive reader dependencies must be configured separately. No private keys or game archives belong in a package.

See SECURITY_OUTPUT_VALIDATION.md for the previous audit. Regression and live evidence are recorded in VALIDATION.md and LIVE_STABILITY.md.