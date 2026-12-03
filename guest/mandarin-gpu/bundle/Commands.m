/*
 * Queues and command buffers. A command buffer's stream stays here until
 * commit, when the service replays it; completions arrive in serial order
 * within each queue on the device's queue. What the stream names stays
 * retained until then.
 */
#include "Bundle.h"

#include <stdatomic.h>

static CFTimeInterval host_time(void)
{
	mach_timebase_info_data_t timebase;
	mach_timebase_info(&timebase);
	return (double)mach_absolute_time() * timebase.numer / timebase.denom / 1e9;
}

@implementation MandarinGPUQueue {
	os_unfair_lock _lock;
	/* Enqueued command buffers, which commit in this order. */
	NSMutableArray *_enqueued;
}

- (instancetype)initWithDevice:(MandarinGPUDevice *)device
{
	self = [super init];
	if (self) {
		static uint64_t queues;
		_device = device;
		_identity = __atomic_add_fetch(&queues, 1, __ATOMIC_RELAXED);
		_lock = OS_UNFAIR_LOCK_INIT;
		_enqueued = [NSMutableArray arrayWithCapacity:16];
		_gpuPriority = 1;
		_backgroundGPUPriority = 2;
	}
	return self;
}

- (id)device
{
	return _device;
}

/* Everything a task holds is resident: `Residency.m`. */
- (void)addResidencySet:(id)set
{
}

- (void)addResidencySets:(const id __unsafe_unretained[])sets count:(NSUInteger)count
{
}

- (void)removeResidencySet:(id)set
{
}

- (void)removeResidencySets:(const id __unsafe_unretained[])sets count:(NSUInteger)count
{
}

- (id)commandBuffer
{
	return [[MandarinGPUCommandBuffer alloc] initWithQueue:self retainsReferences:YES logState:_logState];
}

- (id)commandBufferWithUnretainedReferences
{
	return [[MandarinGPUCommandBuffer alloc] initWithQueue:self retainsReferences:NO logState:_logState];
}

- (id)commandBufferWithDescriptor:(id)descriptor
{
	MandarinGPUCommandBuffer *buffer = [[MandarinGPUCommandBuffer alloc] initWithQueue:self
					  retainsReferences:[descriptor retainedReferences]
						   logState:[descriptor logState] ?: _logState];
	buffer.errorOptions = [descriptor errorOptions];
	return buffer;
}

- (void)insertDebugCaptureBoundary
{
}

- (void)enqueue:(MandarinGPUCommandBuffer *)buffer
{
	os_unfair_lock_lock(&_lock);
	[_enqueued addObject:buffer];
	os_unfair_lock_unlock(&_lock);
}

/* Commits the enqueued command buffers that are ready, from the first. */
- (void)flush
{
	os_unfair_lock_lock(&_lock);
	while (_enqueued.count) {
		MandarinGPUCommandBuffer *buffer = [_enqueued objectAtIndex:0];
		if (!buffer->_committed) {
			break;
		}
		[_enqueued removeObjectAtIndex:0];
		[buffer submit];
	}
	os_unfair_lock_unlock(&_lock);
}

@end

BOOL class_respondsToSelector(Class class, SEL selector);

/* The stages a pipeline descriptor of any kind may have. */
@protocol MandarinGPUStagedDescriptor
@optional
- (id)computeFunction;
- (id)vertexFunction;
- (id)fragmentFunction;
- (id)tileFunction;
- (id)objectFunction;
- (id)meshFunction;
@end

/* Appends to `names` each function of a pipeline state's descriptor that
 * `seen` does not yet hold. */
