# PSPPerf 0.1 — experimental prototype
Independent PSP performance toolkit for reproducible measurements. No hardware results yet.

## Build
Use PSPSDK (make) or the build workflow, which also runs host correctness tests and uploads EBOOT.PBP. The Docker tag is mutable; pin its digest before collecting comparative datasets.

## Run
Copy EBOOT.PBP to PSP/GAME/PSPPerf/ on internal or external storage. Launch from XMB. Wait for seven trials; press CROSS to exit. Retrieve PSPPERF.CSV from the application working directory. Running again overwrites the previous CSV: copy it first. No clock changes, kernel patches or raw storage writes are performed.

## Method
Record model, firmware, power source, storage and SDK image digest separately. Run three sessions per configuration; retain raw samples, compare medians and dispersion, and reject comparisons across differing CPU/bus clocks. The xorshift benchmark measures a dependent integer workload, not total CPU throughput. memcpy measures effective copy throughput, not raw DRAM bandwidth; work_units counts bytes copied, not bus traffic. PPSSPP results are for functional smoke tests only. CSV timing uses microseconds. Integer checksum should be constant; memcpy checksum should be 496. No real hardware timings have been collected.

## Roadmap
1. Confirm EBOOT build and real PSP operation; improve metadata and timestamped output.
2. Add cache-size sweep and read-only storage tests.
3. Scalar vs VFPU kernels with numeric validation.
4. GPU transfers and rendering, audio latency, Media Engine feasibility.
5. Integrate only measured improvements into PSX-P Revival.

## References
- https://github.com/pspdev/pspsdk
- https://pspdev.github.io/installation/docker.html
- https://pspdev.github.io/pspsdk/group__ThreadMan.html

## Cache sweep (0.2 experimental)
Dependent indexed loads through a deterministic single-cycle permutation, 1 KiB to 1 MiB in powers of two. Seven repetitions of 1,048,576 loads per size after a full traversal. Divide elapsed_us by work_units and multiply by 1000 for ns/load. Checksums must agree within each size. The result includes loop overhead, address calculation and cache/TLB effects; it is not a direct measurement of intrinsic cache latency. No cache invalidation or privileged operations. Compare identical clocks and builds.
