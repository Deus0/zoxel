# Engine modules

A top-level module owns one build object. Its submodules share that object and have their own public headers so their interfaces can be reviewed separately. For example, the transforms header includes hierarchy, layouts, transforms2 and transforms3. Layouts includes containers. [Transforms interface](../../src/transforms/_.h)

## Generating interfaces

Edit declarations and function definitions in their owning source files. Run `bash bsh/build_headers.sh` to regenerate the headers for the foundation and transforms trees. The desktop build also runs this script. Generated headers identify the script on their first line. An unchanged header keeps its timestamp.

The component scan expands the Zoxel declaration macros. A value component exports its value type and shared ID. A custom component exports the struct and its shared ID. A tag exports the tag and ID declarations.

The function scan asks GCC for signatures from the foundation and transforms sources in the generator's baseline configuration. It emits a prototype in the owning header when another module or game source names the function. Function pointer assignments count as references. Static functions remain local. The scan uses source identifiers, so macro-built call names and platform-specific branches need explicit verification when migrating a module. The generator emits typedefs required by the prototypes, including callback types. [Header generator](../../bsh/build_headers.sh)

Run `bash bsh/tools/test_component_headers.sh` to exercise component moves, type changes and a separate caller whose function signature changes. Run `bash bsh/tst.sh transform_hierarchy` to exercise the linked game.

## Build state and the next split

Keep engine compilation in the existing Bash build and let the compiler report dependencies. When changing the build, count both the tools a contributor must install and the project-specific code they must maintain. Header generation currently requires Bash, GCC and Python 3 with its standard library.

The desktop build caches `_.o`, `transforms.o`, `main.o` and library objects under `obj/<build-key>/`. The first two currently own extracted component IDs. The function implementations still compile through the unity entry point. Dependency files track included source and header changes. [Bash object build](../../bsh/objects.sh)

Run `bash bsh/build.sh zoxel --opengl --logs --check-modules` to compile each module entry point independently with the selected target flags. Transforms consumes the foundation header during this check. Each failure reports its first compiler error and the command exits unsuccessfully if either module fails. Linking and incremental rebuild behavior are separate checks.

To finish the split, start with the foundation. Export the globals other modules access using extern declarations. Put shared macros and inline helpers where callers can see their definitions. Check any function-local static state before sharing an inline definition across translation units.

Compile the foundation entry point once with the target's flags and have the unity entry point consume its header. Then do the same for transforms, keeping its submodules in the parent object. Verify symbol ownership with the linker and run the module tests. Change a private function body and confirm only the owning object recompiles before linking. Repeat with no edits and confirm compilation and linking are skipped. Repeat the build for the supported target configurations before extending the split to other modules.
