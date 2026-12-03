/* Render, mesh and compute pipelines, function tables and their reflection. */
#include "Bundle.h"

/* Handles of a descriptor's objects, for the length of one request. */
typedef struct {
	uint64_t *handles;
	size_t count;
} HandleList;

static NSArray *append_functions(NSArray *source, NSArray *additional)
{
	NSMutableArray *all = [NSMutableArray arrayWithCapacity:source.count + additional.count];
	for (NSUInteger i = 0; i < source.count; i++) {
		[all addObject:source[i]];
	}
	for (NSUInteger i = 0; i < additional.count; i++) {
		[all addObject:additional[i]];
	}
	return all;
}

static id additional_functions(id linked, NSArray *functions)
{
	id copy = linked ? [linked copy] : [NSClassFromString(@"MTLLinkedFunctions") new];
	[copy setBinaryFunctions:append_functions([linked binaryFunctions], functions)];
	/* Kept whether or not the copy keeps them. */
	[copy setPrivateFunctions:[linked privateFunctions]];
	return copy;
}

static MandarinSpan handle_list(NSArray *objects, MandarinSpan *spans, size_t *used, uint64_t **storage)
{
	NSUInteger count = objects.count;
	if (count == 0) {
		return mandarin_span(NULL, 0);
	}
	uint64_t *handles = malloc(count * sizeof(*handles));
	for (NSUInteger i = 0; i < count; i++) {
		handles[i] = ((MandarinGPUObject *)[objects objectAtIndex:i])->_handle;
	}
	storage[*used] = handles;
	MandarinSpan span = mandarin_span(handles, count * sizeof(*handles));
	spans[(*used)++] = span;
	return span;
}

/* What one request's linked functions need kept: three spans a stage, and its archives. */
typedef struct {
	MandarinSpan spans[10];
	uint64_t *storage[10];
	size_t used;
} Linked;

/* The libraries a stage links: those it preloads, and the dynamic libraries
 * its function's library links that none of those provides. NO, with
 * *error set, when one of those does not load. */
static BOOL stage_libraries(MandarinGPUFunction *function, NSArray *preloaded, NSArray **libraries, NSError **error)
{
	MandarinGPULibrary *library = function ? function->_library : nil;
	*libraries = library ? [library libraries:preloaded withLinked:error] : preloaded;
	return !library || *libraries;
}

static void linked_functions(Linked *linked, id functions, NSArray *libraries, NSUInteger depth,
			     MandarinLinkedFunctionsRecord *record)
{
	/* Both lists name AIR functions; the backend compiles them into the stage. */
	NSArray *visible = append_functions([functions functions], [functions binaryFunctions]);
	*record = (MandarinLinkedFunctionsRecord){
		.functions = handle_list(visible, linked->spans, &linked->used, linked->storage),
		.private_functions = handle_list([functions privateFunctions], linked->spans, &linked->used, linked->storage),
		.libraries = handle_list(libraries, linked->spans, &linked->used, linked->storage),
		.max_call_stack_depth = depth,
	};
}

/*
 * A descriptor's binary archives. `added_to` is the archive a pipeline made
 * only to fill it compiles into, which searches none.
 */
static MandarinPipelineArchivesRecord archives_record(Linked *linked, id descriptor, NSUInteger options, uint64_t added_to)
{
	NSArray *searched = added_to ? nil : [descriptor binaryArchives];
	return (MandarinPipelineArchivesRecord){
		.searched = handle_list(searched, linked->spans, &linked->used, linked->storage),
		.added_to = added_to,
		.required = (options & MTLPipelineOptionFailOnBinaryArchiveMiss) != 0,
	};
}

static void linked_free(Linked *linked)
{
	for (size_t i = 0; i < linked->used; i++) {
		free(linked->storage[i]);
	}
}

static void targets_record(id descriptor, MandarinRenderTargetsRecord *record)
{
	id attachments = [descriptor colorAttachments];
	for (NSUInteger i = 0; i < 8; i++) {
		id attachment = [attachments objectAtIndexedSubscript:i];
		record->color_attachments[i] = (MandarinColorAttachmentRecord){
			.pixel_format = [attachment pixelFormat],
			.source_rgb_blend_factor = [attachment sourceRGBBlendFactor],
			.destination_rgb_blend_factor = [attachment destinationRGBBlendFactor],
			.rgb_blend_operation = [attachment rgbBlendOperation],
			.source_alpha_blend_factor = [attachment sourceAlphaBlendFactor],
			.destination_alpha_blend_factor = [attachment destinationAlphaBlendFactor],
			.alpha_blend_operation = [attachment alphaBlendOperation],
			.write_mask = [attachment writeMask],
			.blending_enabled = [attachment isBlendingEnabled],
		};
	}
	record->depth_attachment_pixel_format = [descriptor depthAttachmentPixelFormat];
	record->stencil_attachment_pixel_format = [descriptor stencilAttachmentPixelFormat];
	record->raster_sample_count = [descriptor rasterSampleCount];
	record->alpha_to_coverage_enabled = [descriptor isAlphaToCoverageEnabled];
	record->alpha_to_one_enabled = [descriptor isAlphaToOneEnabled];
	record->rasterization_enabled = [descriptor isRasterizationEnabled];
}

