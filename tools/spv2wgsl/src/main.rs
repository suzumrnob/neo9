// SPIR-V を WGSL に直す:  spv2wgsl 入力.spv 出力.wgsl     WGSL の点検だけ:  spv2wgsl 入力.wgsl
mod split;
use naga::valid::{Capabilities, ValidationFlags, Validator};
fn die(m: &str) -> ! { eprintln!("{m}"); std::process::exit(1) }
fn main() {
    let a: Vec<String> = std::env::args().collect();
    if a.len() < 2 { die("usage: spv2wgsl in.spv [out.wgsl]  /  spv2wgsl in.wgsl") }
    let b = std::fs::read(&a[1]).unwrap_or_else(|e| die(&format!("{}: {e}", a[1])));
    let spv = b.starts_with(&[3, 2, 0x23, 7]);
    let (mut m, src) = if spv {
        let o = naga::front::spv::Options { adjust_coordinate_space: false, ..Default::default() };
        ({ let w: Vec<u32> = b.chunks_exact(4).map(|c| u32::from_le_bytes([c[0], c[1], c[2], c[3]])).collect(); let b: Vec<u8> = split::split(&w).iter().flat_map(|x| x.to_le_bytes()).collect(); if let Ok(p) = std::env::var("SPV_OUT") { let _ = std::fs::write(p, &b); } naga::front::spv::parse_u8_slice(&b, &o) }.unwrap_or_else(|e| die(&format!("{}: {e}", a[1]))), String::new())
    } else {
        let s = String::from_utf8_lossy(&b).into_owned();
        match naga::front::wgsl::parse_str(&s) { Ok(m) => (m, s), Err(e) => die(&e.emit_to_string_with_path(&s, &a[1])) }
    };
    let i = match Validator::new(ValidationFlags::all(), Capabilities::all()).validate(&m) { Ok(i) => i, Err(e) => die(&e.emit_to_string_with_path(&src, &a[1])) };
    // 書きこまない表は「読むだけ」にする (頂点シェーダーは、書ける表を使えない)
    let mut ro = vec![];
    for (h, g) in m.global_variables.iter() { if let naga::AddressSpace::Storage { .. } = g.space { if (0..m.entry_points.len()).all(|e| !i.get_entry_point(e)[h].intersects(naga::valid::GlobalUse::WRITE | naga::valid::GlobalUse::ATOMIC)) { ro.push(h) } } }
    for h in ro { if let naga::AddressSpace::Storage { access } = &mut m.global_variables.get_mut(h).space { *access = naga::StorageAccess::LOAD } }
    if !spv && a.len() < 3 { return }
    let w = naga::back::wgsl::write_string(&m, &i, naga::back::wgsl::WriterFlags::empty()).unwrap_or_else(|e| die(&format!("{}: {e}", a[1])));
    if a.len() > 2 { std::fs::write(&a[2], w).unwrap_or_else(|e| die(&format!("{}: {e}", a[2]))) } else { print!("{w}") }
}
