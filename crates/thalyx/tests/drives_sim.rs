//! USB drives end to end: the real shell under `--sim` over a fake sysfs
//! tree, with a stand-in helper that logs each call. A drive plugged into
//! a locked device mounts only after the unlock, once, with a notice; with
//! mounting on insert off it doesn't mount at all.

use std::os::unix::fs::{PermissionsExt, symlink};
use std::path::Path;
use std::process::{Command, Stdio};

const CHKPWD: &str = "#!/bin/sh\n/bin/cat >/dev/null\necho chkpwd >> \"$SIM_DIR/log\"\nexit 0\n";
const PASSWD: &str = "#!/bin/sh\necho \"me P 2026-11-23 0 99999 7 -1\"\n";
const HELPER: &str = "#!/bin/sh\necho \"helper $*\" >> \"$SIM_DIR/log\"\n\
                      [ \"$2\" = mount ] && echo \"mounted $SIM_DIR/media/STICK\"\nexit 0\n";
const UNLOCK: &str = "wait 300\ntab\nenter\nwait 100\ntype hunter22\nenter\nwait 800\n";

fn script(dir: &Path, name: &str, body: &str) -> std::path::PathBuf {
    let p = dir.join(name);
    std::fs::write(&p, body).unwrap();
    std::fs::set_permissions(&p, std::fs::Permissions::from_mode(0o755)).unwrap();
    p
}

fn write(path: &Path, text: &str) {
    std::fs::create_dir_all(path.parent().unwrap()).unwrap();
    std::fs::write(path, text).unwrap();
}

/// Plugs a stick into a locked shell under `config`, unlocks, and gives
/// the helper's log and the notice, if any.
fn plug_and_unlock(name: &str, config: &str) -> (Vec<String>, String) {
    let dir = std::env::temp_dir().join(format!("thalyx-drives-sim-{name}-{}", std::process::id()));
    let _ = std::fs::remove_dir_all(&dir);
    let home = dir.join("home");
    write(&home.join(".config/cardputerzero/config.json"), config);
    for d in ["frames", "ours", "stock", "icons"] {
        std::fs::create_dir_all(dir.join(d)).unwrap();
    }
    let sys = dir.join("sys");
    let real = sys.join("devices/soc/usb1/1-1/1-1.2/host0/block/sda");
    write(&real.join("dev"), "8:0");
    write(&real.join("size"), "31250000");
    write(&real.join("diskseq"), "9");
    write(&real.join("sda1/partition"), "1");
    write(&real.join("sda1/dev"), "8:1");
    write(&real.join("sda1/size"), "31248000");
    std::fs::create_dir_all(sys.join("block")).unwrap();
    symlink(
        "../devices/soc/usb1/1-1/1-1.2/host0/block/sda",
        sys.join("block/sda"),
    )
    .unwrap();
    std::fs::create_dir_all(sys.join("class/block/sda1")).unwrap();
    write(
        &sys.join("mountinfo"),
        "22 1 179:2 / / rw - ext4 /dev/mmcblk0p2 rw\n",
    );
    let mut cmd = Command::new(env!("CARGO_BIN_EXE_thalyx"));
    cmd.args(["shell", "--sim"])
        .arg(dir.join("frames"))
        .env("HOME", &home)
        .env("THALYX_APPS_OURS", dir.join("ours"))
        .env("THALYX_APPS_STOCK", dir.join("stock"))
        .env("THALYX_ICON_ROOT", dir.join("icons"))
        .env("THALYX_CHKPWD", script(&dir, "chkpwd", CHKPWD))
        .env("THALYX_PASSWD", script(&dir, "passwd", PASSWD))
        .env("THALYX_SYS", &sys)
        .env("THALYX_DRIVE_HELPER", script(&dir, "helper", HELPER))
        .env("SIM_DIR", &dir)
        .stdin(Stdio::piped())
        .stdout(Stdio::null())
        .stderr(Stdio::null());
    let mut child = cmd.spawn().unwrap();
    {
        use std::io::Write;
        child
            .stdin
            .take()
            .unwrap()
            .write_all(UNLOCK.as_bytes())
            .unwrap();
    }
    child.wait().unwrap();
    let log = std::fs::read_to_string(dir.join("log")).unwrap_or_default();
    let notice = std::fs::read_to_string(home.join(".local/state/thalyx/notify/thalyx.drive-sda1"))
        .unwrap_or_default();
    let _ = std::fs::remove_dir_all(&dir);
    (log.lines().map(String::from).collect(), notice)
}

#[test]
fn a_drive_mounts_after_the_unlock_with_a_notice() {
    let (log, notice) = plug_and_unlock("on", "{\"thalyx\": {\"lock\": {\"password\": true}}}");
    assert_eq!(log, ["chkpwd", "helper drive mount sda1"]);
    assert!(notice.contains("title=STICK is ready"), "{notice}");
}

#[test]
fn with_mounting_on_insert_off_nothing_mounts() {
    let (log, notice) = plug_and_unlock(
        "off",
        "{\"thalyx\": {\"lock\": {\"password\": true}, \"drives\": {\"automount\": false}}}",
    );
    assert_eq!(log, ["chkpwd"]);
    assert_eq!(notice, "");
}
