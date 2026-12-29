"""Run the Phase 0 combat arena route in standalone UE 5.9 (-game)."""

import argparse
import csv
from datetime import datetime
import json
import math
from pathlib import Path
import re
import shutil
from statistics import fmean
import subprocess


ROOT = Path(__file__).resolve().parents[1]
MAP = "/Game/Variant_Combat/Lvl_Combat"
PRESETS = ("Low", "Medium", "High")
GROUPS = (
    "ViewDistance", "AntiAliasing", "Shadow", "GlobalIllumination", "Reflection",
    "PostProcess", "Texture", "Effects", "Foliage", "Shading", "Landscape",
)
FIXED = {
    "r.ScreenPercentage": 100, "r.DynamicRes.OperationMode": 0,
    "r.VSync": 0, "t.MaxFPS": 0,
}
FEATURES = (
    "r.Nanite", "r.Shadow.Virtual.Enable", "r.Lumen.DiffuseIndirect.Allow",
    "r.Lumen.Reflections.Allow", "r.AntiAliasingMethod", "r.Streaming.PoolSize",
    "r.ShadowQuality", "r.DynamicGlobalIlluminationMethod", "r.ReflectionMethod",
)
# Ghost-mode pawn coordinates in cm, then control pitch/yaw in degrees.
ROUTE = {
    "approach": (-2400, 1750, 100, -8, 0),
    "west_crates": (-1600, 1150, 450, -19, 35),
    "overlook": (250, 1800, 1250, -35, 0),
    "east_reverse": (2300, 2250, 620, -19, -155),
}
FIRST = 1200
DWELL = 1200
END = FIRST + DWELL * len(ROUTE)
FRAMES = END + 60
# Prototype regression limits, not shipping or minimum-hardware requirements.
LIMITS = {
    "mean_ms": 1000 / 120, "slowest_1pct_ms": 1000 / 90,
    "slowest_0.1pct_ms": 1000 / 60, "max_ms": 1000 / 30,
    "peak_physical_mib": 4096, "peak_wait_ms": 2, "peak_flush_ms": 2,
}


def settings(preset):
    return {**{f"sg.{g}Quality": PRESETS.index(preset) for g in GROUPS}, **FIXED}


def commands(preset):
    values = settings(preset)
    cmds = [f"5:{key} {value}" for key, value in values.items()]
    cmds.extend(f"60:{key}" for key in (*values, *FEATURES))
    for index, point in enumerate(ROUTE.values()):
        # Visit every cut before timing so the first shader/asset use is separate.
        for frame in (180 + index * 240, FIRST + index * DWELL):
            cmds.append(f"{frame}:BugItGo {' '.join(map(str, point))} 0")
            cmds.append(f"{frame + 10}:GetAll CapsuleComponent RelativeLocation")
    return ",".join(cmds)


def require(ok, reason):
    if not ok:
        raise ValueError(reason)


def validate_log(log, preset):
    load = re.search(r"LogLoad: Took ([\d.]+) seconds to LoadMap\(" + re.escape(MAP) + r"\)", log)
    require(load, "Combat map load not recorded")
    actual = {}
    for key in (*settings(preset), *FEATURES):
        matches = re.findall(re.escape(key) + r' = "([^"]+)"\s+LastSetBy:', log)
        require(matches, f"No readback for {key}")
        actual[key] = float(matches[-1])
    for key, expected in settings(preset).items():
        require(actual[key] == expected, f"{key}: expected {expected}, got {actual[key]}")

    positions = re.findall(
        r"PersistentLevel\.BP_CombatCharacter_C_\d+\.CollisionCylinder\.RelativeLocation"
        r" = \(X=([-\d.]+),Y=([-\d.]+),Z=([-\d.]+)\)", log
    )
    require(len(positions) == 2 * len(ROUTE), "Missing or extra player position samples")
    for xyz, point in zip(positions, list(ROUTE.values()) * 2):
        require(math.dist(tuple(map(float, xyz)), point[:3]) < 1, f"Route diverged at {xyz}")
    return {"map_load_s": float(load[1]), "settings": actual}


COUNTERS = {
    "frame": "FrameTime", "game": "GameThreadTime", "render": "RenderThreadTime",
    "rhi": "RHIThreadTime", "gpu": "GPUTime", "physical": "PhysicalUsedMB",
    "wanted": "TextureStreaming/WantedMips", "cached": "TextureStreaming/CachedMips",
    "nonstreaming": "TextureStreaming/NonStreamingMips",
    "pending": "TextureStreaming/PendingStreamInData", "draws": "RHI/DrawCalls",
    "wait": "Exclusive/GameThread/EventWait/RenderAssetStreaming",
    "flush": "Exclusive/GameThread/FlushAsyncLoading",
}


