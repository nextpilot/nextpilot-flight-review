//! 数据集二进制缓存：只接收不透明路径与源文件指纹，不认 loader / 选项。
//! 缓存 key 与失效策略仍在 app；这里只负责“把 Dataset 原子写盘、校验后读回”。

use std::fs::{self, File};
use std::io::{BufReader, BufWriter, Read, Write};
use std::path::{Path, PathBuf};

// v2: 缓存指纹由 (size, mtime) 改为内容 SHA256 字符串；旧 v1 缓存按版本失效重建。
const VERSION: u32 = 2;
const PARAMS_MAGIC: u32 = 0x5053_5031; // PSP1
const MAX_CHANNELS: u32 = 65_536;

fn write_u32(w: &mut impl Write, v: u32) -> Result<(), String> {
    w.write_all(&v.to_le_bytes()).map_err(|e| e.to_string())
}

fn write_i64(w: &mut impl Write, v: i64) -> Result<(), String> {
    w.write_all(&v.to_le_bytes()).map_err(|e| e.to_string())
}

fn read_u32(r: &mut impl Read) -> Result<u32, String> {
    let mut b = [0u8; 4];
    r.read_exact(&mut b).map_err(|e| e.to_string())?;
    Ok(u32::from_le_bytes(b))
}

fn read_i64(r: &mut impl Read) -> Result<i64, String> {
    let mut b = [0u8; 8];
    r.read_exact(&mut b).map_err(|e| e.to_string())?;
    Ok(i64::from_le_bytes(b))
}

fn read_f64s(r: &mut impl Read, n: usize) -> Result<Vec<f64>, String> {
    let mut out = Vec::with_capacity(n);
    for _ in 0..n {
        let mut b = [0u8; 8];
        r.read_exact(&mut b).map_err(|e| e.to_string())?;
        out.push(f64::from_le_bytes(b));
    }
    Ok(out)
}

// 内容指纹字段：长度前缀 + UTF-8 字节。指纹是 64 位 hex 字符串，
// 这里按通用字符串编码，避免把 hex 长度写死进缓存格式。
fn write_fingerprint(w: &mut impl Write, sha256: &str) -> Result<(), String> {
    let bytes = sha256.as_bytes();
    if bytes.len() > u32::MAX as usize {
        return Err("指纹过长".into());
    }
    write_u32(w, bytes.len() as u32)?;
    w.write_all(bytes).map_err(|e| e.to_string())
}

fn read_fingerprint(r: &mut impl Read) -> Result<String, String> {
    let len = read_u32(r)? as usize;
    // 指纹是 SHA256 hex（64 字节）；上限放宽到 128 以便将来换算法，超出即视为损坏。
    if len > 128 {
        return Err("指纹长度异常".into());
    }
    String::from_utf8(read_bytes(r, len)?).map_err(|e| e.to_string())
}

fn temp_path(path: &Path) -> PathBuf {
    let mut tmp = path.as_os_str().to_owned();
    tmp.push(format!(".tmp-{}", std::process::id()));
    PathBuf::from(tmp)
}

/// 参数 JSON 缓存：与数据集缓存同一套内容指纹/原子写，避免 app 再维护 QDataStream。
pub fn save_params(path: &Path, json: &str, source_sha256: &str) -> Result<(), String> {
    if json.len() > 4 * 1024 * 1024 {
        return Err("参数 JSON 超过 4 MiB".into());
    }
    if source_sha256.is_empty() {
        return Err("参数缓存缺少内容指纹".into());
    }
    let tmp = temp_path(path);
    {
        let f = File::create(&tmp).map_err(|e| e.to_string())?;
        let mut w = BufWriter::new(f);
        write_u32(&mut w, PARAMS_MAGIC)?;
        write_u32(&mut w, VERSION)?;
        write_fingerprint(&mut w, source_sha256)?;
        write_u32(&mut w, json.len() as u32)?;
        w.write_all(json.as_bytes()).map_err(|e| e.to_string())?;
        w.flush().map_err(|e| e.to_string())?;
    }
    fs::rename(&tmp, path).map_err(|e| {
        let _ = fs::remove_file(&tmp);
        e.to_string()
    })
}

