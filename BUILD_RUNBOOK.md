# GT-S7560 (kylessopen) CM13 build and bring-up runbook

**UNBUILT / UNVERIFIED.** Target: `cm_kylessopen-userdebug`, Android 6.0.1, 32-bit ARM. The selected graphics experiment is a separate, default-off HWC 1.0 module; GLES/framebuffer passthrough remains the baseline when off. See [HWC_DESIGN.md](HWC_DESIGN.md). SELinux is permissive in the current source snapshot. Mesa softpipe is a diagnostic fallback only.

**HWC decision (SOURCE-ONLY):** package the minimal CPU-copy HWC 1.0 described in `HWC_DESIGN.md`, default off through `debug.kyle.hwc`. The proposed MDP3.03 CAF copybit drain path was rejected because interrupted PPP completion can strand the IRQ wait without a userspace error result. Keep `TARGET_NO_HW_VSYNC := true` and three framebuffers. No MDP blit path is enabled.

Source milestones on the current `cm-13.0` branch: Stage 2 `03c6dc0`, Stage 3 `8424cd5`, initial Stage 4 review `c49638d`, [22-ELF ledger](BLOB_ELF_IMPORTS.md) `6746913`, [SDK-23 bionic patch](device/samsung/kylessopen/patches/bionic-adreno200-textrels.patch) `4fd4cba`, reference study `46f4f63`, reference table `b4cc650` and display evidence `ce70648`. The earlier ids `628e288`, `3173d80`, `8f5e60e`, `217de01` and `f9054eb` belonged to a pre-rebase local branch whose objects were lost when the root `.git` was deleted and restored from `origin` on 2026-12-13; they are not fetchable from GitHub. Those trees were verified identical before the loss, and the current ids above are authoritative. Compare trees, not ids. The independent KarmaKernel `cm13-port` is at `843ead6e` (tree `69f765c9cafc62df3898a6e07274ae10db059b70`, the same tree as the older `6037f0eb`). Record the actual port, kernel and platform commits for each build. Commands below run on the host or the handset as indicated; the build itself runs in the container.

## 1. Build host, disk and source placement

**Current plan: the owner's PC.** CachyOS (Arch-based), 13th-gen i7, 16 GiB RAM, 576 GB NVMe, root btrfs with about **62 GiB free**. `repo` runs on the host; Docker only runs the build. The handset is always reached from the host (ADB/Heimdall); the container has no USB.

### 1.1 Disk reality check

`/home`, `/` and `/srv` are the same btrfs filesystem (`/dev/nvme0n1p2`, subvolumes), so `/srv/android` competes with everything under `/home`. Check before writing anything:

```bash
mkdir -p /srv/android
df -h /srv/android
df -i /srv/android
sudo btrfs filesystem usage -h / 2>/dev/null | head -20
```

Realistic budget for this tree (shallow, trimmed sync; single `out`; no ccache):

| Item | Estimate |
| --- | ---: |
| `.repo` (shallow git objects, ~460 projects) | 4–6 GiB |
| working tree | 7–9 GiB |
| `out/` (intermediates, Jack, images) | 18–25 GiB |
| Docker image + apt cache | 1.5–2 GiB |
| logs, archives, resolved manifest | ~1 GiB |
| **total** | **32–43 GiB** |

**Verdict: it fits in 62 GiB with roughly 19–30 GiB headroom, and it does not fit if you add ccache, a second `OUT_DIR`, a second product or a full history sync.** Stop and free space if `df -h /srv/android` shows less than **45 GiB** available. Do not use the 57 GB NTFS disk (`sda1`) for source: NTFS loses permissions and case behaviour, and Android's build breaks on it.

`zram0` already provides 15.3 GiB of compressed swap; a swap *file* is optional. If you add one, subtract its size from the budget. To stop btrfs from copy-on-writing the build tree (saves space and fragmentation), run this **before** the tree exists:

```bash
sudo chattr +C /srv/android
```

### 1.2 `repo` on the host, Docker for the build only

The current `repo` launcher requires Python 3.6+, Ubuntu 16.04 has 3.5, and modern `repo` intentionally refuses old interpreters. The host has Python 3.14, so run `repo init`/`repo sync` on CachyOS and use the container only for `make`.

```bash
sudo pacman -S --needed repo git curl rsync
repo --version   # Launcher ... [repo 2.x]
```

If `repo` is not packaged, install the launcher per-user instead: `mkdir -p ~/bin && curl -fsSL https://storage.googleapis.com/git-repo-downloads/repo -o ~/bin/repo && chmod +x ~/bin/repo` (add `~/bin` to `PATH`).

### 1.3 Build container (no source inside, only toolchain)

`ubuntu:16.04` repositories now live on `old-releases.ubuntu.com`, so the Dockerfile rewrites the sources first. It installs `python` (which is 2.7 on 16.04) as well as `python2.7`, so `python --version` works for the CM13 build tools.

```bash
mkdir -p ~/docker/cm13
cat > ~/docker/cm13/Dockerfile <<'EOF'
FROM ubuntu:16.04
RUN sed -i 's|archive.ubuntu.com|old-releases.ubuntu.com|g; s|security.ubuntu.com|old-releases.ubuntu.com|g' /etc/apt/sources.list \
 && apt-get update \
 && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends \
      build-essential git gnupg flex bison gperf curl zip unzip rsync bc cpio file \
      libxml2-utils xsltproc gcc-multilib g++-multilib libc6-dev-i386 \
      lib32z1-dev lib32ncurses5-dev libncurses5-dev zlib1g-dev libssl-dev \
      libgl1-mesa-dev libx11-dev liblz4-tool openjdk-8-jdk python python2.7 \
 && rm -rf /var/lib/apt/lists/*
ENV LANG=C.UTF-8
EOF
docker build -t cm13build:16.04 ~/docker/cm13
```

Run it **as your own UID** so files under `/srv/android` remain yours:

```bash
docker run --rm -it -u "$(id -u):$(id -g)" -e HOME=/tmp \
  -v /srv/android:/srv/android -w /srv/android/cm13 cm13build:16.04 bash
```

Inside the container verify the toolchain once: `java -version` (1.8), `python --version` (2.7), `gcc --version`.

### 1.4 Trim manifest (audited against the build system)

Every line below was checked against the `cm-13.0` `default.xml` (493 projects) and the CM13 `build` makefiles. **Kept on purpose:** `prebuilts/clang/linux-x86/host/3.6` (`build/core/clang/config.mk` sets `LLVM_PREBUILTS_PATH := prebuilts/clang/$(BUILD_OS)-x86/host/$(LLVM_PREBUILTS_VERSION)/bin`, `BUILD_OS=linux`), `prebuilts/gcc/linux-x86/arm/arm-eabi-4.8` (our `KERNEL_TOOLCHAIN`), `prebuilts/gcc/linux-x86/arm/arm-linux-androideabi-4.9` (`TARGET_linux-arm.mk`), `prebuilts/gcc/linux-x86/host/x86_64-linux-glibc2.15-4.8` (`HOST_linux-x86_64.mk`), `prebuilts/sdk` (contains `tools/jack-admin` and the SDK jars), `prebuilts/misc`, `prebuilts/devtools`, `development` and `sdk` (referenced from `build/core/main.mk` / `envsetup.sh`; kept because their absence is not worth the risk), `external/mesa3d` and `external/selinux`. **Removed only where a makefile proves Linux/ARM never uses it.**

