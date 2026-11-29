#!/usr/bin/env python3
"""Analyze one PSPPerf 0.5 CSV session. No third-party dependencies."""
import argparse
import csv
import json
import statistics
from collections import defaultdict

FIELDS = ["schema","test","trial","cpu_mhz","bus_mhz","work_units","elapsed_us","checksum"]
PAIRS = [(f"{x}_scalar",f"{x}_vfpu") for x in ("vector_add","vector_dot4","transform4")]
PAIRS += [("ram_vram_cpu","ram_vram_ge"),("ge_copy4_single","ge_copy4_batch"),
          ("ge_sprites_single","ge_sprites_batch"),("ge_cpu_serial","ge_cpu_overlap")]
PAIRS += [(f"pcm_mix_{n}voices_reference",f"pcm_mix_{n}voices_tiled") for n in (1,8,24)]
REQUIRED = {"integer_xorshift","memcpy_1m","fixed_q12_transform3"}
REQUIRED |= {f"chase_{2**i}B" for i in range(10,21)}
REQUIRED |= {x for pair in PAIRS for x in pair}
OPTIONAL = {f"storage_{mode}_{n}B" for mode in ("seq","random") for n in (2048,4096,32768,131072)}

AUDIO = {f"audio_output_{n}_{mode}" for n in (256,1024,2048) for mode in ("first","steady","drain")}

# Exact workloads and deterministic checksums of the schema-1 fixture.
# Storage checksums depend on operator-supplied file contents.
WORK = {"integer_xorshift":2000000,"memcpy_1m":33554432,"fixed_q12_transform3":262144}
CHECK = {"integer_xorshift":3781158709,"memcpy_1m":496,"fixed_q12_transform3":25034762}
for i, checksum in enumerate((45,96,34,1017,483,4636,5651,13401,7266,38861,45489),10):
    WORK[f"chase_{2**i}B"] = 1048576
    CHECK[f"chase_{2**i}B"] = checksum
for prefix, work, checksum in (("vector_add",1048576,1),("vector_dot4",262144,1),
                              ("transform4",262144,1),("ram_vram",8388608,1),
                              ("ge_copy4",8388608,1),("ge_sprites",2048,1),
                              ("ge_cpu",32,4264267730),
                              ("pcm_mix_1voices",65536,3049920005),
                              ("pcm_mix_8voices",65536,1459269962),
                              ("pcm_mix_24voices",65536,4201416277)):
    for name in REQUIRED:
        if name.startswith(prefix+"_"):
            WORK[name], CHECK[name] = work, checksum
for name in OPTIONAL:
    WORK[name] = 1048576
for n in (256,1024,2048):
    for mode, work in (("first",n),("steady",n*16),("drain",1)):
        name = f"audio_output_{n}_{mode}"
        WORK[name], CHECK[name] = work, 0
PIXEL_PAIRS = []
for direction, hashes in (("forward",(265945317,2717827013,3702971845)),
                          ("reverse",(2075949989,1567176805,3723657669))):
    for n, checksum in zip((64,1024,32768),hashes):
        pair=tuple(f"pixel_{direction}_{n}_{mode}" for mode in ("reference","packed"))
        PIXEL_PAIRS.append(pair)
        for name in pair:
            WORK[name], CHECK[name] = 1048576, checksum
PIXEL = {name for pair in PIXEL_PAIRS for name in pair}
assert set(WORK) == REQUIRED | OPTIONAL | AUDIO | PIXEL
SKIP_GROUPS = {
    "storage_skipped": OPTIONAL,
    "ge_transfer_skipped": {name for name in REQUIRED if name.startswith(("ram_vram_","ge_"))},
    "ge_copy4_skipped": {name for name in REQUIRED if name.startswith("ge_copy4_")},
}

PROFILES = ("legacy-0.5", "audio-v1", "pixel-v1")

