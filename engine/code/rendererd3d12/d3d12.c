/*
===========================================================================
Copyright (C) 2026 Kevin Remisoski (Kr3m)

This file is part of NOTQ3L.

NOTQ3L is free software; you can redistribute it and/or modify it under the
terms of the GNU General Public License as published by the Free Software
Foundation; either version 2 of the License, or (at your option) any later
version.
===========================================================================
*/
// Direct3D 12 back end. The Vulkan renderer's front end (renderervk/tr_*.c,
// vk_vbo.c, vk_flares.c, vk_pipelines.c) is compiled unchanged against vk.h;
// this file implements the vk_* calls it makes. Vulkan handle types are used
// as opaque pointers to the objects below. No post-processing (r_fbo), no
// MSAA, no flare occlusion queries yet.

#include "../renderervk/tr_local.h"
#include "../renderervk/vk.h"

#define COBJMACROS
#define WIDL_C_INLINE_WRAPPERS
#include <initguid.h>
#include <windows.h>
#include <d3d12.h>
#include <dxgi1_6.h>
#include <d3dcompiler.h>

extern const char *d3d_hlsl_source;
extern const char *d3d_hlsl_post;
extern const char *d3d_hlsl_smaa_prefix;
extern const char *d3d_hlsl_smaa_lib;
extern const char *d3d_hlsl_smaa_passes;

#include "../renderercommon/smaa_area_texture.h"
#include "../renderercommon/smaa_search_texture.h"

#define D3D_SWAPCHAIN_BUFFERS	3
#define D3D_MAX_TEXTURES		( MAX_DRAWIMAGES + 32 )
#define D3D_MAX_SAMPLERS		128
#define D3D_MAX_SHADERS			1024
#define D3D_COLOR_FORMAT		DXGI_FORMAT_R8G8B8A8_UNORM
#define D3D_DEPTH_FORMAT		DXGI_FORMAT_D24_UNORM_S8_UINT
#define D3D_DEPTH_TYPELESS		DXGI_FORMAT_R24G8_TYPELESS

enum {
	ROOT_MVP,
	ROOT_UNIFORM,
	ROOT_TEXTURE0,		// VK_DESC_TEXTURE0 .. VK_DESC_FOG_COLLAPSE
	ROOT_SAMPLER0 = ROOT_TEXTURE0 + 4,
	ROOT_STORAGE = ROOT_SAMPLER0 + 4,	// flare visibility, u1
	ROOT_DEPTHFADE,		// b2: 1 / distance, bias, projection [10] and [14]
	ROOT_DEPTHTEX,		// t4: the scene's depth, copied before the first soft surface
	ROOT_COUNT
};

typedef struct {
	ID3D12Resource *res;
	D3D12_GPU_VIRTUAL_ADDRESS va;
	UINT64 size;
	byte *ptr;
} d3dBuffer_t;

typedef struct {
	ID3D12Resource *res;
	int width, height, mips;
	int sampler;
	qboolean inUse;
} d3dTexture_t;

typedef struct {
	char key[512];
	ID3DBlob *blob;
} d3dShader_t;

// offscreen colour and depth targets; rtv indexes the RTV heap, or the DSV heap for depth
typedef struct {
	ID3D12Resource *res;
	d3dTexture_t *tex;
	DXGI_FORMAT format;
	UINT width, height, samples;
	int rtv;
	D3D12_RESOURCE_STATES state, frameState;
} d3dTarget_t;

enum {
	TGT_COLOR,
	TGT_MSAA,
	TGT_SCREENMAP,
	TGT_SCREENMAP_MSAA,
	TGT_CAPTURE,
	TGT_BLOOM,
	TGT_DEPTH = TGT_BLOOM + 1 + VK_NUM_BLOOM_PASSES * 2,
	TGT_SCREENMAP_DEPTH,
	TGT_DEPTH_COPY,
	TGT_SMAA_EDGES,
	TGT_SMAA_WEIGHTS,
	TGT_SMAA_OUT,
	TGT_COUNT
};

enum {
	POST_GAMMA,
	POST_CAPTURE,
	POST_BLOOM_EXTRACT,
	POST_BLOOM_BLEND,
	POST_BLUR,
	POST_SMAA_EDGES = POST_BLUR + VK_NUM_BLOOM_PASSES * 2,
	POST_SMAA_WEIGHTS,
	POST_SMAA_BLEND,
	POST_COUNT
};

typedef HRESULT (WINAPI *createFactory_t)( REFIID riid, void **factory );

static struct {
	HMODULE d3d12dll, dxgidll, compilerdll;
	PFN_D3D12_CREATE_DEVICE createDevice;
	PFN_D3D12_SERIALIZE_ROOT_SIGNATURE serializeRootSignature;
	createFactory_t createFactory;
	pD3DCompile compile;

	IDXGIFactory4 *factory;
	ID3D12Device *device;
	ID3D12CommandQueue *queue;
	IDXGISwapChain3 *swapchain;
	ID3D12Resource *backbuffer[ D3D_SWAPCHAIN_BUFFERS ];
	UINT width, height;		// the window; the scene is drawn at glConfig.vidWidth x vidHeight

	d3dTarget_t targets[ TGT_COUNT ];
	DXGI_FORMAT colorFormat;
	UINT samples, screenmapSamples;
	int numRtvs, numDsvs;
	ID3D12PipelineState *post[ POST_COUNT ];

	d3dTarget_t *passTarget, *passResolve;
	D3D12_CPU_DESCRIPTOR_HANDLE passRtv, passDsv;
	qboolean inPass, passDepth;

	ID3D12DescriptorHeap *rtvHeap, *dsvHeap, *srvHeap, *samplerHeap;
	UINT rtvStep, dsvStep, srvStep, samplerStep;

	ID3D12CommandAllocator *allocator[ NUM_COMMAND_BUFFERS ];
	ID3D12GraphicsCommandList *list;
	ID3D12CommandAllocator *uploadAllocator;
	ID3D12GraphicsCommandList *uploadList;

	ID3D12Fence *fence;
	HANDLE fenceEvent;
	HANDLE latencyWait;
	ID3D12InfoQueue *infoQueue;
	UINT swapFlags;
	qboolean tearing;
	UINT64 fenceValue;
	UINT64 frameFence[ NUM_COMMAND_BUFFERS ];
	qboolean frameSubmitted;
	UINT backIndex;

	ID3D12RootSignature *rootSignature;

	d3dBuffer_t geometry[ NUM_COMMAND_BUFFERS ];
	d3dBuffer_t staging;
	d3dBuffer_t vbo;

	// flare tests: written by the dot shader, cleared every frame, read a frame later
	d3dBuffer_t storage, storageZero, storageRead[ NUM_COMMAND_BUFFERS ];
	D3D12_RESOURCE_STATES storageState, storageFrameState;

	d3dTexture_t textures[ D3D_MAX_TEXTURES ];

	Vk_Sampler_Def samplerDefs[ D3D_MAX_SAMPLERS ];
	int numSamplers;

	d3dShader_t shaders[ D3D_MAX_SHADERS ];
	int numShaders;

	ID3D12PipelineState *lastPipeline;
	D3D_PRIMITIVE_TOPOLOGY lastTopology;
	int lastDepthFade;
	qboolean depthCopied;

	// SMAA: the lookup textures, their samplers and the pass source (wrappers + the SMAA library)
	d3dTexture_t *smaaArea, *smaaSearch;
	int smaaLinear, smaaPoint;
	qboolean smaaReady;
	uint32_t warmPipelines;
	qboolean smaaActive;
	int bindSlots;
} d3d;


static void D3D_Check( HRESULT hr, const char *what )
{
	if ( FAILED( hr ) ) {
		ri.Error( ERR_FATAL, "Direct3D 12: %s failed (0x%08lx)", what, (unsigned long)hr );
	}
}


static void D3D_Release( void *object )
{
	IUnknown **p = (IUnknown **)object;
	if ( *p ) {
		IUnknown_Release( *p );
		*p = NULL;
	}
}


/*
=====================================================================

Synchronisation

=====================================================================
*/

static void D3D_WaitFence( UINT64 value )
{
	if ( value && ID3D12Fence_GetCompletedValue( d3d.fence ) < value ) {
		D3D_Check( ID3D12Fence_SetEventOnCompletion( d3d.fence, value, d3d.fenceEvent ), "SetEventOnCompletion" );
		WaitForSingleObject( d3d.fenceEvent, INFINITE );
	}
}


static UINT64 D3D_Signal( void )
{
	d3d.fenceValue++;
	D3D_Check( ID3D12CommandQueue_Signal( d3d.queue, d3d.fence, d3d.fenceValue ), "Signal" );
	return d3d.fenceValue;
}


void vk_wait_idle( void )
{
	if ( d3d.queue ) {
		D3D_WaitFence( D3D_Signal() );
	}
}


void vk_queue_wait_idle( void )
{
	vk_wait_idle();
}


static void D3D_Barrier( ID3D12GraphicsCommandList *list, ID3D12Resource *res, D3D12_RESOURCE_STATES from, D3D12_RESOURCE_STATES to )
{
	D3D12_RESOURCE_BARRIER b;

	Com_Memset( &b, 0, sizeof( b ) );
	b.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
	b.Transition.pResource = res;
	b.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
	b.Transition.StateBefore = from;
	b.Transition.StateAfter = to;
	ID3D12GraphicsCommandList_ResourceBarrier( list, 1, &b );
}


static ID3D12GraphicsCommandList *D3D_BeginUpload( void )
{
	D3D_Check( ID3D12CommandAllocator_Reset( d3d.uploadAllocator ), "upload allocator reset" );
	D3D_Check( ID3D12GraphicsCommandList_Reset( d3d.uploadList, d3d.uploadAllocator, NULL ), "upload list reset" );
	return d3d.uploadList;
}


static void D3D_EndUpload( void )
{
	ID3D12CommandList *lists[1];

	D3D_Check( ID3D12GraphicsCommandList_Close( d3d.uploadList ), "upload list close" );
	lists[0] = (ID3D12CommandList *)d3d.uploadList;
	ID3D12CommandQueue_ExecuteCommandLists( d3d.queue, 1, lists );
	D3D_WaitFence( D3D_Signal() );
}


/*
=====================================================================

Buffers

=====================================================================
*/

static void D3D_CreateBuffer( d3dBuffer_t *buf, UINT64 size, D3D12_HEAP_TYPE heap, D3D12_RESOURCE_STATES state, const char *what )
{
	D3D12_HEAP_PROPERTIES hp;
	D3D12_RESOURCE_DESC desc;
	D3D12_RANGE none = { 0, 0 };

	Com_Memset( &hp, 0, sizeof( hp ) );
	hp.Type = heap;

	Com_Memset( &desc, 0, sizeof( desc ) );
	desc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
	desc.Width = size;
	desc.Height = 1;
	desc.DepthOrArraySize = 1;
	desc.MipLevels = 1;
	desc.Format = DXGI_FORMAT_UNKNOWN;
	desc.SampleDesc.Count = 1;
	desc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;

	Com_Memset( buf, 0, sizeof( *buf ) );
	// buffers in a default heap start in the common state and are promoted on first use
	D3D_Check( ID3D12Device_CreateCommittedResource( d3d.device, &hp, D3D12_HEAP_FLAG_NONE, &desc,
		heap == D3D12_HEAP_TYPE_DEFAULT ? D3D12_RESOURCE_STATE_COMMON : state, NULL,
		&IID_ID3D12Resource, (void **)&buf->res ), what );
	buf->va = ID3D12Resource_GetGPUVirtualAddress( buf->res );
	buf->size = size;
	if ( heap == D3D12_HEAP_TYPE_UPLOAD ) {
		D3D_Check( ID3D12Resource_Map( buf->res, 0, &none, (void **)&buf->ptr ), what );
	}
}


static void D3D_ReleaseBuffer( d3dBuffer_t *buf )
{
	if ( buf->res ) {
		if ( buf->ptr ) {
			ID3D12Resource_Unmap( buf->res, 0, NULL );
		}
		ID3D12Resource_Release( buf->res );
	}
	Com_Memset( buf, 0, sizeof( *buf ) );
}


static void D3D_CreateStorage( void )
{
	D3D12_HEAP_PROPERTIES hp;
	D3D12_RESOURCE_DESC desc;
	const UINT64 size = MAX_FLARES * vk.storage_alignment;
	int i;

	Com_Memset( &hp, 0, sizeof( hp ) );
	hp.Type = D3D12_HEAP_TYPE_DEFAULT;
	Com_Memset( &desc, 0, sizeof( desc ) );
	desc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
	desc.Width = size;
	desc.Height = 1;
	desc.DepthOrArraySize = 1;
	desc.MipLevels = 1;
	desc.Format = DXGI_FORMAT_UNKNOWN;
	desc.SampleDesc.Count = 1;
	desc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
	desc.Flags = D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS;
	Com_Memset( &d3d.storage, 0, sizeof( d3d.storage ) );
	d3d.storageState = D3D12_RESOURCE_STATE_COPY_DEST;
	D3D_Check( ID3D12Device_CreateCommittedResource( d3d.device, &hp, D3D12_HEAP_FLAG_NONE, &desc, D3D12_RESOURCE_STATE_COMMON, NULL,
		&IID_ID3D12Resource, (void **)&d3d.storage.res ), "storage buffer" );
	d3d.storage.va = ID3D12Resource_GetGPUVirtualAddress( d3d.storage.res );
	d3d.storage.size = size;

	D3D_CreateBuffer( &d3d.storageZero, size, D3D12_HEAP_TYPE_UPLOAD, D3D12_RESOURCE_STATE_GENERIC_READ, "storage clear buffer" );
	Com_Memset( d3d.storageZero.ptr, 0, size );

	// readback buffers stay mapped; each is read only after its frame's fence
	for ( i = 0; i < NUM_COMMAND_BUFFERS; i++ ) {
		D3D_CreateBuffer( &d3d.storageRead[i], size, D3D12_HEAP_TYPE_READBACK, D3D12_RESOURCE_STATE_COPY_DEST, "storage readback buffer" );
		D3D_Check( ID3D12Resource_Map( d3d.storageRead[i].res, 0, NULL, (void **)&d3d.storageRead[i].ptr ), "storage readback map" );
		Com_Memset( d3d.storageRead[i].ptr, 0, size );
	}
	vk.storage.buffer_ptr = d3d.storageRead[0].ptr;
}


static void D3D_StorageState( D3D12_RESOURCE_STATES to )
{
	if ( d3d.storageState != to ) {
		D3D_Barrier( d3d.list, d3d.storage.res, d3d.storageState, to );
		d3d.storageState = to;
	}
}


static void D3D_ReserveStaging( UINT64 size )
{
	if ( d3d.staging.size >= size ) {
		return;
	}
	D3D_ReleaseBuffer( &d3d.staging );
	D3D_CreateBuffer( &d3d.staging, PAD( size, 65536 ), D3D12_HEAP_TYPE_UPLOAD, D3D12_RESOURCE_STATE_GENERIC_READ, "staging buffer" );
}


static void D3D_CreateGeometryBuffers( UINT64 size )
{
	int i;

	for ( i = 0; i < NUM_COMMAND_BUFFERS; i++ ) {
		D3D_CreateBuffer( &d3d.geometry[i], size, D3D12_HEAP_TYPE_UPLOAD, D3D12_RESOURCE_STATE_GENERIC_READ, "geometry buffer" );
		vk.tess[i].vertex_buffer = (VkBuffer)&d3d.geometry[i];
		vk.tess[i].vertex_buffer_ptr = d3d.geometry[i].ptr;
		vk.tess[i].vertex_buffer_offset = 0;
		vk.tess[i].uniform_read_offset = 0;
	}
	vk.geometry_buffer_size = size;
}


static void D3D_ReleaseGeometryBuffers( void )
{
	int i;

	for ( i = 0; i < NUM_COMMAND_BUFFERS; i++ ) {
		D3D_ReleaseBuffer( &d3d.geometry[i] );
		vk.tess[i].vertex_buffer = VK_NULL_HANDLE;
		vk.tess[i].vertex_buffer_ptr = NULL;
	}
}


static void vk_release_vbo( void )
{
	D3D_ReleaseBuffer( &d3d.vbo );
	vk.vbo.vertex_buffer = VK_NULL_HANDLE;
}


qboolean vk_alloc_vbo( const byte *vbo_data, int vbo_size )
{
	ID3D12GraphicsCommandList *list;

	vk_wait_idle();
	vk_release_vbo();

	if ( vbo_size <= 0 ) {
		return qfalse;
	}

	D3D_CreateBuffer( &d3d.vbo, vbo_size, D3D12_HEAP_TYPE_DEFAULT, D3D12_RESOURCE_STATE_COPY_DEST, "static VBO" );
	D3D_ReserveStaging( vbo_size );
	Com_Memcpy( d3d.staging.ptr, vbo_data, vbo_size );

	list = D3D_BeginUpload();
	ID3D12GraphicsCommandList_CopyBufferRegion( list, d3d.vbo.res, 0, d3d.staging.res, 0, vbo_size );
	D3D_Barrier( list, d3d.vbo.res, D3D12_RESOURCE_STATE_COPY_DEST,
		D3D12_RESOURCE_STATE_VERTEX_AND_CONSTANT_BUFFER | D3D12_RESOURCE_STATE_INDEX_BUFFER );
	D3D_EndUpload();

	vk.vbo.vertex_buffer = (VkBuffer)&d3d.vbo;
	return qtrue;
}


/*
=====================================================================

Textures and samplers

=====================================================================
*/

static D3D12_CPU_DESCRIPTOR_HANDLE D3D_CpuHandle( ID3D12DescriptorHeap *heap, UINT step, int index )
{
	D3D12_CPU_DESCRIPTOR_HANDLE h = ID3D12DescriptorHeap_GetCPUDescriptorHandleForHeapStart( heap );
	h.ptr += (SIZE_T)index * step;
	return h;
}


static D3D12_GPU_DESCRIPTOR_HANDLE D3D_GpuHandle( ID3D12DescriptorHeap *heap, UINT step, int index )
{
	D3D12_GPU_DESCRIPTOR_HANDLE h = ID3D12DescriptorHeap_GetGPUDescriptorHandleForHeapStart( heap );
	h.ptr += (UINT64)index * step;
	return h;
}


static D3D12_TEXTURE_ADDRESS_MODE D3D_AddressMode( VkSamplerAddressMode mode )
{
	switch ( mode ) {
		case VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE: return D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
		case VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER: return D3D12_TEXTURE_ADDRESS_MODE_BORDER;
		case VK_SAMPLER_ADDRESS_MODE_MIRRORED_REPEAT: return D3D12_TEXTURE_ADDRESS_MODE_MIRROR;
		default: return D3D12_TEXTURE_ADDRESS_MODE_WRAP;
	}
}