```xml
<?xml version="1.0" encoding="UTF-8"?>
<manifest>
  <!-- Product trees for the emulator and other boards; none is included by cm_kylessopen. -->
  <remove-project name="device/generic/mini-emulator-arm64" />
  <remove-project name="device/generic/mini-emulator-armv7-a-neon" />
  <remove-project name="device/generic/mini-emulator-mips" />
  <remove-project name="device/generic/mini-emulator-x86" />
  <remove-project name="device/generic/mini-emulator-x86_64" />
  <remove-project name="device/generic/qemu" />
  <remove-project name="device/generic/x86" />
  <remove-project name="device/generic/x86_64" />
  <remove-project name="LineageOS/android_device_generic_arm64" />
  <remove-project name="LineageOS/android_device_generic_goldfish" />
  <remove-project name="LineageOS/android_device_generic_mips" />
  <remove-project name="LineageOS/android_device_google_atv" />
  <!-- Non-Linux host prebuilts; HOST_OS=linux and BUILD_OS=linux here. -->
  <remove-project name="platform/prebuilts/gcc/darwin-x86/aarch64/aarch64-linux-android-4.9" />
  <remove-project name="platform/prebuilts/gcc/darwin-x86/arm/arm-eabi-4.8" />
  <remove-project name="platform/prebuilts/gcc/darwin-x86/arm/arm-linux-androideabi-4.9" />
  <remove-project name="platform/prebuilts/gcc/darwin-x86/host/i686-apple-darwin-4.2.1" />
  <remove-project name="platform/prebuilts/gcc/darwin-x86/mips/mips64el-linux-android-4.9" />
  <remove-project name="platform/prebuilts/gcc/darwin-x86/x86/x86_64-linux-android-4.9" />
  <remove-project name="platform/prebuilts/clang/darwin-x86/host/3.6" />
  <remove-project name="platform/prebuilts/python/darwin-x86/2.7.5" />
  <!-- Target compilers for arches this build never targets (TARGET_ARCH=arm only). -->
  <remove-project name="platform/prebuilts/gcc/linux-x86/aarch64/aarch64-linux-android-4.9" />
  <remove-project name="platform/prebuilts/gcc/linux-x86/mips/mips64el-linux-android-4.9" />
  <remove-project name="platform/prebuilts/gcc/linux-x86/x86/x86_64-linux-android-4.9" />
  <remove-project name="platform/prebuilts/gcc/linux-x86/host/x86_64-w64-mingw32-4.8" />
  <!-- Emulator payloads and the device CTS suite. -->
  <remove-project name="platform/prebuilts/android-emulator" />
  <remove-project name="platform/prebuilts/qemu-kernel" />
  <remove-project name="platform/cts" />
</manifest>
```

The XML above makes no claim about saving a specific amount: expect the shallow sync to be roughly **8–11 GiB**, but treat that as an estimate.

The stock Adreno build later needs `libstlport`. Add this project now so one sync gets it; it is small:

```xml
<project path="external/stlport" name="SlimRoms/android_external_stlport" revision="mm6.0" />
```

The default remote is `github` with `fetch=".."`, which resolves `name` to `https://github.com/<name>`; `SlimRoms/android_external_stlport` therefore resolves correctly without adding a remote.

### 1.5 Final ordered command list

`[data]` marks commands that consume the 20 GB plan. The sync is resumable: rerun the same command after a stop, disconnect or power loss; do not add `--force-sync`.

```bash
# 1 [no data] Disk check. Proceed only if >= 45 GiB available.
mkdir -p /srv/android && df -h /srv/android && df -i /srv/android
sudo chattr +C /srv/android

# 2 [data ~0.6-1 GB] Build the toolchain image (or start this in parallel with 3-5).
docker build -t cm13build:16.04 ~/docker/cm13

# 3 [no data] Install repo on the host if missing.
sudo pacman -S --needed repo git curl rsync

# 4 [data ~10-30 MB] Fetch only the manifest, no project history.
mkdir -p /srv/android/cm13 && cd /srv/android/cm13
repo init -u https://github.com/LineageOS/android -b cm-13.0 \
  --depth=1 --no-clone-bundle --no-tags

# 5 [no data] Write .repo/local_manifests/trim.xml (section 1.4 + the stlport project).
mkdir -p .repo/local_manifests
$EDITOR .repo/local_manifests/trim.xml

# 6 [no data] Validate names and count without fetching projects.
repo manifest -o /tmp/resolved.xml && grep -c '<project ' /tmp/resolved.xml

# 7 [data ~8-11 GiB, resumable] Sync. Rerun if interrupted.
repo sync -c -j4 --no-tags --no-clone-bundle 2>&1 | tee /srv/android/sync.log

# 8 [no data] Verify the pieces the build actually needs.
test -x prebuilts/clang/linux-x86/host/3.6/bin/clang
test -x prebuilts/gcc/linux-x86/arm/arm-eabi-4.8/bin/arm-eabi-gcc
test -x prebuilts/gcc/linux-x86/host/x86_64-linux-glibc2.15-4.8/bin/x86_64-linux-g++
test -f external/stlport/Android.mk
test -f build/core/main.mk
echo SOURCE_OK

# 9 [no data] Build (section 3) inside the container from step 1.3.
```

`repo manifest -o` parses the local manifest locally and fails immediately on a wrong `<remove-project>` name, so step 6 is the typo gate; it does not download projects. `repo sync` itself also aborts before fetching if the manifest is invalid.

### 1.6 Use the existing baseline tree without modifying it

`/srv/android/cm13` is the owner's active baseline checkout. Do not copy into it,
run `rsync --delete` against it, replay snapshots into it, or otherwise modify
it as part of this handoff. Build from its current state. Use an isolated
temporary clone to validate source replay and installation procedures.

```bash
TOP=/srv/android/cm13
HANDOFF="$HOME/kylessopen-cm13"
DUMP="$HOME/kylessopen-s7560"          # existing offline dump with system/ at its root
RECORD=/srv/android/build-records/first-trial
KERNEL_SRC="$TOP/kernel/samsung/kylessopen"
CHECK=/tmp/opencode/kylessopen-stage3.LVTa8K/check-protected.sh
mkdir -p "$RECORD"

# Read-only provenance check. Do not copy, clean, or replay into this checkout.
git -C "$TOP" status --short --branch
git -C "$KERNEL_SRC" rev-parse 'HEAD^{tree}'

```

