## Editor ##

# Editor
- Line Instancing for tools
- Blue Canvas Edge lines for Editor Mode
- Model Inspector for Blocks, Characters, Items

# Tools #
- resources viewer - show io folders, with sub files of loaded resources
- terminal log text list
- chunk debugger - show lods of chunks etc
- character debugger - show number per tunk2D of npcs

# Position Debugger
- Debug Component for Position Curve (float3 curve)
- Position Y chart - showing fluctuations - use to stabilize physics
- Position atm shakes when grounded
- If unstuck disabled, it will fall through ground when loading

# Nodes
- Nodegraph UI - show a node graph full of nodes and connections
- simple print blueprint function that logs a blueprint nodes

- Terminal UI
- test key for keyboard navigation mode

- TextureData UI in Inspector Label
- Scrollbar horizontal
- bar at bottom of texture to resize individual component
- Component Element for a list (MeshIndicies, etc)
	- using folded button group
- Resizable Windows
	- add corner button to bottom right
	- debug when release + hold system for the dragging
- Editor Style function that sets:
	- window_color
	- font_size
	- element_font_color + outline
	- header_font_size
	+ header_font_color + outline
- dock hierarchy/window on left of window
	- left drag to edge and release
	- add a button on header to restore from docked
- tag filter dropdown on header of hierarchy
	- Block, Item, Stat, Etc
	- Just add a list of tags for now to it
- Slider UI - visually show points to with little up arrows
Engine [Builds]:
- windows build in zelder, make a bsh/windows.sh
- make builder:
	- build android
	- push to itch io
- move import modules into a new module - which will only be included when building zengine workflow (with another define)
- prefabs should spawn children too
Module [Nodes]:
- create generic variables for our nodes
- our head blueprint needs a l_eye_size r_eye_size
- set these variables on process
- for eye size, its a paint sphere, we can hook a input node up to the fill node

## Visual tests

In debug builds, press **J**, choose **Window → Tests**, or enter `/show-tests` in the terminal. The window groups the app's visual test entities into 2D UI, 3D UI, World, and Stress tabs. Use a button or enter a command such as `/test text` to run the same test. The app registers these tests before a realm loads.

Each button links to its test through `VisualTestLink`. A `Run` observer executes the tagged test for the requesting player. The Text, cube, mass chunk, and persistent 3D UI previews expire after 15 seconds through `DestroyInTime`. Popup3 uses its own short lifetime. World tests that need a realm, character, or camera report the prerequisite.

## Gizmos

Press **G** or open the Options **Debug** tab to change gizmo settings. Both read the app's settings, so the terminal can use the same controls. Try `/toggle gravity-gizmos`, `/toggle intersects`, or `/set lights-gizmos 2`. Lights uses 0 for off and positive values for octree depth plus one. **Bones Preset** sets Bone Gizmos, Transparent Mesh, and Paint Weights together. Terrain, Character, and Vode bounds use child debugger entities. Each child draws its target’s bounds using the target’s current transform. Set its gizmo mode to 0 to remove the debugger children.
