# Claude Code Instructions

istar-acdata reads what **Assetto Corsa** and **Assetto Corsa Competizione** share: the three shared memory pages
(`acpmf_physics`, `acpmf_graphics`, `acpmf_static`) the games write while they run. It is a Qt 6 Core library under
LGPL-3.0-or-later; applications (istar-wheelstar first) add it as a git submodule with `add_subdirectory()`. It parses
bytes - it does not open, map or send anything, that stays in the application - and the only thing it writes is the
12-byte handshaker of Assetto Corsa's UDP remote telemetry (`remotetelemetry.h`, port 9996) and the four requests of
ACC's broadcasting API (`broadcasting.h`, variable-length messages read field by field, not copied as structs).

It is the sibling of istar-f1data (what F1 2018 sends over UDP) and istar-truckdata (what the truck games keep on disk).
Under Linux the games run in Proton, and the pages appear as `/dev/shm/acpmf_*` only with a bridge in the game's Wine
prefix (simshmbridge); the library does not care where the bytes come from.

## Shared guidelines

Imported from the shared devscripts checkout, so a rule is changed there once and reaches every
project. Claude Code asks once per project whether these files outside the repository may be loaded.

@~/dev/tools/devscripts/claude/base.md
@~/dev/tools/devscripts/claude/cpp.md

## This project

- **Qt Core only.** No Gui, no Network, no KDE Frameworks, no i18n: the library's texts are English (`ParseError`
  messages, the `*Name()` functions), and an application translates by switching over the enum.
- **Public API = everything under `src/acdata/`**, included as `"acdata/<file>.h"`. A rename is a breaking change.
- **The structs in `pages.h` are the layout.** They mirror Kunos' C structs (4-byte alignment, `wchar_t` as the
  Windows UTF-16 `char16_t`), are copied from the page as they are, and `static_assert` their sizes and the offsets
  that matter. A field is never reordered or retyped to look nicer; a nicer view belongs in a function next to it.
- **Sources, in this order:** Kunos' "ACC Shared Memory Documentation" (v1.8.12, the official PDF), then the community
  layouts it was cross-checked against (mdjarv/assettocorsasharedmemory for AC, MIT; acc_shared_memory_rs, MIT/Apache;
  simapi). Where they disagree, the code follows the PDF and the disagreement is written down at the field.
  acr_telemetry is PolyForm Noncommercial: nothing is taken from it.
- **EVO (`evo.h`) packs to 4 bytes and has 8-byte integers**, so its structs sit under `#pragma pack(push, 4)`. A
  nested type with an 8-byte member must be declared under the pragma too (`EvoCarId`), and a packed `quint64` is read
  by value, never bound to a reference - UBSan (`cpp.py verify --sanitize`) catches both.
- **Enum numbers are the game's**, never renumbered. A value the library has no name for is kept as the number.
- **The layout is documented in this repository's GitHub wiki, not in the tree**, field by field, with what it was
  checked against and what is only assumed. The repository is public: nothing private goes into the code, the docs or
  the wiki (no paths of this machine, no homelab names).
- Nothing application-specific: no mapping, no sockets, no polling, no statistics.
- clang-tidy is clean (`python3 Scripts/cpp.py tidy`); a `NOLINT` names its check and says why.