`$CHECK` was a `/tmp` path and may be gone after a reboot. Recreate it from the [protected hash table](PORTING_NOTES.md#user-changes-must-be-preserved) as shown in section 2 before building. Do not replace the device tree or kernel in the active baseline checkout as part of this handoff.

`SOURCE_SET_2026-12-17.md` records the platform snapshots and base commits.
Replay them only in an isolated temporary clone at those base commits. Do not
run the replay script against `/srv/android/cm13`. Preserve the separate kernel
worktree state described there; do not apply the MAX17048 `0009` proposal.

Run the following only from the isolated temporary clone, never from the
owner's baseline tree:

```bash
cd "$TEMP_CLONE"
tools/replay-source-snapshots.sh --verify "$TEMP_CLONE"
```

## 2. Kernel provenance and Stage 3 replay

The original baseline is `890f44ee69ce5bc5a9a46e8d2ab248931ef4d19d`, with tree `60e73b9367df5feb1c8e55e3f5a0cda2a875b34a`. The exported patches are ordered as follows. Matching tree IDs verify the code even if `git am` assigns different commit IDs here.

| Patch | Original commit | Expected tree |
| --- | --- | --- |
| `0001` policy v27 object defaults | `15a19984` | `8dc2de6553383c965af33f615a85efcc7ba7694d` |
| `0002` policy v28 type defaults | `8add0a75` | `1635f8e6f9e609e2f30a24ab2b6d4c1082bf84b3` |
| `0003` policy v29 constraint type names | `0b23db9a` | `6011be46d6862ababe37986fbc450c3d66594e13` |
| `0004` Android v30 ioctl operations | `e4b592a7` | `34e6be1e1d88b2fc53caf91524553c3e5122c62f` |
| `0005` Binder LSM | `a1025b1a` | `3abe328ae4e2edcc51a19d18b3f6a8d767162d57` |
| `0006` CM13 defconfig | `6037f0eb` (now `843ead6e` on `cm13-port`) | `69f765c9cafc62df3898a6e07274ae10db059b70` |

From the kernel root, run `sh /tmp/opencode/kylessopen-stage3.LVTa8K/check-protected.sh ../../../PORTING_NOTES.md`. If it is missing, recreate it at that path from the [protected hash table](PORTING_NOTES.md#user-changes-must-be-preserved). Use it before replay, immediately after **every** kernel commit, and before building. Stop and report any mismatch to the owner. The three checks that passed during the static review are:

| Kernel path | SHA-256 |
| --- | --- |
| `drivers/input/touchscreen/melfas_ts.c` | `af0cf04535d7de03f02ea54d9ab778c24ef1c416b1301c1fd39730241164da6f` |
| `arch/arm/mach-msm/acpuclock-7201.c` | `bd64e5d55481615f86b4c17f8d41b769d39509261cb62bd5609976b336b44ed3` |
| `arch/arm/mach-msm/Kconfig` | `3c0b03bdd3f570cd3b7088a2eb1fa4d6fadf1916dd1a411867d1f654b18f9506` |

```bash
CHECK=/tmp/opencode/kylessopen-stage3.LVTa8K/check-protected.sh
if [ ! -f "$CHECK" ]; then
    mkdir -p "$(dirname "$CHECK")" || exit 1
    cat > "$CHECK" <<'SH'
#!/bin/sh
set -eu
checksums=$(awk -F'`' '
    $2 == "drivers/input/touchscreen/melfas_ts.c" ||
    $2 == "arch/arm/mach-msm/acpuclock-7201.c" ||
    $2 == "arch/arm/mach-msm/Kconfig" { print $4 "  " $2; count++ }
    END { if (count != 3) exit 1 }
' "$1")
printf '%s\n' "$checksums" | sha256sum --check --strict
SH
fi
```

If the Stage 3 tip was supplied, verify the clean checkout, its expected tree and the hashes and skip replay. If only the baseline was supplied, run the following with a configured local Git committer. On a conflict save `git am --show-current-patch` and `git status`; abort that replay with `git am --abort` rather than force-applying to a different base.

```bash
(
    set -eu
    export LC_ALL=C
    cd "$KERNEL_SRC"
    test "$(git rev-parse --show-toplevel)" = "$PWD"
    test -z "$(git status --porcelain)"
    test "$(git rev-parse HEAD)" = 890f44ee69ce5bc5a9a46e8d2ab248931ef4d19d
    sh "$CHECK" ../../../PORTING_NOTES.md
    git checkout -b cm13-port-replay
    patches=("$TOP"/kernel-patches/000[1-6]-*.patch)
    trees=(8dc2de6553383c965af33f615a85efcc7ba7694d
           1635f8e6f9e609e2f30a24ab2b6d4c1082bf84b3
           6011be46d6862ababe37986fbc450c3d66594e13
           34e6be1e1d88b2fc53caf91524553c3e5122c62f
           3abe328ae4e2edcc51a19d18b3f6a8d767162d57
           69f765c9cafc62df3898a6e07274ae10db059b70)
    test "${#patches[@]}" -eq "${#trees[@]}"
    for index in "${!patches[@]}"; do
        git apply --check "${patches[$index]}"
        git am "${patches[$index]}"
        sh "$CHECK" ../../../PORTING_NOTES.md
        test "$(git rev-parse 'HEAD^{tree}')" = "${trees[$index]}"
    done
    git log -7 --format='%H %T %s' > "$RECORD/kernel-commits.txt"
)
```

## 3. Offline firmware and exact build targets

From `$TOP`, extract from a provisioned dump with `system/` at its root. The two Yamato files are the entire active proprietary list. Confirm the generated makefile and the hashes in the selected extraction set:

```bash
cd "$TOP"
device/samsung/kylessopen/extract-files.sh "$DUMP" || exit 1
python3 device/samsung/kylessopen/tools/patch_camera_blobs.py \
    "$TOP/vendor/samsung/kylessopen" || exit 1
VENDOR_MK=vendor/samsung/kylessopen/kylessopen-vendor.mk
test -s "$VENDOR_MK" || exit 1
FIRMWARE_DIR="$(dirname "$(readlink -f "$VENDOR_MK")")/system/etc/firmware"
(
    cd "$FIRMWARE_DIR" || exit 1
    sha256sum --check --strict <<'SUMS'
28272f52d06aa44f7e2d624de7187755c8215a054d3c8e8e6d0656cd9ab13540  yamato_pfp.fw
3237f5347bec0a00db475933f39724099aa8a96bc571c49a6df0b132c002cd36  yamato_pm4.fw
SUMS
) || exit 1
```

The expanded `proprietary-files.txt` also extracts the RIL/QMI and camera
dependency files. `setup-makefiles.sh` rejects duplicate destination paths. The
source-built `rild`, `libbt-vendor`, and `libcamsh` are product modules; Camera2
is inherited from `generic_no_telephony.mk`. Confirm these makefile providers
after extraction with the checks in `SOURCE_SET_2026-12-17.md`.

Start with a fresh, absolute `OUT_DIR` so `O=` resolves correctly from the kernel directory. Before building the baseline, verify the clean Stage 3 kernel tree and rerun the protected-hash check from its root. Use the two CM13 manifest toolchains: `arm-eabi-4.8` for the kernel, `arm-linux-androideabi-4.9` for Android ARM userspace. `vendor/cm/build/tasks/kernel.mk` uses `karma_defconfig` and builds an ARM `zImage` and the configured modules. It packages the kernel in both boot and recovery. Keep `TARGET_USES_64_BIT_BINDER` unset on this product (Binder protocol 7).

```bash
cd "$TOP"
export LC_ALL=C TZ=UTC
(
    set -o pipefail
    cd "$KERNEL_SRC" || exit 1
    test -d .git && test -z "$(git status --porcelain)" || exit 1
    test "$(git rev-parse 'HEAD^{tree}')" = 69f765c9cafc62df3898a6e07274ae10db059b70 || exit 1
    sh "$CHECK" ../../../PORTING_NOTES.md | tee "$RECORD/protected-hashes.txt" || exit 1
    git log -7 --format='%H %T %s' > "$RECORD/kernel-commits.txt" || exit 1
    git describe --always --dirty > "$RECORD/kernel-description.txt"
) || exit 1
export OUT_DIR="$TOP/out"
export JAVA_HOME=/usr/lib/jvm/java-8-openjdk-amd64
export PATH="$JAVA_HOME/bin:$PATH"
source build/envsetup.sh
lunch cm_kylessopen-userdebug || exit 1
test "$(get_build_var TARGET_DEVICE)" = kylessopen || exit 1
test "$(get_build_var TARGET_BUILD_VARIANT)" = userdebug || exit 1
case "$(get_build_var BOARD_KERNEL_CMDLINE)" in
    *androidboot.selinux=permissive*) ;;
    *) echo "expected permissive userdebug kernel command line" >&2; exit 1 ;;
