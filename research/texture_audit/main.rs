//! Isolated synthetic comparison or optional read-only local TTPF sampling.
use vice_bcpack::{bc1, decode_chunk, encode, format::Mode};
use bcpack_gpu::ffi::{bcpack_gpu_create, bcpack_gpu_destroy, BcPackDecodeAsync, BcPackGetLastTimingMs};
use std::time::Instant;
mod verify_dds;
use windows::{core::Interface, Win32::Graphics::Dxgi::*};

fn adapter_usage() -> Option<(String,u64,u64)> {
    unsafe {
        let factory:IDXGIFactory6=CreateDXGIFactory2(DXGI_CREATE_FACTORY_FLAGS(0)).ok()?;
        for i in 0..32 {
            let adapter:IDXGIAdapter1=factory.EnumAdapterByGpuPreference(i,DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE).ok()?;
            let desc=adapter.GetDesc1().ok()?;
            if desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE.0 as u32 != 0 { continue; }
            let adapter3:IDXGIAdapter3=adapter.cast().ok()?;
            let mut info=DXGI_QUERY_VIDEO_MEMORY_INFO::default();
            adapter3.QueryVideoMemoryInfo(0,DXGI_MEMORY_SEGMENT_GROUP_LOCAL,&mut info).ok()?;
            let end=desc.Description.iter().position(|&x|x==0).unwrap_or(desc.Description.len());
            return Some((String::from_utf16_lossy(&desc.Description[..end]),info.CurrentUsage,info.Budget));
        }
        None
    }
}

