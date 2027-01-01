mod anim;
mod rpf9;
use anim::{CrClipDictionary, DecodedTrackFrames};
use std::{panic::{catch_unwind, AssertUnwindSafe}, ptr, slice};

#[repr(C)]
#[derive(Default)]
pub struct TrackSample { pub bone: u32, pub kind: u32, pub value_type: u32, pub value: [f32;4] }

fn guarded<T: Default>(f: impl FnOnce() -> T) -> T {
    catch_unwind(AssertUnwindSafe(f)).unwrap_or_default()
}
unsafe fn name_out(s: &str, out: *mut u8, cap: usize) {
    if out.is_null() || cap == 0 { return; }
    let mut n=s.len().min(cap-1);
    while !s.is_char_boundary(n) { n-=1; }
    ptr::copy_nonoverlapping(s.as_ptr(),out,n);
    *out.add(n)=0;
}
#[no_mangle]
pub unsafe extern "C" fn vw_anim_open(data:*const u8, len:usize) -> *mut CrClipDictionary {
    guarded(|| {
        if data.is_null() || len<0x88 || len>16*1024*1024 { return ptr::null_mut(); }
        let b=slice::from_raw_parts(data,len);
        // Clip dictionary header and system-page map pointers.
        if !b[0x10..0x38].iter().all(|&v| v==0) ||
           anim::sys_ptr(b,0x48).is_none() || anim::sys_ptr(b,0x38).is_none() { return ptr::null_mut(); }
        match CrClipDictionary::parse(b) {
            Ok(d) if !d.clips.is_empty() => Box::into_raw(Box::new(d)),
            _ => ptr::null_mut()
        }
    })
}
#[no_mangle]
pub unsafe extern "C" fn vw_anim_close(p:*mut CrClipDictionary) { if !p.is_null() { drop(Box::from_raw(p)); } }
#[no_mangle]
pub unsafe extern "C" fn vw_anim_count(p:*const CrClipDictionary) -> usize {
    guarded(|| p.as_ref().map_or(0,|d| d.clips.len()))
}
#[no_mangle]
pub unsafe extern "C" fn vw_anim_clip(p:*const CrClipDictionary, i:usize, name:*mut u8, cap:usize, duration:*mut f32) -> usize {
    guarded(|| {
        let Some(d)=p.as_ref() else { return 0 };
        let Some(c)=d.clips.get(i) else { return 0 };
        name_out(&c.name,name,cap);
        if let Some(v)=duration.as_mut() { *v=c.duration; }
        c.bindings.first().and_then(|b|d.animations.iter().find(|a|a.offset==b.anim_offset))
            .map_or(0,|a|a.tracks.len())
    })
}
// Shortest-arc spherical interpolation, with normalized linear fallback near equality.
fn rotation_sample(x:[f32;4], y:[f32;4], t:f32)->[f32;4] {
    let normalize=|mut q:[f32;4]| {
        let n=q.iter().map(|v|v*v).sum::<f32>().sqrt();
        if !n.is_finite() || n<1e-6 { return [0.,0.,0.,1.]; }
        for v in &mut q { *v/=n; } q
    };
    let a=normalize(x); let mut b=normalize(y);
    let mut dot=(0..4).map(|i|a[i]*b[i]).sum::<f32>();
    if dot<0. { dot=-dot; for v in &mut b { *v= -*v; } }
    let t=t.clamp(0.,1.); let dot=dot.clamp(-1.,1.);
    let (u,v)=if dot<0.9995 {
        let angle=dot.acos(); let sn=angle.sin();
        (((1.-t)*angle).sin()/sn,(t*angle).sin()/sn)
    } else { (1.-t,t) };
    normalize(std::array::from_fn(|i|u*a[i]+v*b[i]))
}
#[no_mangle]
pub unsafe extern "C" fn vw_anim_sample(p:*const CrClipDictionary, i:usize, ti:usize, seconds:f32, out:*mut TrackSample) -> bool {
    guarded(|| {
        let Some(d)=p.as_ref() else { return false };
        let Some(c)=d.clips.get(i) else { return false };
        let Some(b)=c.bindings.first() else { return false };
        let Some(a)=d.animations.iter().find(|a|a.offset==b.anim_offset) else { return false };
        let (Some(t),Some(fr),Some(dst))=(a.tracks.get(ti),a.track_frames.get(ti),out.as_mut()) else { return false };
        let time=(b.start_time+seconds.max(0.0)*if b.rate.abs()>1e-6 {b.rate} else {1.0}).clamp(0.0,a.duration.max(0.0));
        let n=a.num_frames.max(1);
        let frame=if a.duration>0.0 { (time/a.duration*(n-1) as f32).clamp(0.0,(n-1) as f32) } else {0.0};
        let lo=frame.floor() as usize; let hi=(lo+1).min(n-1); let f=frame-lo as f32;
        let lerp=|x:f32,y:f32| x+(y-x)*f;
        let value=match fr {
            DecodedTrackFrames::Quaternions(v) => {
                let (Some(x),Some(y))=(v.get(lo),v.get(hi)) else { return false };
                rotation_sample(*x,*y,f)
            },
            DecodedTrackFrames::Vectors(v) => {
                let (Some(x),Some(y))=(v.get(lo),v.get(hi)) else { return false };
                [lerp(x[0],y[0]),lerp(x[1],y[1]),lerp(x[2],y[2]),0.0]
            },
            DecodedTrackFrames::Floats(v) => {
                let (Some(x),Some(y))=(v.get(lo),v.get(hi)) else { return false };
                [lerp(*x,*y),0.0,0.0,0.0]
            }
        };
        if !value.iter().all(|x|x.is_finite()) { return false; }
        *dst=TrackSample{bone:t.bone_id,kind:t.track_type,value_type:t.raw_value_type,value};
        true
    })
}
#[cfg(test)]
mod tests {
    use super::*;
    #[test] fn shortest_arc_rotation() {
        let q=rotation_sample([0.,0.,0.,1.],[0.,0.,0.,-1.],0.5);
        assert!((q[3]-1.).abs()<1e-5);
        let q=rotation_sample([0.,0.,0.,1.],[0.,0.,1.,0.],0.5);
        assert!((q[2]-0.7071068).abs()<1e-5);
    }
    #[test] fn decodes_synthetic_clip_and_samples_rotation() {
        let mut b=vec![0u8;0x380];
        fn u16v(b:&mut [u8],p:usize,v:u16){b[p..p+2].copy_from_slice(&v.to_le_bytes());}
        fn u32v(b:&mut [u8],p:usize,v:u32){b[p..p+4].copy_from_slice(&v.to_le_bytes());}
        fn ptrv(b:&mut [u8],p:usize,v:u64){b[p..p+8].copy_from_slice(&(0x50000000u64+v).to_le_bytes());}
        ptrv(&mut b,0x38,0x90); b[0x90..0x94].copy_from_slice(b"test");
        ptrv(&mut b,0x48,0xa0); u16v(&mut b,0x50,1);
        ptrv(&mut b,0xa0,0xb0); ptrv(&mut b,0xb8,0xc8);
        ptrv(&mut b,0xc8+0x28,0x90); ptrv(&mut b,0xc8+0x68,0x150);
        u32v(&mut b,0xc8+0x78,1f32.to_bits());
        ptrv(&mut b,0x150,0x160); u16v(&mut b,0x158,1);
        ptrv(&mut b,0x160,0x1a0); u32v(&mut b,0x188,1f32.to_bits()); u32v(&mut b,0x190,1f32.to_bits());
        ptrv(&mut b,0x70,0x360); u16v(&mut b,0x78,1);
        // The dictionary pointer array must not overlap the animation header.
        ptrv(&mut b,0x70,0x360); ptrv(&mut b,0x360,0x210);
        ptrv(&mut b,0x210+0x48,0x280); u16v(&mut b,0x210+0x50,1);
        ptrv(&mut b,0x280,0x290); ptrv(&mut b,0x298,0x1a0);
        u16v(&mut b,0x1a0+0x24,2); u32v(&mut b,0x1a0+0x28,1f32.to_bits());
        ptrv(&mut b,0x1a0+0x50,0x2b0); u16v(&mut b,0x1a0+0x58,1);
        ptrv(&mut b,0x1a0+0x60,0x2c0); u16v(&mut b,0x1a0+0x68,1);
        ptrv(&mut b,0x2b0,0x300); u32v(&mut b,0x2c0,123);
        u32v(&mut b,0x2c4,0x98e1750c); u32v(&mut b,0x2c8,0);
        u32v(&mut b,0x30c,12); u32v(&mut b,0x310,74);
        u16v(&mut b,0x316,2); b[0x31e]=11;
        u32v(&mut b,0x328,0.5f32.to_bits());
        u16v(&mut b,0x32c,1); // class 0 count
        u16v(&mut b,0x342,0); // slot index
        unsafe {
            let d=vw_anim_open(b.as_ptr(),b.len()); assert!(!d.is_null());
            assert_eq!(vw_anim_count(d),1);
            let mut name=[0u8;32]; let mut dur=0.; let mut sample=TrackSample::default();
            assert_eq!(vw_anim_clip(d,0,name.as_mut_ptr(),name.len(),&mut dur),1);
            assert!(vw_anim_sample(d,0,0,0.5,&mut sample));
            assert_eq!(sample.bone,123); assert!((sample.value[2]-0.5).abs()<1e-5);
            vw_anim_close(d);
        }
    }    #[test] fn rejects_invalid_input() {
        unsafe { assert!(vw_anim_open(ptr::null(),0).is_null());
            let b=[0u8;256]; assert!(vw_anim_open(b.as_ptr(),b.len()).is_null()); }
    }
}