static int D3D_FindSampler( const Vk_Sampler_Def *def )
{
	D3D12_SAMPLER_DESC desc;
	int minLinear, magLinear, mipLinear;
	int i;

	for ( i = 0; i < d3d.numSamplers; i++ ) {
		if ( memcmp( &d3d.samplerDefs[i], def, sizeof( *def ) ) == 0 ) {
			return i;
		}
	}

	if ( d3d.numSamplers >= D3D_MAX_SAMPLERS ) {
		ri.Error( ERR_DROP, "D3D_FindSampler: too many samplers\n" );
	}

	Com_Memset( &desc, 0, sizeof( desc ) );
	magLinear = ( def->gl_mag_filter == GL_LINEAR );
	desc.MaxLOD = D3D12_FLOAT32_MAX;
	switch ( def->gl_min_filter ) {
		case GL_NEAREST: minLinear = 0; mipLinear = 0; desc.MaxLOD = 0.25f; break;
		case GL_LINEAR: minLinear = 1; mipLinear = 0; desc.MaxLOD = 0.25f; break;
		case GL_NEAREST_MIPMAP_NEAREST: minLinear = 0; mipLinear = 0; break;
		case GL_LINEAR_MIPMAP_NEAREST: minLinear = 1; mipLinear = 0; break;
		case GL_NEAREST_MIPMAP_LINEAR: minLinear = 0; mipLinear = 1; break;
		default: minLinear = 1; mipLinear = 1; break;
	}
	if ( def->max_lod_1_0 ) {
		desc.MaxLOD = 1.0f;
	}

	desc.Filter = (D3D12_FILTER)( ( minLinear ? 0x10 : 0 ) | ( magLinear ? 0x4 : 0 ) | ( mipLinear ? 0x1 : 0 ) );
	desc.MaxAnisotropy = 1;
	if ( !def->noAnisotropy && mipLinear && magLinear && r_ext_texture_filter_anisotropic->integer ) {
		desc.Filter = D3D12_FILTER_ANISOTROPIC;
		desc.MaxAnisotropy = MAX( 1, MIN( r_ext_max_anisotropy->integer, 16 ) );
	}
	desc.AddressU = desc.AddressV = desc.AddressW = D3D_AddressMode( def->address_mode );
	desc.ComparisonFunc = D3D12_COMPARISON_FUNC_NEVER;
	desc.MinLOD = 0.0f;

	ID3D12Device_CreateSampler( d3d.device, &desc, D3D_CpuHandle( d3d.samplerHeap, d3d.samplerStep, d3d.numSamplers ) );
	d3d.samplerDefs[ d3d.numSamplers ] = *def;
	return d3d.numSamplers++;
}


void vk_update_descriptor_set( image_t *image, qboolean mipmap )
{
	d3dTexture_t *tex = (d3dTexture_t *)image->descriptor;
	Vk_Sampler_Def def;

	if ( !tex ) {
		return;
	}

	Com_Memset( &def, 0, sizeof( def ) );
	def.address_mode = image->wrapClampMode;
	if ( mipmap ) {
		def.gl_mag_filter = gl_filter_max;
		def.gl_min_filter = gl_filter_min;
	} else {
		def.gl_mag_filter = GL_LINEAR;
		def.gl_min_filter = GL_LINEAR;
		def.noAnisotropy = qtrue;
	}
	tex->sampler = D3D_FindSampler( &def );
}


void vk_destroy_samplers( void )
{
	// samplers live as long as the device; a changed texture mode adds new ones
}


static d3dTexture_t *D3D_AllocTexture( void )
{
	int i;

	for ( i = 0; i < D3D_MAX_TEXTURES; i++ ) {
		if ( !d3d.textures[i].inUse ) {
			d3d.textures[i].inUse = qtrue;
			return &d3d.textures[i];
		}
	}
	ri.Error( ERR_DROP, "Direct3D 12: too many textures" );
	return NULL;
}


void vk_create_image( image_t *image, int width, int height, int mip_levels )
{
	D3D12_HEAP_PROPERTIES hp;
	D3D12_RESOURCE_DESC desc;
	D3D12_SHADER_RESOURCE_VIEW_DESC srv;
	d3dTexture_t *tex;

	tex = (d3dTexture_t *)image->descriptor;
	if ( !tex ) {
		tex = D3D_AllocTexture();
	}

	if ( tex->res ) {
		vk_wait_idle();
		D3D_Release( &tex->res );
	}

	Com_Memset( &hp, 0, sizeof( hp ) );
	hp.Type = D3D12_HEAP_TYPE_DEFAULT;

	Com_Memset( &desc, 0, sizeof( desc ) );
	desc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
	desc.Width = width;
	desc.Height = height;
	desc.DepthOrArraySize = 1;
	desc.MipLevels = mip_levels;
	desc.Format = D3D_COLOR_FORMAT;
	desc.SampleDesc.Count = 1;
	desc.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;

	D3D_Check( ID3D12Device_CreateCommittedResource( d3d.device, &hp, D3D12_HEAP_FLAG_NONE, &desc,
		D3D12_RESOURCE_STATE_COPY_DEST, NULL, &IID_ID3D12Resource, (void **)&tex->res ), "CreateCommittedResource (texture)" );

	tex->width = width;
	tex->height = height;
	tex->mips = mip_levels;
	tex->inUse = qtrue;

	Com_Memset( &srv, 0, sizeof( srv ) );
	srv.Format = D3D_COLOR_FORMAT;
	srv.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
	srv.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
	srv.Texture2D.MipLevels = mip_levels;
	ID3D12Device_CreateShaderResourceView( d3d.device, tex->res, &srv,
		D3D_CpuHandle( d3d.srvHeap, d3d.srvStep, (int)( tex - d3d.textures ) ) );

	// every texture is RGBA8 here; r_texturebits only affects the Vulkan back end
	image->internalFormat = VK_FORMAT_R8G8B8A8_UNORM;
	image->handle = (VkImage)tex;
	image->view = (VkImageView)tex;
	image->descriptor = (VkDescriptorSet)tex;

	vk_update_descriptor_set( image, mip_levels > 1 ? qtrue : qfalse );
}


void vk_upload_image_data( image_t *image, int x, int y, int width, int height, int mipmaps, byte *pixels, int size, qboolean update )
{
	d3dTexture_t *tex = (d3dTexture_t *)image->handle;
	ID3D12GraphicsCommandList *list;
	D3D12_TEXTURE_COPY_LOCATION dst, src;
	UINT64 offset, total;
	int level, w, h, row, read;

	if ( !tex || !tex->res ) {
		return;
	}

	// first pass sizes the staging buffer, second fills it and records the copies
	total = 0;
	w = width; h = height;
	for ( level = 0; level < mipmaps && level < tex->mips; level++ ) {
		total = PAD( total, D3D12_TEXTURE_DATA_PLACEMENT_ALIGNMENT );
		total += (UINT64)PAD( w * 4, D3D12_TEXTURE_DATA_PITCH_ALIGNMENT ) * h;
		if ( w == 1 && h == 1 ) {
			break;
		}
		w = MAX( 1, w >> 1 );
		h = MAX( 1, h >> 1 );
	}
	D3D_ReserveStaging( total );

	list = D3D_BeginUpload();
	if ( update ) {
		D3D_Barrier( list, tex->res, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_COPY_DEST );
	}

	offset = 0;
	read = 0;
	w = width; h = height;
	for ( level = 0; level < mipmaps && level < tex->mips; level++ ) {
		const UINT pitch = PAD( w * 4, D3D12_TEXTURE_DATA_PITCH_ALIGNMENT );

		if ( read + w * h * 4 > size ) {
			break;
		}
		offset = PAD( offset, D3D12_TEXTURE_DATA_PLACEMENT_ALIGNMENT );
		for ( row = 0; row < h; row++ ) {
			Com_Memcpy( d3d.staging.ptr + offset + (UINT64)row * pitch, pixels + read + row * w * 4, w * 4 );
		}

		Com_Memset( &src, 0, sizeof( src ) );
		src.pResource = d3d.staging.res;
		src.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
		src.PlacedFootprint.Offset = offset;
		src.PlacedFootprint.Footprint.Format = D3D_COLOR_FORMAT;
		src.PlacedFootprint.Footprint.Width = w;
		src.PlacedFootprint.Footprint.Height = h;
		src.PlacedFootprint.Footprint.Depth = 1;
		src.PlacedFootprint.Footprint.RowPitch = pitch;

		Com_Memset( &dst, 0, sizeof( dst ) );
		dst.pResource = tex->res;
		dst.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
		dst.SubresourceIndex = level;

		ID3D12GraphicsCommandList_CopyTextureRegion( list, &dst, x, y, 0, &src, NULL );

		offset += (UINT64)pitch * h;
		read += w * h * 4;
		if ( w == 1 && h == 1 ) {
			break;
		}
		x >>= 1;
		y >>= 1;
		w = MAX( 1, w >> 1 );
		h = MAX( 1, h >> 1 );
	}

	D3D_Barrier( list, tex->res, D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE );
	D3D_EndUpload();
}


void vk_destroy_image_resources( VkImage *image, VkImageView *imageView )
{
	d3dTexture_t *tex = (d3dTexture_t *)*image;

	if ( tex ) {
		D3D_Release( &tex->res );
		tex->inUse = qfalse;
	}
	*image = VK_NULL_HANDLE;
	*imageView = VK_NULL_HANDLE;
}


void vk_update_attachment_descriptors( void )
{
}


/*
=====================================================================

Shaders and pipeline states

=====================================================================
*/

typedef struct {
	const char *kind;	// KIND_COLOR, KIND_FOG, KIND_LIGHT or NULL for generic
	int tx, cl, vcolor, csrc;
	qboolean env, fog, df, line;
} d3dVariant_t;


static void D3D_Variant( const Vk_Pipeline_Def *def, d3dVariant_t *v )
{
	const Vk_Shader_Type t = def->shader_type;

	Com_Memset( v, 0, sizeof( *v ) );

	switch ( t ) {
		case TYPE_COLOR_BLACK:
		case TYPE_COLOR_WHITE:
		case TYPE_COLOR_GREEN:
		case TYPE_COLOR_RED:
			v->kind = "KIND_COLOR";
			return;
		case TYPE_DOT:
			v->kind = "KIND_DOT";
			return;
		case TYPE_FOG_ONLY:
			v->kind = "KIND_FOG";
			return;
		case TYPE_SIGNLE_TEXTURE_LIGHTING:
		case TYPE_SIGNLE_TEXTURE_LIGHTING_LINEAR:
			v->kind = "KIND_LIGHT";
			v->line = ( t == TYPE_SIGNLE_TEXTURE_LIGHTING_LINEAR );
			v->fog = def->fog_stage ? qtrue : qfalse;
			return;
		case TYPE_SIGNLE_TEXTURE_DF:
			v->csrc = 1;
			v->df = qtrue;
			return;
		default:
			break;
	}

	v->env = ( ( t - TYPE_GENERIC_BEGIN ) & 1 ) ? qtrue : qfalse;
	v->fog = def->fog_stage ? qtrue : qfalse;

	switch ( t ) {
		case TYPE_SIGNLE_TEXTURE: case TYPE_SIGNLE_TEXTURE_ENV:
			v->vcolor = 1;
			break;
		case TYPE_SIGNLE_TEXTURE_IDENTITY: case TYPE_SIGNLE_TEXTURE_IDENTITY_ENV:
			v->csrc = 1;
			break;
		case TYPE_SIGNLE_TEXTURE_FIXED_COLOR: case TYPE_SIGNLE_TEXTURE_FIXED_COLOR_ENV:
			v->csrc = 2;
			break;
		case TYPE_SIGNLE_TEXTURE_ENT_COLOR: case TYPE_SIGNLE_TEXTURE_ENT_COLOR_ENV:
			v->csrc = 3;
			break;
		case TYPE_MULTI_TEXTURE_ADD2_IDENTITY: case TYPE_MULTI_TEXTURE_ADD2_IDENTITY_ENV:
		case TYPE_MULTI_TEXTURE_MUL2_IDENTITY: case TYPE_MULTI_TEXTURE_MUL2_IDENTITY_ENV:
			v->tx = 1; v->csrc = 1;
			break;
		case TYPE_MULTI_TEXTURE_ADD2_FIXED_COLOR: case TYPE_MULTI_TEXTURE_ADD2_FIXED_COLOR_ENV:
		case TYPE_MULTI_TEXTURE_MUL2_FIXED_COLOR: case TYPE_MULTI_TEXTURE_MUL2_FIXED_COLOR_ENV:
			v->tx = 1; v->csrc = 2;
			break;
		case TYPE_MULTI_TEXTURE_MUL2: case TYPE_MULTI_TEXTURE_MUL2_ENV:
		case TYPE_MULTI_TEXTURE_ADD2_1_1: case TYPE_MULTI_TEXTURE_ADD2_1_1_ENV:
		case TYPE_MULTI_TEXTURE_ADD2: case TYPE_MULTI_TEXTURE_ADD2_ENV:
			v->tx = 1; v->vcolor = 1;
			break;
		case TYPE_MULTI_TEXTURE_MUL3: case TYPE_MULTI_TEXTURE_MUL3_ENV:
		case TYPE_MULTI_TEXTURE_ADD3_1_1: case TYPE_MULTI_TEXTURE_ADD3_1_1_ENV:
		case TYPE_MULTI_TEXTURE_ADD3: case TYPE_MULTI_TEXTURE_ADD3_ENV:
			v->tx = 2; v->vcolor = 1;
			break;
		default:
			if ( t >= TYPE_BLEND2_ADD && t <= TYPE_BLEND2_DST_COLOR_SRC_ALPHA_ENV ) {
				v->tx = 1; v->cl = 1; v->vcolor = 1;
			} else if ( t >= TYPE_BLEND3_ADD && t <= TYPE_BLEND3_DST_COLOR_SRC_ALPHA_ENV ) {
				v->tx = 2; v->cl = 2; v->vcolor = 1;
			} else {
				ri.Error( ERR_DROP, "D3D_Variant: unknown shader type %i\n", t );
			}
			break;
	}
}


static int D3D_TexMode( Vk_Shader_Type t )
{
	switch ( t ) {
		case TYPE_MULTI_TEXTURE_ADD2_IDENTITY: case TYPE_MULTI_TEXTURE_ADD2_IDENTITY_ENV:
		case TYPE_MULTI_TEXTURE_ADD2_FIXED_COLOR: case TYPE_MULTI_TEXTURE_ADD2_FIXED_COLOR_ENV:
		case TYPE_MULTI_TEXTURE_ADD2_1_1: case TYPE_MULTI_TEXTURE_ADD2_1_1_ENV:
		case TYPE_MULTI_TEXTURE_ADD3_1_1: case TYPE_MULTI_TEXTURE_ADD3_1_1_ENV:
			return 1;
		case TYPE_MULTI_TEXTURE_ADD2: case TYPE_MULTI_TEXTURE_ADD2_ENV:
		case TYPE_MULTI_TEXTURE_ADD3: case TYPE_MULTI_TEXTURE_ADD3_ENV:
		case TYPE_BLEND2_ADD: case TYPE_BLEND2_ADD_ENV:
		case TYPE_BLEND3_ADD: case TYPE_BLEND3_ADD_ENV:
			return 2;
		case TYPE_BLEND2_ALPHA: case TYPE_BLEND2_ALPHA_ENV:
		case TYPE_BLEND3_ALPHA: case TYPE_BLEND3_ALPHA_ENV:
			return 3;
		case TYPE_BLEND2_ONE_MINUS_ALPHA: case TYPE_BLEND2_ONE_MINUS_ALPHA_ENV:
		case TYPE_BLEND3_ONE_MINUS_ALPHA: case TYPE_BLEND3_ONE_MINUS_ALPHA_ENV:
			return 4;
		case TYPE_BLEND2_MIX_ALPHA: case TYPE_BLEND2_MIX_ALPHA_ENV:
		case TYPE_BLEND3_MIX_ALPHA: case TYPE_BLEND3_MIX_ALPHA_ENV:
			return 5;
		case TYPE_BLEND2_MIX_ONE_MINUS_ALPHA: case TYPE_BLEND2_MIX_ONE_MINUS_ALPHA_ENV:
		case TYPE_BLEND3_MIX_ONE_MINUS_ALPHA: case TYPE_BLEND3_MIX_ONE_MINUS_ALPHA_ENV:
			return 6;
		case TYPE_BLEND2_DST_COLOR_SRC_ALPHA: case TYPE_BLEND2_DST_COLOR_SRC_ALPHA_ENV:
		case TYPE_BLEND3_DST_COLOR_SRC_ALPHA: case TYPE_BLEND3_DST_COLOR_SRC_ALPHA_ENV:
			return 7;
		default:
			return 0;
	}
}


#define MAX_MACROS 24

typedef struct {
	D3D_SHADER_MACRO m[ MAX_MACROS ];
	char values[ MAX_MACROS ][ 16 ];
	int count;
} d3dMacros_t;


static void D3D_Define( d3dMacros_t *ms, const char *name, const char *fmt, ... )
{
	va_list ap;

	if ( ms->count >= MAX_MACROS - 1 ) {
		ri.Error( ERR_FATAL, "D3D_Define: too many macros" );
	}
	va_start( ap, fmt );
	Q_vsnprintf( ms->values[ ms->count ], sizeof( ms->values[0] ), fmt, ap );
	va_end( ap );
	ms->m[ ms->count ].Name = name;
	ms->m[ ms->count ].Definition = ms->values[ ms->count ];
	ms->count++;
	ms->m[ ms->count ].Name = NULL;
	ms->m[ ms->count ].Definition = NULL;
}


static void D3D_Macros( const Vk_Pipeline_Def *def, const d3dVariant_t *v, unsigned int state_bits, d3dMacros_t *ms )
{
	int atest = 0;
	float atestValue = 0.0f;

	Com_Memset( ms, 0, sizeof( *ms ) );

	switch ( state_bits & GLS_ATEST_BITS ) {
		case GLS_ATEST_GT_0: atest = 1; atestValue = 0.0f; break;
		case GLS_ATEST_LT_80: atest = 2; atestValue = 0.5f; break;
		case GLS_ATEST_GE_80: atest = 3; atestValue = 0.5f; break;
		default: break;
	}

	if ( v->kind ) {
		D3D_Define( ms, v->kind, "1" );
	}
	switch ( def->shader_type ) {
		case TYPE_COLOR_WHITE: D3D_Define( ms, "COLOR_MODE", "1" ); break;
		case TYPE_COLOR_GREEN: D3D_Define( ms, "COLOR_MODE", "2" ); break;
		case TYPE_COLOR_RED: D3D_Define( ms, "COLOR_MODE", "3" ); break;
		default: D3D_Define( ms, "COLOR_MODE", "0" ); break;
	}
	D3D_Define( ms, "TX", "%i", v->tx );
	D3D_Define( ms, "CL", "%i", v->cl );
	D3D_Define( ms, "VCOLOR", "%i", v->vcolor );
	D3D_Define( ms, "CSRC", "%i", v->csrc );
	D3D_Define( ms, "ATEST", "%i", atest );
	D3D_Define( ms, "ATEST_VALUE", "%.6f", atestValue );
	D3D_Define( ms, "TEX_MODE", "%i", D3D_TexMode( def->shader_type ) );
	D3D_Define( ms, "DISCARD", "0" );
	D3D_Define( ms, "IDENT_COLOR", "%.6f", def->color.rgb / 255.0f );
	D3D_Define( ms, "IDENT_ALPHA", "%.6f", def->color.alpha / 255.0f );
	D3D_Define( ms, "ACFF", "%i", def->fog_stage ? def->acff : 0 );
	D3D_Define( ms, "ABS_LIGHT", "%i", def->abs_light ? 1 : 0 );
	if ( v->env ) D3D_Define( ms, "ENV", "1" );
	if ( v->fog ) D3D_Define( ms, "FOG", "1" );
	if ( v->df ) D3D_Define( ms, "DF", "1" );
	if ( v->line ) D3D_Define( ms, "LINE", "1" );
}


