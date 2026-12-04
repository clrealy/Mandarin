/* SPDX-License-Identifier: GPL-2.0-only */
/* Registration emission is projected from Linux init.h/moduleparam.h/module.h
 * at cc9de5d4b5ab6459f5774946aa3195ad51236fa8. Callback bodies are untouched.
 * Opt in AFTER original declarations and BEFORE the selected original TU.
 * Existing partial helper builds must not force this header. */
#ifndef MANDARIN_LINUX_REGISTRATION_H
#define MANDARIN_LINUX_REGISTRATION_H
#ifdef __cplusplus
#error "static registry capture requires a C translation unit"
#endif
#include <linux/module.h>
#include <mandarin/registry.h>
#if defined(MODULE) || defined(CONFIG_MODULES)
#error "static registry requires actual built-in Linux semantics"
#endif
#if !defined(MANDARIN_LINUX_REG_DOMAIN) || !defined(MANDARIN_LINUX_REG_UNIT) || \
    !defined(MANDARIN_LINUX_REG_UNIT_ORDINAL) || !defined(MANDARIN_LINUX_REG_GROUP_SYMBOL)
#error "registration requires explicit reviewed domain, TU and Kbuild group"
#endif

/* The manifest scanner enforces ASCII letter/alphanumeric domain/TU tokens.
 * One __COUNTER__ argument is expanded once before it is pasted/reused. */
#define MANDARIN_REG_NAME_I(domain, unit, kind, seq) \
 mandarin_linux_reg__##domain##__##unit##__##kind##__##seq
#define MANDARIN_REG_NAME_II(domain, unit, kind, seq) \
 MANDARIN_REG_NAME_I(domain, unit, kind, seq)
#define MANDARIN_REG_NAME(kind, seq) \
 MANDARIN_REG_NAME_II(MANDARIN_LINUX_REG_DOMAIN, MANDARIN_LINUX_REG_UNIT, kind, seq)
#define MANDARIN_REG_TEXT_I(domain, unit, seq) mandarin_linux_info__##domain##__##unit##__##seq
#define MANDARIN_REG_TEXT_II(domain, unit, seq) MANDARIN_REG_TEXT_I(domain, unit, seq)
#define MANDARIN_REG_TEXT(seq) MANDARIN_REG_TEXT_II(MANDARIN_LINUX_REG_DOMAIN, MANDARIN_LINUX_REG_UNIT, seq)
#define MANDARIN_REG_UNIT_I(domain, unit) mandarin_linux_unit__##domain##__##unit
#define MANDARIN_REG_UNIT_II(domain, unit) MANDARIN_REG_UNIT_I(domain, unit)
#define MANDARIN_REG_UNIT MANDARIN_REG_UNIT_II(MANDARIN_LINUX_REG_DOMAIN, MANDARIN_LINUX_REG_UNIT)
extern const struct mandarin_linux_build_group MANDARIN_LINUX_REG_GROUP_SYMBOL;
extern const struct mandarin_linux_build_unit MANDARIN_REG_UNIT;
#define MANDARIN_REG_CAPTURE_I(domain, unit) mandarin_linux_capture__##domain##__##unit
#define MANDARIN_REG_CAPTURE_II(domain, unit) MANDARIN_REG_CAPTURE_I(domain, unit)
/* Proves capture was included even for selected units with no registrations. */
const struct mandarin_linux_build_unit *const
 MANDARIN_REG_CAPTURE_II(MANDARIN_LINUX_REG_DOMAIN, MANDARIN_LINUX_REG_UNIT) __used = &MANDARIN_REG_UNIT;
#define MANDARIN_REG_HEADER(kind, lev, fl, seq) \
 { MANDARIN_LINUX_REGISTRY_ABI, kind, lev, fl, MANDARIN_LINUX_REG_UNIT_ORDINAL, seq }
#define MANDARIN_REG_CONTEXT &MANDARIN_LINUX_REG_GROUP_SYMBOL, &MANDARIN_REG_UNIT
#define MANDARIN_REG_INIT_I(fn, kind, lev, fl, code, seq) \
 const struct mandarin_linux_init_record MANDARIN_REG_NAME(code, seq) __used = { \
  MANDARIN_REG_HEADER(kind, lev, fl, seq), MANDARIN_REG_CONTEXT, __stringify(fn), fn }
