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

Snoop restoration through injected Settings touches failed: secure setting is
still **1**, not restored to original null. Next physical step: owner turns
off only “Bluetooth HCI araştırmayı etkinleştir” in Developer options and
reports completion. Agent then restores original null and verifies logging
stopped. Do not substitute a Bluetooth restart or root/ADB setting change.

One corrective iteration remains, not yet built or installed. It must address
transport capacity; routing alone cannot carry this SBC bitrate. Prepare one
justified bounded RAM-only transport trial with current-vendor rollback, or
park audio if none can be justified within the budget. Redmi/SCO remain open.
No address provisioning, kernel change, target build, device flash/reboot, or
unrelated USB/boot/widget work occurred.