static void attributes_record(id source, MandarinAttributeRecord *attributes, MandarinLayoutRecord *layouts)
{
	id declared = [source attributes];
	id laid = [source layouts];
	for (NSUInteger i = 0; i < 31; i++) {
		id attribute = [declared objectAtIndexedSubscript:i];
		attributes[i] = (MandarinAttributeRecord){
			.format = [attribute format],
			.offset = [attribute offset],
			.buffer_index = [attribute bufferIndex],
		};
		id layout = [laid objectAtIndexedSubscript:i];
		layouts[i] = (MandarinLayoutRecord){
			.stride = [layout stride],
			.step_function = [layout stepFunction],
			.step_rate = [layout stepRate],
		};
	}
}

static NSError *pipeline_error(const MandarinFailure *failure)
{
	return mandarin_error(MTLLibraryErrorDomain, failure->status == MandarinStatusUnsupported ? MTLLibraryErrorUnsupported
											    : MTLLibraryErrorCompileFailure,
			   failure);
}

static id binary_functions_error(NSError **error, const char *reason)
{
	MandarinFailure failure = {.status = MandarinStatusInvalid};
	snprintf(failure.reason, sizeof(failure.reason), "%s", reason);
	if (error) {
		*error = pipeline_error(&failure);
	}
	return nil;
}

/* The deprecated `MTLArgument`s are the bindings, whose values agree. */
@implementation MandarinGPURenderReflection

- (NSArray *)vertexArguments
{
	return self.vertexBindings;
}

- (NSArray *)fragmentArguments
{
	return self.fragmentBindings;
}

- (NSArray *)tileArguments
{
	return self.tileBindings ?: [NSArray array];
}

@end

@implementation MandarinGPUFunctionReflection
@end

@implementation MandarinGPUComputeReflection

- (NSArray *)arguments
{
	return self.bindings;
}

@end

@implementation MandarinGPUFunctionHandle

- (NSUInteger)functionType
{
	return _function->_functionType;
}

- (NSString *)name
{
	return _function->_name;
}

- (id)device
{
	return _function->_device;
}

- (MTLResourceID)gpuResourceID
{
	return (MTLResourceID){_value};
}

@end

@implementation MandarinGPUFunctionTable

- (MTLResourceID)gpuResourceID
{
	return (MTLResourceID){_gpuAddress};
}

- (void)setFunctions:(const id __unsafe_unretained[])functions withRange:(NSRange)range
{
	uint64_t *handles = calloc(range.length, sizeof(*handles));
	for (NSUInteger i = 0; i < range.length; i++) {
		handles[i] = functions[i] ? ((MandarinGPUFunctionHandle *)functions[i])->_value : 0;
	}
	MandarinSetFunctionsRequest request = {
		.table = _handle,
		.index = range.location,
		.handles = mandarin_span(handles, range.length * sizeof(*handles)),
	};
	MandarinEmpty nothing;
	MandarinFailure failure;
	MandarinSpans spans = {.reads = &request.handles, .read_count = 1};
	if (MANDARIN_CALL_SPANS(&_device->_gate, SetFunctions, &request, &nothing, spans, &failure) != MandarinStatusOk) {
		mandarin_report("setFunctions:withRange:", &failure);
	}
	free(handles);
}

- (void)setFunction:(id)function atIndex:(NSUInteger)index
{
	__unsafe_unretained id functions[1] = {function};
	[self setFunctions:functions withRange:(NSRange){index, 1}];
}

@end

/* The pipelines' shared ways to functions and tables. */
static id function_handle(MandarinGPUDevice *device, uint64_t pipeline, MandarinGPUFunction *function, uint64_t stage)
{
	MandarinFunctionHandleRequest request = {.pipeline = pipeline, .function = function->_handle, .stage = stage};
	MandarinFunctionHandleResponse response = {};
	MandarinFailure failure;
	if (MANDARIN_CALL(&device->_gate, FunctionHandle, &request, &response, &failure) != MandarinStatusOk) {
		mandarin_report("a function handle", &failure);
		return nil;
	}
	if (response.value == 0) {
		return nil;
	}
	MandarinGPUFunctionHandle *handle = [MandarinGPUFunctionHandle new];
	handle->_value = response.value;
	handle->_function = function;
	return handle;
}

static id named_in(NSArray *functions, NSString *name)
{
	for (NSUInteger i = 0; i < functions.count; i++) {
		if ([[functions[i] name] isEqualToString:name]) {
			return functions[i];
		}
	}
	return nil;
}

/* The visible function of `name` that `linked` links, by function or binary. */
static id linked_named(id linked, NSString *name)
{
	return named_in([linked functions], name) ?: named_in([linked binaryFunctions], name);
}

