//! SDK v1 for C, C++ and Python: `libthalyx_app`, the C ABI over the
//! `thalyx-app` crate. `include/thalyx_app.h` is the contract, written by
//! hand; `include/thalyx_app.hpp` and `python/thalyx_app` sit on it.
//! `docs/sdk-c.md` and `docs/sdk-python.md` are the guides.
//!
//! No panic crosses into C: an exported call checks what it is given and
//! does nothing on a NULL. The release profile aborts on a panic, so a bug
//! in here ends the process rather than unwind into the app.
#![cfg_attr(not(test), deny(clippy::unwrap_used))]

mod abi;
mod bars;
mod cx;
mod page;
mod run;
mod ui;
mod widgets;

#[cfg(test)]
mod layout;
