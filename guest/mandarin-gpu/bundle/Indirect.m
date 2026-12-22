/*
 * Indirect command buffers. CPU encoding collects in a stream of `EncodeIndirect`
 * entries, each naming its command, which the service takes at the next commit
 * or reset: a loop of setters then crosses the gate once.
 */
#include "Bundle.h"

@interface MandarinGPUIndirectCommandBuffer ()
- (void)encode:(uint64_t)command code:(uint32_t)code record:(const void *)record bytes:(size_t)bytes;
@end

#define ENCODE(entry, value) [_buffer encode:_index code:entry record:&(value) bytes:sizeof(value)]
#define SIGNAL(entry) [_buffer encode:_index code:entry record:NULL bytes:0]

@implementation MandarinGPUIndirectRenderCommand

- (void)setRenderPipelineState:(MandarinGPURenderPipeline *)pipeline
{
	MandarinSetPipeline record = {.pipeline = pipeline->_handle};
	ENCODE(MandarinIndirectRenderCodeSetPipeline, record);
}

- (void)setBuffer:(MandarinGPUBuffer *)buffer stage:(uint64_t)stage offset:(NSUInteger)offset index:(NSUInteger)index
{
	MandarinStageBuffer record = {.stage = stage, .buffer = buffer->_handle, .offset = offset, .index = index};
	ENCODE(MandarinIndirectRenderCodeSetBuffer, record);
}

- (void)setVertexBuffer:(id)buffer offset:(NSUInteger)offset atIndex:(NSUInteger)index
{
	[self setBuffer:buffer stage:MTLRenderStageVertex offset:offset index:index];
}

- (void)setFragmentBuffer:(id)buffer offset:(NSUInteger)offset atIndex:(NSUInteger)index
{
	[self setBuffer:buffer stage:MTLRenderStageFragment offset:offset index:index];
}

- (void)setObjectBuffer:(id)buffer offset:(NSUInteger)offset atIndex:(NSUInteger)index
{
	[self setBuffer:buffer stage:MTLRenderStageObject offset:offset index:index];
}

- (void)setMeshBuffer:(id)buffer offset:(NSUInteger)offset atIndex:(NSUInteger)index
{
	[self setBuffer:buffer stage:MTLRenderStageMesh offset:offset index:index];
}

- (void)setVertexBuffer:(MandarinGPUBuffer *)buffer
		 offset:(NSUInteger)offset
	attributeStride:(NSUInteger)stride
		atIndex:(NSUInteger)index
{
	MandarinVertexBufferStride record = {
		.buffer = buffer->_handle,
		.offset = offset,
		.stride = stride,
		.index = index,
	};
	ENCODE(MandarinIndirectRenderCodeSetVertexBufferStride, record);
}

- (void)setCullMode:(NSUInteger)mode
{
	MandarinMode record = {.mode = mode};
	ENCODE(MandarinIndirectRenderCodeSetCullMode, record);
}

- (void)setFrontFacingWinding:(NSUInteger)winding
{
	MandarinMode record = {.mode = winding};
	ENCODE(MandarinIndirectRenderCodeSetFrontFacingWinding, record);
}

- (void)setTriangleFillMode:(NSUInteger)mode
{
	MandarinMode record = {.mode = mode};
	ENCODE(MandarinIndirectRenderCodeSetTriangleFillMode, record);
}

- (void)setDepthClipMode:(NSUInteger)mode
{
	MandarinMode record = {.mode = mode};
	ENCODE(MandarinIndirectRenderCodeSetDepthClipMode, record);
}

- (void)setDepthBias:(float)bias slopeScale:(float)scale clamp:(float)clamp
{
	MandarinDepthBias record = {.constant = bias, .slope = scale, .clamp = clamp};
	ENCODE(MandarinIndirectRenderCodeSetDepthBias, record);
}

- (void)setDepthStencilState:(MandarinGPUDepthStencil *)state
{
	MandarinDepthStencilRecord record;
	if (state) {
		record = state->_record;
	} else {
		mandarin_depth_stencil_record(nil, &record);
	}
	ENCODE(MandarinIndirectRenderCodeSetDepthStencilState, record);
}

- (void)setBarrier
{
	SIGNAL(MandarinIndirectRenderCodeSetBarrier);
}

- (void)clearBarrier
{
	SIGNAL(MandarinIndirectRenderCodeClearBarrier);
}

- (void)reset
{
	SIGNAL(MandarinIndirectRenderCodeReset);
}

- (void)drawPrimitives:(NSUInteger)primitive
	   vertexStart:(NSUInteger)start
	   vertexCount:(NSUInteger)count
	 instanceCount:(NSUInteger)instances
	  baseInstance:(NSUInteger)base
{
	MandarinDrawPrimitives record = {
		.primitive = primitive,
		.vertex_start = start,
		.vertex_count = count,
		.instance_count = instances,
		.base_instance = base,
	};
	ENCODE(MandarinIndirectRenderCodeDrawPrimitives, record);
}

