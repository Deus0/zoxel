/*
 * +------------------------------------------------------------------+
 * | Zox Module: Genetics                                             |
 * |                                                                  |
 * |  Traits - Inheritance - Breeding - Mutations - Variation         |
 * |                                                                  |
 * +------------------------------------------------------------------+
 */

zoxc_arrayd(Genome, byte)
zox_tag(GenomeLink);

// Genomes own their packed bytes independently of any live brain.
entity spawn_genome(ecs* world, const byte* bytes, int length) {
    if (!bytes || length <= 0) {
        return 0;
    }
    entity e = zox_new();
    zox_add(e, Genome);
    Genome* genome = zox_get_mut(e, Genome);
    resize_Genome(genome, length);
    if (genome->length != length) {
        zox_delete(e);
        return 0;
    }
    memcpy(genome->value, bytes, length);
    return e;
}

void import_genetics(ecs* world) {
    zox_module(genetics);
    zoxd_arrayd(Genome);
    zoxd_nf_link(GenomeLink);
}