pub fn load_params(path: &Path, expected_sha256: &str) -> Result<Option<String>, String> {
    if !path.is_file() {
        return Ok(None);
    }
    let f = File::open(path).map_err(|e| e.to_string())?;
    let mut r = BufReader::new(f);
    if read_u32(&mut r)? != PARAMS_MAGIC || read_u32(&mut r)? != VERSION {
        return Ok(None);
    }
    if read_fingerprint(&mut r)? != expected_sha256 {
        return Ok(None);
    }
    let len = read_u32(&mut r)? as usize;
    if len == 0 || len > 4 * 1024 * 1024 {
        return Ok(None);
    }
    let mut buf = vec![0u8; len];
    r.read_exact(&mut buf).map_err(|e| e.to_string())?;
    Ok(Some(String::from_utf8_lossy(&buf).into_owned()))
}

// ===== PSC2：typed Table/Column 缓存 =====

use ps_ndf::typed::{Column, ColumnData, Dataset as TypedDataset, MatRef, NullBits, ValueType};

const TYPED_MAGIC: u32 = 0x5053_4332; // PSC2
// v3: 时间轴由微秒改为纳秒；旧 v2 缓存时间戳单位不符，load 时按版本号失效重建。
// v4: 缓存指纹由 (size, mtime) 改为内容 SHA256；旧 v3 缓存按版本失效重建。
const TYPED_VERSION: u32 = 4;
const MAX_COLUMNS: u32 = 4096;

fn write_u64(w: &mut impl Write, v: u64) -> Result<(), String> {
    w.write_all(&v.to_le_bytes()).map_err(|e| e.to_string())
}

fn read_u64(r: &mut impl Read) -> Result<u64, String> {
    let mut b = [0u8; 8];
    r.read_exact(&mut b).map_err(|e| e.to_string())?;
    Ok(u64::from_le_bytes(b))
}

fn read_bytes(r: &mut impl Read, n: usize) -> Result<Vec<u8>, String> {
    let mut out = vec![0u8; n];
    r.read_exact(&mut out).map_err(|e| e.to_string())?;
    Ok(out)
}

fn type_code(t: ValueType) -> u32 {
    match t {
        ValueType::F64 => 0, ValueType::F32 => 1, ValueType::I64 => 2, ValueType::U64 => 3,
        ValueType::I32 => 4, ValueType::U32 => 5, ValueType::I16 => 6, ValueType::U16 => 7,
        ValueType::I8 => 8, ValueType::U8 => 9, ValueType::Bool => 10, ValueType::Text => 11,
        // Object 列的句柄是运行时句柄，不可持久化（save 入口已拒绝含对象列的数据集）。
        ValueType::Object => 12,
    }
}

fn code_type(c: u32) -> Option<ValueType> {
    Some(match c {
        0 => ValueType::F64, 1 => ValueType::F32, 2 => ValueType::I64, 3 => ValueType::U64,
        4 => ValueType::I32, 5 => ValueType::U32, 6 => ValueType::I16, 7 => ValueType::U16,
        8 => ValueType::I8, 9 => ValueType::U8, 10 => ValueType::Bool, 11 => ValueType::Text,
        12 => ValueType::Object,
        _ => return None,
    })
}

