/*
 * The blit, compute and resource state encoders, and what every encoder shares.
 * An encoder writes one entry per call. `useResource:`, `useHeap:` and fences
 * write none: every resource is resident and the hazard tracker orders the
 * queue. Residency declarations still keep the declared objects alive on
 * command buffers with retained references.
 */
#include "Bundle.h"

#define ENTRY(code, record) mandarin_stream_entry(_stream, code, &(record), sizeof(record), NULL, 0)

static MandarinRegionRecord region_record(NSUInteger slice, NSUInteger level, MTLOrigin origin, MTLSize size)
{
	return (MandarinRegionRecord){
		.slice = slice,
		.level = level,
		.origin = {origin.x, origin.y, origin.z},
		.size = {size.width, size.height, size.depth},
	};
}

@implementation MandarinGPUEncoder {
	NSString *_label;
	MandarinGPUEncoderInfo *_errorInfo;
	/* What `endEncoding` samples. */
	struct {
		__unsafe_unretained MandarinGPUCounterSampleBuffer *buffer;
		NSUInteger index;
	} _endSamples[4];
	NSUInteger _endSampleCount;
}

- (instancetype)initWithCommandBuffer:(MandarinGPUCommandBuffer *)commands stream:(MandarinStream *)stream
{
	self = [super init];
	if (self) {
		_commands = commands;
		_stream = stream;
		_errorInfo = [commands recordEncoder];
	}
	return self;
}

- (id)device
{
	return _commands->_device;
}

- (NSString *)label
{
	return _label;
}

- (void)setLabel:(NSString *)label
{
	_label = [label copy];
	_errorInfo.label = label ?: @"";
}

- (void)endEncoding
{
	for (NSUInteger i = 0; i < _endSampleCount; i++) {
		[self sampleCountersInBuffer:_endSamples[i].buffer atSampleIndex:_endSamples[i].index withBarrier:YES];
	}
	mandarin_stream_entry(_stream, MandarinCommandBufferCodeEndEncoding, NULL, 0, NULL, 0);
	[_commands executeSynchronizationNotifications:1];
}

- (void)insertDebugSignpost:(NSString *)name
{
	(void)name;
}

- (void)pushDebugGroup:(NSString *)name
{
	(void)name;
}

- (void)popDebugGroup
{
}

- (void)updateFence:(id)fence
{
	(void)fence;
}

- (void)waitForFence:(id)fence
{
	(void)fence;
}

- (void)useResource:(id)resource usage:(NSUInteger)usage
{
	(void)usage;
	[_commands use:resource];
}

- (void)useResources:(const id __unsafe_unretained[])resources count:(NSUInteger)count usage:(NSUInteger)usage
{
	for (NSUInteger i = 0; i < count; i++) {
		[self useResource:resources[i] usage:usage];
	}
}

- (void)useHeap:(id)heap
{
	[_commands use:heap];
}

- (void)useHeaps:(const id __unsafe_unretained[])heaps count:(NSUInteger)count
{
	for (NSUInteger i = 0; i < count; i++) {
		[self useHeap:heaps[i]];
	}
}

- (void)useResource:(id)resource usage:(NSUInteger)usage stages:(NSUInteger)stages
{
	(void)stages;
	[self useResource:resource usage:usage];
}

- (void)useResources:(const id __unsafe_unretained[])resources
	       count:(NSUInteger)count
	       usage:(NSUInteger)usage
	      stages:(NSUInteger)stages
{
	(void)stages;
	[self useResources:resources count:count usage:usage];
}

- (void)useHeap:(id)heap stages:(NSUInteger)stages
{
	(void)stages;
	[self useHeap:heap];
}

- (void)useHeaps:(const id __unsafe_unretained[])heaps count:(NSUInteger)count stages:(NSUInteger)stages
{
	(void)stages;
	[self useHeaps:heaps count:count];
}

/* The queue's hazard barriers cover every graphics stage between encoders. */
- (void)updateFence:(id)fence afterStages:(NSUInteger)stages
{
	(void)stages;
	[self updateFence:fence];
}

- (void)waitForFence:(id)fence beforeStages:(NSUInteger)stages
{
	(void)stages;
	[self waitForFence:fence];
}

