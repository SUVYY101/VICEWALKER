# Output security validation

Windows is the supported secure-output implementation. Output components reject traversal, stream syntax, reserved device names, trailing dots/spaces and invalid characters. Existing local directory ancestors are opened without following reparse points and held without delete sharing. Files are created exclusively under pinned parents, flushed and renamed by handle. Explicit replacement is used only for user-selected saves and application-owned cache entries. Project trees use an exclusively created, pinned staging directory and a non-replacing publication step. Failed trees are retained for inspection.

The new safe_output_tests suite exercises unsafe names, existing-file refusal, replacement, locked-directory rename refusal, tree publication and symbolic links when Windows permits their creation. A junction probe from the earlier review also confirmed redirected output rejection. The native helper independently pins output ancestors and exclusively creates its output files. Existing secure input handling remains in place.

Project, model, texture, screenshot, animation, media and cache output paths were migrated where identified. External Blender conversion/baking and streaming MP4 export are disabled pending a confined output protocol. External archive cache regeneration is disabled when a matching prebuilt cache is unavailable. Existing matching caches remain readable. Native archive writing remains disabled.

Residual risk: not every diagnostic/test-only environment-variable output has been migrated. Multi-file glTF export publishes individual files, so interruption can leave a partial set. Low disk and access-denied errors are surfaced by the output API but were not exhaustively fault-injected. Windows symlink tests depend on privileges. Portable output fails closed. Further adversarial concurrent mutation tests and external process confinement are required before claiming comprehensive output security.

Additional audit pass
- OBJ/MTL export, service extraction, recent folders, application settings and Discord preferences now use the shared output API.
- Clothes metadata cache uses atomic output. Persistent clothing thumbnail append/truncation is disabled pending a bounded safe append protocol. Existing cached thumbnails remain readable and live previews remain available.
- Diagnostic environment-variable writers and developer command-line utilities remain outside the completed migration. These need a dedicated follow-up audit.
- The independent junction probe rejected a redirected directory and created no file at the target.

## Responsiveness overhaul follow-up

Shader cache reads now use bounded, handle-validated input. Cache writes and shader error reports use the shared pinned-directory output writer. Cache failures fall back to compilation. This does not authenticate the contents of an existing cache.

The project preview upload estimate uses overflow-checked accounting. Texture registration is spread over frames, with references released when an upload is invalidated. Individual graphics calls remain non-preemptible.

Blender execution and baking, streaming MP4 export, cache regeneration and persistent thumbnail appends remain disabled where the previous review established confinement or append-safety gaps. They have not been restored without a verified protocol. Multi-file exports, diagnostic utilities and fault-injection coverage remain incomplete.