esac
export KERNEL_TOOLCHAIN="$TOP/prebuilts/gcc/linux-x86/arm/arm-eabi-4.8/bin"
export KERNEL_TOOLCHAIN_PREFIX=arm-eabi-
CROSS_COMPILE="$KERNEL_TOOLCHAIN/$KERNEL_TOOLCHAIN_PREFIX"
USER_GCC="$TOP/prebuilts/gcc/linux-x86/arm/arm-linux-androideabi-4.9/bin/arm-linux-androideabi-gcc"
test -x "${CROSS_COMPILE}gcc" && test -x "$USER_GCC" || exit 1
unset USE_CCACHE
JOBS=8
# Jack: 16 GiB host RAM. 4 GiB heap is the safe ceiling with -j8 and the kernel build.
export JACK_SERVER_VM_ARGUMENTS="-Dfile.encoding=UTF-8 -XX:+TieredCompilation -Xmx4g"
export ANDROID_JACK_VM_ARGS="$JACK_SERVER_VM_ARGUMENTS"
# Recycle a stale Jack server so the new heap size takes effect after a crash.
prebuilts/sdk/tools/jack-admin kill-server >/dev/null 2>&1 || true
PRODUCT_OUT=$(get_abs_build_var PRODUCT_OUT)
HOST_BIN=$(get_abs_build_var HOST_OUT_EXECUTABLES)
KERNEL_OUT="$(get_abs_build_var TARGET_OUT_INTERMEDIATES)/KERNEL_OBJ"
set -o pipefail
make -j"$JOBS" bootimage recoveryimage 2>&1 | tee "$RECORD/build-boot-recovery.log" || exit 1
make -j"$JOBS" systemimage simg2img_host 2>&1 | tee "$RECORD/build-system.log" || exit 1
# For the recovery-install path, build a full test OTA from the same sources and output directory:
make -j"$JOBS" otapackage 2>&1 | tee "$RECORD/build-ota.log" || exit 1
```

With default `OUT_DIR`, images are at `out/target/product/kylessopen/{boot.img,recovery.img,system.img}` and kernel output is in `out/target/product/kylessopen/obj/KERNEL_OBJ/`. The OTA target prints the path to the `cm_kylessopen-ota-*.zip`. Use the exact artifact path from this log. Verify that the build output contains v30 policy for **both** ramdisks (CM13 `checkpolicy -M -c 30`; inspect `$PRODUCT_OUT/root/sepolicy` and `$PRODUCT_OUT/recovery/root/sepolicy`). Verify `ro.adb.secure=1` in both built `default.prop` files. Keep `mediaserver` and `audio.primary.default`; Wi-Fi enablement, device RIL, camera and hardware audio remain deferred. A baseline image may fail at SurfaceFlinger even after all of these host checks pass.

## 4. Kernel and module reproducibility

Archive the manifest, device changes, a clean kernel commit/tree, tags (`git describe --always --dirty`), exact compiler and binutils versions, build logs and image checksums. Record any `LOCALVERSION`, `KBUILD_BUILD_*`, timestamp and compiler flags used. For comparable kernel builds use the same `KBUILD_BUILD_USER`, `KBUILD_BUILD_HOST`, `KBUILD_BUILD_VERSION` and `KBUILD_BUILD_TIMESTAMP` values. Keep `CONFIG_LOCALVERSION="-KarmaKernel"` and `CONFIG_LOCALVERSION_AUTO=y`. The old `scripts/setlocalversion` derives the suffix from Git; identical source trees with different commit IDs, tag histories or dirty state can have different releases.

Check the generated `$KERNEL_OUT/.config` for `CONFIG_CMDLINE_FROM_BOOTLOADER=y`, `CONFIG_CPUSETS=y`, `CONFIG_CGROUP_MEM_RES_CTLR=y`, `CONFIG_TMPFS_XATTR=y`, `CONFIG_ANDROID_BINDER_IPC=y`, `CONFIG_HAS_EARLYSUSPEND=y` and both `CONFIG_TOUCHSCREEN_MELFAS_KYLE{,_G2}=y`. `CONFIG_CGROUP_MEM_RES_CTLR_SWAP` stays off. Archive from the integrated image build before changing the tree or output. `vendor/cm/build/tasks/kernel.mk` stages in-tree modules under `/system/lib/modules` by default; staging a module does not load it.

```bash
CFG80211="$KERNEL_OUT/net/wireless/cfg80211.ko"
ATH6KL="$KERNEL_OUT/drivers/net/wireless/ath/ath6kl/ath6kl_sdio.ko"
mkdir -p "$RECORD/kernel"
cp "$KERNEL_OUT/.config" "$KERNEL_OUT/Module.symvers" "$KERNEL_OUT/System.map" \
   "$KERNEL_OUT/include/config/kernel.release" "$KERNEL_OUT/arch/arm/boot/zImage" \
   "$CFG80211" "$ATH6KL" "$RECORD/kernel/" || exit 1
{
    "${CROSS_COMPILE}gcc" --version
    "${CROSS_COMPILE}ld" --version
    "$USER_GCC" --version
    sha256sum "${CROSS_COMPILE}gcc" "${CROSS_COMPILE}ld" "$USER_GCC"
} > "$RECORD/toolchains.txt"
```

For the later Wi-Fi experiment, `CONFIG_CFG80211=m`, `CONFIG_ATH6KL=m`, `CONFIG_ATH6KL_SDIO=m` and `CONFIG_MODVERSIONS=y` should be present. Rebuild the in-tree pair from the full kernel build above, keeping its output directory, compiler and environment. Stop if the source, prepared config, release or symbol versions differ from the kernel in `boot.img`.

```bash
cmp "$RECORD/kernel/zImage" "$KERNEL_OUT/arch/arm/boot/zImage" || exit 1
cmp "$RECORD/kernel/.config" "$KERNEL_OUT/.config" || exit 1
cmp "$RECORD/kernel/kernel.release" "$KERNEL_OUT/include/config/kernel.release" || exit 1
cmp "$RECORD/kernel/Module.symvers" "$KERNEL_OUT/Module.symvers" || exit 1
make -C "$KERNEL_SRC" O="$KERNEL_OUT" ARCH=arm CROSS_COMPILE="$CROSS_COMPILE" \
     -j"$JOBS" modules 2>&1 | tee "$RECORD/build-modules.log" || exit 1