// *owned is set when the blob is not cached and the caller must release it
static ID3DBlob *D3D_CompileShader( const char *source, const d3dMacros_t *ms, const char *entry, const char *target, qboolean *owned )
{
	ID3DBlob *blob = NULL, *errors = NULL;
	char key[512];
	HRESULT hr;
	int i, len;

	len = Com_sprintf( key, sizeof( key ), "%s%s", source == d3d_hlsl_post ? "post " : "", target );
	for ( i = 0; i < ms->count; i++ ) {
		len += Com_sprintf( key + len, sizeof( key ) - len, " %s=%s", ms->m[i].Name, ms->m[i].Definition );
	}
	if ( len >= (int)sizeof( key ) - 1 ) {
		ri.Error( ERR_FATAL, "D3D_CompileShader: variant key too long" );
	}
	*owned = qfalse;
	for ( i = 0; i < d3d.numShaders; i++ ) {
		if ( !strcmp( d3d.shaders[i].key, key ) ) {
			return d3d.shaders[i].blob;
		}
	}

	hr = d3d.compile( source, strlen( source ), "notq3l.hlsl", ms->m, NULL, entry, target,
		D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, &blob, &errors );
	if ( FAILED( hr ) ) {
		ri.Printf( PRINT_ERROR, "%s\n", errors ? (const char *)ID3D10Blob_GetBufferPointer( errors ) : "" );
		if ( errors ) ID3D10Blob_Release( errors );
		ri.Error( ERR_FATAL, "Direct3D 12: shader %s failed to compile", key );
	}
	if ( errors ) {
		ID3D10Blob_Release( errors );
	}

	if ( d3d.numShaders < D3D_MAX_SHADERS ) {
		Q_strncpyz( d3d.shaders[ d3d.numShaders ].key, key, sizeof( key ) );
		d3d.shaders[ d3d.numShaders ].blob = blob;
		d3d.numShaders++;
	} else {
		*owned = qtrue;
	}
	return blob;
}


static int D3D_InputLayout( const Vk_Pipeline_Def *def, const d3dVariant_t *v, D3D12_INPUT_ELEMENT_DESC *e )
{
	static const char *const semantic = "A";
	int n = 0;

#define ELEM(loc, slot, fmt) do { \
		Com_Memset( &e[n], 0, sizeof( e[n] ) ); \
		e[n].SemanticName = semantic; e[n].SemanticIndex = (loc); e[n].Format = (fmt); \
		e[n].InputSlot = (slot); e[n].InputSlotClass = D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA; n++; } while ( 0 )

	ELEM( 0, 0, DXGI_FORMAT_R32G32B32A32_FLOAT );
	if ( v->kind && !strcmp( v->kind, "KIND_LIGHT" ) ) {
		ELEM( 1, 1, DXGI_FORMAT_R32G32_FLOAT );
		ELEM( 2, 2, DXGI_FORMAT_R32G32B32A32_FLOAT );
		return n;
	}
	if ( v->kind ) {
		return n;
	}
	if ( v->vcolor ) {
		ELEM( 1, 1, DXGI_FORMAT_R8G8B8A8_UNORM );
	}
	if ( v->env ) {
		ELEM( 5, 5, DXGI_FORMAT_R32G32B32A32_FLOAT );
	} else {
		ELEM( 2, 2, DXGI_FORMAT_R32G32_FLOAT );
	}
	if ( v->tx >= 1 ) ELEM( 3, 3, DXGI_FORMAT_R32G32_FLOAT );
	if ( v->tx >= 2 ) ELEM( 4, 4, DXGI_FORMAT_R32G32_FLOAT );
	if ( v->cl >= 1 ) ELEM( 6, 6, DXGI_FORMAT_R8G8B8A8_UNORM );
	if ( v->cl >= 2 ) ELEM( 7, 7, DXGI_FORMAT_R8G8B8A8_UNORM );
#undef ELEM
	return n;
}


static D3D12_BLEND D3D_SrcBlend( unsigned int bits )
{
	switch ( bits & GLS_SRCBLEND_BITS ) {
		case GLS_SRCBLEND_ZERO: return D3D12_BLEND_ZERO;
		case GLS_SRCBLEND_ONE: return D3D12_BLEND_ONE;
		case GLS_SRCBLEND_DST_COLOR: return D3D12_BLEND_DEST_COLOR;
		case GLS_SRCBLEND_ONE_MINUS_DST_COLOR: return D3D12_BLEND_INV_DEST_COLOR;
		case GLS_SRCBLEND_SRC_ALPHA: return D3D12_BLEND_SRC_ALPHA;
		case GLS_SRCBLEND_ONE_MINUS_SRC_ALPHA: return D3D12_BLEND_INV_SRC_ALPHA;
		case GLS_SRCBLEND_DST_ALPHA: return D3D12_BLEND_DEST_ALPHA;
		case GLS_SRCBLEND_ONE_MINUS_DST_ALPHA: return D3D12_BLEND_INV_DEST_ALPHA;
		case GLS_SRCBLEND_ALPHA_SATURATE: return D3D12_BLEND_SRC_ALPHA_SAT;
		default: ri.Error( ERR_DROP, "D3D_SrcBlend: invalid src blend state bits\n" ); return D3D12_BLEND_ONE;
	}
}


static D3D12_BLEND D3D_DstBlend( unsigned int bits )
{
	switch ( bits & GLS_DSTBLEND_BITS ) {
		case GLS_DSTBLEND_ZERO: return D3D12_BLEND_ZERO;
		case GLS_DSTBLEND_ONE: return D3D12_BLEND_ONE;
		case GLS_DSTBLEND_SRC_COLOR: return D3D12_BLEND_SRC_COLOR;
		case GLS_DSTBLEND_ONE_MINUS_SRC_COLOR: return D3D12_BLEND_INV_SRC_COLOR;
		case GLS_DSTBLEND_SRC_ALPHA: return D3D12_BLEND_SRC_ALPHA;
		case GLS_DSTBLEND_ONE_MINUS_SRC_ALPHA: return D3D12_BLEND_INV_SRC_ALPHA;
		case GLS_DSTBLEND_DST_ALPHA: return D3D12_BLEND_DEST_ALPHA;
		case GLS_DSTBLEND_ONE_MINUS_DST_ALPHA: return D3D12_BLEND_INV_DEST_ALPHA;
		default: ri.Error( ERR_DROP, "D3D_DstBlend: invalid dst blend state bits\n" ); return D3D12_BLEND_ZERO;
	}
}


// the alpha blend factors may not name a colour
static D3D12_BLEND D3D_AlphaBlend( D3D12_BLEND b )
{
	switch ( b ) {
		case D3D12_BLEND_SRC_COLOR: return D3D12_BLEND_SRC_ALPHA;
		case D3D12_BLEND_INV_SRC_COLOR: return D3D12_BLEND_INV_SRC_ALPHA;
		case D3D12_BLEND_DEST_COLOR: return D3D12_BLEND_DEST_ALPHA;
		case D3D12_BLEND_INV_DEST_COLOR: return D3D12_BLEND_INV_DEST_ALPHA;
		default: return b;
	}
}


static ID3D12PipelineState *D3D_CreatePipeline( const Vk_Pipeline_Def *def, renderPass_t pass )
{
	D3D12_GRAPHICS_PIPELINE_STATE_DESC desc;
	D3D12_INPUT_ELEMENT_DESC elements[8];
	D3D12_RENDER_TARGET_BLEND_DESC *rt;
	ID3D12PipelineState *pso;
	d3dVariant_t v;
	d3dMacros_t ms;
	ID3DBlob *vs, *ps;
	qboolean vsOwned, psOwned;
	unsigned int state_bits = def->state_bits;

	if ( def->shader_type == TYPE_SIGNLE_TEXTURE_DF ) {
		state_bits |= GLS_DEPTHMASK_TRUE;
	}

	D3D_Variant( def, &v );
	D3D_Macros( def, &v, state_bits, &ms );
	if ( def->depth_fade != DFT_NONE && pass == RENDER_PASS_MAIN && !v.kind && !v.df ) {
		D3D_Define( &ms, "DEPTH_FADE", "%i", def->depth_fade );
		D3D_Define( &ms, "DEPTH_FADE_MS", "%i", d3d.targets[ TGT_DEPTH ].samples > 1 ? 1 : 0 );
	}
	vs = D3D_CompileShader( d3d_hlsl_source, &ms, "vs_main", "vs_5_0", &vsOwned );
	ps = D3D_CompileShader( d3d_hlsl_source, &ms, "ps_main", "ps_5_0", &psOwned );

	Com_Memset( &desc, 0, sizeof( desc ) );
	desc.pRootSignature = d3d.rootSignature;
	desc.VS.pShaderBytecode = ID3D10Blob_GetBufferPointer( vs );
	desc.VS.BytecodeLength = ID3D10Blob_GetBufferSize( vs );
	desc.PS.pShaderBytecode = ID3D10Blob_GetBufferPointer( ps );
	desc.PS.BytecodeLength = ID3D10Blob_GetBufferSize( ps );
	desc.InputLayout.pInputElementDescs = elements;
	desc.InputLayout.NumElements = D3D_InputLayout( def, &v, elements );

	desc.RasterizerState.FillMode = ( vk.fillModeNonSolid && ( state_bits & GLS_POLYMODE_LINE ) ) ? D3D12_FILL_MODE_WIREFRAME : D3D12_FILL_MODE_SOLID;
	switch ( def->face_culling ) {
		case CT_FRONT_SIDED: desc.RasterizerState.CullMode = def->mirror ? D3D12_CULL_MODE_FRONT : D3D12_CULL_MODE_BACK; break;
		case CT_BACK_SIDED: desc.RasterizerState.CullMode = def->mirror ? D3D12_CULL_MODE_BACK : D3D12_CULL_MODE_FRONT; break;
		default: desc.RasterizerState.CullMode = D3D12_CULL_MODE_NONE; break;
	}
	desc.RasterizerState.FrontCounterClockwise = FALSE;
	if ( def->polygon_offset ) {
		// reversed depth, as in the Vulkan back end
		desc.RasterizerState.DepthBias = (INT)( -r_offsetUnits->value );
		desc.RasterizerState.SlopeScaledDepthBias = -r_offsetFactor->value;
	}
	desc.RasterizerState.DepthClipEnable = TRUE;

	desc.DepthStencilState.DepthEnable = ( state_bits & GLS_DEPTHTEST_DISABLE ) ? FALSE : TRUE;
	desc.DepthStencilState.DepthWriteMask = ( state_bits & GLS_DEPTHMASK_TRUE ) ? D3D12_DEPTH_WRITE_MASK_ALL : D3D12_DEPTH_WRITE_MASK_ZERO;
	desc.DepthStencilState.DepthFunc = ( state_bits & GLS_DEPTHFUNC_EQUAL ) ? D3D12_COMPARISON_FUNC_EQUAL : D3D12_COMPARISON_FUNC_GREATER_EQUAL;
	if ( def->shadow_phase != SHADOW_DISABLED ) {
		D3D12_DEPTH_STENCILOP_DESC *f = &desc.DepthStencilState.FrontFace;
		desc.DepthStencilState.StencilEnable = TRUE;
		desc.DepthStencilState.StencilReadMask = 255;
		desc.DepthStencilState.StencilWriteMask = 255;
		f->StencilFailOp = D3D12_STENCIL_OP_KEEP;
		f->StencilDepthFailOp = D3D12_STENCIL_OP_KEEP;
		if ( def->shadow_phase == SHADOW_EDGES ) {
			f->StencilPassOp = ( def->face_culling == CT_FRONT_SIDED ) ? D3D12_STENCIL_OP_INCR_SAT : D3D12_STENCIL_OP_DECR_SAT;
			f->StencilFunc = D3D12_COMPARISON_FUNC_ALWAYS;
		} else {
			f->StencilPassOp = D3D12_STENCIL_OP_KEEP;
			f->StencilFunc = D3D12_COMPARISON_FUNC_NOT_EQUAL;
		}
		desc.DepthStencilState.BackFace = *f;
	}

	rt = &desc.BlendState.RenderTarget[0];
	rt->BlendEnable = ( state_bits & ( GLS_SRCBLEND_BITS | GLS_DSTBLEND_BITS ) ) ? TRUE : FALSE;
	if ( rt->BlendEnable ) {
		rt->SrcBlend = D3D_SrcBlend( state_bits );
		rt->DestBlend = D3D_DstBlend( state_bits );
		rt->SrcBlendAlpha = D3D_AlphaBlend( rt->SrcBlend );
		rt->DestBlendAlpha = D3D_AlphaBlend( rt->DestBlend );
	} else {
		rt->SrcBlend = rt->SrcBlendAlpha = D3D12_BLEND_ONE;
		rt->DestBlend = rt->DestBlendAlpha = D3D12_BLEND_ZERO;
	}
	rt->BlendOp = rt->BlendOpAlpha = D3D12_BLEND_OP_ADD;
	rt->LogicOp = D3D12_LOGIC_OP_NOOP;
	if ( def->shadow_phase == SHADOW_EDGES || def->shader_type == TYPE_SIGNLE_TEXTURE_DF || def->shader_type == TYPE_DOT ) {
		rt->RenderTargetWriteMask = 0;
	} else {
		rt->RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;
	}

	desc.SampleMask = UINT_MAX;
	switch ( def->primitives ) {
		case LINE_LIST: desc.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_LINE; break;
		case POINT_LIST: desc.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_POINT; break;
		default: desc.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE; break;
	}
	desc.NumRenderTargets = 1;
	desc.RTVFormats[0] = d3d.colorFormat;
	desc.DSVFormat = D3D_DEPTH_FORMAT;
	desc.SampleDesc.Count = ( pass == RENDER_PASS_SCREENMAP ) ? d3d.screenmapSamples : d3d.samples;
	desc.RasterizerState.MultisampleEnable = ( desc.SampleDesc.Count > 1 ) ? TRUE : FALSE;

	D3D_Check( ID3D12Device_CreateGraphicsPipelineState( d3d.device, &desc, &IID_ID3D12PipelineState, (void **)&pso ), "CreateGraphicsPipelineState" );
	if ( vsOwned ) ID3D10Blob_Release( vs );
	if ( psOwned ) ID3D10Blob_Release( ps );
	vk.pipeline_create_count++;
	return pso;
}


VkPipeline vk_gen_pipeline( uint32_t index )
{
	VK_Pipeline_t *pipeline;
	renderPass_t pass;

	if ( index >= vk.pipelines_count ) {
		ri.Error( ERR_DROP, "vk_gen_pipeline: invalid pipeline index %i", index );
	}
	pipeline = &vk.pipelines[ index ];
	// the post-bloom pass draws into the main targets
	pass = ( vk.renderPassIndex == RENDER_PASS_SCREENMAP ) ? RENDER_PASS_SCREENMAP : RENDER_PASS_MAIN;
	if ( !pipeline->handle[ pass ] ) {
		pipeline->handle[ pass ] = (VkPipeline)D3D_CreatePipeline( &pipeline->def, pass );
	}
	return pipeline->handle[ pass ];
}


// pipelines registered since the last frame are built now, at load time, not when first drawn mid-game
static void D3D_WarmPipelines( void )
{
	uint32_t i;

	if ( d3d.warmPipelines > vk.pipelines_count ) {
		d3d.warmPipelines = vk.pipelines_count;
	}
	for ( i = d3d.warmPipelines; i < vk.pipelines_count; i++ ) {
		if ( !vk.pipelines[i].handle[ RENDER_PASS_MAIN ] ) {
			vk.pipelines[i].handle[ RENDER_PASS_MAIN ] = (VkPipeline)D3D_CreatePipeline( &vk.pipelines[i].def, RENDER_PASS_MAIN );
		}
	}
	d3d.warmPipelines = vk.pipelines_count;
}


static void D3D_DestroyPipelines( uint32_t from )
{
	uint32_t i;
	int j;

	if ( d3d.warmPipelines > from ) {
		d3d.warmPipelines = from;
	}
	for ( i = from; i < vk.pipelines_count; i++ ) {
		for ( j = 0; j < RENDER_PASS_COUNT; j++ ) {
			if ( vk.pipelines[i].handle[j] ) {
				ID3D12PipelineState_Release( (ID3D12PipelineState *)vk.pipelines[i].handle[j] );
				vk.pipelines[i].handle[j] = VK_NULL_HANDLE;
				vk.pipeline_create_count--;
			}
		}
	}
}