static void name_functions(id object, NSMutableSet *seen, NSMutableString *names)
{
	id<MandarinGPUStagedDescriptor> descriptor = object;
	Class type = [object class];
	id functions[6] = {};
	if (class_respondsToSelector(type, @selector(computeFunction)))
		functions[0] = [descriptor computeFunction];
	if (class_respondsToSelector(type, @selector(vertexFunction)))
		functions[1] = [descriptor vertexFunction];
	if (class_respondsToSelector(type, @selector(fragmentFunction)))
		functions[2] = [descriptor fragmentFunction];
	if (class_respondsToSelector(type, @selector(tileFunction)))
		functions[3] = [descriptor tileFunction];
	if (class_respondsToSelector(type, @selector(objectFunction)))
		functions[4] = [descriptor objectFunction];
	if (class_respondsToSelector(type, @selector(meshFunction)))
		functions[5] = [descriptor meshFunction];
	for (size_t i = 0; i < 6; i++) {
		id function = functions[i];
		NSString *name = function && class_respondsToSelector([function class], @selector(name)) ? [function name] : nil;
		if (name.length && ![seen containsObject:name]) {
			[names appendFormat:seen.count ? @",%@" : @"%@", name];
			[seen addObject:name];
		}
	}
}

@implementation MandarinGPUCommandBuffer {
	dispatch_group_t _scheduling;
	dispatch_group_t _completion;
	NSMutableArray *_scheduledHandlers, *_completedHandlers;
	/* The events it signals or waits on, whose kernel events it raises at completion. */
	NSMutableArray *_events;
	/* What it signals, as [event, value], for a refused commit to settle. */
	NSMutableArray *_signals;
	NSError *_error;
	_Atomic(NSUInteger) _status;
	NSUInteger _errorOptions;
	NSMutableArray *_encoderInfos;
	/* Synchronization notification blocks, in the order added. */
	NSMutableArray *_synchronization;
	os_unfair_lock _referencesLock;
	CFTimeInterval _kernelStart, _kernelEnd;
	bool _enqueued;
	bool _retains;
}

- (instancetype)initWithQueue:(MandarinGPUQueue *)queue
	    retainsReferences:(BOOL)retains
		     logState:(MandarinGPULogState *)logState
{
	self = [super init];
	if (self) {
		_queue = queue;
		_device = queue->_device;
		_retains = retains;
		_referencesLock = OS_UNFAIR_LOCK_INIT;
		/* The stream names its objects by handle until the service takes
		 * it, so even a buffer without retained references keeps them
		 * that long; one with them keeps them to completion. */
		_retained = [NSMutableArray arrayWithCapacity:64];
		_scheduling = dispatch_group_create();
		_completion = dispatch_group_create();
		_scheduledHandlers = [NSMutableArray arrayWithCapacity:2];
		_completedHandlers = [NSMutableArray arrayWithCapacity:2];
		_events = [NSMutableArray arrayWithCapacity:2];
		_status = MTLCommandBufferStatusNotEnqueued;
		_logState = logState;
		if (logState) {
			MandarinHandle buffer = {.handle = [logState bufferHandle]};
			mandarin_stream_entry(&_stream, MandarinCommandBufferCodeLogBuffer, &buffer, sizeof(buffer), NULL, 0);
		}
		dispatch_group_enter(_scheduling);
		dispatch_group_enter(_completion);
	}
	return self;
}

- (void)dealloc
{
	mandarin_stream_free(&_stream);
	dispatch_release(_scheduling);
	dispatch_release(_completion);
}

- (id)device
{
	return _device;
}

- (id)commandQueue
{
	return _queue;
}

- (BOOL)retainedReferences
{
	return _retains;
}

- (NSUInteger)errorOptions
{
	return _errorOptions;
}

- (void)setErrorOptions:(NSUInteger)options
{
	_errorOptions = options;
	_encoderInfos = options & MTLCommandBufferErrorOptionEncoderExecutionStatus
			? [NSMutableArray arrayWithCapacity:4]
			: nil;
}

- (MandarinGPUEncoderInfo *)recordEncoder
{
	if (!_encoderInfos) {
		return nil;
	}
	MandarinGPUEncoderInfo *info = [MandarinGPUEncoderInfo new];
	info.label = @"";
	info.debugSignposts = [NSArray array];
	os_unfair_lock_lock(&_referencesLock);
	[_encoderInfos addObject:info];
	os_unfair_lock_unlock(&_referencesLock);
	return info;
}

- (id)logs
{
	return mandarin_empty_logs();
}

- (NSUInteger)status
{
	return _status;
}

- (NSError *)error
{
	return _error;
}

- (void)use:(id)object
{
	if (object) {
		/* Parallel render encoders share this command buffer's references. */
		os_unfair_lock_lock(&_referencesLock);
		[_retained addObject:object];
		os_unfair_lock_unlock(&_referencesLock);
	}
}