- (void)sampleCountersInBuffer:(MandarinGPUCounterSampleBuffer *)buffer
		 atSampleIndex:(NSUInteger)index
		   withBarrier:(BOOL)barrier
{
	[_commands use:buffer];
	MandarinSampleCounters command = {.buffer = buffer->_handle, .index = index, .barrier = barrier};
	ENTRY(MandarinCommandBufferCodeSampleCounters, command);
}

/* What a descriptor's `sampleBufferAttachments` ask: the encoder's first and last samples. */
- (void)sampleAttachments:(id)attachments
{
	for (NSUInteger i = 0; i < 4; i++) {
		id attachment = [attachments objectAtIndexedSubscript:i];
		MandarinGPUCounterSampleBuffer *buffer = [attachment sampleBuffer];
		if (!buffer) {
			continue;
		}
		NSUInteger start = [attachment startOfEncoderSampleIndex];
		if (start != MTLCounterDontSample) {
			[self sampleCountersInBuffer:buffer atSampleIndex:start withBarrier:NO];
		}
		NSUInteger end = [attachment endOfEncoderSampleIndex];
		if (end != MTLCounterDontSample) {
			/* The descriptor keeps the buffer until the pass ends. */
			[_commands use:buffer];
			_endSamples[_endSampleCount].buffer = buffer;
			_endSamples[_endSampleCount++].index = end;
		}
	}
}

@end

@implementation MandarinGPUBlitEncoder

- (void)copyFromBuffer:(MandarinGPUBuffer *)source
	  sourceOffset:(NSUInteger)sourceOffset
	      toBuffer:(MandarinGPUBuffer *)destination
     destinationOffset:(NSUInteger)destinationOffset
		  size:(NSUInteger)size
{
	[_commands use:source];
	[_commands use:destination];
	MandarinCopyBuffer command = {
		.source = source->_handle,
		.source_offset = sourceOffset,
		.destination = destination->_handle,
		.destination_offset = destinationOffset,
		.size = size,
	};
	ENTRY(MandarinBlitCodeCopyBuffer, command);
}

- (void)copyFromBuffer:(MandarinGPUBuffer *)source
	       sourceOffset:(NSUInteger)offset
	  sourceBytesPerRow:(NSUInteger)bytesPerRow
	sourceBytesPerImage:(NSUInteger)bytesPerImage
		 sourceSize:(MTLSize)size
		  toTexture:(MandarinGPUTexture *)texture
	   destinationSlice:(NSUInteger)slice
	   destinationLevel:(NSUInteger)level
	  destinationOrigin:(MTLOrigin)origin
		    options:(NSUInteger)options
{
	[_commands use:source];
	[_commands use:texture];
	MandarinCopyBufferToTexture command = {
		.source = {source->_handle, offset, bytesPerRow, bytesPerImage},
		.texture = texture->_handle,
		.region = region_record(slice, level, origin, size),
		.options = options,
	};
	ENTRY(MandarinBlitCodeCopyBufferToTexture, command);
}

- (void)copyFromBuffer:(id)source
	       sourceOffset:(NSUInteger)offset
	  sourceBytesPerRow:(NSUInteger)bytesPerRow
	sourceBytesPerImage:(NSUInteger)bytesPerImage
		 sourceSize:(MTLSize)size
		  toTexture:(id)texture
	   destinationSlice:(NSUInteger)slice
	   destinationLevel:(NSUInteger)level
	  destinationOrigin:(MTLOrigin)origin
{
	[self copyFromBuffer:source
		 sourceOffset:offset
	    sourceBytesPerRow:bytesPerRow
	  sourceBytesPerImage:bytesPerImage
		   sourceSize:size
		    toTexture:texture
	     destinationSlice:slice
	     destinationLevel:level
	    destinationOrigin:origin
		      options:0];
}

