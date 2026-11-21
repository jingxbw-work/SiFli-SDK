"""Compile unchanged production C function bodies against deterministic MMIO/RTOS fakes.

No target test hooks or rewritten request/retry state machine are used. Generated
translation units retain source locations and a SHA256 manifest. Hardware, OS,
and DMA Init/Start are the injection boundary; DMA Abort/Poll/ownership handling,
SDIO request/IRQ/retry/bounce handling, and block reads are production code.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import subprocess

HERE = Path(__file__).resolve().parent
SDK = HERE.parents[1]
DRIVER = "rtos/rtthread/bsp/sifli/drivers/drv_sdio.c"
BLOCK = "rtos/rtthread/components/drivers/sdio/block_dev.c"
DMA = "drivers/hal/bf0_hal_dma.c"
CORE = "rtos/rtthread/components/drivers/sdio/mmcsd_core.c"


def masked(text):
    return re.sub(r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'',
                  lambda m: re.sub(r"[^\n]", " ", m[0]), text, flags=re.S)


def brace_end(text, start):
    clean = masked(text)
    depth = 0
    for i in range(clean.index("{", start), len(clean)):
        depth += (clean[i] == "{") - (clean[i] == "}")
        if depth == 0:
            return i + 1
    raise ValueError("unterminated C body")


def function(text, name):
    clean = masked(text)
    found = re.search(r"(?m)^[\w \t*]+\b" + re.escape(name) + r"\s*\([^;{}]*\)\s*\{", clean)
    if not found:
        raise ValueError(f"missing production function {name}")
    # SDK function-closing braces are in column zero. Counting lexical braces
    # would misread alternative #if branches that each open the same C scope.
    end = re.search(r"(?m)^}", clean[found.end():])
    if not end:
        raise ValueError(f"missing closing brace for {name}")
    return found.start(), found.end() + end.end()


def struct(text, name):
    found = re.search(r"(?m)^struct " + re.escape(name) + r"\s*\{", masked(text))
    if not found:
        raise ValueError(f"missing production struct {name}")
    return found.start(), brace_end(text, found.start()) + 1


def generate(out, sources):
    manifest = {}
    units = []

    def emit(rel, selections):
        path = sources.get(rel, SDK / rel)
        text = path.read_text(encoding="utf-8")
        manifest[rel] = {"path": str(path), "sha256": hashlib.sha256(path.read_bytes()).hexdigest(), "units": []}
        for kind, name in selections:
            if kind == "optional" and not re.search(r"\b" + name + r"\s*\(", text):
                continue
            start, end = (struct if kind == "struct" else function)(text, name)
            line = text.count("\n", 0, start) + 1
            units.append(f'#line {line} "{path.as_posix()}"\n' + text[start:end] + "\n")
            manifest[rel]["units"].append({"name": name, "line": line})

    emit("rtos/rtthread/components/drivers/include/drivers/mmcsd_core.h",
         [("struct", name) for name in ("rt_mmcsd_data", "rt_mmcsd_cmd", "rt_mmcsd_req")])
    (out / "production_core_types.inc").write_text("\n".join(units), encoding="utf-8")
    units.clear()
    emit(DRIVER, [("struct", name) for name in ("sifli_sdio_des", "sdio_pkg", "rthw_sdio")])
    (out / "production_sdio_types.inc").write_text("\n".join(units), encoding="utf-8")
    units.clear()
    # The public register layout and request bit definitions are also consumed
    # directly. The target-only includes in drv_sdio.h are replaced by the shim.
    header = (SDK / "rtos/rtthread/bsp/sifli/drivers/drv_sdio.h").read_text(encoding="utf-8")
    start = header.index("#define SDCARD_INSTANCE_TYPE")
    end = brace_end(header, header.index("struct sifli_sdio_config")) + 1
    (out / "production_sdio_defs.inc").write_text(header[start:end], encoding="utf-8")
    emit(DMA, [("function", name) for name in (
        "DMA_FreeChannel", "DMA_IsChannelOwner", "HAL_DMA_Abort", "HAL_DMA_PollForTransfer")])
    emit(DRIVER, [("optional" if name.startswith("rthw_sdio_memory_") else "function", name) for name in (
        "dump_sdio_reg", "recov_sdio_reg", "rt_hw_sdio_timeout_handle",
        "rthw_sdio_memory_data", "rthw_sdio_memory_quiesce",
        "rthw_set_irq_enable_status", "rthw_get_irq_enable_status",
        "rthw_sdio_wait_completed", "rthw_sdio_transfer_by_dma",
        "rthw_sdio_send_command", "rthw_sdio_request", "rthw_sdio_irq_process",
        "SD_LowLevel_DMA_TxConfig", "SD_LowLevel_DMA_RxConfig", "DMA_TxConfig", "DMA_RxConfig")])
    emit(CORE, [("function", "mmcsd_send_request")])
    emit(BLOCK, [("function", "rt_mmcsd_req_blk"), ("function", "rt_mmcsd_read")])
    (out / "production_functions.inc").write_text("\n".join(units), encoding="utf-8")
    (out / "sources.json").write_text(json.dumps(manifest, indent=2), encoding="utf-8")


def msvc_environment():
    vswhere = Path(os.environ.get("ProgramFiles(x86)", "C:/Program Files (x86)")) / "Microsoft Visual Studio/Installer/vswhere.exe"
    root = subprocess.check_output([str(vswhere), "-latest", "-products", "*", "-property", "installationPath"], text=True).strip()
    vcvars = Path(root) / "VC/Auxiliary/Build/vcvars32.bat"
    # Capture the initialized build environment without logging its contents.
    result = subprocess.check_output(f'cmd.exe /d /s /c ""{vcvars}" >nul && set"', text=True, errors="replace")
    env = os.environ.copy()
    for line in result.splitlines():
        if "=" in line and not line.startswith("="):
            key, value = line.split("=", 1)
            env[key] = value
    return env


CASES = [
    "success_read", "success_write", "success_multi", "success_cmd53_read", "success_cmd53_write",
    "first_data_timeout", "first_command_timeout", "rci_retry", "retry_exhausted",
    "event_timeout", "data_crc", "multi_stop", "dma_deinit_fail", "dma_init_fail",
    "dma_start_fail", "write_init_fail", "write_start_fail", "abort_late_write",
    "abort_failure_closed", "driver_bounce_error", "block_bounce_error", "boundary_bounce_error",
    "poll_timeout_late_write", "poll_transfer_error", "poll_abort_nonowner",
]


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--out", required=True, type=Path)
    parser.add_argument("--baseline", type=Path, help="directory containing baseline_<source filename>")
    parser.add_argument("--case", action="append", choices=CASES)
    args = parser.parse_args()
    out = args.out.resolve()
    out.mkdir(parents=True, exist_ok=True)
    sources = {rel: args.baseline / ("baseline_" + Path(rel).name) for rel in (DRIVER, BLOCK, DMA)} if args.baseline else {}
    generate(out, sources)
    env = msvc_environment() if os.name == "nt" else os.environ.copy()
    env["VSLANG"] = "1033"
    exe = out / ("sdio_fault_tests.exe" if os.name == "nt" else "sdio_fault_tests")
    includes = [out, HERE, SDK / "drivers/cmsis/sf32lb57x",
                SDK / "rtos/rtthread/components/drivers/include/drivers"]
    if os.name == "nt":
        compiler = shutil.which("cl.exe", path=env.get("Path", env.get("PATH")))
        command = [compiler, "/nologo", "/std:c11", "/W3", "/WX", "/wd4018", "/Od", "/Zi",
                   "/D_CRT_SECURE_NO_WARNINGS", *["/I" + str(p) for p in includes],
                   str(HERE / "fault_tests.c"), "/Fe:" + str(exe), "/Fo:" + str(out / "fault_tests.obj"),
                   "/Fd:" + str(out / "fault_tests.pdb")]
    else:
        command = [os.environ.get("CC", "cc"), "-m32", "-std=c11", "-Wall", "-Wextra",
                   "-Wno-unused-function", "-Wno-unused-parameter", *["-I" + str(p) for p in includes],
                   str(HERE / "fault_tests.c"), "-o", str(exe)]
    build = subprocess.run(command, cwd=out, env=env, capture_output=True, text=True, errors="replace")
    (out / "compile.log").write_text(build.stdout + build.stderr, encoding="utf-8")
    if build.returncode:
        print(build.stdout + build.stderr)
        return build.returncode
    results = []
    for case in args.case or CASES:
        try:
            proc = subprocess.run([str(exe), case], cwd=out, capture_output=True, text=True, timeout=10)
            log, code = proc.stdout + proc.stderr, proc.returncode
        except subprocess.TimeoutExpired:
            log, code = "test process exceeded 10 seconds\n", 124
        (out / (case + ".log")).write_text(log, encoding="utf-8")
        results.append({"case": case, "returncode": code})
        print(("PASS " if code == 0 else "FAIL ") + case)
    (out / "results.json").write_text(json.dumps(results, indent=2), encoding="utf-8")
    return int(any(r["returncode"] for r in results))


if __name__ == "__main__":
    raise SystemExit(main())
