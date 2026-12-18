# Bluetooth v4 handoff — 2026-12-18

This is the Git-safe current progress note. The external historical log is
`~/ky-evidence/PROGRESS.md`; detailed results and source audit are in
`VALIDATION_2026-12-17.md`, section “independent Bluetooth v4 audit”.

| Before → after | Label | Evidence file | Rollback |
| --- | --- | --- | --- |
| v4 prepared → independently audited and installed HAL verified as `150af9cd…` | **DOĞRULANDI** | `~/ky-evidence/bt-v4-review-20261218/package-audit.json` | ZIP `d2a36bfc…` restores exact pre-v4 `81976166…` HAL |
| Event-mask error and no discovery → status `0x00`, nine EIR results, IO capability/confirmation events | **DOĞRULANDI** | Same evidence root: `bluetooth-manager.txt`, `hci-metadata.json` | Pre-v4 rollback loses the mask fix |
| Pairing unknown → QCY bonded, authenticated/encrypted and profile-connected; Redmi fails after two 30.225-s confirmation windows | **DOĞRULANDI** | `hci-metadata.json`, `bluetooth-manager.txt` | No bond removed |
| Owner reports late pairing UI → Settings pairing-dialog ANR and Bluetooth 67% CPU in the ANR window; no HCI confirmation reply for failed attempts | **GEÇİCİ DOĞRULANDI** (host responsiveness cause) | `logcat.txt`, `dropbox-anr.txt`; missing ANR traces limit attribution | No new correction installed |
| Connected QCY → owner reports silent music; underflow/congestion, active playback capture pending | **GEÇİCİ DOĞRULANDI** | `logcat.txt`, audio service dumps | No audio change |
| High load during pairing → idle BT 0.39%; UART/bluesleep locks still active with USB attached | **GEÇİCİ DOĞRULANDI** | `idle-metadata.json`, private before/after counters | No power/kernel change |
| Full-file snoop off → enabled through its Settings switch without root/restart; valid header verified | **DOĞRULANDI** | `snoop-enabled-state.txt`, `v4-live-start.btsnoop` | Disable that switch and restore secure `bluetooth_hci_log` to original `null` after capture |

The complete live `system/bt` diff is HFP parser (exact replay patch) plus L2CAP
(exact 0006). Controller/privacy files equal their HEAD versions. The helper
now reconstructs all four reviewed files from pinned HEAD plus patches outside
`/srv`. Other audited projects and patch-equality exceptions are listed in
VALIDATION; no live changes were reverted. Protected kernel hashes match.

The owner completed active QCY playback and heard no sound. The private
`bt-v4-review-20261218/playback/` capture verifies an active, unmuted A2DP music
route at volume 15/15. Its 4,584 SBC frames decode without errors to nonzero
PCM: 44.1-kHz joint stereo, bitpool 43, **272.9 kbit/s**. The configured
115200-baud UART has only **83.8 kbit/s** ideal data capacity before BCSP
overhead; observed outgoing HCI ACL is **31.5 kbit/s**. This verifies a capacity
mismatch, while the claim that it explains all silence is provisional.
Bluetooth CPU was 10.76% in the bounded playback sample. The new crash buffer
was empty. Full snoop/USB were active; this is not a battery measurement.

The owner switched HCI logging off. Secure value **0** was independently read,
then its original **null** restored. The full 1,052,165-byte file remained
byte-identical across at least five seconds and all 5,861 records parse.
Restoration is **DOĞRULANDI**; Bluetooth stays ON. Private evidence:
`playback/snoop-restoration.json` and `playback/snoop-restored.txt`.

The final single corrective iteration is now **v5, prepared but uninstalled**:
RAM-only UART bitrate 921600, retaining current parity/no-flow and all 74 PS
keys. On failure it tries one bounded baseline recovery/reload at 115200.
The old 5.5-s serial deadline applies. The real generated function passed
ASan/UBSan fault injection; ARM vendor-module build passed with read-only /srv
and one source bind. No live source or kernel edit occurred. Runtime baud,
fallback and audible audio remain **TEST EDİLMEDİ**.

Artifacts: `~/kylessopen-artifacts/bt-transport-v5/artifacts/`.

| Before → after | Label | Evidence file | Rollback |
| --- | --- | --- | --- |
| No transport trial → install ZIP `a7ba2fd9…`, vendor payload `616befb9…` | **SADECE KAYNAKTA** (runtime); **DOĞRULANDI** (build/package) | `AUDIT.json`, `SHA256SUMS`, `../build/host-test.txt` | Separate v5 rollback ZIP `9334868d…` |
| Original vendor rollback only → exact running-vendor backup `beab4278…` retained | **DOĞRULANDI** | `../backup/libbt-vendor.so.pre-v5`; ZIP payload equality | v5 rollback restores vendor only, keeps v4 HAL and PSR |

Next physical step: owner installs v5 through TWRP and boots Android (required
boots grouped in that one trial). Agent does not flash/reboot. First verify
installed hashes and fast/fallback startup; ask for playback separately.
If v5 does not resolve audio/Redmi, park remaining issues; no v6. Actual SCO
audio remains open. Current phone files still equal vendor `beab4278…` and
v4 HAL `150af9cd…`; build `out` now contains the uninstalled trial and must not
be silently reused for a baseline ROM. No address operation, device install,
reboot, or unrelated USB/boot/widget change occurred.