- (void)copyFromTexture:(MandarinGPUTexture *)texture
		sourceSlice:(NSUInteger)slice
		sourceLevel:(NSUInteger)level
	       sourceOrigin:(MTLOrigin)origin
		 sourceSize:(MTLSize)size
		   toBuffer:(MandarinGPUBuffer *)destination
	  destinationOffset:(NSUInteger)offset
     destinationBytesPerRow:(NSUInteger)bytesPerRow
   destinationBytesPerImage:(NSUInteger)bytesPerImage
		    options:(NSUInteger)options
{
	[_commands use:texture];
	[_commands use:destination];
	MandarinCopyTextureToBuffer command = {
		.texture = texture->_handle,
		.region = region_record(slice, level, origin, size),
		.destination = {destination->_handle, offset, bytesPerRow, bytesPerImage},
		.options = options,
	};
	ENTRY(MandarinBlitCodeCopyTextureToBuffer, command);
}

- (void)copyFromTexture:(id)texture
		sourceSlice:(NSUInteger)slice
		sourceLevel:(NSUInteger)level
	       sourceOrigin:(MTLOrigin)origin
		 sourceSize:(MTLSize)size
		   toBuffer:(id)destination
	  destinationOffset:(NSUInteger)offset
     destinationBytesPerRow:(NSUInteger)bytesPerRow
   destinationBytesPerImage:(NSUInteger)bytesPerImage
{
	[self copyFromTexture:texture
			 sourceSlice:slice
			 sourceLevel:level
			sourceOrigin:origin
			  sourceSize:size
			    toBuffer:destination
		   destinationOffset:offset
	      destinationBytesPerRow:bytesPerRow
	    destinationBytesPerImage:bytesPerImage
			     options:0];
}

- (void)copyFromTexture:(MandarinGPUTexture *)source
	      sourceSlice:(NSUInteger)sourceSlice
	      sourceLevel:(NSUInteger)sourceLevel
	     sourceOrigin:(MTLOrigin)sourceOrigin
	       sourceSize:(MTLSize)size
		toTexture:(MandarinGPUTexture *)destination
	 destinationSlice:(NSUInteger)slice
	 destinationLevel:(NSUInteger)level
	destinationOrigin:(MTLOrigin)origin
{
	[_commands use:source];
	[_commands use:destination];
	MandarinCopyTexture command = {
		.source = source->_handle,
		.region = region_record(sourceSlice, sourceLevel, sourceOrigin, size),
		.destination = destination->_handle,
		.destination_slice = slice,
		.destination_level = level,
		.destination_origin = {origin.x, origin.y, origin.z},
	};
	ENTRY(MandarinBlitCodeCopyTexture, command);
}

- (void)copyFromTexture:(MandarinGPUTexture *)source
	     sourceSlice:(NSUInteger)sourceSlice
	     sourceLevel:(NSUInteger)sourceLevel
	       toTexture:(MandarinGPUTexture *)destination
	destinationSlice:(NSUInteger)slice
	destinationLevel:(NSUInteger)level
	      sliceCount:(NSUInteger)sliceCount
	      levelCount:(NSUInteger)levelCount
{
	[_commands use:source];
	[_commands use:destination];
	MandarinCopyTextureSlices command = {
		.source = source->_handle,
		.source_slice = sourceSlice,
		.source_level = sourceLevel,
		.destination = destination->_handle,
		.destination_slice = slice,
		.destination_level = level,
		.slice_count = sliceCount,
		.level_count = levelCount,
	};
	ENTRY(MandarinBlitCodeCopyTextureSlices, command);
}

- (void)copyFromTexture:(MandarinGPUTexture *)source toTexture:(MandarinGPUTexture *)destination
{
	NSUInteger faces = source->_textureType == MTLTextureTypeCube || source->_textureType == MTLTextureTypeCubeArray ? 6 : 1;
	NSUInteger levels = source->_mipmapLevelCount < destination->_mipmapLevelCount ? source->_mipmapLevelCount
										       : destination->_mipmapLevelCount;
	[self copyFromTexture:source
		   sourceSlice:0
		   sourceLevel:0
		     toTexture:destination
	      destinationSlice:0
	      destinationLevel:0
		    sliceCount:source->_arrayLength * faces
		    levelCount:levels];
}

