"""Offline SCR60 cadence analysis. No smoothness PASS or display scanout claim.

Accept a normal review engine.log (counters only) and/or the existing private
measure_scr60_clocks.py probe directory (cost.csv and events.csv). No game launch.
Raw logs, resource paths and commercial data stay private; only hashes/numbers
are emitted. Output must be a new file to preserve previous evidence.
"""
import argparse
import bisect
import csv
import hashlib
import json
import math
from pathlib import Path
import re


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def distribution(values):
    values = sorted(values)
    if not values:
        return {"count": 0}
    def percentile(q):
        p = (len(values)-1)*q
        lo = int(p)
        return values[lo] + (values[min(lo+1, len(values)-1)]-values[lo])*(p-lo)
    return dict(count=len(values), p50=percentile(.5), p95=percentile(.95),
                p99=percentile(.99), maximum=values[-1])


def analyze(engine_log=None, probe=None):
    result = dict(schema=1, visual_acceptance="PENDING_MIGUEL", smoothness_pass=None,
                  limitations=["SDL present-return time is not display/scanout time.",
                    "Planned camera changes are not proof of distinct framebuffer pixels.",
                    "Stationary camera can be intentional; no automatic stutter verdict.",
                    "Private probe logging adds overhead; compare equal configurations."])
    if engine_log:
        text = engine_log.read_text(encoding="utf-8", errors="replace")
        records = [dict((k, int(v)) for k, v in re.findall(r"(\w+)=(\d+)", line))
                   for line in text.splitlines() if line.startswith("SCR60_RUNTIME:")]
        keys = ("observed", "published", "visual", "moved", "extra", "unavailable", "failures")
        result["review_log"] = dict(sha256=sha(engine_log), runtime_lifetimes=len(records),
            totals={k: sum(r.get(k, 0) for r in records) for k in keys},
            cadence_measured=False,
            reason="Aggregate counters have no per-publication timestamps or camera trajectory.")
    if not probe:
        result["cadence"] = {"measured": False}
        return result
    costs_path, events_path = probe/"cost.csv", probe/"events.csv"
    with costs_path.open(newline="", encoding="utf-8") as f:
        costs = []
        for row in csv.reader(f):
            if len(row) != 6:
                raise ValueError("Invalid cost row width")
            k, t, duration, a, x, y = row
            numeric = [float(a), float(x), float(y)]
            if not all(math.isfinite(v) for v in numeric) or int(t) < 0 or int(duration) < 0:
                raise ValueError("Non-finite or negative observation")
            costs.append((k, int(t), int(duration), *numeric))
    with events_path.open(newline="", encoding="utf-8") as f:
        events = []
        for row in csv.reader(f):
            if len(row) != 5:
                raise ValueError("Invalid event row width")
            k, t, logic, irq, paused = row
            events.append((k, int(t), int(logic), int(irq), int(paused)))
    # The existing probe writes one epoch immediately after each published row.
    # Missing correlation is rejected rather than guessed across lifecycle gaps.
    frames, pending = [], None
    for row in costs:
        if row[0] in ("visual", "native"):
            if pending is not None:
                raise ValueError("Publication without matching epoch")
            pending = row
        elif row[0] == "epoch":
            if pending is None or row[1] < pending[1]:
                raise ValueError("Epoch without matching publication")
            frames.append((*pending, int(row[3])))
            pending = None
    if pending is not None:
        raise ValueError("Truncated publication")
    boundaries = sorted(e[1] for e in events if e[4] or e[0] in ("pause", "transition"))
    active, lifecycle, changes, stationary, gaps = [], [], 0, 0, []
    for a, b in zip(frames, frames[1:]):
        if b[1] <= a[1]:
            raise ValueError("Non-increasing publication timestamps")
        gap = (b[1]-a[1])/1e6
        i = bisect.bisect_left(boundaries, a[1])
        interrupted = a[-1] != b[-1] or (i < len(boundaries) and boundaries[i] <= b[1])
        if interrupted:
            lifecycle.append(gap)
            continue
        active.append(gap)
        changed = (a[4], a[5]) != (b[4], b[5])
        changes += int(changed)
        stationary += int(not changed)
        gaps.append(dict(end_ms=(b[1]-frames[0][1])/1e6, gap_ms=gap,
                         camera_changed=changed, epoch=b[-1]))
    # The old event observer covers the native Fodder publication site only,
    # not every FrameEnd (in particular not temporal presents). Report it
    # separately: neither stream alone proves a freeze of the whole display.
    present = sorted(e[1] for e in events if e[0] == "present")
    result["cadence"] = dict(measured=True, units="milliseconds", publications=len(frames),
        temporal_stream_intervals=distribution(active),
        lifecycle_crossing_intervals=distribution(lifecycle),
        native_site_present_return_intervals=distribution([(b-a)/1e6 for a,b in zip(present,present[1:])]),
        planned_camera_changes=changes, planned_camera_equal=stationary,
        temporal_gaps_over_33_334_ms=sum(t > 1000/30 for t in active),
        temporal_gaps_over_50_ms=sum(t > 50 for t in active),
        largest_temporal_gaps=sorted(gaps, key=lambda g:g["gap_ms"], reverse=True)[:12],
        phases={k: distribution([r[2]/1e6 for r in costs if r[0] == k]) for k in
            ("stage", "registry_load", "compose", "raster", "upload_draw", "present", "visual_age")},
        cost_sha256=sha(costs_path), event_sha256=sha(events_path),
        coverage="Probe only; no retrospective cadence attribution to an uninstrumented session.")
    result["limitations"].append("Old probe has no loaded-map/scene identity in each row; do not join scenes.")
    result["limitations"].append("Old present events cover one native Fodder site, not every SDL FrameEnd.")
    return result


if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--engine-log", type=Path)
    p.add_argument("--probe", type=Path)
    p.add_argument("--out", type=Path, required=True)
    a = p.parse_args()
    if not a.engine_log and not a.probe:
        p.error("Provide --engine-log and/or --probe")
    report = analyze(a.engine_log, a.probe)
    with a.out.open("x", encoding="utf-8") as f:
        json.dump(report, f, indent=2, allow_nan=False)
        f.write("\n")
    print("Analysis saved; technical observation only, human acceptance pending.")