static id function_table(MandarinGPUDevice *device, id descriptor)
{
	MandarinNewFunctionTableRequest request = {.function_count = [descriptor functionCount]};
	MandarinBufferResponse response;
	MandarinFailure failure;
	if (MANDARIN_CALL(&device->_gate, NewFunctionTable, &request, &response, &failure) != MandarinStatusOk) {
		mandarin_report("a visible function table", &failure);
		return nil;
	}
	MandarinGPUFunctionTable *table = [[MandarinGPUFunctionTable alloc] initWithDevice:device
									    response:&response
									     options:MTLStorageModePrivate
										     << MTLResourceStorageModeShift
									      length:request.function_count
										      * sizeof(uint64_t)];
	table->_functionCount = request.function_count;
	return table;
}

@implementation MandarinGPURenderPipeline

- (MTLResourceID)gpuResourceID
{
	return (MTLResourceID){_resourceID};
}

- (BOOL)supportIndirectCommandBuffers
{
	return _supportIndirectCommandBuffers;
}

- (NSUInteger)maxTotalThreadsPerObjectThreadgroup
{
	return _maxTotalThreadsPerObjectThreadgroup;
}

/* A pipeline lives in the service. */
- (NSUInteger)allocatedSize
{
	return 0;
}

- (NSInteger)shaderValidation
{
	return 0;
}

- (NSUInteger)maxTotalThreadsPerThreadgroup
{
	return _maxTotalThreadsPerTileThreadgroup;
}

- (BOOL)threadgroupSizeMatchesTileSize
{
	return _threadgroupSizeMatchesTileSize;
}

- (NSUInteger)maxTotalThreadgroupsPerMeshGrid
{
	return _maxTotalThreadgroupsPerMeshGrid;
}

- (MTLSize)requiredThreadsPerTileThreadgroup
{
	return _requiredTileThreads;
}

- (MTLSize)requiredThreadsPerObjectThreadgroup
{
	return _requiredObjectThreads;
}

- (MTLSize)requiredThreadsPerMeshThreadgroup
{
	return _requiredMeshThreads;
}

- (id)newRenderPipelineDescriptorForSpecialization
{
	return [_descriptor copy];
}

- (NSUInteger)maxTotalThreadsPerMeshThreadgroup
{
	return _maxTotalThreadsPerMeshThreadgroup;
}

- (NSUInteger)objectThreadExecutionWidth
{
	return _objectThreadExecutionWidth;
}

- (NSUInteger)meshThreadExecutionWidth
{
	return _meshThreadExecutionWidth;
}

- (NSUInteger)imageblockSampleLength
{
	return _imageblockSampleLength;
}

- (NSUInteger)imageblockMemoryLengthForDimensions:(MTLSize)size
{
	return size.width * size.height * _imageblockSampleLength;
}

- (id)functionHandleWithFunction:(id)function stage:(NSUInteger)stage
{
	/* A tile pipeline's function links as a kernel's. */
	if (_tile) {
		return stage == MTLRenderStageTile ? function_handle(_device, _handle, function, 0) : nil;
	}
	return function_handle(_device, _handle, function, stage);
}

- (id)functionHandleWithName:(NSString *)name stage:(NSUInteger)stage
{
	id linked = stage == MTLRenderStageVertex	? _vertexLinked
		    : stage == MTLRenderStageFragment ? _fragmentLinked
		    : stage == MTLRenderStageObject   ? _objectLinked
		    : stage == MTLRenderStageMesh     ? _meshLinked
		    : stage == MTLRenderStageTile     ? _tileLinked
						      : nil;
	id function = linked_named(linked, name);
	return function ? [self functionHandleWithFunction:function stage:stage] : nil;
}

- (id)newVisibleFunctionTableWithDescriptor:(id)descriptor stage:(NSUInteger)stage
{
	(void)stage;
	return function_table(_device, descriptor);
}

- (id)newIntersectionFunctionTableWithDescriptor:(id)descriptor stage:(NSUInteger)stage
{
	(void)descriptor;
	(void)stage;
	return nil;
}

- (id)newRenderPipelineStateWithAdditionalBinaryFunctions:(id)functions error:(NSError **)error
{
	NSArray *vertex = [functions vertexAdditionalBinaryFunctions];
	NSArray *fragment = [functions fragmentAdditionalBinaryFunctions];
	NSArray *tile = [functions tileAdditionalBinaryFunctions];
	if (_tile) {
		if (!_descriptor || (tile.count && ![_descriptor supportAddingBinaryFunctions])) {
			return binary_functions_error(error, "the pipeline descriptor did not enable adding binary functions");
		}
		id descriptor = [_descriptor copy];
		[descriptor setLinkedFunctions:additional_functions([_descriptor linkedFunctions], tile)];
		return [_device tilePipeline:descriptor options:0 reflection:NULL archive:0 error:error];
	}
	if (tile.count) {
		return binary_functions_error(error, "tile functions are a tile pipeline's");
	}
	if (!_descriptor || (vertex.count && ![_descriptor supportAddingVertexBinaryFunctions])
	    || (fragment.count && ![_descriptor supportAddingFragmentBinaryFunctions])) {
		return binary_functions_error(error, "the pipeline descriptor did not enable adding binary functions");
	}
	id descriptor = [_descriptor copy];
	[descriptor setVertexLinkedFunctions:additional_functions([_descriptor vertexLinkedFunctions], vertex)];
	[descriptor setFragmentLinkedFunctions:additional_functions([_descriptor fragmentLinkedFunctions], fragment)];
	return [_device renderPipeline:descriptor options:0 reflection:NULL archive:0 error:error];
}

