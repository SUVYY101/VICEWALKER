# Ped Porter Studio plan

Keep Ped Porter separate from Vehicle Porter and Animation Studio.

1. Import authorized meshes, armatures, materials and textures with provenance.
2. Analyze rest pose, bone names, hierarchy, units and influence counts.
3. Map source bones to an explicitly selected target skeleton. Report missing,
   ambiguous and incompatible bones for manual correction.
4. Transfer weights using surface correspondence where appropriate. Normalize
   influences, enforce target limits and inspect deformation on test poses.
5. Preserve garment boundaries, UVs, material channels and source textures.
6. Preview retargeted animation with the existing animation renderer. Compare
   rest pose, extreme joints and representative clips.
7. Export a versioned portable project with checksums and validation results.
   Keep native writing disabled until independently validated.

The current portable importer rejects skinned meshes. Armature preservation,
weight transfer, retargeting and target compatibility are future work.