- (void)enqueue
{
	if (!_enqueued) {
		_enqueued = true;
		_status = MTLCommandBufferStatusEnqueued;
		[_queue enqueue:self];
	}
}

- (void)commit
{
	[self executeSynchronizationNotifications:2];
	[self enqueue];
	_status = MTLCommandBufferStatusCommitted;
	_committed = true;
	[_queue flush];
}

/* Names, with the process (mandarin_report), the command buffer and the
 * functions of the pipelines it used, which the host's refusal cannot. */
- (void)reportRefusal:(const MandarinFailure *)failure
{
	NSMutableSet *seen = [NSMutableSet setWithCapacity:4];
	NSMutableString *names = [NSMutableString new];
	os_unfair_lock_lock(&_referencesLock);
	for (NSUInteger i = 0; i < _retained.count; i++) {
		id object = [_retained objectAtIndex:i];
		if ([object isKindOfClass:[MandarinGPUComputePipeline class]]) {
			name_functions(((MandarinGPUComputePipeline *)object)->_descriptor, seen, names);
		} else if ([object isKindOfClass:[MandarinGPURenderPipeline class]]) {
			name_functions(((MandarinGPURenderPipeline *)object)->_descriptor, seen, names);
		}
	}
	os_unfair_lock_unlock(&_referencesLock);
	NSString *what = [NSString stringWithFormat:@"commit of command buffer %@ using %@",
						    self.label.length ? self.label : @"-", seen.count ? names : @"no pipeline"];
	mandarin_report(what.UTF8String, failure);
}

/* The IOSurface a texture or buffer lies in, a view's its parent's, or NULL. */
static IOSurfaceRef surface_of(id object, BOOL *buffer)
{
	*buffer = NO;
	if ([object isKindOfClass:[MandarinGPUBuffer class]]) {
		*buffer = YES;
		return ((MandarinGPUBuffer *)object)->_surface;
	}
	for (int depth = 0; depth < 8 && [object isKindOfClass:[MandarinGPUTexture class]]; depth++) {
		MandarinGPUTexture *texture = object;
		if (texture->_surface) {
			return texture->_surface;
		}
		if ([texture->_buffer isKindOfClass:[MandarinGPUBuffer class]] && ((MandarinGPUBuffer *)texture->_buffer)->_surface) {
			return ((MandarinGPUBuffer *)texture->_buffer)->_surface;
		}
		object = texture->_parent;
	}
	return NULL;
}

/* The texture `object` views, or is, when the service keeps it in device
 * memory; nil for any other object. */
static MandarinGPUTexture *copied_root(id object)
{
	for (int depth = 0; depth < 8 && [object isKindOfClass:[MandarinGPUTexture class]]; depth++) {
		MandarinGPUTexture *texture = object;
		if (!texture->_parent) {
			return texture->_copied ? texture : nil;
		}
		object = texture->_parent;
	}
	return nil;
}

/* `SurfaceUse::SEED_ONLY`: a texture reported for its seed alone. */
#define SURFACE_USE_SEED_ONLY 1u

/* Each IOSurface object the command buffer used, once, with its surface's ID
 * and seed now, at its commit: the service refreshes its device-memory copy of
 * a sampled surface only when the seed changed, which the CPU's writes do.
 * Then each other live texture the service keeps in device memory whose seed
 * changed since a commit last reported it: the command buffer may sample it
 * unnamed, through an argument buffer or a residency set, and it keeps it
 * until the service took the report. */
