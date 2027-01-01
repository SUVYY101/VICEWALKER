# Animation Studio 2.0 — User guide

Open **Animation**, then **Read anim.rpf**. Choose a resource in Browse animation resources and select a clip. The character preview uses the selected Clothes character and outfit. Playback applies channels whose bone hashes match the assembled skeleton. Scrub the timeline or step frames to inspect the result.

Use Favorite and Recent clips to revisit clips in the current session. The clip menu filters by name and duration. The duration-derived frame count uses a 30 fps estimate.

Enable **Cinematic Studio** to edit an original scene. Add selected clips from the same dictionary, adjust start, source trim, duration, speed and weight, and overlap layers with fade-in and fade-out. Additive layers use the character bind pose as their reference. Use the scene transport and loop markers for preview. The FPS control determines frame stepping.

Expand Skeleton mapping to inspect unresolved hashes and enter explicit source-to-target overrides. These are hash substitutions only. They do not correct differences in rest pose or proportions. Check the result visually.

Save scene writes a .vwscene file. Reopen after indexing anim.rpf. A changed saved scene also gets a .recovery file alongside it at the next recovery interval. To recover, choose the recovery file using the open dialog's file name field. Scene files contain resource identifiers, not game assets. Native archives remain read-only.
