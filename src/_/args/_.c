// Named args belong to a manager. Invokers can link to any manager.
zox_tag(Arg);
zox_tag(ArgManagerLink);
zox_tag(ArgLink);
zox_tag(ArgReplyLink);
zox_tag(ArgInvoke);
zox_tag(ArgResultReady);
zox_tag(ArgHelp);
zoxc_fixed_string(ArgUsage, 96);
zoxc_fixed_string(ArgText, 128);
zoxc_fixed_string(ArgResult, 4096);

static inline entity spawn_arg(ecs* world, entity manager, const char* name) {
    const entity arg = zox_new();
    zox_add(arg, Arg);
    zox_set_parent(world, arg, manager);
    set_ZoxName(world, arg, name);
    return arg;
}

static inline entity find_arg(ecs* world, entity manager, const char* name) {
    if (!zox_valid(manager)) {
        return 0;
    }
    iter children = zox_children(world, manager);
    while (zox_children_next(children)) {
        for (int i = 0; i < children.count; i++) {
            const entity child = children.entities[i];
            if (!zox_has(child, Arg)) {
                continue;
            }
            const ZoxName* child_name = zox_get(child, ZoxName);
            if (child_name && !strcmp(child_name->value, name)) {
                zox_children_end(children);
                return child;
            }
        }
    }
    return 0;
}

static void invoke_arg(ecs* world, entity arg, entity reply, const char* text) {
    const entity request = zox_new();
    zox_link(world, request, ArgLink, arg);
    if (reply) {
        zox_link(world, request, ArgReplyLink, reply);
    }
    set_ArgText(world, request, text);
    zox_add(request, ArgInvoke);
}

static void finish_arg(ecs* world, entity request, const char* message) {
    set_ArgResult(world, request, message);
    zox_add(request, ArgResultReady);
}

static byte parse_arg_number(const char* text, double* value) {
    char* end;
    const double parsed = strtod(text, &end);
    if (end == text || *end || !isfinite(parsed)) {
        return 0;
    }
    *value = parsed;
    return 1;
}

#include "help.c"

void import_args(ecs* world) {
    zox_module(args);
    zoxd_nf_tag(Arg);
    zoxd_nf_link(ArgManagerLink);
    zoxd_tag(ArgLink);
    zoxd_tag(ArgReplyLink);
    zoxd_tag_event(ArgInvoke);
    zoxd_tag_event(ArgResultReady);
    zoxd_nf_tag(ArgHelp);
    zoxd_fixed_string(ArgUsage);
    zoxd_fixed_string(ArgText);
    zoxd_fixed_string(ArgResult);
    zox_on_add(arg_help_event, [none] args.ArgInvoke);
}