static ID3D12PipelineState *D3D_CreatePostPipeline( int post, DXGI_FORMAT format, UINT samples, qboolean blend, qboolean depth, const d3dMacros_t *ms )
{
	D3D12_GRAPHICS_PIPELINE_STATE_DESC desc;
	D3D12_RENDER_TARGET_BLEND_DESC *rt;
	ID3D12PipelineState *pso;
	ID3DBlob *vs, *ps;
	qboolean vsOwned, psOwned;

	char *smaaSource = NULL;
	const char *source = d3d_hlsl_post;

	// renderer zone memory is freed on every map change while the device lives on: no lasting copy
	if ( post >= POST_SMAA_EDGES ) {
		const size_t prefixSize = strlen( d3d_hlsl_smaa_prefix );
		const size_t libSize = strlen( d3d_hlsl_smaa_lib );
		const size_t passSize = strlen( d3d_hlsl_smaa_passes );

		smaaSource = ri.Malloc( (int)( prefixSize + libSize + passSize + 1 ) );
		Com_Memcpy( smaaSource, d3d_hlsl_smaa_prefix, prefixSize );
		Com_Memcpy( smaaSource + prefixSize, d3d_hlsl_smaa_lib, libSize );
		Com_Memcpy( smaaSource + prefixSize + libSize, d3d_hlsl_smaa_passes, passSize + 1 );
		source = smaaSource;
	}

	vs = D3D_CompileShader( source, ms, "vs_main", "vs_5_0", &vsOwned );
	ps = D3D_CompileShader( source, ms, "ps_main", "ps_5_0", &psOwned );
	if ( smaaSource ) {
		ri.Free( smaaSource );
	}

	Com_Memset( &desc, 0, sizeof( desc ) );
	desc.pRootSignature = d3d.rootSignature;
	desc.VS.pShaderBytecode = ID3D10Blob_GetBufferPointer( vs );
	desc.VS.BytecodeLength = ID3D10Blob_GetBufferSize( vs );
	desc.PS.pShaderBytecode = ID3D10Blob_GetBufferPointer( ps );
	desc.PS.BytecodeLength = ID3D10Blob_GetBufferSize( ps );
	desc.RasterizerState.FillMode = D3D12_FILL_MODE_SOLID;
	desc.RasterizerState.CullMode = D3D12_CULL_MODE_NONE;
	desc.RasterizerState.DepthClipEnable = TRUE;
	desc.RasterizerState.MultisampleEnable = ( samples > 1 ) ? TRUE : FALSE;
	rt = &desc.BlendState.RenderTarget[0];
	rt->BlendEnable = blend;
	rt->SrcBlend = rt->SrcBlendAlpha = D3D12_BLEND_ONE;
	rt->DestBlend = rt->DestBlendAlpha = blend ? D3D12_BLEND_ONE : D3D12_BLEND_ZERO;
	rt->BlendOp = rt->BlendOpAlpha = D3D12_BLEND_OP_ADD;
	rt->LogicOp = D3D12_LOGIC_OP_NOOP;
	rt->RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;
	desc.SampleMask = UINT_MAX;
	desc.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
	desc.NumRenderTargets = 1;
	desc.RTVFormats[0] = format;
	desc.DSVFormat = depth ? D3D_DEPTH_FORMAT : DXGI_FORMAT_UNKNOWN;
	desc.SampleDesc.Count = samples;

	D3D_Check( ID3D12Device_CreateGraphicsPipelineState( d3d.device, &desc, &IID_ID3D12PipelineState, (void **)&pso ), va( "CreateGraphicsPipelineState (post %i)", post ) );
	if ( vsOwned ) ID3D10Blob_Release( vs );
	if ( psOwned ) ID3D10Blob_Release( ps );
	return pso;
}


static void D3D_DestroyPostPipelines( void )
{
	int i;

	for ( i = 0; i < POST_COUNT; i++ ) {
		D3D_Release( &d3d.post[i] );
	}
}


void vk_update_post_process_pipelines( void )
{
	d3dMacros_t ms;
	UINT width, height;
	int i;

	if ( !vk.fboActive ) {
		return;
	}

	vk_wait_idle();
	D3D_DestroyPostPipelines();

	// the specialisation constants of vk_create_post_process_pipeline
	Com_Memset( &ms, 0, sizeof( ms ) );
	D3D_Define( &ms, "POST", "0" );
	D3D_Define( &ms, "GAMMA", "%.6f", 1.0 / r_gamma->value );
	D3D_Define( &ms, "OBSCALE", "%.6f", (float)( 1 << tr.overbrightBits ) );
	D3D_Define( &ms, "GREYSCALE", "%.6f", r_greyscale->value );
	D3D_Define( &ms, "DITHER", "%i", r_dither->integer ? 1 : 0 );
	d3d.post[ POST_GAMMA ] = D3D_CreatePostPipeline( POST_GAMMA, D3D_COLOR_FORMAT, 1, qfalse, qfalse, &ms );
	if ( d3d.targets[ TGT_CAPTURE ].res ) {
		d3d.post[ POST_CAPTURE ] = D3D_CreatePostPipeline( POST_CAPTURE, D3D_COLOR_FORMAT, 1, qfalse, qfalse, &ms );
	}

	if ( d3d.smaaActive ) {
		static const char *presets[] = { "SMAA_PRESET_LOW", "SMAA_PRESET_MEDIUM", "SMAA_PRESET_HIGH", "SMAA_PRESET_ULTRA" };
		const DXGI_FORMAT formats[3] = { DXGI_FORMAT_R8G8_UNORM, DXGI_FORMAT_R8G8B8A8_UNORM, d3d.colorFormat };
		for ( i = 0; i < 3; i++ ) {
			Com_Memset( &ms, 0, sizeof( ms ) );
			D3D_Define( &ms, presets[ MIN( MAX( r_smaa->integer, 1 ), 4 ) - 1 ], "1" );
			D3D_Define( &ms, "SMAA_PASS", "%i", i + 1 );
			D3D_Define( &ms, "RT_W", "%i.0", glConfig.vidWidth );
			D3D_Define( &ms, "RT_H", "%i.0", glConfig.vidHeight );
			d3d.post[ POST_SMAA_EDGES + i ] = D3D_CreatePostPipeline( POST_SMAA_EDGES + i, formats[i], 1, qfalse, qfalse, &ms );
		}
	}

	if ( !r_bloom->integer ) {
		return;
	}

	Com_Memset( &ms, 0, sizeof( ms ) );
	D3D_Define( &ms, "POST", "1" );
	D3D_Define( &ms, "THRESHOLD", "%.6f", r_bloom_threshold->value );
	D3D_Define( &ms, "EXTRACT_MODE", "%i", r_bloom_threshold_mode->integer );
	D3D_Define( &ms, "MODULATE", "%i", r_bloom_modulate->integer );
	d3d.post[ POST_BLOOM_EXTRACT ] = D3D_CreatePostPipeline( POST_BLOOM_EXTRACT, D3D_COLOR_FORMAT, 1, qfalse, qfalse, &ms );

	width = gls.captureWidth;
	height = gls.captureHeight;
	for ( i = 0; i < VK_NUM_BLOOM_PASSES * 2; i += 2 ) {
		width /= 2;
		height /= 2;
		Com_Memset( &ms, 0, sizeof( ms ) );
		D3D_Define( &ms, "POST", "3" );
		D3D_Define( &ms, "OFFX", "%.8f", 1.2 / (float)width );
		D3D_Define( &ms, "OFFY", "0.0" );
		d3d.post[ POST_BLUR + i ] = D3D_CreatePostPipeline( POST_BLUR + i, D3D_COLOR_FORMAT, 1, qfalse, qfalse, &ms );
		Com_Memset( &ms, 0, sizeof( ms ) );
		D3D_Define( &ms, "POST", "3" );
		D3D_Define( &ms, "OFFX", "0.0" );
		D3D_Define( &ms, "OFFY", "%.8f", 1.2 / (float)height );
		d3d.post[ POST_BLUR + i + 1 ] = D3D_CreatePostPipeline( POST_BLUR + i + 1, D3D_COLOR_FORMAT, 1, qfalse, qfalse, &ms );
	}

	Com_Memset( &ms, 0, sizeof( ms ) );
	D3D_Define( &ms, "POST", "2" );
	D3D_Define( &ms, "FACTOR", "%.6f", r_bloom_intensity->value );
	d3d.post[ POST_BLOOM_BLEND ] = D3D_CreatePostPipeline( POST_BLOOM_BLEND, d3d.colorFormat, d3d.samples, qtrue, qtrue, &ms );
}


/*
=====================================================================

Drawing

=====================================================================
*/

static const d3dBuffer_t *D3D_Buffer( VkBuffer handle )
{
	return (const d3dBuffer_t *)handle;
}


static void D3D_SetVertexBuffer( int slot, VkBuffer handle, UINT64 offset, UINT stride )
{
	const d3dBuffer_t *buf = D3D_Buffer( handle );
	D3D12_VERTEX_BUFFER_VIEW view;

	if ( !buf || offset >= buf->size ) {
		return;
	}
	view.BufferLocation = buf->va + offset;
	view.SizeInBytes = (UINT)( buf->size - offset );
	view.StrideInBytes = stride;
	ID3D12GraphicsCommandList_IASetVertexBuffers( d3d.list, slot, 1, &view );
}


static uint32_t D3D_CopyAttr( int index, unsigned int item_size, const void *src )
{
	const uint32_t offset = PAD( vk.cmd->vertex_buffer_offset, 32 );
	const uint32_t size = tess.numVertexes * item_size;

	if ( offset + size > vk.geometry_buffer_size ) {
		vk.geometry_buffer_size_new = log2pad( offset + size, 1 );
		return ~0U;
	}
	vk.cmd->buf_offset[ index ] = offset;
	Com_Memcpy( vk.cmd->vertex_buffer_ptr + offset, src, size );
	vk.cmd->vertex_buffer_offset = offset + size;
	return offset;
}


static void D3D_BindAttr( int slot, unsigned int item_size, const void *src )
{
	const uint32_t offset = D3D_CopyAttr( slot, item_size, src );
	if ( offset != ~0U ) {
		D3D_SetVertexBuffer( slot, vk.cmd->vertex_buffer, offset, item_size );
	}
}


static void D3D_BindVbo( int slot, uint32_t offset, unsigned int stride )
{
	vk.cmd->vbo_offset[ slot ] = offset;
	D3D_SetVertexBuffer( slot, vk.vbo.vertex_buffer, offset, stride );
}


uint32_t vk_tess_index( uint32_t numIndexes, const void *src )
{
	const uint32_t offset = vk.cmd->vertex_buffer_offset;
	const uint32_t size = numIndexes * sizeof( tess.indexes[0] );

	if ( offset + size > vk.geometry_buffer_size ) {
		vk.geometry_buffer_size_new = log2pad( offset + size, 1 );
		return ~0U;
	}
	Com_Memcpy( vk.cmd->vertex_buffer_ptr + offset, src, size );
	vk.cmd->vertex_buffer_offset = offset + size;
	return offset;
}


void vk_bind_index_buffer( VkBuffer buffer, uint32_t offset )
{
	const d3dBuffer_t *buf = D3D_Buffer( buffer );
	D3D12_INDEX_BUFFER_VIEW view;

	if ( vk.cmd->curr_index_buffer == buffer && vk.cmd->curr_index_offset == offset ) {
		return;
	}
	if ( !buf || offset >= buf->size ) {
		return;
	}
	view.BufferLocation = buf->va + offset;
	view.SizeInBytes = (UINT)( buf->size - offset );
	view.Format = DXGI_FORMAT_R32_UINT;
	ID3D12GraphicsCommandList_IASetIndexBuffer( d3d.list, &view );

	vk.cmd->curr_index_buffer = buffer;
	vk.cmd->curr_index_offset = offset;
}


void vk_draw_indexed( uint32_t indexCount, uint32_t firstIndex )
{
	ID3D12GraphicsCommandList_DrawIndexedInstanced( d3d.list, indexCount, 1, firstIndex, 0, 0 );
}


void vk_bind_index( void )
{
#ifdef USE_VBO
	if ( tess.vboIndex ) {
		vk.cmd->num_indexes = 0;
		return;
	}
#endif
	vk_bind_index_ext( tess.numIndexes, tess.indexes );
}


void vk_bind_index_ext( const int numIndexes, const uint32_t *indexes )
{
	const uint32_t offset = vk_tess_index( numIndexes, indexes );

	if ( offset != ~0U ) {
		vk_bind_index_buffer( vk.cmd->vertex_buffer, offset );
		vk.cmd->num_indexes = numIndexes;
	} else {
		vk.cmd->num_indexes = 0;
	}
}


void vk_bind_geometry( uint32_t flags )
{
	if ( ( flags & ( TESS_XYZ | TESS_RGBA0 | TESS_ST0 | TESS_ST1 | TESS_ST2 | TESS_NNN | TESS_RGBA1 | TESS_RGBA2 ) ) == 0 ) {
		return;
	}

#ifdef USE_VBO
	if ( tess.vboIndex ) {
		const shaderStage_t *stage = tess.shader->stages[ tess.vboStage ];
		if ( flags & TESS_XYZ )   D3D_BindVbo( 0, tess.shader->vboOffset, sizeof( vec4_t ) );
		if ( flags & TESS_RGBA0 ) D3D_BindVbo( 1, stage->rgb_offset[0], sizeof( color4ub_t ) );
		if ( flags & TESS_ST0 )   D3D_BindVbo( 2, stage->tex_offset[0], sizeof( vec2_t ) );
		if ( flags & TESS_ST1 )   D3D_BindVbo( 3, stage->tex_offset[1], sizeof( vec2_t ) );
		if ( flags & TESS_ST2 )   D3D_BindVbo( 4, stage->tex_offset[2], sizeof( vec2_t ) );
		if ( flags & TESS_NNN )   D3D_BindVbo( 5, tess.shader->normalOffset, sizeof( vec4_t ) );
		if ( flags & TESS_RGBA1 ) D3D_BindVbo( 6, stage->rgb_offset[1], sizeof( color4ub_t ) );
		if ( flags & TESS_RGBA2 ) D3D_BindVbo( 7, stage->rgb_offset[2], sizeof( color4ub_t ) );
		return;
	}
#endif

	if ( flags & TESS_XYZ )   D3D_BindAttr( 0, sizeof( tess.xyz[0] ), &tess.xyz[0] );
	if ( flags & TESS_RGBA0 ) D3D_BindAttr( 1, sizeof( color4ub_t ), tess.svars.colors[0][0].rgba );
	if ( flags & TESS_ST0 )   D3D_BindAttr( 2, sizeof( vec2_t ), tess.svars.texcoordPtr[0] );
	if ( flags & TESS_ST1 )   D3D_BindAttr( 3, sizeof( vec2_t ), tess.svars.texcoordPtr[1] );
	if ( flags & TESS_ST2 )   D3D_BindAttr( 4, sizeof( vec2_t ), tess.svars.texcoordPtr[2] );
	if ( flags & TESS_NNN )   D3D_BindAttr( 5, sizeof( tess.normal[0] ), tess.normal );
	if ( flags & TESS_RGBA1 ) D3D_BindAttr( 6, sizeof( color4ub_t ), tess.svars.colors[1][0].rgba );
	if ( flags & TESS_RGBA2 ) D3D_BindAttr( 7, sizeof( color4ub_t ), tess.svars.colors[2][0].rgba );
}


void vk_bind_lighting( int stage, int bundle )
{
#ifdef USE_VBO
	if ( tess.vboIndex ) {
		D3D_BindVbo( 0, tess.shader->vboOffset, sizeof( vec4_t ) );
		D3D_BindVbo( 1, tess.shader->stages[ stage ]->tex_offset[ bundle ], sizeof( vec2_t ) );
		D3D_BindVbo( 2, tess.shader->normalOffset, sizeof( vec4_t ) );
		return;
	}
#endif
	D3D_BindAttr( 0, sizeof( tess.xyz[0] ), &tess.xyz[0] );
	D3D_BindAttr( 1, sizeof( vec2_t ), tess.svars.texcoordPtr[ bundle ] );
	D3D_BindAttr( 2, sizeof( tess.normal[0] ), tess.normal );
}


void vk_reset_descriptor( int index )
{
	vk.cmd->descriptor_set.current[ index ] = VK_NULL_HANDLE;
}


void vk_update_descriptor( int index, VkDescriptorSet descriptor )
{
	if ( vk.cmd->descriptor_set.current[ index ] != descriptor ) {
		vk.cmd->descriptor_set.start = ( index < vk.cmd->descriptor_set.start ) ? index : vk.cmd->descriptor_set.start;
		vk.cmd->descriptor_set.end = ( index > vk.cmd->descriptor_set.end ) ? index : vk.cmd->descriptor_set.end;
	}
	vk.cmd->descriptor_set.current[ index ] = descriptor;
}


void vk_update_descriptor_offset( int index, uint32_t offset )
{
	vk.cmd->descriptor_set.offset[ index ] = offset;
}


static void D3D_BindTexture( int slot, const d3dTexture_t *tex )
{
	const int index = (int)( tex - d3d.textures );

	ID3D12GraphicsCommandList_SetGraphicsRootDescriptorTable( d3d.list, ROOT_TEXTURE0 + slot,
		D3D_GpuHandle( d3d.srvHeap, d3d.srvStep, index ) );
	ID3D12GraphicsCommandList_SetGraphicsRootDescriptorTable( d3d.list, ROOT_SAMPLER0 + slot,
		D3D_GpuHandle( d3d.samplerHeap, d3d.samplerStep, tex->sampler ) );
}


static void D3D_BindDescriptors( void )
{
	uint32_t start, end, i;

	start = vk.cmd->descriptor_set.start;
	if ( start == ~0U ) {
		return;
	}
	end = vk.cmd->descriptor_set.end;

	for ( i = start; i <= end && i < VK_DESC_COUNT; i++ ) {
		const VkDescriptorSet set = vk.cmd->descriptor_set.current[i];
		if ( i == VK_DESC_UNIFORM ) {
			if ( set ) {
				ID3D12GraphicsCommandList_SetGraphicsRootConstantBufferView( d3d.list, ROOT_UNIFORM,
					D3D_Buffer( vk.cmd->vertex_buffer )->va + vk.cmd->descriptor_set.offset[0] );
			}
		} else if ( set ) {
			D3D_BindTexture( i - VK_DESC_TEXTURE0, (const d3dTexture_t *)set );
		} else if ( i < end && tr.whiteImage ) {
			vk.cmd->descriptor_set.current[i] = tr.whiteImage->descriptor;
			D3D_BindTexture( i - VK_DESC_TEXTURE0, (const d3dTexture_t *)tr.whiteImage->descriptor );
		}
	}

	vk.cmd->descriptor_set.end = 0;
	vk.cmd->descriptor_set.start = ~0U;
}


void vk_bind_pipeline( uint32_t pipeline )
{
	ID3D12PipelineState *pso = (ID3D12PipelineState *)vk_gen_pipeline( pipeline );
	D3D_PRIMITIVE_TOPOLOGY topology;

	if ( pso != d3d.lastPipeline ) {
		ID3D12GraphicsCommandList_SetPipelineState( d3d.list, pso );
		d3d.lastPipeline = pso;
		vk.cmd->last_pipeline = (VkPipeline)pso;
	}
	d3d.lastDepthFade = ( vk.renderPassIndex != RENDER_PASS_SCREENMAP ) ? vk.pipelines[ pipeline ].def.depth_fade : DFT_NONE;

	switch ( vk.pipelines[ pipeline ].def.primitives ) {
		case LINE_LIST: topology = D3D_PRIMITIVE_TOPOLOGY_LINELIST; break;
		case POINT_LIST: topology = D3D_PRIMITIVE_TOPOLOGY_POINTLIST; break;
		case TRIANGLE_STRIP: topology = D3D_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP; break;
		default: topology = D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST; break;
	}
	if ( topology != d3d.lastTopology ) {
		ID3D12GraphicsCommandList_IASetPrimitiveTopology( d3d.list, topology );
		d3d.lastTopology = topology;
	}

	vk_world.dirty_depth_attachment |= ( vk.pipelines[ pipeline ].def.state_bits & GLS_DEPTHMASK_TRUE );
}


