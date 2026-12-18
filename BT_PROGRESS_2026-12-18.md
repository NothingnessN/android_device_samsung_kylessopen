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

Next physical step: QCY music playback for 30 seconds. Capture full HCI/audio
and thread data, then restore snoop logging. Redmi and suitable SIM-free SCO
tests follow separately. One corrective iteration remains; park unresolved
issues if it fails. No address provisioning, native BT crash claim, kernel
change, target build, device flash/reboot, or unrelated USB/boot/widget work.
