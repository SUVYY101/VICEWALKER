# Validation summary

## Windows Release regression run

25/25 CTest suites passed on the development Windows system. Coverage includes scene timelines, animation previews and native decoding, Media Center core and decoder tests, world graphics, Discord presence and diagnostics. This automated run does not establish full visual or codec compatibility. See the [Animation](ANIMATION_STUDIO_2_VALIDATION.md) and [Media Center](MEDIA_CENTER_2_VALIDATION.md) reports for limits.

## Showroom RC3

Windows Release passed 16/16 CTest suites on an Intel i7-11700F, AMD Radeon RX 6750 XT and 32 GB RAM. Matched captures covered studio and HDR lighting, geometry shadows, ambient occlusion, floor reflections, camera presets, depth of field and 16-sample 4K and 8K photos.

The shortened instrumented stress run completed 53 captures over approximately 635 seconds. The graphics debug queue was unavailable. Long-term memory stability and native material parity remain unverified.

## v0.1.1 hotfix

The Release test suite includes 17 tests, including sanitized diagnostics. The setup change makes the name list optional for starting available previews. World indexing still requires a name list, and archive availability depends on the supported table data.

Native resource writing remains disabled.