@end

@implementation MandarinGPUComputePipeline

- (MTLResourceID)gpuResourceID
{
	return (MTLResourceID){_resourceID};
}

- (BOOL)supportIndirectCommandBuffers
{
	return _supportIndirectCommandBuffers;
}

- (NSUInteger)maxTotalThreadsPerThreadgroup
{
	return _maxTotalThreadsPerThreadgroup;
}

/* A pipeline lives in the service, and no fixed thread count or persistent threadgroup exists. */
- (NSUInteger)allocatedSize
{
	return 0;
}

- (NSInteger)shaderValidation
{
	return 0;
}

- (NSInteger)forwardProgressUsage
{
	return _forwardProgress;
}

- (MTLSize)requiredThreadsPerThreadgroup
{
	return _requiredThreads;
}

- (id)functionHandleWithName:(NSString *)name
{
	id function = linked_named(_linked, name);
	return function ? function_handle(_device, _handle, function, 0) : nil;
}

- (NSUInteger)recommendedPersistentThreadgroupsPerGridForThreadsPerThreadgroup:(MTLSize)threads
{
	return 0;
}

- (NSUInteger)threadExecutionWidth
{
	return _threadExecutionWidth;
}

- (NSUInteger)staticThreadgroupMemoryLength
{
	return _staticThreadgroupMemoryLength;
}

- (NSUInteger)imageblockMemoryLengthForDimensions:(MTLSize)size
{
	return size.width * size.height * _imageblockBytes;
}

- (id)functionHandleWithFunction:(id)function
{
	return function_handle(_device, _handle, function, 0);
}

- (id)newVisibleFunctionTableWithDescriptor:(id)descriptor
{
	return function_table(_device, descriptor);
}

- (id)newIntersectionFunctionTableWithDescriptor:(id)descriptor
{
	(void)descriptor;
	return nil;
}

- (id)newComputePipelineStateWithAdditionalBinaryFunctions:(NSArray *)functions error:(NSError **)error
{
	if (!_descriptor) {
		return binary_functions_error(error, "the pipeline descriptor did not enable adding binary functions");
	}
	id descriptor = [_descriptor copy];
	[descriptor setLinkedFunctions:additional_functions([_descriptor linkedFunctions], functions)];
	return [_device computePipeline:descriptor options:0 reflection:NULL archive:0 error:error];
}

@end

@implementation MandarinGPUDevice (Pipelines)

- (id)newVisibleFunctionTableWithDescriptor:(id)descriptor
{
	return function_table(self, descriptor);
}

static id render_pipeline(MandarinGPUDevice *device, const MandarinRenderPipelineResponse *response, id descriptor,
			  BOOL indirect, BOOL mesh)
{
	MandarinGPURenderPipeline *pipeline = [[MandarinGPURenderPipeline alloc] initWithDevice:device
										   handle:response->handle];
	pipeline->_resourceID = response->resource_id;
	pipeline->_maxTotalThreadsPerObjectThreadgroup = response->max_total_threads_per_object_threadgroup;
	pipeline->_maxTotalThreadsPerMeshThreadgroup = response->max_total_threads_per_mesh_threadgroup;
	pipeline->_objectThreadExecutionWidth = response->object_thread_execution_width;
	pipeline->_meshThreadExecutionWidth = response->mesh_thread_execution_width;
	pipeline->_imageblockSampleLength = response->imageblock_sample_length;
	pipeline->_supportIndirectCommandBuffers = indirect;
	if (mesh) {
		pipeline->_maxTotalThreadgroupsPerMeshGrid = [descriptor maxTotalThreadgroupsPerMeshGrid];
		if ([descriptor respondsToSelector:@selector(requiredThreadsPerObjectThreadgroup)]) {
			pipeline->_requiredObjectThreads = [descriptor requiredThreadsPerObjectThreadgroup];
			pipeline->_requiredMeshThreads = [descriptor requiredThreadsPerMeshThreadgroup];
		}
		pipeline->_objectLinked = [[descriptor objectLinkedFunctions] copy];
		pipeline->_meshLinked = [[descriptor meshLinkedFunctions] copy];
	} else {
		pipeline->_vertexLinked = [[descriptor vertexLinkedFunctions] copy];
	}
	pipeline->_fragmentLinked = [[descriptor fragmentLinkedFunctions] copy];
	if (!mesh && ([descriptor supportAddingVertexBinaryFunctions] || [descriptor supportAddingFragmentBinaryFunctions])) {
		pipeline->_descriptor = [descriptor copy];
		[pipeline->_descriptor setVertexLinkedFunctions:[[descriptor vertexLinkedFunctions] copy]];
		[pipeline->_descriptor setFragmentLinkedFunctions:[[descriptor fragmentLinkedFunctions] copy]];
	}
	pipeline.label = [descriptor label];
	return pipeline;
}

