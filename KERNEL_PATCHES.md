# KarmaKernel Stage 3 patches for GT-S7560 (kylessopen)

**UNBUILT / UNVERIFIED.** Six local commits on `cm13-port` in `kernel/samsung/kylessopen/`, from the full KarmaKernel Linux 3.0.101 baseline `890f44ee69ce5bc5a9a46e8d2ab248931ef4d19d` to `6037f0ebfe6231e2f8508613627ad6c175d89e67`. Use the ordered [`kernel-patches/`](kernel-patches/) mail patches when applying the series to a server copy of that baseline. The device continues to select `karma_defconfig` and 32-bit Binder protocol 7.

The SELinux and Binder references below are commits on [`android-msm-hammerhead-3.4-marshmallow-mr3`](https://android.googlesource.com/kernel/msm/+/refs/heads/android-msm-hammerhead-3.4-marshmallow-mr3/). CM13's boot and recovery policies both use v30 from the [`android-6.0.1_r81` checkpolicy/libsepol toolchain](https://android.googlesource.com/platform/external/selinux/+/android-6.0.1_r81/). The kernel reads that Android format. Linux v4.4's v30 xperm records have a different layout.

## Ordered series and handset tests

File paths are relative to `kernel/samsung/kylessopen/`. Handset tests below are required after the server build. Use isolated test policies for older-format, malformed-policy, and enforcing tests; first-boot `cm_kylessopen-userdebug` requests permissive mode.

### 0001 — SELinux v27: class default user, role, and MLS range

- **Commit:** `15a19984` ([patch](kernel-patches/0001-SELinux-support-policy-v27-object-defaults.patch), +100/−11). Reference: [`fec734e1828b`](https://android.googlesource.com/kernel/msm/+/fec734e1828bcb912e7e3d3c196a16ed8ed56416).
- **Reason and 3.0 adaptation:** CM13 class records have three additional LE32 fields even when there are no explicit defaults. Read and write them after the class constraints and validatetrans data. Use the existing policy class lookup, socket/process distinctions, and MLS ebitmap helpers; guard the class lookup and clean up partial high-level range copies. Explicit role and MLS range transitions retain precedence. Older versions keep the previous record layout and labeling defaults.
- **Files:** `security/selinux/include/security.h`, `security/selinux/ss/context.h`, `security/selinux/ss/mls.c`, `security/selinux/ss/policydb.c`, `security/selinux/ss/policydb.h`, `security/selinux/ss/services.c`.
- **Risk and tests:** Medium; a misplaced field blocks policy load and a bad default mislabels new objects. Load/read back a compatible v26 policy and a v27 policy with differing source and target labels. Create objects under default-user/role/MLS rules and confirm the resulting labels, including a case with an explicit range transition.

### 0002 — SELinux v28: class default type

- **Commit:** `8add0a75` ([patch](kernel-patches/0002-SELinux-support-policy-v28-type-defaults.patch), +28/−4). Reference: [`ba23dc0e0a83`](https://android.googlesource.com/kernel/msm/+/ba23dc0e0a8390972aa73db5df2752eaced58a6c).
- **Reason and 3.0 adaptation:** Read and write one more LE32 class field, only for v28 and later. Reuse the v27 class lookup and the 3.0 object/process/socket fallbacks; the existing type transition, change, and member rules still override the default.
- **Files:** `security/selinux/include/security.h`, `security/selinux/ss/policydb.c`, `security/selinux/ss/policydb.h`, `security/selinux/ss/services.c`.
- **Risk and tests:** Medium; an offset or precedence error changes load or new-object labels. Load/read back v27 and v28 policies. Test source and target default types and confirm an explicit `type_transition` takes precedence.

### 0003 — SELinux v29: constraint type names

- **Commit:** `0b23db9a` ([patch](kernel-patches/0003-SELinux-preserve-policy-v29-constraint-type-names.patch), +85/−9). Reference: [`322ad938bc98`](https://android.googlesource.com/kernel/msm/+/322ad938bc98085d2b7c0fd53c477abb1d7fbd39).
- **Reason and 3.0 adaptation:** For `CEXPR_NAMES`, consume and write the original type set (positive bitmap, negative bitmap, LE32 flags) after the expanded names bitmap. Attach the allocation to the expression before reading its contents so the class destructor handles a partial read in either `constraints` or `validatetrans`. Decisions still use the expanded bitmap. Earlier policies omit the type set.
- **Files:** `security/selinux/include/security.h`, `security/selinux/ss/constraint.h`, `security/selinux/ss/policydb.c`, `security/selinux/ss/policydb.h`.
- **Risk and tests:** Medium; a misread desynchronizes subsequent records. Test policy readback with named types and attributes in constraints and validatetrans; compare decoded type sets with the input. Exercise a successful and denied constraint and check that a truncated type set rejects the new policy while the loaded policy remains active.

### 0004 — SELinux v30: Android ioctl operation permissions

- **Commit:** `e4b592a7` ([patch](kernel-patches/0004-SELinux-support-Android-v30-per-command-ioctl-policy.patch), +366/−90 across 13 files). Reference: [`33a29fd485eb`](https://android.googlesource.com/kernel/msm/+/33a29fd485ebf8bdf2095b37eb62f63d72872ebd), +812/−64 across 11 files.
- **Reason:** CM13 init and recovery must load the binary policy before setting the requested enforcing state. CM13 also uses per-command socket ioctl allows and denials; raising the version cap alone cannot read or enforce these rules.
- **3.0 adaptations:**
  - Keep the Android `AVTAB_OPNUM`/`AVTAB_OPTYPE` key bits and one type byte plus eight LE32 bitmap words. Write the type byte on policy readback, matching Marshmallow libsepol. Validate the operation record kind and version before using the union member; keep separate number entries for different types and give each AV table node ownership of its bitmap.
  - Compute base and optional command decisions in one walk of the type attribute pairs under the existing policy read lock. Include enabled conditional operation entries, masking `AVTAB_ENABLED` to interpret the kind. Ordinary conditional permissions still apply when callers request only the base decision.
  - Use the existing AVC and RCU lifetime. Cache one command type per SID pair/class or the fact that no operation allow rules apply. A miss or cache allocation failure uses the computed decision. Publish the new sequence before flushing and check it under the insertion slot lock. Ordinary permissive cache updates invalidate the command decision; ioctl denials in permissive mode are audited without adding a cached command grant.
  - Require both the base ioctl permission and the command allow bit when operation filtering applies. Preserve the older special ioctl cases, fd-use check, and private-inode handling. Report the command in AVCs using the 3.0 embedded `common_audit_data`, existing `IPERM_FLAG_RCU` retry, and one-argument `common_lsm_audit()`.
- **Files:** `include/linux/lsm_audit.h`, `security/lsm_audit.c`, `security/selinux/avc.c`, `security/selinux/hooks.c`, `security/selinux/include/avc.h`, `security/selinux/include/security.h`, `security/selinux/ss/avtab.c`, `security/selinux/ss/avtab.h`, `security/selinux/ss/conditional.c`, `security/selinux/ss/conditional.h`, `security/selinux/ss/policydb.c`, `security/selinux/ss/services.c`, `security/selinux/ss/services.h`.
- **Risk and tests:** Highest risk. In both boot and recovery, confirm `/sys/fs/selinux/policyvers` reports 30 and that init actually loaded the CM13 policy; inspect the policy-load log as well as the enforcing state. Read policy back and decode it with Marshmallow libsepol, including conditional rules. On an enforcing test policy, test an allowed number, a denied number of the same type, a whole allowed type, a disallowed type, a base denial, and a class that has no ioctl operation rules. Check auditallow/dontaudit and `ioctlcmd=` under enforcing and permissive modes. Repeat after a policy reload or boolean change to test AVC invalidation. Exercise alternating ioctl types and watch audit volume and cache pressure on the 512 MB handset.

If v30 fails on the handset, first distinguish a policy-load/readback failure from an ioctl decision failure. An isolated v26 build can help test the rest of boot and recovery using a reduced policy that the same toolchain can compile. This requires auditing the effects of removing operation rules: keeping base `ioctl` allows can grant whole classes of commands. Use that build only as a diagnostic and compare the lost checks; retain v30 for the port.

### 0005 — Binder: LSM hooks for CM13 policy

- **Commit:** `a1025b1a` ([patch](kernel-patches/0005-Binder-enforce-Marshmallow-SELinux-IPC-permissions.patch), +180/−2). Reference: [`a4cee8829475`](https://android.googlesource.com/kernel/msm/+/a4cee88294758c318926ec30c9469753fefa5ea4).
- **Reason and 3.0 adaptation:** Add the Binder class to the class map and wire context manager, initiating-call, Binder-object, and descriptor checks through `security_operations`, capability defaults, and the `!CONFIG_SECURITY` stubs. Use the older driver's held task references. Check context manager registration before latching its UID, and leave replies on the existing reply stack path. Check local Binder objects before creating a node and check handle transfers before translation. For descriptors, reuse `file_has_perm()` with the receiver's referenced credentials. On denial, `fput()` the current file before target fd reservation, then take the existing unwind path for already-translated objects. Binder ioctls and wire structures are unchanged.
- **Files:** `drivers/staging/android/binder.c`, `include/linux/security.h`, `security/capability.c`, `security/security.c`, `security/selinux/hooks.c`, `security/selinux/include/classmap.h`.
- **Risk and tests:** Medium/high; a false denial can stop servicemanager or framework startup, and a transfer failure can leak a reference. Confirm `BINDER_VERSION=7`, servicemanager registration, `service list`, and system_server/SurfaceFlinger transactions. Exercise synchronous and one-way calls, local Binder objects and forwarded handles, and descriptor delivery in calls and replies. In an enforcing test policy, verify context-manager, call, impersonation, object and fd denials. Verify a denied transfer returns the expected failure and releases earlier objects/fds in the parcel.

### 0006 — `karma_defconfig`: CM13 init requirements

- **Commit:** `843ead6e`, formerly `6037f0eb` ([patch](kernel-patches/0006-ARM-configure-KarmaKernel-for-CM13-init.patch), +7/−7).
- **Reason and 3.0 adaptation:** Enable `CONFIG_CPUSETS` for `mount cpuset` and the `cpus`, `mems`, and `tasks` files CM13 init configures on CPU/node 0. Enable `CONFIG_CGROUP_MEM_RES_CTLR` for the `/dev/memcg` mount. This kernel's memcg lacks `memory.pressure_level`; CM13 lmkd uses the in-kernel LMK interface if `minfree` is writable. Leave memcg swap accounting off. Enable `CONFIG_TMPFS_XATTR` for the `security.*` attribute operations used when init restores `/dev` labels. Clear the built-in command line and select the bootloader command line so `BoardConfig.mk` controls `androidboot.selinux`. The Melfas Kyle/Kyle G2 and early-suspend selections remain enabled.
- **File:** `arch/arm/configs/karma_defconfig`.
- **Risk and tests:** Medium; check the generated `.config`, memory overhead, and actual boot arguments. In boot and recovery inspect `/proc/cmdline` for `androidboot.hardware=kylessopen` and the expected single permissive argument for userdebug. In Android check `/proc/cgroups`, cpuset tasks and CPU 0 membership, `/dev/memcg`, tmpfs labels (`ls -Z` on `/dev` and `/dev/socket`), lmkd's in-kernel interface, and `/proc/swaps` for zram. Verify touch across screen blank/wake and that `scaling_available_frequencies` still contains `1360000` on the Kyle board.

## Sync and fence decision

**Defer a kernel sync backport for the synchronous framebuffer path.** KarmaKernel has `include/linux/sync.h`, dormant `drivers/gpu/msm/kgsl_sync.c`, and existing PMEM/genlock drivers. It has no Android sync core or `CONFIG_SYNC`/`CONFIG_SW_SYNC` definition; `kgsl_sync.o` isn't in the GPU Makefile. Genlock is a separate buffer-locking interface.

CM13 [`HWComposer::fbPost()`](https://github.com/LineageOS/android_frameworks_native/blob/cm-13.0/services/surfaceflinger/DisplayHardware/HWComposer.cpp) can post through `framebuffer_device_t::post` after waiting on the acquire fence. [`Fence::NO_FENCE`](https://github.com/LineageOS/android_frameworks_native/blob/cm-13.0/libs/ui/Fence.cpp) carries fd `-1`; waiting on it or merging two invalid fences needs no sync ioctl. A real fence fd takes the `libsync` wait/merge/info ioctl path. The presence of the framebuffer path does not establish that the actual EGL, gralloc, and MDP buffer lifecycle is synchronous.

Stage 4 must provide a usable GLES backend and confirm render completion before posting, buffer retirement before reuse, and `-1` acquire/release/retire fence fds throughout the selected path. Verify repeated redraws, buffer reuse, and blank/wake on the handset. If an indispensable component actually needs native fence fds, re-evaluate the classic Android sync core and the real KGSL/display producers against CM13's `libsync` ABI. An always-signaled substitute would not establish safe buffer reuse.

## Syscalls and interfaces

No additional syscall patch has a demonstrated first-launcher caller that needs it. These source checks delimit that decision:

| CM13 path | KarmaKernel status and consequence |
| --- | --- |
| [Zygote `MountEmulatedStorage()`](https://github.com/LineageOS/android_frameworks_base/blob/cm-13.0/core/jni/com_android_internal_os_Zygote.cpp) calls `unshare(CLONE_NEWNS)` before selecting the storage mode. It can abort the child on failure; only certain storage errors are tolerated. | ARM `sys_unshare`, `unshare_nsproxy_namespaces()` and `copy_mnt_ns()` are present, including when the umbrella `CONFIG_NAMESPACES` option is off. Confirm system_server and launcher processes fork and get their initial storage view, with no Zygote `unshare` or bind-mount errors. |
| [vold `VolumeManager::remountUid()`](https://github.com/LineageOS/android_system_vold/blob/cm-13.0/VolumeManager.cpp) reads namespace links under `/proc`, opens the target mount namespace and calls `setns(fd, CLONE_NEWNS)` on a running app's storage policy change. | ARM `sys_setns` exists, but `fs/proc/namespaces.c` has no `mnt` entry and 3.0 lacks the mount-namespace fd join path. MountService catches and logs a failed remount, so this is a deferred runtime storage-permission gap. Basic launcher startup uses Zygote's own mount namespace. Revisit before declaring live storage-permission changes functional. |
| Android memory/storage basics: CM13 init's `/acct` mount, Zygote's process grouping, and `sdcard` FUSE negotiation. | The source has `cpuacct` and writable `cgroup.procs`, ashmem, FUSE 7.16 (the daemon accepts 7.6+), and the configured ext4/F2FS security paths. ARM already has `futex`, `fallocate`, `pipe2`, `accept4`, `eventfd2`, `prlimit64`, and `syncfs`. Test initial emulated storage access after boot. |
| Bionic entropy, debuggerd, and optional newer interfaces. | CM13's `getentropy_linux.c` uses `/dev/urandom`; the `getrandom` syscall body is disabled. The checked 32-bit debuggerd backtrace reads via ptrace, even though Bionic exposes `process_vm_readv`/`writev`. No launcher dependency on `memfd_create` or seccomp filtering was found; the baseline only has strict seccomp support and leaves it off. |

## Wi-Fi module rebuild on the server

Keep Wi-Fi deferred during initial launcher bring-up, together with RIL, camera, and hardware audio. The existing settings are `CONFIG_CFG80211=m`, `CONFIG_ATH6KL=m`, `CONFIG_ATH6KL_SDIO=m`, and `CONFIG_MODVERSIONS=y`. The in-tree outputs are `net/wireless/cfg80211.ko` and `drivers/net/wireless/ath/ath6kl/ath6kl_sdio.ko` relative to the kernel output directory. The stock modules describe a `3.0.8-1230914` build.

1. Build the kernel image and in-tree `modules` together using the CM13 build's `KERNEL_OUT` (`O=`), finalized `.config` from `karma_defconfig`, and the same ARM toolchain and flags. CM13's [`kernel.mk`](https://github.com/LineageOS/android_vendor_cm/blob/cm-13.0/build/tasks/kernel.mk) runs `modules` and `modules_install` with that output directory and stages modules under `/system/lib/modules` by default. Keep `Module.symvers` from the full build; `modules_prepare` alone does not generate the versioned symbols.
2. Archive the image, `.config`, `include/config/kernel.release` (`KERNELRELEASE`), `Module.symvers`, and both `.ko` files from that output. Check module architecture and `.modinfo` with `readelf -h -p .modinfo` or use `modinfo -F vermagic` and `modinfo -F depends`. Compare the `3.0.101-KarmaKernel` release including any Git/local suffix, the build flags in vermagic, and the modules' versioned symbol CRCs against the saved release/config and `Module.symvers`. Check the running `uname -r` before testing the pair.
3. During Wi-Fi bring-up, load `cfg80211.ko` before `ath6kl_sdio.ko`, plus any other dependencies indicated by module metadata. Check `dmesg` for matching symbol versions and SDIO probe/firmware requests. For AR6003 hw2.1.1 the driver requests `ath6k/AR6003/hw2.1.1/bdata.bin` and tries `fw-4.bin` before older firmware formats. Stage the required firmware for that test and verify wlan enumeration and a station-mode scan and association with CM13's nl80211 supplicant.

## Static result

- All six patches passed `git diff --check` and source-hunk checkpatch-style review (zero errors/warnings using the kernel's checkpatch with Perl regex escaping adjusted in scratch). The mail format retains the local commit messages, which have some long body lines.
- Replayed from `890f44ee` with a scratch Git index: `git apply --cached --check`, then `git apply --cached`, and tree comparison after each patch. The replayed trees matched the corresponding commits and final branch. The three protected SHA-256 sums in [PORTING_NOTES.md](PORTING_NOTES.md#user-changes-must-be-preserved) matched at baseline and after every patch, in the kernel tree and the replay.
- Cross-read the policy layouts and consumers, Binder paths, ARM syscalls, and the defconfig against `Kconfig` and the checked CM13 callers. No generated `.config`, kernel or Android build, policy compile/load, flash, or handset test was performed.

## 0007-ath6kl-Disable-HTC-receive-bundling.patch

The AR6003 target advertises receive bundling and `ath6kl_sdio` enables
`target->rx_bndl_enable` whenever `max_rx_bndl_sz` is set.  On this firmware
the bundled receive path reaches `ath6kl_htc_rxmsg_pending_handler()` with a
corrupt packet descriptor and faults the `ksdioirqd` worker as soon as a real
data connection carries traffic, rebooting the device.

The patch never enables receive bundling: `HTC_SETUP_COMP_FLG_RX_BNDL_EN` is
advertised only when `rx_bndl_enable` is set, and `htc_setup_msg_bndl()` leaves
it false.  Single-packet receive and transmit bundling are unchanged.  The
module must still be built against the running kernel's exact config,
`Module.symvers` and release (see [Wi-Fi module rebuild](#wi-fi-module-rebuild-on-the-server)
above) and installed at `/system/lib/modules/ath6kl_sdio.ko`; the kernel image
is not touched.

Apply from the root of the kernel tree:

    git apply /path/to/0007-ath6kl-Disable-HTC-receive-bundling.patch

Then rebuild `ath6kl_sdio.ko` (and repackage only the module).

## 0009 — MAX17048 read-error proposal (NOT APPLIED)

[`0009-max17048-reject-incomplete-measurement-reads.patch`](kernel-patches/0009-max17048-reject-incomplete-measurement-reads.patch)
is a separate proposal, **SADECE KAYNAKTA**. Neither kernel tree was modified.
It requires `i2c_transfer(..., 2) == 2`, preserves negative errors through
RCOMP consumers, and prevents failed SOC/VCELL reads from changing cached
measurements or the voltage average. Failed reads increment separate counters
and emit rate-limited diagnostics. Probe requires valid initial measurements;
the alert handler avoids low-battery decisions based on failed reads.

Validation: `git apply --check` against the build kernel passed. The actual
read/conversion functions extracted from the proposed source passed host
ASan/UBSan tests with negative errors, zero/one-message transfers and successful
transfers. This is not a kernel compile or a hardware I2C fault test.

Risks requiring owner review before application: a transient error during probe
now fails fuel-gauge registration; later failures retain stale measurements,
whose age is not exposed through power_supply. The driver has pre-existing
concurrent readers, and the counters are diagnostic rather than atomic totals.
The low-battery wakelock remains held if alert-time measurement/RCOMP fails,
pending a later valid worker sample; repeated I2C failures can prevent suspend.
Caller handling of registration failure and long outages needs handset review.
The proposal also guards the two previously unconditional msm_battery
fuel-gauge set_property calls (temperature and reset); a failed initial probe
leaves the board's fuel-gauge pointer null. Reset then returns `-ENODEV`, and
temperature processing skips the RCOMP callback. These guards were source
reviewed; the extracted-function test covers the MAX17048 reads/conversions.
This does not establish the cause of the reported percentage jump. Battery
model, SOC scaling, RCOMP constants, protected touch/OC/config choices are unchanged.