- (void)fillBuffer:(MandarinGPUBuffer *)buffer range:(NSRange)range value:(uint8_t)value
{
	[_commands use:buffer];
	MandarinFillBuffer command = {
		.buffer = buffer->_handle,
		.start = range.location,
		.length = range.length,
		.value = value,
	};
	ENTRY(MandarinBlitCodeFillBuffer, command);
}

- (void)generateMipmapsForTexture:(MandarinGPUTexture *)texture
{
	[_commands use:texture];
	MandarinResource command = {.resource = texture->_handle};
	ENTRY(MandarinBlitCodeGenerateMipmaps, command);
}

- (void)synchronizeResource:(MandarinGPUObject *)resource
{
	[_commands use:resource];
	MandarinResource command = {.resource = resource->_handle};
	ENTRY(MandarinBlitCodeSynchronize, command);
}

- (void)synchronizeTexture:(MandarinGPUTexture *)texture slice:(NSUInteger)slice level:(NSUInteger)level
{
	[_commands use:texture];
	MandarinSynchronizeTexture command = {.texture = texture->_handle, .slice = slice, .level = level};
	ENTRY(MandarinBlitCodeSynchronizeTexture, command);
}

/* A hint with no effect: contents keep one layout for CPU and GPU. */
- (void)optimizeContentsForGPUAccess:(id)texture
{
	(void)texture;
}

- (void)optimizeContentsForGPUAccess:(id)texture slice:(NSUInteger)slice level:(NSUInteger)level
{
	(void)texture;
	(void)slice;
	(void)level;
}

- (void)optimizeContentsForCPUAccess:(id)texture
{
	(void)texture;
}

- (void)optimizeContentsForCPUAccess:(id)texture slice:(NSUInteger)slice level:(NSUInteger)level
{
	(void)texture;
	(void)slice;
	(void)level;
}

- (void)resolveCounters:(MandarinGPUCounterSampleBuffer *)buffer
	      inRange:(NSRange)range
    destinationBuffer:(MandarinGPUBuffer *)destination
    destinationOffset:(NSUInteger)offset
{
	[_commands use:buffer];
	[_commands use:destination];
	MandarinResolveCounters command = {
		.buffer = buffer->_handle,
		.first = range.location,
		.count = range.length,
		.destination = destination->_handle,
		.offset = offset,
	};
	ENTRY(MandarinBlitCodeResolveCounters, command);
}

- (void)resetCommandsInBuffer:(MandarinGPUIndirectCommandBuffer *)buffer withRange:(NSRange)range
{
	[_commands use:buffer];
	MandarinIndirectRange command = {.buffer = buffer->_handle, .first = range.location, .count = range.length};
	ENTRY(MandarinIndirectCodeReset, command);
}

- (void)copyIndirectCommandBuffer:(MandarinGPUIndirectCommandBuffer *)source
		      sourceRange:(NSRange)range
		      destination:(MandarinGPUIndirectCommandBuffer *)destination
		 destinationIndex:(NSUInteger)index
{
	[_commands use:source];
	[_commands use:destination];
	MandarinCopyCommands command = {
		.source = source->_handle,
		.first = range.location,
		.count = range.length,
		.destination = destination->_handle,
		.index = index,
	};
	ENTRY(MandarinIndirectCodeCopy, command);
}

- (void)optimizeIndirectCommandBuffer:(MandarinGPUIndirectCommandBuffer *)buffer withRange:(NSRange)range
{
	[_commands use:buffer];
	MandarinIndirectRange command = {.buffer = buffer->_handle, .first = range.location, .count = range.length};
	ENTRY(MandarinIndirectCodeOptimize, command);
}

@end

@implementation MandarinGPUComputeEncoder

- (NSUInteger)dispatchType
{
	return _dispatchType;
}

- (void)setComputePipelineState:(MandarinGPUComputePipeline *)pipeline
{
	[_commands use:pipeline];
	MandarinSetPipeline command = {.pipeline = pipeline->_handle};
	ENTRY(MandarinComputeCodeSetPipeline, command);
}

- (void)setBuffer:(MandarinGPUBuffer *)buffer offset:(NSUInteger)offset atIndex:(NSUInteger)index
{
	[_commands use:buffer];
	MandarinSetBuffer command = {.buffer = buffer ? buffer->_handle : 0, .offset = offset, .index = index};
	ENTRY(MandarinComputeCodeSetBuffer, command);
}