- (id)newRenderPipelineStateWithDescriptor:(id)descriptor
				   options:(NSUInteger)options
				reflection:(id *)reflection
				     error:(NSError **)error
{
	return [self renderPipeline:descriptor options:options reflection:reflection archive:0 error:error];
}

- (id)renderPipeline:(id)descriptor
	     options:(NSUInteger)options
	  reflection:(id *)reflection
	     archive:(uint64_t)archive
	       error:(NSError **)error
{
	MandarinGPUFunction *vertex = [descriptor vertexFunction];
	MandarinGPUFunction *fragment = [descriptor fragmentFunction];
	id layout = [descriptor vertexDescriptor];
	BOOL indirect = [descriptor supportIndirectCommandBuffers];
	MandarinNewRenderPipelineRequest request = {
		.vertex_function = vertex->_handle,
		.fragment_function = fragment ? fragment->_handle : 0,
		.input_primitive_topology = [descriptor inputPrimitiveTopology],
		.max_vertex_amplification_count = [descriptor maxVertexAmplificationCount],
		.tessellation = {
			.partition_mode = [descriptor tessellationPartitionMode],
			.max_tessellation_factor = [descriptor maxTessellationFactor],
			.factor_format = [descriptor tessellationFactorFormat],
			.control_point_index_type = [descriptor tessellationControlPointIndexType],
			.factor_step_function = [descriptor tessellationFactorStepFunction],
			.output_winding_order = [descriptor tessellationOutputWindingOrder],
			.factor_scale_enabled = [descriptor isTessellationFactorScaleEnabled],
		},
		.flags = (layout ? MandarinPipelineFlags_DESCRIBED_INPUT : 0)
			 | (indirect ? MandarinPipelineFlags_INDIRECT_COMMAND_BUFFERS : 0),
	};
	targets_record(descriptor, &request.targets);
	if (layout) {
		attributes_record(layout, request.vertex_descriptor.attributes, request.vertex_descriptor.layouts);
	}
	NSArray *vertexLibraries, *fragmentLibraries;
	if (!stage_libraries(vertex, [descriptor vertexPreloadedLibraries], &vertexLibraries, error) ||
	    !stage_libraries(fragment, [descriptor fragmentPreloadedLibraries], &fragmentLibraries, error)) {
		return nil;
	}
	Linked linked = {};
	linked_functions(&linked, [descriptor vertexLinkedFunctions], vertexLibraries,
			 [descriptor maxVertexCallStackDepth], &request.vertex_linked_functions);
	linked_functions(&linked, [descriptor fragmentLinkedFunctions], fragmentLibraries,
			 [descriptor maxFragmentCallStackDepth], &request.fragment_linked_functions);
	request.archives = archives_record(&linked, descriptor, options, archive);
	MandarinRenderPipelineResponse response;
	MandarinFailure failure;
	MandarinSpans spans = {.reads = linked.spans, .read_count = linked.used};
	uint32_t status = MANDARIN_CALL_SPANS(&_gate, NewRenderPipeline, &request, &response, spans, &failure);
	linked_free(&linked);
	if (status != MandarinStatusOk) {
		if (error) {
			*error = pipeline_error(&failure);
		}
		return nil;
	}
	if (reflection) {
		MandarinGPURenderReflection *gathered = [MandarinGPURenderReflection new];
		if (options & MTLPipelineOptionBindingInfo) {
			gathered.vertexBindings = [MandarinGPUReflection bindingsOfFunction:vertex];
			gathered.fragmentBindings = fragment ? [MandarinGPUReflection bindingsOfFunction:fragment]
							     : [NSArray array];
		}
		*reflection = gathered;
	}
	return render_pipeline(self, &response, descriptor, indirect, NO);
}

- (id)newRenderPipelineStateWithDescriptor:(id)descriptor error:(NSError **)error
{
	return [self newRenderPipelineStateWithDescriptor:descriptor options:0 reflection:NULL error:error];
}

- (void)newRenderPipelineStateWithDescriptor:(id)descriptor
				     options:(NSUInteger)options
			   completionHandler:(void (^)(id, id, NSError *))handler
{
	dispatch_async(dispatch_get_global_queue(0, 0), ^{
		id reflection = nil;
		NSError *error = nil;
		id pipeline = [self newRenderPipelineStateWithDescriptor:descriptor
								 options:options
							      reflection:&reflection
								   error:&error];
		handler(pipeline, reflection, error);
	});
}

- (void)newRenderPipelineStateWithDescriptor:(id)descriptor completionHandler:(void (^)(id, NSError *))handler
{
	dispatch_async(dispatch_get_global_queue(0, 0), ^{
		NSError *error = nil;
		id pipeline = [self newRenderPipelineStateWithDescriptor:descriptor error:&error];
		handler(pipeline, error);
	});
}

