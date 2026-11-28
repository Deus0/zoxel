byte editor_font_thickness = 4;
byte editor_button_corner = 3;   // a row's corner cut, smaller than a game button's
// GitHub's dark theme: canvas #0d1117, panels #161b22, borders #30363d, text #e6edf3, muted #7d8590, accent #1f6feb
color editor_window_fill = (color) { 13, 17, 23, 245 };
color editor_window_outline = (color) { 48, 54, 61, 255 };
color editor_header_fill = (color) { 22, 27, 34, 255 };
color editor_header_outline = (color) { 48, 54, 61, 255 };
color editor_color_font = (color) { 230, 237, 243, 255 };
color editor_color_fonto = (color) { 125, 133, 144, 255 };
byte editor_fonto_thickness = 0;
color editor_button_fill = (color) { 33, 38, 45, 255 };
color editor_button_outline = (color) { 48, 54, 61, 255 };
color editor_hover_fill = (color) { 31, 111, 235, 255 };

// button_font_thickness_fill
// button_font_thickness_outline
// button_font_resolution
entity hierarchy_list_open;      // the open hierarchy list: its tree refreshes when entities spawn into it
byte hierarchy_changed;          // its tree changed this frame (hierarchy_child_event), refreshed once (hierarchy_refresh_system)