- (void)reportSurfaces
{
	os_unfair_lock_lock(&_referencesLock);
	NSMutableSet *seen = nil;
	_seeds = nil;
	for (NSUInteger i = 0; i < _retained.count; i++) {
		id object = [_retained objectAtIndex:i];
		BOOL buffer;
		IOSurfaceRef surface = surface_of(object, &buffer);
		if (!surface) {
			continue;
		}
		if (!seen) {
			seen = [NSMutableSet setWithCapacity:8];
		}
		/* By identity: the driver's objects keep NSObject's equality. */
		if ([seen containsObject:object]) {
			continue;
		}
		[seen addObject:object];
		MandarinSurfaceUse use = {
			.object = ((MandarinGPUObject *)object)->_handle,
			.surface = IOSurfaceGetID(surface),
			.seed = IOSurfaceGetSeed(surface),
			.buffer = buffer ? 1 : 0,
		};
		mandarin_stream_entry(&_stream, MandarinCommandBufferCodeSurfaceUse, &use, sizeof(use), NULL, 0);
		MandarinGPUTexture *root = buffer ? nil : copied_root(object);
		if (root) {
			[self noteSeed:use.seed of:root];
		}
	}
	NSArray *copied = [_device copiedTextures];
	for (NSUInteger i = 0; i < copied.count; i++) {
		MandarinGPUTexture *texture = [copied objectAtIndex:i];
		BOOL buffer;
		IOSurfaceRef surface = surface_of(texture, &buffer);
		if (!surface || texture->_parent || [self notedSeedOf:texture]) {
			continue;
		}
		uint32_t seed = IOSurfaceGetSeed(surface);
		if (atomic_load(&texture->_reportedSeed) == (MANDARIN_SEED_KNOWN | seed)) {
			continue;
		}
		MandarinSurfaceUse use = {
			.object = texture->_handle,
			.surface = IOSurfaceGetID(surface),
			.seed = seed,
			.flags = SURFACE_USE_SEED_ONLY,
		};
		mandarin_stream_entry(&_stream, MandarinCommandBufferCodeSurfaceUse, &use, sizeof(use), NULL, 0);
		[_retained addObject:texture];
		[self noteSeed:seed of:texture];
	}
	os_unfair_lock_unlock(&_referencesLock);
}

- (void)noteSeed:(uint32_t)seed of:(MandarinGPUTexture *)texture
{
	if (!_seeds) {
		_seeds = [NSMutableArray arrayWithCapacity:4];
	}
	/* No strong C array: its cleanup would need a landing pad, which the
	 * bundle's link takes no unwind information for. */
	[_seeds addObject:texture];
	[_seeds addObject:[NSNumber numberWithUnsignedLongLong:seed]];
}

- (BOOL)notedSeedOf:(MandarinGPUTexture *)texture
{
	for (NSUInteger i = 0; i < _seeds.count; i += 2) {
		if ([_seeds objectAtIndex:i] == texture) {
			return YES;
		}
	}
	return NO;
}

/* Once the service accepted the commit: a later commit reports a seed again
 * only when it changed since, and the service has seen this one first. */
- (void)publishSeeds
{
	for (NSUInteger i = 0; i + 1 < _seeds.count; i += 2) {
		MandarinGPUTexture *texture = [_seeds objectAtIndex:i];
		uint64_t seed = [[_seeds objectAtIndex:i + 1] unsignedLongLongValue];
		atomic_store(&texture->_reportedSeed, MANDARIN_SEED_KNOWN | seed);
	}
	_seeds = nil;
}

/* Under the queue's lock, so serials follow the order of enqueue. */
- (void)submit
{
	_kernelStart = host_time();
	[_logState commandBufferStarted];
	[_device flushIndirect];
	[self reportSurfaces];
	MandarinCommitRequest request = {
		.commands = mandarin_span(_stream.bytes, _stream.length),
		.queue = _queue->_identity,
	};
	MandarinValue serial = {};
	MandarinFailure failure;
	MandarinSpans spans = {.reads = &request.commands, .read_count = 1};
	uint32_t status = MANDARIN_CALL_SPANS(&_device->_gate, Commit, &request, &serial, spans, &failure);
	if (status != MandarinStatusOk && status != MandarinStatusDeviceLost) {
		[self reportRefusal:&failure];
	}
	if (status != MandarinStatusOk) {
		_seeds = nil;
		[self dropUnretained];
		_kernelEnd = host_time();
		[_device failed:self with:failure];
		return;
	}
	mandarin_stream_free(&_stream);
	[self publishSeeds];
	_serial = serial.value;
	_kernelEnd = host_time();
	/* Noted first: a pooled buffer released with the references defers its
	 * place's reuse past every serial noted, this one included. */
	[_device noteSubmitted:_serial];
	[self dropUnretained];
	[_device track:self];
}

/* A buffer without retained references keeps its objects only until the
 * service took its stream. */
