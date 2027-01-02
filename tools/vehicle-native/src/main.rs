use rage_formats::resource::{prepare_rsc7, u64_le, ResReader, SYSTEM_BASE};
use rage_formats::texture_utils::decompress_texture;
use rage_formats::{parse_yft, parse_ytd, LodLevel, Mat4, BUMP_SAMPLER};
use serde_json::{json, Value};
use std::{
    collections::HashMap,
    env, fs,
    io::BufWriter,
    path::{Path, PathBuf},
};

fn shader_label(hash: u32) -> String {
    for name in [
        "vehicle_paint1",
        "vehicle_paint2",
        "vehicle_paint3",
        "vehicle_paint4",
        "vehicle_paint5",
        "vehicle_paint1_enveff",
        "vehicle_paint2_enveff",
        "vehicle_glass",
        "vehicle_glass_emissive",
        "vehicle_tire",
        "vehicle_rim",
        "vehicle_mesh",
        "vehicle_lightsemissive",
        "vehicle_lightsemissivenight",
        "vehicle_generic",
        "vehicle_vehglass",
        "vehicle_interior",
    ] {
        if rage_formats::rage_joaat(name) == hash {
            return name.to_owned();
        }
    }
    format!("shader_{hash:08x}")
}
fn texture_name(s: &str) -> String {
    s.to_ascii_lowercase()
        .trim_end_matches(".dds")
        .trim_end_matches(".png")
        .to_owned()
}
fn save_texture(
    t: &rage_formats::YtdTexture,
    out: &Path,
    textures: &mut HashMap<String, String>,
) -> Result<(), String> {
    let key = texture_name(&t.name);
    if textures.contains_key(&key) {
        return Ok(());
    }
    let rgba = decompress_texture(t).map_err(|e| e.to_string())?;
    let file = out.join(format!("tex-{:08x}.png", t.name_hash));
    let mut enc = png::Encoder::new(
        BufWriter::new(fs::File::create(&file).map_err(|e| e.to_string())?),
        t.width as u32,
        t.height as u32,
    );
    enc.set_color(png::ColorType::Rgba);
    enc.set_depth(png::BitDepth::Eight);
    let mut writer = enc.write_header().map_err(|e| e.to_string())?;
    writer.write_image_data(&rgba).map_err(|e| e.to_string())?;
    textures.insert(
        key,
        file.file_name().unwrap().to_string_lossy().into_owned(),
    );
    Ok(())
}
fn read_bones(bytes: &[u8]) -> Result<Vec<Value>, String> {
    let (system, graphics) = prepare_rsc7(bytes).map_err(|e| e.to_string())?;
    let r = ResReader {
        system: &system,
        graphics: &graphics,
    };
    let root = r
        .resolve(SYSTEM_BASE, 0x38)
        .ok_or("Invalid fragment header")?;
    let drawable = r
        .resolve(u64_le(root, 0x30), 0x20)
        .ok_or("Invalid drawable header")?;
    let skel_ptr = u64_le(drawable, 0x18);
    let Some(skel) = r.resolve(skel_ptr, 0x62) else {
        return Ok(Vec::new());
    };
    let count = u16::from_le_bytes([skel[0x5e], skel[0x5f]]) as usize;
    let ptr = u64_le(skel, 0x20);
    let mut bones = Vec::new();
    for i in 0..count {
        let b = r
            .resolve(
                ptr.checked_add((i * 80) as u64)
                    .ok_or("Bone pointer overflow")?,
                80,
            )
            .ok_or("Invalid bone table")?;
        let name = r.string_at(u64_le(b, 0x38)).unwrap_or_default();
        let parent = i16::from_le_bytes([b[0x32], b[0x33]]);
        let tag = u16::from_le_bytes([b[0x44], b[0x45]]);
        let floats = |offset: usize, n: usize| {
            (0..n)
                .map(|j| {
                    f32::from_le_bytes(b[offset + j * 4..offset + j * 4 + 4].try_into().unwrap())
                })
                .collect::<Vec<_>>()
        };
        bones.push(json!({"name":name,"index":i,"parent":parent,"tag":tag,
            "rotation":floats(0,4),"translation":floats(16,3),"scale":floats(32,3)}));
    }
    Ok(bones)
}
fn run(source: &Path, output: &Path) -> Result<(), String> {
    if output.exists() {
        return Err("Output must be a new directory".into());
    }
    if fs::metadata(source).map_err(|e| e.to_string())?.len() > 512 * 1024 * 1024 {
        return Err("YFT exceeds 512 MiB limit".into());
    }
    let bytes = fs::read(source).map_err(|e| e.to_string())?;
    let bones = read_bones(&bytes).map_err(|e| format!("Skeleton: {e}"))?;
    let fragment = parse_yft(&bytes).map_err(|e| format!("YFT: {e:#}"))?;
    let stem = source
        .file_stem()
        .and_then(|s| s.to_str())
        .ok_or("Invalid filename")?;
    let base = stem.strip_suffix("_hi").unwrap_or(stem);
    let parent = source.parent().ok_or("No source directory")?;
    let companion = if stem.ends_with("_hi") {
        parent.join(format!("{base}.yft"))
    } else {
        parent.join(format!("{base}_hi.yft"))
    };
    let companion_fragment = if companion.is_file()
        && fs::metadata(&companion).map_err(|e| e.to_string())?.len() <= 512 * 1024 * 1024
    {
        fs::read(&companion).ok().and_then(|b| parse_yft(&b).ok())
    } else {
        None
    };
    let (high_fragment, base_fragment) = if stem.ends_with("_hi") {
        (&fragment, companion_fragment.as_ref().unwrap_or(&fragment))
    } else {
        (companion_fragment.as_ref().unwrap_or(&fragment), &fragment)
    };
    fs::create_dir_all(output).map_err(|e| e.to_string())?;
    let mut textures = HashMap::new();
    let mut warnings = Vec::<String>::new();
    let stem = source
        .file_stem()
        .and_then(|s| s.to_str())
        .ok_or("Invalid filename")?;
    let base = stem.strip_suffix("_hi").unwrap_or(stem);
    let parent = source.parent().ok_or("No source directory")?;
    for name in [format!("{base}.ytd"), format!("{base}+hifr.ytd")] {
        let p = parent.join(&name);
        if !p.is_file() {
            continue;
        }
        if fs::metadata(&p).map_err(|e| e.to_string())?.len() > 512 * 1024 * 1024 { return Err(format!("{name} exceeds 512 MiB limit")); }
        match fs::read(&p)
            .map_err(|e| e.to_string())
            .and_then(|b| parse_ytd(&b).map_err(|e| e.to_string()))
        {
            Ok(ts) => {
                for t in ts {
                    if let Err(e) = save_texture(&t, output, &mut textures) {
                        warnings.push(format!("Texture {}: {e}", t.name));
                    }
                }
            }
            Err(e) => warnings.push(format!("{name}: {e}")),
        }
    }
    for part in high_fragment
        .render_parts()
        .into_iter()
        .chain(base_fragment.render_parts())
    {
        if let Some(group) = &part.drawable.shader_group {
            for t in &group.textures {
                if let Err(e) = save_texture(t, output, &mut textures) {
                    warnings.push(format!("Texture {}: {e}", t.name));
                }
            }
        }
    }
    let mut lod_files = Vec::new();
    for level in [
        LodLevel::High,
        LodLevel::Medium,
        LodLevel::Low,
        LodLevel::VeryLow,
    ] {
        let mut parts = Vec::<Value>::new();
        let mut components = Vec::<Value>::new();
        let lod_fragment = if level == LodLevel::High {
            high_fragment
        } else {
            base_fragment
        };
        for part in lod_fragment.render_parts() {
            let Some(lod) = part.drawable.lod(level) else {
                continue;
            };
            for (mi, model) in lod.models.iter().enumerate() {
                let bone = model.bone_index();
                let pose = if !model.is_skinned() {
                    part.bone_transforms
                        .get(bone)
                        .copied()
                        .unwrap_or(Mat4::identity())
                } else {
                    Mat4::identity()
                };
                let transform = |v| {
                    let p = pose.transform_point(v);
                    let q = part
                        .transform
                        .transform_point(rage_formats::Vec3::new(p.x, p.y, p.z));
                    [q.x, q.y, q.z]
                };
                let normal = |v: rage_formats::Vec3| {
                    let p = pose.transform_vector(v);
                    let q = part.transform.transform_vector(p).normalize();
                    [q.x, q.y, q.z]
                };
                for (gi, g) in model.geometries.iter().enumerate() {
                    let (Some(vb), Some(ib)) = (&g.vertex_buffer, &g.index_buffer) else {
                        warnings.push("Missing vertex or index buffer".into());
                        continue;
                    };
                    let verts = vb
                        .to_unified_vertices()
                        .map_err(|e| format!("Vertex buffer: {e}"))?;
                    if ib.indices.len() % 3 != 0
                        || ib.indices.iter().any(|&i| i as usize >= verts.len())
                    {
                        return Err("Invalid triangle indices".into());
                    }
                    if verts.is_empty() || ib.indices.is_empty() {
                        continue;
                    }
                    let shader_drawable = if part
                        .drawable
                        .shader_group
                        .as_ref()
                        .is_some_and(|sg| (g.shader_id as usize) < sg.shaders.len())
                    {
                        Some(part.drawable)
                    } else {
                        lod_fragment.drawable.as_ref()
                    };
                    let diffuse = shader_drawable.and_then(|d| d.diffuse_texture_name(g.shader_id));
                    let bump = shader_drawable
                        .and_then(|d| d.texture_parameter(g.shader_id, BUMP_SAMPLER));
                    let resolve = |name: Option<&str>| -> String {
                        match name {
                            Some(n) => textures
                                .get(&texture_name(n))
                                .cloned()
                                .unwrap_or_else(|| String::new()),
                            None => String::new(),
                        }
                    };
                    if let Some(n) = diffuse {
                        if resolve(Some(n)).is_empty() {
                            warnings.push(format!("Unresolved diffuse: {n}"));
                        }
                    }
                    if let Some(n) = bump {
                        if resolve(Some(n)).is_empty() {
                            warnings.push(format!("Unresolved normal: {n}"));
                        }
                    }
                    let bone_record = match part.bone_tag {
                        Some(tag) => bones.iter().find(|b| b["tag"].as_u64() == Some(tag as u64)),
                        None => bones.get(bone),
                    };
                    let label = bone_record
                        .and_then(|b| b["name"].as_str())
                        .filter(|n| !n.is_empty())
                        .map(str::to_owned)
                        .unwrap_or_else(|| match part.bone_tag {
                            Some(tag) => format!("bone_{tag}"),
                            None => format!("body_bone_{bone}"),
                        });
                    let vertices: Vec<_> = verts
                        .iter()
                        .map(|v| {
                            let p = transform(v.position);
                            let n = normal(v.normal);
                            [
                                p[0],
                                p[1],
                                p[2],
                                n[0],
                                n[1],
                                n[2],
                                v.texcoord0.x,
                                v.texcoord0.y,
                            ]
                        })
                        .collect();
                    let shader = shader_drawable
                        .and_then(|d| d.shader_group.as_ref())
                        .and_then(|group| group.shaders.get(g.shader_id as usize));
                    let shader_name = shader
                        .map(|s| shader_label(s.name_hash))
                        .unwrap_or_else(|| format!("shader_{}", g.shader_id));
                    let glass = shader_name.contains("glass");
                    let rubber = shader_name.contains("tire");
                    let rim = shader_name.contains("rim");
                    let skin = if model.is_skinned() {
                        Some(verts.iter().map(|v|json!({
                        "indices":v.blend_indices,"weights":[v.blend_weights.x,v.blend_weights.y,v.blend_weights.z,v.blend_weights.w]
                    })).collect::<Vec<_>>())
                    } else {
                        None
                    };
                    parts.push(json!({"componentName":label,"material":shader_name,
                        "textureReference":resolve(diffuse),"normalTexture":resolve(bump),
                        "baseColor":[1,1,1,if glass {0.3} else {1.0}],"metallic":if rim {0.8} else {0.0},"roughness":if glass {0.12} else if rubber {0.9} else {0.55},"alphaMode":if glass {"BLEND"} else {"OPAQUE"},"skin":skin,
                        "vertices":vertices,"indices":ib.indices}));
                    components.push(
                        json!({"name":label,"boneTag":part.bone_tag,"boneIndex":bone,
                        "model":mi,"geometry":gi,"placement":part.transform.0,"bonePose":pose.0,
                        "shader":shader_name,"skinned":model.is_skinned()}),
                    );
                }
            }
        }
        if parts.is_empty() {
            continue;
        }
        let file = format!("lod-{}.json", level.as_str());
        let data = json!({"id":"vehicle","name":base,"source":"GTA V RSC7","parts":parts});
        serde_json::to_writer(
            BufWriter::new(fs::File::create(output.join(&file)).map_err(|e| e.to_string())?),
            &data,
        )
        .map_err(|e| e.to_string())?;
        lod_files.push(json!({"level":level.as_str(),"file":file,"components":components}));
    }
    if lod_files.is_empty() {
        return Err("No readable render geometry".into());
    }
    warnings.sort();
    warnings.dedup();
    let meta = json!({"version":1,"source":source.file_name().unwrap_or_default().to_string_lossy(),
        "lods":lod_files,"bones":bones,"boneTransforms":fragment.bone_transforms.iter().map(|m|m.0).collect::<Vec<_>>(),
        "warnings":warnings,"limitations":["Skin weights are retained in native LOD data but are not evaluated by the static showroom. Native shader semantics are approximate."]});
    serde_json::to_writer_pretty(
        BufWriter::new(fs::File::create(output.join("native.json")).map_err(|e| e.to_string())?),
        &meta,
    )
    .map_err(|e| e.to_string())?;
    Ok(())
}
fn main() {
    let args: Vec<_> = env::args_os().skip(1).map(PathBuf::from).collect();
    if args.len() != 2 {
        eprintln!("Usage: vehicle-native source.yft new-output-directory");
        std::process::exit(2)
    }
    if let Err(e) = run(&args[0], &args[1]) {
        eprintln!("{e}");
        std::process::exit(1)
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    fn recognized_shader_names_are_stable() {
        assert_eq!(
            shader_label(rage_formats::rage_joaat("vehicle_vehglass")),
            "vehicle_vehglass"
        );
        assert_eq!(shader_label(0x12345678), "shader_12345678");
    }
    #[test]
    fn texture_names_are_case_insensitive() {
        assert_eq!(texture_name("BODY.DDS"), "body");
        assert_eq!(texture_name("body.png"), "body");
    }
    #[test]
    fn truncated_resources_are_rejected() {
        assert!(read_bones(b"RSC7").is_err());
        assert!(parse_yft(b"RSC7").is_err());
    }
}
