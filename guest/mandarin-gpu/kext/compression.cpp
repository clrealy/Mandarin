#include "compression.h"
#include "compression_policy.h"
#include "files.h"

#include <IOKit/IOLib.h>
#include <mandarin/compression.h>
#include <sys/errno.h>

void
mandarinTellNoCompression(vfs_context_t context, char *buffer)
{
	int length = 0;
	int error = mandarinReadFile(MANDARIN_COMPRESSION_PREFERENCES_PATH, buffer, kMandarinChunk, &length, context);
	if (!error && mandarin_compression_key_named(buffer, length, MANDARIN_COMPRESSION_KEY)) {
		IOLog("MandarinGPU: this GPU has no universal buffer compression; the global preferences name "
		      "%s already\n",
		    MANDARIN_COMPRESSION_KEY);
		return;
	}
	// A list too long to read here, or none yet: the job looks for itself.
	if (error && error != ENOENT && error != EFBIG) {
		IOLog("MandarinGPU: reading %s failed: %d\n", MANDARIN_COMPRESSION_PREFERENCES_PATH, error);
	}
	error = mandarinStage(MANDARIN_COMPRESSION_JOB_PATH, mandarin_compression_job, sizeof mandarin_compression_job,
	    mandarin_compression_job_sha256, 0644, context, buffer);
	if (error) {
		IOLog("MandarinGPU: this GPU has no universal buffer compression; staging the job that sets %s "
		      "failed: %d\n",
		    MANDARIN_COMPRESSION_KEY, error);
		return;
	}
	IOLog("MandarinGPU: this GPU has no universal buffer compression; staged the job that sets %s in the "
	      "global preferences\n",
	    MANDARIN_COMPRESSION_KEY);
}