cmp "$RECORD/kernel/.config" "$KERNEL_OUT/.config" || exit 1
cmp "$RECORD/kernel/kernel.release" "$KERNEL_OUT/include/config/kernel.release" || exit 1
cmp "$RECORD/kernel/Module.symvers" "$KERNEL_OUT/Module.symvers" || exit 1
readelf -h -p .modinfo "$CFG80211" "$ATH6KL"
sha256sum "$KERNEL_OUT/arch/arm/boot/zImage" "$CFG80211" "$ATH6KL"
```

`modules_prepare` alone cannot supply versioned symbol CRCs. Check both `.ko` files for ARM ELF32, exact release/vermagic and dependencies. Compare `modprobe --dump-modversions FILE` (or `--show-modversions` on the installed kmod) against the matching symbols in `Module.symvers`. Check the handset's `uname -r` before loading `cfg80211.ko` and then `ath6kl_sdio.ko`. The stock `3.0.8-1230914` modules do not match. Confirm the kernel probe requests the correct AR6003 hw2.1.1 `ath6k/AR6003/hw2.1.1/{bdata.bin,fw-4.bin}` files before testing station mode. See [KERNEL_PATCHES.md](KERNEL_PATCHES.md#wi-fi-module-rebuild-on-the-server).

## 5. Image inspection and fit gates

Measure actual bytes; a ZIP's size, `du`, or the sparse file length cannot establish fit. Expand sparse `system.img` using CM13's host `simg2img`; if the input is already raw ext4, use it directly. Check the ext4 image read-only and archive the raw/sparse sizes and hashes:

```bash
SYSTEM_IMG="$PRODUCT_OUT/system.img"
SYSTEM_RAW="$SYSTEM_IMG"
test -s "$SYSTEM_IMG" || exit 1
if [ "$(od -An -tx1 -N4 "$SYSTEM_IMG" | tr -d '[:space:]')" = 3aff26ed ]; then
    SYSTEM_RAW="$RECORD/system.raw.img"
    "$HOST_BIN/simg2img" "$SYSTEM_IMG" "$SYSTEM_RAW" || exit 1
fi
file "$SYSTEM_RAW"
e2fsck -fn "$SYSTEM_RAW" || exit 1
stat -c '%s %n' "$PRODUCT_OUT/boot.img" "$PRODUCT_OUT/recovery.img" "$SYSTEM_IMG" "$SYSTEM_RAW" \
    | tee "$RECORD/image-sizes.txt" || exit 1
sha256sum "$PRODUCT_OUT/boot.img" "$PRODUCT_OUT/recovery.img" "$SYSTEM_IMG" "$SYSTEM_RAW" \
    > "$RECORD/images.sha256"

# Record ext4 geometry/free space for the declared system limit.
SYSTEM_LIMIT=1153433600
tune2fs -l "$SYSTEM_RAW" | awk -F: '
    /Block count:/ {gsub(/[[:space:]]/, "", $2); blocks=$2}
    /Free blocks:/ {gsub(/[[:space:]]/, "", $2); free=$2}
    /Block size:/ {gsub(/[[:space:]]/, "", $2); size=$2}
    END {
        if (!blocks || !free || !size) exit 1
        printf "ext4_bytes=%d free_bytes=%d block_size=%d blocks=%d free_blocks=%d\n",
               blocks*size, free*size, size, blocks, free
    }' | tee "$RECORD/system-ext4-space.txt" || exit 1
test "$(stat -c %s "$SYSTEM_RAW")" -le "$SYSTEM_LIMIT" || {
    echo "expanded system image exceeds $SYSTEM_LIMIT bytes" >&2
    exit 1
}
```

The device declaration is **1,153,433,600 bytes** (`BOARD_SYSTEMIMAGE_PARTITION_SIZE`). Record both the expanded ext4 image length and ext4 free bytes; the sparse ZIP/image length alone does not establish fit. Do not remove active HALs to make an over-budget image fit without measuring optional package candidates first.

The limits and block paths below are declarations in `BoardConfig.mk` and the fstabs, not a measured PIT. Each image must fit both the declared limit (where set) and the verified partition capacity. Record ext4/F2FS state and capacity of cache and data separately. Build limits include 131,072-byte flash block granularity and a 16 KiB data footer reservation in the fstabs.

| Role | Expected eMMC node | Declared limit (bytes) |
| --- | --- | ---: |
| Boot (complete packed image) | `/dev/block/mmcblk0p8` | 12,582,912 |
| Recovery (complete packed image) | `/dev/block/mmcblk0p12` | 12,582,912 |
| System (expanded ext4) | `/dev/block/mmcblk0p16` | 1,258,291,200 |
| Cache | `/dev/block/mmcblk0p17` | Not declared |
| Data | `/dev/block/mmcblk0p25` | 1,946,804,224 |
| EFS / persist | `/dev/block/mmcblk0p19` / `/dev/block/mmcblk0p11` | Out of the write set |

Compare the generated boot **and** recovery headers with images known to boot on this GT-S7560. Check magic/wrapping, page size, physical kernel/ramdisk/tags addresses, second stage or DT expectations, and any required trailer. `BoardConfig.mk` declares base `0x00200000` and page size 4096; CM13 `mkbootimg.c` defaults produce kernel `0x00208000`, ramdisk `0x01200000`, and tags `0x00200100` with that base. Verify the actual values instead of assuming the bootloader accepts them. Both built images should have `androidboot.hardware=kylessopen` and one `androidboot.selinux=permissive` for this userdebug trial. Compare the stock arguments for board/bootloader requirements.

For trusted legacy `ANDROID!` images at offset zero, this header-only inspection follows `system/core/mkbootimg/bootimg.h`. If the stock image uses another container, inspect it with its matching unpacker and resolve the difference before flashing.

```bash
python3 - "$RECORD/stock/boot.img" "$RECORD/stock/recovery.img" \
    "$PRODUCT_OUT/boot.img" "$PRODUCT_OUT/recovery.img" <<'PY'
import struct
import sys

header = struct.Struct('<8s10I16s512s32s1024s')
for path in sys.argv[1:]:
    with open(path, 'rb') as image:
        data = image.read(header.size)
    if len(data) != header.size or data[:8] != b'ANDROID!':
        sys.exit(f'{path}: expected a legacy ANDROID! header at offset zero')
    fields = header.unpack(data)
    _, kernel_size, kernel, ramdisk_size, ramdisk, second_size, second, tags, page, dt, _ = fields[:11]
    board, cmdline, _, extra = fields[11:]
    cmdline = cmdline.split(b'\0', 1)[0]
    if len(cmdline) == 511:
        cmdline += extra.split(b'\0', 1)[0]
    print(path, 'page', page, 'board', board.split(b'\0', 1)[0])
    print(f'  kernel {kernel:#010x} ({kernel_size} B), ramdisk {ramdisk:#010x} ({ramdisk_size} B)')
    print(f'  tags {tags:#010x}, second {second:#010x} ({second_size} B), DT {dt} B')
    print(' ', cmdline.decode('ascii', errors='replace'))
