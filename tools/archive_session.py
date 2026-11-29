#!/usr/bin/env python3
"""Archive one session without overwriting existing evidence."""
import argparse
import hashlib
import io
import json
import re
import uuid
from datetime import datetime, timezone
from pathlib import Path
from tools.analyze import analyze

def archive(csv_path, eboot_path, root, metadata):
    required=("environment","model","firmware","storage","power","commit","sdk_digest")
    if any(not isinstance(metadata.get(k),str) or not metadata[k].strip() for k in required):
        raise ValueError("missing metadata")
    if metadata["environment"] not in ("hardware","emulator"):
        raise ValueError("environment must be hardware or emulator")
    if not re.fullmatch(r"[0-9a-f]{40}",metadata["commit"]):
        raise ValueError("commit must be full lowercase Git SHA")
    if not re.fullmatch(r"sha256:[0-9a-f]{64}",metadata["sdk_digest"]):
        raise ValueError("SDK digest must be pinned")
    raw=Path(csv_path).read_bytes()
    binary=Path(eboot_path).read_bytes()
    report=analyze(io.StringIO(raw.decode("utf-8-sig"),newline=""))
    now=datetime.now(timezone.utc)
    session_id=now.strftime("%Y%m%dT%H%M%SZ")+"-"+uuid.uuid4().hex
    target=Path(root)/metadata["environment"]/session_id
    target.mkdir(parents=True,exist_ok=False)
    manifest={"schema":1,"session_id":session_id,"archived_utc":now.isoformat(),
              "metadata":dict(metadata),"provenance":"operator-declared, not independently verified",
              "csv_sha256":hashlib.sha256(raw).hexdigest(),
              "eboot_sha256":hashlib.sha256(binary).hexdigest()}
    (target/"PSPPERF.CSV").write_bytes(raw)
    (target/"EBOOT.PBP").write_bytes(binary)
    (target/"report.json").write_text(json.dumps(report,indent=2)+"\n",encoding="utf-8")
    (target/"manifest.json").write_text(json.dumps(manifest,indent=2)+"\n",encoding="utf-8")
    return target

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("csv")
    p.add_argument("eboot")
    p.add_argument("--root",default="sessions")
    p.add_argument("--environment",required=True,choices=["hardware","emulator"])
    for key in ("model","firmware","storage","power","commit","sdk-digest"):
        p.add_argument("--"+key,required=True)
    a=vars(p.parse_args())
    paths=[a.pop(k) for k in ("csv","eboot","root")]
    print(archive(*paths,a))

if __name__=="__main__":
    main()
