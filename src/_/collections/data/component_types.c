#pragma once

typedef unsigned char byte;

typedef struct {
    float x, y;
} float2;

typedef struct {
    float x, y, z;
} float3;

typedef struct {
    float x, y, z, w;
} float4;

typedef struct {
    float x, y, z, w, u, v;
} float6;

typedef struct {
    float4 x, y, z, w;
} float4x4;
