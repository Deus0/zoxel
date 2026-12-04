#!/usr/bin/env bash
# compile_engine_objects runs inside build_engine with its target flags and cache.
object_needs_build() {
    local source=$1 object=$2 dependencies=$3 line path
    [[ -f $object && -s $dependencies && ! $source -nt $object ]] || return 0
    # GCC -MP writes one empty rule per included file after its dependency list.
    while IFS= read -r line; do
        [[ $line == *: ]] || continue
        path=${line%:}
        path=${path//\\ / }
        path=${path//\\#/#}
        path=${path//'$$'/'$'}
        [[ -e $path && ! $path -nt $object ]] || return 0
    done < "$dependencies"
    return 1
}

compile_engine_objects() (
    mkdir -p "$cache"
    local stage source directory name unit object dep lib relink=0
    stage=$(mktemp -d "$cache/.build.XXXXXX")
    trap 'rm -rf -- "$stage"' EXIT
    local -a units=( $sources ) objects=()
    for source in "${id_sources[@]}"; do
        directory=${source#src/}
        name=${directory%%/*}
        printf '#include "%s"\n' "$source" >> "$stage/$name.c"
    done
    printf '%s\n' '#undef zox_split_ids' '#include "src/defines.c"' '#include "src/includes.c"' \
        '#include "src/_/_.h"' '#include "src/transforms/_.c"' > "$stage/transforms.c"
    for unit in "$stage"/*.c; do
        [[ -f $unit ]] || continue
        source="$cache/${unit##*/}"
        cmp -s "$unit" "$source" || mv "$unit" "$source"
        units+=("$source")
    done
    local -A seen=()
    for source in "${units[@]}"; do
        name=${source##*/}
        name=${name%.c}
        if [[ -n ${seen[$name]:-} ]]; then
            echo "Object name collision: $source and ${seen[$name]}" >&2
            return 1
        fi
        seen[$name]=$source
        object="$cache/$name.o"
        dep="$cache/$name.d"
        if object_needs_build "$source" "$object" "$dep"; then
            echo "+ Compiling [$source]"
            $compiler $flags -MMD -MP -MF "$stage/$name.d" -MT "$object" -c "$source" -o "$stage/$name.o"
            mv "$stage/$name.d" "$dep"
            mv "$stage/$name.o" "$object"
            relink=1
        fi
        objects+=("$object")
        if [[ $object -nt $cache/engine ]]; then relink=1; fi
    done
    for lib in $libs; do
        if [[ -f $lib && $lib -nt $cache/engine ]]; then relink=1; fi
    done
    if [[ ! -f $cache/engine || $relink == 1 ]]; then
        echo "+ Linking [$cache/engine]"
        local suffix=""
        [[ ${output_extension} == "exe" ]] && suffix=".exe"
        $compiler $flags "${objects[@]}" -o "$stage/engine${suffix}" $libs
        mv "$stage/engine${suffix}" "$cache/engine"
    fi
)