- (void)setBuffers:(const id __unsafe_unretained[])buffers
	   offsets:(const NSUInteger[])offsets
	 withRange:(NSRange)range
{
	for (NSUInteger i = 0; i < range.length; i++) {
		[self setBuffer:buffers[i] offset:offsets[i] atIndex:range.location + i];
	}
}

- (void)setBufferOffset:(NSUInteger)offset atIndex:(NSUInteger)index
{
	MandarinSetBufferOffset command = {.offset = offset, .index = index};
	ENTRY(MandarinComputeCodeSetBufferOffset, command);
}

- (void)setBytes:(const void *)bytes length:(NSUInteger)length atIndex:(NSUInteger)index
{
	MandarinSetBytes command = {.index = index};
	mandarin_stream_entry(_stream, MandarinComputeCodeSetBytes, &command, sizeof(command), bytes, length);
}

- (void)setBuffer:(MandarinGPUBuffer *)buffer
	     offset:(NSUInteger)offset
    attributeStride:(NSUInteger)stride
	    atIndex:(NSUInteger)index
{
	[_commands use:buffer];
	MandarinVertexBufferStride command = {
		.buffer = buffer ? buffer->_handle : 0,
		.offset = offset,
		.stride = stride,
		.index = index,
	};
	ENTRY(MandarinComputeCodeSetBufferStride, command);
}

- (void)setBufferOffset:(NSUInteger)offset attributeStride:(NSUInteger)stride atIndex:(NSUInteger)index
{
	MandarinVertexOffsetStride command = {.offset = offset, .stride = stride, .index = index};
	ENTRY(MandarinComputeCodeSetBufferOffsetStride, command);
}

- (void)setBuffers:(const id __unsafe_unretained[])buffers
	      offsets:(const NSUInteger[])offsets
     attributeStrides:(const NSUInteger[])strides
	    withRange:(NSRange)range
{
	for (NSUInteger i = 0; i < range.length; i++) {
		[self setBuffer:buffers[i] offset:offsets[i] attributeStride:strides[i] atIndex:range.location + i];
	}
}

- (void)setBytes:(const void *)bytes
	     length:(NSUInteger)length
    attributeStride:(NSUInteger)stride
	    atIndex:(NSUInteger)index
{
	MandarinSetBytesStride command = {.stride = stride, .index = index};
	mandarin_stream_entry(_stream, MandarinComputeCodeSetBytesStride, &command, sizeof(command), bytes, length);
}

- (void)setTexture:(MandarinGPUTexture *)texture atIndex:(NSUInteger)index
{
	[_commands use:texture];
	MandarinSetTexture command = {.texture = texture ? texture->_handle : 0, .index = index};
	ENTRY(MandarinComputeCodeSetTexture, command);
}

- (void)setTextures:(const id __unsafe_unretained[])textures withRange:(NSRange)range
{
	for (NSUInteger i = 0; i < range.length; i++) {
		[self setTexture:textures[i] atIndex:range.location + i];
	}
}

- (void)setSampler:(MandarinGPUSampler *)sampler
	   clamped:(BOOL)clamped
	       min:(float)minimum
	       max:(float)maximum
	   atIndex:(NSUInteger)index
{
	[_commands use:sampler];
	MandarinSetSampler command = {
		.sampler = sampler ? sampler->_handle : 0,
		.index = index,
		.clamped = clamped,
		.lod_min = minimum,
		.lod_max = maximum,
	};
	ENTRY(MandarinComputeCodeSetSampler, command);
}

- (void)setSamplerState:(id)sampler atIndex:(NSUInteger)index
{
	[self setSampler:sampler clamped:NO min:0 max:0 atIndex:index];
}

- (void)setSamplerStates:(const id __unsafe_unretained[])samplers withRange:(NSRange)range
{
	for (NSUInteger i = 0; i < range.length; i++) {
		[self setSampler:samplers[i] clamped:NO min:0 max:0 atIndex:range.location + i];
	}
}