- (id)newRenderPipelineStateWithMeshDescriptor:(id)descriptor
				       options:(NSUInteger)options
				    reflection:(id *)reflection
					 error:(NSError **)error
{
	return [self meshPipeline:descriptor options:options reflection:reflection archive:0 error:error];
}

/* Metal's base device answers its short forms with nil, so each is the full
 * form without options or reflection. */
- (id)newRenderPipelineStateWithMeshDescriptor:(id)descriptor error:(NSError **)error
{
	return [self newRenderPipelineStateWithMeshDescriptor:descriptor options:0 reflection:NULL error:error];
}

- (id)meshPipeline:(id)descriptor
	   options:(NSUInteger)options
	reflection:(id *)reflection
	   archive:(uint64_t)archive
	     error:(NSError **)error
{
	MandarinGPUFunction *object = [descriptor objectFunction];
	MandarinGPUFunction *mesh = [descriptor meshFunction];
	MandarinGPUFunction *fragment = [descriptor fragmentFunction];
	BOOL indirect = [descriptor supportIndirectCommandBuffers];
	MandarinNewMeshPipelineRequest request = {
		.object_function = object ? object->_handle : 0,
		.mesh_function = mesh->_handle,
		.fragment_function = fragment ? fragment->_handle : 0,
		.max_vertex_amplification_count = [descriptor maxVertexAmplificationCount],
		.max_total_threads_per_object_threadgroup = [descriptor maxTotalThreadsPerObjectThreadgroup],
		.max_total_threads_per_mesh_threadgroup = [descriptor maxTotalThreadsPerMeshThreadgroup],
		.payload_memory_length = [descriptor payloadMemoryLength],
		.flags = (indirect ? MandarinPipelineFlags_INDIRECT_COMMAND_BUFFERS : 0)
			 | ([descriptor objectThreadgroupSizeIsMultipleOfThreadExecutionWidth]
				    ? MandarinPipelineFlags_OBJECT_THREADGROUP_SIZE_IS_MULTIPLE_OF_WIDTH
				    : 0)
			 | ([descriptor meshThreadgroupSizeIsMultipleOfThreadExecutionWidth]
				    ? MandarinPipelineFlags_MESH_THREADGROUP_SIZE_IS_MULTIPLE_OF_WIDTH
				    : 0),
	};
	targets_record(descriptor, &request.targets);
	NSArray *objectLibraries, *meshLibraries, *fragmentLibraries;
	if (!stage_libraries(object, nil, &objectLibraries, error) || !stage_libraries(mesh, nil, &meshLibraries, error) ||
	    !stage_libraries(fragment, nil, &fragmentLibraries, error)) {
		return nil;
	}
	Linked linked = {};
	linked_functions(&linked, [descriptor objectLinkedFunctions], objectLibraries, 1, &request.object_linked_functions);
	linked_functions(&linked, [descriptor meshLinkedFunctions], meshLibraries, 1, &request.mesh_linked_functions);
	linked_functions(&linked, [descriptor fragmentLinkedFunctions], fragmentLibraries, 1,
			 &request.fragment_linked_functions);
	request.archives = archives_record(&linked, descriptor, options, archive);
	MandarinRenderPipelineResponse response;
	MandarinFailure failure;
	MandarinSpans spans = {.reads = linked.spans, .read_count = linked.used};
	uint32_t status = MANDARIN_CALL_SPANS(&_gate, NewMeshPipeline, &request, &response, spans, &failure);
	linked_free(&linked);
	if (status != MandarinStatusOk) {
		if (error) {
			*error = pipeline_error(&failure);
		}
		return nil;
	}
	if (reflection) {
		MandarinGPURenderReflection *gathered = [MandarinGPURenderReflection new];
		if (options & MTLPipelineOptionBindingInfo) {
			gathered.objectBindings = object ? [MandarinGPUReflection bindingsOfFunction:object]
							 : [NSArray array];
			gathered.meshBindings = [MandarinGPUReflection bindingsOfFunction:mesh];
			gathered.fragmentBindings = fragment ? [MandarinGPUReflection bindingsOfFunction:fragment]
							     : [NSArray array];
		}
		*reflection = gathered;
	}
	return render_pipeline(self, &response, descriptor, indirect, YES);
}

- (void)newRenderPipelineStateWithMeshDescriptor:(id)descriptor
					 options:(NSUInteger)options
			       completionHandler:(void (^)(id, id, NSError *))handler
{
	dispatch_async(dispatch_get_global_queue(0, 0), ^{
		id reflection = nil;
		NSError *error = nil;
		id pipeline = [self newRenderPipelineStateWithMeshDescriptor:descriptor
								     options:options
								  reflection:&reflection
								       error:&error];
		handler(pipeline, reflection, error);
	});
}

- (id)newRenderPipelineStateWithTileDescriptor:(id)descriptor
				       options:(NSUInteger)options
				    reflection:(id *)reflection
					 error:(NSError **)error
{
	return [self tilePipeline:descriptor options:options reflection:reflection archive:0 error:error];
}

