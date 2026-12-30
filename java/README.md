# JAVA Computers cdparanoia development 0.1

Independent development branch of Xiph cdparanoia III 10.2, based on the
Debian optical media team's imported source and patch history. Existing GPL
and LGPL licenses and authorship remain in place. Linux only in this build.

## Changes

- Correct Linux SG_IO host/driver status and exact audio transfer residual
  checking; failed ioctl results are valid transport error codes.
- Preserve ioctl errno and detect disconnected targets without issuing further
  reset/read commands. Propagate device loss out of the paranoia read loop.
- Fix skipped-sector detection when stderr is redirected or quiet; strict
  `-X` fails the current track and returns nonzero rather than reporting success.
- Propagate final output flush/close errors and fail a partial batch rather than
  mark it complete. Already completed tracks are retained.
- Refuse to truncate long output paths.
- Optional `--java-progress` emits JSON lines on stderr, at most four regular
  updates per second plus track boundaries. It reports accepted output sectors,
  not instantaneous optical bus throughput. Final track_done follows close.
- Original secure overlap/error-correction behavior is retained. No drive
  firmware, root setup, FFmpeg or system utility modifications.

## Build and install

```sh
git clone --branch java-dev https://github.com/vanastasis/cdparanoia.git
cd cdparanoia
sh java/build.sh --install
~/.local/bin/cdparanoia-java -V
/usr/bin/cdparanoia -V
```

Linux prerequisites: Git, POSIX shell, C compiler and development headers,
make, binutils, patch, tar, coreutils and Python 3 (tests only). The builder
uses the checked-in configure script and applies all Debian patches in an
isolated temporary directory. It does not change APT packages or invoke sudo.
It statically links the binary so no replacement shared libraries are
installed. Each build records its Git commit and SHA-256.

Use the existing Movie & Music Ripper GUI with the experimental engine:

```sh
sh java/launch-ripper.sh "/path/to/Movie & Music Ripper.py"
```

This changes PATH only inside that GUI process; it uses the private binary
installed at `~/.local/share/java-cdparanoia/bin/cdparanoia`. Launch the GUI
normally to use the original engine. The initial GUI version reads tracks
one at a time; switching to continuous secure batch extraction requires a
later GUI integration change. cdparanoia already supports continuous reads
with `-B` (one process per disc, with separate track files). Keep quick mode
off for bridges that have previously disconnected. Do not switch firmware
settings or force higher speeds to compensate.

## Benchmark and acceptance criteria

1. Record the stock version and baseline results on the same discs and drives.
2. Query all drives before extracting. Start with one SATA drive, then one
   USB drive, then all four in parallel. Record elapsed time, track lengths,
   transport errors, failures and disconnects.
3. Compare exact decoded PCM from matching tracks and sample offsets. A
   successful FLAC encode alone does not establish disc-read accuracy.
4. Test a damaged disc and recoverable read error; no skip, false success,
   or endless retry. Test controlled disconnection after stopping other jobs.
5. For manual per-disc continuous batch benchmarking, select an empty scratch
   directory, use a writable output path and run the isolated executable
   with `-d DEVICE -S 48 -z20 -X --java-progress -B -- 1-`.
   The bounded retry option permits a failed sector to produce a nonzero exit
   with -X, so the caller can retry the affected track at reduced speed.
6. Only after the stock comparison and hardware tests pass should the GUI
   default to this experimental reader. Windows support, continuous batch GUI
   integration and independently verified disc accuracy remain follow-ups.

Automated tests in `java/tests` cover synthetic SG_IO results, quiet skip
detection, buffered output failure, bounded progress, CLI version and invalid
device behavior. They do not represent live optical hardware validation.
