# Engine arguments and terminal commands

The in-game terminal is a debug HUD panel. The physical grave key (`` ` `` / `~` on a US keyboard) toggles it. Use Up and Down to scroll recent output. [Current terminal](../../src/huds/sys/terminal.c)

## Terminal UI

The field takes focus on open. Enter submits the line and clears the field. Escape or the grave key closes the panel. Drag the bottom grip to resize the panel. The log is clipped above the input field and displays as many recent lines as fit. The panel retains recent output across close and reopen.

## Setting commands

The terminal UI has an exclusive `ArgManagerLink` to the app, which owns the named `Arg` entities alongside its settings. Core imports Args before Settings. Each setting spawns a companion arg under the app. Arg names use lower case and replace spaces with hyphens, so `Grass Animation` becomes `/set grass-animation <value>`. This keeps commands available across realm changes and at the main menu. A dedicated manager can later own the same children.

1. Enter adds a submit event to the focused field. Its observer reads the line, splits the command name from the remaining text, and follows the console's `ArgManagerLink`. For `/set fog 0.3`, walk the manager's direct children tagged `Arg` and match setting args by `ZoxName` against `fog`. The shared help arg lists command usage from these same children. Report an unavailable manager or unknown command in the submitting console. [Input system](../../src/ui/elements2/sys/input.c)
2. Dispatch the matched arg with the remaining text and the submitting console as invocation-specific data. Create a short-lived invocation entity with the argument text and links to the arg and the submitting console. A result observer returns the reply and deletes the invocation. Two consoles can run the same arg independently.
3. Give setting args a `SetSetting` tag and a `SettingLink` to their app-owned setting. One generic observer handles invocations of tagged args. It follows the link, reads the setting's type and bounds, validates the input, and writes the value through the settings path. For Fog, accept one finite float in the range 0–1. The existing rendering observer applies the change on `Dirty`, and `Refresh` queues the save. Send usage or the result to the submitting console. [Fog observer](../../src/rendering/sys/settings.c) · [Settings](settings.md)
4. Other args can select their own observer by tag. An in-game test command, for example, could dispatch through the same terminal lookup and let the test module handle execution.

`SettingLink` is an exclusive zox relationship shared by setting commands and Options controls. [Declaration](../../src/_/settings/com/_.c) · [Options controls](../../src/huds/ins/settings.c)

Use `/toggle <setting>` for on/off byte settings. For example, `/toggle bone-gizmos` flips Bone Gizmos in debug builds. The command looks up the same setting arg as `/set` and uses the same apply and save path. Use `/set` with an explicit value for sliders and modes.

## Launch flags

`--help` and `/help` invoke the same ECS help command. At startup it prints launch options to standard output before the window and audio modules load. In the HUD it lists the app’s registered commands.

The engine processes launch flags before the app and its settings entities exist. `--fog 0.3` and `/set fog 0.3` share the core numeric parser and Fog's bounds. A valid launch flag seeds Fog and takes precedence over the settings file. A missing, malformed, non-finite, or out-of-range value is ignored with a warning. The console applies live settings changes through its observer. Flags needed before app initialization, such as `--headless`, stay launch-only. [Launch flags](../engine/commands.md) · [Startup order](../../src/main.c)