- (void)setSamplerState:(id)sampler
	    lodMinClamp:(float)minimum
	    lodMaxClamp:(float)maximum
		atIndex:(NSUInteger)index
{
	[self setSampler:sampler clamped:YES min:minimum max:maximum atIndex:index];
}

- (void)setSamplerStates:(const id __unsafe_unretained[])samplers
	    lodMinClamps:(const float[])minimums
	    lodMaxClamps:(const float[])maximums
	       withRange:(NSRange)range
{
	for (NSUInteger i = 0; i < range.length; i++) {
		[self setSampler:samplers[i] clamped:YES min:minimums[i] max:maximums[i] atIndex:range.location + i];
	}
}

- (void)setThreadgroupMemoryLength:(NSUInteger)length atIndex:(NSUInteger)index
{
	MandarinSetThreadgroupMemory command = {.length = length, .index = index};
	ENTRY(MandarinComputeCodeSetThreadgroupMemory, command);
}

- (void)setImageblockWidth:(NSUInteger)width height:(NSUInteger)height
{
	MandarinImageblockSize command = {.width = width, .height = height};
	ENTRY(MandarinComputeCodeSetImageblockSize, command);
}

- (void)setVisibleFunctionTable:(id)table atBufferIndex:(NSUInteger)index
{
	[self setBuffer:table offset:0 atIndex:index];
}

- (void)setVisibleFunctionTables:(const id __unsafe_unretained[])tables withBufferRange:(NSRange)range
{
	for (NSUInteger i = 0; i < range.length; i++) {
		[self setBuffer:tables[i] offset:0 atIndex:range.location + i];
	}
}

- (void)setStageInRegion:(MTLRegion)region
{
	MandarinStageInRegion command = {
		.origin = {region.origin.x, region.origin.y, region.origin.z},
		.size = {region.size.width, region.size.height, region.size.depth},
	};
	ENTRY(MandarinComputeCodeSetStageInRegion, command);
}

- (void)setStageInRegionWithIndirectBuffer:(MandarinGPUBuffer *)buffer indirectBufferOffset:(NSUInteger)offset
{
	[_commands use:buffer];
	MandarinBufferOffset command = {.buffer = buffer->_handle, .offset = offset};
	ENTRY(MandarinComputeCodeSetStageInRegionIndirect, command);
}

- (void)dispatchThreadgroups:(MTLSize)groups threadsPerThreadgroup:(MTLSize)threads
{
	MandarinDispatch command = {
		.size = {groups.width, groups.height, groups.depth},
		.threads = {threads.width, threads.height, threads.depth},
	};
	ENTRY(MandarinComputeCodeDispatchThreadgroups, command);
}

- (void)dispatchThreads:(MTLSize)size threadsPerThreadgroup:(MTLSize)threads
{
	MandarinDispatch command = {
		.size = {size.width, size.height, size.depth},
		.threads = {threads.width, threads.height, threads.depth},
	};
	ENTRY(MandarinComputeCodeDispatchThreads, command);
}

- (void)dispatchThreadgroupsWithIndirectBuffer:(MandarinGPUBuffer *)buffer
			  indirectBufferOffset:(NSUInteger)offset
			 threadsPerThreadgroup:(MTLSize)threads
{
	[_commands use:buffer];
	MandarinDispatchIndirect command = {
		.buffer = buffer->_handle,
		.offset = offset,
		.threads = {threads.width, threads.height, threads.depth},
	};
	ENTRY(MandarinComputeCodeDispatchIndirect, command);
}

- (void)barrier:(NSUInteger)scope
{
	MandarinMemoryBarrier command = {.scope = scope};
	ENTRY(MandarinComputeCodeMemoryBarrier, command);
}

- (void)memoryBarrierWithScope:(NSUInteger)scope
{
	[_commands executeSynchronizationNotifications:0 scope:scope resources:NULL count:0];
	[self barrier:scope];
}

- (void)barrierAfterQueueStages:(NSUInteger)after beforeStages:(NSUInteger)before
{
	(void)after;
	(void)before;
	[self barrier:MTLBarrierScopeBuffers | MTLBarrierScopeTextures];
}

