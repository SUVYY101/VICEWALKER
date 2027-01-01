use std::{env, fs};
fn packet(bright: bool) -> Vec<u8> {
    let bits = if bright {
        let mut b = String::from("1");
        b.push_str("10");
        b.push_str("1111110010");
        for _ in 1..16 {
            b.push('0');
        }
        b.push_str("1010");
        b
    } else {
        String::from("11001010")
    };
    let mut out = vec![0u8; 4];
    for (i, b) in bits.bytes().enumerate() {
        if i % 8 == 0 {
            out.push(0);
        }
        if b == b'1' {
            *out.last_mut().unwrap() |= 1 << (i % 8);
        }
    }
    out.resize((out.len() + 17) & !1, 0);
    out
}
fn main() {
    let path = env::args().nth(1).expect("output path");
    let frames: Vec<_> = (0..120).map(|i| packet(i % 60 >= 30)).collect();
    let header = 44 + 4 * frames.len();
    let total = header + frames.iter().map(Vec::len).sum::<usize>();
    let mut out = b"KB2g".to_vec();
    for n in [
        (total - 8) as u32,
        frames.len() as u32,
        32,
        0,
        32,
        32,
        30,
        1,
        0,
        0,
    ] {
        out.extend(n.to_le_bytes());
    }
    let mut offset = header;
    for f in &frames {
        out.extend(((offset as u32) | 1).to_le_bytes());
        offset += f.len();
    }
    for f in frames {
        out.extend(f);
    }
    fs::write(path, out).unwrap();
}
