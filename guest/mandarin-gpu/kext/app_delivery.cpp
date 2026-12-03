#include "app_delivery.h"
#include "files.h"

#include <IOKit/IOLib.h>
#include <mandarin/app.h>
#include <sys/errno.h>

#if MANDARIN_APP_PRESENT

/* The longest identifier or version compared; longer ones are not Mandarin's. */
static const unsigned long kStringBytes = 64;

/* Fills `installed` from the app at MANDARIN_APP_PATH, through `buffer`. */
static int
inspect(struct mandarin_app_installed *installed, char identifier[kStringBytes], char version[kStringBytes],
    vfs_context_t context, char *buffer)
{
	vnode_t app = NULLVP;
	int error = vnode_lookup(MANDARIN_APP_PATH, VNODE_LOOKUP_NOFOLLOW, &app, context);
	if (error == ENOENT) {
		return 0;
	}
	if (error) {
		return error;
	}
	installed->present = 1;
	bool directory = vnode_isdir(app);
	vnode_put(app);
	if (!directory) {
		return 0;
	}
	int length = 0;
	error = mandarinReadFile(MANDARIN_APP_PATH "/Contents/Info.plist", buffer, kMandarinChunk, &length, context);
	if (error == ENOENT || error == EFBIG || error == ELOOP || error == EFTYPE) {
		return 0;
	}
	if (error) {
		return error;
	}
	installed->readable = mandarin_app_plist_string(buffer, length, "CFBundleIdentifier", identifier, kStringBytes) &&
	    mandarin_app_plist_string(buffer, length, "CFBundleShortVersionString", version, kStringBytes);
	installed->identifier = identifier;
	installed->version = version;
	if (!installed->readable) {
		return 0;
	}
	installed->files_match = 1;
	for (const mandarin_app_file &file : mandarin_app_files) {
		char path[256];
		int written = snprintf(path, sizeof path, "%s/%s", MANDARIN_APP_PATH, file.path);
		if (written < 0 || size_t(written) >= sizeof path) {
			// `cargo xtask guest` refuses such paths; a cut one would never match.
			return ENAMETOOLONG;
		}
		bool same = false;
		error = mandarinMatches(path, file.sha256, file.length, context, buffer, &same);
		// Something else in the file's place (a link, a FIFO) differs.
		if (error && error != ENOENT && error != ELOOP && error != EFTYPE) {
			return error;
		}
		if (!same) {
			installed->files_match = 0;
			break;
		}
	}
	return 0;
}

const char *
mandarinDeliverApp(vfs_context_t context, char *buffer)
{
	struct mandarin_app_installed installed = {0, 0, "", "", 0};
	char identifier[kStringBytes] = "";
	char version[kStringBytes] = "";
	int error = inspect(&installed, identifier, version, context, buffer);
	if (error) {
		IOLog("MandarinGPU: reading %s failed: %d; Mandarin.app is not staged\n", MANDARIN_APP_PATH, error);
		return MANDARIN_APP_FAILED_REPORT;
	}
	switch (mandarin_app_decide(&installed, MANDARIN_APP_IDENTIFIER, MANDARIN_APP_VERSION)) {
	case MANDARIN_APP_CURRENT:
		IOLog("MandarinGPU: Mandarin.app %s (%s) is current\n", MANDARIN_APP_VERSION, MANDARIN_APP_REVISION);
		return MANDARIN_APP_CURRENT_REPORT;
	case MANDARIN_APP_KEEP_NEWER:
		IOLog("MandarinGPU: keeping the installed Mandarin.app %s, newer than this build's %s\n", version,
		    MANDARIN_APP_VERSION);
		return MANDARIN_APP_NEWER_REPORT;
	case MANDARIN_APP_KEEP_FOREIGN:
		IOLog("MandarinGPU: %s is not a Mandarin.app this build can compare; leaving it\n", MANDARIN_APP_PATH);
		return MANDARIN_APP_FOREIGN_REPORT;
	case MANDARIN_APP_INSTALL:
		break;
	}
	// The archive first: the job installs only after this boot's report,
	// which follows both files' checks.
	error = mandarinStage(MANDARIN_APP_ARCHIVE_PATH, mandarin_app_archive, sizeof mandarin_app_archive,
	    mandarin_app_archive_sha256, 0600, context, buffer);
	if (!error) {
		error = mandarinStage(MANDARIN_APP_JOB_PATH, mandarin_app_job, sizeof mandarin_app_job, mandarin_app_job_sha256, 0644,
		    context, buffer);
	}
	if (error) {
		IOLog("MandarinGPU: staging Mandarin.app failed: %d\n", error);
		return MANDARIN_APP_FAILED_REPORT;
	}
	IOLog("MandarinGPU: staged Mandarin.app %s (%s) for its install job\n", MANDARIN_APP_VERSION, MANDARIN_APP_REVISION);
	return MANDARIN_APP_STAGED;
}

#else

const char *
mandarinDeliverApp(vfs_context_t, char *)
{
	IOLog("MandarinGPU: this mandarin.efi carries no Mandarin.app; nothing is installed or changed\n");
	return MANDARIN_APP_ABSENT_REPORT;
}

#endif
