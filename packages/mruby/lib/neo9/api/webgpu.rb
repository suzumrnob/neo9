# 組み立てで作られる (tools/rbapi.mjs)。webgpu.h から。STRUCTS: 大きさ 項目:場所:種類…  INITS: 0 でない初めの値
module Neo9
  module WebGPUTable
    STRUCTS = <<'END'
StringView 8 data:0:*char length:4:L
ChainedStruct 8 next:0:*ChainedStruct sType:4:=SType
AdapterInfo 60 nextInChain:0:*ChainedStruct vendor:4:s architecture:12:s device:20:s description:28:s backendType:36:=BackendType adapterType:40:=AdapterType vendorID:44:L deviceID:48:L subgroupMinSize:52:L subgroupMaxSize:56:L
BlendComponent 12 operation:0:=BlendOperation srcFactor:4:=BlendFactor dstFactor:8:=BlendFactor
BufferBindingLayout 24 nextInChain:0:*ChainedStruct type:4:=BufferBindingType hasDynamicOffset:8:b minBindingSize:16:Q
BufferDescriptor 40 nextInChain:0:*ChainedStruct label:4:s usage:16:|BufferUsage size:24:Q mappedAtCreation:32:b
Color 32 r:0:E g:8:E b:16:E a:24:E
CommandBufferDescriptor 12 nextInChain:0:*ChainedStruct label:4:s
CommandEncoderDescriptor 12 nextInChain:0:*ChainedStruct label:4:s
CompatibilityModeLimits 24 chain:0:@ChainedStruct maxStorageBuffersInVertexStage:8:L maxStorageTexturesInVertexStage:12:L maxStorageBuffersInFragmentStage:16:L maxStorageTexturesInFragmentStage:20:L
CompilationMessage 48 nextInChain:0:*ChainedStruct message:4:s type:12:=CompilationMessageType lineNum:16:Q linePos:24:Q offset:32:Q length:40:Q
ConstantEntry 24 nextInChain:0:*ChainedStruct key:4:s value:16:E
Extent3D 12 width:0:L height:4:L depthOrArrayLayers:8:L
ExternalTextureBindingEntry 12 chain:0:@ChainedStruct externalTexture:8:o
ExternalTextureBindingLayout 8 chain:0:@ChainedStruct
Future 8 id:0:Q
InstanceLimits 8 nextInChain:0:*ChainedStruct timedWaitAnyMaxCount:4:L
MultisampleState 16 nextInChain:0:*ChainedStruct count:4:L mask:8:L alphaToCoverageEnabled:12:b
Origin3D 12 x:0:L y:4:L z:8:L
PassTimestampWrites 16 nextInChain:0:*ChainedStruct querySet:4:o beginningOfPassWriteIndex:8:L endOfPassWriteIndex:12:L
PipelineLayoutDescriptor 24 nextInChain:0:*ChainedStruct label:4:s bindGroupLayoutCount:12:L bindGroupLayouts:16:*BindGroupLayout immediateSize:20:L
PrimitiveState 24 nextInChain:0:*ChainedStruct topology:4:=PrimitiveTopology stripIndexFormat:8:=IndexFormat frontFace:12:=FrontFace cullMode:16:=CullMode unclippedDepth:20:b
QuerySetDescriptor 20 nextInChain:0:*ChainedStruct label:4:s type:12:=QueryType count:16:L
QueueDescriptor 12 nextInChain:0:*ChainedStruct label:4:s
RenderBundleDescriptor 12 nextInChain:0:*ChainedStruct label:4:s
RenderBundleEncoderDescriptor 36 nextInChain:0:*ChainedStruct label:4:s colorFormatCount:12:L colorFormats:16:*TextureFormat depthStencilFormat:20:=TextureFormat sampleCount:24:L depthReadOnly:28:b stencilReadOnly:32:b
RenderPassDepthStencilAttachment 40 nextInChain:0:*ChainedStruct view:4:o depthLoadOp:8:=LoadOp depthStoreOp:12:=StoreOp depthClearValue:16:e depthReadOnly:20:b stencilLoadOp:24:=LoadOp stencilStoreOp:28:=StoreOp stencilClearValue:32:L stencilReadOnly:36:b
RenderPassMaxDrawCount 16 chain:0:@ChainedStruct maxDrawCount:8:Q
RequestAdapterWebXROptions 12 chain:0:@ChainedStruct xrCompatible:8:b
SamplerBindingLayout 8 nextInChain:0:*ChainedStruct type:4:=SamplerBindingType
SamplerDescriptor 52 nextInChain:0:*ChainedStruct label:4:s addressModeU:12:=AddressMode addressModeV:16:=AddressMode addressModeW:20:=AddressMode magFilter:24:=FilterMode minFilter:28:=FilterMode mipmapFilter:32:=MipmapFilterMode lodMinClamp:36:e lodMaxClamp:40:e compare:44:=CompareFunction maxAnisotropy:48:S
ShaderSourceSPIRV 16 chain:0:@ChainedStruct codeSize:8:L code:12:*uint32_t
ShaderSourceWGSL 16 chain:0:@ChainedStruct code:8:s
StencilFaceState 16 compare:0:=CompareFunction failOp:4:=StencilOperation depthFailOp:8:=StencilOperation passOp:12:=StencilOperation
StorageTextureBindingLayout 16 nextInChain:0:*ChainedStruct access:4:=StorageTextureAccess format:8:=TextureFormat viewDimension:12:=TextureViewDimension
SupportedFeatures 8 featureCount:0:L features:4:*FeatureName
SupportedInstanceFeatures 8 featureCount:0:L features:4:*InstanceFeatureName
SupportedWGSLLanguageFeatures 8 featureCount:0:L features:4:*WGSLLanguageFeatureName
SurfaceCapabilities 40 nextInChain:0:*ChainedStruct usages:8:|TextureUsage formatCount:16:L formats:20:*TextureFormat presentModeCount:24:L presentModes:28:*PresentMode alphaModeCount:32:L alphaModes:36:*CompositeAlphaMode
SurfaceColorManagement 16 chain:0:@ChainedStruct colorSpace:8:=PredefinedColorSpace toneMappingMode:12:=ToneMappingMode
SurfaceConfiguration 48 nextInChain:0:*ChainedStruct device:4:o format:8:=TextureFormat usage:16:|TextureUsage width:24:L height:28:L viewFormatCount:32:L viewFormats:36:*TextureFormat alphaMode:40:=CompositeAlphaMode presentMode:44:=PresentMode
SurfaceSourceAndroidNativeWindow 12 chain:0:@ChainedStruct window:8:*void
SurfaceSourceMetalLayer 12 chain:0:@ChainedStruct layer:8:*void
SurfaceSourceWaylandSurface 16 chain:0:@ChainedStruct display:8:*void surface:12:*void
SurfaceSourceWindowsHWND 16 chain:0:@ChainedStruct hinstance:8:*void hwnd:12:*void
SurfaceSourceXCBWindow 16 chain:0:@ChainedStruct connection:8:*void window:12:L
SurfaceSourceXlibWindow 24 chain:0:@ChainedStruct display:8:*void window:16:Q
SurfaceTexture 12 nextInChain:0:*ChainedStruct texture:4:o status:8:=SurfaceGetCurrentTextureStatus
TexelCopyBufferLayout 16 offset:0:Q bytesPerRow:8:L rowsPerImage:12:L
TextureBindingLayout 16 nextInChain:0:*ChainedStruct sampleType:4:=TextureSampleType viewDimension:8:=TextureViewDimension multisampled:12:b
TextureBindingViewDimension 12 chain:0:@ChainedStruct textureBindingViewDimension:8:=TextureViewDimension
TextureComponentSwizzle 16 r:0:=ComponentSwizzle g:4:=ComponentSwizzle b:8:=ComponentSwizzle a:12:=ComponentSwizzle
VertexAttribute 24 nextInChain:0:*ChainedStruct format:4:=VertexFormat offset:8:Q shaderLocation:16:L
BindGroupEntry 40 nextInChain:0:*ChainedStruct binding:4:L buffer:8:o offset:16:Q size:24:Q sampler:32:o textureView:36:o
BindGroupLayoutEntry 88 nextInChain:0:*ChainedStruct binding:4:L visibility:8:|ShaderStage bindingArraySize:16:L buffer:24:@BufferBindingLayout sampler:48:@SamplerBindingLayout texture:56:@TextureBindingLayout storageTexture:72:@StorageTextureBindingLayout
BlendState 24 color:0:@BlendComponent alpha:12:@BlendComponent
CompilationInfo 12 nextInChain:0:*ChainedStruct messageCount:4:L messages:8:*CompilationMessage
ComputePassDescriptor 16 nextInChain:0:*ChainedStruct label:4:s timestampWrites:12:*PassTimestampWrites
ComputeState 24 nextInChain:0:*ChainedStruct module:4:o entryPoint:8:s constantCount:16:L constants:20:*ConstantEntry
DepthStencilState 68 nextInChain:0:*ChainedStruct format:4:=TextureFormat depthWriteEnabled:8:=OptionalBool depthCompare:12:=CompareFunction stencilFront:16:@StencilFaceState stencilBack:32:@StencilFaceState stencilReadMask:48:L stencilWriteMask:52:L depthBias:56:l depthBiasSlopeScale:60:e depthBiasClamp:64:e
FutureWaitInfo 16 future:0:@Future completed:8:b
InstanceDescriptor 16 nextInChain:0:*ChainedStruct requiredFeatureCount:4:L requiredFeatures:8:*InstanceFeatureName requiredLimits:12:*InstanceLimits
Limits 152 nextInChain:0:*ChainedStruct maxTextureDimension1D:4:L maxTextureDimension2D:8:L maxTextureDimension3D:12:L maxTextureArrayLayers:16:L maxBindGroups:20:L maxBindGroupsPlusVertexBuffers:24:L maxBindingsPerBindGroup:28:L maxDynamicUniformBuffersPerPipelineLayout:32:L maxDynamicStorageBuffersPerPipelineLayout:36:L maxSampledTexturesPerShaderStage:40:L maxSamplersPerShaderStage:44:L maxStorageBuffersPerShaderStage:48:L maxStorageTexturesPerShaderStage:52:L maxUniformBuffersPerShaderStage:56:L maxUniformBufferBindingSize:64:Q maxStorageBufferBindingSize:72:Q minUniformBufferOffsetAlignment:80:L minStorageBufferOffsetAlignment:84:L maxVertexBuffers:88:L maxBufferSize:96:Q maxVertexAttributes:104:L maxVertexBufferArrayStride:108:L maxInterStageShaderVariables:112:L maxColorAttachments:116:L maxColorAttachmentBytesPerSample:120:L maxComputeWorkgroupStorageSize:124:L maxComputeInvocationsPerWorkgroup:128:L maxComputeWorkgroupSizeX:132:L maxComputeWorkgroupSizeY:136:L maxComputeWorkgroupSizeZ:140:L maxComputeWorkgroupsPerDimension:144:L maxImmediateSize:148:L
RenderPassColorAttachment 56 nextInChain:0:*ChainedStruct view:4:o depthSlice:8:L resolveTarget:12:o loadOp:16:=LoadOp storeOp:20:=StoreOp clearValue:24:@Color
RequestAdapterOptions 24 nextInChain:0:*ChainedStruct featureLevel:4:=FeatureLevel powerPreference:8:=PowerPreference forceFallbackAdapter:12:b backendType:16:=BackendType compatibleSurface:20:o
ShaderModuleDescriptor 12 nextInChain:0:*ChainedStruct label:4:s
SurfaceDescriptor 12 nextInChain:0:*ChainedStruct label:4:s
TexelCopyBufferInfo 24 layout:0:@TexelCopyBufferLayout buffer:16:o
TexelCopyTextureInfo 24 texture:0:o mipLevel:4:L origin:8:@Origin3D aspect:20:=TextureAspect
TextureComponentSwizzleDescriptor 24 chain:0:@ChainedStruct swizzle:8:@TextureComponentSwizzle
TextureDescriptor 64 nextInChain:0:*ChainedStruct label:4:s usage:16:|TextureUsage dimension:24:=TextureDimension size:28:@Extent3D format:40:=TextureFormat mipLevelCount:44:L sampleCount:48:L viewFormatCount:52:L viewFormats:56:*TextureFormat
VertexBufferLayout 24 nextInChain:0:*ChainedStruct stepMode:4:=VertexStepMode arrayStride:8:Q attributeCount:16:L attributes:20:*VertexAttribute
BindGroupDescriptor 24 nextInChain:0:*ChainedStruct label:4:s layout:12:o entryCount:16:L entries:20:*BindGroupEntry
BindGroupLayoutDescriptor 20 nextInChain:0:*ChainedStruct label:4:s entryCount:12:L entries:16:*BindGroupLayoutEntry
ColorTargetState 24 nextInChain:0:*ChainedStruct format:4:=TextureFormat blend:8:*BlendState writeMask:16:|ColorWriteMask
ComputePipelineDescriptor 40 nextInChain:0:*ChainedStruct label:4:s layout:12:o compute:16:@ComputeState
DeviceDescriptor 72 nextInChain:0:*ChainedStruct label:4:s requiredFeatureCount:12:L requiredFeatures:16:*FeatureName requiredLimits:20:*Limits defaultQueue:24:@QueueDescriptor deviceLostCallbackInfo:36:@DeviceLostCallbackInfo uncapturedErrorCallbackInfo:56:@UncapturedErrorCallbackInfo
DeviceLostCallbackInfo 20 nextInChain:0:*ChainedStruct mode:4:=CallbackMode callback:8:? userdata1:12:*void userdata2:16:*void
UncapturedErrorCallbackInfo 16 nextInChain:0:*ChainedStruct callback:4:? userdata1:8:*void userdata2:12:*void
RenderPassDescriptor 32 nextInChain:0:*ChainedStruct label:4:s colorAttachmentCount:12:L colorAttachments:16:*RenderPassColorAttachment depthStencilAttachment:20:*RenderPassDepthStencilAttachment occlusionQuerySet:24:o timestampWrites:28:*PassTimestampWrites
TextureViewDescriptor 48 nextInChain:0:*ChainedStruct label:4:s format:12:=TextureFormat dimension:16:=TextureViewDimension baseMipLevel:20:L mipLevelCount:24:L baseArrayLayer:28:L arrayLayerCount:32:L aspect:36:=TextureAspect usage:40:|TextureUsage
VertexState 32 nextInChain:0:*ChainedStruct module:4:o entryPoint:8:s constantCount:16:L constants:20:*ConstantEntry bufferCount:24:L buffers:28:*VertexBufferLayout
FragmentState 32 nextInChain:0:*ChainedStruct module:4:o entryPoint:8:s constantCount:16:L constants:20:*ConstantEntry targetCount:24:L targets:28:*ColorTargetState
RenderPipelineDescriptor 96 nextInChain:0:*ChainedStruct label:4:s layout:12:o vertex:16:@VertexState primitive:48:@PrimitiveState depthStencil:72:*DepthStencilState multisample:76:@MultisampleState fragment:92:*FragmentState
END
    INITS = <<'END'
