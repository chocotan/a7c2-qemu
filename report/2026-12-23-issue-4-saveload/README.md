# Issue #4 experimental Save/Load diagnostic workaround

**This is a temporary, opt-in experiment, not a final fix.** The default configuration is unchanged: the additional behavior requires the existing guarded functional-camera/Backup profiles plus `MENU_FUNCTIONAL_CAMERA_LAYOUT=high-ddr-6g-v1`. Issue #4 tracing additionally requires `MENU_ISSUE4_SEM_TRACE=1`.

## Included scope

- Validate the final DTB's 6 GiB high-DDR window before admitting the functional-camera and HDMI mailbox physical pages. The 5 GiB default remains unchanged.
- Drive the real Save/Load menu navigation, verify the reviewed target pixels by digest, and check OK release, follow-up input, power save, DOWN wake, and SD export. No reference screenshots or runtime outputs are source dependencies.
- Keep APO wake available in the functional-camera profile and bind the post-wake BB timecode request to one wake-episode generation. A repeated request or an invalidated episode is refused rather than applied twice.
- For opcode 4072, store request bytes 8/9 in the existing parameter owner's P+0x348/+0x349, set their known bits, read them back from that same owner, and release the original request. No reply/ACK or EE/publication claim is generated.
- Retain the already used `diagnostic-cp302c-reply-only-v1` and diagnostic control chain as explicit experimental inputs. The UDATE/touch and pinned real-data Backup/PCI profile are dependencies of the validated configuration, not proof of original-CP execution.

The probe requires an already prepared, pinned Backup/6 GiB profile (`MENU_BACKUP_SYNC=virtual-primary-v1`, `MENU_DTB`, `QEMU_SONY_BACKUP_FILE`, and the corresponding PCI/QEMU flags). Preparation must also provide `source/pci-hardware-build.json` with `binary_sha256` equal to the pinned Backup QEMU hash and `pcidma_verified=false`, `capture_verified=false`; this local build receipt is an explicit external input, not a baseline-tracked or newly committed artifact. Backup preparation outputs, firmware, kernel modules, and other large assets are intentionally not committed. With that environment and the complete existing guarded functional-camera profile, the regression entry is:

```sh
python3 -B report/2026-12-07-issue-2-input-stall/probe.py \
  --product "$PWD" --output "$PWD/runtime/diagnostics/NEW-ISSUE4-RUN" \
  --issue4 --issue4-mode-p
```

After wake, the existing command mailbox can issue two MENU actions followed by `{"action":"stop"}`; normal shutdown performs SD export and readback. The runner refuses blind OK if either reviewed pixel digest differs.

## Verified diagnostic evidence

The final pre-commit regression is `runtime/diagnostics/issue-4-temp-commit-vm8` with its guest run at `runtime/analysis/menu-runs/issue4-issue-4-temp-commit-vm8`. Its host payload, guest build receipt, and independently rebuilt index observer all have SHA-256 `7154c11d1d5feb0c8f505411c0754cea69845e30b90deef7931d56d7ea761da7`. The probe exited 0 and observed:

- real 4072 parameter commit/readback (`fields=0,0`, `known_mask=0x3`) and request free, with no reply;
- group0 sequence `0x111`, `sequence_save_load_settings_activate`, and the matching condition wait/notify;
- Save/Load target transition and CONFIRM release, subsequent DOWN/MENU input, power-save completion, DOWN-triggered APO/UPM wake, and return to shooting;
- post-wake BB 0401 commit with `dfmode=0`, normal SD export/readback (`fsck_rc=0`), and owned QMP/debugger cleanup.

Those logs and images remain local diagnostic evidence and are not part of the source commit. Separate host groups completed with 4281 passed + 294 subtests, 4285 passed + 150 subtests, and the post-review 4072 group with 4225 passed; no group is being summed with or substituted for the real VM chain.

## Remaining limitations

- The successful configuration still uses diagnostic CP302c and other diagnostic control replies. It does not establish the missing original-CP 402d/4014/4057/409d/4000 producers/publication contracts.
- The 4072 component proves only the two real parameter stores/readback/free. It does not prove EE application, setting publication, original-CP behavior, physical ASIC behavior, or capture.
- The probe's top-level `resolved` remains false. This experiment does not prove that every settings file is saved and restored, nor does it replace validation of no-card/default-cold-boot/other-mode cases.
- Host tests and this diagnostic VM chain are separate evidence levels. Neither alone is a production fix or hardware compatibility claim.
