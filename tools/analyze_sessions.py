#!/usr/bin/env python3
"""Verify and aggregate independent archived PSPPerf sessions."""
import argparse
import hashlib
import io
import json
import re
import statistics
from collections import Counter, defaultdict
from pathlib import Path
from tools.analyze import analyze, PROFILES
from tools.build_manifest import validate, SHA, DIGEST

GROUP_FIELDS = ("environment", "device_id", "model", "firmware", "storage",
                "power", "commit", "sdk_digest", "profile", "storage_input_sha256",
                "eboot_sha256", "build_manifest_present", "cpu_mhz", "bus_mhz")

def digest(data):
    return hashlib.sha256(data).hexdigest()

def load_session(path):
    path = Path(path)
    manifest = json.loads((path/"manifest.json").read_bytes())
    if not isinstance(manifest,dict) or manifest.get("schema") != 1:
        raise ValueError("unknown session manifest schema")
    sid = manifest.get("session_id")
    if not isinstance(sid,str) or sid != path.name:
        raise ValueError("session ID differs from archive directory")
    m = manifest.get("metadata")
    if not isinstance(m,dict):
        raise ValueError("missing archive metadata")
    for key in GROUP_FIELDS[:9]:
        if not isinstance(m.get(key),str) or not m[key].strip():
            raise ValueError("missing metadata: "+key)
    if m["environment"] not in ("hardware","emulator") or path.parent.name != m["environment"]:
        raise ValueError("archive environment mismatch")
    if m["profile"] not in PROFILES:
        raise ValueError("unknown benchmark profile")
    if not re.fullmatch(SHA,m["commit"]) or not re.fullmatch(DIGEST,m["sdk_digest"]):
        raise ValueError("invalid commit or SDK digest")
    if "storage_input_sha256" not in m:
        raise ValueError("storage input identity must be declared")
    storage_hash = m["storage_input_sha256"]
    if storage_hash is not None and (not isinstance(storage_hash,str) or not re.fullmatch(r"[0-9a-f]{64}",storage_hash)):
        raise ValueError("invalid storage input hash")
    raw = (path/"PSPPERF.CSV").read_bytes()
    binary = (path/"EBOOT.PBP").read_bytes()
    csv_hash, eboot_hash = digest(raw), digest(binary)
    if csv_hash != manifest.get("csv_sha256") or eboot_hash != manifest.get("eboot_sha256"):
        raise ValueError("archive CSV or EBOOT hash mismatch")
    build_path = path/"build-manifest.json"
    has_build = "build_manifest_sha256" in manifest
    if has_build != build_path.is_file():
        raise ValueError("build manifest presence mismatch")
    if has_build:
        build_raw = build_path.read_bytes()
        if digest(build_raw) != manifest["build_manifest_sha256"]:
            raise ValueError("build manifest hash mismatch")
        build = validate(json.loads(build_raw),binary)
        if build["commit"] != m["commit"] or build["sdk_image"].split("@",1)[1] != m["sdk_digest"]:
            raise ValueError("build metadata mismatch")
    # Never trust the cached report; reanalyze exact raw bytes.
    report = analyze(io.StringIO(raw.decode("utf-8-sig"),newline=""),
                     m["profile"],storage_hash is not None)
    if report["issues"]:
        raise ValueError("CSV issues: "+"; ".join(report["issues"]))
    if report["missing"]:
        raise ValueError("incomplete session: "+", ".join(report["missing"]))
    clocks = {(s["cpu_mhz"],s["bus_mhz"]) for s in report["summaries"]}
    if len(clocks) != 1 or any(s["n"] != 7 or not s["checksum_stable"] for s in report["summaries"]):
        raise ValueError("mixed clocks or incomplete summaries")
    if not all(c["complete"] for c in report["comparisons"]):
        raise ValueError("incomplete comparison")
    cpu,bus = next(iter(clocks))
    config = {**m,"eboot_sha256":eboot_hash,"build_manifest_present":has_build,
              "cpu_mhz":cpu,"bus_mhz":bus}
    return dict(session_id=sid,csv_sha256=csv_hash,
                configuration={k:config[k] for k in GROUP_FIELDS},report=report)

def stats(values):
    med=statistics.median(values)
    return dict(n=len(values),median=med,mad=statistics.median(abs(v-med) for v in values),
                min=min(values),max=max(values))

def aggregate(root):
    root=Path(root)
    if not root.is_dir():
        raise ValueError("archive root is not a directory")
    sessions, excluded=[],[]
    for env in ("hardware","emulator"):
        for path in sorted((root/env).glob("*")):
            if not path.is_dir():
                continue
            try:
                sessions.append(load_session(path))
            except (OSError,ValueError,TypeError,KeyError) as e:
                excluded.append(dict(path=str(path),reason=str(e)))
    ids=Counter(s["session_id"] for s in sessions)
    hashes=Counter(s["csv_sha256"] for s in sessions)
    groups=defaultdict(list)
    for s in sessions:
        if ids[s["session_id"]]>1 or hashes[s["csv_sha256"]]>1:
            excluded.append(dict(session_id=s["session_id"],reason="duplicate session ID or identical raw CSV; independence not established"))
            continue
        groups[tuple(s["configuration"].values())].append(s)
    output=[]
    for key, members in sorted(groups.items(),key=lambda item:repr(item[0])):
        configuration=dict(zip(GROUP_FIELDS,key))
        storage_signatures = {tuple((t["test"],t["checksum"]) for t in s["report"]["summaries"] if t["test"].startswith("storage_")) for s in members}
        if len(storage_signatures)>1:
            excluded.extend(dict(session_id=s["session_id"],reason="storage checksums disagree within declared configuration") for s in members)
            continue
        timings=defaultdict(list)
        comparisons=defaultdict(list)
        for s in members:
            for t in s["report"]["summaries"]:
                timings[t["test"],t["work_units"]].append(t["median_us"])
            for c in s["report"]["comparisons"]:
                comparisons[c["baseline"],c["candidate"]].append(c["median_ratio"])
        n=len(members)
        output.append(dict(configuration=configuration,n_sessions=n,
            session_ids=[s["session_id"] for s in members],
            status="descriptive_repeated_hardware" if n>=3 and configuration["environment"]=="hardware"
                   else "emulator_only" if configuration["environment"]=="emulator" else "insufficient_sessions",
            timings=[dict(test=k[0],work_units=k[1],session_medians_us=stats(v)) for k,v in sorted(timings.items())],
            comparisons=[dict(baseline=k[0],candidate=k[1],session_median_ratios=stats(v)) for k,v in sorted(comparisons.items())]))
    return dict(schema=1,groups=output,excluded=excluded,
                caveat="Equal-weight session medians, not pooled trials. Three sessions is a minimum descriptive gate, not statistical significance. Metadata and independence remain operator-declared; hashes and unsigned manifests do not prove hardware execution. Never combine emulator and hardware or infer cross-configuration speedups automatically.")

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("root",help="archive root containing hardware/ and emulator/")
    p.add_argument("--output")
    a=p.parse_args()
    report=json.dumps(aggregate(a.root),indent=2,allow_nan=False)+"\n"
    if a.output:
        Path(a.output).write_text(report,encoding="utf-8")
    else:
        print(report,end="")

if __name__=="__main__":
    main()
