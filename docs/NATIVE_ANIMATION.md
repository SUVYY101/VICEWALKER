# Native animation inspection

Open **Animation**, select **Read anim.rpf**, and choose a dictionary. Search narrows the resource list. Enable **All resources** to include hashes and resources without a clip-style name. Choose a clip, press Play, and scrub or step through its timeline. The track selector displays decoded channel values, a curve, and a local rotation-axis preview for quaternion tracks.

The reader uses the configured RPF9 game folder and matching archive tables. The bundled lookup data can prepare tables for the supported game version. Other versions may require the separately supplied archive reader. Resource decoding runs in the background.

The MIT-licensed rage9-re decoder is credited to Ahmet Dedeler and contributors. Its license is in third_party/rage9_anim/LICENSE-MIT. The initial preview samples the first animation binding. It does not yet attach a character mesh or reconstruct the rig hierarchy, and does not join streamed cutscene sections. Unsupported resources report an error. Native writing remains disabled.

Validation on the local supported archive decoded and sampled three dictionaries. Synthetic decoder tests and the existing regression suites also passed. No game archives or decoded game data are included.