#define MANDARIN_REG_INIT(fn, kind, lev, fl, code, seq) \
 MANDARIN_REG_INIT_I(fn, kind, lev, fl, code, seq)
#define MANDARIN_REG_EXIT_I(fn, kind, code, seq) \
 const struct mandarin_linux_exit_record MANDARIN_REG_NAME(code, seq) __used = { \
  MANDARIN_REG_HEADER(kind, -1, 0, seq), MANDARIN_REG_CONTEXT, __stringify(fn), fn }
#define MANDARIN_REG_EXIT(fn, kind, code, seq) MANDARIN_REG_EXIT_I(fn, kind, code, seq)

/* Preserve the actual IDs supported by original __define_initcall. */
#define MANDARIN_REG_LEVEL_early MANDARIN_LINUX_REG_EARLY_LEVEL
#define MANDARIN_REG_LEVEL_rootfs MANDARIN_LINUX_REG_ROOTFS_LEVEL
#define MANDARIN_REG_SYNC_early 0
#define MANDARIN_REG_SYNC_rootfs 0
#define MANDARIN_REG_LEVEL_0 0
#define MANDARIN_REG_SYNC_0 0
#define MANDARIN_REG_LEVEL_1 1
#define MANDARIN_REG_SYNC_1 0
#define MANDARIN_REG_LEVEL_1s 1
#define MANDARIN_REG_SYNC_1s MANDARIN_LINUX_REG_SYNC
#define MANDARIN_REG_LEVEL_2 2
#define MANDARIN_REG_SYNC_2 0
#define MANDARIN_REG_LEVEL_2s 2
#define MANDARIN_REG_SYNC_2s MANDARIN_LINUX_REG_SYNC
#define MANDARIN_REG_LEVEL_3 3
#define MANDARIN_REG_SYNC_3 0
#define MANDARIN_REG_LEVEL_3s 3
#define MANDARIN_REG_SYNC_3s MANDARIN_LINUX_REG_SYNC
#define MANDARIN_REG_LEVEL_4 4
#define MANDARIN_REG_SYNC_4 0
#define MANDARIN_REG_LEVEL_4s 4
#define MANDARIN_REG_SYNC_4s MANDARIN_LINUX_REG_SYNC
#define MANDARIN_REG_LEVEL_5 5
#define MANDARIN_REG_SYNC_5 0
#define MANDARIN_REG_LEVEL_5s 5
#define MANDARIN_REG_SYNC_5s MANDARIN_LINUX_REG_SYNC
#define MANDARIN_REG_LEVEL_6 6
#define MANDARIN_REG_SYNC_6 0
#define MANDARIN_REG_LEVEL_6s 6
#define MANDARIN_REG_SYNC_6s MANDARIN_LINUX_REG_SYNC
#define MANDARIN_REG_LEVEL_7 7
#define MANDARIN_REG_SYNC_7 0
#define MANDARIN_REG_LEVEL_7s 7
#define MANDARIN_REG_SYNC_7s MANDARIN_LINUX_REG_SYNC