- (void)drawIndexedPrimitives:(NSUInteger)primitive
		   indexCount:(NSUInteger)count
		    indexType:(NSUInteger)type
		  indexBuffer:(MandarinGPUBuffer *)indices
	    indexBufferOffset:(NSUInteger)offset
		instanceCount:(NSUInteger)instances
		   baseVertex:(NSInteger)vertex
		 baseInstance:(NSUInteger)base
{
	MandarinDrawIndexed record = {
		.primitive = primitive,
		.index_count = count,
		.index_type = type,
		.index_buffer = indices->_handle,
		.index_buffer_offset = offset,
		.instance_count = instances,
		.base_vertex = vertex,
		.base_instance = base,
	};
	ENCODE(MandarinIndirectRenderCodeDrawIndexed, record);
}

- (void)patches:(MandarinPatchSourceRecord)source
	      start:(NSUInteger)start
	      count:(NSUInteger)count
	  instances:(NSUInteger)instances
	       base:(NSUInteger)base
	    factors:(MandarinGPUBuffer *)factors
       factorOffset:(NSUInteger)offset
       factorStride:(NSUInteger)stride
{
	MandarinIndirectPatches record = {
		.draw = {
			.source = source,
			.patch_start = start,
			.patch_count = count,
			.instance_count = instances,
			.base_instance = base,
		},
		.factors = {.buffer = factors->_handle, .offset = offset, .instance_stride = stride},
	};
	ENCODE(MandarinIndirectRenderCodeDrawPatches, record);
}

- (void)drawPatches:(NSUInteger)points
				  patchStart:(NSUInteger)start
				  patchCount:(NSUInteger)count
			    patchIndexBuffer:(MandarinGPUBuffer *)patches
		      patchIndexBufferOffset:(NSUInteger)patchOffset
			       instanceCount:(NSUInteger)instances
				baseInstance:(NSUInteger)base
		    tessellationFactorBuffer:(id)factors
	      tessellationFactorBufferOffset:(NSUInteger)factorOffset
	tessellationFactorBufferInstanceStride:(NSUInteger)stride
{
	MandarinPatchSourceRecord source = {
		.control_points = points,
		.patch_index_buffer = patches ? patches->_handle : 0,
		.patch_index_offset = patchOffset,
	};
	[self patches:source
		       start:start
		       count:count
		   instances:instances
			base:base
		     factors:factors
		factorOffset:factorOffset
		factorStride:stride];
}

- (void)drawIndexedPatches:(NSUInteger)points
				  patchStart:(NSUInteger)start
				  patchCount:(NSUInteger)count
			    patchIndexBuffer:(MandarinGPUBuffer *)patches
		      patchIndexBufferOffset:(NSUInteger)patchOffset
		     controlPointIndexBuffer:(MandarinGPUBuffer *)controls
	       controlPointIndexBufferOffset:(NSUInteger)controlOffset
			       instanceCount:(NSUInteger)instances
				baseInstance:(NSUInteger)base
		    tessellationFactorBuffer:(id)factors
	      tessellationFactorBufferOffset:(NSUInteger)factorOffset
	tessellationFactorBufferInstanceStride:(NSUInteger)stride
{
	MandarinPatchSourceRecord source = {
		.control_points = points,
		.patch_index_buffer = patches ? patches->_handle : 0,
		.patch_index_offset = patchOffset,
		.control_point_index_buffer = controls->_handle,
		.control_point_index_offset = controlOffset,
	};
	[self patches:source
		       start:start
		       count:count
		   instances:instances
			base:base
		     factors:factors
		factorOffset:factorOffset
		factorStride:stride];
}

- (void)setObjectThreadgroupMemoryLength:(NSUInteger)length atIndex:(NSUInteger)index
{
	MandarinSetThreadgroupMemory record = {.length = length, .index = index};
	ENCODE(MandarinIndirectRenderCodeSetObjectThreadgroupMemory, record);
}

- (void)drawMeshThreadgroups:(MTLSize)groups
    threadsPerObjectThreadgroup:(MTLSize)object
      threadsPerMeshThreadgroup:(MTLSize)mesh
{
	MandarinDrawMesh record = {
		.size = {groups.width, groups.height, groups.depth},
		.object_threads = {object.width, object.height, object.depth},
		.mesh_threads = {mesh.width, mesh.height, mesh.depth},
	};
	ENCODE(MandarinIndirectRenderCodeDrawMeshThreadgroups, record);
}

