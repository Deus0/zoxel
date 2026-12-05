// NOTE: We keep this off for web default
#ifdef zox_web
byte fullscreen = 0;
#else
byte fullscreen = 1;
#endif
byte fullscreen_override = 0;
byte vsync = 1;
byte is_log_monitors = 1;
byte monitor = 0;
byte maximized = 1;
int2 default_window_position = { 0, 0 };
const int2 default_window_size = { 1280, 720 };
byte minimized = 0;
byte disable_apps_decor = 0;
byte using_gpu = 1;
byte audio_enabled = 0;
byte nosounds = 0;
byte background = 0; // --background: hidden window, no sound, no mouse lock, never pauses
int2 window_size_override = { 0, 0 };   // --1080p: the window this size (tests: screenshots at the game's size)
byte nohud = 0;     // --nohud: the ui isn't drawn (tests: screenshots of the world)
byte noskybox = 0;  // --noskybox: no skybox (tests: a plain camera background)
byte window_resizeable = 1;
byte rendering = 1;
byte is_split_screen = 0;
byte halfscreen = 0;
byte screen_index = 0;
byte screens_count = 1; // assume
