// Spawn a basic invisible panel and a scrollbar
//  - used with list or grid entities
//  - horizontal_bar: a list's, for rows wider than it (a grid fits its columns to its width, it has none)
// TODO: Set scrollbar visible/invisible based on list count
// TODO: spawn list panel, and scrollbar as children of list entity

// NOTE: Set children on scrollview after spawning
entity spawn_scrollview(
    ecs *world,
    entity parent,
    int2 position,
    int2 size,
    float2 anchor,
    byte scrollbar_width,
    int visible_count,
    int max,
    byte scrollbar_visible,
    byte horizontal_bar)
{
    zox_instance(ui_prefab_for(world, prefab_layout2, parent));    // its 3D twin under a 3D parent
    zox_name("scrollview");
    zox_add(e, Scrollview);
    zox_set_parent_non_fragment(world, e, parent);
    ui_layer3_set(world, e, parent);
    zox_setv(e, LayoutPosition, position);
    zox_setv(e, LayoutSize, size);
    zox_setv(e, Anchor, anchor);
    // spawn scrollbar
    {
        scrollbar_width *= ui_scale;
        int scrollbar_margins = 0;
        int2 scrollbar_position = (int2) { -(scrollbar_width / 2) - scrollbar_margins, 0 };
        int2 scrollbar_size = (int2) { scrollbar_width, size.y };
        spawn_scrollbar(
            world,
            e,
            scrollbar_position,
            scrollbar_size,
            scrollbar_margins,
            visible_count,
            max,
            scrollbar_visible,
            e,
            0);
        if (horizontal_bar && scrollbar_width && !ui_is3D(world, parent)) {
            spawn_scrollbar(world, e, (int2) { 0, (scrollbar_width + 1) / 2 },
                (int2) { size.x, scrollbar_width }, 0, 0, 0, 0, e, 1);
        }
    }
    return e;
}