- (void)drawMeshThreads:(MTLSize)threads
    threadsPerObjectThreadgroup:(MTLSize)object
      threadsPerMeshThreadgroup:(MTLSize)mesh
{
	MandarinDrawMesh record = {
		.size = {threads.width, threads.height, threads.depth},
		.object_threads = {object.width, object.height, object.depth},
		.mesh_threads = {mesh.width, mesh.height, mesh.depth},
	};
	ENCODE(MandarinIndirectRenderCodeDrawMeshThreads, record);
}

@end

@implementation MandarinGPUIndirectComputeCommand

- (void)setComputePipelineState:(MandarinGPUComputePipeline *)pipeline
{
	MandarinSetPipeline record = {.pipeline = pipeline->_handle};
	ENCODE(MandarinIndirectComputeCodeSetPipeline, record);
}

- (void)setKernelBuffer:(MandarinGPUBuffer *)buffer offset:(NSUInteger)offset atIndex:(NSUInteger)index
{
	MandarinSetBuffer record = {.buffer = buffer->_handle, .offset = offset, .index = index};
	ENCODE(MandarinIndirectComputeCodeSetBuffer, record);
}

- (void)setKernelBuffer:(MandarinGPUBuffer *)buffer
		 offset:(NSUInteger)offset
	attributeStride:(NSUInteger)stride
		atIndex:(NSUInteger)index
{
	MandarinVertexBufferStride record = {
		.buffer = buffer->_handle,
		.offset = offset,
		.stride = stride,
		.index = index,
	};
	ENCODE(MandarinIndirectComputeCodeSetBufferStride, record);
}

- (void)setThreadgroupMemoryLength:(NSUInteger)length atIndex:(NSUInteger)index
{
	MandarinSetThreadgroupMemory record = {.length = length, .index = index};
	ENCODE(MandarinIndirectComputeCodeSetThreadgroupMemory, record);
}

- (void)setImageblockWidth:(NSUInteger)width height:(NSUInteger)height
{
	MandarinImageblockSize record = {.width = width, .height = height};
	ENCODE(MandarinIndirectComputeCodeSetImageblockSize, record);
}

- (void)setStageInRegion:(MTLRegion)region
{
	MandarinStageInRegion record = {
		.origin = {region.origin.x, region.origin.y, region.origin.z},
		.size = {region.size.width, region.size.height, region.size.depth},
	};
	ENCODE(MandarinIndirectComputeCodeSetStageInRegion, record);
}

- (void)setBarrier
{
	SIGNAL(MandarinIndirectComputeCodeSetBarrier);
}

- (void)clearBarrier
{
	SIGNAL(MandarinIndirectComputeCodeClearBarrier);
}

- (void)reset
{
	SIGNAL(MandarinIndirectComputeCodeReset);
}

- (void)concurrentDispatchThreadgroups:(MTLSize)groups threadsPerThreadgroup:(MTLSize)threads
{
	MandarinDispatch record = {
		.size = {groups.width, groups.height, groups.depth},
		.threads = {threads.width, threads.height, threads.depth},
	};
	ENCODE(MandarinIndirectComputeCodeDispatchThreadgroups, record);
}

- (void)concurrentDispatchThreads:(MTLSize)size threadsPerThreadgroup:(MTLSize)threads
{
	MandarinDispatch record = {
		.size = {size.width, size.height, size.depth},
		.threads = {threads.width, threads.height, threads.depth},
	};
	ENCODE(MandarinIndirectComputeCodeDispatchThreads, record);
}

@end

@implementation MandarinGPUIndirectCommandBuffer {
	MandarinStream _encoding;
	os_unfair_lock _lock;
	/* Held while the buffer's address is first asked for. */
	os_unfair_lock _residence;
}

- (void)dealloc
{
	[_device forgetIndirect:self];
	mandarin_stream_free(&_encoding);
}

- (NSUInteger)size
{
	return _size;
}

/* Handing out the buffer's address makes it GPU-resident, its commands
 * records shaders may write, so a buffer holds records only once asked for
 * it: one only the CPU encodes keeps every command it may hold, such as
 * patch draws, which records cannot express. */
- (MTLResourceID)gpuResourceID
{
	os_unfair_lock_lock(&_residence);
	if (!_resourceID) {
		[self flush];
		MandarinHandle identified = {.handle = _handle};
		MandarinValue resource = {};
		MandarinFailure failure;
		if (MANDARIN_CALL(&_device->_gate, IndirectResourceId, &identified, &resource, &failure) != MandarinStatusOk) {
			mandarin_report("an indirect command buffer's resource ID", &failure);
		}
		_resourceID = resource.value;
	}
	uint64_t resource = _resourceID;
	os_unfair_lock_unlock(&_residence);
	return (MTLResourceID){resource};
}

- (id)indirectRenderCommandAtIndex:(NSUInteger)index
{
	MandarinGPUIndirectRenderCommand *command = [MandarinGPUIndirectRenderCommand new];
	command->_buffer = self;
	command->_index = index;
	return command;
}