/* A tile pipeline is a kernel of its pass's tiles in the service. */
- (id)tilePipeline:(id)descriptor
	   options:(NSUInteger)options
	reflection:(id *)reflection
	   archive:(uint64_t)archive
	     error:(NSError **)error
{
	MandarinGPUFunction *function = [descriptor tileFunction];
	MandarinNewTilePipelineRequest request = {
		.tile_function = function->_handle,
		.max_total_threads_per_threadgroup = [descriptor maxTotalThreadsPerThreadgroup],
		.raster_sample_count = [descriptor rasterSampleCount],
		.flags = [descriptor threadgroupSizeMatchesTileSize] ? MandarinPipelineFlags_THREADGROUP_SIZE_MATCHES_TILE_SIZE
								     : 0,
	};
	id colors = [descriptor colorAttachments];
	for (NSUInteger i = 0; i < 8; i++) {
		request.color_formats[i] = [[colors objectAtIndexedSubscript:i] pixelFormat];
	}
	NSArray *libraries;
	if (!stage_libraries(function, [descriptor preloadedLibraries], &libraries, error)) {
		return nil;
	}
	Linked linked = {};
	linked_functions(&linked, [descriptor linkedFunctions], libraries, [descriptor maxCallStackDepth],
			 &request.linked_functions);
	request.archives = archives_record(&linked, descriptor, options, archive);
	MandarinComputePipelineResponse response;
	MandarinFailure failure;
	MandarinSpans spans = {.reads = linked.spans, .read_count = linked.used};
	uint32_t status = MANDARIN_CALL_SPANS(&_gate, NewTilePipeline, &request, &response, spans, &failure);
	linked_free(&linked);
	if (status != MandarinStatusOk) {
		if (error) {
			*error = pipeline_error(&failure);
		}
		return nil;
	}
	if (reflection) {
		MandarinGPURenderReflection *gathered = [MandarinGPURenderReflection new];
		if (options & MTLPipelineOptionBindingInfo) {
			gathered.tileBindings = [MandarinGPUReflection bindingsOfFunction:function];
		}
		*reflection = gathered;
	}
	MandarinGPURenderPipeline *pipeline = [[MandarinGPURenderPipeline alloc] initWithDevice:self
										   handle:response.handle];
	pipeline->_tile = YES;
	pipeline->_threadgroupSizeMatchesTileSize = [descriptor threadgroupSizeMatchesTileSize];
	pipeline->_maxTotalThreadsPerTileThreadgroup = response.max_total_threads_per_threadgroup;
	pipeline->_imageblockSampleLength = response.imageblock_bytes;
	pipeline->_tileLinked = [[descriptor linkedFunctions] copy];
	if ([descriptor respondsToSelector:@selector(requiredThreadsPerThreadgroup)]) {
		pipeline->_requiredTileThreads = [descriptor requiredThreadsPerThreadgroup];
	}
	if ([descriptor supportAddingBinaryFunctions]) {
		pipeline->_descriptor = [descriptor copy];
		[pipeline->_descriptor setLinkedFunctions:[[descriptor linkedFunctions] copy]];
	}
	pipeline.label = [descriptor label];
	return pipeline;
}

- (void)newRenderPipelineStateWithTileDescriptor:(id)descriptor
					 options:(NSUInteger)options
			       completionHandler:(void (^)(id, id, NSError *))handler
{
	dispatch_async(dispatch_get_global_queue(0, 0), ^{
		id reflection = nil;
		NSError *error = nil;
		id pipeline = [self newRenderPipelineStateWithTileDescriptor:descriptor
								     options:options
								  reflection:&reflection
								       error:&error];
		handler(pipeline, reflection, error);
	});
}

- (id)newComputePipelineStateWithDescriptor:(id)descriptor
				    options:(NSUInteger)options
				 reflection:(id *)reflection
				      error:(NSError **)error
{
	return [self computePipeline:descriptor options:options reflection:reflection archive:0 error:error];
}

