# GT-S7560 CM11 ELF imports on CM13 (ARM32)

**UNBUILT / UNVERIFIED.** Companion to the [22-ELF dependency table](PORTING_NOTES.md#legacy-graphics-elf-dependency-map). Each row groups literal names with the same binding, class and provider in one input ELF. The [source index](#provider-source-files) maps the platform names to files. No target system image or matched proprietary instructions were available for link or layout checks.

| Class | Meaning for this port |
| --- | --- |
| A | Present as-is in CM13 ARM32 source/export contract. The build must still export it at the required version and in the load group. |
| D | Different signature or layout. D? means the name is present but caller-owned private layout is unknown. D → S? marks an absent old entry for which a real adapter is plausible after the stated layout checks. |
| S | Missing but shimmable with preserved semantics; no unconditional graphics shim is established from these reports. |
| N | Missing from the CM13 baseline and not safely replaceable by a shim. A **matched export** resolves the name as-is when the identified companion is installed. Genlock and STLport need real implementations. |
| ? | Evidence qualifier, not another class. A? has source but unknown runtime visibility. N? has no demonstrated compatible CM13 provider or safe shim; candidates are lookup leads, not verified bindings. For proprietary candidates the implementation source and exact exporting ELF are **unknown**. |

`U` is strong. `w` is undefined weak: an unresolved weak reference can relocate to zero; executing a path which calls it unguarded can still fail. `DT_NEEDED` applies even when no imported name is attributed to that DSO. Presence is not structural, semantic, or execution evidence.

<a id="elf-01"></a>

## /system/lib/egl/eglsubAndroid.so

| Binding | Class | Provider | Imports |
| --- | --- | --- | --- |
| U | A | `libc.so` | `__aeabi_unwind_cpp_pr0` `__aeabi_unwind_cpp_pr1` `__cxa_finalize` `__errno` `__stack_chk_fail` `__stack_chk_guard` `atoi` `close` `free` `getlogin` `ioctl` `malloc` `memcpy` `memset` `mmap` `munmap` `open` `prctl` `pthread_cond_destroy` `pthread_cond_init` `pthread_cond_signal` `pthread_cond_wait` `pthread_create` `pthread_exit` `pthread_join` `pthread_mutex_destroy` `pthread_mutex_init` `pthread_mutex_lock` `pthread_mutex_unlock` `setpriority` `snprintf` `strerror` `strncmp` |
| U | A | `libcutils.so` | `ashmem_create_region` `ashmem_set_prot_region` `property_get` |
| U | A | `libdl.so` | `dlclose` `dlopen` `dlsym` |
| U | A | `libhardware.so` | `hw_get_module` |
| U | A | `libstdc++.so` | `_ZdlPv` `_Znwj` |
| U | D → S? | `libgui.so` — `frameworks/native/libs/gui/SurfaceComposerClient.cpp` (token overload; old entry absent) | `_ZN7android21SurfaceComposerClient14getDisplayInfoEiPNS_11DisplayInfoE` |
| U | D? | `libgui.so` — `frameworks/native/libs/gui/SurfaceComposerClient.cpp` (constructor; name present) | `_ZN7android21SurfaceComposerClientC1Ev` |
| U | N | `/system/lib/egl/libEGL_adreno200.so` (matched export) | `eglGetCurrentThreadState` |
| U | N | `/system/lib/libgsl.so` (matched export) | `g_alogDebugMask` `gfx_os_sleep` `gsl_add_timestamp_event` `gsl_device_getinfo` `gsl_device_open` `gsl_memory_alloc_pure` `gsl_memory_free_pure` `gsl_memory_map_fd_pure` `gsl_memory_unmap_addr_pure` `gsl_memory_write` `os_alog` `os_calloc` `os_free` `os_malloc` `os_memset` `os_mutex_create` `os_mutex_free` `os_mutex_lock` `os_mutex_unlock` `os_snprintf` |
| U | N | `libgenlock.so` — Kyle `libgenlock/genlock.cpp` | `genlock_lock_buffer` `genlock_unlock_buffer` `genlock_write_to_read` |

<a id="elf-02"></a>

## /system/lib/egl/libEGL_adreno200.so

| Binding | Class | Provider | Imports |
| --- | --- | --- | --- |
| U | A | `libc.so` | `__aeabi_idiv` `__aeabi_uidiv` `__aeabi_unwind_cpp_pr0` `__aeabi_unwind_cpp_pr1` `__cxa_finalize` `__stack_chk_fail` `__stack_chk_guard` `fclose` `fopen` `fread` `free` `fwrite` `getenv` `malloc` `memcpy` `memset` `pthread_equal` `pthread_self` `realloc` `snprintf` |
| U | A | `libdl.so` | `dlclose` `dlerror` `dlopen` `dlsym` |
| U | N | `/system/lib/libgsl.so` (matched export) | `g_alogDebugMask` `get_panel_settings` `gfx_os_sleep` `gsl_cffdump_surface_params_write` `gsl_cffdump_writeverifyfile` `gsl_command_waittimestamp` `gsl_device_close` `gsl_device_getinfo` `gsl_device_open` `gsl_library_close` `gsl_library_open` `gsl_memory_alloc_pure` `gsl_memory_free_pure` `gsl_set_pwrctrl` `gsllib` `os_alog` `os_calloc` `os_free` `os_lib_getaddr` `os_lib_map` `os_lib_unmap` `os_log` `os_log_get_flags` `os_malloc` `os_memcmp` `os_memcpy` `os_memset` `os_mutex_create` `os_mutex_free` `os_mutex_lock` `os_mutex_open` `os_mutex_unlock` `os_nameshare_free` `os_nameshare_malloc` `os_nameshare_map` `os_process_getid` `os_snprintf` `os_strcmp` `os_strlcat` `os_strlcpy` `os_strlen` `os_strncmp` `os_timestamp` `os_tls_alloc` `os_tls_free` `os_tls_write` |

<a id="elf-03"></a>

## /system/lib/egl/libGLESv1_CM_adreno200.so

| Binding | Class | Provider | Imports |
| --- | --- | --- | --- |
| U | A | `libc.so` | `__aeabi_ldivmod` `__aeabi_unwind_cpp_pr0` `__aeabi_unwind_cpp_pr1` `__cxa_finalize` `__stack_chk_fail` `__stack_chk_guard` `fclose` `fopen` `fprintf` `fputc` `fputs` `fwrite` `memcmp` `memcpy` `memset` `snprintf` |
| U | A | `libdl.so` | `dlclose` `dlopen` `dlsym` |
| U | A | `libm.so` | `cos` `floor` `sqrt` |
| U | N | `/system/lib/libgsl.so` (matched export) | `get_panel_settings` `os_alog` `os_free` `os_lib_getaddr` `os_lib_map` `os_lib_unmap` `os_log` `os_log_get_flags` `os_malloc` `os_memcpy` `os_memset` `os_realloc` `os_snprintf` `os_strcmp` `os_strlcat` `os_strlcpy` `os_strlen` `os_strncmp` `os_tls_alloc` `os_tls_read` `os_tls_write` `os_vsnprintf` |

<a id="elf-04"></a>

## /system/lib/egl/libGLESv2S3D_adreno200.so

| Binding | Class | Provider | Imports |
| --- | --- | --- | --- |
| U | A | `libc.so` | `__aeabi_idiv` `__aeabi_unwind_cpp_pr0` `__aeabi_unwind_cpp_pr1` `__cxa_finalize` `__stack_chk_fail` `__stack_chk_guard` `fclose` `fopen` `fputs` `fread` `free` `fseek` `ftell` `malloc` `memcpy` `memset` `rewind` `snprintf` `strchr` `strcmp` `strlen` `strstr` `strtod` `strtol` |
| U | A | `libdl.so` | `dlerror` `dlopen` `dlsym` |
| U | N | `/system/lib/libgsl.so` (matched export) | `g_alogDebugMask` `os_alog` |

<a id="elf-05"></a>

## /system/lib/egl/libGLESv2_adreno200.so

| Binding | Class | Provider | Imports |
| --- | --- | --- | --- |
| U | A | `libc.so` | `__aeabi_idiv` `__aeabi_idivmod` `__aeabi_l2f` `__aeabi_llsl` `__aeabi_uidiv` `__aeabi_unwind_cpp_pr0` `__aeabi_unwind_cpp_pr1` `__cxa_finalize` `__stack_chk_fail` `__stack_chk_guard` `abort` `calloc` `fclose` `fflush` `fopen` `fprintf` `fputc` `fputs` `free` `fwrite` `malloc` `memcpy` `memset` `realloc` `snprintf` `strlen` |
| U | A | `libdl.so` | `dlclose` `dlopen` `dlsym` |
| U | A? | `libm.so` (ARM private export map) | `__aeabi_f2lz` |
| U | N | `/system/lib/libgsl.so` (matched export) | `get_panel_settings` `gfx_os_sleep` `gsl_command_checktimestamp` `gsl_command_freememontimestamp_pure` `gsl_command_issueib` `gsl_command_readtimestamp` `gsl_command_resetstatus` `gsl_command_waittimestamp` `gsl_context_bindgmemshadow` `gsl_context_create` `gsl_context_destroy` `gsl_context_setbinbaseoffset` `gsl_device_getinfo` `gsl_device_setpowerstate` `gsl_memory_alloc_pure` `gsl_memory_copy` `gsl_memory_copy_multiple` `gsl_memory_free_pure` `gsl_memory_getinfo` `gsl_memory_read` `gsl_memory_read_multiple` `gsl_memory_set` `gsl_memory_write` `gsl_memory_write_multiple` `os_alog` `os_calloc` `os_enable_memoryleakcheck` `os_exit` `os_free` `os_lib_getaddr` `os_lib_map` `os_log` `os_log_get_flags` `os_logsystem` `os_malloc` `os_memcmp` `os_memcpy` `os_memset` `os_mutex_create` `os_mutex_free` `os_mutex_lock` `os_mutex_unlock` `os_process_getid` `os_realloc` `os_snprintf` `os_strcmp` `os_strlcat` `os_strlcpy` `os_strlen` `os_strncmp` `os_thread_getid` `os_timestamp` |
| w | A | `libc.so` | `pthread_create` `pthread_getspecific` `pthread_key_create` `pthread_mutex_lock` `pthread_mutex_unlock` `pthread_once` `pthread_setspecific` |

<a id="elf-06"></a>

## /system/lib/egl/libq3dtools_adreno200.so

| Binding | Class | Provider | Imports |
| --- | --- | --- | --- |
| U | A | `libc.so` | `__aeabi_idiv` `__aeabi_uidiv` `__aeabi_uidivmod` `__aeabi_unwind_cpp_pr0` `__aeabi_unwind_cpp_pr1` `__cxa_finalize` `__errno` `__stack_chk_fail` `__stack_chk_guard` `abort` `accept` `atoi` `bind` `calloc` `close` `fclose` `fcntl` `fflush` `fgets` `fopen` `free` `fwrite` `getpid` `gettimeofday` `inet_addr` `listen` `lseek` `malloc` `memcpy` `memmove` `memset` `mmap` `munmap` `open` `pthread_create` `pthread_join` `pthread_mutex_destroy` `pthread_mutex_init` `pthread_mutex_lock` `pthread_mutex_unlock` `pthread_mutexattr_init` `pthread_mutexattr_settype` `pthread_self` `puts` `read` `setsockopt` `snprintf` `socket` `strcmp` `strerror` `strlcat` `strlen` `strncpy` `strstr` `usleep` `vsnprintf` `write` |
| U | A | `libcutils.so` | `property_get` |
| U | A | `libdl.so` | `dlclose` `dlopen` `dlsym` |
| U | A | `liblog.so` | `__android_log_print` |
| U | A | `libstdc++.so` | `_ZdlPv` `_Znwj` `__cxa_guard_acquire` `__cxa_guard_release` |
| U | A? | `libc.so` (ARM private export map) | `__aeabi_atexit` |
| U | N | `/system/lib/libgsl.so` (matched export) | `get_panel_settings` `os_free` `os_malloc` `os_memcpy` `os_mutex_create` `os_mutex_free` `os_mutex_lock` `os_mutex_unlock` |
| U | N | `libstlport.so` — `external/stlport/src/allocators.cpp` | `_ZNSt12__node_alloc11_M_allocateERj` `_ZNSt12__node_alloc13_M_deallocateEPvj` |

<a id="elf-07"></a>

## /system/lib/libC2D2.so

| Binding | Class | Provider | Imports |
| --- | --- | --- | --- |
| U | A | `libc.so` | `__aeabi_unwind_cpp_pr0` `__cxa_finalize` |
| U | A | `libdl.so` | `dlerror` `dlopen` `dlsym` |
| U | N | `/system/lib/libgsl.so` (matched export) | `gsl_device_close` `gsl_device_getinfo` `gsl_device_open` `gsl_library_close` `gsl_library_open` `os_alog` |

<a id="elf-08"></a>

## /system/lib/libOpenVG.so

| Binding | Class | Provider | Imports |
| --- | --- | --- | --- |
| U | A | `libc.so` | `__aeabi_idiv` `__aeabi_idivmod` `__aeabi_uidiv` `__aeabi_uidivmod` `__aeabi_unwind_cpp_pr0` `__aeabi_unwind_cpp_pr1` `__cxa_finalize` `__stack_chk_fail` `__stack_chk_guard` `free` `memcmp` `memcpy` `memmove` `memset` `puts` `qsort` |
| U | A | `libm.so` | `acos` `asin` `ceilf` `cos` `exp` `floor` `floorf` `fmod` `pow` `sin` `sqrt` `sqrtf` `tan` |
| U | N | `/system/lib/libgsl.so` (matched export) | `gsl_command_checktimestamp` `gsl_command_issueib` `gsl_command_waittimestamp` `gsl_context_create` `gsl_context_destroy` `gsl_device_close` `gsl_device_open` `gsl_memory_alloc_pure` `gsl_memory_free_pure` `gsl_memory_read` `gsl_memory_set` `gsl_memory_write` `os_event_signal` `os_free` `os_malloc` `os_memcmp` `os_memcpy` `os_memset` `os_syncblock_end` `os_syncblock_free` `os_syncblock_start` `os_tls_read` `os_tls_write` |

<a id="elf-09"></a>

## /system/lib/libbluetooth.so

| Binding | Class | Provider | Imports |
| --- | --- | --- | --- |
| U | A | `libc.so` | `__aeabi_unwind_cpp_pr0` `__aeabi_unwind_cpp_pr1` `__cxa_finalize` `__errno` `__stack_chk_fail` `__stack_chk_guard` `_ctype_` `atoi` `bind` `close` `connect` `fcntl` `free` `getsockopt` `ioctl` `malloc` `memcmp` `memcpy` `memmove` `memset` `poll` `printf` `read` `realloc` `recv` `select` `send` `setsockopt` `snprintf` `socket` `sprintf` `sscanf` `strcasecmp` `strcat` `strcpy` `strdup` `strerror` `strlen` `strncmp` `strncpy` `strsep` `strtol` `syslog` `vfprintf` `vprintf` `vsnprintf` `writev` |

<a id="elf-10"></a>

## /system/lib/libbluetoothd.so

| Binding | Class | Provider | Imports |
| --- | --- | --- | --- |
| U | A | `libc.so` | `__aeabi_idiv` `__aeabi_unwind_cpp_pr0` `__aeabi_unwind_cpp_pr1` `__cxa_finalize` `__errno` `__isthreaded` `__sF` `__stack_chk_fail` `__stack_chk_guard` `_ctype_` `_tolower_tab_` `_toupper_tab_` `accept` `atoi` `bind` `capset` `close` `closelog` `daemon` `exit` `fileno` `flock` `fprintf` `fputs` `free` `fstat` `fsync` `ftruncate` `getenv` `gethostname` `getpeername` `getpid` `getsockname` `getsockopt` `gettimeofday` `gmtime` `inotify_add_watch` `inotify_init` `ioctl` `listen` `lseek` `malloc` `memchr` `memcmp` `memcpy` `memset` `mkdir` `mmap` `munmap` `open` `openlog` `perror` `prctl` `printf` `puts` `read` `recv` `send` `setsockopt` `setuid` `sigaction` `snprintf` `socket` `sprintf` `sscanf` `stat` `strcasecmp` `strcat` `strchr` `strcmp` `strcpy` `strdup` `strerror` `strftime` `strlcpy` `strlen` `strncasecmp` `strncat` `strncmp` `strncpy` `strndup` `strpbrk` `strrchr` `strspn` `strstr` `strtol` `strtoll` `strtoul` `strtoull` `syslog` `time` `umask` `vsnprintf` `write` |
| U | A | `libcutils.so` | `property_get` |
| U | A | `libdl.so` | `dlclose` `dlerror` `dlopen` `dlsym` |
| U | A | `liblog.so` | `__android_log_print` |
| U | N? | `libbluetooth.so` (legacy stack) | `ba2str` `bachk` `bt_free` `bt_string_to_uuid` `bt_uuid128_create` `bt_uuid16_create` `bt_uuid_cmp` `bt_uuid_to_string` `bt_uuid_to_uuid128` `hci_close_dev` `hci_devba` `hci_devid` `hci_devinfo` `hci_get_route` `hci_open_dev` `hci_read_local_version` `hci_send_cmd` `hci_send_req` `hci_write_link_supervision_timeout` `sdp_append_to_buf` `sdp_append_to_pdu` `sdp_attr_add` `sdp_attr_add_new` `sdp_attr_replace` `sdp_close` `sdp_connect` `sdp_copy_record` `sdp_data_alloc` `sdp_data_alloc_with_length` `sdp_data_free` `sdp_data_get` `sdp_extract_attr` `sdp_extract_pdu` `sdp_extract_seqtype` `sdp_gen_record_pdu` `sdp_get_access_protos` `sdp_get_proto_port` `sdp_get_socket` `sdp_get_uuidseq_attr` `sdp_list_append` `sdp_list_free` `sdp_list_insert_sorted` `sdp_list_remove` `sdp_pattern_add_uuid` `sdp_process` `sdp_record_alloc` `sdp_record_free` `sdp_seq_alloc` `sdp_service_search_attr_async` `sdp_set_access_protos` `sdp_set_info_attr` `sdp_set_notify` `sdp_set_profile_descs` `sdp_set_url_attr` `sdp_set_uuidseq_attr` `sdp_uuid128_cmp` `sdp_uuid128_create` `sdp_uuid128_to_uuid` `sdp_uuid16_cmp` `sdp_uuid16_create` `sdp_uuid16_to_uuid128` `sdp_uuid2strn` `sdp_uuid32_to_uuid128` `sdp_uuid_cmp` `sdp_uuid_extract` `sdp_uuid_to_uuid128` `str2ba` |
| U | N? | `libbtio.so` (legacy stack) | `bt_io_accept` `bt_io_connect` `bt_io_error_quark` `bt_io_get` `bt_io_listen` `bt_io_set` |
| U | N? | `libdbus.so` (legacy stack) | `dbus_bus_add_match` `dbus_bus_get` `dbus_bus_get_private` `dbus_bus_get_unique_name` `dbus_bus_remove_match` `dbus_bus_request_name` `dbus_connection_add_filter` `dbus_connection_dispatch` `dbus_connection_get_dispatch_status` `dbus_connection_get_is_connected` `dbus_connection_get_object_path_data` `dbus_connection_list_registered` `dbus_connection_ref` `dbus_connection_register_object_path` `dbus_connection_remove_filter` `dbus_connection_send` `dbus_connection_send_with_reply` `dbus_connection_set_dispatch_status_function` `dbus_connection_set_exit_on_disconnect` `dbus_connection_set_timeout_functions` `dbus_connection_set_watch_functions` `dbus_connection_unref` `dbus_connection_unregister_object_path` `dbus_error_free` `dbus_error_has_name` `dbus_error_init` `dbus_error_is_set` `dbus_free` `dbus_free_string_array` `dbus_malloc0` `dbus_message_append_args` `dbus_message_append_args_valist` `dbus_message_get_args` `dbus_message_get_interface` `dbus_message_get_member` `dbus_message_get_path` `dbus_message_get_sender` `dbus_message_get_signature` `dbus_message_get_type` `dbus_message_has_signature` `dbus_message_is_method_call` `dbus_message_iter_append_basic` `dbus_message_iter_append_fixed_array` `dbus_message_iter_close_container` `dbus_message_iter_get_arg_type` `dbus_message_iter_get_basic` `dbus_message_iter_get_element_type` `dbus_message_iter_get_fixed_array` `dbus_message_iter_init` `dbus_message_iter_init_append` `dbus_message_iter_next` `dbus_message_iter_open_container` `dbus_message_iter_recurse` `dbus_message_new_error` `dbus_message_new_method_call` `dbus_message_new_method_return` `dbus_message_new_signal` `dbus_message_ref` `dbus_message_set_no_reply` `dbus_message_unref` `dbus_pending_call_cancel` `dbus_pending_call_set_notify` `dbus_pending_call_steal_reply` `dbus_pending_call_unref` `dbus_set_error` `dbus_set_error_const` `dbus_set_error_from_message` `dbus_timeout_get_enabled` `dbus_timeout_get_interval` `dbus_timeout_handle` `dbus_timeout_set_data` `dbus_type_is_fixed` `dbus_watch_get_enabled` `dbus_watch_get_fd` `dbus_watch_get_flags` `dbus_watch_handle` `dbus_watch_set_data` |
| U | N? | `libglib.so` (legacy stack) | `g_ascii_strup` `g_assertion_message_expr` `g_atomic_int_add` `g_atomic_int_exchange_and_add` `g_build_filename` `g_clear_error` `g_dir_close` `g_dir_open` `g_dir_read_name` `g_error_free` `g_file_get_contents` `g_free` `g_idle_add` `g_idle_add_full` `g_io_add_watch` `g_io_add_watch_full` `g_io_channel_read_chars` `g_io_channel_ref` `g_io_channel_set_buffered` `g_io_channel_set_close_on_unref` `g_io_channel_set_encoding` `g_io_channel_set_flags` `g_io_channel_shutdown` `g_io_channel_unix_get_fd` `g_io_channel_unix_new` `g_io_channel_unref` `g_io_channel_write_chars` `g_key_file_free` `g_key_file_get_boolean` `g_key_file_get_integer` `g_key_file_get_string` `g_key_file_get_string_list` `g_key_file_load_from_file` `g_key_file_new` `g_key_file_set_list_separator` `g_list_find_custom` `g_list_foreach` `g_list_free` `g_list_insert_sorted` `g_list_last` `g_list_remove` `g_main_loop_new` `g_main_loop_quit` `g_main_loop_run` `g_main_loop_unref` `g_malloc` `g_malloc0` `g_memdup` `g_option_context_add_main_entries` `g_option_context_free` `g_option_context_new` `g_option_context_parse` `g_pattern_match_simple` `g_printerr` `g_queue_find_custom` `g_queue_free` `g_queue_get_length` `g_queue_is_empty` `g_queue_new` `g_queue_peek_head` `g_queue_pop_head` `g_queue_push_head` `g_queue_push_tail` `g_queue_remove` `g_realloc` `g_slist_append` `g_slist_concat` `g_slist_copy` `g_slist_delete_link` `g_slist_find` `g_slist_find_custom` `g_slist_foreach` `g_slist_free` `g_slist_insert_sorted` `g_slist_last` `g_slist_length` `g_slist_prepend` `g_slist_remove` `g_slist_sort` `g_source_remove` `g_str_equal` `g_str_has_prefix` `g_str_has_suffix` `g_strchomp` `g_strchug` `g_strcmp0` `g_strconcat` `g_strdelimit` `g_strdup` `g_strdup_printf` `g_strfreev` `g_string_append` `g_string_append_printf` `g_string_free` `g_string_new` `g_strndup` `g_strsplit` `g_strsplit_set` `g_timeout_add` `g_timeout_add_seconds` `g_timeout_add_seconds_full` `g_try_malloc0` `g_try_realloc` `g_utf8_validate` |

<a id="elf-11"></a>

## /system/lib/libbtio.so

| Binding | Class | Provider | Imports |
| --- | --- | --- | --- |
| U | A | `libc.so` | `__aeabi_unwind_cpp_pr0` `__aeabi_unwind_cpp_pr1` `__cxa_finalize` `__errno` `accept` `atoi` `bind` `close` `connect` `getpeername` `getsockname` `getsockopt` `listen` `memcpy` `memset` `poll` `read` `setsockopt` `socket` `strerror` `strncasecmp` |
| U | N? | `libbluetooth.so` (legacy stack) | `ba2str` `hci_devba` `str2ba` |
| U | N? | `libglib.so` (legacy stack) | `g_clear_error` `g_error_free` `g_free` `g_io_add_watch_full` `g_io_channel_set_close_on_unref` `g_io_channel_set_flags` `g_io_channel_unix_get_fd` `g_io_channel_unix_new` `g_io_channel_unref` `g_malloc0` `g_quark_from_static_string` `g_set_error` |

<a id="elf-12"></a>

## /system/lib/libc2d2_z180.so

| Binding | Class | Provider | Imports |
| --- | --- | --- | --- |
| U | A | `libc.so` | `__aeabi_idiv` `__aeabi_idivmod` `__aeabi_uidiv` `__aeabi_uidivmod` `__aeabi_unwind_cpp_pr0` `__aeabi_unwind_cpp_pr1` `__assert2` `__cxa_finalize` `memcpy` `memmove` `memset` |
| U | A | `libm.so` | `cos` `sin` |
| U | N | `/system/lib/libgsl.so` (matched export) | `g_alogDebugMask` `gsl_command_checktimestamp` `gsl_command_issueib` `gsl_command_waittimestamp` `gsl_context_create` `gsl_context_destroy` `gsl_device_close` `gsl_device_open` `gsl_library_close` `gsl_library_open` `gsl_memory_alloc_pure` `gsl_memory_free_pure` `gsl_memory_map_fd_pure` `gsl_memory_read` `gsl_memory_set` `gsl_memory_unmap_addr_pure` `gsl_memory_write` `os_alog` `os_free` `os_malloc` `os_memcpy` `os_memset` `os_syncblock_end` `os_syncblock_free` `os_syncblock_start` |

<a id="elf-13"></a>

## /system/lib/libcm.so

| Binding | Class | Provider | Imports |
| --- | --- | --- | --- |
| U | A | `libc.so` | `__aeabi_idiv` `__aeabi_idivmod` `__aeabi_unwind_cpp_pr0` `__cxa_finalize` `__stack_chk_fail` `__stack_chk_guard` `exit` `memcpy` `memset` `printf` |
| U | N? | **Unknown**; candidate `libdiag.so` | `msg_send_3` |
| U | N? | **Unknown**; candidate `liboncrpc.so` | `oncrpc_xdr_call_msg_start` `oncrpc_xdr_recv_enum` `oncrpc_xdr_reply_msg_start` `oncrpc_xdr_send_enum` `oncrpcxdr_mem_alloc` `oncrpcxdr_mem_free` `rpc_clnt_callback_lookup` `rpc_clnt_callback_register` `rpc_clnt_lookup2` `svc_lock` `svc_register_auto` `svcerr_decode` `svcerr_default_err` `svcerr_systemerr` `xdr_call_rejected_err_msg` `xdr_clnt_lookup_err_msg` `xdr_err_on_server_err_msg` `xdr_msg_send_err_msg` `xdr_op_err_msg` `xdr_recv_boolean` `xdr_recv_uint64` `xdr_send_boolean` `xdr_send_uint64` `xdr_unknown_discriminator_msg` |

<a id="elf-14"></a>

## /system/lib/libgsl.so

| Binding | Class | Provider | Imports |
| --- | --- | --- | --- |
| U | A | `libc.so` | `__aeabi_idiv` `__aeabi_unwind_cpp_pr0` `__aeabi_unwind_cpp_pr1` `__cxa_finalize` `__errno` `__sF` `__stack_chk_fail` `__stack_chk_guard` `atoi` `calloc` `close` `exit` `fclose` `fgets` `fopen` `fprintf` `free` `getenv` `getpid` `ioctl` `malloc` `memalign` `memcmp` `memcpy` `memset` `mkdir` `mmap` `munmap` `open` `printf` `pthread_cond_broadcast` `pthread_cond_destroy` `pthread_cond_init` `pthread_cond_wait` `pthread_create` `pthread_detach` `pthread_getspecific` `pthread_key_create` `pthread_key_delete` `pthread_mutex_destroy` `pthread_mutex_init` `pthread_mutex_lock` `pthread_mutex_trylock` `pthread_mutex_unlock` `pthread_mutexattr_destroy` `pthread_mutexattr_init` `pthread_mutexattr_settype` `pthread_self` `pthread_setspecific` `realloc` `snprintf` `sscanf` `stat` `strcmp` `strerror` `strlcat` `strlcpy` `strlen` `strncmp` `strstr` `strtod` `strtok_r` `strtoul` `sysconf` `sysinfo` `times` `tolower` `usleep` `vsnprintf` |
| U | A | `libdl.so` | `dlclose` `dlerror` `dlopen` `dlsym` |
| U | A | `liblog.so` | `__android_log_print` |

<a id="elf-15"></a>

## /system/lib/libjni_latinime.so

| Binding | Class | Provider | Imports |
| --- | --- | --- | --- |
| U | A | `libc.so` | `__cxa_atexit` `__cxa_finalize` `__page_size` `__sF` `__stack_chk_fail` `__stack_chk_guard` `_ctype_` `abort` `bsearch` `close` `exit` `fclose` `fcntl` `fflush` `fgetpos` `fopen` `free` `fseek` `fsetpos` `fstat` `fwrite` `getc` `isalpha` `iscntrl` `islower` `isprint` `ispunct` `isspace` `isupper` `iswalpha` `iswcntrl` `iswdigit` `iswlower` `iswprint` `iswpunct` `iswspace` `iswupper` `iswxdigit` `isxdigit` `lrand48` `lseek` `malloc` `memcmp` `memcpy` `memmove` `memset` `mktime` `mmap` `munmap` `open` `pthread_cond_broadcast` `pthread_cond_wait` `pthread_getspecific` `pthread_key_create` `pthread_mutex_destroy` `pthread_mutex_init` `pthread_mutex_lock` `pthread_mutex_unlock` `pthread_setspecific` `putc` `puts` `raise` `read` `realloc` `remove` `rename` `setlocale` `setvbuf` `snprintf` `sprintf` `strchr` `strcmp` `strlen` `strncmp` `strncpy` `sysconf` `time` `tolower` `toupper` `towlower` `towupper` `ungetc` `vsnprintf` `wcscmp` `wcslen` `wcsncpy` `wmemcpy` `wmemmove` `wmemset` `write` |
| U | A | `libm.so` | `atan2f` `expf` `floorf` `hypotf` `logf` `powf` `sqrtf` |
| U | A | `libstdc++.so` | `__cxa_pure_virtual` |
| U | A? | `libc.so` (ARM private export map) | `__aeabi_atexit` |
| w | A | `libc.so` | `__gnu_Unwind_Find_exidx` |
| w | A? | `libc++.so` via `external/libcxxabi/src/cxa_exception.cpp` (weak; scope unknown) | `__cxa_begin_cleanup` |
| w | A? | `libc++.so` via `external/libcxxabi/src/cxa_personality.cpp` (weak; scope unknown) | `__cxa_call_unexpected` |
| w | N? | GNU ARM EH runtime (weak; CM13 provider unknown) | `__cxa_type_match` |

<a id="elf-16"></a>

## /system/lib/libjni_latinimegoogle.so

| Binding | Class | Provider | Imports |
| --- | --- | --- | --- |
| U | A | `libc.so` | `__cxa_atexit` `__cxa_finalize` `__page_size` `__sF` `__stack_chk_fail` `__stack_chk_guard` `_ctype_` `abort` `bsearch` `close` `exit` `fclose` `fcntl` `fflush` `fgetpos` `fopen` `free` `fseek` `fsetpos` `fstat` `fwrite` `getc` `isalpha` `iscntrl` `islower` `isprint` `ispunct` `isspace` `isupper` `iswalpha` `iswcntrl` `iswdigit` `iswlower` `iswprint` `iswpunct` `iswspace` `iswupper` `iswxdigit` `isxdigit` `lrand48` `lseek` `malloc` `memcmp` `memcpy` `memmove` `memset` `mktime` `mmap` `munmap` `open` `pthread_cond_broadcast` `pthread_cond_wait` `pthread_getspecific` `pthread_key_create` `pthread_mutex_destroy` `pthread_mutex_init` `pthread_mutex_lock` `pthread_mutex_unlock` `pthread_setspecific` `putc` `puts` `raise` `read` `realloc` `remove` `rename` `setlocale` `setvbuf` `snprintf` `sprintf` `strchr` `strcmp` `strlen` `strncmp` `strncpy` `sysconf` `time` `tolower` `toupper` `towlower` `towupper` `ungetc` `vsnprintf` `wcscmp` `wcslen` `wcsncpy` `wmemcpy` `wmemmove` `wmemset` `write` |
| U | A | `libm.so` | `atan2f` `expf` `floorf` `hypotf` `logf` `powf` `sqrtf` |
| U | A | `libstdc++.so` | `__cxa_pure_virtual` |
| U | A? | `libc.so` (ARM private export map) | `__aeabi_atexit` |
| w | A | `libc.so` | `__gnu_Unwind_Find_exidx` |
| w | A? | `libc++.so` via `external/libcxxabi/src/cxa_exception.cpp` (weak; scope unknown) | `__cxa_begin_cleanup` |
| w | A? | `libc++.so` via `external/libcxxabi/src/cxa_personality.cpp` (weak; scope unknown) | `__cxa_call_unexpected` |
| w | N? | GNU ARM EH runtime (weak; CM13 provider unknown) | `__cxa_type_match` |

<a id="elf-17"></a>

## /system/lib/libreference-ril.so

| Binding | Class | Provider | Imports |
| --- | --- | --- | --- |
| U | A | `libc.so` | `__aeabi_unwind_cpp_pr0` `__aeabi_unwind_cpp_pr1` `__cxa_finalize` `__errno` `__sF` `__stack_chk_fail` `__stack_chk_guard` `__system_property_get` `_ctype_` `asprintf` `atoi` `calloc` `close` `fputs` `free` `getopt` `ioctl` `malloc` `memcmp` `memcpy` `memmove` `memset` `nanosleep` `open` `optarg` `perror` `pthread_attr_init` `pthread_attr_setdetachstate` `pthread_cond_broadcast` `pthread_cond_signal` `pthread_cond_timeout_np` `pthread_cond_wait` `pthread_create` `pthread_equal` `pthread_mutex_lock` `pthread_mutex_unlock` `pthread_self` `read` `sleep` `snprintf` `sprintf` `strchr` `strcmp` `strcpy` `strdup` `strerror` `strlcat` `strlen` `strncmp` `strsep` `strspn` `strstr` `strtol` `strtoul` `system` `write` |
| U | A | `libcutils.so` | `socket_local_client` `socket_loopback_client` |
| U | A | `liblog.so` | `__android_log_print` |
| U | A | `libril.so` | `requestToString` |

<a id="elf-18"></a>

## /system/lib/libril-qc-1.so

| Binding | Class | Provider | Imports |
| --- | --- | --- | --- |
| U | A | `libc.so` | `__aeabi_unwind_cpp_pr0` `__aeabi_unwind_cpp_pr1` `__cxa_finalize` `__errno` `__stack_chk_fail` `__stack_chk_guard` `accept` `asprintf` `atoi` `bind` `calloc` `close` `fcntl` `free` `getopt` `gettid` `gettimeofday` `gmtime` `index` `isalpha` `listen` `lrand48` `malloc` `memcmp` `memcpy` `memset` `open` `optarg` `optind` `pipe` `pthread_attr_init` `pthread_attr_setdetachstate` `pthread_cond_broadcast` `pthread_cond_wait` `pthread_create` `pthread_equal` `pthread_mutex_init` `pthread_mutex_lock` `pthread_mutex_trylock` `pthread_mutex_unlock` `pthread_mutexattr_init` `pthread_mutexattr_settype` `pthread_self` `read` `recv` `select` `send` `setsockopt` `sleep` `snprintf` `socket` `sprintf` `srand48` `strchr` `strcmp` `strcpy` `strerror` `strlcat` `strlcpy` `strlen` `strncasecmp` `strncmp` `strncpy` `strpbrk` `strstr` `strtok_r` `strtol` `strtoul` `system` `time` `timer_create` `timer_delete` `timer_settime` `usleep` `vsnprintf` `write` |
| U | A | `libcutils.so` | `property_get` `property_set` `record_stream_free` `record_stream_get_next` `record_stream_new` `socket_local_server` `socket_loopback_server` `strdup8to16` |
| U | A | `libhardware_legacy.so` | `acquire_wake_lock` `release_wake_lock` |
| U | A | `liblog.so` | `__android_log_print` |
| U | A | `libm.so` | `floor` |
| U | D → S? | `libbinder.so` — `frameworks/native/libs/binder/Parcel.cpp` (char16_t overload; check PKt export) | `_ZN7android6Parcel13writeString16EPKtj` |
| U | D? | `libbinder.so` — `frameworks/native/libs/binder/Parcel.cpp` (private objects) | `_ZN7android6Parcel10writeInt32Ei` `_ZN7android6Parcel5writeEPKvj` `_ZN7android6Parcel7setDataEPKhj` `_ZN7android6ParcelC1Ev` `_ZN7android6ParcelD1Ev` `_ZNK7android6Parcel11readInplaceEj` `_ZNK7android6Parcel12dataPositionEv` `_ZNK7android6Parcel15setDataPositionEj` `_ZNK7android6Parcel4dataEv` `_ZNK7android6Parcel8dataSizeEv` `_ZNK7android6Parcel9readInt32EPi` |
| U | D? | `libcrypto.so` (API present; caller-owned AES_KEY) | `AES_cbc_encrypt` `AES_set_decrypt_key` `AES_set_encrypt_key` |
| U | N? | **Unknown**; candidate `libauth.so` | `auth_null` `auth_send_update_a_key_cmd` `auth_validate_a_key` |
| U | N? | **Unknown**; candidate `libcm.so` | `cm_client_act` `cm_client_init` `cm_client_ph_reg` `cm_client_release` `cm_client_subs_reg` `cm_client_sups_reg` `cm_get_user_data` `cm_mm_call_cmd_answer` `cm_mm_call_cmd_end` `cm_mm_call_cmd_orig_per_subs` `cm_mm_call_cmd_privacy_pref` `cm_mm_call_cmd_setup_res` `cm_mm_call_cmd_sups_per_subs` `cm_mm_client_call_reg` `cm_mm_client_inband_reg` `cm_mm_client_ss_reg` `cm_mm_inband_cmd_burst_dtmf` `cm_mm_inband_cmd_start_cont_dtmf` `cm_mm_inband_cmd_stop_cont_dtmf` `cm_null` `cm_num_fill` `cm_num_init` `cm_ph_cmd_change_rtre_config` `cm_ph_cmd_dual_standby_pref` `cm_ph_cmd_get_networks_per_subs` `cm_ph_cmd_get_ph_info_per_subs` `cm_ph_cmd_get_subs_pref_info` `cm_ph_cmd_oprt_mode` `cm_ph_cmd_signal_strength_delta` `cm_ph_cmd_sys_sel_pref_per_subs` `cm_ph_cmd_wakeup_from_standby_per_subs` `cm_ss_cmd_get_ss_info` `cm_sups_cmd_activate_cc_exten_per_subs` `cm_sups_cmd_deactivate_cc_exten_per_subs` `cm_sups_cmd_erase_cc_exten_per_subs` `cm_sups_cmd_get_password_res_per_subs` `cm_sups_cmd_interrogate_cc_exten_per_subs` `cm_sups_cmd_process_uss_exten_per_subs` `cm_sups_cmd_reg_password_cc_exten_per_subs` `cm_sups_cmd_register_cc_exten_per_subs` `cm_sups_cmd_release_cc_per_subs` `cm_sups_cmd_uss_notify_res_per_subs` `cm_sups_cmd_uss_res_per_subs` `cm_util_default_cdma_orig_params` `cm_util_default_gw_orig_params` `cm_util_set_default_voice_bearer_cap` `cmcb_app_init` |
| U | N? | **Unknown**; candidate `libdiag.so` | `Diag_LSM_Init` `log_alloc` `log_commit` `msg_sprintf` |
| U | N? | **Unknown**; candidate `libdsi_netctrl.so` | `dsi_get_addr_info` `dsi_get_addr_info_count` `dsi_get_call_end_reason` `dsi_get_current_data_bearer_tech` `dsi_get_data_srvc_hndl` `dsi_get_device_name` `dsi_get_granted_qos` `dsi_get_qos_status` `dsi_init` `dsi_modify_qos` `dsi_rel_data_srvc_hndl` `dsi_release_qos` `dsi_request_qos` `dsi_resume_qos` `dsi_set_data_call_param` `dsi_start_data_call` `dsi_stop_data_call` `dsi_suspend_qos` |
| U | N? | **Unknown**; candidate `libdsutils.so` | `ds_atoi` `ds_sl_list_init` |
| U | N? | **Unknown**; candidate `libnv.so` | `nv_cmd_ext_remote` `nv_null` |
| U | N? | **Unknown**; candidate `liboncrpc.so` | `oncrpc_init` `oncrpc_task_start` |
| U | N? | **Unknown**; candidate `libpbmlib.so` | `pbm_is_init_completed` `pbm_notify_register` `pbm_notify_unregister` `pbm_session_calculate_fields_size_from_id` `pbm_session_enum_next_rec_id` `pbm_session_enum_rec_init` `pbm_session_extended_file_info` `pbm_session_find_number` `pbm_session_get_field_info` `pbm_session_get_field_info_count` `pbm_session_record_read` `pbm_session_record_write` `pbmlib_null` `pbmlibcb_app_init` |
| U | N? | **Unknown**; candidate `libqdp.so` | `qdp_deinit` `qdp_init` `qdp_profile_look_up` `qdp_profile_release` |
| U | N? | **Unknown**; candidate `libqmi.so` | `qmi_cat_event_confirmation` `qmi_cat_scws_channel_status` `qmi_cat_scws_close_channel` `qmi_cat_scws_data_available` `qmi_cat_scws_open_channel` `qmi_cat_scws_send_data` `qmi_cat_send_envelope` `qmi_cat_send_tr` `qmi_cat_set_event_report` `qmi_cat_srvc_init_client` `qmi_dev_connection_init` `qmi_init` `qmi_release` `qmi_uim_authenticate` `qmi_uim_change_pin` `qmi_uim_change_provisioning_session` `qmi_uim_close_session` `qmi_uim_depersonalization` `qmi_uim_event_reg` `qmi_uim_get_card_status` `qmi_uim_get_file_attributes` `qmi_uim_get_label` `qmi_uim_get_service_status` `qmi_uim_power_down` `qmi_uim_power_up` `qmi_uim_read_record` `qmi_uim_read_transparent` `qmi_uim_refresh_complete` `qmi_uim_refresh_ok` `qmi_uim_refresh_register` `qmi_uim_set_pin_protection` `qmi_uim_set_service_status` `qmi_uim_srvc_init_client` `qmi_uim_srvc_release_client` `qmi_uim_unblock_pin` `qmi_uim_verify_pin` `qmi_uim_write_record` `qmi_uim_write_transparent` `qmi_vss_send_request` `qmi_vss_srvc_init_client` `qmi_vss_srvc_release_client` `qmi_wds_get_current_bearer_tech` `qmi_wds_get_current_data_system_status` `qmi_wds_get_dormancy_status` `qmi_wds_get_pref_data_system` `qmi_wds_go_dormant_req` `qmi_wds_query_profile` `qmi_wds_set_event_report` `qmi_wds_srvc_init_client` `qmi_wds_srvc_release_client` `qmi_wds_utils_get_profile_list` `qmi_wds_utils_get_profile_list2` |
| U | N? | **Unknown**; candidate `libril-qcril-hook-oem.so` | `qcrilhook_oem` |
| U | N? | **Unknown**; candidate `libwms.so` | `wms_bc_ms_add_services` `wms_bc_ms_delete_all_services` `wms_bc_ms_get_table` `wms_bc_ms_set_pref` `wms_cfg_ms_get_message_list` `wms_cfg_ms_set_link_control` `wms_cfg_ms_set_memory_full` `wms_cfg_ms_set_primary_client` `wms_cfg_ms_set_routes` `wms_client_activate` `wms_client_init_for_pm` `wms_client_reg_bc_mm_cb_for_pm` `wms_client_reg_cfg_cb_for_pm` `wms_client_reg_msg_cb_for_pm` `wms_client_release` `wms_msg_ms_ack` `wms_msg_ms_delete` `wms_msg_ms_read_template` `wms_msg_ms_send` `wms_msg_ms_write` `wms_msg_ms_write_template` `wms_null` `wmscb_app_init` |
| U | N? | **Unknown**; candidate `libwmsts.so` | `wms_ts_ascii_to_bcd` `wms_ts_bcd_to_ascii` `wms_ts_decode` `wms_ts_decode_address` `wms_ts_encode_address` `wms_ts_encode_submit_report_ack` |
| U | N? | **Unknown**; inspect RPC/DS utilities and transitive libraries | `b_packb` `b_unpackb` `list_linear_search` `list_pop_item` `list_push_back` `list_size` |

<a id="elf-19"></a>

## /system/lib/libril-qc-qmi-1.so

| Binding | Class | Provider | Imports |
| --- | --- | --- | --- |
| U | A | `libc.so` | `__aeabi_unwind_cpp_pr0` `__aeabi_unwind_cpp_pr1` `__cxa_finalize` `__errno` `__stack_chk_fail` `__stack_chk_guard` `accept` `asprintf` `atoi` `bind` `bsd_signal` `calloc` `close` `exit` `fcntl` `free` `freeaddrinfo` `getaddrinfo` `getopt` `getpid` `gettimeofday` `index` `isalpha` `listen` `lrand48` `malloc` `memcmp` `memcpy` `memset` `open` `optarg` `pipe` `pthread_attr_destroy` `pthread_attr_init` `pthread_attr_setdetachstate` `pthread_cond_broadcast` `pthread_cond_destroy` `pthread_cond_init` `pthread_cond_signal` `pthread_cond_timedwait` `pthread_cond_wait` `pthread_create` `pthread_equal` `pthread_join` `pthread_kill` `pthread_mutex_destroy` `pthread_mutex_init` `pthread_mutex_lock` `pthread_mutex_trylock` `pthread_mutex_unlock` `pthread_mutexattr_destroy` `pthread_mutexattr_init` `pthread_mutexattr_setpshared` `pthread_mutexattr_settype` `pthread_self` `read` `recv` `recvfrom` `select` `send` `sendto` `setsockopt` `sleep` `snprintf` `socket` `sprintf` `srand48` `sscanf` `strcmp` `strerror` `strlcat` `strlcpy` `strlen` `strncasecmp` `strncmp` `strpbrk` `strstr` `strtok_r` `strtol` `strtoul` `system` `time` `timer_create` `timer_delete` `timer_settime` `usleep` `vsnprintf` `write` |
| U | A | `libcutils.so` | `property_get` `property_set` |
| U | A | `libhardware_legacy.so` | `acquire_wake_lock` `release_wake_lock` |
| U | A | `liblog.so` | `__android_log_print` |
| U | A | `libm.so` | `floor` |
| U | D? | `libcrypto.so` (API present; caller-owned AES_KEY) | `AES_cbc_encrypt` `AES_set_decrypt_key` `AES_set_encrypt_key` |
| U | N? | **Unknown**; candidate `libdiag.so` | `Diag_LSM_Init` `log_alloc` `log_commit` `msg_sprintf` |
| U | N? | **Unknown**; candidate `libdsi_netctrl.so` | `dsi_embms_enable` `dsi_embms_get_tmgi_deactivate_reason` `dsi_embms_tmgi_activate` `dsi_embms_tmgi_deactivate` `dsi_get_addr_info` `dsi_get_addr_info_count` `dsi_get_call_end_reason` `dsi_get_current_data_bearer_tech` `dsi_get_data_srvc_hndl` `dsi_get_device_name` `dsi_get_granted_qos` `dsi_get_qos_status` `dsi_init` `dsi_modify_qos` `dsi_rel_data_srvc_hndl` `dsi_release_qos` `dsi_request_qos` `dsi_resume_qos` `dsi_set_data_call_param` `dsi_start_data_call` `dsi_stop_data_call` `dsi_suspend_qos` |
| U | N? | **Unknown**; candidate `libdsutils.so` | `ds_atoi` `ds_sl_list_init` |
| U | N? | **Unknown**; candidate `libidl.so` | `common_qmi_idl_type_table_object_v01` `qmi_idl_get_max_message_len` `qmi_idl_get_message_c_struct_len` `qmi_idl_message_decode` `qmi_idl_message_encode` |
| U | N? | **Unknown**; candidate `libqdp.so` | `qdp_deinit` `qdp_init` `qdp_profile_look_up` `qdp_profile_release` |
| U | N? | **Unknown**; candidate `libqmi.so` | `qmi_cat_event_confirmation` `qmi_cat_scws_channel_status` `qmi_cat_scws_close_channel` `qmi_cat_scws_data_available` `qmi_cat_scws_open_channel` `qmi_cat_scws_send_data` `qmi_cat_send_envelope` `qmi_cat_send_tr` `qmi_cat_set_event_report` `qmi_cat_srvc_init_client` `qmi_client_get_service_version` `qmi_client_init` `qmi_client_message_decode` `qmi_client_release` `qmi_client_send_msg_async` `qmi_client_send_msg_sync` `qmi_dev_connection_init` `qmi_init` `qmi_release` `qmi_uim_authenticate` `qmi_uim_change_pin` `qmi_uim_change_provisioning_session` `qmi_uim_close_session` `qmi_uim_depersonalization` `qmi_uim_event_reg` `qmi_uim_get_card_status` `qmi_uim_get_file_attributes` `qmi_uim_get_label` `qmi_uim_get_service_status` `qmi_uim_power_down` `qmi_uim_power_up` `qmi_uim_read_record` `qmi_uim_read_transparent` `qmi_uim_refresh_complete` `qmi_uim_refresh_ok` `qmi_uim_refresh_register` `qmi_uim_set_pin_protection` `qmi_uim_set_service_status` `qmi_uim_srvc_init_client` `qmi_uim_srvc_release_client` `qmi_uim_unblock_pin` `qmi_uim_verify_pin` `qmi_uim_write_record` `qmi_uim_write_transparent` `qmi_wds_get_current_bearer_tech` `qmi_wds_get_current_data_system_status` `qmi_wds_get_dormancy_status` `qmi_wds_get_pref_data_system` `qmi_wds_go_dormant_req` `qmi_wds_query_profile` `qmi_wds_set_event_report` `qmi_wds_srvc_init_client` `qmi_wds_srvc_release_client` `qmi_wds_utils_get_profile_list` `qmi_wds_utils_get_profile_list2` |
| U | N? | **Unknown**; candidate `libqmiservices.so` | `cxm_get_service_object_internal_v01` `dms_get_service_object_internal_v01` `ims_qmi_get_service_object_internal_v01` `imsp_get_service_object_internal_v01` `nas_get_service_object_internal_v01` `pbm_get_service_object_internal_v01` `sar_get_service_object_internal_v01` `voice_get_service_object_internal_v02` `wds_get_service_object_internal_v01` `wms_get_service_object_internal_v01` |
| U | N? | **Unknown**; candidate `libril-qcril-hook-oem.so` | `qcrilhook_oem` |
| U | N? | **Unknown**; inspect RPC/DS utilities and transitive libraries | `list_linear_search` `list_pop_item` `list_push_back` `list_size` |

<a id="elf-20"></a>

## /system/lib/libril-qcril-hook-oem.so

| Binding | Class | Provider | Imports |
| --- | --- | --- | --- |
| U | A | `libc.so` | `__aeabi_unwind_cpp_pr0` `__cxa_finalize` |

<a id="elf-21"></a>

## /system/lib/libril.so

| Binding | Class | Provider | Imports |
| --- | --- | --- | --- |
| U | A | `libc.so` | `__aeabi_idiv` `__aeabi_uidiv` `__aeabi_uidivmod` `__aeabi_unwind_cpp_pr0` `__aeabi_unwind_cpp_pr1` `__cxa_finalize` `__errno` `__stack_chk_fail` `__stack_chk_guard` `accept` `atoi` `calloc` `clock_gettime` `close` `exit` `fcntl` `free` `getenv` `getpwuid` `getsockopt` `kill` `listen` `malloc` `memcpy` `memset` `pipe` `pthread_attr_init` `pthread_attr_setdetachstate` `pthread_cond_broadcast` `pthread_cond_wait` `pthread_create` `pthread_equal` `pthread_mutex_init` `pthread_mutex_lock` `pthread_mutex_unlock` `pthread_self` `read` `recv` `select` `sleep` `sprintf` `strcmp` `strcpy` `strerror` `strlcpy` `strlen` `strncmp` `strncpy` `strtol` `write` |
| U | A | `libcutils.so` | `property_get` `property_set` `record_stream_free` `record_stream_get_next` `record_stream_new` `strdup8to16` `strndup16to8` |
| U | A | `libhardware_legacy.so` | `acquire_wake_lock` `release_wake_lock` |
| U | A | `liblog.so` | `__android_log_print` |
| U | A | `libutils.so` | `_ZN7android15elapsedRealtimeEv` |
| U | D → S? | `libbinder.so` — `frameworks/native/libs/binder/Parcel.cpp` (char16_t overload; check PKt export) | `_ZN7android6Parcel13writeString16EPKtj` |
| U | D? | `libbinder.so` — `frameworks/native/libs/binder/Parcel.cpp` (private objects) | `_ZN7android6Parcel10appendFromEPKS0_jj` `_ZN7android6Parcel10writeInt32Ei` `_ZN7android6Parcel10writeInt64Ex` `_ZN7android6Parcel13writeString16ERKNS_8String16E` `_ZN7android6Parcel5writeEPKvj` `_ZN7android6Parcel7setDataEPKhj` `_ZN7android6ParcelC1Ev` `_ZN7android6ParcelD1Ev` `_ZNK7android6Parcel11readInplaceEj` `_ZNK7android6Parcel12dataPositionEv` `_ZNK7android6Parcel12readString16Ev` `_ZNK7android6Parcel15setDataPositionEj` `_ZNK7android6Parcel19readString16InplaceEPj` `_ZNK7android6Parcel4dataEv` `_ZNK7android6Parcel4readEPvj` `_ZNK7android6Parcel8dataSizeEv` `_ZNK7android6Parcel9readInt32EPi` `_ZNK7android6Parcel9readInt32Ev` |
| U | D? | `libutils.so` — `system/core/libutils/String16.cpp` (private object) | `_ZN7android8String16D1Ev` |

<a id="elf-22"></a>

## /system/lib/libsc-a2xx.so

| Binding | Class | Provider | Imports |
| --- | --- | --- | --- |
| U | A | `libc.so` | `__aeabi_idiv` `__aeabi_idivmod` `__aeabi_llsl` `__aeabi_uidiv` `__aeabi_uidivmod` `__aeabi_uldivmod` `__aeabi_unwind_cpp_pr0` `__aeabi_unwind_cpp_pr1` `__cxa_finalize` `__errno` `__sF` `__stack_chk_fail` `__stack_chk_guard` `abort` `atoi` `fclose` `fflush` `fopen` `fprintf` `fputc` `fputs` `fread` `free` `fseek` `ftell` `fwrite` `longjmp` `malloc` `memcmp` `memcpy` `memmove` `memset` `puts` `qsort` `setjmp` `snprintf` `sprintf` `strcat` `strcmp` `strcpy` `strlen` `strtod` `strtol` `vfprintf` `vsnprintf` |
| U | A | `libm.so` | `acosf` `asinf` `atan2f` `atanf` `ceilf` `cosf` `expf` `floor` `floorf` `logf` `pow` `powf` `sinf` `sqrtf` `tanf` |
| U | A | `libstdc++.so` | `_ZdaPv` `_ZdlPv` `_Znaj` `_Znwj` `__cxa_guard_acquire` `__cxa_guard_release` `__cxa_pure_virtual` |
| U | A? | `libc.so` (ARM private export map) | `__aeabi_atexit` |
| U | N | `/system/lib/libgsl.so` (matched export) | `os_alog` `os_calloc` `os_free` `os_malloc` `os_memcpy` `os_memset` `os_realloc` `os_snprintf` `os_strcmp` `os_strlcat` `os_strlcpy` `os_strlen` `os_strncmp` |
| U | N | `libstlport.so` — `external/stlport/src/allocators.cpp` | `_ZNSt12__node_alloc11_M_allocateERj` `_ZNSt12__node_alloc13_M_deallocateEPvj` |
| U | N | `libstlport.so` — `external/stlport/stlport/stl/_range_errors.c` | `_ZSt24__stl_throw_length_errorPKc` |

## Provider source files

Paths are relative to the full CM13 **platform tree** unless another upstream is named. `{name}` expands to the symbol in the right column. The selected bionic variant is generic ARMv7/NEON. `bionic/libc/libc.map` and `bionic/libm/libm.map` are the export controls; the `Android.mk` files and `libc/SYSCALLS.TXT` select implementations and generated stubs. Where maps overlap, the table identifies a plausible provider, not the winning runtime address. Kernel entry points and permission to perform I/O are separate checks.

| Source / export evidence | Symbols |
| --- | --- |
| `bionic/libc/arch-arm/bionic/exidx_dynamic.c` | `__gnu_Unwind_Find_exidx` |
| `bionic/libc/arch-arm/bionic/libgcc_compat.c` | `__aeabi_idiv` `__aeabi_idivmod` `__aeabi_l2f` `__aeabi_ldivmod` `__aeabi_llsl` `__aeabi_uidiv` `__aeabi_uidivmod` `__aeabi_uldivmod` `__aeabi_unwind_cpp_pr0` `__aeabi_unwind_cpp_pr1` |
| `bionic/libc/arch-arm/bionic/setjmp.S` | `longjmp` `setjmp` |
| `bionic/libc/arch-arm/generic/bionic/{name}.S` | `memchr` `memcmp` `memcpy` `memset` `strcmp` `strcpy` |
| `bionic/libc/arch-arm/generic/bionic/{name}.c` | `strlen` |
| `bionic/libc/arch-arm/syscalls/{name}.S` | `bind` `capset` `clock_gettime` `flock` `fsync` `getpeername` `getsockname` `getsockopt` `gettimeofday` `inotify_add_watch` `kill` `listen` `lseek` `munmap` `nanosleep` `prctl` `read` `recvfrom` `sendto` `setpriority` `setsockopt` `setuid` `times` `umask` `write` `writev` |
| `bionic/libc/arch-arm/syscalls/{name}64.S` | `fstat` |
| `bionic/libc/bionic/__cxa_guard.cpp` | `__cxa_guard_acquire` `__cxa_guard_release` |
| `bionic/libc/bionic/__cxa_pure_virtual.cpp` | `__cxa_pure_virtual` |
| `bionic/libc/bionic/assert.cpp` | `__assert2` |
| `bionic/libc/bionic/legacy_32_bit_support.cpp` | `fcntl` |
| `bionic/libc/bionic/libc_init_common.cpp` | `__stack_chk_guard` |
| `bionic/libc/bionic/locale.cpp` | `setlocale` |
| `bionic/libc/bionic/malloc_debug_common.cpp` | `calloc` `free` `malloc` `memalign` `realloc` |
| `bionic/libc/bionic/ndk_cruft.cpp` | `__page_size` `bsd_signal` `index` |
| `bionic/libc/bionic/new.cpp` | `_ZdaPv` `_ZdlPv` `_Znaj` `_Znwj` |
| `bionic/libc/bionic/poll.cpp` | `select` |
| `bionic/libc/bionic/posix_timers.cpp` | `timer_create` `timer_delete` `timer_settime` |
| `bionic/libc/bionic/pthread_attr.cpp` | `pthread_attr_destroy` `pthread_attr_init` `pthread_attr_setdetachstate` |
| `bionic/libc/bionic/pthread_cond.cpp` | `pthread_cond_broadcast` `pthread_cond_destroy` `pthread_cond_init` `pthread_cond_signal` `pthread_cond_timedwait` `pthread_cond_timeout_np` `pthread_cond_wait` |
| `bionic/libc/bionic/pthread_key.cpp` | `pthread_getspecific` `pthread_key_create` `pthread_key_delete` `pthread_setspecific` |
| `bionic/libc/bionic/pthread_mutex.cpp` | `pthread_mutex_destroy` `pthread_mutex_init` `pthread_mutex_lock` `pthread_mutex_trylock` `pthread_mutex_unlock` `pthread_mutexattr_destroy` `pthread_mutexattr_init` `pthread_mutexattr_setpshared` `pthread_mutexattr_settype` |
| `bionic/libc/bionic/stubs.cpp` | `getlogin` `getpwuid` |
| `bionic/libc/bionic/syslog.cpp` | `closelog` `openlog` `syslog` |
| `bionic/libc/bionic/system_properties.cpp` | `__system_property_get` |
| `bionic/libc/bionic/wctype.cpp` | `iswalpha` `iswcntrl` `iswdigit` `iswlower` `iswprint` `iswpunct` `iswspace` `iswupper` `iswxdigit` `towlower` `towupper` |
| `bionic/libc/bionic/{name}.c` | `ioctl` |
| `bionic/libc/bionic/{name}.cpp` | `__errno` `__stack_chk_fail` `abort` `accept` `close` `connect` `ftruncate` `gethostname` `getpid` `gettid` `inotify_init` `mkdir` `mmap` `open` `pipe` `poll` `pthread_create` `pthread_detach` `pthread_equal` `pthread_exit` `pthread_join` `pthread_kill` `pthread_once` `pthread_self` `raise` `recv` `rename` `send` `sigaction` `socket` `stat` `strchr` `strerror` `strrchr` `sysconf` `sysinfo` |
| `bionic/libc/dns/net/getaddrinfo.c` | `freeaddrinfo` `getaddrinfo` |
| `bionic/libc/libc.map (export; defining translation unit unknown)` | `__aeabi_atexit` |
| `bionic/libc/stdio/findfp.c` | `__sF` |
| `bionic/libc/stdio/{name}.c` | `fread` `snprintf` `sprintf` |
| `bionic/libc/stdlib/atexit.c` | `__cxa_atexit` `__cxa_finalize` |
| `bionic/libc/stdlib/exit.c` | `__isthreaded` |
| `bionic/libc/stdlib/{name}.c` | `exit` |
| `bionic/libc/tzcode/localtime.c` | `gmtime` `mktime` |
| `bionic/libc/tzcode/strftime.c` | `strftime` |
| `bionic/libc/upstream-freebsd/lib/libc/gen/{name}.c` | `sleep` `usleep` |
| `bionic/libc/upstream-freebsd/lib/libc/stdlib/getopt_long.c` | `getopt` `optarg` `optind` |
| `bionic/libc/upstream-freebsd/lib/libc/stdlib/{name}.c` | `qsort` |
| `bionic/libc/upstream-freebsd/lib/libc/string/{name}.c` | `wcscmp` `wcslen` `wcsncpy` `wmemmove` `wmemset` |
| `bionic/libc/upstream-netbsd/lib/libc/stdlib/{name}.c` | `bsearch` `lrand48` `srand48` |
| `bionic/libc/upstream-openbsd/lib/libc/gdtoa/{name}.c` | `strtod` |
| `bionic/libc/upstream-openbsd/lib/libc/gen/ctype_.c` | `_ctype_` |
| `bionic/libc/upstream-openbsd/lib/libc/gen/isctype.c` | `isalpha` `iscntrl` `islower` `isprint` `ispunct` `isspace` `isupper` `isxdigit` |
| `bionic/libc/upstream-openbsd/lib/libc/gen/tolower_.c` | `_tolower_tab_` `tolower` |
| `bionic/libc/upstream-openbsd/lib/libc/gen/toupper_.c` | `_toupper_tab_` `toupper` |
| `bionic/libc/upstream-openbsd/lib/libc/gen/{name}.c` | `daemon` `time` |
| `bionic/libc/upstream-openbsd/lib/libc/net/{name}.c` | `inet_addr` |
| `bionic/libc/upstream-openbsd/lib/libc/stdio/{name}.c` | `asprintf` `fclose` `fflush` `fgetpos` `fgets` `fileno` `fopen` `fprintf` `fputc` `fputs` `fseek` `fsetpos` `ftell` `fwrite` `getc` `perror` `printf` `putc` `puts` `remove` `rewind` `setvbuf` `sscanf` `ungetc` `vfprintf` `vprintf` `vsnprintf` |
| `bionic/libc/upstream-openbsd/lib/libc/stdlib/{name}.c` | `atoi` `getenv` `strtol` `strtoll` `strtoul` `strtoull` `system` |
| `bionic/libc/upstream-openbsd/lib/libc/string/strcasecmp.c` | `strcasecmp` `strncasecmp` |
| `bionic/libc/upstream-openbsd/lib/libc/string/strtok.c` | `strtok_r` |
| `bionic/libc/upstream-openbsd/lib/libc/string/{name}.c` | `memmove` `strcat` `strdup` `strlcat` `strlcpy` `strncat` `strncmp` `strncpy` `strndup` `strpbrk` `strsep` `strspn` `strstr` `wmemcpy` |
| `bionic/libm/arm/floor.S` | `floor` |
| `bionic/libm/arm/sqrt.S` | `sqrt` `sqrtf` |
| `bionic/libm/libm.map (ARM libgcc compatibility export)` | `__aeabi_f2lz` |
| `bionic/libm/upstream-freebsd/lib/msun/src/e_{name}.c` | `acos` `acosf` `asin` `asinf` `atan2f` `exp` `expf` `fmod` `hypotf` `logf` `pow` `powf` |
| `bionic/libm/upstream-freebsd/lib/msun/src/s_{name}.c` | `atanf` `ceilf` `cos` `cosf` `floorf` `sin` `sinf` `tan` `tanf` |
| `bionic/linker/dlfcn.cpp` | `dlclose` `dlerror` `dlopen` `dlsym` |
| `external/boringssl/src/crypto/aes/aes.c` | `AES_set_decrypt_key` `AES_set_encrypt_key` |
| `external/boringssl/src/crypto/aes/mode_wrappers.c` | `AES_cbc_encrypt` |
| `hardware/libhardware/hardware.c` | `hw_get_module` |
| `hardware/libhardware_legacy/power/power.c` | `acquire_wake_lock` `release_wake_lock` |
| `hardware/ril/libril/ril.cpp` | `requestToString` |
| `system/core/libcutils/ashmem-dev.c` | `ashmem_create_region` `ashmem_set_prot_region` |
| `system/core/libcutils/properties.c` | `property_get` `property_set` |
| `system/core/libcutils/record_stream.c` | `record_stream_free` `record_stream_get_next` `record_stream_new` |
| `system/core/libcutils/strdup16to8.c` | `strndup16to8` |
| `system/core/libcutils/strdup8to16.c` | `strdup8to16` |
| `system/core/libcutils/{name}.c` | `socket_local_client` `socket_local_server` `socket_loopback_client` `socket_loopback_server` |
| `system/core/liblog/logd_write.c` | `__android_log_print` |
| `system/core/libutils/SystemClock.cpp` | `_ZN7android15elapsedRealtimeEv` |

ARM EABI: `libgcc_compat.c` retains references for LP32. In [GCC 4.9.4](https://github.com/gcc-mirror/gcc/tree/releases/gcc-4.9.4), `libgcc/config/arm/lib1funcs.S` implements the int division/remainder and long left shift entries, `bpabi.S` implements the long division pairs, `ieee754-sf.S` the long-to-float conversion, and `unwind-arm.c` supplies the ARM personality routines. `libstdc++-v3/libsupc++/atexit_arm.cc` defines `__aeabi_atexit`; the CM13 ARM libc map lists it, but the object supplying it to this build is unknown. `__aeabi_f2lz` is listed in the ARM **libm** map; `external/compiler-rt/lib/builtins/fixsfdi.c` is an implementation reference, not evidence that its object was linked. Check final ARM `.dynsym` and version/visibility, including `LIBC_PRIVATE`, before declaring these strong imports closed.

For `libgenlock.so` the source root is [the Kyle display tree](https://github.com/KylessOpenlp/android_hardware_qcom_display-legacy/tree/7f5a98713dc0e877a801101424a083ba5374aecd). For STLport the paths refer to [AOSP android-5.1.1_r38](https://android.googlesource.com/platform/external/stlport/+/android-5.1.1_r38/), a candidate outside the CM13 manifest. The matched `/system/lib/…` providers above are from `blob-elf-defined.txt`, not from similarly named source builds. `libOpenVG.so` has **no** definitions section in that report.

The CM13 `libstdc++` target in `bionic/libc/Android.mk` supplies basic C++ ABI functions, not STLport. For the IMEs, `external/libcxx/Android.mk` whole-links `libc++abi`; `libc++.so` is not a direct dependency of either IME. `__cxa_type_match` has a GNU ARM reference in GCC 4.9 `libstdc++-v3/libsupc++/eh_arm.cc`, not a verified linked CM13 provider. Preserve weak semantics; prefer the CM13 IME. The LP32 `__sF` export does not by itself validate direct access to `FILE` internals. `getlogin` in bionic returns a passwd-derived value, not proof of a particular user name.

`Parcel.cpp` implements `writeString16(const char16_t*, size_t)`; the requested `PKt` is `const unsigned short*`, distinct from C++11 `PKDs`. Check actual build mangling/compatibility exports. Even a typed forwarding entry would require a compatible `Parcel` instance. The other Parcel/String16 methods have corresponding source signatures; their receiver, destructor and returned-by-value object layouts remain private. BoringSSL provides the AES APIs by name: verify caller-allocated `AES_KEY` representation with the deferred radio set.

### Legacy Bluetooth source references

The CM13 manifest selects `system/bt`. The references below identify code implementing the old names, **not** matching CM13 modules or evidence of the vendor builds: [AOSP BlueZ](https://android.googlesource.com/platform/external/bluetooth/bluez/+/android-4.1.2_r1/), [AOSP D-Bus](https://android.googlesource.com/platform/external/dbus/+/android-4.1.2_r1/) and [GLib 2.28.8](https://github.com/GNOME/glib/tree/2.28.8). Paths are relative to those trees. No export reports were supplied for those providers. GLib event loops, D-Bus watches/messages and SDP/HCI session state require a matching implementation.

| Reference | Source | Names |
| --- | --- | --- |
| bluez | `btio/btio.c` | `bt_io_accept` `bt_io_connect` `bt_io_error_quark` `bt_io_get` `bt_io_listen` `bt_io_set` |
| bluez | `lib/bluetooth.c` | `ba2str` `bachk` `bt_free` `str2ba` |
| bluez | `lib/hci.c` | `hci_close_dev` `hci_devba` `hci_devid` `hci_devinfo` `hci_get_route` `hci_open_dev` `hci_read_local_version` `hci_send_cmd` `hci_send_req` `hci_write_link_supervision_timeout` |
| bluez | `lib/sdp.c` | `sdp_append_to_buf` `sdp_append_to_pdu` `sdp_attr_add` `sdp_attr_add_new` `sdp_attr_replace` `sdp_close` `sdp_connect` `sdp_copy_record` `sdp_data_alloc` `sdp_data_alloc_with_length` `sdp_data_free` `sdp_data_get` `sdp_extract_attr` `sdp_extract_pdu` `sdp_extract_seqtype` `sdp_gen_record_pdu` `sdp_get_access_protos` `sdp_get_proto_port` `sdp_get_socket` `sdp_get_uuidseq_attr` `sdp_list_append` `sdp_list_free` `sdp_list_insert_sorted` `sdp_list_remove` `sdp_pattern_add_uuid` `sdp_process` `sdp_record_alloc` `sdp_record_free` `sdp_seq_alloc` `sdp_service_search_attr_async` `sdp_set_access_protos` `sdp_set_info_attr` `sdp_set_notify` `sdp_set_profile_descs` `sdp_set_url_attr` `sdp_set_uuidseq_attr` `sdp_uuid128_cmp` `sdp_uuid128_create` `sdp_uuid128_to_uuid` `sdp_uuid16_cmp` `sdp_uuid16_create` `sdp_uuid16_to_uuid128` `sdp_uuid2strn` `sdp_uuid32_to_uuid128` `sdp_uuid_cmp` `sdp_uuid_extract` `sdp_uuid_to_uuid128` |
| bluez | `lib/uuid.c` | `bt_string_to_uuid` `bt_uuid128_create` `bt_uuid16_create` `bt_uuid_cmp` `bt_uuid_to_string` `bt_uuid_to_uuid128` |
| dbus | `dbus/dbus-bus.c` | `dbus_bus_add_match` `dbus_bus_get` `dbus_bus_get_private` `dbus_bus_get_unique_name` `dbus_bus_remove_match` `dbus_bus_request_name` |
| dbus | `dbus/dbus-connection.c` | `dbus_connection_add_filter` `dbus_connection_dispatch` `dbus_connection_get_dispatch_status` `dbus_connection_get_is_connected` `dbus_connection_get_object_path_data` `dbus_connection_list_registered` `dbus_connection_ref` `dbus_connection_register_object_path` `dbus_connection_remove_filter` `dbus_connection_send` `dbus_connection_send_with_reply` `dbus_connection_set_dispatch_status_function` `dbus_connection_set_exit_on_disconnect` `dbus_connection_set_timeout_functions` `dbus_connection_set_watch_functions` `dbus_connection_unref` `dbus_connection_unregister_object_path` |
| dbus | `dbus/dbus-errors.c` | `dbus_error_free` `dbus_error_has_name` `dbus_error_init` `dbus_error_is_set` `dbus_set_error` `dbus_set_error_const` |
| dbus | `dbus/dbus-memory.c` | `dbus_free` `dbus_free_string_array` `dbus_malloc0` |
| dbus | `dbus/dbus-message.c` | `dbus_message_append_args` `dbus_message_append_args_valist` `dbus_message_get_args` `dbus_message_get_interface` `dbus_message_get_member` `dbus_message_get_path` `dbus_message_get_sender` `dbus_message_get_signature` `dbus_message_get_type` `dbus_message_has_signature` `dbus_message_is_method_call` `dbus_message_iter_append_basic` `dbus_message_iter_append_fixed_array` `dbus_message_iter_close_container` `dbus_message_iter_get_arg_type` `dbus_message_iter_get_basic` `dbus_message_iter_get_element_type` `dbus_message_iter_get_fixed_array` `dbus_message_iter_init` `dbus_message_iter_init_append` `dbus_message_iter_next` `dbus_message_iter_open_container` `dbus_message_iter_recurse` `dbus_message_new_error` `dbus_message_new_method_call` `dbus_message_new_method_return` `dbus_message_new_signal` `dbus_message_ref` `dbus_message_set_no_reply` `dbus_message_unref` `dbus_set_error_from_message` |
| dbus | `dbus/dbus-pending-call.c` | `dbus_pending_call_cancel` `dbus_pending_call_set_notify` `dbus_pending_call_steal_reply` `dbus_pending_call_unref` |
| dbus | `dbus/dbus-signature.c` | `dbus_type_is_fixed` |
| dbus | `dbus/dbus-timeout.c` | `dbus_timeout_get_enabled` `dbus_timeout_get_interval` `dbus_timeout_handle` `dbus_timeout_set_data` |
| dbus | `dbus/dbus-watch.c` | `dbus_watch_get_enabled` `dbus_watch_get_fd` `dbus_watch_get_flags` `dbus_watch_handle` `dbus_watch_set_data` |
| glib | `glib/gatomic.c` | `g_atomic_int_add` `g_atomic_int_exchange_and_add` |
| glib | `glib/gdataset.c` | `g_quark_from_static_string` |
| glib | `glib/gdir.c` | `g_dir_close` `g_dir_open` `g_dir_read_name` |
| glib | `glib/gerror.c` | `g_clear_error` `g_error_free` `g_set_error` |
| glib | `glib/gfileutils.c` | `g_build_filename` `g_file_get_contents` |
| glib | `glib/giochannel.c` | `g_io_add_watch` `g_io_add_watch_full` `g_io_channel_read_chars` `g_io_channel_ref` `g_io_channel_set_buffered` `g_io_channel_set_close_on_unref` `g_io_channel_set_encoding` `g_io_channel_set_flags` `g_io_channel_shutdown` `g_io_channel_unref` `g_io_channel_write_chars` |
| glib | `glib/giounix.c` | `g_io_channel_unix_get_fd` `g_io_channel_unix_new` |
| glib | `glib/gkeyfile.c` | `g_key_file_free` `g_key_file_get_boolean` `g_key_file_get_integer` `g_key_file_get_string` `g_key_file_get_string_list` `g_key_file_load_from_file` `g_key_file_new` `g_key_file_set_list_separator` |
| glib | `glib/glist.c` | `g_list_find_custom` `g_list_foreach` `g_list_free` `g_list_insert_sorted` `g_list_last` `g_list_remove` |
| glib | `glib/gmain.c` | `g_idle_add` `g_idle_add_full` `g_main_loop_new` `g_main_loop_quit` `g_main_loop_run` `g_main_loop_unref` `g_source_remove` `g_timeout_add` `g_timeout_add_seconds` `g_timeout_add_seconds_full` |
| glib | `glib/gmem.c` | `g_free` `g_malloc` `g_malloc0` `g_realloc` `g_try_malloc0` `g_try_realloc` |
| glib | `glib/gmessages.c` | `g_printerr` |
| glib | `glib/goption.c` | `g_option_context_add_main_entries` `g_option_context_free` `g_option_context_new` `g_option_context_parse` |
| glib | `glib/gpattern.c` | `g_pattern_match_simple` |
| glib | `glib/gqueue.c` | `g_queue_find_custom` `g_queue_free` `g_queue_get_length` `g_queue_is_empty` `g_queue_new` `g_queue_peek_head` `g_queue_pop_head` `g_queue_push_head` `g_queue_push_tail` `g_queue_remove` |
| glib | `glib/gslist.c` | `g_slist_append` `g_slist_concat` `g_slist_copy` `g_slist_delete_link` `g_slist_find` `g_slist_find_custom` `g_slist_foreach` `g_slist_free` `g_slist_insert_sorted` `g_slist_last` `g_slist_length` `g_slist_prepend` `g_slist_remove` `g_slist_sort` |
| glib | `glib/gstrfuncs.c` | `g_ascii_strup` `g_memdup` `g_str_has_prefix` `g_str_has_suffix` `g_strchomp` `g_strchug` `g_strconcat` `g_strdelimit` `g_strdup` `g_strdup_printf` `g_strfreev` `g_strndup` `g_strsplit` `g_strsplit_set` |
| glib | `glib/gstring.c` | `g_str_equal` `g_string_append` `g_string_append_printf` `g_string_free` `g_string_new` |
| glib | `glib/gtestutils.c` | `g_assertion_message_expr` `g_strcmp0` |
| glib | `glib/gutf8.c` | `g_utf8_validate` |

### Qualcomm radio providers

For the N? groups above, candidates are SONAMEs in the reported dependency family, not proven implementations. In particular `qmi_client_*`, generated service/IDL table objects, list/bit helpers and callback registries can live in transitive libraries. No baseband RPC/QMI/diag/data definitions, generated message tables or matched private source files occur in the inputs. Compare `readelf -WsW`/versions on the active CM11 set and the selected CM13 build before revisiting; use a real stateful provider. The two different `libcm.so` / `libril-qc-1.so` sets recorded in Stage 1 cannot be selected by basename. `requestToString` has a CM13 C implementation in `hardware/ril/libril/ril.cpp`; that does not establish the rest of the Samsung daemon/message ABI.