- (id)indirectComputeCommandAtIndex:(NSUInteger)index
{
	MandarinGPUIndirectComputeCommand *command = [MandarinGPUIndirectComputeCommand new];
	command->_buffer = self;
	command->_index = index;
	return command;
}

- (void)encode:(uint64_t)command code:(uint32_t)code record:(const void *)record bytes:(size_t)bytes
{
	MandarinIndirectTarget target = {.command = command};
	os_unfair_lock_lock(&_lock);
	bool first = _encoding.length == 0;
	mandarin_stream_entry(&_encoding, code, &target, sizeof(target), record, bytes);
	os_unfair_lock_unlock(&_lock);
	if (first) {
		[_device noteIndirect:self];
	}
}

- (void)flush
{
	os_unfair_lock_lock(&_lock);
	if (_encoding.length) {
		MandarinEncodeIndirectRequest request = {
			.buffer = _handle,
			.commands = mandarin_span(_encoding.bytes, _encoding.length),
		};
		MandarinEmpty nothing;
		MandarinFailure failure;
		MandarinSpans spans = {.reads = &request.commands, .read_count = 1};
		if (MANDARIN_CALL_SPANS(&_device->_gate, EncodeIndirect, &request, &nothing, spans, &failure)
		    != MandarinStatusOk) {
			mandarin_report("encoding an indirect command", &failure);
		}
		_encoding.length = 0;
	}
	os_unfair_lock_unlock(&_lock);
}

- (void)resetWithRange:(NSRange)range
{
	[self flush];
	MandarinIndirectRange request = {.buffer = _handle, .first = range.location, .count = range.length};
	MandarinEmpty nothing;
	MandarinFailure failure;
	if (MANDARIN_CALL(&_device->_gate, ResetIndirect, &request, &nothing, &failure) != MandarinStatusOk) {
		mandarin_report("resetWithRange:", &failure);
	}
}

@end

@implementation MandarinGPUDevice (Indirect)

- (id)newIndirectCommandBufferWithDescriptor:(id)descriptor maxCount:(NSUInteger)count options:(NSUInteger)options
{
	return [self newIndirectCommandBufferWithDescriptor:descriptor maxCommandCount:count options:options];
}

- (id)newIndirectCommandBufferWithDescriptor:(id)descriptor
			     maxCommandCount:(NSUInteger)count
				     options:(NSUInteger)options
{
	uint64_t inherits = ([descriptor inheritPipelineState] ? MandarinIndirectInherits_PIPELINE_STATE : 0)
			    | ([descriptor inheritBuffers] ? MandarinIndirectInherits_BUFFERS : 0)
			    | ([descriptor inheritCullMode] ? MandarinIndirectInherits_CULL_MODE : 0)
			    | ([descriptor inheritDepthStencilState] ? MandarinIndirectInherits_DEPTH_STENCIL_STATE : 0)
			    | ([descriptor inheritDepthBias] ? MandarinIndirectInherits_DEPTH_BIAS : 0)
			    | ([descriptor inheritDepthClipMode] ? MandarinIndirectInherits_DEPTH_CLIP_MODE : 0)
			    | ([descriptor inheritFrontFacingWinding] ? MandarinIndirectInherits_FRONT_FACING_WINDING : 0)
			    | ([descriptor inheritTriangleFillMode] ? MandarinIndirectInherits_TRIANGLE_FILL_MODE : 0);
	MandarinNewIndirectRequest request = {
		.command_types = [descriptor commandTypes],
		.inherits = inherits,
		.max_command_count = count,
		.max_vertex_buffer_bind_count = [descriptor maxVertexBufferBindCount],
		.max_fragment_buffer_bind_count = [descriptor maxFragmentBufferBindCount],
		.max_kernel_buffer_bind_count = [descriptor maxKernelBufferBindCount],
		.max_kernel_threadgroup_memory_bind_count = [descriptor maxKernelThreadgroupMemoryBindCount],
		.max_object_buffer_bind_count = [descriptor maxObjectBufferBindCount],
		.max_mesh_buffer_bind_count = [descriptor maxMeshBufferBindCount],
		.support_ray_tracing = [descriptor supportRayTracing],
		.support_dynamic_attribute_stride = [descriptor supportDynamicAttributeStride],
	};
	MandarinHandle response;
	MandarinFailure failure;
	if (MANDARIN_CALL(&_gate, NewIndirectCommandBuffer, &request, &response, &failure) != MandarinStatusOk) {
		mandarin_report("an indirect command buffer", &failure);
		return nil;
	}
	MandarinGPUIndirectCommandBuffer *buffer = [[MandarinGPUIndirectCommandBuffer alloc] initWithDevice:self
											       handle:response.handle];
	buffer->_options = options;
	buffer->_size = count;
	return buffer;
}

@end