- (id)computePipeline:(id)descriptor
	      options:(NSUInteger)options
	   reflection:(id *)reflection
	      archive:(uint64_t)archive
		error:(NSError **)error
{
	MandarinGPUFunction *function = [descriptor computeFunction];
	id input = [descriptor stageInputDescriptor];
	BOOL indirect = [descriptor supportIndirectCommandBuffers];
	MandarinNewComputePipelineRequest request = {
		.compute_function = function->_handle,
		.max_total_threads_per_threadgroup = [descriptor maxTotalThreadsPerThreadgroup],
		.flags = (input ? MandarinPipelineFlags_DESCRIBED_INPUT : 0)
			 | (indirect ? MandarinPipelineFlags_INDIRECT_COMMAND_BUFFERS : 0)
			 | ([descriptor threadGroupSizeIsMultipleOfThreadExecutionWidth]
				    ? MandarinPipelineFlags_THREADGROUP_SIZE_IS_MULTIPLE_OF_WIDTH
				    : 0),
	};
	if (input) {
		attributes_record(input, request.stage_input.attributes, request.stage_input.layouts);
		request.stage_input.index_type = [input indexType];
		request.stage_input.index_buffer_index = [input indexBufferIndex];
	}
	NSArray *libraries;
	if (!stage_libraries(function, [descriptor preloadedLibraries], &libraries, error)) {
		return nil;
	}
	Linked linked = {};
	linked_functions(&linked, [descriptor linkedFunctions], libraries, [descriptor maxCallStackDepth],
			 &request.linked_functions);
	request.archives = archives_record(&linked, descriptor, options, archive);
	MandarinComputePipelineResponse response;
	MandarinFailure failure;
	MandarinSpans spans = {.reads = linked.spans, .read_count = linked.used};
	uint32_t status = MANDARIN_CALL_SPANS(&_gate, NewComputePipeline, &request, &response, spans, &failure);
	linked_free(&linked);
	if (status != MandarinStatusOk) {
		if (error) {
			*error = pipeline_error(&failure);
		}
		return nil;
	}
	if (reflection) {
		MandarinGPUComputeReflection *gathered = [MandarinGPUComputeReflection new];
		if (options & MTLPipelineOptionBindingInfo) {
			gathered.bindings = [MandarinGPUReflection bindingsOfFunction:function];
		}
		*reflection = gathered;
	}
	MandarinGPUComputePipeline *pipeline = [[MandarinGPUComputePipeline alloc] initWithDevice:self
										     handle:response.handle];
	pipeline->_resourceID = response.resource_id;
	pipeline->_maxTotalThreadsPerThreadgroup = response.max_total_threads_per_threadgroup;
	pipeline->_threadExecutionWidth = response.thread_execution_width;
	pipeline->_staticThreadgroupMemoryLength = response.static_threadgroup_memory_length;
	pipeline->_imageblockBytes = response.imageblock_bytes;
	pipeline->_supportIndirectCommandBuffers = indirect;
	if ([descriptor respondsToSelector:@selector(requiredThreadsPerThreadgroup)]) {
		pipeline->_requiredThreads = [descriptor requiredThreadsPerThreadgroup];
	}
	if ([descriptor respondsToSelector:@selector(forwardProgressUsage)]) {
		pipeline->_forwardProgress = [descriptor forwardProgressUsage];
	}
	pipeline->_linked = [[descriptor linkedFunctions] copy];
	if ([descriptor supportAddingBinaryFunctions]) {
		pipeline->_descriptor = [descriptor copy];
		[pipeline->_descriptor setLinkedFunctions:[[descriptor linkedFunctions] copy]];
	}
	pipeline.label = [descriptor label];
	return pipeline;
}

- (void)newComputePipelineStateWithDescriptor:(id)descriptor
				      options:(NSUInteger)options
			    completionHandler:(void (^)(id, id, NSError *))handler
{
	dispatch_async(dispatch_get_global_queue(0, 0), ^{
		id reflection = nil;
		NSError *error = nil;
		id pipeline = [self newComputePipelineStateWithDescriptor:descriptor
								  options:options
							       reflection:&reflection
								    error:&error];
		handler(pipeline, reflection, error);
	});
}

- (id)newComputePipelineStateWithFunction:(id)function
				  options:(NSUInteger)options
			       reflection:(id *)reflection
				    error:(NSError **)error
{
	id descriptor = [NSClassFromString(@"MTLComputePipelineDescriptor") new];
	[descriptor setComputeFunction:function];
	return [self newComputePipelineStateWithDescriptor:descriptor
						   options:options
						reflection:reflection
						     error:error];
}

- (id)newComputePipelineStateWithDescriptor:(id)descriptor error:(NSError **)error
{
	return [self newComputePipelineStateWithDescriptor:descriptor options:0 reflection:NULL error:error];
}

- (void)newComputePipelineStateWithDescriptor:(id)descriptor completionHandler:(void (^)(id, NSError *))handler
{
	dispatch_async(dispatch_get_global_queue(0, 0), ^{
		NSError *error = nil;
		id pipeline = [self newComputePipelineStateWithDescriptor:descriptor error:&error];
		handler(pipeline, error);
	});
}

- (id)newComputePipelineStateWithFunction:(id)function error:(NSError **)error
{
	return [self newComputePipelineStateWithFunction:function options:0 reflection:NULL error:error];
}

- (void)newComputePipelineStateWithFunction:(id)function
				    options:(NSUInteger)options
			  completionHandler:(void (^)(id, id, NSError *))handler
{
	dispatch_async(dispatch_get_global_queue(0, 0), ^{
		id reflection = nil;
		NSError *error = nil;
		id pipeline = [self newComputePipelineStateWithFunction:function
								options:options
							     reflection:&reflection
								  error:&error];
		handler(pipeline, reflection, error);
	});
}

- (void)newComputePipelineStateWithFunction:(id)function completionHandler:(void (^)(id, NSError *))handler
{
	dispatch_async(dispatch_get_global_queue(0, 0), ^{
		NSError *error = nil;
		id pipeline = [self newComputePipelineStateWithFunction:function error:&error];
		handler(pipeline, error);
	});
}

@end