#[repr(C)]
struct FileTime { low: u32, high: u32 }
#[link(name="kernel32")]
extern "system" {
    fn GetCurrentProcess() -> *mut std::ffi::c_void;
    fn GetProcessTimes(process: *mut std::ffi::c_void, creation: *mut FileTime,
        exit: *mut FileTime, kernel: *mut FileTime, user: *mut FileTime) -> i32;
}
fn cpu_seconds() -> f64 {
    unsafe {
        let mut times = [FileTime {low:0, high:0},FileTime {low:0, high:0},
            FileTime {low:0, high:0},FileTime {low:0, high:0}];
        let p=times.as_mut_ptr();
        if GetProcessTimes(GetCurrentProcess(),p,p.add(1),p.add(2),p.add(3))==0 { return 0.0; }
        let value=|t:&FileTime| ((t.high as u64)<<32) | t.low as u64;
        (value(&times[2])+value(&times[3])) as f64 / 10_000_000.0
    }
}
fn local_compare(path: &std::path::Path) -> Result<(), Box<dyn std::error::Error>> {
    let store = vice_bcpack::ttpf::Store::open(path)?;
    let window = bc1::Window::default_table();
    let quads = bc1::QuadTable::default_table();
    let ctx = unsafe { bcpack_gpu_create(16, 65536, 2 * 1024 * 1024) };
    if ctx.is_null() { return Err("GPU initialization failed".into()); }
    let mut counts = [0usize; 6];
    let mut failures = [0usize; 6];
    let mut rejected = 0;
    for chunk in &store.chunks {
        let Some(mode) = Mode::from_codec(chunk.codec) else { continue };
        let index = Mode::ALL.iter().position(|&m| m == mode).unwrap();
        if counts[index] >= 3 || chunk.vlen % mode.block_bytes() as u64 != 0
            || chunk.data_len() > 2 * 1024 * 1024 { continue; }
        let blocks = chunk.vlen as usize / mode.block_bytes();
        if blocks == 0 || blocks > 65536 { continue; }
        let stream = store.chunk_bytes(chunk.index, false)?;
        let cpu = match decode_chunk(mode, &stream, blocks, &window, &quads) {
            Ok(x) => x.blocks,
            Err(e) => { rejected += 1; println!("chunk {} CPU rejected: {}", chunk.index, e); continue; }
        };
        let format = match mode {
            Mode::Bc1 => 0, Mode::Bc3 => 2, Mode::Bc4 => 3,
            Mode::Bc5 => 4, Mode::Bc7 => 5, Mode::Bc6h => 6,
        };
        let mut gpu = vec![0u8; cpu.len()];
        let mut fence = 0;
        let start = Instant::now();
        let rc = unsafe { BcPackDecodeAsync(ctx, stream.as_ptr(), stream.len() as u32,
            blocks as u32, format, 0, 0, 0, gpu.as_mut_ptr(), gpu.len() as u32, &mut fence) };
        let ms = start.elapsed().as_secs_f64() * 1000.0;
        let diff = cpu.iter().zip(&gpu).filter(|(a,b)| a != b).count();
        counts[index] += 1;
        if rc != 0 || diff != 0 { failures[index] += 1; }
        println!("{} chunk={} blocks={} gpu_rc={} differing_bytes={} gpu_wall_ms={:.3}",
            mode.name(), chunk.index, blocks, rc, diff, ms);
        if counts.iter().all(|&n| n >= 3) { break; }
    }
    unsafe { bcpack_gpu_destroy(ctx); }
    for (i, mode) in Mode::ALL.iter().enumerate() {
        println!("local {} tested={} mismatched_or_gpu_error={}", mode.name(), counts[i], failures[i]);
    }
    println!("CPU rejected chunks={}", rejected);
    if failures.iter().any(|&n| n != 0) { return Err("local comparison mismatch".into()); }
    Ok(())
}
fn main() {
    let args:Vec<_>=std::env::args_os().collect();
    if args.get(1).is_some_and(|x| x=="--verify-dds") && args.len()==5 {
        let index=args[3].to_string_lossy().parse::<usize>().expect("texture index");
        if let Err(e)=verify_dds::verify(std::path::Path::new(&args[2]),index,std::path::Path::new(&args[4])) {
            eprintln!("{e}"); std::process::exit(1);
        }
        return;
    }
    if args.get(1).is_some_and(|x| x=="--list") && args.len()==3 {
        if let Err(e)=verify_dds::list(std::path::Path::new(&args[2])) {
            eprintln!("{e}"); std::process::exit(1);
        }
        return;
    }
    if let Some(path) = std::env::args_os().nth(1) {
        if let Err(e) = local_compare(std::path::Path::new(&path)) {
            eprintln!("{}", e); std::process::exit(1);
        }
        return;
    }
    let mut failures = 0;
    unsafe {
        let ctx = bcpack_gpu_create(16, 65536, 2 * 1024 * 1024);
        if ctx.is_null() { eprintln!("GPU initialization failed"); std::process::exit(2); }
        println!("DXGI adapter / process local usage bytes / budget bytes: {:?}",adapter_usage());
        let window = bc1::Window::default_table();
        let quads = bc1::QuadTable::default_table();
        let sdk_window = sdk_bcpack::bc1::Window::default_table();
        let sdk_quads = sdk_bcpack::bc1::QuadTable::default_table();
        for mode in Mode::ALL {
            let gpu_format = match mode {
                Mode::Bc1 => 0, Mode::Bc3 => 2, Mode::Bc4 => 3,
                Mode::Bc5 => 4, Mode::Bc7 => 5, Mode::Bc6h => 6,
            };
            let blocks = 4096;
            let mut valid = 0;
            let mut skipped = 0;
            let mut mismatched = 0;
            let mut cpu_ms = 0.0;
            let mut gpu_wall_ms = 0.0;
            let mut kernel_ms = 0.0;
            let mut sdk_reference_matches = 0;
            let cpu_start = cpu_seconds();
            let wall_start = Instant::now();
            for seed in 1..=8 {
                let (stream, _) = encode::synthetic(mode, 0x914000 + seed, blocks, 256);
                let start = Instant::now();
                let cpu = decode_chunk(mode, &stream, blocks, &window, &quads);
                cpu_ms += start.elapsed().as_secs_f64() * 1000.0;
                let cpu = match cpu { Ok(x) => x.blocks, Err(e) => {
                    println!("{} seed {} CPU rejected: {}", mode.name(), seed, e);
                    skipped += 1; continue;
                }};
                let mut gpu = vec![0u8; blocks * mode.block_bytes()];
                let mut fence = 0;
                let start = Instant::now();
                let rc = BcPackDecodeAsync(ctx, stream.as_ptr(), stream.len() as u32,
                    blocks as u32, gpu_format, 0, 0, 0, gpu.as_mut_ptr(), gpu.len() as u32, &mut fence);
                gpu_wall_ms += start.elapsed().as_secs_f64() * 1000.0;
                let mut ms = 0.0;
                if BcPackGetLastTimingMs(ctx, &mut ms) == 0 { kernel_ms += ms; }
                if rc != 0 { println!("{} seed {} GPU error {}", mode.name(), seed, rc); failures += 1; continue; }
                if cpu != gpu {
                    let n = cpu.iter().zip(&gpu).filter(|(a,b)| a != b).count();
                    println!("{} seed {}: {} differing bytes", mode.name(), seed, n);
                    if seed == 1 {
                        let at=cpu.iter().zip(&gpu).position(|(a,b)| a!=b).unwrap_or(0);
                        let block=at / mode.block_bytes() * mode.block_bytes();
                        println!("first differing block {} CPU={:02x?} GPU={:02x?}",
                            block / mode.block_bytes(), &cpu[block..block+mode.block_bytes()],
                            &gpu[block..block+mode.block_bytes()]);
                    }
                    mismatched += 1; failures += 1;
                }
                let sdk_mode = match mode {
                    Mode::Bc1 => sdk_bcpack::format::Mode::Bc1,
                    Mode::Bc3 => sdk_bcpack::format::Mode::Bc3,
                    Mode::Bc4 => sdk_bcpack::format::Mode::Bc4,
                    Mode::Bc5 => sdk_bcpack::format::Mode::Bc5,
                    Mode::Bc7 => sdk_bcpack::format::Mode::Bc7,
                    Mode::Bc6h => sdk_bcpack::format::Mode::Bc6h,
                };
                match sdk_bcpack::decode_chunk(sdk_mode, &stream, blocks, &sdk_window, &sdk_quads) {
                    Ok(reference) => {
                        if reference.blocks == gpu { sdk_reference_matches += 1; }
                        else if seed==1 {
                            let at=reference.blocks.iter().zip(&gpu).position(|(a,b)| a!=b).unwrap_or(0);
                            let block=at / mode.block_bytes() * mode.block_bytes();
                            println!("SDK CPU={:02x?} GPU={:02x?}", &reference.blocks[block..block+mode.block_bytes()], &gpu[block..block+mode.block_bytes()]);
                        }
                    },
                    Err(e) => println!("{} seed {} SDK CPU rejected: {}",mode.name(),seed,e),
                }
                valid += 1;
            }
            let elapsed=wall_start.elapsed().as_secs_f64();
            println!("{} valid={} skipped={} mismatched={} SDK_CPU_matches={} CPU_ms={:.3} GPU_wall_ms={:.3} GPU_kernel_ms={:.3} process_CPU_core_pct={:.1}",
                mode.name(), valid, skipped, mismatched, sdk_reference_matches, cpu_ms, gpu_wall_ms, kernel_ms,
                (cpu_seconds()-cpu_start)*100.0/elapsed);
            println!("DXGI local memory snapshot: {:?}",adapter_usage());
            if valid == 0 { failures += 1; }
        }
        bcpack_gpu_destroy(ctx);
    }
    if failures != 0 { std::process::exit(1); }
}