- (void)dropUnretained
{
	if (!_retains) {
		os_unfair_lock_lock(&_referencesLock);
		[_retained removeAllObjects];
		os_unfair_lock_unlock(&_referencesLock);
	}
}

/* On the device's queue, ahead of completion. */
- (void)didSchedule
{
	/* A completion notification can beat the device's queued scheduling callback. */
	if (_status >= MTLCommandBufferStatusScheduled) {
		return;
	}
	_status = MTLCommandBufferStatusScheduled;
	for (NSUInteger i = 0; i < _scheduledHandlers.count; i++) {
		((void (^)(id))[_scheduledHandlers objectAtIndex:i])(self);
	}
	[_scheduledHandlers removeAllObjects];
	dispatch_group_leave(_scheduling);
}

- (void)didCompleteWith:(const MandarinFailure *)failure
{
	[self didSchedule];
	/* What the GPU signaled reaches the kernel events before anyone learns
	 * the buffer completed. */
	os_unfair_lock_lock(&_referencesLock);
	NSArray *events = [_events copy];
	[_events removeAllObjects];
	os_unfair_lock_unlock(&_referencesLock);
	for (NSUInteger i = 0; i < events.count; i++) {
		[(MandarinGPUEvent *)[events objectAtIndex:i] publish];
	}
	if (failure && _serial == 0) {
		/* Refused: the service still applies its signals once its waits
		 * are met, which later completions publish. */
		for (NSUInteger i = 0; i < _signals.count; i++) {
			NSArray *pair = [_signals objectAtIndex:i];
			[_device settle:[pair objectAtIndex:0] at:[[pair objectAtIndex:1] unsignedLongLongValue]];
		}
	}
	if (failure) {
		_error = mandarin_command_error(failure, _encoderInfos, _serial != 0);
	}
	_status = failure ? MTLCommandBufferStatusError : MTLCommandBufferStatusCompleted;
	[_logState commandBufferEnded];
	dispatch_queue_t queue = (__bridge dispatch_queue_t)_queue.completionQueue;
	if (queue) {
		dispatch_async(queue, ^{
			[self finishCompletion];
		});
	} else {
		[self finishCompletion];
	}
}

- (void)finishCompletion
{
	for (NSUInteger i = 0; i < _completedHandlers.count; i++) {
		((void (^)(id))[_completedHandlers objectAtIndex:i])(self);
	}
	[_completedHandlers removeAllObjects];
	os_unfair_lock_lock(&_referencesLock);
	[_retained removeAllObjects];
	os_unfair_lock_unlock(&_referencesLock);
	dispatch_group_leave(_completion);
}

- (void)addScheduledHandler:(void (^)(id))handler
{
	[_scheduledHandlers addObject:[handler copy]];
}

/* Everything a task holds is resident: `Residency.m`. */
- (void)useResidencySet:(id)set
{
}

- (void)useResidencySets:(const id __unsafe_unretained[])sets count:(NSUInteger)count
{
}

/* What a synchronization notification block is told, as Metal lays it out. */
typedef struct {
	uint32_t phase, reserved;
	uint64_t scope;
	const id __unsafe_unretained *resources;
	uint64_t count;
} MandarinSynchronization;

- (void)addSynchronizationNotification:(BOOL (^)(id, const void *))block
{
	if (!block)
		return;
	if (!_synchronization)
		_synchronization = [NSMutableArray arrayWithCapacity:2];
	[_synchronization addObject:[block copy]];
}

- (void)executeSynchronizationNotifications:(int)phase
{
	[self executeSynchronizationNotifications:phase scope:0 resources:NULL count:0];
}

- (void)executeSynchronizationNotifications:(int)phase
				      scope:(uint64_t)scope
				  resources:(const id __unsafe_unretained *)resources
				      count:(uint64_t)count
{
	if (!_synchronization.count)
		return;
	MandarinSynchronization info = {
		.phase = (uint32_t)phase, .scope = scope, .resources = resources, .count = count,
	};
	bool final = (phase & ~1) == 2;
	/* A block may add another while it runs; that one waits for the next call. */
	NSUInteger count_before = _synchronization.count;
	for (NSUInteger i = 0; i < count_before;) {
		BOOL (^block)(id, const void *) = [_synchronization objectAtIndex:i];
		if (block(self, &info) || final) {
			[_synchronization removeObjectAtIndex:i];
			count_before--;
		} else {
			i++;
		}
	}
}

