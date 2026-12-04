#!/usr/bin/env bash
# Exercise the real header generator against an isolated copy of the modules.
set -euo pipefail
cd -- "$(dirname -- "${BASH_SOURCE[0]}")/../.."
fixture=$(mktemp -d)
trap 'rm -rf -- "$fixture"' EXIT
mkdir -p "$fixture"/{bsh/tools,src}
cp bsh/build_headers.sh "$fixture/bsh/"
cp bsh/tools/component_interface.py "$fixture/bsh/tools/"
cp -R src/_ src/transforms "$fixture/src/"
cp src/{defines,includes}.c "$fixture/src/"
ln -s "$PWD/inc" "$fixture/inc"
cd "$fixture"
module=src/transforms/transforms3
ids="$module/com/ids.c"
entry="$module/com/_.c"
cp "$ids" original.c
cat > declarations <<'C'
#define probe_component(T) zoxc_float(T)
probe_component(HeaderProbe);
typedef struct { int count; float weight; } HeaderRecord;
zoxc_custom(HeaderRecord);
C
cat declarations >> "$ids"
bash bsh/build_headers.sh
cp "$module/_.h" expected.h
cp original.c "$ids"
sed -i '/#include "ids.c"/r declarations' "$entry"
bash bsh/build_headers.sh
cmp expected.h "$module/_.h"
cat > caller.c <<'C'
#include "transforms/_.h"
_Static_assert(__builtin_types_compatible_p(__typeof__(((HeaderProbe*)0)->value), EXPECT_TYPE), "component type");
void update(HeaderRecord *record) { record->weight = record->count; }
void register_probe(ecs *world) {
    zoxd(HeaderProbe);
    zoxd_tag(EulerOverride);
    zoxd_nf_tag(CameraTransform);
    zoxd_float(Scale1);
    zoxd_float3(Position3D);
    zoxd_uint(ChildIndex);
}
C
cc -std=gnu99 -Isrc -Iinc/flecs -DEXPECT_TYPE=float -fsyntax-only caller.c
sed -i 's/zoxc_float(T)/zoxc_double(T)/' "$entry"
bash bsh/build_headers.sh
cc -std=gnu99 -Isrc -Iinc/flecs -DEXPECT_TYPE=double -fsyntax-only caller.c

# A separate module calls the function through its generated prototype.
mkdir -p gam/probe
cat > gam/probe/caller.c <<'C'
#include "transforms/transforms3/_.h"
int inspect(const HeaderRecord *record) { return shared_header_probe(record); }
C
cat >> "$entry" <<'C'
static int local_header_probe(const HeaderRecord *record) { return record->count; }
int shared_header_probe(const HeaderRecord *record) { return local_header_probe(record); }
C
bash bsh/build_headers.sh
cc -std=gnu99 -Werror=implicit-function-declaration -Isrc -Iinc/flecs -fsyntax-only gam/probe/caller.c
if grep -q 'local_header_probe' "$module/_.h"; then exit 1; fi
sed -i 's/int shared_header_probe(const HeaderRecord \*record)/int shared_header_probe(const HeaderRecord *record, int index)/' "$entry"
bash bsh/build_headers.sh
if cc -std=gnu99 -Isrc -Iinc/flecs -fsyntax-only gam/probe/caller.c 2>/dev/null; then exit 1; fi
sed -i 's/shared_header_probe(record)/shared_header_probe(record, 0)/' gam/probe/caller.c
cc -std=gnu99 -Isrc -Iinc/flecs -fsyntax-only gam/probe/caller.c
