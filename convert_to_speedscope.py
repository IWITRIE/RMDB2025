"""
使用方法：
  python convert_to_speedscope.py \
      --input time_profile.json \
      --speedscope speedscope_profile.json \
      --folded folded_stacks.txt
"""

import argparse
import json
import xml.etree.ElementTree as ET
from collections import defaultdict
from pathlib import Path


def parse_args():
    p = argparse.ArgumentParser(
        description="Convert Instruments Time Profiler XML export to Speedscope."
    )
    p.add_argument(
        "--input",
        required=True,
        help="XML file exported by `xctrace export` (often named *.json but actually XML).",
    )
    p.add_argument(
        "--speedscope", required=True, help="Output path for Speedscope JSON."
    )
    p.add_argument(
        "--folded",
        default=None,
        help="(Optional) Output path for folded stacks (FlameGraph).",
    )
    return p.parse_args()


def build_id_index(root):
    id_index = {}
    for elem in root.iter():
        _id = elem.get("id")
        if _id is not None:
            id_index[_id] = elem
    return id_index


def resolve_ref(elem, id_index):
    if elem is None:
        return None
    ref = elem.get("ref")
    if ref:
        return id_index.get(ref, elem)
    return elem


def parse_weight_ns(row, id_index):
    w_el = row.find("./weight")
    if w_el is None:
        return None
    w_el = resolve_ref(w_el, id_index)
    text = (w_el.text or "").strip()
    try:
        return int(text)  # nanoseconds
    except Exception:
        return None


def parse_backtrace_names(row, id_index):
    bt = row.find("./backtrace")
    if bt is None:
        return []
    bt = resolve_ref(bt, id_index)

    names = []
    for fr in bt.findall("./frame"):
        # frames can be references too
        ref = fr.get("ref")
        if ref:
            fr = id_index.get(ref, fr)
        name = fr.get("name") or "<unknown>"

        # disambiguate by binary if available
        b = fr.find("./binary")
        if b is not None:
            bname = b.get("name")
            if bname:
                name = f"{name} [{bname}]"
        names.append(name)

    # Instruments backtrace usually lists leaf->root; speedscope expects root->leaf
    names.reverse()
    return names


def intern_frame(name, frames_index, frames):
    if name not in frames_index:
        frames_index[name] = len(frames)
        frames.append({"name": name})
    return frames_index[name]


def main():
    args = parse_args()
    in_path = Path(args.input)

    # Parse XML (even though file may be called *.json)
    tree = ET.parse(str(in_path))
    root = tree.getroot()
    id_index = build_id_index(root)

    rows = root.findall(".//row")
    frames_index = {}
    frames = []
    samples = []
    weights_ns = []
    folded_counts = defaultdict(int)

    for row in rows:
        w_ns = parse_weight_ns(row, id_index)
        if w_ns is None:
            continue

        stack_names = parse_backtrace_names(row, id_index)
        if not stack_names:
            continue

        # map to frames
        sample_idx_stack = [intern_frame(n, frames_index, frames) for n in stack_names]
        samples.append(sample_idx_stack)
        weights_ns.append(int(w_ns))

        # For folded stacks, approximate weight as milliseconds (>=1)
        if args.folded:
            count = max(1, int(round(w_ns / 1_000_000)))  # ns -> ms-ish count
            key = ";".join(stack_names)
            folded_counts[key] += count

    total_ns = int(sum(weights_ns))

    speedscope = {
        "$schema": "https://www.speedscope.app/file-format-schema.json",
        "shared": {"frames": frames},
        "profiles": [
            {
                "type": "sampled",
                "name": in_path.name,
                "unit": "nanoseconds",
                "startValue": 0,
                "endValue": total_ns,
                "samples": samples,
                "weights": weights_ns,
            }
        ],
    }

    # Write outputs
    with open(args.speedscope, "w") as f:
        json.dump(speedscope, f)
    print(
        f"[OK] Speedscope written: {args.speedscope}  "
        f"(samples={len(samples)}, frames={len(frames)}, total_ns={total_ns})"
    )

    if args.folded:
        with open(args.folded, "w") as f:
            for k, v in folded_counts.items():
                f.write(f"{k} {v}\n")
        print(f"[OK] Folded stacks written: {args.folded}")


if __name__ == "__main__":
    main()
