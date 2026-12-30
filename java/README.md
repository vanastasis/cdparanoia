# JAVA Computers cdparanoia development 0.2

This Linux-only development branch builds on the independent Xiph
cdparanoia III 10.2 / Debian-based JAVA 0.1 patch series. Original licensing
and authorship are retained. The java-dev branch remains the 0.1 baseline.

## What's new

- Optional adaptive mode retains a smaller SCSI audio request size after
  transport/size errors, cautiously increasing after 256 clean reads, never
  exceeding the drive-sensed ceiling or 27 sectors.
- Requested speed starts at the chosen limit (GUI default 48x). Repeated
  transport/read corrections trigger 16x, 8x, then 4x. The drive may decline
  speed commands. There is no automatic speed increase within a disc.
- Optional request-size ceiling (1–27 sectors; no larger than sensed size).
- JSON diagnostics at reader and track boundaries, including read commands,
  raw sectors (including overlap/rereads), corrections, skips and speed
  changes. Output progress still counts accepted sectors only.
- Retains strict skip failure, flush checks, device-loss handling, bounded
  retries and secure overlap. Does not change drive firmware or disable
  correction. No guarantee of avoiding hardware USB failures.

## Update and install without root

From the existing clone:

```sh
cd ~/opt/cdparanoia
git fetch origin
git switch --track origin/java-next
sh java/build.sh --install
~/.local/bin/cdparanoia-java -V
/usr/bin/cdparanoia -V
```

If already on java-next, use `git pull --ff-only` instead of switch.
The isolated static build uses the committed patch series, tests before
installing, records the commit and SHA-256, and preserves the existing
0.1 binary at ~/.local/bin/cdparanoia-java-0.1 if present. It installs 0.2
at ~/.local/bin/cdparanoia-java and cdparanoia-java-0.2. No APT, sudo, system
cdparanoia, FFmpeg or shared library changes. Default compiler optimisation
is -O2; optional JAVA_OPT=O3 is for a separate benchmark, not the default.
JOBS=16 selects parallel compilation, not optical-drive concurrency.

Movie & Music Ripper 0.3.9 supports the versioned baseline and current
JAVA reader, or Original (stock binary). Keep quick mode off on unstable
bridges. Start with the same discs, drive mapping and output destination
as the baseline. Use continuous secure mode.

## Acceptance

1. Test one SATA, one USB, then four simultaneous drives (same media).
2. Record reader time, full job time, retries and diagnostics, USB failures,
   and verify every FLAC against its source PCM before deleting WAVs.
3. Compare the same drive, disc, track selection and source PCM SHA-256
   between 0.1 and 0.2. This is cross-run agreement, not independent
   AccurateRip verification.
4. Test a scratched disc separately. A skip or fatal output/disconnect error
   must not be reported as completed. A recovered transport warning may be
   accepted only when the strict reader returns success and exact output.
5. Check the kernel log for USB resets/disconnects. Do not force UAS, change
   DIP switches or alter kernel settings based on this benchmark alone.

Automated tests cover synthetic SG_IO results, adaptive cap and speed
transitions, strict skip flag, write/flush errors, JSON diagnostics/progress,
invalid request caps, version and missing drive. Real optical hardware and
Windows remain unvalidated. AccurateRip drive-offset/reference integration
is not implemented in this release.