Extent3D height=1 depthOrArrayLayers=1
MultisampleState count=1 mask=4294967295
RenderBundleEncoderDescriptor sampleCount=1
SamplerDescriptor maxAnisotropy=1
TexelCopyBufferLayout bytesPerRow=4294967295 rowsPerImage=4294967295
BindGroupEntry size=18446744073709551615
DepthStencilState stencilReadMask=4294967295 stencilWriteMask=4294967295
Limits maxTextureDimension1D=4294967295 maxTextureDimension2D=4294967295 maxTextureDimension3D=4294967295 maxTextureArrayLayers=4294967295 maxBindGroups=4294967295 maxBindGroupsPlusVertexBuffers=4294967295 maxBindingsPerBindGroup=4294967295 maxDynamicUniformBuffersPerPipelineLayout=4294967295 maxDynamicStorageBuffersPerPipelineLayout=4294967295 maxSampledTexturesPerShaderStage=4294967295 maxSamplersPerShaderStage=4294967295 maxStorageBuffersPerShaderStage=4294967295 maxStorageTexturesPerShaderStage=4294967295 maxUniformBuffersPerShaderStage=4294967295 maxUniformBufferBindingSize=18446744073709551615 maxStorageBufferBindingSize=18446744073709551615 minUniformBufferOffsetAlignment=4294967295 minStorageBufferOffsetAlignment=4294967295 maxVertexBuffers=4294967295 maxBufferSize=18446744073709551615 maxVertexAttributes=4294967295 maxVertexBufferArrayStride=4294967295 maxInterStageShaderVariables=4294967295 maxColorAttachments=4294967295 maxColorAttachmentBytesPerSample=4294967295 maxComputeWorkgroupStorageSize=4294967295 maxComputeInvocationsPerWorkgroup=4294967295 maxComputeWorkgroupSizeX=4294967295 maxComputeWorkgroupSizeY=4294967295 maxComputeWorkgroupSizeZ=4294967295 maxComputeWorkgroupsPerDimension=4294967295 maxImmediateSize=4294967295
RenderPassColorAttachment depthSlice=4294967295
TextureDescriptor mipLevelCount=1 sampleCount=1
ColorTargetState writeMask=15
TextureViewDescriptor mipLevelCount=4294967295 arrayLayerCount=4294967295
END
    ENUMS = <<'END'
