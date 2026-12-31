//! Read-only comparison of ViceWalker DX10 DDS output to bcpack-rs subresources.
use vice_bcpack::{bc1, bc6h, TextureDecoder, ttpf::Store};
use std::{fs, path::Path};

pub fn verify(source: &Path, index: usize, dds: &Path) -> Result<(), Box<dyn std::error::Error>> {
    let store=Store::open(source)?;
    let textures=store.textures()?;
    let tex=textures.get(index).ok_or("texture index out of range")?;
    let data=fs::read(dds)?;
    let word=|i:usize| -> u32 { u32::from_le_bytes(data[i..i+4].try_into().unwrap()) };
    if data.len()<148 || &data[..4]!=b"DDS " || &data[84..88]!=b"DX10" {
        return Err("not a DX10 DDS".into());
    }
    if word(12)!=tex.height || word(16)!=tex.width || word(28)!=tex.mips ||
       word(128)!=tex.dxgi || word(132)!=3 || word(136)!=(if tex.is_cube(){4}else{0}) ||
       word(140)!=(if tex.is_cube(){tex.array_size/6}else{tex.array_size}) {
        return Err("DDS header mismatch".into());
    }
    let window=bc1::Window::default_table(); let quads=bc1::QuadTable::default_table();
    let mut decoder=TextureDecoder::new(&store,&window,&quads).with_bc6h_tables(Some(bc6h::Tables::default_table()));
    let mut offset=148;
    for slice in 0..tex.array_size { for mip in 0..tex.mips {
        let level=decoder.subresource(tex,mip,slice)?;
        let end=offset+level.blocks.len();
        if end>data.len() || data[offset..end]!=level.blocks {
            return Err(format!("payload mismatch slice={slice} mip={mip}").into());
        }
        offset=end;
    }}
    if offset!=data.len() { return Err("trailing DDS bytes".into()); }
    println!("PASS {}x{} DXGI={} mips={} slices={} cube={} bytes={}",
        tex.width,tex.height,tex.dxgi,tex.mips,tex.array_size,tex.is_cube(),offset);
    Ok(())
}
pub fn list(source: &Path) -> Result<(), Box<dyn std::error::Error>> {
    let store=Store::open(source)?;
    for t in store.textures()? {
        if t.width<=1024 && t.height<=1024 {
            println!("{} {}x{} dxgi={} mips={} slices={} cube={}",t.index,t.width,t.height,t.dxgi,t.mips,t.array_size,t.is_cube());
        }
    }
    Ok(())
}
