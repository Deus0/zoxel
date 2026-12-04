# Editor
The editor tools inside the game: the visual tests window and gizmos. The editor app (zedit) is planned in
[plans/editor.md](../plans/editor.md); its tasks are in [todo.md](../todo.md#editor).

## Visual tests

In debug builds, press **J**, choose **Window → Tests**, or enter `/show-tests` in the terminal. The window groups the app's visual test entities into 2D UI, 3D UI, World, and Stress tabs. Use a button or enter a command such as `/test text` to run the same test. The app registers these tests before a realm loads.

Each button links to its test through `VisualTestLink`. A `Run` observer executes the tagged test for the requesting player. The Text, cube, mass chunk, and persistent 3D UI previews expire after 15 seconds through `DestroyInTime`. Popup3 uses its own short lifetime. World tests that need a realm, character, or camera report the prerequisite.

## Gizmos

Press **G** or open the Options **Debug** tab to change gizmo settings. Both read the app's settings, so the terminal can use the same controls. Try `/toggle gravity-gizmos`, `/toggle intersects`, or `/set lights-gizmos 2`. Lights uses 0 for off and positive values for octree depth plus one. **Bones Preset** sets Bone Gizmos, Transparent Mesh, and Paint Weights together. Terrain, Character, and Vode bounds use child debugger entities. Each child draws its target’s bounds using the target’s current transform. Set its gizmo mode to 0 to remove the debugger children.