fn write_column(w: &mut impl Write, col: &Column) -> Result<(), String> {
    let name = col.name.as_bytes();
    let unit = col.unit.as_bytes();
    write_u32(w, name.len() as u32)?;
    write_u32(w, unit.len() as u32)?;
    write_u32(w, type_code(col.value_type()))?;
    write_u32(w, col.len() as u32)?;
    w.write_all(name).map_err(|e| e.to_string())?;
    w.write_all(unit).map_err(|e| e.to_string())?;
    // 压缩列解码后按原生类型落盘，缓存格式与版本不变。
    let decoded = match &col.data {
        ColumnData::Encoded { .. } => Some(col.data.decode()?),
        _ => None,
    };
    let data = decoded.as_ref().unwrap_or(&col.data);
    match data {
        ColumnData::F64(v) => for x in v { w.write_all(&x.to_le_bytes()).map_err(|e| e.to_string())?; },
        ColumnData::F32(v) => for x in v { w.write_all(&x.to_le_bytes()).map_err(|e| e.to_string())?; },
        ColumnData::I64(v) => for x in v { w.write_all(&x.to_le_bytes()).map_err(|e| e.to_string())?; },
        ColumnData::U64(v) => for x in v { w.write_all(&x.to_le_bytes()).map_err(|e| e.to_string())?; },
        ColumnData::I32(v) => for x in v { w.write_all(&x.to_le_bytes()).map_err(|e| e.to_string())?; },
        ColumnData::U32(v) => for x in v { w.write_all(&x.to_le_bytes()).map_err(|e| e.to_string())?; },
        ColumnData::I16(v) => for x in v { w.write_all(&x.to_le_bytes()).map_err(|e| e.to_string())?; },
        ColumnData::U16(v) => for x in v { w.write_all(&x.to_le_bytes()).map_err(|e| e.to_string())?; },
        ColumnData::I8(v) => for x in v { w.write_all(&x.to_le_bytes()).map_err(|e| e.to_string())?; },
        ColumnData::U8(v) => for x in v { w.write_all(&x.to_le_bytes()).map_err(|e| e.to_string())?; },
        ColumnData::Bool(v) => for x in v { w.write_all(if *x { &[1u8] } else { &[0u8] }).map_err(|e| e.to_string())?; },
        ColumnData::Text(v) => for x in v {
            let bytes = x.as_bytes();
            write_u32(w, bytes.len() as u32)?;
            w.write_all(bytes).map_err(|e| e.to_string())?;
        },
        // 运行时句柄不可持久化；save_typed_dataset 入口已拦截，这里仅防御性拒绝。
        ColumnData::Object(_) => return Err("对象列不可写入缓存（句柄为运行时值）".into()),
        // 上方已解码；若仍见到编码列说明解码未生效，明确拒绝而非静默写错字节。
        ColumnData::Encoded { .. } => return Err("编码列须先解码再写入缓存".into()),
    }
    let bits = col.len().div_ceil(8);
    w.write_all(&col.nulls.raw()[..bits]).map_err(|e| e.to_string())
}

