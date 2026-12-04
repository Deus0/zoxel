"""Render public component types and shared function declarations for each module."""
from collections import defaultdict
from pathlib import Path
import re
import sys


def shared_functions(signatures, modules):
    candidates = {}
    for line in signatures.read_text().splitlines():
        match = re.match(r'/\* (src/[^:]+):\d+:[NO]F \*/ extern (.*?);', line)
        if match:
            module = next((p for p in Path(match[1]).parents if p in modules), None)
            name = re.search(r'(\w+) \(', match[2])
            if module and name and not name[1].startswith("import_"):
                prototype = match[2].replace(name[1] + " (", name[1] + "(", 1)
                prototype = re.sub(r'\bconst (?:const )+', 'const ', prototype)
                candidates[name[1]] = module, prototype + ";"
    public = set()
    for root in ("src", "gam"):
        for path in Path(root).rglob("*.c"):
            module = next((p for p in path.parents if p in modules), None)
            source = re.sub(r'//[^\n]*|/\*[\s\S]*?\*/|"(?:\\.|[^"\\])*"', " ", path.read_text())
            for name in candidates.keys() & set(re.findall(r'\b\w+\b', source)):
                if candidates[name][0] != module or path.name == "component_registration.c":
                    public.add(name)
    return [candidates[name] for name in sorted(public)]


def render(lines, modules, signatures):
    declarations = defaultdict(list)
    chunks = defaultdict(list)
    maths = []
    owner = None
    for line in lines:
        marker = re.match(r'^# \d+ "([^"]+)"', line)
        if marker:
            path = Path(marker[1])
            owner = next((parent for parent in path.parents if parent in modules), None)
            shared = path.name in {"component_types.c", "component_ids.c", "spinlock_type.c"}
        elif owner:
            if Path("src/_/maths") in path.parents:
                maths.append(line)
            if not shared:
                chunks[owner].append(line)
            for kind, args in re.findall(r'\bzox_header_(tag|component|value)\(([^()]*)\)', line):
                declarations[owner].append((kind, args))

    types = {}
    for module, chunk in chunks.items():
        # Anonymous component structs, including callback members, and simple
        # aliases. Unsupported custom layouts must fail generation explicitly.
        for match in re.finditer(r'\btypedef\s+(?:struct(?:\s+\w+)?\s*\{[^{}]*\}|[\w\s*]+?)\s+(\w+)\s*;', ''.join(chunk)):
            types[match[1]] = (module, match[0])
        for match in re.finditer(r'\btypedef\s+[\w *]+?\(\s*\*\s*(\w+)\s*\)\s*\([^;]*\);', ''.join(chunk)):
            types[match[1]] = (module, match[0])

    output = defaultdict(list)
    emitted = set()

    def emit_type(name):
        if name in emitted or name not in types:
            return
        emitted.add(name)
        module, definition = types[name]
        for word in re.findall(r'\b\w+\b', definition):
            if word != name:
                emit_type(word)
        output[module].append(definition)

    for module, components in declarations.items():
        for kind, args in components:
            if kind == 'value':
                for word in re.findall(r'\w+', args.split(',', 1)[1]):
                    emit_type(word)
                call = f'zoxc_extern({args});'
            elif kind == 'component':
                if args not in types:
                    raise ValueError(f'{module}: missing typedef for {args}')
                emit_type(args)
                call = f'zoxc_id_extern({args});'
            else:
                call = f'zox_tag_extern({args});'
            output[module].append(call)
    # These generated array operations can also be called through token-pasting macros.
    for module, components in declarations.items():
        for kind, name in components:
            if kind == 'component' and name in types and 'spinlock lock;' in types[name][1]:
                output[module].extend([f'void dispose_{name}({name} *ptr);',
                                       f'void initialize_{name}({name} *ptr, int length);'])
    for module, chunk in chunks.items():
        if Path("src/transforms") in (module, *module.parents):
            for match in re.finditer(r'^(entity|float|uint) (\w+)\s*(?:=[^;]+)?;', ''.join(chunk), re.M):
                output[module].append(f'extern {match[1]} {match[2]};')
    for module, prototype in shared_functions(signatures, modules):
        for word in re.findall(r'\w+', prototype):
            emit_type(word)
        output[module].append(prototype)
    # Preserve the compiler's definition order for inline maths and constants.
    # The preprocessor has already removed comments and expanded math macros.
    maths_source = ''.join(maths)
    entries = {}
    for match in re.finditer(r'^static inline [\w *]+?\b(\w+)\s*\([^;{}]*\)\s*\{.*?^\}', maths_source, re.M | re.S):
        entries[match[1]] = (match.start(), match[0])
    for match in re.finditer(r'^static const \w+ (\w+)\s*=\s*[^;]+;', maths_source, re.M):
        entries[match[1]] = (match.start(), match[0])
    required = set()
    references = " ".join(path.read_text() for path in Path("src/transforms").rglob("*.c"))
    pending = set(re.findall(r'\b\w+\b', references)) & entries.keys()
    while pending:
        name = pending.pop()
        required.add(name)
        words = set(re.findall(r'\b\w+\b', entries[name][1]))
        pending.update((words & entries.keys()) - required)
    for _, definition in sorted(entries[name] for name in required):
        for word in re.findall(r'\b\w+\b', definition):
            emit_type(word)
        output[Path("src/_")].append(definition)
    for module, body in output.items():
        for declaration in body:
            for line in declaration.splitlines():
                print(module, line)


if __name__ == '__main__':
    render(sys.stdin, set(map(Path, sys.argv[2:])), Path(sys.argv[1]))
