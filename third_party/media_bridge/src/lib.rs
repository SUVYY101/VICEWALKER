use bink2::{AudioDecoder, Container, Decoder};
use std::{
    cell::RefCell,
    ffi::c_void,
    panic::{catch_unwind, AssertUnwindSafe},
    ptr, slice,
};
thread_local! { static ERROR:RefCell<String>=RefCell::new(String::new()); }
fn guard<T>(f: impl FnOnce() -> Result<T, String>) -> Option<T> {
    match catch_unwind(AssertUnwindSafe(f)) {
        Ok(Ok(v)) => Some(v),
        Ok(Err(e)) => {
            ERROR.with(|x| *x.borrow_mut() = e);
            None
        }
        Err(_) => {
            ERROR.with(|x| *x.borrow_mut() = "Decoder panicked on this input".into());
            None
        }
    }
}
#[repr(C)]
#[derive(Clone, Copy, Default)]
pub struct Info {
    width: u32,
    height: u32,
    frames: u32,
    fps_num: u32,
    fps_den: u32,
    tracks: u32,
    revision: u32,
}
#[repr(C)]
#[derive(Clone, Copy, Default)]
pub struct Track {
    rate: u32,
    channels: u32,
    supported: u32,
    id: u32,
}
struct Handle {
    bytes: Vec<u8>,
    header: bink2::Header,
    base: usize,
    decoder: Decoder,
    next: usize,
}
#[no_mangle]
pub unsafe extern "C" fn vw_media_error(out: *mut u8, cap: usize) {
    if out.is_null() || cap == 0 {
        return;
    }
    ERROR.with(|s| {
        let s = s.borrow();
        let n = s.len().min(cap - 1);
        ptr::copy_nonoverlapping(s.as_ptr(), out, n);
        *out.add(n) = 0;
    });
}
#[no_mangle]
pub unsafe extern "C" fn vw_media_open(
    data: *const u8,
    len: usize,
    info: *mut Info,
) -> *mut c_void {
    guard(|| {
        if data.is_null() || info.is_null() || len < 32 || len > 512 * 1024 * 1024 {
            return Err("Invalid or oversized media input".into());
        }
        let bytes = slice::from_raw_parts(data, len).to_vec();
        let c = Container::parse(&bytes).map_err(|e| e.to_string())?;
        let h = &c.header;
        if h.width == 0
            || h.height == 0
            || h.width > 4096
            || h.height > 4096
            || (h.width as u64) * (h.height as u64) > 16_777_216
            || h.fps_num == 0
            || h.fps_den == 0
            || c.num_frames() == 0
        {
            return Err("Unsupported video dimensions or timing".into());
        }
        let dec = Decoder::new(h).map_err(|e| e.to_string())?;
        *info = Info {
            width: h.width,
            height: h.height,
            frames: c.num_frames() as u32,
            fps_num: h.fps_num,
            fps_den: h.fps_den,
            tracks: h.audio_tracks.len() as u32,
            revision: h.revision as u32,
        };
        let header = c.header.clone();
        let base = c.base_offset;
        Ok(Box::into_raw(Box::new(Handle {
            bytes,
            header,
            base,
            decoder: dec,
            next: 0,
        })) as *mut c_void)
    })
    .unwrap_or(ptr::null_mut())
}
#[no_mangle]
pub unsafe extern "C" fn vw_media_close(p: *mut c_void) {
    if !p.is_null() {
        drop(Box::from_raw(p as *mut Handle));
    }
}
#[no_mangle]
pub unsafe extern "C" fn vw_media_track(p: *mut c_void, index: u32, out: *mut Track) -> bool {
    guard(|| {
        let h = (p as *mut Handle).as_ref().ok_or("Invalid handle")?;
        let t = h
            .header
            .audio_tracks
            .get(index as usize)
            .ok_or("Invalid track")?;
        *out.as_mut().ok_or("Invalid output")? = Track {
            rate: t.sample_rate as u32,
            channels: if t.is_stereo() { 2 } else { 1 },
            supported: AudioDecoder::new(t, h.header.revision).is_ok() as u32,
            id: t.id,
        };
        Ok(())
    })
    .is_some()
}
fn rgba(y: u8, u: u8, v: u8) -> [u8; 3] {
    // BT.601 limited-range Y'CbCr. Bink metadata does not specify a matrix here.
    let c = (y as i32 - 16).max(0);
    let d = u as i32 - 128;
    let e = v as i32 - 128;
    let clip = |n: i32| ((n + 128) >> 8).clamp(0, 255) as u8;
    [
        clip(298 * c + 409 * e),
        clip(298 * c - 100 * d - 208 * e),
        clip(298 * c + 516 * d),
    ]
}
#[no_mangle]
pub unsafe extern "C" fn vw_media_frame(
    p: *mut c_void,
    index: u32,
    out: *mut u8,
    cap: usize,
) -> bool {
    guard(|| {
        let h = (p as *mut Handle).as_mut().ok_or("Invalid handle")?;
        let target = index as usize;
        if target >= h.header.frames.len() || out.is_null() {
            return Err("Frame out of range".into());
        }
        let need = (h.header.width as usize) * (h.header.height as usize) * 4;
        if cap < need {
            return Err("Frame buffer too small".into());
        }
        if target != h.next {
            let start = (0..=target)
                .rev()
                .find(|&i| h.header.frames[i].keyframe)
                .ok_or("No preceding keyframe")?;
            h.decoder = Decoder::new(&h.header).map_err(|e| e.to_string())?;
            h.next = start;
        }
        while h.next <= target {
            let entry = h.header.frames[h.next];
            let start = h
                .base
                .checked_add(entry.offset as usize)
                .ok_or("Frame offset overflow")?;
            let end = start
                .checked_add(entry.size as usize)
                .ok_or("Frame size overflow")?;
            let bytes = h.bytes.get(start..end).ok_or("Truncated frame")?;
            let pkt =
                bink2::container::split_frame(bytes, h.header.audio_tracks.len(), entry.keyframe)
                    .map_err(|e| e.to_string())?;
            let frame = h
                .decoder
                .decode(pkt.video, pkt.keyframe)
                .map_err(|e| e.to_string())?;
            h.next += 1;
            if h.next == target + 1 {
                let dst = slice::from_raw_parts_mut(out, need);
                let cw = frame.chroma_width();
                for y in 0..frame.height {
                    for x in 0..frame.width {
                        let i = y * frame.width + x;
                        let ci = (y / 2) * cw + x / 2;
                        let rgb = rgba(frame.y[i], frame.u[ci], frame.v[ci]);
                        dst[i * 4..i * 4 + 4].copy_from_slice(&[
                            rgb[0],
                            rgb[1],
                            rgb[2],
                            frame.alpha.as_ref().map_or(255, |a| a[i]),
                        ]);
                    }
                }
            }
        }
        Ok(())
    })
    .is_some()
}
struct Pcm {
    samples: Vec<i16>,
    rate: u32,
    channels: u32,
}
#[no_mangle]
pub unsafe extern "C" fn vw_media_audio(
    p: *mut c_void,
    index: u32,
    rate: *mut u32,
    channels: *mut u32,
) -> *mut c_void {
    guard(|| {
        let h = (p as *mut Handle).as_ref().ok_or("Invalid handle")?;
        let c = Container::parse(&h.bytes).map_err(|e| e.to_string())?;
        let t = c
            .header
            .audio_tracks
            .get(index as usize)
            .ok_or("Invalid audio track")?;
        let mut dec = AudioDecoder::new(t, c.header.revision).map_err(|e| e.to_string())?;
        let mut samples = Vec::new();
        for i in 0..c.num_frames() {
            let pkt = c.frame(i).map_err(|e| e.to_string())?;
            if t.max_decoded_size > 16 * 1024 * 1024 || samples.len() > 128 * 1024 * 1024 {
                return Err("Decoded audio exceeds the 256 MiB preview limit".into());
            }
            dec.decode(pkt.audio[index as usize], &mut samples)
                .map_err(|e| e.to_string())?;
        }
        *rate.as_mut().ok_or("Invalid rate output")? = dec.sample_rate();
        *channels.as_mut().ok_or("Invalid channel output")? = dec.channels() as u32;
        Ok(Box::into_raw(Box::new(Pcm {
            samples,
            rate: dec.sample_rate(),
            channels: dec.channels() as u32,
        })) as *mut c_void)
    })
    .unwrap_or(ptr::null_mut())
}
#[no_mangle]
pub unsafe extern "C" fn vw_media_pcm(p: *const c_void, len: *mut usize) -> *const i16 {
    if p.is_null() || len.is_null() {
        return ptr::null();
    }
    let pcm = &*(p as *const Pcm);
    let _ = (pcm.rate, pcm.channels);
    *len = pcm.samples.len();
    pcm.samples.as_ptr()
}
#[no_mangle]
pub unsafe extern "C" fn vw_media_pcm_close(p: *mut c_void) {
    if !p.is_null() {
        drop(Box::from_raw(p as *mut Pcm));
    }
}
#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    fn color_endpoints() {
        assert_eq!(rgba(16, 128, 128), [0, 0, 0]);
        assert_eq!(rgba(235, 128, 128), [255, 255, 255]);
    }
    #[test]
    fn rejects_bad_input() {
        unsafe {
            let mut i = Info::default();
            assert!(vw_media_open(ptr::null(), 0, &mut i).is_null());
        }
    }
}