def analyze(stream, profile=None, storage_expected=None):
    if profile is not None and profile not in PROFILES:
        raise ValueError("unknown benchmark profile")
    pixel_profile = profile == "pixel-v1"
    allowed = PIXEL if pixel_profile else REQUIRED | OPTIONAL | AUDIO
    reader = csv.DictReader(stream)
    if reader.fieldnames != FIELDS:
        raise ValueError("unexpected CSV header")
    rows, issues, skipped = {}, [], []
    invalid = set()
    seen = set()
    for line, row in enumerate(reader, 2):
        try:
            if None in row or any(row[k] is None for k in FIELDS):
                raise ValueError("wrong number of fields")
            name = row["test"]
            schema, trial, cpu, bus, work, us, checksum = (int(row[k]) for k in FIELDS if k != "test")
            if schema != 1 or not name or not 0 <= trial < 7 or not 0 <= checksum <= 0xffffffff:
                raise ValueError("invalid schema, trial or checksum")
            if name.endswith("_skipped"):
                if pixel_profile or name not in SKIP_GROUPS or trial != 0 or any((cpu,bus,work,us,checksum)) or name in skipped:
                    raise ValueError("invalid or duplicate skip marker")
                skipped.append(name)
                continue
            if name.endswith("_failed"):
                base = name[:-7]
                if base not in allowed or any((work,us,checksum)):
                    raise ValueError("invalid failure marker")
                seen.add(base)
                invalid.add((base,trial))
                issues.append(f"{name} trial {trial}")
                continue
            if name not in allowed:
                raise ValueError("unknown test name")
            seen.add(name)
            if work != WORK[name] or (name in CHECK and checksum != CHECK[name]):
                invalid.add((name,trial))
                raise ValueError("unexpected workload or checksum")
            if min(cpu,bus,work) <= 0 or us < 0 or (us == 0 and name not in AUDIO):
                raise ValueError("nonpositive clock, workload or duration")
            key = (name,trial)
            if key in rows:
                invalid.add(key)
                raise ValueError("duplicate test/trial")
            rows[key] = (cpu,bus,work,us,checksum)
        except (ValueError,TypeError) as e:
            issues.append(f"line {line}: {e}")
    for marker in skipped:
        if seen & SKIP_GROUPS[marker]:
            issues.append(f"{marker}: contradicts recorded tests")
            invalid.update(key for key in rows if key[0] in SKIP_GROUPS[marker])
    for key in invalid:
        rows.pop(key,None)
    names = {name for name,_ in rows}
    groups = defaultdict(list)
    for (name,trial),(cpu,bus,work,us,checksum) in rows.items():
        groups[name,cpu,bus,work].append((trial,us,checksum))
    summaries = []
    for (name,cpu,bus,work),samples in sorted(groups.items()):
        durations = [s[1] for s in samples]
        median = statistics.median(durations)
        stable = len({s[2] for s in samples}) == 1
        if not stable:
            issues.append(f"{name}: inconsistent checksums")
        summaries.append(dict(test=name,cpu_mhz=cpu,bus_mhz=bus,work_units=work,n=len(samples),
            median_us=median,mad_us=statistics.median(abs(x-median) for x in durations),
            min_us=min(durations),max_us=max(durations),checksum_stable=stable,
            checksum=samples[0][2] if stable else None))
    if profile == "legacy-0.5" and seen & AUDIO:
        issues.append("audio rows contradict legacy profile")
    if storage_expected is False and seen & OPTIONAL:
        issues.append("storage rows contradict declared absence of input")
    if storage_expected is True and "storage_skipped" in skipped:
        issues.append("storage skipped despite declared input")
    expected = REQUIRED | (OPTIONAL if storage_expected is True or seen & OPTIONAL else set()) | (AUDIO if profile == "audio-v1" or seen & AUDIO else set())
    if pixel_profile:
        expected = PIXEL
        if storage_expected is True:
            issues.append("pixel profile does not use a storage fixture")
    missing = {name:[i for i in range(7) if (name,i) not in rows] for name in sorted(expected)}
    missing = {k:v for k,v in missing.items() if v}
    comparisons = []
    for baseline,candidate in (PIXEL_PAIRS if pixel_profile else PAIRS):
        ratios, reasons = [], []
        clocks = set()
        checksums = set()
        for i in range(7):
            a,b = rows.get((baseline,i)),rows.get((candidate,i))
            if a is None or b is None:
                reasons.append(f"trial {i}: missing")
                continue
            if a[:3] != b[:3] or a[4] != b[4]:
                reasons.append(f"trial {i}: clock/work/checksum mismatch")
                continue
            clocks.add(a[:3])
            checksums.add(a[4])
            ratios.append(a[3]/b[3])
        if len(clocks)>1 or len(checksums)>1:
            reasons.append("configuration or checksum changed across trials")
        complete = len(ratios)==7 and not reasons and not issues
        comparisons.append(dict(baseline=baseline,candidate=candidate,matched=len(ratios),
            median_ratio=statistics.median(ratios) if complete else None,
            min_ratio=min(ratios) if complete else None,max_ratio=max(ratios) if complete else None,
            complete=complete,reasons=reasons))
    return dict(summaries=summaries,comparisons=comparisons,missing=missing,issues=issues,skipped=skipped,
                caveat="Single session, provenance not verified; ratios are descriptive, not proof of hardware speedup.")

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("csv")
    parser.add_argument("--profile", choices=PROFILES)
    parser.add_argument("--output",help="write JSON report instead of stdout")
    args=parser.parse_args()
    with open(args.csv,encoding="utf-8-sig",newline="") as stream:
        result=analyze(stream,args.profile)
    report=json.dumps(result,indent=2,allow_nan=False)
    if args.output:
        with open(args.output,"w",encoding="utf-8") as out:
            out.write(report+"\n")
    else:
        print(report)
if __name__=="__main__":
    main()