static void D3D_UpdateDepthRange( Vk_Depth_Range depth_range )
{
	VkRect2D scissor;
	VkViewport viewport;
	D3D12_VIEWPORT vp;
	D3D12_RECT rect;

	if ( vk.cmd->depth_range == depth_range ) {
		return;
	}
	vk.cmd->depth_range = depth_range;

	vk_get_scissor_rect( &scissor );
	rect.left = scissor.offset.x;
	rect.top = scissor.offset.y;
	rect.right = scissor.offset.x + scissor.extent.width;
	rect.bottom = scissor.offset.y + scissor.extent.height;
	ID3D12GraphicsCommandList_RSSetScissorRects( d3d.list, 1, &rect );
	vk.cmd->scissor_rect = scissor;

	vk_get_viewport( &viewport, depth_range );
	vp.TopLeftX = viewport.x;
	vp.TopLeftY = viewport.y;
	vp.Width = viewport.width;
	vp.Height = viewport.height;
	vp.MinDepth = viewport.minDepth;
	vp.MaxDepth = viewport.maxDepth;
	ID3D12GraphicsCommandList_RSSetViewports( d3d.list, 1, &vp );
}


static void D3D_Transition( d3dTarget_t *t, D3D12_RESOURCE_STATES to );

// the opaque scene is in the depth target by the time the first soft surface draws;
// it is copied once per cleared depth and read through t4
static void D3D_BindDepthFade( void )
{
	d3dTarget_t *depth = &d3d.targets[ TGT_DEPTH ];
	d3dTarget_t *copy = &d3d.targets[ TGT_DEPTH_COPY ];
	const shader_t *sh = tess.shader;
	float params[4] = { 0.0f, 0.0f, 0.0f, 0.0f };

	if ( !copy->res ) {
		return;
	}
	if ( !d3d.depthCopied && d3d.passDepth ) {
		D3D_Transition( depth, D3D12_RESOURCE_STATE_COPY_SOURCE );
		D3D_Transition( copy, D3D12_RESOURCE_STATE_COPY_DEST );
		ID3D12GraphicsCommandList_CopyResource( d3d.list, copy->res, depth->res );
		D3D_Transition( copy, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE );
		D3D_Transition( depth, D3D12_RESOURCE_STATE_DEPTH_WRITE );
		d3d.depthCopied = qtrue;
	}

	// portal views use an oblique projection that the depth test in the shader does not model
	if ( sh && backEnd.viewParms.portalView == PV_NONE && vk.cmd->depth_range == DEPTH_RANGE_NORMAL ) {
		params[0] = sh->dfInvDist;
		params[1] = sh->dfBias;
		params[2] = backEnd.viewParms.projectionMatrix[10];
		params[3] = backEnd.viewParms.projectionMatrix[14];
	}
	ID3D12GraphicsCommandList_SetGraphicsRoot32BitConstants( d3d.list, ROOT_DEPTHFADE, 4, params, 0 );
	ID3D12GraphicsCommandList_SetGraphicsRootDescriptorTable( d3d.list, ROOT_DEPTHTEX,
		D3D_GpuHandle( d3d.srvHeap, d3d.srvStep, (int)( copy->tex - d3d.textures ) ) );
}


void vk_draw_geometry( Vk_Depth_Range depth_range, qboolean indexed )
{
	if ( vk.geometry_buffer_size_new ) {
		return;
	}

	D3D_BindDescriptors();
	if ( d3d.lastDepthFade != DFT_NONE ) {
		D3D_UpdateDepthRange( depth_range );
		D3D_BindDepthFade();
	}
	D3D_UpdateDepthRange( depth_range );

#ifdef USE_VBO
	if ( tess.vboIndex ) {
		VBO_RenderIBOItems();
	} else
#endif
	if ( indexed ) {
		ID3D12GraphicsCommandList_DrawIndexedInstanced( d3d.list, vk.cmd->num_indexes, 1, 0, 0, 0 );
	} else {
		ID3D12GraphicsCommandList_DrawInstanced( d3d.list, tess.numVertexes, 1, 0, 0 );
	}
}


void vk_draw_dot( uint32_t storage_offset )
{
	if ( vk.geometry_buffer_size_new ) {
		return;
	}
	ID3D12GraphicsCommandList_SetGraphicsRootUnorderedAccessView( d3d.list, ROOT_STORAGE, d3d.storage.va + storage_offset );
	D3D_UpdateDepthRange( DEPTH_RANGE_NORMAL );
	ID3D12GraphicsCommandList_DrawInstanced( d3d.list, tess.numVertexes, 1, 0, 0 );
}


void vk_update_mvp( const float *m )
{
	float mvp[16];

	if ( m ) {
		Com_Memcpy( mvp, m, sizeof( mvp ) );
	} else {
		vk_get_mvp_transform( mvp );
	}
	ID3D12GraphicsCommandList_SetGraphicsRoot32BitConstants( d3d.list, ROOT_MVP, 16, mvp, 0 );
	vk.stats.push_size += sizeof( mvp );
}


/*
=====================================================================

Render targets and passes

=====================================================================
*/

static D3D12_CPU_DESCRIPTOR_HANDLE D3D_BackbufferRTV( void )
{
	return D3D_CpuHandle( d3d.rtvHeap, d3d.rtvStep, d3d.backIndex );
}


static void D3D_CreateTarget( d3dTarget_t *t, UINT width, UINT height, DXGI_FORMAT format, UINT samples, const Vk_Sampler_Def *sampler, const char *what )
{
	D3D12_HEAP_PROPERTIES hp;
	D3D12_RESOURCE_DESC rd;
	D3D12_CLEAR_VALUE clear;
	D3D12_SHADER_RESOURCE_VIEW_DESC srv;
	const qboolean depth = ( format == D3D_DEPTH_FORMAT );

	Com_Memset( t, 0, sizeof( *t ) );
	Com_Memset( &hp, 0, sizeof( hp ) );
	hp.Type = D3D12_HEAP_TYPE_DEFAULT;
	Com_Memset( &rd, 0, sizeof( rd ) );
	rd.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
	rd.Width = MAX( width, 1 );
	rd.Height = MAX( height, 1 );
	rd.DepthOrArraySize = 1;
	rd.MipLevels = 1;
	rd.Format = depth ? D3D_DEPTH_TYPELESS : format;
	rd.SampleDesc.Count = samples;
	rd.Flags = depth ? D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL : D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET;
	Com_Memset( &clear, 0, sizeof( clear ) );
	clear.Format = format;
	if ( !depth ) {
		clear.Color[3] = 1.0f; // the passes clear to opaque black
	}

	t->state = depth ? D3D12_RESOURCE_STATE_DEPTH_WRITE : D3D12_RESOURCE_STATE_RENDER_TARGET;
	D3D_Check( ID3D12Device_CreateCommittedResource( d3d.device, &hp, D3D12_HEAP_FLAG_NONE, &rd, t->state,
		&clear, &IID_ID3D12Resource, (void **)&t->res ), what );
	t->format = format;
	t->width = (UINT)rd.Width;
	t->height = rd.Height;
	t->samples = samples;

	if ( depth ) {
		D3D12_DEPTH_STENCIL_VIEW_DESC dsv;
		Com_Memset( &dsv, 0, sizeof( dsv ) );
		dsv.Format = D3D_DEPTH_FORMAT;
		dsv.ViewDimension = samples > 1 ? D3D12_DSV_DIMENSION_TEXTURE2DMS : D3D12_DSV_DIMENSION_TEXTURE2D;
		t->rtv = d3d.numDsvs++;
		ID3D12Device_CreateDepthStencilView( d3d.device, t->res, &dsv, D3D_CpuHandle( d3d.dsvHeap, d3d.dsvStep, t->rtv ) );
		return;
	}

	t->rtv = d3d.numRtvs++;
	ID3D12Device_CreateRenderTargetView( d3d.device, t->res, NULL, D3D_CpuHandle( d3d.rtvHeap, d3d.rtvStep, t->rtv ) );

	if ( sampler ) {
		t->tex = D3D_AllocTexture();
		t->tex->width = t->width;
		t->tex->height = t->height;
		t->tex->mips = 1;
		t->tex->sampler = D3D_FindSampler( sampler );
		Com_Memset( &srv, 0, sizeof( srv ) );
		srv.Format = format;
		srv.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
		srv.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
		srv.Texture2D.MipLevels = 1;
		ID3D12Device_CreateShaderResourceView( d3d.device, t->res, &srv,
			D3D_CpuHandle( d3d.srvHeap, d3d.srvStep, (int)( t->tex - d3d.textures ) ) );
	}
}


static d3dTexture_t *D3D_CreateStaticTexture( UINT width, UINT height, DXGI_FORMAT format, UINT pixelSize, const byte *data, int sampler, const char *what )
{
	D3D12_HEAP_PROPERTIES hp;
	D3D12_RESOURCE_DESC rd;
	D3D12_SHADER_RESOURCE_VIEW_DESC srv;
	D3D12_TEXTURE_COPY_LOCATION dst, src;
	ID3D12GraphicsCommandList *list;
	d3dTexture_t *tex;
	const UINT pitch = PAD( width * pixelSize, D3D12_TEXTURE_DATA_PITCH_ALIGNMENT );
	UINT row;

	tex = D3D_AllocTexture();
	Com_Memset( &hp, 0, sizeof( hp ) );
	hp.Type = D3D12_HEAP_TYPE_DEFAULT;
	Com_Memset( &rd, 0, sizeof( rd ) );
	rd.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
	rd.Width = width;
	rd.Height = height;
	rd.DepthOrArraySize = 1;
	rd.MipLevels = 1;
	rd.Format = format;
	rd.SampleDesc.Count = 1;
	D3D_Check( ID3D12Device_CreateCommittedResource( d3d.device, &hp, D3D12_HEAP_FLAG_NONE, &rd, D3D12_RESOURCE_STATE_COPY_DEST,
		NULL, &IID_ID3D12Resource, (void **)&tex->res ), what );
	tex->width = width;
	tex->height = height;
	tex->mips = 1;
	tex->sampler = sampler;

	D3D_ReserveStaging( (UINT64)pitch * height );
	for ( row = 0; row < height; row++ ) {
		Com_Memcpy( d3d.staging.ptr + (UINT64)row * pitch, data + row * width * pixelSize, width * pixelSize );
	}
	Com_Memset( &src, 0, sizeof( src ) );
	src.pResource = d3d.staging.res;
	src.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
	src.PlacedFootprint.Footprint.Format = format;
	src.PlacedFootprint.Footprint.Width = width;
	src.PlacedFootprint.Footprint.Height = height;
	src.PlacedFootprint.Footprint.Depth = 1;
	src.PlacedFootprint.Footprint.RowPitch = pitch;
	Com_Memset( &dst, 0, sizeof( dst ) );
	dst.pResource = tex->res;
	dst.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
	list = D3D_BeginUpload();
	ID3D12GraphicsCommandList_CopyTextureRegion( list, &dst, 0, 0, 0, &src, NULL );
	D3D_Barrier( list, tex->res, D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE );
	D3D_EndUpload();

	Com_Memset( &srv, 0, sizeof( srv ) );
	srv.Format = format;
	srv.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
	srv.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
	srv.Texture2D.MipLevels = 1;
	ID3D12Device_CreateShaderResourceView( d3d.device, tex->res, &srv,
		D3D_CpuHandle( d3d.srvHeap, d3d.srvStep, (int)( tex - d3d.textures ) ) );
	return tex;
}


static void D3D_InitSmaa( void )
{
	Vk_Sampler_Def def;

	Com_Memset( &def, 0, sizeof( def ) );
	def.address_mode = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
	def.noAnisotropy = qtrue;
	def.max_lod_1_0 = qtrue;
	def.gl_mag_filter = def.gl_min_filter = GL_LINEAR;
	d3d.smaaLinear = D3D_FindSampler( &def );
	def.gl_mag_filter = def.gl_min_filter = GL_NEAREST;
	d3d.smaaPoint = D3D_FindSampler( &def );

	d3d.smaaArea = D3D_CreateStaticTexture( AREATEX_WIDTH, AREATEX_HEIGHT, DXGI_FORMAT_R8G8_UNORM, 2, areaTexBytes, d3d.smaaLinear, "SMAA area texture" );
	d3d.smaaSearch = D3D_CreateStaticTexture( SEARCHTEX_WIDTH, SEARCHTEX_HEIGHT, DXGI_FORMAT_R8_UNORM, 1, searchTexBytes, d3d.smaaPoint, "SMAA search texture" );
	d3d.smaaReady = qtrue;
}


// a copy of the main depth target that the soft (depth-faded) surfaces read
static void D3D_CreateDepthCopy( void )
{
	const d3dTarget_t *depth = &d3d.targets[ TGT_DEPTH ];
	d3dTarget_t *t = &d3d.targets[ TGT_DEPTH_COPY ];
	D3D12_HEAP_PROPERTIES hp;
	D3D12_RESOURCE_DESC rd;
	D3D12_SHADER_RESOURCE_VIEW_DESC srv;

	Com_Memset( t, 0, sizeof( *t ) );
	Com_Memset( &hp, 0, sizeof( hp ) );
	hp.Type = D3D12_HEAP_TYPE_DEFAULT;
	Com_Memset( &rd, 0, sizeof( rd ) );
	rd.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
	rd.Width = depth->width;
	rd.Height = depth->height;
	rd.DepthOrArraySize = 1;
	rd.MipLevels = 1;
	rd.Format = D3D_DEPTH_TYPELESS;
	rd.SampleDesc.Count = depth->samples;
	rd.Flags = D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL;	// multisampled resources need it

	t->state = D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE;
	D3D_Check( ID3D12Device_CreateCommittedResource( d3d.device, &hp, D3D12_HEAP_FLAG_NONE, &rd, t->state,
		NULL, &IID_ID3D12Resource, (void **)&t->res ), "depth copy" );
	t->format = D3D_DEPTH_TYPELESS;
	t->width = depth->width;
	t->height = depth->height;
	t->samples = depth->samples;
	t->rtv = -1;

	t->tex = D3D_AllocTexture();
	t->tex->width = t->width;
	t->tex->height = t->height;
	t->tex->mips = 1;
	Com_Memset( &srv, 0, sizeof( srv ) );
	srv.Format = DXGI_FORMAT_R24_UNORM_X8_TYPELESS;
	srv.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
	if ( t->samples > 1 ) {
		srv.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2DMS;
	} else {
		srv.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
		srv.Texture2D.MipLevels = 1;
	}
	ID3D12Device_CreateShaderResourceView( d3d.device, t->res, &srv,
		D3D_CpuHandle( d3d.srvHeap, d3d.srvStep, (int)( t->tex - d3d.textures ) ) );
}


static void D3D_DestroyTargets( void )
{
	int i;

	for ( i = 0; i < TGT_COUNT; i++ ) {
		d3dTarget_t *t = &d3d.targets[i];
		if ( t->tex ) {
			t->tex->inUse = qfalse;
		}
		D3D_Release( &t->res );
		Com_Memset( t, 0, sizeof( *t ) );
	}
	d3d.numRtvs = D3D_SWAPCHAIN_BUFFERS;
	d3d.numDsvs = 0;
	vk.screenMap.color_descriptor = VK_NULL_HANDLE;
	vk.capture.image = VK_NULL_HANDLE;
}


// Direct3D 12 requires 4 and 8 samples for these formats, not 2, so each count is asked for
static qboolean D3D_SamplesSupported( UINT samples )
{
	D3D12_FEATURE_DATA_MULTISAMPLE_QUALITY_LEVELS q;
	const DXGI_FORMAT formats[2] = { d3d.colorFormat, D3D_DEPTH_FORMAT };
	int i;

	if ( samples <= 1 ) {
		return qtrue;
	}
	for ( i = 0; i < 2; i++ ) {
		Com_Memset( &q, 0, sizeof( q ) );
		q.Format = formats[i];
		q.SampleCount = samples;
		if ( FAILED( ID3D12Device_CheckFeatureSupport( d3d.device, D3D12_FEATURE_MULTISAMPLE_QUALITY_LEVELS, &q, sizeof( q ) ) ) || q.NumQualityLevels == 0 ) {
			return qfalse;
		}
	}
	return qtrue;
}