/* A barrier on all the kinds of resources is the wider one the hardware has. */
- (void)memoryBarrierWithResources:(const id __unsafe_unretained[])resources count:(NSUInteger)count
{
	[_commands executeSynchronizationNotifications:0 scope:0 resources:resources count:count];
	[self barrier:MTLBarrierScopeBuffers | MTLBarrierScopeTextures];
}

- (void)executeCommandsInBuffer:(MandarinGPUIndirectCommandBuffer *)buffer withRange:(NSRange)range
{
	[_commands use:buffer];
	MandarinIndirectRange command = {.buffer = buffer->_handle, .first = range.location, .count = range.length};
	ENTRY(MandarinIndirectCodeExecute, command);
}

- (void)executeCommandsInBuffer:(MandarinGPUIndirectCommandBuffer *)buffer
		 indirectBuffer:(MandarinGPUBuffer *)ranges
	   indirectBufferOffset:(NSUInteger)offset
{
	[_commands use:buffer];
	[_commands use:ranges];
	MandarinExecuteIndirect command = {.buffer = buffer->_handle, .range_buffer = ranges->_handle, .offset = offset};
	ENTRY(MandarinIndirectCodeExecuteIndirect, command);
}

@end

@implementation MandarinGPUResourceStateEncoder

- (void)updateTextureMappings:(MandarinGPUTexture *)texture
			 mode:(NSUInteger)mode
		      regions:(const MTLRegion[])regions
		    mipLevels:(const NSUInteger[])levels
		       slices:(const NSUInteger[])slices
		   numRegions:(NSUInteger)count
{
	[_commands use:texture];
	MandarinUpdateMappings command = {.texture = texture->_handle, .mode = mode};
	MandarinMappingRecord *records = calloc(count, sizeof(*records));
	for (NSUInteger i = 0; i < count; i++) {
		const MTLRegion *region = &regions[i];
		records[i] = (MandarinMappingRecord){
			.level = levels[i],
			.slice = slices[i],
			.origin = {region->origin.x, region->origin.y, region->origin.z},
			.size = {region->size.width, region->size.height, region->size.depth},
		};
	}
	mandarin_stream_entry(_stream, MandarinResourceStateCodeUpdateMappings, &command, sizeof(command), records,
			   count * sizeof(*records));
	free(records);
}

- (void)updateTextureMapping:(id)texture
			mode:(NSUInteger)mode
		      region:(MTLRegion)region
		    mipLevel:(NSUInteger)level
		       slice:(NSUInteger)slice
{
	[self updateTextureMappings:texture mode:mode regions:&region mipLevels:&level slices:&slice numRegions:1];
}

- (void)updateTextureMapping:(MandarinGPUTexture *)texture
			mode:(NSUInteger)mode
	      indirectBuffer:(MandarinGPUBuffer *)buffer
	indirectBufferOffset:(NSUInteger)offset
{
	[_commands use:texture];
	[_commands use:buffer];
	MandarinUpdateMappingIndirect command = {
		.texture = texture->_handle,
		.mode = mode,
		.buffer = buffer->_handle,
		.offset = offset,
	};
	ENTRY(MandarinResourceStateCodeUpdateMappingIndirect, command);
}

- (void)moveTextureMappingsFromTexture:(MandarinGPUTexture *)source
			   sourceSlice:(NSUInteger)sourceSlice
			   sourceLevel:(NSUInteger)sourceLevel
			  sourceOrigin:(MTLOrigin)sourceOrigin
			    sourceSize:(MTLSize)size
			     toTexture:(MandarinGPUTexture *)destination
		      destinationSlice:(NSUInteger)slice
		      destinationLevel:(NSUInteger)level
		     destinationOrigin:(MTLOrigin)origin
{
	[_commands use:source];
	[_commands use:destination];
	MandarinMoveMappings command = {
		.source = {source->_handle, sourceSlice, sourceLevel, {sourceOrigin.x, sourceOrigin.y, sourceOrigin.z}},
		.destination = {destination->_handle, slice, level, {origin.x, origin.y, origin.z}},
		.size = {size.width, size.height, size.depth},
	};
	ENTRY(MandarinResourceStateCodeMoveMappings, command);
}

@end
