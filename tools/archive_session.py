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
from tools.build_manifest import validate

def archive(csv_path, eboot_path, root, metadata, build_manifest_path=None):
    metadata = dict(metadata)
    binary = Path(eboot_path).read_bytes()
    build_raw = None
    if build_manifest_path is not None:
        build_raw = Path(build_manifest_path).read_bytes()
        build = validate(json.loads(build_raw), binary)
        for key, value in (("commit", build["commit"]), ("sdk_digest", build["sdk_image"].split("@", 1)[1])):
            if metadata.get(key) is not None and metadata[key] != value:
                raise ValueError("declared metadata differs from build manifest: " + key)
            metadata[key] = value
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
    report=analyze(io.StringIO(raw.decode("utf-8-sig"),newline=""))
    now=datetime.now(timezone.utc)
    session_id=now.strftime("%Y%m%dT%H%M%SZ")+"-"+uuid.uuid4().hex
    target=Path(root)/metadata["environment"]/session_id
    target.mkdir(parents=True,exist_ok=False)
    manifest={"schema":1,"session_id":session_id,"archived_utc":now.isoformat(),
              "metadata":dict(metadata),"provenance":"operator-declared, not independently verified",
              "csv_sha256":hashlib.sha256(raw).hexdigest(),
              "eboot_sha256":hashlib.sha256(binary).hexdigest()}
    if build_raw is not None:
        manifest["build_manifest_sha256"] = hashlib.sha256(build_raw).hexdigest()
        manifest["build_manifest_status"] = "EBOOT hash and declared build fields matched; unsigned"
        (target/"build-manifest.json").write_bytes(build_raw)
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
    p.add_argument("--build-manifest",help="unsigned CI build manifest accompanying EBOOT")
    p.add_argument("--commit")
    p.add_argument("--sdk-digest")
    for key in ("model","firmware","storage","power"):
        p.add_argument("--"+key,required=True)
    a=vars(p.parse_args())
    paths=[a.pop(k) for k in ("csv","eboot","root")]
    build_manifest = a.pop("build_manifest")
    print(archive(*paths,a,build_manifest))

if __name__=="__main__":
    main()