fn read_column(r: &mut impl Read) -> Result<Column, String> {
    let name_len = read_u32(r)? as usize;
    let unit_len = read_u32(r)? as usize;
    let vt = code_type(read_u32(r)?).ok_or("未知列类型")?;
    let n = read_u32(r)? as usize;
    let name = String::from_utf8(read_bytes(r, name_len)?).map_err(|e| e.to_string())?;
    let unit = String::from_utf8(read_bytes(r, unit_len)?).map_err(|e| e.to_string())?;
    let data = match vt {
        ValueType::F64 => ColumnData::F64(read_f64s(r, n)?),
        ValueType::F32 => { let mut v = Vec::with_capacity(n); for _ in 0..n { let mut b=[0u8;4]; r.read_exact(&mut b).map_err(|e| e.to_string())?; v.push(f32::from_le_bytes(b)); } ColumnData::F32(v) }
        ValueType::I64 => { let mut v = Vec::with_capacity(n); for _ in 0..n { v.push(read_i64(r)?); } ColumnData::I64(v) }
        ValueType::U64 => { let mut v = Vec::with_capacity(n); for _ in 0..n { v.push(read_u64(r)?); } ColumnData::U64(v) }
        ValueType::I32 => { let mut v = Vec::with_capacity(n); for _ in 0..n { let mut b=[0u8;4]; r.read_exact(&mut b).map_err(|e| e.to_string())?; v.push(i32::from_le_bytes(b)); } ColumnData::I32(v) }
        ValueType::U32 => { let mut v = Vec::with_capacity(n); for _ in 0..n { let mut b=[0u8;4]; r.read_exact(&mut b).map_err(|e| e.to_string())?; v.push(u32::from_le_bytes(b)); } ColumnData::U32(v) }
        ValueType::I16 => { let mut v = Vec::with_capacity(n); for _ in 0..n { let mut b=[0u8;2]; r.read_exact(&mut b).map_err(|e| e.to_string())?; v.push(i16::from_le_bytes(b)); } ColumnData::I16(v) }
        ValueType::U16 => { let mut v = Vec::with_capacity(n); for _ in 0..n { let mut b=[0u8;2]; r.read_exact(&mut b).map_err(|e| e.to_string())?; v.push(u16::from_le_bytes(b)); } ColumnData::U16(v) }
        ValueType::I8 => { let mut v = Vec::with_capacity(n); for _ in 0..n { let mut b=[0u8;1]; r.read_exact(&mut b).map_err(|e| e.to_string())?; v.push(i8::from_le_bytes(b)); } ColumnData::I8(v) }
        ValueType::U8 => ColumnData::U8(read_bytes(r, n)?),
        ValueType::Bool => { let b = read_bytes(r, n)?; ColumnData::Bool(b.into_iter().map(|x| x != 0).collect()) }
        ValueType::Text => { let mut v = Vec::with_capacity(n); for _ in 0..n { let len = read_u32(r)? as usize; v.push(String::from_utf8(read_bytes(r, len)?).map_err(|e| e.to_string())?); } ColumnData::Text(v) }
        // 合法缓存不含对象列（save 已拒绝）；读到 12 说明缓存损坏/版本不符，明确报错。
        ValueType::Object => return Err("缓存中不应存在对象列".into()),
    };
    let bits = read_bytes(r, n.div_ceil(8))?;
    Column::with_nulls(name, unit, data, NullBits::from_raw(&bits, n))
}

/// 存盘入参是 [`MatRef`] 读守卫：类型上保证写入的是已归并的完整视图（BJ4a/D6 契约）。
pub fn save_typed_dataset(path: &Path, view: &MatRef<'_>, source_sha256: &str) -> Result<(), String> {
    if source_sha256.is_empty() {
        return Err("数据集缓存缺少内容指纹".into());
    }
    let tables = view.tables();
    if tables.len() > MAX_CHANNELS as usize {
        return Err("表数超过缓存上限".into());
    }
    // 对象列的句柄只在本次进程内有效，持久化后重建即为悬垂句柄。
    // 明确拒绝，让调用方退化为下次重新解析源文件（缓存未命中），不写入半成品。
    if tables.iter().any(|t| t.columns.iter().any(|c| c.value_type() == ValueType::Object)) {
        return Err("数据集含对象列，不可缓存（运行时句柄无法持久化）".into());
    }
    let tmp = temp_path(path);
    {
        let f = File::create(&tmp).map_err(|e| e.to_string())?;
        let mut w = BufWriter::new(f);
        write_u32(&mut w, TYPED_MAGIC)?;
        write_u32(&mut w, TYPED_VERSION)?;
        write_fingerprint(&mut w, source_sha256)?;
        write_u32(&mut w, tables.len() as u32)?;
        for table in tables {
            let name = table.name.as_bytes();
            write_u32(&mut w, name.len() as u32)?;
            write_u32(&mut w, table.row_count() as u32)?;
            write_u32(&mut w, table.columns.len() as u32)?;
            w.write_all(name).map_err(|e| e.to_string())?;
            for t in table.time_ns.iter() { write_i64(&mut w, *t)?; }
            for s in &table.seq { write_u64(&mut w, *s)?; }
            for col in &table.columns { write_column(&mut w, col)?; }
        }
        w.flush().map_err(|e| e.to_string())?;
    }
    fs::rename(&tmp, path).map_err(|e| {
        let _ = fs::remove_file(&tmp);
        e.to_string()
    })
}