// the attachments of vk_create_attachments
static void D3D_CreateTargets( void )
{
	Vk_Sampler_Def blit, linear;
	UINT width, height;
	int i;

	D3D_DestroyTargets();

	d3d.colorFormat = D3D_COLOR_FORMAT;
	d3d.samples = 1;
	d3d.screenmapSamples = 1;

	if ( !vk.fboActive ) {
		D3D_CreateTarget( &d3d.targets[ TGT_DEPTH ], glConfig.vidWidth, glConfig.vidHeight, D3D_DEPTH_FORMAT, 1, NULL, "depth target" );
		D3D_CreateDepthCopy();
		return;
	}

	if ( r_hdr->integer == 1 ) {
		d3d.colorFormat = DXGI_FORMAT_R16G16B16A16_UNORM;
	}

	if ( vk.msaaActive ) {
		d3d.samples = MIN( MAX( log2pad( r_ext_multisample->integer, 1 ), 2 ), 16 );
		while ( d3d.samples > 1 && !D3D_SamplesSupported( d3d.samples ) ) {
			d3d.samples >>= 1;
		}
		if ( d3d.samples < 2 ) {
			d3d.samples = 1;
			vk.msaaActive = qfalse;
		} else {
			ri.Printf( PRINT_ALL, "...using %ix MSAA\n", d3d.samples );
		}
	}
	d3d.screenmapSamples = 4;
	while ( d3d.screenmapSamples > 1 && !D3D_SamplesSupported( d3d.screenmapSamples ) ) {
		d3d.screenmapSamples >>= 1;
	}

	Com_Memset( &blit, 0, sizeof( blit ) );
	blit.gl_mag_filter = blit.gl_min_filter = vk.blitFilter;
	blit.address_mode = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
	blit.max_lod_1_0 = qtrue;
	blit.noAnisotropy = qtrue;
	Com_Memset( &linear, 0, sizeof( linear ) );
	linear.gl_mag_filter = linear.gl_min_filter = GL_LINEAR;
	linear.address_mode = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
	linear.noAnisotropy = qtrue;

	if ( r_bloom->integer ) {
		width = gls.captureWidth;
		height = gls.captureHeight;
		D3D_CreateTarget( &d3d.targets[ TGT_BLOOM ], width, height, D3D_COLOR_FORMAT, 1, &linear, "bloom target" );
		for ( i = 1; i < 1 + VK_NUM_BLOOM_PASSES * 2; i += 2 ) {
			width /= 2;
			height /= 2;
			D3D_CreateTarget( &d3d.targets[ TGT_BLOOM + i ], width, height, D3D_COLOR_FORMAT, 1, &linear, "bloom target" );
			D3D_CreateTarget( &d3d.targets[ TGT_BLOOM + i + 1 ], width, height, D3D_COLOR_FORMAT, 1, &linear, "bloom target" );
		}
	}

	D3D_CreateTarget( &d3d.targets[ TGT_COLOR ], glConfig.vidWidth, glConfig.vidHeight, d3d.colorFormat, 1, &blit, "color target" );
	if ( d3d.screenmapSamples > 1 ) {
		D3D_CreateTarget( &d3d.targets[ TGT_SCREENMAP_MSAA ], vk.screenMapWidth, vk.screenMapHeight, d3d.colorFormat, d3d.screenmapSamples, NULL, "screenmap target" );
	}
	D3D_CreateTarget( &d3d.targets[ TGT_SCREENMAP ], vk.screenMapWidth, vk.screenMapHeight, d3d.colorFormat, 1, &linear, "screenmap target" );
	D3D_CreateTarget( &d3d.targets[ TGT_SCREENMAP_DEPTH ], vk.screenMapWidth, vk.screenMapHeight, D3D_DEPTH_FORMAT, d3d.screenmapSamples, NULL, "screenmap depth" );
	if ( vk.msaaActive ) {
		D3D_CreateTarget( &d3d.targets[ TGT_MSAA ], glConfig.vidWidth, glConfig.vidHeight, d3d.colorFormat, d3d.samples, NULL, "msaa target" );
	}
	if ( r_ext_supersample->integer ) {
		D3D_CreateTarget( &d3d.targets[ TGT_CAPTURE ], gls.captureWidth, gls.captureHeight, D3D_COLOR_FORMAT, 1, NULL, "capture target" );
		vk.capture.image = (VkImage)&d3d.targets[ TGT_CAPTURE ];
	}
	D3D_CreateTarget( &d3d.targets[ TGT_DEPTH ], glConfig.vidWidth, glConfig.vidHeight, D3D_DEPTH_FORMAT, d3d.samples, NULL, "depth target" );
	D3D_CreateDepthCopy();

	d3d.smaaActive = ( r_smaa->integer > 0 && d3d.smaaReady ) ? qtrue : qfalse;
	if ( d3d.smaaActive ) {
		D3D_CreateTarget( &d3d.targets[ TGT_SMAA_EDGES ], glConfig.vidWidth, glConfig.vidHeight, DXGI_FORMAT_R8G8_UNORM, 1, &linear, "SMAA edges" );
		D3D_CreateTarget( &d3d.targets[ TGT_SMAA_WEIGHTS ], glConfig.vidWidth, glConfig.vidHeight, DXGI_FORMAT_R8G8B8A8_UNORM, 1, &linear, "SMAA weights" );
		D3D_CreateTarget( &d3d.targets[ TGT_SMAA_OUT ], glConfig.vidWidth, glConfig.vidHeight, d3d.colorFormat, 1, &blit, "SMAA output" );
	}

	vk.screenMap.color_descriptor = (VkDescriptorSet)d3d.targets[ TGT_SCREENMAP ].tex;
}


static void D3D_Transition( d3dTarget_t *t, D3D12_RESOURCE_STATES to )
{
	if ( t->state != to ) {
		D3D_Barrier( d3d.list, t->res, t->state, to );
		t->state = to;
	}
}


// target NULL is the back buffer; a resolve target receives target's samples when the pass ends
static void D3D_BeginPass( d3dTarget_t *target, d3dTarget_t *resolve, d3dTarget_t *depth, qboolean clear )
{
	static const float black[4] = { 0.0f, 0.0f, 0.0f, 1.0f };

	if ( target ) {
		D3D_Transition( target, D3D12_RESOURCE_STATE_RENDER_TARGET );
		d3d.passRtv = D3D_CpuHandle( d3d.rtvHeap, d3d.rtvStep, target->rtv );
	} else {
		d3d.passRtv = D3D_BackbufferRTV();
	}
	d3d.passDepth = depth ? qtrue : qfalse;
	if ( depth ) {
		d3d.passDsv = D3D_CpuHandle( d3d.dsvHeap, d3d.dsvStep, depth->rtv );
	}
	ID3D12GraphicsCommandList_OMSetRenderTargets( d3d.list, 1, &d3d.passRtv, FALSE, depth ? &d3d.passDsv : NULL );

	if ( clear ) {
		ID3D12GraphicsCommandList_ClearRenderTargetView( d3d.list, d3d.passRtv, black, 0, NULL );
		if ( depth ) {
			ID3D12GraphicsCommandList_ClearDepthStencilView( d3d.list, d3d.passDsv, D3D12_CLEAR_FLAG_DEPTH | D3D12_CLEAR_FLAG_STENCIL, 0.0f, 0, 0, NULL );
			vk_world.dirty_depth_attachment = 0;
		}
	}

	if ( depth && clear ) {
		d3d.depthCopied = qfalse;
	}
	d3d.passTarget = target;
	d3d.passResolve = resolve;
	d3d.inPass = qtrue;
	d3d.lastPipeline = NULL;
	d3d.lastTopology = D3D_PRIMITIVE_TOPOLOGY_UNDEFINED;
	vk.cmd->last_pipeline = VK_NULL_HANDLE;
	vk.cmd->depth_range = DEPTH_RANGE_COUNT;
}


static void D3D_EndPass( void )
{
	d3dTarget_t *target = d3d.passTarget, *resolve = d3d.passResolve;

	if ( !d3d.inPass ) {
		return;
	}
	d3d.inPass = qfalse;
	d3d.passTarget = d3d.passResolve = NULL;

	if ( resolve ) {
		D3D_Transition( target, D3D12_RESOURCE_STATE_RESOLVE_SOURCE );
		D3D_Transition( resolve, D3D12_RESOURCE_STATE_RESOLVE_DEST );
		ID3D12GraphicsCommandList_ResolveSubresource( d3d.list, resolve->res, 0, target->res, 0, target->format );
		D3D_Transition( resolve, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE );
	} else if ( target && target->tex ) {
		D3D_Transition( target, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE );
	}
}


static void D3D_BeginMainPass( qboolean clear, renderPass_t index )
{
	vk.renderPassIndex = index;
	vk.renderWidth = glConfig.vidWidth;
	vk.renderHeight = glConfig.vidHeight;
	vk.renderScaleX = vk.renderScaleY = 1.0f;

	if ( !vk.fboActive ) {
		D3D_BeginPass( NULL, NULL, &d3d.targets[ TGT_DEPTH ], clear );
	} else if ( vk.msaaActive ) {
		D3D_BeginPass( &d3d.targets[ TGT_MSAA ], &d3d.targets[ TGT_COLOR ], &d3d.targets[ TGT_DEPTH ], clear );
	} else {
		D3D_BeginPass( &d3d.targets[ TGT_COLOR ], NULL, &d3d.targets[ TGT_DEPTH ], clear );
	}
}


static void D3D_BeginScreenmapPass( void )
{
	vk.renderPassIndex = RENDER_PASS_SCREENMAP;
	vk.renderWidth = vk.screenMapWidth;
	vk.renderHeight = vk.screenMapHeight;
	vk.renderScaleX = (float)vk.renderWidth / (float)glConfig.vidWidth;
	vk.renderScaleY = (float)vk.renderHeight / (float)glConfig.vidHeight;

	if ( d3d.screenmapSamples > 1 ) {
		D3D_BeginPass( &d3d.targets[ TGT_SCREENMAP_MSAA ], &d3d.targets[ TGT_SCREENMAP ], &d3d.targets[ TGT_SCREENMAP_DEPTH ], qtrue );
	} else {
		D3D_BeginPass( &d3d.targets[ TGT_SCREENMAP ], NULL, &d3d.targets[ TGT_SCREENMAP_DEPTH ], qtrue );
	}
}


// a full-screen strip with up to four source targets, as the Vulkan post-process passes draw it
static void D3D_DrawQuad( ID3D12PipelineState *pso, d3dTarget_t *const *src, int count, int x, int y, UINT width, UINT height )
{
	D3D12_VIEWPORT vp;
	D3D12_RECT rect;
	int i;

	vp.TopLeftX = (float)x;
	vp.TopLeftY = (float)y;
	vp.Width = (float)width;
	vp.Height = (float)height;
	vp.MinDepth = 0.0f;
	vp.MaxDepth = 1.0f;
	rect.left = x;
	rect.top = y;
	rect.right = x + width;
	rect.bottom = y + height;
	ID3D12GraphicsCommandList_RSSetViewports( d3d.list, 1, &vp );
	ID3D12GraphicsCommandList_RSSetScissorRects( d3d.list, 1, &rect );
	ID3D12GraphicsCommandList_SetPipelineState( d3d.list, pso );
	ID3D12GraphicsCommandList_IASetPrimitiveTopology( d3d.list, D3D_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP );
	for ( i = 0; i < count; i++ ) {
		D3D_BindTexture( i, src[i]->tex );
	}
	ID3D12GraphicsCommandList_DrawInstanced( d3d.list, 4, 1, 0, 0 );

	d3d.lastPipeline = pso;
	d3d.lastTopology = D3D_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP;
	vk.cmd->depth_range = DEPTH_RANGE_COUNT;
}


// SMAA samples with s0 linear and s1 point whatever textures are bound
static void D3D_SmaaPass( d3dTarget_t *target, int post, const d3dTexture_t *t0, const d3dTexture_t *t1, const d3dTexture_t *t2 )
{
	const d3dTexture_t *src[3] = { t0, t1, t2 };
	D3D12_VIEWPORT vp;
	D3D12_RECT rect;
	int i;

	D3D_BeginPass( target, NULL, NULL, qtrue );
	vp.TopLeftX = vp.TopLeftY = 0.0f;
	vp.Width = (float)target->width;
	vp.Height = (float)target->height;
	vp.MinDepth = 0.0f;
	vp.MaxDepth = 1.0f;
	rect.left = rect.top = 0;
	rect.right = target->width;
	rect.bottom = target->height;
	ID3D12GraphicsCommandList_RSSetViewports( d3d.list, 1, &vp );
	ID3D12GraphicsCommandList_RSSetScissorRects( d3d.list, 1, &rect );
	ID3D12GraphicsCommandList_SetPipelineState( d3d.list, d3d.post[ post ] );
	ID3D12GraphicsCommandList_IASetPrimitiveTopology( d3d.list, D3D_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP );
	for ( i = 0; i < 3; i++ ) {
		if ( src[i] ) {
			D3D_BindTexture( i, src[i] );
		}
	}
	ID3D12GraphicsCommandList_SetGraphicsRootDescriptorTable( d3d.list, ROOT_SAMPLER0 + 0, D3D_GpuHandle( d3d.samplerHeap, d3d.samplerStep, d3d.smaaLinear ) );
	ID3D12GraphicsCommandList_SetGraphicsRootDescriptorTable( d3d.list, ROOT_SAMPLER0 + 1, D3D_GpuHandle( d3d.samplerHeap, d3d.samplerStep, d3d.smaaPoint ) );
	ID3D12GraphicsCommandList_DrawInstanced( d3d.list, 4, 1, 0, 0 );
	D3D_EndPass();

	d3d.lastPipeline = d3d.post[ post ];
	d3d.lastTopology = D3D_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP;
	vk.cmd->depth_range = DEPTH_RANGE_COUNT;
}


static void D3D_PostPass( d3dTarget_t *target, int post, d3dTarget_t *src )
{
	D3D_BeginPass( target, NULL, NULL, qfalse );
	D3D_DrawQuad( d3d.post[ post ], &src, 1, 0, 0, target->width, target->height );
	D3D_EndPass();
}


// the textures the front end has bound, after a post-process pass replaced them
static void D3D_RestoreTextures( void )
{
	const d3dTexture_t *tex;
	int i;

	for ( i = 0; i < 4; i++ ) {
		tex = (const d3dTexture_t *)vk.cmd->descriptor_set.current[ VK_DESC_TEXTURE0 + i ];
		if ( !tex && tr.whiteImage ) {
			tex = (const d3dTexture_t *)tr.whiteImage->descriptor;
		}
		if ( tex ) {
			D3D_BindTexture( i, tex );
		}
	}
}


static void D3D_ScissorRect( D3D12_RECT *rect )
{
	VkRect2D r;

	vk_get_scissor_rect( &r );
	rect->left = r.offset.x;
	rect->top = r.offset.y;
	rect->right = r.offset.x + r.extent.width;
	rect->bottom = r.offset.y + r.extent.height;
}


void vk_clear_color( const vec4_t color )
{
	D3D12_RECT rect;

	if ( !vk.active || !d3d.inPass ) {
		return;
	}
	D3D_ScissorRect( &rect );
	ID3D12GraphicsCommandList_ClearRenderTargetView( d3d.list, d3d.passRtv, color, 1, &rect );
}


void vk_clear_depth( qboolean clear_stencil )
{
	D3D12_CLEAR_FLAGS flags = D3D12_CLEAR_FLAG_DEPTH;
	D3D12_RECT rect;

	if ( !vk.active || !d3d.inPass || !d3d.passDepth || vk_world.dirty_depth_attachment == 0 ) {
		return;
	}
	if ( clear_stencil && glConfig.stencilBits > 0 ) {
		flags |= D3D12_CLEAR_FLAG_STENCIL;
	}
	D3D_ScissorRect( &rect );
	ID3D12GraphicsCommandList_ClearDepthStencilView( d3d.list, d3d.passDsv, flags, 0.0f, 0, 1, &rect );
	d3d.depthCopied = qfalse;
}


/*
=====================================================================

Frames

=====================================================================
*/

static void D3D_DefaultBindings( void )
{
	ID3D12DescriptorHeap *heaps[2];
	const d3dTexture_t *white;
	int i;

	heaps[0] = d3d.srvHeap;
	heaps[1] = d3d.samplerHeap;
	ID3D12GraphicsCommandList_SetDescriptorHeaps( d3d.list, 2, heaps );
	ID3D12GraphicsCommandList_SetGraphicsRootSignature( d3d.list, d3d.rootSignature );
	ID3D12GraphicsCommandList_SetGraphicsRootConstantBufferView( d3d.list, ROOT_UNIFORM, D3D_Buffer( vk.cmd->vertex_buffer )->va );
	ID3D12GraphicsCommandList_OMSetStencilRef( d3d.list, 0 );

	white = tr.whiteImage ? (const d3dTexture_t *)tr.whiteImage->descriptor : NULL;
	if ( white ) {
		for ( i = 0; i < 4; i++ ) {
			D3D_BindTexture( i, white );
		}
	}

	d3d.lastPipeline = NULL;
	d3d.lastTopology = D3D_PRIMITIVE_TOPOLOGY_UNDEFINED;
}


static void D3D_ResizeGeometryBuffers( void )
{
	vk_wait_idle();
	D3D_ReleaseGeometryBuffers();
	D3D_CreateGeometryBuffers( vk.geometry_buffer_size_new );
	vk.geometry_buffer_size_new = 0;
	ri.Printf( PRINT_DEVELOPER, "...geometry buffer resized to %iK\n", (int)( vk.geometry_buffer_size / 1024 ) );
}


void vk_begin_frame( void )
{
	int i;

	if ( vk.frame_count++ ) {
		return;
	}

	D3D_WarmPipelines();

	vk.cmd = &vk.tess[ vk.cmd_index ];
	if ( d3d.latencyWait ) {
		WaitForSingleObjectEx( d3d.latencyWait, 1000, TRUE );
	}
	if ( vk.cmd->waitForFence ) {
		vk.cmd->waitForFence = qfalse;
		D3D_WaitFence( d3d.frameFence[ vk.cmd_index ] );
	}

	D3D_Check( ID3D12CommandAllocator_Reset( d3d.allocator[ vk.cmd_index ] ), "CommandAllocator Reset" );
	D3D_Check( ID3D12GraphicsCommandList_Reset( d3d.list, d3d.allocator[ vk.cmd_index ], NULL ), "CommandList Reset" );

	d3d.backIndex = IDXGISwapChain3_GetCurrentBackBufferIndex( d3d.swapchain );
	D3D_Barrier( d3d.list, d3d.backbuffer[ d3d.backIndex ], D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_RENDER_TARGET );
	// a dropped frame must not leave the tracked states behind
	for ( i = 0; i < TGT_COUNT; i++ ) {
		d3d.targets[i].frameState = d3d.targets[i].state;
	}
	d3d.storageFrameState = d3d.storageState;

	vk.storage.buffer_ptr = d3d.storageRead[ vk.cmd_index ].ptr;
	D3D_StorageState( D3D12_RESOURCE_STATE_COPY_DEST );
	ID3D12GraphicsCommandList_CopyBufferRegion( d3d.list, d3d.storage.res, 0, d3d.storageZero.res, 0, d3d.storage.size );
	D3D_StorageState( D3D12_RESOURCE_STATE_UNORDERED_ACCESS );

	if ( vk.cmd->vertex_buffer_offset > vk.stats.vertex_buffer_max ) {
		vk.stats.vertex_buffer_max = vk.cmd->vertex_buffer_offset;
	}
	if ( vk.stats.push_size > vk.stats.push_size_max ) {
		vk.stats.push_size_max = vk.stats.push_size;
	}

	vk.cmd->last_pipeline = VK_NULL_HANDLE;
	vk.cmd->uniform_read_offset = 0;
	vk.cmd->vertex_buffer_offset = 0;
	Com_Memset( vk.cmd->buf_offset, 0, sizeof( vk.cmd->buf_offset ) );
	Com_Memset( vk.cmd->vbo_offset, 0, sizeof( vk.cmd->vbo_offset ) );
	vk.cmd->curr_index_buffer = VK_NULL_HANDLE;
	vk.cmd->curr_index_offset = 0;
	vk.cmd->num_indexes = 0;
	Com_Memset( &vk.cmd->descriptor_set, 0, sizeof( vk.cmd->descriptor_set ) );
	vk.cmd->descriptor_set.start = ~0U;
	Com_Memset( &vk.cmd->scissor_rect, 0, sizeof( vk.cmd->scissor_rect ) );
	vk.stats.push_size = 0;

	backEnd.screenMapDone = qfalse;

	D3D_DefaultBindings();

	if ( vk.fboActive && vk_find_screenmap_drawsurfs() ) {
		D3D_BeginScreenmapPass();
	} else {
		D3D_BeginMainPass( qtrue, RENDER_PASS_MAIN );
	}
}