- (void)addCompletedHandler:(void (^)(id))handler
{
	[_completedHandlers addObject:[handler copy]];
}

- (void)waitUntilScheduled
{
	dispatch_group_wait(_scheduling, DISPATCH_TIME_FOREVER);
}

- (void)waitUntilCompleted
{
	dispatch_group_wait(_completion, DISPATCH_TIME_FOREVER);
}

- (CFTimeInterval)kernelStartTime
{
	return _status >= MTLCommandBufferStatusScheduled ? _kernelStart : 0;
}

- (CFTimeInterval)kernelEndTime
{
	return _status >= MTLCommandBufferStatusScheduled ? _kernelEnd : 0;
}

- (MandarinCommandBufferTimesResponse)times
{
	MandarinValue request = {.value = _serial};
	MandarinCommandBufferTimesResponse times = {};
	/* Metal answers 0 until the buffer completes, and for one the device
	 * refused, which never ran. */
	if (_serial == 0 || _status < MTLCommandBufferStatusCompleted)
		return times;
	MANDARIN_CALL(&_device->_gate, CommandBufferTimes, &request, &times, NULL);
	return times;
}

- (CFTimeInterval)GPUStartTime
{
	return [_device secondsOfTick:[self times].start];
}

- (CFTimeInterval)GPUEndTime
{
	return [_device secondsOfTick:[self times].end];
}

- (void)pushDebugGroup:(NSString *)name
{
	(void)name;
}

- (void)popDebugGroup
{
}

/* No fence reaches the window server, so a frame presents once the GPU finished it. */
- (void)presentDrawable:(id)drawable
{
	[self addCompletedHandler:^(id buffer) {
		(void)buffer;
		[drawable present];
	}];
}

- (void)presentDrawable:(id)drawable atTime:(CFTimeInterval)time
{
	[self addCompletedHandler:^(id buffer) {
		(void)buffer;
		[drawable presentAtTime:time];
	}];
}

- (void)presentDrawable:(id)drawable afterMinimumDuration:(CFTimeInterval)duration
{
	[self addCompletedHandler:^(id buffer) {
		(void)buffer;
		[drawable presentAfterMinimumDuration:duration];
	}];
}

/* This device's event for `event`, which the buffer holds to completion. */
- (MandarinGPUEvent *)eventFor:(id)event what:(const char *)what
{
	MandarinGPUEvent *ours = mandarin_event(_device, event);
	if (!ours) {
		MandarinFailure failure = {.reason = "not an event: neither this device's nor an IOSurface event"};
		mandarin_report(what, &failure);
		return nil;
	}
	os_unfair_lock_lock(&_referencesLock);
	if ([_events indexOfObjectIdenticalTo:ours] == NSNotFound) {
		[_events addObject:ours];
	}
	os_unfair_lock_unlock(&_referencesLock);
	return ours;
}

- (void)encodeSignalEvent:(id)event value:(uint64_t)value
{
	MandarinGPUEvent *ours = [self eventFor:event what:"encodeSignalEvent:value:"];
	if (!ours) {
		return;
	}
	if (!_signals) {
		_signals = [NSMutableArray arrayWithCapacity:2];
	}
	[_signals addObject:@[ ours, @(value) ]];
	MandarinEventCommand command = {.event = ours->_handle, .value = value};
	mandarin_stream_entry(&_stream, MandarinCommandBufferCodeSignalEvent, &command, sizeof(command), NULL, 0);
}

- (void)encodeWaitForEvent:(id)event value:(uint64_t)value
{
	MandarinGPUEvent *ours = [self eventFor:event what:"encodeWaitForEvent:value:"];
	if (!ours) {
		return;
	}
	[ours forwardAt:value];
	MandarinEventCommand command = {.event = ours->_handle, .value = value};
	mandarin_stream_entry(&_stream, MandarinCommandBufferCodeWaitForEvent, &command, sizeof(command), NULL, 0);
}