def read_capture(path, preset):
    # UE adds counters while capturing; only the trailing header is complete.
    lines = path.read_text(encoding="utf-8-sig").splitlines()
    require(len(lines) == FRAMES + 3, "Incomplete or unexpected CSV frame count")
    header = lines[-2].split(",")
    require(header[0] == "EVENTS", "Expected UE CSV trailing header")
    for key, value in settings(preset).items():
        require(f"CsvExecCommand : {key} {value}##" in lines[5],
                f"CSV does not match {preset}: {key}")
    indices = {key: header.index(name) for key, name in COUNTERS.items()}
    # The command line can contain unescaped nested quotes and commas.
    fields = next(csv.reader([lines[-1].split(",[commandline],")[0]]))
    meta = dict(zip(fields[::2], fields[1::2]))
    for key, expected in {"systemresolution.resx": "2560", "systemresolution.resy": "1440",
                          "rhiname": "D3D12", "rhifeaturelevel": "SM6",
                          "csvmaxfilebytesreached": "0"}.items():
        require(meta.get(f"[{key}]") == expected, f"Unexpected capture metadata: {key}")
    hardware = {k: meta[f"[{k}]"] for k in (
        "engineversion", "os", "cpu", "gpu", "gpudriver", "raytracing",
        "rhiname", "rhifeaturelevel", "systemresolution.resx", "systemresolution.resy",
    )}
    cuts = {FIRST + i * DWELL: p for i, p in enumerate(ROUTE.values())}
    samples = []
    for frame in range(FIRST, END):
        row = lines[frame].split(",")
        if frame in cuts:
            event = f"CsvExecCommand : BugItGo {' '.join(map(str, cuts[frame]))} 0##"
            require(event in row[0], f"Missing route event at frame {frame}")
        # Other stats can appear late, but all measured columns must be present.
        require(max(indices.values()) < len(row) <= len(header), f"Bad row at frame {frame}")
        sample = {k: float(row[i]) for k, i in indices.items()}
        require(all(math.isfinite(v) and v >= 0 for v in sample.values())
                and all(sample[k] > 0 for k in ("frame", "physical", "gpu", "draws")),
                f"Invalid counters at frame {frame}")
        samples.append(sample)
    return hardware, samples


def summarize(samples):
    times = sorted(s["frame"] for s in samples)
    count = len(times)
    result = {"frames": count, "fps": 1000 / fmean(times), "mean_ms": fmean(times),
              "max_ms": times[-1], "over_16_67_ms": sum(t > 1000 / 60 for t in times),
              "over_33_33_ms": sum(t > 1000 / 30 for t in times)}
    for label, fraction in (("1", .01), ("0.1", .001)):
        tail = fmean(times[-math.ceil(count * fraction):])
        result[f"slowest_{label}pct_ms"] = tail
        result[f"low_{label}pct_fps"] = 1000 / tail
    for key in ("game", "render", "rhi", "gpu", "draws"):
        value = fmean(s[key] for s in samples)
        require(value > 0, f"No {key} samples")
        result[f"mean_{key}" + ("" if key == "draws" else "_ms")] = value
    for key in ("physical", "wanted", "cached", "nonstreaming", "pending", "wait", "flush"):
        result[f"peak_{key}_" + ("ms" if key in ("wait", "flush") else "mib")] = max(
            s[key] for s in samples
        )
    result["peak_streamed_mib"] = max(s["wanted"] + s["cached"] for s in samples)
    result["stream_wait_over_2ms"] = sum(s["wait"] > 2 for s in samples)
    return result


def check_budgets(report):
    misses = []
    if report["map_load_s"] > 2:
        misses.append("map_load_s")
    limits = {**LIMITS, "peak_streamed_mib": report["settings"]["r.Streaming.PoolSize"]}
    for name, stats in report["stations"].items():
        for metric, ceiling in limits.items():
            if stats[metric] > ceiling:
                misses.append(f"{name}.{metric}")
    return misses


def analyze(folder, preset):
    log = (folder / "game.log").read_text(encoding="utf-8", errors="replace")
    report = validate_log(log, preset)
    hardware, samples = read_capture(folder / "frames.csv", preset)
    report.update(map=MAP, preset=preset, hardware=hardware, total=summarize(samples))
    report["stations"] = {
        name: summarize(samples[i * DWELL:(i + 1) * DWELL])
        for i, name in enumerate(ROUTE)
    }
    misses = check_budgets(report)
    report["budget_misses"] = misses
    (folder / "report.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    total = report["total"]
    print(f"{preset}: {total['fps']:.1f} FPS, {total['mean_ms']:.2f} ms, "
          f"1% low {total['low_1pct_fps']:.1f}, 0.1% low {total['low_0.1pct_fps']:.1f}; "
          f"arena budget misses: {', '.join(misses) or 'none'}", flush=True)
    return misses


def capture(editor, folder, preset):
    folder.mkdir(parents=True)
    log = folder / "game.log"
    subprocess.run([
        str(editor), str(ROOT / "DayZ2Offline.uproject"), MAP, "-game", "-unattended",
        "-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False",
        "-NoSplash", "-NoScreenMessages", "-NoSaveConfig", "-windowed", "-ForceRes",
        "-ResX=2560", "-ResY=1440", "-dx12", "-csvCompression=0", "-ExitAfterCsvProfiling",
        f"-csvCaptureFrames={FRAMES}", f"-csvExecCmds={commands(preset)}", f"-abslog={log}",
    ], cwd=ROOT, check=True, timeout=600)
    text = log.read_text(encoding="utf-8", errors="replace")
    match = re.search(r"Capture Ended\. Writing CSV to file : (.+\.csv)\s*$", text, re.M)
    require(match, f"Profiler did not finish; see {log}")
    # Installed engines can write to LocalAppData rather than project Saved.
    source = (editor.parent / match[1]).resolve()
    shutil.copyfile(source, folder / "frames.csv")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument("--editor", type=Path, help="Path to UnrealEditor.exe")
    mode.add_argument("--analyze", type=Path, help="Reprocess an existing run directory")
    parser.add_argument("--preset", choices=PRESETS, help="Default: all three in sequence")
    parser.add_argument("--check", action="store_true", help="Exit 1 on arena budget misses")
    args = parser.parse_args()
    run = args.analyze or ROOT / "Saved" / "Benchmarks" / datetime.now().strftime("%Y%m%d-%H%M%S")
    print(run, flush=True)
    misses = []
    for preset in ([args.preset] if args.preset else PRESETS):
        folder = run / preset
        if args.editor:
            capture(args.editor.resolve(strict=True), folder, preset)
        misses.extend(analyze(folder, preset))
    if args.check and misses:
        raise SystemExit(1)


if __name__ == "__main__":
    main()