void vk_end_frame( void )
{
	ID3D12CommandList *lists[1];
	d3dTarget_t *src;
	int i, x0, y0;

	if ( vk.frame_count == 0 ) {
		return;
	}
	vk.frame_count = 0;

	if ( vk.geometry_buffer_size_new ) {
		// the frame overflowed: drop it and grow the buffers, as the Vulkan back end does
		d3d.inPass = qfalse;
		ID3D12GraphicsCommandList_Close( d3d.list );
		for ( i = 0; i < TGT_COUNT; i++ ) {
			d3d.targets[i].state = d3d.targets[i].frameState;
		}
		d3d.storageState = d3d.storageFrameState;
		D3D_ResizeGeometryBuffers();
		d3d.frameSubmitted = qfalse;
		return;
	}

	if ( vk.fboActive ) {
		vk.cmd->last_pipeline = VK_NULL_HANDLE;
		if ( r_bloom->integer ) {
			vk_bloom();
		}
		D3D_EndPass();

		src = &d3d.targets[ TGT_COLOR ];
		if ( d3d.smaaActive && d3d.post[ POST_SMAA_BLEND ] ) {
			D3D_SmaaPass( &d3d.targets[ TGT_SMAA_EDGES ], POST_SMAA_EDGES, src->tex, NULL, NULL );
			D3D_SmaaPass( &d3d.targets[ TGT_SMAA_WEIGHTS ], POST_SMAA_WEIGHTS, d3d.targets[ TGT_SMAA_EDGES ].tex, d3d.smaaArea, d3d.smaaSearch );
			D3D_SmaaPass( &d3d.targets[ TGT_SMAA_OUT ], POST_SMAA_BLEND, src->tex, d3d.targets[ TGT_SMAA_WEIGHTS ].tex, NULL );
			src = &d3d.targets[ TGT_SMAA_OUT ];
		}
		if ( backEnd.screenshotMask && d3d.targets[ TGT_CAPTURE ].res ) {
			D3D_PostPass( &d3d.targets[ TGT_CAPTURE ], POST_CAPTURE, src );
		}

		if ( !ri.CL_IsMinimized() ) {
			vk.renderWidth = gls.windowWidth;
			vk.renderHeight = gls.windowHeight;
			vk.renderScaleX = vk.renderScaleY = 1.0f;
			// the render-scale borders, scaled to a window resized since start-up
			x0 = vk.blitX0 * (int)d3d.width / gls.windowWidth;
			y0 = vk.blitY0 * (int)d3d.height / gls.windowHeight;
			D3D_BeginPass( NULL, NULL, NULL, vk.windowAdjusted || x0 || y0 || d3d.width != (UINT)gls.windowWidth || d3d.height != (UINT)gls.windowHeight );
			D3D_DrawQuad( d3d.post[ POST_GAMMA ], &src, 1, x0, y0, d3d.width - x0 * 2, d3d.height - y0 * 2 );
		}
	}
	D3D_EndPass();

	D3D_StorageState( D3D12_RESOURCE_STATE_COPY_SOURCE );
	ID3D12GraphicsCommandList_CopyBufferRegion( d3d.list, d3d.storageRead[ vk.cmd_index ].res, 0, d3d.storage.res, 0, d3d.storage.size );

	D3D_Barrier( d3d.list, d3d.backbuffer[ d3d.backIndex ], D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_PRESENT );
	D3D_Check( ID3D12GraphicsCommandList_Close( d3d.list ), "CommandList Close" );

	lists[0] = (ID3D12CommandList *)d3d.list;
	ID3D12CommandQueue_ExecuteCommandLists( d3d.queue, 1, lists );
	d3d.frameFence[ vk.cmd_index ] = D3D_Signal();
	vk.cmd->waitForFence = qtrue;
	d3d.frameSubmitted = qtrue;
}


// DXGI never reports a flip-model swap chain out of date, so a changed window is found here.
// With r_fbo the buffers follow the window and the gamma pass scales the scene into it; without,
// the back buffer is the scene and DXGI stretches it.
static void D3D_ResizeSwapchain( void )
{
	RECT rc;
	UINT width, height;
	int i;

	if ( !GetClientRect( (HWND)ri.D3D_GetWindow(), &rc ) ) {
		return;
	}
	width = rc.right - rc.left;
	height = rc.bottom - rc.top;
	if ( width == 0 || height == 0 || ( width == d3d.width && height == d3d.height ) ) {
		return;
	}
	if ( width > 16384 || height > 16384 ) {
		return;
	}

	ri.Printf( PRINT_WARNING, "%s(): resizing swap chain to %ux%u\n", __func__, width, height );
	vk_wait_idle();
	for ( i = 0; i < D3D_SWAPCHAIN_BUFFERS; i++ ) {
		D3D_Release( &d3d.backbuffer[i] );
	}
	D3D_Check( IDXGISwapChain3_ResizeBuffers( d3d.swapchain, D3D_SWAPCHAIN_BUFFERS, width, height, D3D_COLOR_FORMAT, d3d.swapFlags ), "ResizeBuffers" );
	for ( i = 0; i < D3D_SWAPCHAIN_BUFFERS; i++ ) {
		D3D_Check( IDXGISwapChain3_GetBuffer( d3d.swapchain, i, &IID_ID3D12Resource, (void **)&d3d.backbuffer[i] ), "GetBuffer" );
		ID3D12Device_CreateRenderTargetView( d3d.device, d3d.backbuffer[i], NULL, D3D_CpuHandle( d3d.rtvHeap, d3d.rtvStep, i ) );
	}
	d3d.width = width;
	d3d.height = height;
}


static void D3D_PrintDebugMessages( void )
{
	static union { D3D12_MESSAGE m; char bytes[2048]; } msg;
	UINT64 i, count;
	SIZE_T len;

	if ( !d3d.infoQueue ) {
		return;
	}
	count = ID3D12InfoQueue_GetNumStoredMessages( d3d.infoQueue );
	for ( i = 0; i < count; i++ ) {
		len = 0;
		if ( FAILED( ID3D12InfoQueue_GetMessage( d3d.infoQueue, i, NULL, &len ) ) || len > sizeof( msg ) ) {
			continue;
		}
		if ( SUCCEEDED( ID3D12InfoQueue_GetMessage( d3d.infoQueue, i, &msg.m, &len ) ) && msg.m.pDescription ) {
			ri.Printf( msg.m.Severity <= D3D12_MESSAGE_SEVERITY_ERROR ? PRINT_WARNING : PRINT_ALL, "D3D12 debug: %.*s\n",
				(int)MIN( msg.m.DescriptionByteLength, 1024 ), msg.m.pDescription );
		}
	}
	ID3D12InfoQueue_ClearStoredMessages( d3d.infoQueue );
}


void vk_present_frame( void )
{
	HRESULT hr;
	int interval;

	if ( !d3d.frameSubmitted ) {
		return;
	}
	d3d.frameSubmitted = qfalse;
	D3D_PrintDebugMessages();

	interval = ri.Cvar_VariableIntegerValue( "r_swapInterval" );
	interval = interval < 0 ? 0 : ( interval > 4 ? 4 : interval );
	hr = IDXGISwapChain3_Present( d3d.swapchain, interval, ( interval == 0 && d3d.tearing ) ? DXGI_PRESENT_ALLOW_TEARING : 0 );
	if ( hr == DXGI_ERROR_DEVICE_REMOVED || hr == DXGI_ERROR_DEVICE_RESET ) {
		ri.Error( ERR_FATAL, "Direct3D 12: device lost (0x%08lx)", (unsigned long)ID3D12Device_GetDeviceRemovedReason( d3d.device ) );
	}

	vk.cmd_index = ( vk.cmd_index + 1 ) % NUM_COMMAND_BUFFERS;
	vk.cmd = &vk.tess[ vk.cmd_index ];

	if ( vk.fboActive && !ri.CL_IsMinimized() ) {
		D3D_ResizeSwapchain();
	}
}


void vk_end_render_pass( void )
{
	D3D_EndPass();
}


void vk_begin_main_render_pass( void )
{
	D3D_EndPass();
	D3D_BeginMainPass( qtrue, RENDER_PASS_MAIN );
}


qboolean vk_bloom( void )
{
	d3dTarget_t *src[ VK_NUM_BLOOM_PASSES ];
	ID3D12PipelineState *last;
	int i;

	if ( vk.renderPassIndex == RENDER_PASS_SCREENMAP ) {
		return qfalse;
	}
	if ( backEnd.doneBloom || !backEnd.doneSurfaces || !vk.fboActive || !d3d.post[ POST_BLOOM_BLEND ] ) {
		return qfalse;
	}

	last = (ID3D12PipelineState *)vk.cmd->last_pipeline;
	D3D_EndPass();

	D3D_PostPass( &d3d.targets[ TGT_BLOOM ], POST_BLOOM_EXTRACT, &d3d.targets[ TGT_COLOR ] );
	for ( i = 0; i < VK_NUM_BLOOM_PASSES * 2; i += 2 ) {
		D3D_PostPass( &d3d.targets[ TGT_BLOOM + i + 1 ], POST_BLUR + i, &d3d.targets[ TGT_BLOOM + i ] );
		D3D_PostPass( &d3d.targets[ TGT_BLOOM + i + 2 ], POST_BLUR + i + 1, &d3d.targets[ TGT_BLOOM + i + 1 ] );
	}

	// blend the blurred images into the scene
	D3D_BeginMainPass( qfalse, RENDER_PASS_POST_BLOOM );
	for ( i = 0; i < VK_NUM_BLOOM_PASSES; i++ ) {
		src[i] = &d3d.targets[ TGT_BLOOM + ( i + 1 ) * 2 ];
	}
	D3D_DrawQuad( d3d.post[ POST_BLOOM_BLEND ], src, VK_NUM_BLOOM_PASSES, 0, 0, glConfig.vidWidth, glConfig.vidHeight );

	if ( last ) {
		ID3D12GraphicsCommandList_SetPipelineState( d3d.list, last );
		d3d.lastPipeline = last;
		vk.cmd->last_pipeline = (VkPipeline)last;
		d3d.lastTopology = D3D_PRIMITIVE_TOPOLOGY_UNDEFINED;
		vk_update_mvp( NULL );
	}
	D3D_RestoreTextures();

	backEnd.doneBloom = qtrue;
	return qtrue;
}


void vk_read_pixels( byte *buffer, uint32_t width, uint32_t height )
{
	ID3D12GraphicsCommandList *list;
	D3D12_TEXTURE_COPY_LOCATION dst, src;
	D3D12_RESOURCE_STATES state;
	D3D12_RANGE range;
	d3dBuffer_t readback;
	ID3D12Resource *res;
	DXGI_FORMAT format;
	UINT srcWidth, srcHeight, bpp, pitch;
	const byte *data;
	byte *out;
	uint32_t x, y;

	vk_wait_idle();

	// as the Vulkan back end: the capture target, else the scene before the gamma pass, else the window
	if ( vk.fboActive ) {
		d3dTarget_t *t = &d3d.targets[ TGT_COLOR ];
		if ( d3d.targets[ TGT_CAPTURE ].res ) {
			t = &d3d.targets[ TGT_CAPTURE ];
		} else if ( d3d.smaaActive && d3d.post[ POST_SMAA_BLEND ] ) {
			t = &d3d.targets[ TGT_SMAA_OUT ];
		}
		res = t->res;
		state = t->state;
		format = t->format;
		srcWidth = t->width;
		srcHeight = t->height;
	} else {
		res = d3d.backbuffer[ d3d.backIndex ];
		state = D3D12_RESOURCE_STATE_PRESENT;
		format = D3D_COLOR_FORMAT;
		srcWidth = d3d.width;
		srcHeight = d3d.height;
	}
	bpp = ( format == DXGI_FORMAT_R16G16B16A16_UNORM ) ? 8 : 4;

	width = MIN( width, srcWidth );
	height = MIN( height, srcHeight );
	pitch = PAD( srcWidth * bpp, D3D12_TEXTURE_DATA_PITCH_ALIGNMENT );
	D3D_CreateBuffer( &readback, (UINT64)pitch * srcHeight, D3D12_HEAP_TYPE_READBACK, D3D12_RESOURCE_STATE_COPY_DEST, "readback buffer" );

	list = D3D_BeginUpload();
	D3D_Barrier( list, res, state, D3D12_RESOURCE_STATE_COPY_SOURCE );

	Com_Memset( &src, 0, sizeof( src ) );
	src.pResource = res;
	src.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
	Com_Memset( &dst, 0, sizeof( dst ) );
	dst.pResource = readback.res;
	dst.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
	dst.PlacedFootprint.Footprint.Format = format;
	dst.PlacedFootprint.Footprint.Width = srcWidth;
	dst.PlacedFootprint.Footprint.Height = srcHeight;
	dst.PlacedFootprint.Footprint.Depth = 1;
	dst.PlacedFootprint.Footprint.RowPitch = pitch;
	ID3D12GraphicsCommandList_CopyTextureRegion( list, &dst, 0, 0, 0, &src, NULL );

	D3D_Barrier( list, res, D3D12_RESOURCE_STATE_COPY_SOURCE, state );
	D3D_EndUpload();

	range.Begin = 0;
	range.End = (SIZE_T)pitch * srcHeight;
	if ( SUCCEEDED( ID3D12Resource_Map( readback.res, 0, &range, (void **)&data ) ) ) {
		// bottom-up RGB, as vk_read_pixels returns it; the high byte of a 16-bit channel
		const int hi = ( bpp == 8 ) ? 1 : 0;
		for ( y = 0; y < height; y++ ) {
			const byte *row = data + (size_t)y * pitch;
			out = buffer + (size_t)( height - 1 - y ) * width * 3;
			for ( x = 0; x < width; x++ ) {
				const byte *px = row + x * bpp;
				out[ x * 3 + 0 ] = px[ 0 * ( bpp / 4 ) + hi ];
				out[ x * 3 + 1 ] = px[ 1 * ( bpp / 4 ) + hi ];
				out[ x * 3 + 2 ] = px[ 2 * ( bpp / 4 ) + hi ];
			}
		}
		range.End = 0;
		ID3D12Resource_Unmap( readback.res, 0, &range );
	}

	ID3D12Resource_Release( readback.res );
}


/*
=====================================================================

Initialisation

=====================================================================
*/

static void D3D_LoadLibraries( void )
{
	d3d.d3d12dll = LoadLibraryA( "d3d12.dll" );
	d3d.dxgidll = LoadLibraryA( "dxgi.dll" );
	d3d.compilerdll = LoadLibraryA( "d3dcompiler_47.dll" );
	if ( !d3d.d3d12dll || !d3d.dxgidll || !d3d.compilerdll ) {
		ri.Error( ERR_FATAL, "Direct3D 12: d3d12.dll, dxgi.dll or d3dcompiler_47.dll is missing" );
	}

	d3d.createDevice = (PFN_D3D12_CREATE_DEVICE)(void *)GetProcAddress( d3d.d3d12dll, "D3D12CreateDevice" );
	d3d.serializeRootSignature = (PFN_D3D12_SERIALIZE_ROOT_SIGNATURE)(void *)GetProcAddress( d3d.d3d12dll, "D3D12SerializeRootSignature" );
	d3d.createFactory = (createFactory_t)(void *)GetProcAddress( d3d.dxgidll, "CreateDXGIFactory1" );
	d3d.compile = (pD3DCompile)(void *)GetProcAddress( d3d.compilerdll, "D3DCompile" );
	if ( !d3d.createDevice || !d3d.serializeRootSignature || !d3d.createFactory || !d3d.compile ) {
		ri.Error( ERR_FATAL, "Direct3D 12: an entry point is missing from the system libraries" );
	}
}


static void D3D_CreateDevice( void )
{
	IDXGIAdapter1 *adapter = NULL;
	IDXGIFactory6 *factory6;
	DXGI_ADAPTER_DESC1 desc;
	UINT i;

	D3D_Check( d3d.createFactory( &IID_IDXGIFactory4, (void **)&d3d.factory ), "CreateDXGIFactory1" );

	if ( r_d3dDebug->integer ) {
		PFN_D3D12_GET_DEBUG_INTERFACE getDebug = (PFN_D3D12_GET_DEBUG_INTERFACE)(void *)GetProcAddress( d3d.d3d12dll, "D3D12GetDebugInterface" );
		ID3D12Debug *debug;

		if ( getDebug && SUCCEEDED( getDebug( &IID_ID3D12Debug, (void **)&debug ) ) ) {
			ID3D12Debug_EnableDebugLayer( debug );
			ID3D12Debug_Release( debug );
			ri.Printf( PRINT_ALL, "Direct3D 12: debug layer on\n" );
		} else {
			ri.Printf( PRINT_WARNING, "Direct3D 12: no debug layer: install Windows' optional feature Graphics Tools\n" );
		}
	}

	if ( FAILED( IDXGIFactory4_QueryInterface( d3d.factory, &IID_IDXGIFactory6, (void **)&factory6 ) ) ) {
		factory6 = NULL;
	}

	// first hardware adapter that takes a feature level 11.0 device, the fastest first where Windows can say
	for ( i = 0; ; i++ ) {
		if ( factory6 ) {
			if ( IDXGIFactory6_EnumAdapterByGpuPreference( factory6, i, DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE, &IID_IDXGIAdapter1, (void **)&adapter ) == DXGI_ERROR_NOT_FOUND ) {
				break;
			}
		} else if ( IDXGIFactory4_EnumAdapters1( d3d.factory, i, &adapter ) == DXGI_ERROR_NOT_FOUND ) {
			break;
		}
		IDXGIAdapter1_GetDesc1( adapter, &desc );
		if ( !( desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE ) &&
			SUCCEEDED( d3d.createDevice( (IUnknown *)adapter, D3D_FEATURE_LEVEL_11_0, &IID_ID3D12Device, (void **)&d3d.device ) ) ) {
			break;
		}
		IDXGIAdapter1_Release( adapter );
		adapter = NULL;
	}
	if ( factory6 ) {
		IDXGIFactory6_Release( factory6 );
	}
	if ( !d3d.device ) {
		D3D_Check( d3d.createDevice( NULL, D3D_FEATURE_LEVEL_11_0, &IID_ID3D12Device, (void **)&d3d.device ), "D3D12CreateDevice" );
		Q_strncpyz( glConfig.renderer_string, "Direct3D 12 device", sizeof( glConfig.renderer_string ) );
	} else {
		WideCharToMultiByte( CP_UTF8, 0, desc.Description, -1, glConfig.renderer_string, sizeof( glConfig.renderer_string ), NULL, NULL );
		Com_sprintf( glConfig.vendor_string, sizeof( glConfig.vendor_string ), "PCI vendor 0x%04x", desc.VendorId );
		IDXGIAdapter1_Release( adapter );
	}
	Q_strncpyz( glConfig.version_string, "Direct3D 12, feature level 11.0", sizeof( glConfig.version_string ) );

	if ( r_d3dDebug->integer && FAILED( ID3D12Device_QueryInterface( d3d.device, &IID_ID3D12InfoQueue, (void **)&d3d.infoQueue ) ) ) {
		d3d.infoQueue = NULL;
	}
	glConfig.extensions_string[0] = '\0';
}


