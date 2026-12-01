# ALIEN MODS — FF MAX 2.133.1 (root only)

No GameGuardian, no driver, no KPM. Pure `su` + `/proc/pid/mem` (PTRACE_SEIZE, game freeze hoy na).

## Build
1. Repo push koro
2. Actions -> Build APK -> run sesh hole artifact theke APK nao
3. Install (unknown sources on)

## Start flow
1. App open -> 4 ta check: game, version 2.133.1, root, overlay
2. Sob green hole START enable
3. START -> panel sathe sathe float + FF Max auto open
4. Bubble tap -> panel hide/show

## Offset update
Panel er `AUTO-FIND OFFSETS` chapo -> `/data/data/com.alien.mods/files/found.h`
-> value gulo `app/src/main/cpp/offsets.h` e paste -> rebuild.

## Note
- arm64 only, root must
- `P_HEADSHOT_DATA` 0 hole headshot sudhu NOP, pct value ESP label e dekhabe
- Daemon lagle `su` theke `pkill -f aliend`