#undef __define_initcall
#define __define_initcall(fn, id) \
 MANDARIN_REG_INIT(fn, MANDARIN_LINUX_REG_INIT, MANDARIN_REG_LEVEL_##id, \
                MANDARIN_REG_SYNC_##id, i, __COUNTER__);
#undef module_init
#define module_init(fn) \
 MANDARIN_REG_INIT(fn, MANDARIN_LINUX_REG_MODULE_INIT, 6, 0, m, __COUNTER__);
#undef __exitcall
#define __exitcall(fn) MANDARIN_REG_EXIT(fn, MANDARIN_LINUX_REG_EXIT, x, __COUNTER__)
#undef module_exit
#define module_exit(fn) MANDARIN_REG_EXIT(fn, MANDARIN_LINUX_REG_MODULE_EXIT, e, __COUNTER__);
#undef console_initcall
#define console_initcall(fn) \
 MANDARIN_REG_INIT(fn, MANDARIN_LINUX_REG_CONSOLE, MANDARIN_LINUX_REG_CONSOLE_LEVEL, \
                0, c, __COUNTER__);

/* Exact original kernel_param declaration, including its symbol identity.
 * Only platform section emission is replaced, then a sidecar roots it. */
#define MANDARIN_REG_PARAM_I(prefix, name, ops, arg, perm, level, flags, seq) \
 static_assert(sizeof("" prefix) - 1 <= __MODULE_NAME_LEN); \
 static const char __param_str_##name[] = prefix #name; \
 static struct kernel_param __moduleparam_const __param_##name \
  __used __aligned(__alignof__(struct kernel_param)) = { \
   __param_str_##name, THIS_MODULE, ops, VERIFY_OCTAL_PERMISSIONS(perm), \
   level, flags, { arg } }; \
 const struct mandarin_linux_parameter_record MANDARIN_REG_NAME(p, seq) __used = { \
  MANDARIN_REG_HEADER(MANDARIN_LINUX_REG_PARAMETER, level, 0, seq), MANDARIN_REG_CONTEXT, \
  __param_str_##name, &__param_##name }
#define MANDARIN_REG_PARAM(prefix, name, ops, arg, perm, level, flags, seq) \
 MANDARIN_REG_PARAM_I(prefix, name, ops, arg, perm, level, flags, seq)
#undef __module_param_call
#define __module_param_call(prefix, name, ops, arg, perm, level, flags) \
 MANDARIN_REG_PARAM(prefix, name, ops, arg, perm, level, flags, __COUNTER__)

/* The setup target may genuinely be NULL for an obsolete option. */
#define MANDARIN_REG_SETUP_KIND_0 MANDARIN_LINUX_REG_SETUP
#define MANDARIN_REG_SETUP_KIND_1 MANDARIN_LINUX_REG_EARLY
#define MANDARIN_REG_SETUP_CODE_0 s
#define MANDARIN_REG_SETUP_CODE_1 a
#define MANDARIN_REG_SETUP_I(str, fn, early, seq) \
 const struct mandarin_linux_setup_record \
 MANDARIN_REG_NAME(MANDARIN_REG_SETUP_CODE_##early, seq) __used = { \
  MANDARIN_REG_HEADER(MANDARIN_REG_SETUP_KIND_##early, -1, 0, seq), \
  MANDARIN_REG_CONTEXT, str, fn }
#define MANDARIN_REG_SETUP(str, fn, early, seq) MANDARIN_REG_SETUP_I(str, fn, early, seq)
#undef __setup_param
#define __setup_param(str, unique_id, fn, early) \
 MANDARIN_REG_SETUP(str, fn, early, __COUNTER__)

#define MANDARIN_REG_INFO_I(tag, info, seq) \
 static_assert(sizeof(info) - 1 == __builtin_strlen(info), \
  "MODULE_INFO(" #tag ", ...) contains embedded NUL byte"); \
 static const char MANDARIN_REG_TEXT(seq)[] __used __aligned(1) = \
  __MODULE_INFO_PREFIX __stringify(tag) "=" info; \
 const struct mandarin_linux_info_record MANDARIN_REG_NAME(f, seq) __used = { \
  MANDARIN_REG_HEADER(MANDARIN_LINUX_REG_INFO, -1, 0, seq), MANDARIN_REG_CONTEXT, \
  __stringify(tag), MANDARIN_REG_TEXT(seq) }
#define MANDARIN_REG_INFO(tag, info, seq) MANDARIN_REG_INFO_I(tag, info, seq)
#undef MODULE_INFO
#define MODULE_INFO(tag, info) MANDARIN_REG_INFO(tag, info, __COUNTER__)

/* Original declaration's type and address are compiler-checked here. This
 * metadata does not register a driver or manufacture any matching IDs. */
#define MANDARIN_REG_DEVICE_I(type, name, seq) \
 const struct mandarin_linux_device_record MANDARIN_REG_NAME(d, seq) __used = { \
  MANDARIN_REG_HEADER(MANDARIN_LINUX_REG_DEVICE, -1, 0, seq), MANDARIN_REG_CONTEXT, \
  __stringify(type), &(name), sizeof(name) }
#define MANDARIN_REG_DEVICE(type, name, seq) MANDARIN_REG_DEVICE_I(type, name, seq)
#undef MODULE_DEVICE_TABLE
#define MODULE_DEVICE_TABLE(type, name) MANDARIN_REG_DEVICE(type, name, __COUNTER__)
#endif