AdapterType discrete-gpu=1 integrated-gpu=2 cpu=3 unknown=4
AddressMode clamp-to-edge=1 repeat=2 mirror-repeat=3
BackendType null=1 web-gpu=2 d3-d11=3 d3-d12=4 metal=5 vulkan=6 open-gl=7 open-gles=8
BlendFactor zero=1 one=2 src=3 one-minus-src=4 src-alpha=5 one-minus-src-alpha=6 dst=7 one-minus-dst=8 dst-alpha=9 one-minus-dst-alpha=10 src-alpha-saturated=11 constant=12 one-minus-constant=13 src1=14 one-minus-src1=15 src1-alpha=16 one-minus-src1-alpha=17
BlendOperation add=1 subtract=2 reverse-subtract=3 min=4 max=5
BufferBindingType uniform=2 storage=3 read-only-storage=4
BufferMapState unmapped=1 pending=2 mapped=3
CompareFunction never=1 less=2 equal=3 less-equal=4 greater=5 not-equal=6 greater-equal=7 always=8
CompilationMessageType error=1 warning=2 info=3
ComponentSwizzle zero=1 one=2 r=3 g=4 b=5 a=6
CompositeAlphaMode auto=0 opaque=1 premultiplied=2 unpremultiplied=3 inherit=4
CullMode none=1 front=2 back=3
DeviceLostReason unknown=1 destroyed=2 callback-cancelled=3 failed-creation=4
ErrorFilter validation=1 out-of-memory=2 internal=3
ErrorType no-error=1 validation=2 out-of-memory=3 internal=4 unknown=5
FeatureLevel compatibility=1 core=2
FeatureName core-features-and-limits=1 depth-clip-control=2 depth32float-stencil8=3 texture-compression-bc=4 texture-compression-bc-sliced-3d=5 texture-compression-etc2=6 texture-compression-astc=7 texture-compression-astc-sliced-3d=8 timestamp-query=9 indirect-first-instance=10 shader-f16=11 rg11b10ufloat-renderable=12 bgra8unorm-storage=13 float32-filterable=14 float32-blendable=15 clip-distances=16 dual-source-blending=17 subgroups=18 texture-formats-tier1=19 texture-formats-tier2=20 primitive-index=21 texture-component-swizzle=22 subgroup-size-control=23 texture-compression-unaligned=24 atomic-vec2u-min-max=25
FilterMode nearest=1 linear=2
FrontFace ccw=1 cw=2
IndexFormat uint16=1 uint32=2
InstanceFeatureName timed-wait-any=1 shader-source-spirv=2 multiple-devices-per-adapter=3
LoadOp load=1 clear=2
MipmapFilterMode nearest=1 linear=2
OptionalBool false=0 true=1
PowerPreference low-power=1 high-performance=2
PredefinedColorSpace srgb=1 display-p3=2
PresentMode fifo=1 fifo-relaxed=2 immediate=3 mailbox=4
PrimitiveTopology point-list=1 line-list=2 line-strip=3 triangle-list=4 triangle-strip=5
QueryType occlusion=1 timestamp=2
SamplerBindingType filtering=2 non-filtering=3 comparison=4
StencilOperation keep=1 zero=2 replace=3 invert=4 increment-clamp=5 decrement-clamp=6 increment-wrap=7 decrement-wrap=8
StorageTextureAccess write-only=2 read-only=3 read-write=4
StoreOp store=1 discard=2
TextureAspect all=1 stencil-only=2 depth-only=3
TextureDimension 1d=1 2d=2 3d=3
TextureFormat r8unorm=1 r8snorm=2 r8uint=3 r8sint=4 r16unorm=5 r16snorm=6 r16uint=7 r16sint=8 r16float=9 rg8unorm=10 rg8snorm=11 rg8uint=12 rg8sint=13 r32float=14 r32uint=15 r32sint=16 rg16unorm=17 rg16snorm=18 rg16uint=19 rg16sint=20 rg16float=21 rgba8unorm=22 rgba8unorm-srgb=23 rgba8snorm=24 rgba8uint=25 rgba8sint=26 bgra8unorm=27 bgra8unorm-srgb=28 rgb10a2uint=29 rgb10a2unorm=30 rg11b10ufloat=31 rgb9e5ufloat=32 rg32float=33 rg32uint=34 rg32sint=35 rgba16unorm=36 rgba16snorm=37 rgba16uint=38 rgba16sint=39 rgba16float=40 rgba32float=41 rgba32uint=42 rgba32sint=43 stencil8=44 depth16unorm=45 depth24plus=46 depth24plus-stencil8=47 depth32float=48 depth32float-stencil8=49 bc1-rgba-unorm=50 bc1-rgba-unorm-srgb=51 bc2-rgba-unorm=52 bc2-rgba-unorm-srgb=53 bc3-rgba-unorm=54 bc3-rgba-unorm-srgb=55 bc4-r-unorm=56 bc4-r-snorm=57 bc5-rg-unorm=58 bc5-rg-snorm=59 bc6h-rgb-ufloat=60 bc6h-rgb-float=61 bc7-rgba-unorm=62 bc7-rgba-unorm-srgb=63 etc2-rgb8unorm=64 etc2-rgb8unorm-srgb=65 etc2-rgb8a1unorm=66 etc2-rgb8a1unorm-srgb=67 etc2-rgba8unorm=68 etc2-rgba8unorm-srgb=69 eac-r11unorm=70 eac-r11snorm=71 eac-rg11unorm=72 eac-rg11snorm=73 astc-4x4-unorm=74 astc-4x4-unorm-srgb=75 astc-5x4-unorm=76 astc-5x4-unorm-srgb=77 astc-5x5-unorm=78 astc-5x5-unorm-srgb=79 astc-6x5-unorm=80 astc-6x5-unorm-srgb=81 astc-6x6-unorm=82 astc-6x6-unorm-srgb=83 astc-8x5-unorm=84 astc-8x5-unorm-srgb=85 astc-8x6-unorm=86 astc-8x6-unorm-srgb=87 astc-8x8-unorm=88 astc-8x8-unorm-srgb=89 astc-10x5-unorm=90 astc-10x5-unorm-srgb=91 astc-10x6-unorm=92 astc-10x6-unorm-srgb=93 astc-10x8-unorm=94 astc-10x8-unorm-srgb=95 astc-10x10-unorm=96 astc-10x10-unorm-srgb=97 astc-12x10-unorm=98 astc-12x10-unorm-srgb=99 astc-12x12-unorm=100 astc-12x12-unorm-srgb=101
TextureSampleType float=2 unfilterable-float=3 depth=4 sint=5 uint=6
TextureViewDimension 1d=1 2d=2 2d-array=3 cube=4 cube-array=5 3d=6
ToneMappingMode standard=1 extended=2
VertexFormat uint8=1 uint8x2=2 uint8x4=3 sint8=4 sint8x2=5 sint8x4=6 unorm8=7 unorm8x2=8 unorm8x4=9 snorm8=10 snorm8x2=11 snorm8x4=12 uint16=13 uint16x2=14 uint16x4=15 sint16=16 sint16x2=17 sint16x4=18 unorm16=19 unorm16x2=20 unorm16x4=21 snorm16=22 snorm16x2=23 snorm16x4=24 float16=25 float16x2=26 float16x4=27 float32=28 float32x2=29 float32x3=30 float32x4=31 uint32=32 uint32x2=33 uint32x3=34 uint32x4=35 sint32=36 sint32x2=37 sint32x3=38 sint32x4=39 unorm10-10-10-2=40 unorm8x4-bgra=41 snorm10-10-10-2=42
VertexStepMode vertex=1 instance=2
WGSLLanguageFeatureName readonly-and-readwrite-storage-textures=1 packed4x8-integer-dot-product=2 unrestricted-pointer-parameters=3 pointer-composite-access=4 uniform-buffer-standard-layout=5 subgroup-id=6 texture-and-sampler-let=7 subgroup-uniformity=8 texture-formats-tier1=9 linear-indexing=10 immediate-address-space=11 buffer-view=12 swizzle-assignment=13 fragment-depth=14
END
    FLAGS = <<'END'
