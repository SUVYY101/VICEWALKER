# v1.0 supported-scope review (provisional)

This is a working classification, not a final release promise. STABLE requires
candidate-level testing of the documented workflow. No whole workspace is
promoted solely on the strength of an isolated unit test.

| Workflow | Classification for this checkpoint | Evidence required before stable designation |
|---|---|---|
| Portable world/project editor, interior interchange | EXPERIMENTAL | Actual project round-trip/recovery, all editing operations, authorized assets |
| Vehicle showroom and photo capture | EXPERIMENTAL | Candidate actual assets, matched visuals, memory handling and cancellation |
| Vehicle Porter portable import/export and save/reopen | EXPERIMENTAL | Full complex vehicle/class matrix, materials and component validation |
| Direct GTA V YFT/YTD read/import | EXPERIMENTAL | One complex BMW successfully reimported and reopened, four LODs verified; more classes and material/pivot fidelity remain unverified |
| Character/wardrobe and animation | EXPERIMENTAL | Character/clip/outfit matrix, attachments, visual evidence, playback stability |
| Media BK2/audio | EXPERIMENTAL | Format matrix, long playback, synchronization, malformed input and recovery |
| Texture inspection and portable export | EXPERIMENTAL | Decode and export test matrix, independent reference checks |
| Native resource/shader/material inspection | RESEARCH | Known limitations remain; no native parity promised |
| Native MLO/vehicle/ped authoring and addon installation | UNSUPPORTED | Independent native format/interoperability validation before enabling |
| Native Linux GUI | UNSUPPORTED | Native graphics/windowing/audio port, build and real application tests |
| Portable non-GUI tests (Windows) | Validated subset | Nine baseline and ten final portable suites passed; not full application validation |
