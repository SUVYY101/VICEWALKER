# Native animation research notes

The current rage9-re reader exposes decoded quaternion, vector and scalar tracks. The preview maps the observed rotation, translation and scale channel identifiers to matching skeleton hashes. The current native sampling entry point uses the first clip binding.

No verified correspondence for facial expressions, eye movement, blinking, lip synchronization or morph targets has been established in this implementation. Scalar tracks alone do not establish facial semantics. Facial playback remains disabled until representative authorized samples and mappings can be verified.

Hash overrides can redirect channels to a target bone. They do not calculate rest-pose corrections or preserve proportions across dissimilar rigs. Validate each result visually before using it in a scene.

Animated GLB interchange needs a verified skeleton, inverse bind matrices, weights, animation channels and a Blender import test. The existing clothing GLB exporter does not establish animated interchange support. Blender was not available on the test machine.