BufferUsage MAP_READ=1 MAP_WRITE=2 COPY_SRC=4 COPY_DST=8 INDEX=16 VERTEX=32 UNIFORM=64 STORAGE=128 INDIRECT=256 QUERY_RESOLVE=512
ColorWriteMask RED=1 GREEN=2 BLUE=4 ALPHA=8 ALL=15
MapMode READ=1 WRITE=2
ShaderStage VERTEX=1 FRAGMENT=2 COMPUTE=4
TextureUsage COPY_SRC=1 COPY_DST=2 TEXTURE_BINDING=4 STORAGE_BINDING=8 RENDER_ATTACHMENT=16 TRANSIENT_ATTACHMENT=32
END
    FUNCS = <<'END'
CreateInstance oInstance descriptor:*InstanceDescriptor
GetInstanceFeatures v features:*SupportedInstanceFeatures
GetInstanceLimits =Status limits:*InstanceLimits
HasInstanceFeature b feature:=InstanceFeatureName
GetProcAddress ? procName:s
AdapterGetFeatures v adapter:o features:*SupportedFeatures
AdapterGetInfo =Status adapter:o info:*AdapterInfo
AdapterGetLimits =Status adapter:o limits:*Limits
AdapterHasFeature b adapter:o feature:=FeatureName
AdapterRequestDevice @Future adapter:o descriptor:*DeviceDescriptor callbackInfo:@RequestDeviceCallbackInfo
AdapterAddRef v adapter:o
AdapterRelease v adapter:o
AdapterInfoFreeMembers v adapterInfo:@AdapterInfo
BindGroupSetLabel v bindGroup:o label:s
BindGroupAddRef v bindGroup:o
BindGroupRelease v bindGroup:o
BindGroupLayoutSetLabel v bindGroupLayout:o label:s
BindGroupLayoutAddRef v bindGroupLayout:o
BindGroupLayoutRelease v bindGroupLayout:o
BufferDestroy v buffer:o
BufferGetConstMappedRange *void const  buffer:o offset:L size:L
BufferGetMappedRange *void  buffer:o offset:L size:L
BufferGetMapState =BufferMapState buffer:o
BufferGetSize Q buffer:o
BufferGetUsage |BufferUsage buffer:o
BufferMapAsync @Future buffer:o mode:|MapMode offset:L size:L callbackInfo:@BufferMapCallbackInfo
BufferReadMappedRange =Status buffer:o offset:L data:*void size:L
BufferSetLabel v buffer:o label:s
BufferUnmap v buffer:o
BufferWriteMappedRange =Status buffer:o offset:L data:*void size:L
BufferAddRef v buffer:o
BufferRelease v buffer:o
CommandBufferSetLabel v commandBuffer:o label:s
CommandBufferAddRef v commandBuffer:o
CommandBufferRelease v commandBuffer:o
CommandEncoderBeginComputePass oComputePassEncoder commandEncoder:o descriptor:*ComputePassDescriptor
CommandEncoderBeginRenderPass oRenderPassEncoder commandEncoder:o descriptor:*RenderPassDescriptor
CommandEncoderClearBuffer v commandEncoder:o buffer:o offset:Q size:Q
CommandEncoderCopyBufferToBuffer v commandEncoder:o source:o sourceOffset:Q destination:o destinationOffset:Q size:Q
CommandEncoderCopyBufferToTexture v commandEncoder:o source:*TexelCopyBufferInfo destination:*TexelCopyTextureInfo copySize:*Extent3D
CommandEncoderCopyTextureToBuffer v commandEncoder:o source:*TexelCopyTextureInfo destination:*TexelCopyBufferInfo copySize:*Extent3D
CommandEncoderCopyTextureToTexture v commandEncoder:o source:*TexelCopyTextureInfo destination:*TexelCopyTextureInfo copySize:*Extent3D
CommandEncoderFinish oCommandBuffer commandEncoder:o descriptor:*CommandBufferDescriptor
CommandEncoderInsertDebugMarker v commandEncoder:o markerLabel:s
CommandEncoderPopDebugGroup v commandEncoder:o
CommandEncoderPushDebugGroup v commandEncoder:o groupLabel:s
CommandEncoderResolveQuerySet v commandEncoder:o querySet:o firstQuery:L queryCount:L destination:o destinationOffset:Q
CommandEncoderSetLabel v commandEncoder:o label:s
CommandEncoderWriteTimestamp v commandEncoder:o querySet:o queryIndex:L
CommandEncoderAddRef v commandEncoder:o
CommandEncoderRelease v commandEncoder:o
ComputePassEncoderDispatchWorkgroups v computePassEncoder:o workgroupCountX:L workgroupCountY:L workgroupCountZ:L
ComputePassEncoderDispatchWorkgroupsIndirect v computePassEncoder:o indirectBuffer:o indirectOffset:Q
ComputePassEncoderEnd v computePassEncoder:o
ComputePassEncoderInsertDebugMarker v computePassEncoder:o markerLabel:s
ComputePassEncoderPopDebugGroup v computePassEncoder:o
ComputePassEncoderPushDebugGroup v computePassEncoder:o groupLabel:s
ComputePassEncoderSetBindGroup v computePassEncoder:o groupIndex:L group:o dynamicOffsetCount:L dynamicOffsets:*uint32_t
ComputePassEncoderSetImmediates v computePassEncoder:o offset:L data:*void size:L
ComputePassEncoderSetLabel v computePassEncoder:o label:s
ComputePassEncoderSetPipeline v computePassEncoder:o pipeline:o
ComputePassEncoderAddRef v computePassEncoder:o
ComputePassEncoderRelease v computePassEncoder:o
ComputePipelineGetBindGroupLayout oBindGroupLayout computePipeline:o groupIndex:L
ComputePipelineSetLabel v computePipeline:o label:s
ComputePipelineAddRef v computePipeline:o
ComputePipelineRelease v computePipeline:o
DeviceCreateBindGroup oBindGroup device:o descriptor:*BindGroupDescriptor
DeviceCreateBindGroupLayout oBindGroupLayout device:o descriptor:*BindGroupLayoutDescriptor
DeviceCreateBuffer oBuffer device:o descriptor:*BufferDescriptor
DeviceCreateCommandEncoder oCommandEncoder device:o descriptor:*CommandEncoderDescriptor
DeviceCreateComputePipeline oComputePipeline device:o descriptor:*ComputePipelineDescriptor
DeviceCreateComputePipelineAsync @Future device:o descriptor:*ComputePipelineDescriptor callbackInfo:@CreateComputePipelineAsyncCallbackInfo
DeviceCreatePipelineLayout oPipelineLayout device:o descriptor:*PipelineLayoutDescriptor
DeviceCreateQuerySet oQuerySet device:o descriptor:*QuerySetDescriptor
DeviceCreateRenderBundleEncoder oRenderBundleEncoder device:o descriptor:*RenderBundleEncoderDescriptor
DeviceCreateRenderPipeline oRenderPipeline device:o descriptor:*RenderPipelineDescriptor
DeviceCreateRenderPipelineAsync @Future device:o descriptor:*RenderPipelineDescriptor callbackInfo:@CreateRenderPipelineAsyncCallbackInfo
DeviceCreateSampler oSampler device:o descriptor:*SamplerDescriptor
DeviceCreateShaderModule oShaderModule device:o descriptor:*ShaderModuleDescriptor
DeviceCreateTexture oTexture device:o descriptor:*TextureDescriptor
DeviceDestroy v device:o
DeviceGetAdapterInfo =Status device:o adapterInfo:*AdapterInfo
DeviceGetFeatures v device:o features:*SupportedFeatures
DeviceGetLimits =Status device:o limits:*Limits
DeviceGetLostFuture @Future device:o
DeviceGetQueue oQueue device:o
DeviceHasFeature b device:o feature:=FeatureName
DevicePopErrorScope @Future device:o callbackInfo:@PopErrorScopeCallbackInfo
DevicePushErrorScope v device:o filter:=ErrorFilter
DeviceSetLabel v device:o label:s
DeviceAddRef v device:o
DeviceRelease v device:o
ExternalTextureSetLabel v externalTexture:o label:s
ExternalTextureAddRef v externalTexture:o
ExternalTextureRelease v externalTexture:o
InstanceCreateSurface oSurface instance:o descriptor:*SurfaceDescriptor
InstanceGetWGSLLanguageFeatures v instance:o features:*SupportedWGSLLanguageFeatures
InstanceHasWGSLLanguageFeature b instance:o feature:=WGSLLanguageFeatureName
InstanceProcessEvents v instance:o
InstanceRequestAdapter @Future instance:o options:*RequestAdapterOptions callbackInfo:@RequestAdapterCallbackInfo
InstanceWaitAny =WaitStatus instance:o futureCount:L futures:*FutureWaitInfo timeoutNS:Q
InstanceAddRef v instance:o
InstanceRelease v instance:o
PipelineLayoutSetLabel v pipelineLayout:o label:s
PipelineLayoutAddRef v pipelineLayout:o
PipelineLayoutRelease v pipelineLayout:o
QuerySetDestroy v querySet:o
QuerySetGetCount L querySet:o
QuerySetGetType =QueryType querySet:o
QuerySetSetLabel v querySet:o label:s
QuerySetAddRef v querySet:o
QuerySetRelease v querySet:o
QueueOnSubmittedWorkDone @Future queue:o callbackInfo:@QueueWorkDoneCallbackInfo
QueueSetLabel v queue:o label:s
QueueSubmit v queue:o commandCount:L commands:*CommandBuffer
QueueWriteBuffer v queue:o buffer:o bufferOffset:Q data:*void size:L
QueueWriteTexture v queue:o destination:*TexelCopyTextureInfo data:*void dataSize:L dataLayout:*TexelCopyBufferLayout writeSize:*Extent3D
QueueAddRef v queue:o
QueueRelease v queue:o
RenderBundleSetLabel v renderBundle:o label:s
RenderBundleAddRef v renderBundle:o
RenderBundleRelease v renderBundle:o
RenderBundleEncoderDraw v renderBundleEncoder:o vertexCount:L instanceCount:L firstVertex:L firstInstance:L
RenderBundleEncoderDrawIndexed v renderBundleEncoder:o indexCount:L instanceCount:L firstIndex:L baseVertex:l firstInstance:L
RenderBundleEncoderDrawIndexedIndirect v renderBundleEncoder:o indirectBuffer:o indirectOffset:Q
RenderBundleEncoderDrawIndirect v renderBundleEncoder:o indirectBuffer:o indirectOffset:Q
RenderBundleEncoderFinish oRenderBundle renderBundleEncoder:o descriptor:*RenderBundleDescriptor
RenderBundleEncoderInsertDebugMarker v renderBundleEncoder:o markerLabel:s
RenderBundleEncoderPopDebugGroup v renderBundleEncoder:o
RenderBundleEncoderPushDebugGroup v renderBundleEncoder:o groupLabel:s
RenderBundleEncoderSetBindGroup v renderBundleEncoder:o groupIndex:L group:o dynamicOffsetCount:L dynamicOffsets:*uint32_t
RenderBundleEncoderSetImmediates v renderBundleEncoder:o offset:L data:*void size:L
RenderBundleEncoderSetIndexBuffer v renderBundleEncoder:o buffer:o format:=IndexFormat offset:Q size:Q
RenderBundleEncoderSetLabel v renderBundleEncoder:o label:s
RenderBundleEncoderSetPipeline v renderBundleEncoder:o pipeline:o
RenderBundleEncoderSetVertexBuffer v renderBundleEncoder:o slot:L buffer:o offset:Q size:Q
RenderBundleEncoderAddRef v renderBundleEncoder:o
RenderBundleEncoderRelease v renderBundleEncoder:o
RenderPassEncoderBeginOcclusionQuery v renderPassEncoder:o queryIndex:L
RenderPassEncoderDraw v renderPassEncoder:o vertexCount:L instanceCount:L firstVertex:L firstInstance:L
RenderPassEncoderDrawIndexed v renderPassEncoder:o indexCount:L instanceCount:L firstIndex:L baseVertex:l firstInstance:L
RenderPassEncoderDrawIndexedIndirect v renderPassEncoder:o indirectBuffer:o indirectOffset:Q
RenderPassEncoderDrawIndirect v renderPassEncoder:o indirectBuffer:o indirectOffset:Q
RenderPassEncoderEnd v renderPassEncoder:o
RenderPassEncoderEndOcclusionQuery v renderPassEncoder:o
RenderPassEncoderExecuteBundles v renderPassEncoder:o bundleCount:L bundles:*RenderBundle
RenderPassEncoderInsertDebugMarker v renderPassEncoder:o markerLabel:s
RenderPassEncoderPopDebugGroup v renderPassEncoder:o
RenderPassEncoderPushDebugGroup v renderPassEncoder:o groupLabel:s
RenderPassEncoderSetBindGroup v renderPassEncoder:o groupIndex:L group:o dynamicOffsetCount:L dynamicOffsets:*uint32_t
RenderPassEncoderSetBlendConstant v renderPassEncoder:o color:*Color
RenderPassEncoderSetImmediates v renderPassEncoder:o offset:L data:*void size:L
RenderPassEncoderSetIndexBuffer v renderPassEncoder:o buffer:o format:=IndexFormat offset:Q size:Q
RenderPassEncoderSetLabel v renderPassEncoder:o label:s
RenderPassEncoderSetPipeline v renderPassEncoder:o pipeline:o
RenderPassEncoderSetScissorRect v renderPassEncoder:o x:L y:L width:L height:L
RenderPassEncoderSetStencilReference v renderPassEncoder:o reference:L
RenderPassEncoderSetVertexBuffer v renderPassEncoder:o slot:L buffer:o offset:Q size:Q
RenderPassEncoderSetViewport v renderPassEncoder:o x:e y:e width:e height:e minDepth:e maxDepth:e
RenderPassEncoderAddRef v renderPassEncoder:o
RenderPassEncoderRelease v renderPassEncoder:o
RenderPipelineGetBindGroupLayout oBindGroupLayout renderPipeline:o groupIndex:L
RenderPipelineSetLabel v renderPipeline:o label:s
RenderPipelineAddRef v renderPipeline:o
RenderPipelineRelease v renderPipeline:o
SamplerSetLabel v sampler:o label:s
SamplerAddRef v sampler:o
SamplerRelease v sampler:o
ShaderModuleGetCompilationInfo @Future shaderModule:o callbackInfo:@CompilationInfoCallbackInfo
ShaderModuleSetLabel v shaderModule:o label:s
ShaderModuleAddRef v shaderModule:o
ShaderModuleRelease v shaderModule:o
SupportedFeaturesFreeMembers v supportedFeatures:@SupportedFeatures
SupportedInstanceFeaturesFreeMembers v supportedInstanceFeatures:@SupportedInstanceFeatures
SupportedWGSLLanguageFeaturesFreeMembers v supportedWGSLLanguageFeatures:@SupportedWGSLLanguageFeatures
SurfaceConfigure v surface:o config:*SurfaceConfiguration
SurfaceGetCapabilities =Status surface:o adapter:o capabilities:*SurfaceCapabilities
SurfaceGetCurrentTexture v surface:o surfaceTexture:*SurfaceTexture
SurfacePresent =Status surface:o
SurfaceSetLabel v surface:o label:s
SurfaceUnconfigure v surface:o
SurfaceAddRef v surface:o
SurfaceRelease v surface:o
SurfaceCapabilitiesFreeMembers v surfaceCapabilities:@SurfaceCapabilities
TextureCreateView oTextureView texture:o descriptor:*TextureViewDescriptor
TextureDestroy v texture:o
TextureGetDepthOrArrayLayers L texture:o
TextureGetDimension =TextureDimension texture:o
TextureGetFormat =TextureFormat texture:o
TextureGetHeight L texture:o
TextureGetMipLevelCount L texture:o
TextureGetSampleCount L texture:o
TextureGetTextureBindingViewDimension =TextureViewDimension texture:o
TextureGetUsage |TextureUsage texture:o
TextureGetWidth L texture:o
TextureSetLabel v texture:o label:s
TextureAddRef v texture:o
TextureRelease v texture:o
TextureViewSetLabel v textureView:o label:s
TextureViewAddRef v textureView:o
TextureViewRelease v textureView:o
END
  end
end