PY
```

## 6. Handset preparation, Download Mode and recovery

1. **Record stock evidence before any write.** Identify the phone as GT-S7560. Preserve verified boot, recovery, system and user-data backups and a matching stock restore set; keep EFS and persist backups separately. Measure the actual nodes from the running known-good ROM or a trusted recovery. Save eMMC extents and logical block size; Linux `/sys/class/block/*/{start,size}` values count 512-byte sectors. Compare with `blockdev --getsize64` when available. Identify the partition by matching role and extent to the handset PIT, not by equating the PIT identifier to `pN`.

   ```bash
   adb shell 'cat /proc/partitions; cat /sys/class/block/mmcblk0/queue/logical_block_size
   for n in 8 12 16 17 25 19 11; do
       echo "mmcblk0p$n"
       cat /sys/class/block/mmcblk0p$n/start /sys/class/block/mmcblk0p$n/size
   done' > "$RECORD/emmc-extents.txt"
   ```

2. **Read the existing PIT.** Enter Samsung Download Mode (typically Volume Down + Home + Power from off, then confirm on screen; confirm on stock first). Use a host with a direct USB connection. Save and inspect the downloaded PIT. Reconcile partition names, IDs, ranges and units with the recorded eMMC geometry. Save a checksum and the verified flash arguments. In Heimdall 1.4.2, `flash --pit …` without `--repartition` compares the local PIT to the connected handset and aborts on a mismatch. Use the PIT only for that comparison.

   ```bash
   heimdall detect
   heimdall download-pit --output "$RECORD/kylessopen.pit"
   heimdall print-pit --file "$RECORD/kylessopen.pit" > "$RECORD/kylessopen-pit.txt"
   sha256sum "$RECORD/kylessopen.pit"
   ```

3. **Test recovery by itself.** Use a fresh Download Mode session after the read. Once the header, capacity and restore checks pass, set `RECOVERY_PIT_ID` to the *numeric identifier verified for recovery on this handset*. Heimdall accepts numeric partition flags. After flashing with `--no-reboot`, exit Download Mode directly to recovery (typically Volume Up + Home + Power; verify on stock). For another Heimdall action in the same held session use `--resume`; omit it in a fresh session.

   ```bash
   : "${RECOVERY_PIT_ID:?set the verified recovery PIT identifier}"
   heimdall flash --pit "$RECORD/kylessopen.pit" \
       "--$RECOVERY_PIT_ID" "$PRODUCT_OUT/recovery.img" --no-reboot
   ```

   Check the recovery display, power/volume input, v30 policy load and partition access without formatting. Record ext4 system and the existing ext4/F2FS cache and data. CM13 recovery can mount cache for logs, and its userdebug `setup_adbd()` attempts to mount data to read ADB keys; use backed-up test storage. `/misc` has no verified mapping, so recovery bootloader-message errors are expected. Use the hardware entry and confirm direct return to Download Mode. Stop on geometry or unexpected write failures. The CM11 `mmcblk0p13` overwrite hook is excluded.

4. **Install a matched boot and system.** Preferred after recovery passes: inspect the full, matching `cm_kylessopen-ota-*.zip` from this build. Read `META-INF/com/google/android/updater-script`, check its `kylessopen` assertion, boot/system destinations, any cache use and recovery-restoration behavior, and ensure the test recovery trusts the signing key. Apply the ZIP from readable removable SD or select recovery's ADB sideload action, then `adb sideload "$OTA"` with `OTA` set to the verified ZIP. Sideload is its own recovery transport. Preserve cache/data until any incompatible filesystem or userdata migration has been diagnosed and backed up.

   If Download Mode is the verified install route for **raw ext4 system** on this handset, use the recorded numeric IDs for both partitions and the expanded image from section 5. The boot ramdisk needs the matching CM13 system; pairing it with the stock system is not a meaningful bring-up test.

   ```bash
   : "${SYSTEM_PIT_ID:?set the verified system PIT identifier}"
   : "${BOOT_PIT_ID:?set the verified boot PIT identifier}"
   heimdall flash --pit "$RECORD/kylessopen.pit" "--$SYSTEM_PIT_ID" "$SYSTEM_RAW" \
       "--$BOOT_PIT_ID" "$PRODUCT_OUT/boot.img" --no-reboot
   ```

   If an install fails partway, capture the installer log, then return to Download Mode and restore the verified matching boot/system pair and recovery as needed. Use the same checked PIT and IDs with the known-good images in their verified flash format. Limit image writes to the verified recovery, boot and system partitions.

## 7. Capture evidence and advance in order

Save the build record with the phone's test iteration, boot/recovery/system SHA-256, device state, and time of failure. Capture the earliest failure before rebooting. Run `lsusb` and `adb devices -l` on the host, including when the screen is dark. An `unauthorized` device has enumerated; Android needs a trusted RSA key or confirmation in the framework dialogue. CM13 adbd checks `/data/misc/adb/adb_keys` and `/adb_keys`. For a dedicated pre-display diagnostic build, a userdebug-only `PRODUCT_COPY_FILES` entry to `root/adb_keys` can provision the lab host's **public** key. Verify the built ramdisk and that an unrelated host is still unauthorized. Recovery `setup_adbd()` tries to import saved keys from `/data`, which may be unreadable before migration. Leave `ro.adb.secure=1` for normal and recovery tests.

After authorization, collect logs (use authorized root on userdebug or trusted recovery if required for kernel logs):

```bash
adb devices -l > "$RECORD/adb-devices.txt"
adb logcat -b all -d -v threadtime > "$RECORD/logcat.txt"
adb shell dmesg > "$RECORD/dmesg.txt"
adb shell getprop > "$RECORD/properties.txt"
adb shell 'cat /proc/cmdline; uname -a; cat /proc/mounts; cat /proc/cgroups; cat /proc/swaps' \
    > "$RECORD/kernel-and-mounts.txt"
```

If Android cannot authorize, gather `/tmp/recovery.log` in recovery and `/cache/recovery/{last_log,last_kmsg}` if available after the test. Try `/proc/last_kmsg` on the next recovery entry, before another reboot. `CONFIG_ANDROID_RAM_CONSOLE=y` alone does not prove persistent RAM is wired on Kyle; pstore is off in `karma_defconfig`. If no persistent log is present, record the last visible stage and USB timeline and use a known board console only if one has already been verified. Missing logs do not distinguish a kernel panic from userspace failure.

| Gate | Evidence to collect before moving on |
| --- | --- |
| **Boot** | Header and early kernel log; mount `/system` and data; `cat /sys/fs/selinux/policyvers`, `getenforce`, and init/kernel policy-load evidence in both ramdisks. `policyvers=30` alone is the kernel maximum. Inspect tmpfs `/dev` labels, cpuset membership, `/dev/memcg`, zram in `/proc/swaps`, lmkd, servicemanager and `service list`. Check Zygote mount namespace creation and initial emulated storage. Verify `1360000` in the CPU frequency table and preserve the Melfas path. |
| **Display** | First test recovery fbdev. Then test Adreno in SurfaceFlinger, bootanimation and a cold SDK-23 HWUI process. Require repeated physical frames with correct color/stride, EGL window and pbuffer contexts, shader compile, native-buffer sampling and blank/wake. Record acquire/release/retire fds, KGSL retired timestamps, post results and MDP DMA completion. See the [graphics proof records](#graphics-proof-records). |
| **Touch** | Identify `sec_touchscreen` with `adb shell getevent -lp`, then capture events with `getevent -lt /dev/input/eventN` using the observed node. Confirm axes and multitouch in the UI, power/volume keys, and input across repeated blank/wake and suspend/resume. |
| **Authenticated USB ADB** | Check `ro.adb.secure`, `persist.sys.usb.config`, `sys.usb.config`/`sys.usb.state`, `sys.usb.configfs=0`, `init.svc.adbd`, `/sys/class/android_usb/android0/{enable,functions}` and `/dev/android_adb`. Verify an untrusted key is rejected, the approved host reaches `device`, and reconnect works. |
| **Wi-Fi** | Rebuild/load the matching module pair as above. Verify SDIO probe, firmware, station scan and association before AP mode. |
| **RIL** | Match CM13 PIE `rild` and vendor bridge dependencies and verify Samsung parcel handling and SMD transport before enabling. |
| **Audio** | Verify the software audio stub first, then test hardware routing and plain PCM on a separate change. |
| **Camera** | Verify HAL and private libraries/allocator ABI in isolation, then exercise preview and capture. |
| **Sensors** | Check event devices, the sensor HAL and calibration in a separate test. |

The first milestone ends after **boot → display → touch → authenticated USB ADB**, with a responsive hardware-rendered launcher. Continue in order: **Wi-Fi → RIL → audio → camera → sensors**. ADB may be used for evidence whenever an authorized connection is available.

### Graphics proof records

1. **Server: prove the ARM image and private ABIs.** Start from matching offline inputs: save each ELF's path, SHA-256, `readelf -hW -lW -dW --dyn-syms -VW -rW` and `nm -D --defined-only` output. Compare with the [dependency table](PORTING_NOTES.md#legacy-graphics-elf-dependency-map) and resolve strong imports, versions, weak references and every needed SONAME against the **final** target image. Include the recursive dependencies of the built gralloc, genlock, STLport and shim. In particular, record the real three ARM STLport exports used by the compiler, and verify `eglGetCurrentThreadState` resolves in the matched EGL. Use the ARM objdump on `eglsubAndroid.so`; retain calls and subsequent accesses, not just disassembly of exported entry points. Prove the legacy `DisplayInfo` and constructor storage, and check both components' handle layouts against real instructions or matching ABI definitions. Stop before executing a guessed shim.

   On the host bionic checkout, first verify the original inputs and patch applicability:

   ```bash
   PATCH="$HANDOFF/device/samsung/kylessopen/patches/bionic-adreno200-textrels.patch"
   (
       set -eu
       cd "$TOP/bionic"
       sha256sum --check --strict <<'SUMS'
   7cd51f99fbd97e88a361caacf620c5a65b1923c59959707c4d9d12a339514c87  linker/Android.mk
   e42b3a7ace685c6a6adff7f08293d3d84541791b7bc7da8262ca6ac687e67adb  linker/linker.cpp
   88b1b80ba12037b097cd4a6a53a965d089e358ae4fba66e96c443535ee2ad586  linker/linker.h
   SUMS
       git apply --check "$PATCH"
   ) || exit 1
   ```

   Once the hardware image is wired, apply with `git -C "$TOP/bionic" apply --index "$PATCH"` on the clean trial branch; commit it separately there. Verify `TARGET_DEVICE=kylessopen`, `KYLESSOPEN_GRAPHICS=adreno200` and the ARM linker flag in the compile log. Inspect the read-only installed files, owners, modes and hashes; check there is one EGL driver family across `/system/lib/egl` and `/vendor/lib/egl`. Verify both ramdisks contain v30 policy. For the separate `KYLESSOPEN_GRAPHICS=softpipe` image use `BOARD_GPU_DRIVERS := swrast`, a fresh output and only the combined Mesa driver; the Adreno exception must be absent. A selector alone does not build either renderer in the present baseline.

2. **Handset: prove a fresh enforcing load.** Confirm both boot and recovery actually load v30 policy. For the enforcing diagnostic omit the normal userdebug `androidboot.selinux=permissive` request and set `ro.zygote.disable_gl_preload=true` before Zygote starts. Record `getenforce`, `/sys/fs/selinux/checkreqprot`, file labels (`ls -lZ`), process contexts (`ps -Z`), linker errors, AVCs and ELF segment protections. Obtain maps for Zygote, SF, bootanimation while running, and a cold app with a verified `targetSdkVersion=23`; show the app loaded the expected files after target selection. Record `EGL_VENDOR`, `GL_RENDERER`, EGL/GL versions, configs and extensions. Create window and pbuffer surfaces, compile/link and draw ES2 in HWUI. Send a padded RGB buffer between SF and an `untrusted_app`; record which allocator supplied it, Binder fd transfer, genlock attach, KGSL mapping and sampled pixels. This exercises the [PMEM policy constraint](PORTING_NOTES.md#pmemgralloc-and-the-native-buffer-abi) that a privileged display client can miss. Repeat on a normal preload boot.

   Check the SDK-23 exception on fresh loads with a known installed driver opened by path and by fd at zero. Ordinary app-owned textrel DSOs, an unrelated fd under a listed name, a nonzero offset or absent reliable file identity must receive no exception. Preserve the ≤22/platform-default behavior. If protection restoration fails under enforcing, save the `mprotect` error and AVC. An ES1 bootanimation or an inherited mapping does not pass the fresh HWUI test.

3. **Handset: prove retirement and measure the launcher.** Alternate identifiable frames at full speed over many slot reuses. Correlate buffer ID/generation/slot, source/destination offsets and strides, acquire/release/retire fds, genlock and cache results, KGSL submitted/retired timestamps, pan submit, matching `MDP_DMA_P_DONE` and next write. Confirm the physical panel (including same-offset posts), then repeat through blank/wake, rotation, interrupted waits and producer disconnect. The capture must show no write into a page still read by the GPU, DMA or software refresher, including after a failed post. A zero ioctl return, `-1` fd or screenshot is insufficient. An unproven in-flight buffer stays owned; stop the trial on corruption, premature reuse or a stuck first-splash unblank.

   After touch and authenticated ADB pass, check `getprop sys.boot_completed` and start HOME with `adb shell am start -W -a android.intent.action.MAIN -c android.intent.category.HOME`. On a repeatable home-scroll/app-open sequence record `dumpsys gfxinfo <launcher-package> framestats`, `dumpsys SurfaceFlinger --latency <layer>` where supported, CPU time, `dumpsys meminfo`, `/proc/meminfo`, zram use and LMK events. Use the observed launcher package/layer and display period; compare frame-time distribution, missed periods, stalls and available memory with the same baseline workload. Record the private dirty cost of textrels and PMEM/framebuffer footprint before adding pico GApps. A software first-light run is a diagnostic comparison, not the smooth-launcher acceptance result.

## 8. First failure and rollback

Keep the first failing log beside the last working artifact set. Change one logical group per test with a new documented build record. Use a separate diagnostic checkout/output and build a matching boot/recovery pair when changing the kernel. For kernel reverts run the protected-hash script after each revert commit. Use the original patch names and tree IDs in section 2 if server commits differ. The v27–v30 patches build on each other; use a series prefix with a compatible test policy to isolate a version.

| First failure | Inspect first (file and commit) | Isolate or roll back |
| --- | --- | --- |
| Lunch/product not found; offline extraction failure | `device/samsung/kylessopen/{AndroidProducts.mk,cm.mk,vendorsetup.sh}` (`11025c7`); `{device.mk,proprietary-files.txt,extract-files.sh,setup-makefiles.sh}` (`b3ad2c0`) | Re-stage the exact product and regenerate the two-file vendor include. Reproduce with the pinned CM13 manifest and clean output. |
| Kernel won't build, wrong header or reset before init | `device/samsung/kylessopen/BoardConfig.mk` (`9f3a9a8`, `11025c7`, `3d0da38`); `vendor/cm/build/tasks/kernel.mk`; `arch/arm/configs/karma_defconfig` (`843ead6e`/`0006`) | Verify the compiler/O= and first compiler error; compare header to stock. Isolate `0006` with a Stage 3 prefix and only the boot prerequisites needed for that diagnostic. Restore a known-good image pair on the handset. |
| Policy compile or load stops init in boot/recovery | `external/sepolicy/Android.mk`, `device/samsung/kylessopen/sepolicy/file_contexts` (`3d0da38`), `security/selinux/ss/{policydb.c,avtab.c,services.c}` (`0001`–`0004`, especially `e4b592a7`) | Separate a checkpolicy error, binary format rejection and a run-time AVC. Compare the v30 input/readback to Marshmallow libsepol. An isolated v26 diagnostic needs an audited reduced policy for both ramdisks; dropping command rules can broaden ioctl grants. Keep v30 for normal CM13 images. |
| Mount/format error or recovery loops | `device/samsung/kylessopen/{ramdisk/fstab.kylessopen,recovery/fstab.kylessopen}` (`11025c7`); `bootable/recovery/{roots.cpp,bootloader.cpp,recovery.cpp}` | Compare measured extents and filesystem type; use stock recovery for restore if necessary. Leave the bootloader message path unmapped until `/misc` is proven. |
| Binder, cpuset or tmpfs init failure | `drivers/staging/android/binder.c` and `security/selinux/hooks.c` (`3ce3c799`/`0005`); `arch/arm/configs/karma_defconfig` (`843ead6e`/`0006`) | Verify protocol 7 and the first Binder registration/transfer error; boot a matched diagnostic with `0006` or `0005` isolated in reverse order as appropriate. Preserve the Stage 3 boot prerequisites for comparisons that require normal framework init. |
| Recovery draws stale frames or panel stays blank | `bootable/recovery/minui/graphics_fbdev.cpp`, `device/samsung/kylessopen/BoardConfig.mk` (`11025c7`), kernel `drivers/video/msm/{msm_fb.c,mdp_dma.c,mdp.c}` (baseline) | Verify pixel format and explicit pan, including `BOARD_RECOVERY_NEEDS_FBIOPAN_DISPLAY` for a recovery-only experiment. Restore the known-good recovery if panel or input fails. |
| Android EGL fails to load or SF hangs during init | ARM bionic patch `4fd4cba`; [ELF ledger](BLOB_ELF_IMPORTS.md); `frameworks/native/{opengl/libs/EGL/Loader.cpp,libs/gui/SurfaceComposerClient.cpp}`; device shim | Separate missing SONAME/symbol, textrel rejection, `mprotect`/AVC and a display-info call before SF is ready. Save maps and the first loader error or blocked thread. Check the compiler at first shader use. Compare the separate softpipe image with the same panel path. |
| Images corrupted, pan stalls or HWUI misses frames | `hardware/qcom/display-legacy/libgralloc/{gralloc_priv.h,gpu.cpp,mapper.cpp,framebuffer.cpp}`, `libgenlock/genlock.cpp`, `FramebufferSurface.cpp`, `HWComposer.cpp`; kernel `drivers/gpu/msm/kgsl.c` and `drivers/video/msm/{msm_fb.c,mdp_dma.c,mdp.c}` | Trace one slot and its actual backing page through import, final GPU access, copy, pan, IRQ and next reuse. Stop on wait/post error with uncertain ownership. Isolate allocator/post and device-selection commits separately. Both renderers need safe MDP retirement. |
| Touch or blank/wake regression | `device/samsung/kylessopen/{ramdisk/ueventd.kylessopen.rc,configs/idc,configs/keylayout}` (`11025c7`); protected Melfas driver (`890f44ee`); `karma_defconfig` (`0006`) | Compare input event stream and config before changing device mappings. Verify all three protected source hashes; restore the previous working input/display artifact. |
| USB missing or unauthorized | `device/samsung/kylessopen/{device.mk,ramdisk/init.kylessopen.rc}` (`ab3dea0`, `11025c7`); `system/core/rootdir/init.usb.rc`, `system/core/adb/usb_linux_client.cpp`; kernel `drivers/usb/gadget/f_adb.c` (baseline) | Separate gadget enumeration, adbd start and authentication. Verify legacy `/dev/android_adb` and the authorized key with the same host/cable. Restore the previous USB trigger/config if that specific change regressed it. |
| Module rejects vermagic or CRCs | `vendor/cm/build/tasks/kernel.mk`, `net/wireless/Makefile`, `drivers/net/wireless/ath/ath6kl/Makefile` | Return to the matched `zImage`, `.config` and `Module.symvers`; use a rebuilt pair or keep Wi-Fi deferred. |

**Decision — UNBUILT / UNVERIFIED.** Stay on 6.0.1. The selected product packages a default-off CPU-copy HWC 1.0 alongside the stock ICS Adreno 200 userspace, the device-local textrel exception, the `getDisplayInfo` shim, `libstlport` from source, and legacy PMEM/ashmem gralloc. The HWC remains disabled until explicitly selected with `debug.kyle.hwc=1`; SELinux is **permissive**. See [HWC_DESIGN.md](HWC_DESIGN.md) and [Chosen path for first light](PORTING_NOTES.md#chosen-path-for-first-light). Use softpipe only as a diagnostic if the private ABI blocks Adreno. Static checks cover the 22-ELF ledger, patch applicability, source contracts and protected kernel hashes. Build, image fit, policy load, actual buffer retirement, visible frames, touch/ADB and launcher frame times remain host/handset tests. Enforcing-policy textrel, buffer-import and performance proofs are deferred until after boot and display. Keep the existing Binder protocol 7, v30 boot/recovery policy, authenticated legacy ADB, `mediaserver` and `audio.primary.default` in both graphics trials.