#[cfg(test)]
mod playback_tests {
    use super::*;
    fn fixture() -> Vec<u8> {
        let bits = b"11001010";
        let mut frame = vec![0u8; 4];
        for (i, b) in bits.iter().enumerate() {
            if i % 8 == 0 {
                frame.push(0);
            }
            if *b == b'1' {
                *frame.last_mut().unwrap() |= 1 << (i % 8);
            }
        }
        frame.resize((frame.len() + 17) & !1, 0);
        let count = 3usize;
        let start = 44 + 4 * count;
        let total = start + count * frame.len();
        let mut data = b"KB2g".to_vec();
        for n in [(total - 8) as u32, count as u32, 8, 0, 32, 32, 30, 1, 0, 0] {
            data.extend(n.to_le_bytes());
        }
        for i in 0..count {
            data.extend(((start + i * frame.len()) as u32 | 1).to_le_bytes());
        }
        for _ in 0..count {
            data.extend(&frame);
        }
        data
    }
    #[test]
    fn decode_seek_repeat_and_truncate() {
        unsafe {
            let bytes = fixture();
            let mut info = Info::default();
            let p = vw_media_open(bytes.as_ptr(), bytes.len(), &mut info);
            assert!(!p.is_null());
            let mut rgba = vec![0; 32 * 32 * 4];
            for i in [0, 1, 2, 0, 2, 1, 0] {
                assert!(
                    vw_media_frame(p, i, rgba.as_mut_ptr(), rgba.len()),
                    "frame {i}: {}",
                    ERROR.with(|e| e.borrow().clone())
                );
            }
            assert!(!vw_media_frame(p, 3, rgba.as_mut_ptr(), rgba.len()));
            assert!(!vw_media_frame(p, 0, rgba.as_mut_ptr(), 1));
            vw_media_close(p);
            let p = vw_media_open(bytes.as_ptr(), bytes.len() - 2, &mut info);
            if !p.is_null() {
                assert!(!vw_media_frame(p, 2, rgba.as_mut_ptr(), rgba.len()));
                vw_media_close(p);
            }
        }
    }
}
