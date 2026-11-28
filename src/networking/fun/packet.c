// writing and reading packets: little endian, every read and write bounds checked
//  - a write that doesn't fit clears ok (nothing is sent), a read past the end clears ok (the packet is dropped)

static inline PacketWriter packet_writer(byte type) {
    PacketWriter w = { .size = 1, .ok = 1 };
    w.data[0] = type;
    return w;
}

static inline void packet_write_bytes(PacketWriter* w, const void* data, int size) {
    if (!w->ok || w->size + size > zox_packet_max) {
        w->ok = 0;
        return;
    }
    memcpy(w->data + w->size, data, size);
    w->size += size;
}

static inline void packet_write_byte(PacketWriter* w, byte value) {
    packet_write_bytes(w, &value, 1);
}

static inline void packet_write_ushort(PacketWriter* w, ushort value) {
    const byte b[2] = { value & 0xff, value >> 8 };
    packet_write_bytes(w, b, 2);
}

static inline void packet_write_uint(PacketWriter* w, uint value) {
    const byte b[4] = { value & 0xff, (value >> 8) & 0xff, (value >> 16) & 0xff, value >> 24 };
    packet_write_bytes(w, b, 4);
}

static inline void packet_write_lint(PacketWriter* w, lint value) {
    const unsigned long long v = (unsigned long long) value;
    packet_write_uint(w, (uint) (v & 0xffffffffu));
    packet_write_uint(w, (uint) (v >> 32));
}

static inline void packet_write_float(PacketWriter* w, float value) {
    uint bits;
    memcpy(&bits, &value, 4);
    packet_write_uint(w, bits);
}

static inline void packet_write_float3(PacketWriter* w, float3 value) {
    packet_write_float(w, value.x);
    packet_write_float(w, value.y);
    packet_write_float(w, value.z);
}

static inline void packet_write_float4(PacketWriter* w, float4 value) {
    packet_write_float(w, value.x);
    packet_write_float(w, value.y);
    packet_write_float(w, value.z);
    packet_write_float(w, value.w);
}

// a name: its length then its characters, cut to max
static inline void packet_write_text(PacketWriter* w, const char* text, byte max) {
    const int length = text ? (int) strlen(text) : 0;
    const byte size = length > max ? max : (byte) length;
    packet_write_byte(w, size);
    packet_write_bytes(w, text, size);
}

// reads a packet from its start, its type first
static inline PacketReader packet_reader(const byte* data, int size) {
    return (PacketReader) { .data = data, .size = size, .at = 0, .ok = size > 0 };
}

static inline const byte* packet_read_bytes(PacketReader* r, int size) {
    if (!r->ok || r->at + size > r->size) {
        r->ok = 0;
        return NULL;
    }
    const byte* at = r->data + r->at;
    r->at += size;
    return at;
}

static inline byte packet_read_byte(PacketReader* r) {
    const byte* b = packet_read_bytes(r, 1);
    return b ? b[0] : 0;
}

static inline ushort packet_read_ushort(PacketReader* r) {
    const byte* b = packet_read_bytes(r, 2);
    return b ? (ushort) (b[0] | (b[1] << 8)) : 0;
}

static inline uint packet_read_uint(PacketReader* r) {
    const byte* b = packet_read_bytes(r, 4);
    return b ? (uint) b[0] | ((uint) b[1] << 8) | ((uint) b[2] << 16) | ((uint) b[3] << 24) : 0;
}

static inline lint packet_read_lint(PacketReader* r) {
    const unsigned long long low = packet_read_uint(r);
    const unsigned long long high = packet_read_uint(r);
    return (lint) (low | (high << 32));
}

static inline float packet_read_float(PacketReader* r) {
    const uint bits = packet_read_uint(r);
    float value;
    memcpy(&value, &bits, 4);
    return value;
}

static inline float3 packet_read_float3(PacketReader* r) {
    float3 v;
    v.x = packet_read_float(r);
    v.y = packet_read_float(r);
    v.z = packet_read_float(r);
    return v;
}

static inline float4 packet_read_float4(PacketReader* r) {
    float4 v;
    v.x = packet_read_float(r);
    v.y = packet_read_float(r);
    v.z = packet_read_float(r);
    v.w = packet_read_float(r);
    return v;
}

// a name into text (size its buffer, null ended)
static inline void packet_read_text(PacketReader* r, char* text, int size) {
    const byte length = packet_read_byte(r);
    const byte* b = packet_read_bytes(r, length);
    const int copied = b ? (length < size - 1 ? length : size - 1) : 0;
    if (copied) {
        memcpy(text, b, copied);
    }
    text[copied] = 0;
}

// a float that's a number, not nan or inf: a corrupt transform isn't applied
static inline byte packet_float_valid(float value) {
    return value == value && value > -1e7f && value < 1e7f;
}

static inline byte packet_float3_valid(float3 v) {
    return packet_float_valid(v.x) && packet_float_valid(v.y) && packet_float_valid(v.z);
}

static inline byte packet_float4_valid(float4 v) {
    return packet_float_valid(v.x) && packet_float_valid(v.y) && packet_float_valid(v.z) && packet_float_valid(v.w);
}