static void D3D_CreateQueueAndLists( void )
{
	D3D12_COMMAND_QUEUE_DESC qd;
	int i;

	Com_Memset( &qd, 0, sizeof( qd ) );
	qd.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
	D3D_Check( ID3D12Device_CreateCommandQueue( d3d.device, &qd, &IID_ID3D12CommandQueue, (void **)&d3d.queue ), "CreateCommandQueue" );

	for ( i = 0; i < NUM_COMMAND_BUFFERS; i++ ) {
		D3D_Check( ID3D12Device_CreateCommandAllocator( d3d.device, D3D12_COMMAND_LIST_TYPE_DIRECT,
			&IID_ID3D12CommandAllocator, (void **)&d3d.allocator[i] ), "CreateCommandAllocator" );
	}
	D3D_Check( ID3D12Device_CreateCommandList( d3d.device, 0, D3D12_COMMAND_LIST_TYPE_DIRECT, d3d.allocator[0], NULL,
		&IID_ID3D12GraphicsCommandList, (void **)&d3d.list ), "CreateCommandList" );
	ID3D12GraphicsCommandList_Close( d3d.list );

	D3D_Check( ID3D12Device_CreateCommandAllocator( d3d.device, D3D12_COMMAND_LIST_TYPE_DIRECT,
		&IID_ID3D12CommandAllocator, (void **)&d3d.uploadAllocator ), "CreateCommandAllocator" );
	D3D_Check( ID3D12Device_CreateCommandList( d3d.device, 0, D3D12_COMMAND_LIST_TYPE_DIRECT, d3d.uploadAllocator, NULL,
		&IID_ID3D12GraphicsCommandList, (void **)&d3d.uploadList ), "CreateCommandList" );
	ID3D12GraphicsCommandList_Close( d3d.uploadList );

	D3D_Check( ID3D12Device_CreateFence( d3d.device, 0, D3D12_FENCE_FLAG_NONE, &IID_ID3D12Fence, (void **)&d3d.fence ), "CreateFence" );
	d3d.fenceEvent = CreateEventA( NULL, FALSE, FALSE, NULL );
	if ( !d3d.fenceEvent ) {
		ri.Error( ERR_FATAL, "Direct3D 12: CreateEvent failed" );
	}
}


static ID3D12DescriptorHeap *D3D_CreateHeap( D3D12_DESCRIPTOR_HEAP_TYPE type, UINT count, qboolean shaderVisible, UINT *step )
{
	D3D12_DESCRIPTOR_HEAP_DESC hd;
	ID3D12DescriptorHeap *heap;

	Com_Memset( &hd, 0, sizeof( hd ) );
	hd.Type = type;
	hd.NumDescriptors = count;
	hd.Flags = shaderVisible ? D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE : D3D12_DESCRIPTOR_HEAP_FLAG_NONE;
	D3D_Check( ID3D12Device_CreateDescriptorHeap( d3d.device, &hd, &IID_ID3D12DescriptorHeap, (void **)&heap ), "CreateDescriptorHeap" );
	*step = ID3D12Device_GetDescriptorHandleIncrementSize( d3d.device, type );
	return heap;
}


static void D3D_CreateSwapchain( void )
{
	DXGI_SWAP_CHAIN_DESC1 sd;
	IDXGISwapChain1 *swapchain1;
	IDXGIFactory5 *factory5;
	HWND hwnd = (HWND)ri.D3D_GetWindow();
	BOOL tearing = FALSE;
	int i;

	if ( SUCCEEDED( IDXGIFactory4_QueryInterface( d3d.factory, &IID_IDXGIFactory5, (void **)&factory5 ) ) ) {
		if ( FAILED( IDXGIFactory5_CheckFeatureSupport( factory5, DXGI_FEATURE_PRESENT_ALLOW_TEARING, &tearing, sizeof( tearing ) ) ) ) {
			tearing = FALSE;
		}
		IDXGIFactory5_Release( factory5 );
	}
	d3d.tearing = tearing ? qtrue : qfalse;
	d3d.swapFlags = DXGI_SWAP_CHAIN_FLAG_FRAME_LATENCY_WAITABLE_OBJECT;
	if ( d3d.tearing ) {
		d3d.swapFlags |= DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING;
	}

	d3d.width = gls.windowWidth;
	d3d.height = gls.windowHeight;

	Com_Memset( &sd, 0, sizeof( sd ) );
	sd.Width = d3d.width;
	sd.Height = d3d.height;
	sd.Format = D3D_COLOR_FORMAT;
	sd.SampleDesc.Count = 1;
	sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
	sd.BufferCount = D3D_SWAPCHAIN_BUFFERS;
	sd.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
	sd.Flags = d3d.swapFlags;

	D3D_Check( IDXGIFactory4_CreateSwapChainForHwnd( d3d.factory, (IUnknown *)d3d.queue, hwnd, &sd, NULL, NULL, &swapchain1 ), "CreateSwapChainForHwnd" );
	D3D_Check( IDXGISwapChain1_QueryInterface( swapchain1, &IID_IDXGISwapChain3, (void **)&d3d.swapchain ), "IDXGISwapChain3" );
	IDXGISwapChain1_Release( swapchain1 );
	// one queued frame: input reaches the screen a frame sooner
	IDXGISwapChain3_SetMaximumFrameLatency( d3d.swapchain, 1 );
	d3d.latencyWait = IDXGISwapChain3_GetFrameLatencyWaitableObject( d3d.swapchain );
	ri.Printf( PRINT_ALL, "Direct3D 12: one queued frame, tearing %s\n", d3d.tearing ? "allowed when r_swapInterval is 0" : "not supported" );
	// the window code owns fullscreen and Alt+Enter
	IDXGIFactory4_MakeWindowAssociation( d3d.factory, hwnd, DXGI_MWA_NO_ALT_ENTER | DXGI_MWA_NO_WINDOW_CHANGES );

	d3d.rtvHeap = D3D_CreateHeap( D3D12_DESCRIPTOR_HEAP_TYPE_RTV, D3D_SWAPCHAIN_BUFFERS + TGT_COUNT, qfalse, &d3d.rtvStep );
	d3d.dsvHeap = D3D_CreateHeap( D3D12_DESCRIPTOR_HEAP_TYPE_DSV, TGT_COUNT, qfalse, &d3d.dsvStep );
	for ( i = 0; i < D3D_SWAPCHAIN_BUFFERS; i++ ) {
		D3D_Check( IDXGISwapChain3_GetBuffer( d3d.swapchain, i, &IID_ID3D12Resource, (void **)&d3d.backbuffer[i] ), "GetBuffer" );
		ID3D12Device_CreateRenderTargetView( d3d.device, d3d.backbuffer[i], NULL, D3D_CpuHandle( d3d.rtvHeap, d3d.rtvStep, i ) );
	}
	d3d.numRtvs = D3D_SWAPCHAIN_BUFFERS;
}


static void D3D_CreateRootSignature( void )
{
	D3D12_DESCRIPTOR_RANGE ranges[9];
	D3D12_ROOT_PARAMETER params[ ROOT_COUNT ];
	D3D12_ROOT_SIGNATURE_DESC rs;
	ID3DBlob *blob = NULL, *errors = NULL;
	HRESULT hr;
	int i;

	Com_Memset( params, 0, sizeof( params ) );
	Com_Memset( ranges, 0, sizeof( ranges ) );

	params[ ROOT_MVP ].ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
	params[ ROOT_MVP ].Constants.ShaderRegister = 0;
	params[ ROOT_MVP ].Constants.Num32BitValues = 16;
	params[ ROOT_MVP ].ShaderVisibility = D3D12_SHADER_VISIBILITY_VERTEX;

	params[ ROOT_UNIFORM ].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
	params[ ROOT_UNIFORM ].Descriptor.ShaderRegister = 1;
	params[ ROOT_UNIFORM ].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;

	for ( i = 0; i < 4; i++ ) {
		ranges[i].RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
		ranges[i].NumDescriptors = 1;
		ranges[i].BaseShaderRegister = i;
		params[ ROOT_TEXTURE0 + i ].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
		params[ ROOT_TEXTURE0 + i ].DescriptorTable.NumDescriptorRanges = 1;
		params[ ROOT_TEXTURE0 + i ].DescriptorTable.pDescriptorRanges = &ranges[i];
		params[ ROOT_TEXTURE0 + i ].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;

		ranges[4 + i].RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SAMPLER;
		ranges[4 + i].NumDescriptors = 1;
		ranges[4 + i].BaseShaderRegister = i;
		params[ ROOT_SAMPLER0 + i ].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
		params[ ROOT_SAMPLER0 + i ].DescriptorTable.NumDescriptorRanges = 1;
		params[ ROOT_SAMPLER0 + i ].DescriptorTable.pDescriptorRanges = &ranges[4 + i];
		params[ ROOT_SAMPLER0 + i ].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
	}

	params[ ROOT_STORAGE ].ParameterType = D3D12_ROOT_PARAMETER_TYPE_UAV;
	params[ ROOT_STORAGE ].Descriptor.ShaderRegister = 1;
	params[ ROOT_STORAGE ].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;

	params[ ROOT_DEPTHFADE ].ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
	params[ ROOT_DEPTHFADE ].Constants.ShaderRegister = 2;
	params[ ROOT_DEPTHFADE ].Constants.Num32BitValues = 4;
	params[ ROOT_DEPTHFADE ].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;

	ranges[8].RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
	ranges[8].NumDescriptors = 1;
	ranges[8].BaseShaderRegister = 4;
	params[ ROOT_DEPTHTEX ].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
	params[ ROOT_DEPTHTEX ].DescriptorTable.NumDescriptorRanges = 1;
	params[ ROOT_DEPTHTEX ].DescriptorTable.pDescriptorRanges = &ranges[8];
	params[ ROOT_DEPTHTEX ].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;

	Com_Memset( &rs, 0, sizeof( rs ) );
	rs.NumParameters = ROOT_COUNT;
	rs.pParameters = params;
	rs.Flags = D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;

	hr = d3d.serializeRootSignature( &rs, D3D_ROOT_SIGNATURE_VERSION_1, &blob, &errors );
	if ( FAILED( hr ) ) {
		if ( errors ) {
			ri.Printf( PRINT_ERROR, "%s\n", (const char *)ID3D10Blob_GetBufferPointer( errors ) );
		}
		D3D_Check( hr, "D3D12SerializeRootSignature" );
	}
	D3D_Check( ID3D12Device_CreateRootSignature( d3d.device, 0, ID3D10Blob_GetBufferPointer( blob ), ID3D10Blob_GetBufferSize( blob ),
		&IID_ID3D12RootSignature, (void **)&d3d.rootSignature ), "CreateRootSignature" );
	ID3D10Blob_Release( blob );
	if ( errors ) {
		ID3D10Blob_Release( errors );
	}
}


void vk_initialize( void )
{
	int i;

	Com_Memset( &d3d, 0, sizeof( d3d ) );

	D3D_LoadLibraries();
	D3D_CreateDevice();
	D3D_CreateQueueAndLists();
	D3D_CreateSwapchain();
	D3D_CreateRootSignature();

	d3d.srvHeap = D3D_CreateHeap( D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV, D3D_MAX_TEXTURES, qtrue, &d3d.srvStep );
	d3d.samplerHeap = D3D_CreateHeap( D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER, D3D_MAX_SAMPLERS, qtrue, &d3d.samplerStep );

	vk.cmd_index = 0;
	vk.cmd = vk.tess + 0;
	vk.uniform_alignment = D3D12_CONSTANT_BUFFER_DATA_PLACEMENT_ALIGNMENT;
	vk.uniform_item_size = PAD( (uint32_t)sizeof( vkUniform_t ), vk.uniform_alignment );
	vk.storage_alignment = sizeof( uint32_t );	// root UAV addresses need 4-byte alignment
	vk.maxAnisotropy = 16.0f;
	vk.maxLod = 1000.0f;
	vk.maxBoundDescriptorSets = 8;
	vk.blitFilter = GL_NEAREST;
	vk.windowAdjusted = qfalse;
	vk.blitX0 = vk.blitY0 = 0;
	vk_set_render_scale();
	vk.fboActive = r_fbo->integer ? qtrue : qfalse;
	vk.msaaActive = ( vk.fboActive && r_ext_multisample->integer ) ? qtrue : qfalse;
	vk.offscreenRender = qfalse;
	vk.clearAttachment = qtrue;
	vk.fillModeNonSolid = qtrue;
	vk.wideLines = qfalse;
	vk.samplerAnisotropy = qtrue;
	vk.fragmentStores = qtrue;
	vk.depthFade = qtrue;
	vk.renderPassIndex = RENDER_PASS_MAIN;
	vk.renderWidth = glConfig.vidWidth;
	vk.renderHeight = glConfig.vidHeight;
	vk.renderScaleX = 1.0f;
	vk.renderScaleY = 1.0f;
	vk.screenMapWidth = MAX( 4, (float)glConfig.vidWidth / 16.0f );
	vk.screenMapHeight = MAX( 4, (float)glConfig.vidHeight / 16.0f );
	vk.present_format.format = VK_FORMAT_R8G8B8A8_UNORM;
	vk.color_format = ( vk.fboActive && r_hdr->integer == 1 ) ? VK_FORMAT_R16G16B16A16_UNORM : VK_FORMAT_R8G8B8A8_UNORM;
	vk.capture_format = VK_FORMAT_R8G8B8A8_UNORM;
	vk.depth_format = VK_FORMAT_D24_UNORM_S8_UINT;
	vk.samplers.filter_min = -1;
	vk.samplers.filter_max = -1;
	Q_strncpyz( vk.driverNote, "Direct3D 12", sizeof( vk.driverNote ) );

	D3D_CreateGeometryBuffers( vk.geometry_buffer_size ? vk.geometry_buffer_size : VERTEX_BUFFER_SIZE );
	vk.geometry_buffer_size_new = 0;
	D3D_ReserveStaging( STAGING_BUFFER_SIZE );
	D3D_CreateStorage();
	D3D_InitSmaa();

	for ( i = 0; i < NUM_COMMAND_BUFFERS; i++ ) {
		vk.tess[i].uniform_descriptor = (VkDescriptorSet)&d3d.geometry[i];
		vk.tess[i].depth_range = DEPTH_RANGE_COUNT;
	}

	D3D_CreateTargets();

	glConfig.maxTextureSize = MAX_TEXTURE_SIZE;
	glConfig.numTextureUnits = MAX_TEXTURE_UNITS;
	glConfig.textureEnvAddAvailable = qtrue;
	glConfig.textureCompression = TC_NONE;

	vk.active = qtrue;
}


void vk_init_descriptors( void )
{
	int i;

	for ( i = 0; i < NUM_COMMAND_BUFFERS; i++ ) {
		vk.tess[i].uniform_descriptor = (VkDescriptorSet)&d3d.geometry[i];
	}
}


void vk_release_resources( void )
{
	int i;

	vk_wait_idle();

	D3D_DestroyPipelines( vk.pipelines_world_base );
	for ( i = vk.pipelines_world_base; i < (int)vk.pipelines_count; i++ ) {
		Com_Memset( &vk.pipelines[i], 0, sizeof( vk.pipelines[0] ) );
	}
	vk.pipelines_count = vk.pipelines_world_base;

	Com_Memset( &vk_world, 0, sizeof( vk_world ) );

	for ( i = 0; i < NUM_COMMAND_BUFFERS; i++ ) {
		vk.tess[i].uniform_read_offset = 0;
		vk.tess[i].vertex_buffer_offset = 0;
	}
	Com_Memset( vk.cmd->buf_offset, 0, sizeof( vk.cmd->buf_offset ) );
	Com_Memset( vk.cmd->vbo_offset, 0, sizeof( vk.cmd->vbo_offset ) );
	Com_Memset( &vk.stats, 0, sizeof( vk.stats ) );
}


void vk_shutdown( refShutdownCode_t code )
{
	int i;

	if ( !d3d.device ) {
		Com_Memset( &vk, 0, sizeof( vk ) );
		return;
	}

	vk_wait_idle();

	D3D_DestroyPipelines( 0 );
	D3D_DestroyPostPipelines();
	D3D_DestroyTargets();
	for ( i = 0; i < d3d.numShaders; i++ ) {
		ID3D10Blob_Release( d3d.shaders[i].blob );
	}
	for ( i = 0; i < D3D_MAX_TEXTURES; i++ ) {
		D3D_Release( &d3d.textures[i].res );
	}

	vk_release_vbo();
	D3D_ReleaseGeometryBuffers();
	D3D_ReleaseBuffer( &d3d.staging );
	D3D_ReleaseBuffer( &d3d.storage );
	D3D_ReleaseBuffer( &d3d.storageZero );
	for ( i = 0; i < NUM_COMMAND_BUFFERS; i++ ) {
		D3D_ReleaseBuffer( &d3d.storageRead[i] );
	}

	D3D_Release( &d3d.rootSignature );
	D3D_Release( &d3d.srvHeap );
	D3D_Release( &d3d.samplerHeap );
	D3D_Release( &d3d.dsvHeap );
	for ( i = 0; i < D3D_SWAPCHAIN_BUFFERS; i++ ) {
		D3D_Release( &d3d.backbuffer[i] );
	}
	D3D_Release( &d3d.rtvHeap );
	D3D_Release( &d3d.swapchain );
	D3D_Release( &d3d.uploadList );
	D3D_Release( &d3d.uploadAllocator );
	D3D_Release( &d3d.list );
	for ( i = 0; i < NUM_COMMAND_BUFFERS; i++ ) {
		D3D_Release( &d3d.allocator[i] );
	}
	D3D_Release( &d3d.fence );
	if ( d3d.latencyWait ) {
		CloseHandle( d3d.latencyWait );
		d3d.latencyWait = NULL;
	}
	if ( d3d.fenceEvent ) {
		CloseHandle( d3d.fenceEvent );
	}
	D3D_Release( &d3d.queue );
	if ( d3d.infoQueue ) {
		ID3D12DebugDevice *dd;
		if ( SUCCEEDED( ID3D12Device_QueryInterface( d3d.device, &IID_ID3D12DebugDevice, (void **)&dd ) ) ) {
			ID3D12DebugDevice_ReportLiveDeviceObjects( dd, D3D12_RLDO_DETAIL | D3D12_RLDO_IGNORE_INTERNAL );
			ID3D12DebugDevice_Release( dd );
		}
	}
	D3D_PrintDebugMessages();
	D3D_Release( &d3d.infoQueue );
	D3D_Release( &d3d.device );
	D3D_Release( &d3d.factory );

	if ( d3d.compilerdll ) FreeLibrary( d3d.compilerdll );
	if ( d3d.dxgidll ) FreeLibrary( d3d.dxgidll );
	if ( d3d.d3d12dll ) FreeLibrary( d3d.d3d12dll );

	Com_Memset( &d3d, 0, sizeof( d3d ) );
	Com_Memset( &vk, 0, sizeof( vk ) );
	Com_Memset( &vk_world, 0, sizeof( vk_world ) );
}


const char *vk_format_string( VkFormat format )
{
	switch ( format ) {
		case VK_FORMAT_R8G8B8A8_UNORM: return "R8G8B8A8_UNORM";
		case VK_FORMAT_D24_UNORM_S8_UINT: return "D24_UNORM_S8_UINT";
		default: return va( "format %i", (int)format );
	}
}