- (id)blitCommandEncoder
{
	MandarinGPUBlitEncoder *encoder = [[MandarinGPUBlitEncoder alloc] initWithCommandBuffer:self stream:&_stream];
	mandarin_stream_entry(&_stream, MandarinBlitCodeBegin, NULL, 0, NULL, 0);
	return encoder;
}

- (id)blitCommandEncoderWithDescriptor:(id)descriptor
{
	MandarinGPUBlitEncoder *encoder = [self blitCommandEncoder];
	[encoder sampleAttachments:[descriptor sampleBufferAttachments]];
	return encoder;
}

- (id)computeCommandEncoderWithDispatchType:(NSUInteger)type
{
	MandarinGPUComputeEncoder *encoder = [[MandarinGPUComputeEncoder alloc] initWithCommandBuffer:self stream:&_stream];
	encoder->_dispatchType = type;
	MandarinBeginCompute begin = {.dispatch_type = type};
	mandarin_stream_entry(&_stream, MandarinComputeCodeBegin, &begin, sizeof(begin), NULL, 0);
	return encoder;
}

- (id)computeCommandEncoder
{
	return [self computeCommandEncoderWithDispatchType:MTLDispatchTypeSerial];
}

- (id)computeCommandEncoderWithDescriptor:(id)descriptor
{
	MandarinGPUComputeEncoder *encoder = [self computeCommandEncoderWithDispatchType:[descriptor dispatchType]];
	[encoder sampleAttachments:[descriptor sampleBufferAttachments]];
	return encoder;
}

- (id)resourceStateCommandEncoder
{
	MandarinGPUResourceStateEncoder *encoder = [[MandarinGPUResourceStateEncoder alloc] initWithCommandBuffer:self
												     stream:&_stream];
	mandarin_stream_entry(&_stream, MandarinResourceStateCodeBegin, NULL, 0, NULL, 0);
	return encoder;
}

- (id)resourceStateCommandEncoderWithDescriptor:(id)descriptor
{
	MandarinGPUResourceStateEncoder *encoder = [self resourceStateCommandEncoder];
	[encoder sampleAttachments:[descriptor sampleBufferAttachments]];
	return encoder;
}

- (id)renderCommandEncoderWithDescriptor:(id)descriptor
{
	[self beginRender:descriptor];
	MandarinGPURenderEncoder *encoder = [[MandarinGPURenderEncoder alloc] initWithCommandBuffer:self stream:&_stream];
	mandarin_tile_size(descriptor, &encoder->_tileWidth, &encoder->_tileHeight);
	return encoder;
}

- (id)parallelRenderCommandEncoderWithDescriptor:(id)descriptor
{
	[self beginRender:descriptor];
	MandarinGPUParallelEncoder *encoder = [[MandarinGPUParallelEncoder alloc] initWithCommandBuffer:self
											   stream:&_stream];
	mandarin_tile_size(descriptor, &encoder->_tileWidth, &encoder->_tileHeight);
	return encoder;
}

void mandarin_tile_size(id descriptor, NSUInteger *width, NSUInteger *height)
{
	NSUInteger w = [descriptor tileWidth] ?: 32, h = [descriptor tileHeight] ?: 32;
	*width = w;
	*height = h < 16 ? 16 : h > w ? w : h;
}

/* An attachment over an IOSurface names the surface and its seed, which a
 * CPU's writes change: the device then knows when the surface changed under
 * what it rendered there before. */
static void pass_attachment(id attachment, MandarinPassAttachmentRecord *record)
{
	MandarinGPUTexture *texture = [attachment texture];
	MandarinGPUTexture *resolve = [attachment resolveTexture];
	IOSurfaceRef surface = texture ? texture->_surface : NULL;
	*record = (MandarinPassAttachmentRecord){
		.texture = texture ? texture->_handle : 0,
		.level = [attachment level],
		.slice = [attachment slice],
		.depth_plane = [attachment depthPlane],
		.resolve_texture = resolve ? resolve->_handle : 0,
		.resolve_level = [attachment resolveLevel],
		.resolve_slice = [attachment resolveSlice],
		.resolve_depth_plane = [attachment resolveDepthPlane],
		.load_action = [attachment loadAction],
		.store_action = [attachment storeAction],
		.store_action_options = [attachment storeActionOptions],
		.surface = surface ? IOSurfaceGetID(surface) : 0,
		.seed = surface ? IOSurfaceGetSeed(surface) : 0,
	};
}

