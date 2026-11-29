// Core Elements
zox_tag(Element);
zox_tag(Element2D);
zoxc_entity(Prefab3);       // a 2D prefab's 3D twin, spawned instead under a 3D parent (ui_prefab_for)
zox_tag(ElementLink);      // links to a UI element, i.e. a zevices virtual joystick
zox_tag(ElementLinks);     // links to many UI elements, i.e. a characters 3D UIs
zox_tag(UIHolderLink);     // a 3D UI links to its holder, it is deleted with it
zoxc_int2(ElementMargins);
zoxc_color(ElementFillColor);
zoxc_color(ElementOutlineColor);
// Canvas
zox_tag(CanvasOverlay);
// Navigating
zox_tag(NavigationElement);
zoxc_byte(NavigatorState);
zoxc_double(NavigatorTimer);
zox_tag(NavigatorDisabled);     // a navigator off while its player plays (huds/eve/navigator.c): in game nothing's selected
// Bars
zoxc_float(BarLevel);
zoxc_byte(FontSize);
zoxc_byte(ElementFontSize);
// Misc
zox_tag(MouseElement);
// Hiding: an element shrinks away after this many seconds idle, pops back in when poked (ui_poke, ui/sys/auto_hide.c)
zoxc_float(AutoHide);
zoxc_double(AutoHideTime);     // when it was last poked
zox_tag(AutoHidden);
zox_tag(UIClosing);           // popping out, deleted once it has (ui_pop_out): a toggle reads it as closed

// its settings, each its own tag (a setting's observer finds it by it, not its name)
zox_tag(SettingUIScale);

void zox_components_elements(ecs *world) {
    zoxd_tag(SettingUIScale);

    zoxd_entity(Prefab3);
    zoxd_float(AutoHide);
    zoxd_double(AutoHideTime);
    zoxd_tag(AutoHidden);
    zoxd_tag(UIClosing);
    zoxd_tag(Element);
    zoxd_tag(Element2D);
    zoxd_nf_link(ElementLink);
    zoxd_nf_links(ElementLinks);
    zoxd_nf_link_owned(UIHolderLink);
    zoxd_int2(ElementMargins);
    zoxd_color(ElementFillColor);
    zoxd_color(ElementOutlineColor);
    // Navigation
    zoxd_tag(NavigationElement);
    zoxd_double(NavigatorTimer);
    zoxd_byte(NavigatorState);
    zoxd_tag(NavigatorDisabled);
    // Misc
    zoxd_byte(FontSize);
    zoxd_tag(MouseElement);
    zoxd_byte(ElementFontSize);
    zoxd_float(BarLevel);
    // Canvas
    zoxd_tag(CanvasOverlay);
}
