#!/bin/bash
dxc -spirv -T vs_6_0 -E main -fspv-target-env=vulkan1.3 basic_vert.hlsl -Fo basic_vert.spv
dxc -spirv -T ps_6_0 -E main -fspv-target-env=vulkan1.3 basic_frag.hlsl -Fo basic_frag.spv