- (void)beginRender:(id)descriptor
{
	MandarinBeginRender begin = {};
	id colors = [descriptor colorAttachments];
	for (NSUInteger i = 0; i < 8; i++) {
		id color = [colors objectAtIndexedSubscript:i];
		pass_attachment(color, &begin.color_attachments[i].attachment);
		[self use:[color texture]];
		[self use:[color resolveTexture]];
		MTLClearColor clear = [color clearColor];
		memcpy(begin.color_attachments[i].clear_color, &clear, sizeof(clear));
	}
	id depth = [descriptor depthAttachment];
	id stencil = [descriptor stencilAttachment];
	pass_attachment(depth, &begin.depth_attachment.attachment);
	pass_attachment(stencil, &begin.stencil_attachment.attachment);
	[self use:[depth texture]];
	[self use:[depth resolveTexture]];
	[self use:[stencil texture]];
	[self use:[stencil resolveTexture]];
	begin.depth_attachment.clear_depth = [depth clearDepth];
	begin.depth_attachment.resolve_filter = [depth depthResolveFilter];
	begin.stencil_attachment.clear_stencil = [stencil clearStencil];
	begin.stencil_attachment.resolve_filter = [stencil stencilResolveFilter];
	MandarinGPUBuffer *visibility = [descriptor visibilityResultBuffer];
	[self use:visibility];
	begin.visibility_result_buffer = visibility ? visibility->_handle : 0;
	begin.visibility_result_type = (uint64_t)[descriptor visibilityResultType];
	begin.render_target_array_length = [descriptor renderTargetArrayLength];
	begin.render_target_width = [descriptor renderTargetWidth];
	begin.render_target_height = [descriptor renderTargetHeight];
	begin.default_raster_sample_count = [descriptor defaultRasterSampleCount];
	begin.tile_width = [descriptor tileWidth];
	begin.tile_height = [descriptor tileHeight];
	begin.threadgroup_memory_length = [descriptor threadgroupMemoryLength];
	begin.imageblock_sample_length = [descriptor imageblockSampleLength];
	begin.rasterization_rate_map = [descriptor rasterizationRateMap] != nil;

	MTLSamplePosition positions[16];
	/* Metal validates a count it is given, so it answers how many first. */
	begin.sample_position_count = (uint32_t)[descriptor getSamplePositions:NULL count:0];
	if (begin.sample_position_count) {
		[descriptor getSamplePositions:positions count:begin.sample_position_count];
	}
	MandarinCounterSampleRecord samples[4 * 4];
	NSUInteger sample_count = 0;
	id attachments = [descriptor sampleBufferAttachments];
	for (NSUInteger i = 0; i < 4; i++) {
		id attachment = [attachments objectAtIndexedSubscript:i];
		MandarinGPUCounterSampleBuffer *buffer = [attachment sampleBuffer];
		if (!buffer) {
			continue;
		}
		[self use:buffer];
		const NSUInteger indices[4] = {
			[attachment startOfVertexSampleIndex],
			[attachment endOfVertexSampleIndex],
			[attachment startOfFragmentSampleIndex],
			[attachment endOfFragmentSampleIndex],
		};
		for (NSUInteger boundary = 0; boundary < 4; boundary++) {
			if (indices[boundary] != MTLCounterDontSample) {
				samples[sample_count++] = (MandarinCounterSampleRecord){
					.buffer = buffer->_handle,
					.index = indices[boundary],
					.boundary = boundary,
				};
			}
		}
	}
	begin.counter_sample_count = (uint32_t)sample_count;
	size_t positions_bytes = begin.sample_position_count * sizeof(positions[0]);
	uint8_t data[sizeof(positions) + sizeof(samples)];
	memcpy(data, positions, positions_bytes);
	memcpy(data + positions_bytes, samples, sample_count * sizeof(samples[0]));
	mandarin_stream_entry(&_stream, MandarinRenderCodeBegin, &begin, sizeof(begin), data,
			   positions_bytes + sample_count * sizeof(samples[0]));
}

@end
