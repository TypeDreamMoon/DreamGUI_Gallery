"""Compare independent no-HUD Gallery runs, in the original 8-bit display space."""
import argparse
import hashlib
import json
from pathlib import Path

import numpy as np
from PIL import Image


def read_json(path):
    return json.loads(path.read_text(encoding="utf-8-sig"))


def captures(path):
    run = read_json(path / "report.json")
    if not run["complete"] or run["hud"] or run["buttons"] != 10000 or not run["results"]:
        raise ValueError(f"Expected a finished no-HUD run: {path}")
    variants = read_json(path.parent / "runs.json")
    dirs = [Path(v["original"]) for v in variants if v["folder"] == path.name and v["shots"]]
    if len(dirs) != 1:
        raise ValueError(f"Expected a single matching screenshot directory: {path}")
    result = {}
    for i, case in enumerate(run["results"], 1):
        motion = case["motion"] + ("-Input" if case["sweep"] else "")
        name = f'{i:02d}-{case["space"]}-{motion}.png'
        key = f'R{case["round"]}-{case["space"]}-{motion}'
        file = dirs[0] / name
        if key in result or not file.is_file() or case["probeClicks"] != 5 or case["vertices"] < 40000:
            raise ValueError(f"Missing or invalid case {key}")
        result[key] = file
    return (run["width"], run["height"]), result


def compare(ref, new, size):
    with Image.open(ref) as a, Image.open(new) as b:
        if a.size != size or b.size != size:
            raise ValueError("Viewport and PNG dimensions disagree")
        # Ignore the alpha stored by the swap chain. No rescaling or alignment correction.
        x = np.asarray(a.convert("RGB"), dtype=np.int16)
        y = np.asarray(b.convert("RGB"), dtype=np.int16)
    delta = np.abs(x - y)
    per_pixel = delta.max(axis=2)
    return dict(
        reference=hashlib.sha256(ref.read_bytes()).hexdigest(),
        candidate=hashlib.sha256(new.read_bytes()).hexdigest(),
        changedPixels=int(np.count_nonzero(per_pixel)),
        above8=int(np.count_nonzero(per_pixel > 8)),
        maxChannel=int(per_pixel.max()),
        meanAbsolute=float(delta.mean()),
        referenceLit=int(np.count_nonzero(x.max(axis=2) > 8)),
        candidateLit=int(np.count_nonzero(y.max(axis=2) > 8)),
    )


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("reference", type=Path, help="Reference variant directory under Saved/Comparisons")
    parser.add_argument("candidate", type=Path, help="Candidate variant directory")
    parser.add_argument("output", type=Path, help="New JSON file for the measurements")
    parser.add_argument("--measure", action="store_true", help="Report differences without claiming equality")
    args = parser.parse_args()
    size, ref = captures(args.reference)
    other_size, new = captures(args.candidate)
    if size != other_size or ref.keys() != new.keys():
        raise ValueError("The layouts, cases, rounds or viewport differ")
    rows = {k: compare(ref[k], new[k], size) for k in ref}
    changed = [k for k, r in rows.items() if r["changedPixels"]]
    with args.output.open("x", encoding="utf-8") as stream:
        json.dump(dict(size=size, cases=rows, identicalRgb=not changed), stream, indent=2)
    print(f"{len(rows) - len(changed)}/{len(rows)} identical RGB frames. {args.output}")
    for key in changed:
        d = rows[key]
        print(f'{key}: {d["changedPixels"]} changed pixels, {d["above8"]} above 8, '
              f'max {d["maxChannel"]}, mean {d["meanAbsolute"]:.5f}')
    if changed and not args.measure:
        raise SystemExit(1)


if __name__ == "__main__":
    main()
