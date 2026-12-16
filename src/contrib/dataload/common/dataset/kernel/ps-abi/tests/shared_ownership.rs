//! 3b 验收：内核侧串行化门让同一个 PsDataset 可被多持有者并发访问。
//!
//! 背景：
//! 读 ABI 表面是 `*mut PsDataset`，内部 `read()` 要归并 pending 段（`&mut self`）。
//! C++ 侧 Dataset 是 QSharedDataPointer + shared_ptr，拷贝即共享同一 native；
//! 若两个线程各自持有一份拷贝并发读，旧契约（"调用方自行串行化"）挡不住，
//! 会产生多个 `&mut PsDataset` 别名 = UB。
//!
//! 3b 把串行化下沉到内核：每个句柄按地址绑定独占锁，所有进入数据面的 ABI
//! 在函数入口取锁（RAII）。本测试用两个线程并发读同一句柄，断言：
//!   1. 不崩溃 / 无数据竞争（在 asan/tsan 或 Miri 下可进一步坐实）；
//!   2. 并发读到的值与串行读完全一致（锁不改变可观测语义）。

use std::ffi::CString;
use std::os::raw::c_void;
use std::sync::Arc;

use ps_abi::{
    ps_dataset_append_frame, ps_dataset_free, ps_dataset_new, ps_dataset_read_window,
    ps_dataset_table_rows, ps_dataset_value_at, PsDataset, PsFrameColumn,
};

/// 把裸句柄地址包成 Send+Sync，跨线程共享（地址本身是整数，安全）。
struct SharedHandle(usize);
unsafe impl Send for SharedHandle {}
unsafe impl Sync for SharedHandle {}

fn fixture(rows: usize) -> (*mut PsDataset, CString, CString) {
    unsafe {
        let ds = ps_dataset_new();
        let table = CString::new("T").unwrap();
        let col = CString::new("v").unwrap();
        let unit = CString::new("").unwrap();
        let base = 1_000_000_000i64;
        let times: Vec<i64> = (0..rows).map(|i| base + i as i64 * 1_000).collect();
        let values: Vec<f64> = (0..rows).map(|i| i as f64 * 2.0).collect();
        let c = PsFrameColumn {
            name: col.as_ptr(),
            unit: unit.as_ptr(),
            value_type: 0,
            values: values.as_ptr() as *const c_void,
            nulls: std::ptr::null(),
        };
        let rc = ps_dataset_append_frame(
            ds,
            table.as_ptr(),
            times.as_ptr(),
            rows as u32,
            [c].as_ptr(),
            1,
            std::ptr::null_mut(),
            0,
        );
        assert_eq!(rc, 0, "构造 fixture 应成功");
        (ds, table, col)
    }
}

#[test]
fn concurrent_reads_share_one_dataset_without_ub() {
    const ROWS: usize = 2000;
    let (ds, table, col) = fixture(ROWS);
    let h = Arc::new(SharedHandle(ds as usize));
    let table_name = Arc::new(table);
    let col_name = Arc::new(col);

    let expected_rows = unsafe { ps_dataset_table_rows(ds, table_name.as_ptr()) };
    assert_eq!(expected_rows, ROWS as u64);

    // 两线程并发读：value_at 逐点 + read_window 抽稀，混合读路径。
    let mut threads = Vec::new();
    for tid in 0..4 {
        let h = Arc::clone(&h);
        let table = Arc::clone(&table_name);
        let col = Arc::clone(&col_name);
        threads.push(std::thread::spawn(move || {
            let ds = h.0 as *mut PsDataset;
            let mut mismatches = 0usize;
            for rep in 0..20 {
                for row in (0..ROWS).step_by(37) {
                    let mut t = 0f64;
                    let mut v = 0f64;
                    let rc = unsafe {
                        ps_dataset_value_at(
                            ds,
                            table.as_ptr(),
                            col.as_ptr(),
                            row as u64,
                            &mut t,
                            &mut v,
                        )
                    };
                    assert_eq!(rc, 0, "线程 {tid} 第 {rep} 轮 row={row} 读取应成功");
                    let want = row as f64 * 2.0;
                    if (v - want).abs() > 1e-9 {
                        mismatches += 1;
                    }
                }
                let mut ot = vec![0f64; 64];
                let mut ov = vec![0f64; 64];
                let n = unsafe {
                    ps_dataset_read_window(
                        ds,
                        table.as_ptr(),
                        col.as_ptr(),
                        1_000_000_000,
                        1_000_000_000 + (ROWS as i64) * 1_000,
                        ot.as_mut_ptr(),
                        ov.as_mut_ptr(),
                        64,
                    )
                };
                assert!(n > 0, "线程 {tid} 第 {rep} 轮 read_window 应有数据");
            }
            mismatches
        }));
    }

    let total_mismatch: usize = threads.into_iter().map(|t| t.join().unwrap()).sum();
    assert_eq!(total_mismatch, 0, "并发读到的值必须与串行读一致");

    unsafe { ps_dataset_free(ds) };
}

#[test]
fn latch_gate_allows_sequential_reuse_after_free() {
    // 释放后再建新 dataset（地址可能复用），锁表应正确回收、新句柄照常可读。
    for _ in 0..50 {
        let (ds, table, col) = fixture(64);
        let mut v = 0f64;
        let mut t = 0f64;
        let rc = unsafe {
            ps_dataset_value_at(ds, table.as_ptr(), col.as_ptr(), 10, &mut t, &mut v)
        };
        assert_eq!(rc, 0);
        assert!((v - 20.0).abs() < 1e-9);
        unsafe { ps_dataset_free(ds) };
    }
}
