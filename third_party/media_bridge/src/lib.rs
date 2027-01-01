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
fn playback_decoder(header: &bink2::Header) -> Result<Decoder, String> {
    let mut decoder = Decoder::new(header).map_err(|e| e.to_string())?;
    // Slice workers are scoped per frame. Bound thread creation on machines
    // with many logical CPUs to reduce scheduling spikes during playback.
    decoder.set_options(bink2::DecoderOptions {
        threads: 4,
        ..Default::default()
    });
    Ok(decoder)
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
        let dec = playback_decoder(h)?;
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
        // Forward requests may skip presentation frames. Reconstruct them from
        // the current reference instead of repeatedly decoding from a keyframe.
        let nearer_keyframe = target > h.next
            && (h.next..=target).rev().any(|i| h.header.frames[i].keyframe);
        if target < h.next || nearer_keyframe {
            let start = (0..=target)
                .rev()
                .find(|&i| h.header.frames[i].keyframe)
                .ok_or("No preceding keyframe")?;
            h.decoder = playback_decoder(&h.header)?;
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
            assert!(!p.is_null(), "{}", ERROR.with(|e|e.borrow().clone()));
            let mut rgba = vec![0; 32 * 32 * 4];
            let mut sequential = vec![0; rgba.len()];
            for i in 0..=2 {
                assert!(vw_media_frame(p, i, sequential.as_mut_ptr(), sequential.len()));
            }
            assert!(vw_media_frame(p, 0, rgba.as_mut_ptr(), rgba.len()));
            assert!(vw_media_frame(p, 2, rgba.as_mut_ptr(), rgba.len()));
            assert_eq!(rgba, sequential, "forward skips must preserve frame reconstruction");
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

/// Decode length-prefixed Opus packets in 2 KiB AWC blocks. No archive decryption is performed.
#[no_mangle]
pub unsafe extern "C" fn vw_media_opus(data: *const u8, len: usize, samples: u32, rate: *mut u32, channels: *mut u32) -> *mut c_void {
    guard(|| {
        if data.is_null() || rate.is_null() || channels.is_null() || len > 256*1024*1024 || samples == 0 || samples > 128*1024*1024 {
            return Err("Invalid Opus bank input".into());
        }
        let bytes=slice::from_raw_parts(data,len);
        let mut packets=Vec::new();
        for block in bytes.chunks(2048) {
            let mut pos=0;
            while pos+2<=block.len() {
                let n=u16::from_le_bytes([block[pos],block[pos+1]]) as usize;
                pos+=2;
                if n==0 {break}
                if n>block.len()-pos {return Err("Truncated Opus packet".into())}
                packets.push(&block[pos..pos+n]);pos+=n;
            }
        }
        if packets.is_empty() {return Err("No Opus packets".into())}
        let ch=if packets.iter().any(|p| p[0]&4!=0) {2} else {1};
        if samples as usize % ch != 0 {return Err("Invalid Opus sample count".into())}
        let mut decoder=rusty_opus::OpusDecoder::new(48000,ch).map_err(|e|e.to_string())?;
        let mut tmp=vec![0.0f32;5760*ch];
        let mut pcm=Vec::<i16>::new();
        let target=samples as usize;
        for packet in packets {
            let n=decoder.decode(packet,5760,&mut tmp).map_err(|e|format!("Opus packet: {e}"))?;
            pcm.extend(tmp[..n*ch].iter().map(|v| (v*32768.0).round().clamp(-32768.0,32767.0) as i16));
            if pcm.len()>target+5760*ch+312*ch {break}
        }
        if pcm.len()<target {return Err("Opus stream shorter than declared sample count".into())}
        let skip=if pcm.len()>=target+312*ch {312*ch} else {0};
        pcm.copy_within(skip..skip+target,0);pcm.truncate(target);
        *rate=48000;*channels=ch as u32;
        Ok(Box::into_raw(Box::new(Pcm{samples:pcm,rate:48000,channels:ch as u32})) as *mut c_void)
    }).unwrap_or(ptr::null_mut())
}

#[cfg(test)]
mod opus_tests {
    use super::*;
    #[test]
    fn original_mono_stereo_packets() {
        for ch in [1usize,2] {
            let mut enc=rusty_opus::OpusEncoder::new(48000,ch,rusty_opus::Application::Audio).unwrap();
            enc.bitrate_bps=128000;
            let mut bank=Vec::new();
            for _ in 0..4 {
                let mut packet=[0u8;1500];
                let signal:Vec<f32>=(0..960*ch).map(|i| {let f=if ch==2 && i%2==1 {710.0} else {330.0}; 0.25*(2.0*std::f32::consts::PI*f*(i/ch) as f32/48000.0).sin()}).collect();
                let n=enc.encode(&signal,960,&mut packet).unwrap();
                bank.extend((n as u16).to_le_bytes());bank.extend(&packet[..n]);bank.resize((bank.len()+2047)/2048*2048,0);
            }
            unsafe {
                let (mut rate,mut channels)=(0,0);
                let p=vw_media_opus(bank.as_ptr(),bank.len(),(960*3*ch) as u32,&mut rate,&mut channels);
                assert!(!p.is_null(), "{}", ERROR.with(|e|e.borrow().clone()));
                assert_eq!(rate,48000);
                // An encoder may choose mono coding for identical stereo inputs.
                assert_eq!(channels,ch as u32);
                vw_media_pcm_close(p);
                let bad=[255u8,255,1];
                assert!(vw_media_opus(bad.as_ptr(),bad.len(),960,&mut rate,&mut channels).is_null());
            }
        }
    }
}