pub fn load_typed_dataset(path: &Path, expected_sha256: &str) -> Result<Option<TypedDataset>, String> {
    if !path.is_file() {
        return Ok(None);
    }
    if expected_sha256.is_empty() {
        return Ok(None);
    }
    let f = File::open(path).map_err(|e| e.to_string())?;
    let mut r = BufReader::new(f);
    if read_u32(&mut r)? != TYPED_MAGIC {
        return Ok(None);
    }
    if read_u32(&mut r)? != TYPED_VERSION {
        return Ok(None);
    }
    if read_fingerprint(&mut r)? != expected_sha256 {
        return Ok(None);
    }
    let table_count = read_u32(&mut r)?;
    if table_count > MAX_CHANNELS {
        return Err("表数超过缓存上限".into());
    }
    let mut ds = TypedDataset::new();
    for _ in 0..table_count {
        let name_len = read_u32(&mut r)? as usize;
        let rows = read_u32(&mut r)? as usize;
        let cols = read_u32(&mut r)?;
        let name = String::from_utf8(read_bytes(&mut r, name_len)?).map_err(|e| e.to_string())?;
        if cols > MAX_COLUMNS {
            return Err("列数超过缓存上限".into());
        }
        let mut time_ns = Vec::with_capacity(rows);
        for _ in 0..rows { time_ns.push(read_i64(&mut r)?); }
        let mut seqs = Vec::with_capacity(rows);
        for _ in 0..rows { seqs.push(read_u64(&mut r)?); }
        let mut columns = Vec::with_capacity(cols as usize);
        for _ in 0..cols { columns.push(read_column(&mut r)?); }
        let idx = ds.add_table_with_columns(&name, time_ns, columns).map_err(|e| e.to_string())?;
        if let Some(table) = ds.table_mut(idx) { table.seq = seqs; }
    }
    Ok(Some(ds))
}

#[cfg(test)]
mod typed_tests {
    use super::*;

    #[test]
    fn typed_save_and_load_roundtrip() {
        let dir = std::env::temp_dir().join(format!("ps_cache_typed_{}", std::process::id()));
        let _ = fs::create_dir_all(&dir);
        let path = dir.join("x.pscache");
        let mut ds = TypedDataset::new();
        ds.add_table("imu", vec![100, 200]).unwrap();
        let idx = ds.table_index("imu").unwrap();
        ds.add_column(idx, Column::new("roll", "deg", ColumnData::F32(vec![1.0, 2.0])).unwrap()).unwrap();
        let mut nulls = NullBits::new(2);
        nulls.set_null(1, true);
        ds.add_column(idx, Column::with_nulls("flag", "", ColumnData::I32(vec![7, 0]), nulls).unwrap()).unwrap();
        let sha = "a1b2c3d4e5f60718293a4b5c6d7e8f90a1b2c3d4e5f60718293a4b5c6d7e8f90";
        save_typed_dataset(&path, &ds.read(), sha).unwrap();
        let mut hit = load_typed_dataset(&path, sha).unwrap().unwrap();
        let view = hit.read();
        assert_eq!(view.tables().len(), 1);
        let t = &view.tables()[0];
        assert_eq!(t.time_ns.as_slice(), &[100, 200]);
        assert_eq!(t.columns.len(), 2);
        assert_eq!(t.columns[0].value_as_f64(0), Some(1.0));
        assert!(t.columns[1].is_null(1));
        // 内容指纹不同（哪怕 size/mtime 完全一致）也必须失效重建。
        assert!(load_typed_dataset(&path, "0".repeat(64).as_str()).unwrap().is_none());
        // 空指纹不命中：调用方拿不到指纹时宁可重解析，不退回 size+mtime。
        assert!(load_typed_dataset(&path, "").unwrap().is_none());
        let _ = fs::remove_dir_all(&dir);
    }
}
