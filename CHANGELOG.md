# Changelog

## 0.2.0 development candidate

* Retained background jobs and cancellable project saves from the production-readiness branch.
* Stage world cache generations before publishing the active index.
* Migrate additional cache and recovery output to bounded, handle-validated access.
* Align Windows version metadata and prevent release packaging from copying over the root executable.
* Restrict CI to validation and artifact creation. Public publication requires separate authorization.