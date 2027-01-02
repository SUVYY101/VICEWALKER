# Changelog

## 0.1.5-alpha

* Add bounded background jobs, visible job status, cancellation, and background project saves.
* Move showroom renderer setup and vehicle import work off the normal UI path. Import results and errors are delivered back to the interface.
* Reduce complex BMW YFT conversion from about 128 seconds to 5.35 seconds by buffering large JSON output while retaining exclusive file creation.
* Harden world cache publication, project and cache file writes, ZIP extraction, path containment, and cancellation cleanup.
* Remove unsafe automatic temporary diagnostic writes and add binary checks for embedded local user paths.
* Improve Vehicle Porter dependency pairing, LOD inspection, import cancellation, showroom comparison, and portable project handling.
* Validate media playback and seeking, animation playback, character and clothing previews, world and project workflows, and Photo Mode output through 8K.
* Reorganize project guides and historical engineering reports, update offline package links, and add release package validation.
* Windows Release regression suites: 31/31 passed. Live coverage and limitations are in docs/project/LIVE_STABILITY.md and docs/project/VALIDATION.md.
* This remains an alpha. Native GTA VI writing is disabled, some encrypted archive workflows need a separately configured reader, and some showroom assets, shader fidelity, clothing and animation behavior remain experimental.

## 0.2.0 development candidate

* Retained background jobs and cancellable project saves from the production-readiness branch.
* Stage world cache generations before publishing the active index.
* Migrate additional cache and recovery output to bounded, handle-validated access.
* Align Windows version metadata and prevent release packaging from copying over the root executable.
* Restrict CI to validation and artifact creation. Public publication requires separate authorization.
