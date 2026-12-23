// SPIR-V の「絵とサンプラーが 1 つになった変数」を 2 つに分ける。WebGPU (WGSL) には、分かれたものしかない。
// 絵は元の番号 (binding) のまま、サンプラーは +100 の番号にする。関数の引数になっているものも分ける
use std::collections::HashMap;
const OFF: u32 = 100;
pub fn split(w: &[u32]) -> Vec<u32> {
    let mut ins: Vec<Vec<u32>> = vec![]; let mut i = 5;
    while i < w.len() { let n = (w[i] >> 16) as usize; if n == 0 || i + n > w.len() { return w.to_vec() } ins.push(w[i..i + n].to_vec()); i += n }
    let op = |v: &Vec<u32>| v[0] & 0xffff;
    let mut bound = w[3];
    let mut si: HashMap<u32, u32> = HashMap::new();                 // OpTypeSampledImage → 絵の型
    let mut ptr: HashMap<u32, (u32, u32)> = HashMap::new();         // それを指すポインターの型 → (絵へのポインター, SampledImage)
    for v in &ins { match op(v) { 27 => { si.insert(v[1], v[2]); } 32 if v[2] == 0 && si.contains_key(&v[3]) => { ptr.insert(v[1], (0, v[3])); } _ => {} } }
    if ptr.is_empty() { return w.to_vec() }
    let mut id = || { bound += 1; bound - 1 };
    let (sampler, psampler) = (id(), id());
    let mut second: HashMap<u32, u32> = HashMap::new();             // 変数や引数 → 足したサンプラー
    let mut ftypes: HashMap<u32, Vec<bool>> = HashMap::new();
    for v in &ins { match op(v) { 59 | 55 if ptr.contains_key(&v[1]) => { second.insert(v[2], id()); } 33 => { ftypes.insert(v[1], v[3..].iter().map(|t| ptr.contains_key(t)).collect()); } _ => {} } }
    let enc = |o: u32, a: &[u32]| { let mut r = vec![((a.len() as u32 + 1) << 16) | o]; r.extend(a); r };
    let mut out: Vec<Vec<u32>> = vec![]; let mut had = false; let mut ptrs: Vec<u32> = vec![];
    for v in &ins { if op(v) == 26 { had = true } }
    let mut done = false;
    for v in ins { match op(&v) {
        15 => { let mut r = v.clone(); for x in &v[3..] { if let Some(s) = second.get(x) { r.push(*s) } } r[0] = ((r.len() as u32) << 16) | 15; out.push(r) }
        71 if second.contains_key(&v[1]) => { let s = second[&v[1]]; let mut r = v.clone(); r[1] = s; if v[2] == 33 { r[3] += OFF } out.push(v); out.push(r) }
        5 if second.contains_key(&v[1]) => out.push(v),
        27 => { out.push(v); if !done { done = true; out.push(enc(26, &[sampler])); out.push(enc(32, &[psampler, 0, sampler])) } }
        32 if ptr.contains_key(&v[1]) => { ptrs.push(v[1]); out.push(enc(32, &[v[1], 0, si[&v[3]]])) }    // 元の型の番号を、絵へのポインターに使い回す
        33 => { let mut a = vec![v[1], v[2]]; for t in &v[3..] { a.push(*t); if ptr.contains_key(t) { a.push(psampler) } } out.push(enc(33, &a)) }
        59 if second.contains_key(&v[2]) => { let s = second[&v[2]]; out.push(v); out.push(enc(59, &[psampler, s, 0])) }
        55 if second.contains_key(&v[2]) => { let s = second[&v[2]]; out.push(v); out.push(enc(55, &[psampler, s])) }
        57 => { let mut a = v[1..4].to_vec(); for x in &v[4..] { a.push(*x); if let Some(s) = second.get(x) { a.push(*s) } } out.push(enc(57, &a)) }
        61 if second.contains_key(&v[3]) => { let (a, b) = (id(), id()); out.push(enc(61, &[si[&v[1]], a, v[3]])); out.push(enc(61, &[sampler, b, second[&v[3]]])); out.push(enc(86, &[v[1], v[2], a, b])) }
        _ => out.push(v) } }
    let _ = (had, ftypes);
    let mut r = w[..5].to_vec(); r[3] = bound; for v in out { r.extend(v) } r
}
