/* Test-only tracing, scheduling, and opt-in CP storage/address services. */
#include "capid-service.h"
#include "hdmi-format-service.h"
#include "dmm-service.h"
#include "headless-osd.h"
#include "fast-shm.h"
#include "gui-model-store.h"
#include "device-models/vdf-device.h"
#include "device-models/touch-panel-device.h"
#include "device-models/tcin-device.h"
#include "device-models/vef-path-device.h"
#include "device-models/adf-proc-device.h"
#include "device-models/adf-set-input-device.h"
#include "device-models/adf-set-output-device.h"
#include "device-models/bb-set-mode-device.h"
#include "device-models/bb-timecode-control.h"
#include "device-models/imaging-pin-connection.h"
#include "device-models/imaging-control-connection.h"
#include "device-models/imaging-adf-connection.h"
#include "device-models/infrabb-vef-connection.h"
#include "device-models/infrabb-vef-control-connection.h"
#include "device-models/vef-pinmem-input-connection.h"
#include "device-models/vef-pinmem-control-connection.h"
#include "device-models/scalar-connection.h"
#include "device-models/adf-connection.h"
#include "device-models/pinmem-drawinfo-connection.h"
#include "device-models/adf-hdmi-audio-connection.h"
#include "device-models/hdmi-video-state.h"
#include "device-models/hdmi-public-backup.h"
#include "device-models/hdmi-upm-receipt.h"
#include "device-models/pinmem-hdmi-video-connection.h"
#include "device-models/osd-buffer-owner.h"
#include "device-models/osd-pin-format.h"
#include "device-models/pinmem-osd-connection.h"
#include "device-models/vef-resource-guard.h"
#include "device-models/hdmi-device.h"
#include "device-models/hdmi-pin-device.h"
#include "device-models/audio-device.h"
#include "osdpin-registry.h"
#include "dig-level-device.h"
#include "cp-periodic-service.h"
#include "dmm-unit-config.h"
#include "rm-file-device.h"
#include "power-notice.h"
static void (*file_media_flush_pending_fn)(void);
static void (*file_media_flush_cancel_retry_fn)(void);
static void (*real_bt_error_place)(void *,unsigned short,unsigned int);
void observe_bt_error_place(void *,unsigned short,unsigned int) __asm__("_ZN8BTUtils_6BTBlog10errorPlaceEtj");
#include "device-models/pinmem-device.h"
#include "device-models/scalar-device.h"
#include "device-models/adf-device.h"
#include "infrabb-registry.h"
#include "drawinfo-registry.h"
#include "device-models/pin-connection.h"
#include "device-models/pin-buffer-owner.h"
#include "device-models/cp-background-device.h"
#include "device-models/cp302c-no-transition.h"
#include "device-models/cp-notification-control.h"
#include "device-models/cp-parameter-batch.h"
#include "device-models/cp-capture-format.h"
#include "device-models/cp-output-policy.h"
#include "device-models/cp-startup-controls-diagnostic.h"
#include "device-models/cp-ee-controls-diagnostic.h"
#include "device-models/cp-movie-format-diagnostic.h"
#include "device-models/cp-start-state-provider.h"
#include "device-models/cp-parameter-state.h"
#include "device-models/cp-parameter-view.h"
#include "device-models/cp-property-stage-file.h"
#include "device-models/cp-state-publication.h"
#include "device-models/functional-camera-control.h"
#include "device-models/functional-still-format.h"
#include "device-models/functional-startup-control.h"
#include "functional-camera-bridge.h"
#include "functional-camera-events.h"
#include "functional-mpr-codec.h"
#include "functional-mpr-memory.h"
#include "functional-jpeg-codec.h"
#include "functional-capture.h"
#include "functional-face-runtime.h"
#include "functional-face-ap-observer.h"
#include "functional-face-proc.h"
#include "functional-face-sdk.h"
#include "functional-face-source-snapshot.h"
#include "device-models/functional-vdf-path.h"
#include "device-models/functional-histogram.h"
#include "device-models/functional-background-start.h"
#include "device-models/functional-vdf-layout-stage.h"
#include "device-models/functional-cp-zoom.h"
#include "device-models/virtual-lens-hud.h"
#include "device-models/virtual-cmos-capture.h"
static void vcmos_resolve_handle(void *handle);
static void vcmos_resolve(void);
static void vcmos_resolve_mpr_handle(void *handle);
static void vcmos_resolve_mpr(void);
typedef unsigned long size_t;
typedef unsigned long pthread_t;
static int (*sd_ack_create)(pthread_t *,const void *,void *(*)(void *),void *);
static int (*sd_ack_detach)(pthread_t);
extern void *dlvsym(void *, const char *, const char *);
extern int open(const char *, int, ...);
extern int pipe(int[2]);
extern int rename(const char *, const char *);
extern int unlink(const char *);
extern long write(int, const void *, size_t);
extern long read(int, void *, size_t);
extern long readlink(const char *, char *, size_t);
extern long pread(int, void *, size_t, long);
extern int *__errno_location(void);
extern long syscall(long, ...);
extern unsigned long strtoul(const char *, char **, int);
extern int close(int);
extern void *malloc(size_t);
extern void free(void *);
extern int getpid(void);
extern char *getenv(const char *);
extern char *strstr(const char *, const char *);
extern int memcmp(const void *, const void *, size_t);
#include "observer-process-scope.h"
extern void *memcpy(void *, const void *, size_t);
extern int snprintf(char *, size_t, const char *, ...);
extern int sscanf(const char *, const char *, ...);
extern void *mmap(void *, size_t, int, int, int, unsigned long);
extern int munmap(void *, size_t);
extern int mprotect(void *, size_t, int);
extern char *strchr(const char *, int);
static unsigned char *memory_log;
static void *(*real_dlsym)(void *, const char *);
static void *(*real_dlopen)(const char *, int);
static int (*real_attr_policy)(void *, int);
static int (*real_attr_param)(void *, const void *);
static int (*real_thread_param)(pthread_t, int, const void *);
static int (*real_scheduler)(int, int, const void *);
static void *(*real_application_init)(void *);
static void *(*real_uxengine_init2)(void *);
static unsigned long appfw_base;
static unsigned int vdf_config_used;
static unsigned int touch_config_used;
static unsigned int tcin_config_used;
static unsigned int vef_path_used;
static int vef_path_enabled;
static unsigned int adf_proc_used;
static int adf_proc_enabled;
static unsigned int adf_set_input_used;
static int adf_set_input_enabled;
static unsigned int adf_set_output_used;
static int full_adf_set_output_enabled;
static unsigned int bb_set_mode_used;
static int full_bb_set_mode_enabled;
static unsigned int functional_bb_timecode_control_used, functional_bb_timecode_audit_pid;
static _Thread_local unsigned int functional_bb_timecode_dispatch_command;
static _Thread_local unsigned int functional_bb_timecode_episode_guard_passed;
static int functional_bb_timecode_wake_episode_pid;
static unsigned int functional_bb_timecode_wake_episode_generation;
static unsigned long long functional_bb_timecode_audit_sequence;
static unsigned long long functional_bb_timecode_preset_audit_sequence;
static unsigned int imaging_pin_connection_used;
static int imaging_pin_connection_enabled;
static unsigned int imaging_control_connection_used;
static int imaging_control_connection_enabled;
static unsigned int imaging_adf_connection_used;
static int imaging_adf_connection_enabled;
static unsigned int infrabb_vef_connection_used;
static int infrabb_vef_connection_enabled;
static unsigned int infrabb_vef_control_connection_used;
static int infrabb_vef_control_connection_enabled;
static unsigned int vef_pinmem_input_connection_used;
static int vef_pinmem_input_connection_enabled;
static unsigned int vef_pinmem_control_connection_used,pinmem_peer_connections_used,adf_hdmi_audio_connection_used;
static int vef_pinmem_control_connection_enabled,pinmem_peer_connections_enabled,adf_hdmi_audio_connection_enabled;
static unsigned int pinmem_hdmi_video_connection_used,pinmem_osd_connection_used;
static int pinmem_hdmi_video_connection_enabled,pinmem_osd_connection_enabled;
static int cp302c_no_transition_enabled,cp302c_diagnostic_enabled;
static unsigned int cp302c_no_transition_used;
static int cp_notification_control_enabled;
static unsigned int cp_notification_control_used;
static struct cp_parameter_batch cp_parameter_batch_state;
static struct cp_output_policy cp_output_policy_state;
static unsigned long cp_parameter_batch_mutex[6];
static void *cp_parameter_batch_retained_request;
static int cp_capture_format_enabled;
static unsigned int cp_capture_format_used;
static int cp_startup_controls_enabled;
static unsigned int cp_startup_controls_used;
static int cp_ee_controls_enabled;
static unsigned int cp_ee_controls_used;
static int cp_movie_format_enabled;
static unsigned int cp_movie_format_used;
static int cp_owned_state_enabled;
static unsigned int cp_owned_state_used;
static int functional_camera_enabled,functional_camera_setup_error;
static int lens_position_enabled;
static unsigned int functional_camera_control_used,functional_mpr_codec_used,functional_vdf_path_used;
static unsigned int functional_cp_parameter_bank_used;
static unsigned int functional_cp_crank_control_used,functional_cp_crank_control_ticket_pid;
static unsigned long functional_cp_crank_control_ticket_mutex[6];
static struct { void *request, *reply; unsigned int request_destination, reply_destination; uint64_t transaction; } functional_cp_crank_control_ticket;
static unsigned int functional_cp_movie_format_used,functional_cp_movie_format_ticket_pid;
static unsigned long functional_cp_movie_format_ticket_mutex[6];
static struct { void *request, *reply; unsigned int request_destination, reply_destination; uint64_t transaction; } functional_cp_movie_format_ticket;
static unsigned int functional_cp_ou_crank_control_used,functional_cp_ou_crank_control_ticket_pid;
static unsigned long functional_cp_ou_crank_control_ticket_mutex[6];
static struct { void *request; unsigned int destination; uint64_t transaction; } functional_cp_ou_crank_control_ticket;
static _Thread_local struct { void *pointer; unsigned int destination; uint64_t transaction; } functional_cp_parameter_bank_ticket;
static unsigned int functional_still_format_used,still_format_ticket_ready,still_format_ticket_pid;
static unsigned long still_format_ticket_pointer;
static unsigned int still_format_ticket_destination;
static uint64_t still_format_ticket_cycle;
static unsigned int functional_startup_control_used,startup_control_ticket_ready,startup_control_ticket_pid;
static unsigned long startup_control_ticket_pointer;
static unsigned int startup_control_ticket_destination;
static uint64_t startup_control_ticket_cycle;
static unsigned int functional_mpr_binding,functional_vdf_binding;
static unsigned int functional_histogram_binding,functional_histogram_used;
static int functional_histogram_owner_pid;
static unsigned int functional_background_start_binding,functional_background_start_used;
static int functional_background_start_owner_pid;
static unsigned int functional_face_used;
static int functional_face_owner_pid;
static _Thread_local struct functional_face_runtime_ticket functional_face_ticket;
static _Thread_local struct functional_face_ap_observer functional_face_ap_state;
static _Thread_local struct { void *pointer; unsigned int destination; uint64_t cycle; } functional_background_start_ticket;
struct functional_histogram_receive_ticket { void *pointer; unsigned int destination; uint64_t cycle; unsigned int ready; };
static struct functional_histogram_receive_ticket functional_histogram_tickets[2];
static unsigned int functional_layout_stage_binding,functional_layout_stage_used;
static int functional_layout_stage_error;
static _Thread_local struct { void *pointer; unsigned int destination; uint64_t cycle; } functional_layout_stage_ticket;
static unsigned int functional_cp_zoom_used,functional_cp_zoom_binding;
static int functional_cp_zoom_setup_error;
static uint64_t functional_cp_zoom_sequence;
static _Thread_local struct { void *pointer; unsigned int destination; uint64_t cycle; } functional_vdf_ticket;
static void *functional_mpr_library_handle;
static struct cp_start_state_provider cp_owned_start_state;
static struct cp_parameter_state cp_owned_parameters;
static struct cp_parameter_view cp_owned_parameter_view;
static struct cp_property_stage cp_owned_property_stage;
static struct cp_parameter_import cp_owned_parameter_import;
static int cp_owned_bootstrap_inputs(void);
static unsigned long cp_owned_state_mutex[6];
static void observe_cp302c_3007_free(unsigned int,const unsigned char [12]);
static unsigned int hdmi_config_used;
static unsigned int audio_config_used;
static unsigned int dig_level_used;
static unsigned int dmm_unit_used;
static unsigned int pin_registry_used;
static unsigned int pin_connection_used;
/* MENU_BB_READY_LATE=1 defers the single 0x2003/0x8201 fulfilment away from the plane-table
   completion (see screen-blocker/REPORT.md E2): on real hardware CP sends it after the output
   pipeline has started, i.e. after the cold-boot chain, not in the middle of it. The event is
   then delivered on the first app-side send that follows an injected key. */
static int bb_ready_pending;
static int bb_key_seen;
static int (*real_updater_init)(void);
static int (*real_updater_exit)(void);
static int (*real_dynamic_id)(unsigned int, unsigned int, unsigned long);
static int (*real_reg_sync)(unsigned int, void **, void *, unsigned long);
static int (*real_reg_async)(unsigned int, void **, void *, unsigned long);
static int (*real_unreg_async)(unsigned int,void *);
static int rm_file_enabled;
static int observed_send_msg(unsigned int, void *);
static void ensure_real_send_msg(void);
static int (*real_send_msg)(unsigned int, void *);
static int (*real_send_msg_raw)(unsigned int, void *);
static int (*real_send_sync)(unsigned int, void *);
static int (*real_send_sync_direct)(unsigned int, void *);
static int (*real_stat_msgq)(unsigned int,void *);
static unsigned int (*real_media_open)(const char *,unsigned int,void **);
unsigned int mcmn_drv_open(const char *,unsigned int,void **);
static int (*real_allocate_msg)(unsigned int, void **, unsigned int, unsigned int);
static int (*native_real_allocate_msg)(unsigned int, void **, unsigned int, unsigned int);
static int native_tracked_allocate_msg(unsigned int, void **, unsigned int, unsigned int);
static int (*real_free_msg)(unsigned int, void *);
/* Lens-version virtual service: 0x912503d0 has no kernel queue in QEMU, so requests
   valloc'd by libInfraGetVersion.so+0xe08 borrow the always-present ulog queue pool
   (0x8f013a) and are remembered here so the matching free returns them to that pool. */
#define LENS_POOL_SLOTS 8
static struct { void *message; unsigned int borrowed_from; int live; } lens_pool[LENS_POOL_SLOTS];
static unsigned long lens_pool_lock[6];
static unsigned int backup_service_count;
static int backup_service_enabled;
static unsigned int sensor_service_count;
static unsigned int (*real_get_source)(void *);
static void (*real_set_source)(void *, unsigned int);
static unsigned int (*real_msg_size)(void *);
static int (*real_rcv_msg_tmo)(unsigned int, void **, long);
static int (*real_u_rcv_msg_tmo)(unsigned int, void **, long);
static __thread unsigned int native_receive_depth;
static int (*real_backup_get_datasize)(unsigned int);
static int (*real_backup_nread)(unsigned int, void *, int);
static int hdmi_video_backup_read(unsigned int,void *,unsigned int,unsigned int *);
typedef struct { const char *dli_fname; void *dli_fbase; const char *dli_sname; void *dli_saddr; } Dl_info;
static int (*real_dladdr)(void *, Dl_info *);
extern int pthread_mutex_lock(void *);
extern int pthread_mutex_unlock(void *);
extern int pthread_mutex_trylock(void *);
static unsigned long cap_lock[6]; /* AArch64 glibc 2.25 pthread_mutex_t is 48 bytes */
static struct cap_service capid;
static int capid_enabled;
static int sa_address_enabled;
static int hdmi_format_enabled;
static struct hdmi_format_state hdmi_format;
static int hdmi_photo_enabled;
static struct hdmi_photo_state hdmi_photo;
static int display_info_enabled;
static int subscription_enabled;
static unsigned long captured_menu_controller;
/* The thread that runs the application's UI (learned from create_screen). Activating a mode controller
   from an arbitrary worker thread aborted the guest, so the message-loop path only fires on this tid. */
static unsigned int ui_thread_id;
static unsigned int create_screen_active, create_screen_returned;
static int sequence_event_enabled;
/* Our own 'BB output ready' fulfilment: on real hardware the CP sends it. Fulfilling a promise the
   application has already completed throws future_error(2) and aborts IWrapperBBSub, so this is now
   opt-in only (MENU_BB_READY_INJECT=1) instead of firing on every plane-config request. */
static int bb_ready_inject_enabled;
/* Panel/EVF geometry reported to the model. The retail UI resources are authored for a
   720x480 LCD and a 1024x768 EVF (master_normal.uxc contains 768 fifty times and 480 not at
   all), so 640x480 is a placeholder that may not match any layout. Override with
   QEMU_DISPLAY_SIZE="<panel_w>x<panel_h>,<evf_w>x<evf_h>" and QEMU_DISPLAY_ASPECT="p,e". */
static struct display_info virtual_display = {640, 480, 640, 480, 1, 1};
static int dmm_enabled;
static struct dmm_service dmm;
int sa_address_reply(const unsigned char *, unsigned char *);
static int (*real_kikilog_notify)(unsigned int);
static int (*real_gpe_fill)(int, int, unsigned int *, const void *);
/* MonLib monitor-console guard: MonDrv::Init fails in QEMU (/dev/mem absent at
   devtmpfs and unusable via mknod without the kernel mem driver), leaving the
   console queue pointers NULL; any later MonDrv output then SEGVs inside
   libMWF+0x409d0 (run-y3ruwbci/yol1gsix/podfartv/2jqg0nsj/4vxgchsa). libMWF
   calls its own exports through the PLT, so redirecting the queue probes to
   "queue full" reproduces the real camera's drop-output behavior safely. */
#if 0 /* dq0o3yjm reconstruction: post-good-build additions disabled */
static int (*real_monqueue_isfull)(void *);
static int (*real_monqueue_nearlyfull)(void *);
static int (*real_monqueue_isempty)(void *);
static unsigned long (*real_monqueue_remain)(void *);
static int (*real_monqueue_enqueue)(void *, unsigned char);
static unsigned long (*real_monqueue_dequeue)(void *);
int _ZN8MonQueue6IsFullEv(void *queue) {
    if (!queue) return 1;  /* full: MonDrv::SetInputChar/Putchar drop and return -1 */
    return real_monqueue_isfull ? real_monqueue_isfull(queue) : 0;
}
int _ZN8MonQueue12IsNearlyFullEv(void *queue) {
    if (!queue) return 1;  /* full: MonDrv::PutcharSub drops the character */
    return real_monqueue_nearlyfull ? real_monqueue_nearlyfull(queue) : 0;
}
int _ZN8MonQueue7IsEmptyEv(void *queue) {
    if (!queue) return 1;  /* empty: output drain loops sleep instead of deref */
    return real_monqueue_isempty ? real_monqueue_isempty(queue) : 1;
}
unsigned long _ZN8MonQueue14GetQueueRemainEv(void *queue) {
    if (!queue) return 0x40;  /* default ring capacity headroom */
    return real_monqueue_remain ? real_monqueue_remain(queue) : 0x40;
}
int _ZN8MonQueue7EnQueueEh(void *queue, unsigned char value) {
    if (!queue) return -1;  /* drop */
    return real_monqueue_enqueue ? real_monqueue_enqueue(queue, value) : -1;
}
unsigned long _ZN8MonQueue7DeQueueEv(void *queue) {
    if (!queue) return 0xffffffff;  /* empty marker */
    return real_monqueue_dequeue ? real_monqueue_dequeue(queue) : 0xffffffff;
}
#endif /* dq0o3yjm reconstruction */
static int (*real_gpe_blit)(int, int, unsigned int *, const void *);
static unsigned int gpe_capture_count;
static int software_gpe;
static int software_rgba4444;
static int raster_fd = -1;
static int (*real_draw_initialize)(int);
int software_draw_initialize(int) __asm__("_ZN5mpgpe14InitializeDrawENS_3GpeE");
static int (*real_gperm_initialize)(const void *);
int software_gperm_initialize(const void *) __asm__("_ZNK5mpgpe5Gperm4InitEv");
static int (*real_worker_fill)(int, int, unsigned int, unsigned int, const void *);
static int (*real_worker_blit)(int, int, unsigned int, unsigned int, const void *);
static int (*real_worker_flush)(int, int, unsigned int, unsigned int, const void *);
static int raster_failed;
static unsigned long headless_raster_mutex[6], headless_lifecycle_mutex[6];
#include "gpe-copy.h"
#include "gpe-sprite.h"
#include "sony-lz77.h"
int software_flush_worker(int, int, unsigned int, unsigned int, const void *)
    __asm__("_ZN5mpgpe5FlushENS_3GpeENS_7IntCoreEjjRKNS_10FlushParamE");
static int (*real_draw_complete)(unsigned int, const void *, size_t);
int gpe_uniform_fill(unsigned char *, size_t, const unsigned int *);
int software_fill_worker(int, int, unsigned int, unsigned int, const void *)
    __asm__("_ZN5mpgpe8FillRectENS_3GpeENS_7IntCoreEjjRKNS_13FillRectParamE");
int software_blit_worker(int, int, unsigned int, unsigned int, const void *)
    __asm__("_ZN5mpgpe7BitBlitENS_3GpeENS_7IntCoreEjjRKNS_12BitBlitParamE");
static int same_name(const char *, const char *);
static void record(const char *, const char *);
/* appFw calls iCrypt_HasPublicKey from sequence_boot::run but neither im.elf nor appFw lists
   libInfraCrypt.so in DT_NEEDED, so the dynamic linker fails the lazy lookup and kills the process
   ("symbol lookup error: ... undefined symbol: iCrypt_HasPublicKey"). The library ships in this
   firmware rootfs and defines that symbol, so loading it RTLD_GLOBAL before appFw is imported
   restores the symbol environment instead of faking the call. */
static void load_crypt_library(void) {
    typedef const char *(*dlerror_type)(void);
    dlerror_type get_error = (dlerror_type)real_dlsym((void *)-1, "dlerror");
    static const char *candidates[] = { "libInfraCrypt.so", "/usr/lib/libInfraCrypt.so", "/usr/lib/menu/libInfraCrypt.so" };
    char text[288];
    int written = 0;
    for (unsigned int i = 0; i < sizeof candidates / sizeof candidates[0]; ++i) {
        if (get_error) (void)get_error();               /* clear any stale error */
        /* RTLD_LAZY: bind function symbols on first call instead of demanding every
           dependency symbol now. libInfraSKD.so (pulled in by libInfraCrypt.so) leaves
           osal_unreg_msg_queue_cb unresolved at this point, and RTLD_NOW made that fatal even
           though the symbol appFw actually needs (iCrypt_HasPublicKey) is defined by this same
           library. Data relocations are still resolved eagerly by the loader. */
        void *handle = real_dlopen(candidates[i], 1 | 0x100 /* RTLD_LAZY | RTLD_GLOBAL */);
        const char *reason = (handle || !get_error) ? 0 : get_error();
        written += snprintf(text + written, sizeof text - (size_t)written, "%s%s=%s%s",
                            i ? "; " : "", candidates[i], handle ? "ok" : "FAIL",
                            handle ? "" : (reason && *reason ? reason : "(no dlerror)"));
        if (handle) break;
        if (written > (int)sizeof text - 64) break;
    }
    record("CRYPT_LIB ", text);
}
static void install_option_probes(void);
static void install_honest_route_hook(void);
static void patch_bt_null_load(void);
static unsigned long find_library_base(const char *);
extern unsigned long observe_appfw_base;
static void install_sync_msg_probe(unsigned long);
/* The guest kernel already knows a destination has no receiver ("UIPC ERROR ... No snd_msg
   registered. Skip snd to 0x747") yet still reports success to the caller. Callers that then
   wait for a reply - DataflowInfraReceiver::ReceiveASync with timeout=-1, or OSAL sync calls -
   block forever on an answer nobody will send. This is the same defect that was fixed for
   SID 0x90280964: the transport must not claim a delivery it did not perform.
   MENU_HONEST_ROUTING=1 tracks locally registered ids and returns "no such destination" for a
   send to an id nothing registered, so the firmware's own error paths run instead of hanging.
   It never fabricates a reply and never rewrites one. */
/* The guest kernel already knows a destination has no receiver ("UIPC ERROR ... No snd_msg
   registered. Skip snd to 0x747") yet still reports success, so a caller that waits for a reply -
   DataflowInfraReceiver::ReceiveASync with timeout=-1 - blocks forever on an answer nobody sends.
   The same defect was fixed earlier for SID 0x90280964.
   IMPORTANT SCOPE: this must NOT be driven by "did *this process* register the id". Ids such as
   0x8f013a (ulogio log sink) are registered by *other* processes and are legitimately routed over
   uipc; blocking those broke logging and stopped the first frame entirely (measured: draws 0).
   So the decision is an explicit id list only: MENU_HONEST_ROUTING=0x747[,0x...]. Anything not
   listed keeps the original behaviour, and no reply is ever fabricated. */
static unsigned int honest_ids[16];
static unsigned int honest_id_count;
static void honest_routing_init(void) {
    const char *spec = getenv("MENU_HONEST_ROUTING");
    honest_id_count = 0;
    if (!spec) return;
    while (*spec && honest_id_count < sizeof honest_ids / sizeof honest_ids[0]) {
        while (*spec == ',' || *spec == ' ') ++spec;
        if (!*spec) break;
        unsigned int value = 0;
        unsigned int digits = 0;
        if (spec[0] == '0' && (spec[1] == 'x' || spec[1] == 'X')) spec += 2;
        while (digits < 8) {
            char c = *spec;
            unsigned int nibble;
            if (c >= '0' && c <= '9') nibble = (unsigned int)(c - '0');
            else if (c >= 'a' && c <= 'f') nibble = (unsigned int)(c - 'a' + 10);
            else if (c >= 'A' && c <= 'F') nibble = (unsigned int)(c - 'A' + 10);
            else break;
            value = (value << 4) | nibble;
            ++spec; ++digits;
        }
        if (!digits) break;
        honest_ids[honest_id_count++] = value;
    }
}
/* MEASURED: the guest kernel prints only the low 16 bits ("Skip snd to 0x747") while appFw passes
   the full composite id 0x92840747 (built at 0x34e9d30: mov w0,#0x747 + movk w0,#0x9284,lsl#16).
   Matching the whole value never fired - the run kept three "Skip snd to 0x747" with zero
   HONEST_ROUTE records even though both GOT hooks were armed. Compare the low 16 bits as well, so
   an entry may be written either as 0x747 or as 0x92840747. */
static int honest_no_receiver(unsigned int id) {
    for (unsigned int i = 0; i < honest_id_count; ++i)
        if (honest_ids[i] == id || honest_ids[i] == (id & 0xffff)) return 1;
    return 0;
}
static void start_bus_power_module(void);static void start_bus_power_module(void);
/* ---------------------------------------------------------------------------------------------
   Hooking the *sender's* GOT, not our own interposition.
   MEASURED FAILURE: with MENU_HONEST_ROUTING=0x747 the run still showed six
   "Skip snd to 0x747" and zero HONEST_ROUTE records, i.e. the Dataflow send never reached our
   global osal_snd_msg wrapper at all - dataflowInfraFramework.so calls osal_snd_msg through its
   own PLT/GOT slot (library VA 0x5a1a0, resolved statically from its .rela.plt). To speak about
   that call we must redirect that specific slot. The dispatch below is deliberately minimal: it
   only reports "no such destination" for the allow-listed ids and forwards everything else to the
   real osal, so no menu-forcing or probe logic runs on the Dataflow path.
   --------------------------------------------------------------------------------------------- */
static int pipeline_virtual_serve(unsigned int id, void *message);
static int honest_snd_dispatch(unsigned int id, void *message) {
    /* MEASURED: destinations with bits 28..30 set never enter the kernel cb table at all. The kernel
       osal_snd_msg tests `tst x19,#0x70000000` FIRST (osal_uipc.ko 0x3d78) and, when set, calls the
       single global public handler at [.bss+0x2bc0+0x1112] instead - otherwise it prints
       "No snd_msg registered". Only an in-kernel caller of osal_reg_public can install that handler;
       pcie-if.ko's pcieif_reg_public does exactly that (0x3c88 -> osal_reg_public). The userspace
       osal_reg_public in libosal_uipc.so only writes a local .bss word that nothing ever reads, so a
       userspace registration can never satisfy this path. 0x92840747 belongs to that class, so serve
       it here in the sender's own process instead. */
    if (pipeline_virtual_serve(id, message)) return 0;
    if (honest_no_receiver(id)) {
        static unsigned int seen;
        if (seen++ < 16) {
            char text[144];
            snprintf(text, sizeof text, "n=%u tid=%ld dest=%#x -> -1021 (allow-listed, nothing registered)",
                     seen, syscall(178), id);
            record("HONEST_ROUTE ", text);
        }
        return -1021;
    }
    ensure_real_send_msg();
    if (!real_send_msg) return -1021;
    return real_send_msg(id, message);
}
static void ensure_real_send_msg(void) {
    if (!real_send_msg_raw) real_send_msg_raw = real_dlsym((void *)-1, "osal_snd_msg");
    real_send_msg = real_send_msg_raw ? observed_send_msg : 0;
}
/* Bounded attribution for the 0x803e dynamic reply family. This wrapper does
   not alter ownership, payload, destination or the real send result. */
static int observed_send_msg(unsigned int id, void *message) {
    static unsigned int dynamic_reply_seen;
    unsigned int size;
    if (!real_send_msg_raw) return -1021;
    size = (real_msg_size && message) ? real_msg_size(message) : 0;
    if ((id & 0xffff8000U) == 0x803e0000U && dynamic_reply_seen < 32) {
        unsigned int i, source = (real_get_source && message) ? real_get_source(message) : 0;
        const unsigned char *body = message;
        char prefix[33], text[320];
        int rc;
        ++dynamic_reply_seen;
        for (i = 0; i < 16; ++i)
            snprintf(prefix + i * 2, 3, "%02x", body && i < size ? body[i] : 0);
        prefix[32] = 0;
        rc = real_send_msg_raw(id, message);
        snprintf(text, sizeof text,
                 "n=%u tid=%ld destination=%#x source=%#x bytes=%u caller=%p rc=%d raw=%s",
                 dynamic_reply_seen, syscall(178), id, source, size,
                 __builtin_return_address(0), rc, prefix);
        record("DYNAMIC_803E_SEND ", text);
        return rc;
    }
    return real_send_msg_raw(id, message);
}
/* infra_wrapper_bb::detail::send_and_wait_cmp_i (appFw 0x34e56e4) requires its osal_snd_msg to
   succeed; a failure logs "assert at infra_wrapper_bb_ipsx_sp_pp_branch.cpp:906" and aborts
   (measured). So the 0x92840747 endpoint cannot be answered with an error - it must be served.
   libInfraAvbbc.so exports InfraAvbbc_Init and registers Dataflow callbacks through
   BizDataflowInfraReceiver::RegSyncCb, i.e. it is a loadable module of the same kind as BusPower.
   MENU_INFRA_AVBBC=1 starts it with its own entry point so any reply it produces is the firmware's
   own, not a stub. */
static void install_pipeline_endpoint(void);
/* ---------------------------------------------------------------------------------------------
   Virtual imaging-pipeline endpoint for 0x92840747.
   MEASURED CONTRACT (appFw 0x34e55c8..0x34e57c8, the `send_and_wait_cmp_i` body):
       34e56e4  bl osal_snd_msg(dest, request)
       34e5778  ldr w0,[x29,#112]              ; the id the caller registered as its source
       34e5784  bl osal_rcv_msg_tmo(source, &reply, -1)
       34e5798  memcpy(caller_buffer, reply, w24)
       34e57a4  bl osal_free_msg(source, reply)
   So the caller sends the request, then blocks forever on its own source queue until somebody
   replies to that source. Nothing in this emulated camera owns 0x747 (kernel: "No snd_msg
   registered ... Skip snd to 0x747"), which is why run_i never returns and the UI promise that
   gates the shooting screen is never fulfilled.
   This endpoint registers 0x747 and, on every request, sends one message back to
   osal_get_msg_src(request), echoing the request body. That is a VIRTUAL endpoint: the reply the
   real imaging pipeline produces on hardware is not known, so the echo must not be recorded as
   verified hardware behaviour. It sends exactly one message per request, invents no status
   values, and logs every exchange.
   --------------------------------------------------------------------------------------------- */
static void *pipeline_handle;
static unsigned int pipeline_requests, pipeline_replies, pipeline_failures;
static void pipeline_endpoint_callback(void *argument, void *message) {
    (void)argument;
    if (!message || !real_get_source || !real_allocate_msg || !real_send_msg || !real_set_source) return;
    unsigned int source = real_get_source(message);
    unsigned int size = real_msg_size ? real_msg_size(message) : 0;
    const unsigned int *words = (const unsigned int *)message;
    if (pipeline_requests++ < 12) {
        char text[224];
        snprintf(text, sizeof text, "n=%u tid=%ld src=%#x bytes=%u w=%08x,%08x,%08x,%08x,%08x,%08x",
                 pipeline_requests, syscall(178), source, size,
                 size >= 4 ? words[0] : 0, size >= 8 ? words[1] : 0, size >= 12 ? words[2] : 0,
                 size >= 16 ? words[3] : 0, size >= 20 ? words[4] : 0, size >= 24 ? words[5] : 0);
        record("PIPELINE_REQ ", text);
    }
    /* c178: the capture path needs send_ignore_response_i (type13/opcode 0x14e, im.elf
     * infra_wrapper_bb:964) to 0x92840747 to SUCCEED; "ignore response" wants no reply.
     * c152 regression came from echoing boot sends, so nothing else is answered anymore:
     * waiters keep hanging exactly like the measured original run_i behavior. */
    {
        unsigned int word0 = size >= 4 ? words[0] : 0;
        unsigned int type = word0 & 0xff;
        unsigned int opcode = (word0 >> 16) & 0xffff;
        if (type == 13 && opcode == 0x14e) {
            char text[160];
            snprintf(text, sizeof text, "n=%u tid=%ld src=%#x bytes=%u consumed_no_reply",
                     pipeline_requests, syscall(178), source, size);
            record("PIPELINE_IGNORE_ACCEPT ", text);
            return;
        }
    }
    if (!source || !size) { ++pipeline_failures; record("PIPELINE_NO_REPLY ", "no source id or empty request"); return; }
    {   /* No echo for non-0x14e traffic (c152): consume silently, waiters hang as originally. */
        char text[128];
        snprintf(text, sizeof text, "n=%u tid=%ld src=%#x bytes=%u consumed_silent_no_reply",
                 pipeline_requests, syscall(178), source, size);
        record("PIPELINE_SILENT_CONSUME ", text);
        return;
    }
    void *reply = 0;
    if (real_allocate_msg(source, &reply, size, 1) || !reply) {
        ++pipeline_failures;
        record("PIPELINE_FAILED ", "reply allocation refused");
        return;
    }
    {   unsigned char *dst = reply; const unsigned char *src = message;
        for (unsigned int i = 0; i < size; ++i) dst[i] = src[i];
    }
    real_set_source(reply, 0x92840747U);
    if (real_send_msg(source, reply)) {
        ++pipeline_failures;
        if (real_free_msg) real_free_msg(source, reply);
        record("PIPELINE_FAILED ", "reply delivery refused");
        return;
    }
    if (pipeline_replies++ < 12) {
        char text[128];
        snprintf(text, sizeof text, "n=%u to=%#x bytes=%u (echo of request)", pipeline_replies, source, size);
        record("PIPELINE_REPLY ", text);
    }
}
static void install_pipeline_endpoint(void) {
    /* MEASURED BUG (first attempt): this guard tested appfw_base, which is still 0 when the
       appFw-ready hook runs - install_boot_entry_probes sets observe_appfw_base, not appfw_base -
       so the endpoint silently never armed and the run showed zero PIPELINE_ARM records with all
       six "Skip snd to 0x747" still present. Only the registration API is actually required. */
    if (pipeline_handle) return;
    if (!getenv("MENU_PIPELINE_ENDPOINT")) return;
    if (!real_reg_async) real_reg_async = real_dlsym((void *)-1, "osal_reg_msg_queue_cb");
    if (!real_reg_async) { record("PIPELINE_ARM_FAILED ", "no osal_reg_msg_queue_cb"); return; }
    /* MEASURED: u_osal_reg_msg_queue_cb passes the FULL 32-bit id into its ioctl struct
       (str w0,[x29,#48] at libosal_uipc 0x3d04), while the &0x7fff mask at 0x6b98 only indexes
       the userspace cb table. Registering 0x747 therefore yields a kernel entry for 0x747, but the
       sender targets 0x92840747 and the kernel looks it up unmasked -> "No snd_msg registered".
       The earlier stop-on-first-success loop never tried the full form. Register every candidate. */
    unsigned int candidates[2] = { 0x747, 0x92840747 };
    int armed = 0;
    for (unsigned int i = 0; i < 2; ++i) {
        void *handle = 0;
        int rc = real_reg_async(candidates[i], &handle, (void *)pipeline_endpoint_callback, 0);
        char text[160];
        snprintf(text, sizeof text, "id=%#x rc=%d handle=%p", candidates[i], rc, handle);
        record("PIPELINE_ARM ", text);
        if (!rc) { ++armed; if (!pipeline_handle) pipeline_handle = handle ? handle : (void *)1; }
    }
    if (!armed) record("PIPELINE_ARM_FAILED ", "both id forms refused");
}
/* The high-bit public-handler class is unreachable from userspace, so answer the request in the
   caller's own process: reply to the source id the request itself carries. send_and_wait_cmp_i
   blocks on exactly that id (osal_rcv_msg_tmo([x29,#112])), so a message addressed there is
   accepted by the ordinary kernel cb table and wakes the caller. One reply per request; the body is
   an echo, which is a VIRTUAL reply, not measured hardware behaviour. */
static unsigned int pipeline_virt_requests;
static int pipeline_virtual_serve(unsigned int id, void *message) {
    if (!getenv("MENU_PIPELINE_VIRT")) return 0;
    /* MEASURED REGRESSION (previous run): matching every high-bit destination also stole the three
       no-wait 0x90030001 settings messages, which the real CP release service serves - the boot went
       backwards (SEQ_FINISH empty, BOOT_POST_EE 0) even though the pipeline replies themselves worked.
       Restrict to the imaging-pipeline id class only. */
    if (!message || (id & 0xffff0000U) != 0x92840000U) return 0;
    if (!real_get_source || !real_allocate_msg || !real_send_msg || !real_set_source) return 0;
    unsigned int source = real_get_source(message);
    unsigned int size = real_msg_size ? real_msg_size(message) : 0;
    const unsigned int *words = (const unsigned int *)message;
    if (pipeline_virt_requests++ < 12) {
        char text[224];
        snprintf(text, sizeof text, "n=%u tid=%ld dest=%#x src=%#x bytes=%u w=%08x,%08x,%08x,%08x",
                 pipeline_virt_requests, syscall(178), id, source, size,
                 size >= 4 ? words[0] : 0, size >= 8 ? words[1] : 0,
                 size >= 12 ? words[2] : 0, size >= 16 ? words[3] : 0);
        record("PIPELINE_VREQ ", text);
    }
    if (!source) { record("PIPELINE_VFAIL ", "request carries no source id"); return 1; }
    /* MEASURED HEADER (from the firmware's own senders, not guessed): u16 category at +0,
       u16 command at +2, u16 total length INCLUDING the header at +4, u16 unknown at +6 (0x8001
       in every captured request), parameters from +8.  The echo reply was wrong in four separate
       ways and each one is visible in the previous run's log: the command stayed 0x0118 so the
       completion branch for 0x1118 never ran (console.log:1575 unknown-msg); the parameter bytes
       were handed back as a RESULT (console.log:1595 and :1649 report exactly the request's +8
       word, 0x0e000e01 and 0x00010107); a 10-byte request was copied into 12 bytes because the
       caller's memcpy at 0x34e5798 uses w24 unconditionally; and the no-wait senders were answered
       although they free their source right after sending (console.log:1615/:1655 queue M=1).
       So reply only to the synchronous setters, with their real reply command and length. */
    const unsigned char *req = message;
    unsigned int cmd = (size >= 4) ? (unsigned int)req[2] | ((unsigned int)req[3] << 8) : 0;
    unsigned int reply_size;
    switch (cmd) {
        case 0x0118: reply_size = 12; break;   /* vdf_set_panel_out      -> async completion 0x1118 */
        case 0x011a: reply_size = 12; break;   /* disp brightness        -> sync copy of 12 bytes   */
        case 0x013d: reply_size = 12; break;   /* brightness slope       -> sync copy of 12 bytes   */
        case 0x014c: reply_size = 12; break;   /* yuv layout             -> sync copy of 12 bytes   */
        default:
            if (pipeline_virt_requests <= 12) {
                char text[128];
                snprintf(text, sizeof text, "n=%u cmd=%#x bytes=%u -> no reply (no-wait or unproven)",
                         pipeline_virt_requests, cmd, size);
                record("PIPELINE_VDROP ", text);
            }
            return 1;
    }
    void *reply = 0;
    if (real_allocate_msg(source, &reply, reply_size, 1) || !reply) {
        record("PIPELINE_VFAIL ", "reply allocation refused");
        return 1;
    }
    {   unsigned char *dst = reply;
        for (unsigned int i = 0; i < reply_size; ++i) dst[i] = 0;
        dst[0] = req[0]; dst[1] = req[1];                       /* same category as the request */
        unsigned int answer = cmd | 0x1000U;                    /* proven only for 0x0118 -> 0x1118 */
        dst[2] = answer & 0xff; dst[3] = (answer >> 8) & 0xff;
        dst[4] = reply_size & 0xff; dst[5] = (reply_size >> 8) & 0xff;
        dst[6] = 1; dst[7] = 0;                                 /* unproven: +6 field, every request had 0x8001 */
        /* dst[8..11] stays 0 = success; every proven consumer reads its result as a u32 at +8. */
    }
    /* MEASURED: DataflowInfraReceiver::ReceiveASync (dataflowInfraFramework 0x33c9c..) accepts a
       message only when osal_get_msg_src(reply) equals one of five sender ids:
       0x00c00695, 0x80c2019f, 0x0061003c, 0x00c20219, 0x01590438. Anything else makes it return 2
       without filling the caller's message, so run_i keeps waiting even though the reply was
       delivered. The echo previously used set_source(id) = 0x92840747, which is not in that set. */
    unsigned int reply_src = 0x80c2019fU;
    if (getenv("MENU_PIPELINE_SRC")) reply_src = (unsigned int)strtoul(getenv("MENU_PIPELINE_SRC"), 0, 16);
    real_set_source(reply, reply_src);
    if (real_send_msg(source, reply)) {
        if (real_free_msg) real_free_msg(source, reply);
        record("PIPELINE_VFAIL ", "reply delivery refused");
        return 1;
    }
    {   char text[128];
        snprintf(text, sizeof text, "n=%u -> %#x cmd=%#x bytes=%u (virtual, +8=0)", pipeline_virt_requests, source, cmd | 0x1000U, reply_size);
        record("PIPELINE_VREPLY ", text);
    }
    return 1;
}
static void start_avbbc_module(void) {
    void *handle = real_dlopen("libInfraAvbbc.so", 1 | 0x100 /* RTLD_LAZY | RTLD_GLOBAL */);
    char text[256];
    if (!handle) {
        typedef const char *(*dlerror_type)(void);
        dlerror_type get_error = (dlerror_type)real_dlsym((void *)-1, "dlerror");
        const char *reason = get_error ? get_error() : 0;
        snprintf(text, sizeof text, "dlopen failed: %s", reason && *reason ? reason : "(no dlerror)");
        record("AVBBC ", text);
        return;
    }
    typedef void (*init_type)(void);
    init_type avbbc_init = (init_type)real_dlsym(handle, "InfraAvbbc_Init");
    if (!avbbc_init) { record("AVBBC ", "lib loaded but InfraAvbbc_Init missing"); return; }
    record("AVBBC ", "calling InfraAvbbc_Init (firmware's own module entry)");
    avbbc_init();
    record("AVBBC ", "InfraAvbbc_Init returned");
}
static unsigned int honest_hook_state;   /* 0 = not yet, 1 = armed, 2 = permanent failure */
static unsigned int honest_appfw_armed, honest_dataflow_armed;
/* MEASURED REASON FOR THE appFw SLOT: the first attempt only redirected
   dataflowInfraFramework's own GOT slot and the six "Skip snd to 0x747" still appeared with zero
   HONEST_ROUTE records. appFw resolves osal_snd_msg through *its own* GOT slot at VA 0x5bc1d70,
   which is otherwise patched only when MENU_ASYNC_SEND is on - so in a run without that switch the
   honest check never executed. Both senders are redirected here so the allow-list works no matter
   which library issues the call. */
static void install_honest_route_hook(void) {
    /* MEASURED BUG: this gate tested MENU_HONEST_ROUTING only, so a run with just
       MENU_PIPELINE_VIRT=1 left both GOT slots unarmed - zero PIPELINE_VREQ records and all six
       "Skip snd to 0x747" still printed by the kernel. The virtual endpoint needs the same hook. */
    if (honest_hook_state == 2) return;
    if (!getenv("MENU_HONEST_ROUTING") && !getenv("MENU_PIPELINE_VIRT")) return;
    char text[176];
    if (!honest_appfw_armed && observe_appfw_base) {
        unsigned long slot_va = observe_appfw_base + 0x5bc1d70UL;
        if (mprotect((void *)(slot_va & ~0xfffUL), 4096, 3) == 0) {
            *(unsigned long *)slot_va = (unsigned long)honest_snd_dispatch;
            honest_appfw_armed = 1;
            snprintf(text, sizeof text, "appFw osal_snd_msg GOT slot=0x%lx", slot_va);
            record("HONEST_HOOK ", text);
        }
    }
    if (!honest_dataflow_armed) {
        unsigned long base = find_library_base("dataflowInfraFramework.so");
        if (base) {
            unsigned long slot_va = base + 0x5a1a0UL;
            if (mprotect((void *)(slot_va & ~0xfffUL), 4096, 3) == 0) {
                *(unsigned long *)slot_va = (unsigned long)honest_snd_dispatch;
                honest_dataflow_armed = 1;
                snprintf(text, sizeof text, "dataflowInfraFramework osal_snd_msg GOT base=0x%lx slot=0x%lx",
                         base, slot_va);
                record("HONEST_HOOK ", text);
            }
        }
    }
    if (honest_appfw_armed && honest_dataflow_armed) honest_hook_state = 1;
}
/* BusPower is a loadable module that IMDB would dlopen and start with BusPower_Init. In this
   emulated camera nothing starts it, so the 16-byte sync request appFw sends to its queue
   (cate 0x6107 / msgid 0x1000, raw id 0x12282f6) has no receiver: osal returns -1020 and
   sequence_boot::run_i hits its source-level `assert at` on sequence/sequence_boot.cpp:1436,
   which keeps the UI promise the shooting screen waits on from ever being fulfilled.
   Starting the module the way the firmware does is the honest fix: the replies then come from
   BusPower::preProcessCateBusPower itself, not from a stub we invent.
   libBusPower.so imports no device path of its own (its string table has no /dev entry); it only
   needs its own worker thread, which BusPower_Init creates. */
static void install_sync_call_probe(unsigned long);
static void install_issue4_sequence_probe(unsigned long);
static void log_option_install_ready(const char *);
static void install_osd_observers(void *);
static void install_frame_observers(unsigned long);
static unsigned long (*real_notify_draw)(void *), (*real_draw_framebuffer)(void *);
/* Use the kernel's base-0 numbers; unsupported memparse suffixes fail closed. */
static int dmm_lut_number(const char **cursor, const char *end, unsigned long long *value) {
    const char *p = *cursor;
    if (p == end || *p < '0' || *p > '9') return 0;
    char *next;
    *__errno_location() = 0;
    unsigned long number = strtoul(p, &next, 0);
    if (*__errno_location() || next == p || next > end) return 0;
    *value = number;
    *cursor = next;
    return 1;
}
/* Only one exact reservation may own the LUT backing; reject overlapping aliases. */
static int dmm_lut_reserved(const char *arguments) {
    unsigned int owners = 0;
    const char *p = arguments;
    while (*p) {
        while (*p == ' ' || *p == '\t' || *p == '\n') ++p;
        const char *end = p;
        while (*end && *end != ' ' && *end != '\t' && *end != '\n') ++end;
        size_t length = end - p;
        int owns = (length == sizeof DMM_LUT_RESERVATION - 1 && !memcmp(p, DMM_LUT_RESERVATION, length)) ||
                   (length == sizeof DMM_LUT_COMBINED_RESERVATION - 1 && !memcmp(p, DMM_LUT_COMBINED_RESERVATION, length));
        if (owns) ++owners;
        else if (length >= 7 && !memcmp(p, "memrsv=", 7)) {
            unsigned long long bytes = 0, address = 0;
            const char *number = p + 7;
            if (!dmm_lut_number(&number, end, &bytes) || number == end || *number++ != '@' ||
                !dmm_lut_number(&number, end, &address) || !bytes || bytes > ~0ULL - address) return 0;
            if (number != end && (end - number != 3 ||
                (memcmp(number, ":uc", 3) && memcmp(number, ":ex", 3)))) return 0;
            if (address < DMM_LUT_PHYSICAL + DMM_LUT_MAP_SIZE &&
                address + bytes > DMM_LUT_PHYSICAL) return 0;
        }
        p = end;
    }
    return owners == 1;
}
static int headless_osd_enabled;
static void start_headless_osd(void);
static int headless_panel_outputs_readback(unsigned int *, unsigned int *);
static void install_sync_direct_probe(unsigned long);
static void install_async_send_probe(unsigned long);
int observe_gpe_fill(int, int, unsigned int *, const void *)
    __asm__("_ZN5mpgpe13GpermFillRectENS_3GpeENS_7IntCoreEPjRKNS_13FillRectParamE");
int observe_gpe_blit(int, int, unsigned int *, const void *)
    __asm__("_ZN5mpgpe12GpermBitBlitENS_3GpeENS_7IntCoreEPjRKNS_12BitBlitParamE");

/* Resolve on the initial thread, before dlopen constructors create IPC threads.
 * Repeated dlsym from those threads could block on the constructor's loader lock.
 */
#ifndef MENU_OBSERVE_TRANSPORT_SELFTEST
__attribute__((constructor))
#endif
static void initialize(void) {
    real_dlsym = dlvsym((void *)-1, "dlsym", "GLIBC_2.17");
    file_media_flush_pending_fn=real_dlsym(0,"file_media_flush_pending");
    file_media_flush_cancel_retry_fn=real_dlsym(0,"file_media_flush_cancel_retry");
    real_dlopen = real_dlsym((void *)-1, "dlopen");
    /* Both load firmware libraries that only exist inside the guest rootfs, so they must never run
       in the host self-test build (check-menu-observe): there they have no library to open. */
    if (!getenv("MENU_OBSERVE_SELFTEST")) {
        honest_routing_init();
    /* AP crypto dependencies are loaded at the actual appFw request below. */
    }
    real_attr_policy = real_dlsym((void *)-1, "pthread_attr_setschedpolicy");
    real_attr_param = real_dlsym((void *)-1, "pthread_attr_setschedparam");
    real_thread_param = real_dlsym((void *)-1, "pthread_setschedparam");
    real_scheduler = real_dlsym((void *)-1, "sched_setscheduler");
    real_dynamic_id = real_dlsym((void *)-1, "osal_dynamic_id");
    real_reg_sync = real_dlsym((void *)-1, "osal_reg_sync_msg_queue_cb");
    real_reg_async = real_dlsym((void *)-1, "osal_reg_msg_queue_cb");
    real_unreg_async = real_dlsym((void *)-1,"osal_unreg_msg_queue_cb");
    const char *rm_mode=getenv("MENU_RM_FILE");
    rm_file_enabled=rm_mode && rm_mode[0]=='1' && !rm_mode[1];
    ensure_real_send_msg();
    real_send_sync = real_dlsym((void *)-1, "osal_snd_sync_msg");
    real_send_sync_direct = real_dlsym((void *)-1, "osal_snd_sync_direct");
    real_stat_msgq = real_dlsym((void *)-1,"osal_stat_msgq");
    real_media_open = real_dlsym((void *)-1,"mcmn_drv_open");
    native_real_allocate_msg = real_dlsym((void *)-1, "osal_valloc_msg_wait");
    real_allocate_msg = native_real_allocate_msg ? native_tracked_allocate_msg : 0;
    real_free_msg = real_dlsym((void *)-1, "osal_free_msg");
    real_get_source = real_dlsym((void *)-1, "osal_get_msg_src");
    real_set_source = real_dlsym((void *)-1, "osal_set_msg_src");
    real_msg_size = real_dlsym((void *)-1, "osal_msg_size");
    real_rcv_msg_tmo = real_dlsym((void *)-1, "osal_rcv_msg_tmo");
    real_u_rcv_msg_tmo = real_dlsym((void *)-1, "u_osal_rcv_msg_tmo");
    vcmos_resolve();
    real_dladdr = real_dlsym((void *)-1, "dladdr");
    capid_enabled = getenv("QEMU_CAPID_SERVICE") && !getenv("MENU_OBSERVE_SELFTEST");
    (void)0;
    sa_address_enabled = getenv("QEMU_SA_ADDRESS_SERVICE") && !getenv("MENU_OBSERVE_SELFTEST");
    hdmi_format_enabled = getenv("QEMU_HDMI_FORMAT_SERVICE") && !getenv("MENU_OBSERVE_SELFTEST");
    hdmi_photo_enabled = getenv("QEMU_HDMI_PHOTO_SERVICE") && !getenv("MENU_OBSERVE_SELFTEST");
    display_info_enabled = getenv("QEMU_DISPLAY_INFO_SERVICE") && !getenv("MENU_OBSERVE_SELFTEST");
    subscription_enabled = getenv("QEMU_SUBSCRIPTION_SERVICE") && !getenv("MENU_OBSERVE_SELFTEST");
    sequence_event_enabled = getenv("MENU_SEQ_EVENT") && !getenv("MENU_OBSERVE_SELFTEST");
    bb_ready_inject_enabled = getenv("MENU_BB_READY_INJECT") && !getenv("MENU_OBSERVE_SELFTEST");
    if (display_info_enabled && !getenv("MENU_OBSERVE_SELFTEST")) {
        const char *size = getenv("QEMU_DISPLAY_SIZE");
        const char *aspect = getenv("QEMU_DISPLAY_ASPECT");
        unsigned int panel_width = 0, panel_height = 0, evf_width = 0, evf_height = 0, panel_aspect = 0, evf_aspect = 0;
        if (size && sscanf(size, "%ux%u,%ux%u", &panel_width, &panel_height, &evf_width, &evf_height) == 4 &&
            panel_width && panel_height && evf_width && evf_height && panel_width < 8192 && evf_width < 8192) {
            virtual_display.panel_width = panel_width;
            virtual_display.panel_height = panel_height;
            virtual_display.evf_width = evf_width;
            virtual_display.evf_height = evf_height;
        }
        if (aspect && sscanf(aspect, "%u,%u", &panel_aspect, &evf_aspect) == 2 &&
            panel_aspect <= 3 && evf_aspect <= 3) {
            virtual_display.panel_aspect = panel_aspect;
            virtual_display.evf_aspect = evf_aspect;
        }
        char text[120];
        snprintf(text, sizeof text, "reported panel=%ux%u aspect=%u evf=%ux%u aspect=%u",
                 virtual_display.panel_width, virtual_display.panel_height, virtual_display.panel_aspect,
                 virtual_display.evf_width, virtual_display.evf_height, virtual_display.evf_aspect);
        record("DISPLAY_INFO_GEOMETRY ", text);
    }
    dmm_enabled = getenv("QEMU_DMM_SERVICE") && !getenv("MENU_OBSERVE_SELFTEST");
    const char *vef_profile=getenv("MENU_VEF_PATH");
    vef_path_enabled=vef_profile && same_name(vef_profile,"virtual-nomem-v1");
    if(vef_path_enabled) {
        int resource_owner=full_vef_resources_owner_init(),path_owner=full_vef_path_owner_init();
        if(resource_owner || path_owner)
            record("FULL_VEF_RESOURCES_FAULT ","process-owner-inherited; resource entry will refuse before locks");
    }
    const char *adf_profile=getenv("MENU_ADF_PROC_PATH");
    adf_proc_enabled=vef_path_enabled && adf_profile && same_name(adf_profile,"virtual-source7-idle-v1");
    if(adf_proc_enabled && full_adf_proc_owner_init())
        record("FULL_ADF_PROC_FAULT ","process-owner-inherited; resource entry will refuse before locks");
    const char *input_profile=getenv("MENU_ADF_SET_INPUT");
    adf_set_input_enabled=adf_proc_enabled && input_profile && same_name(input_profile,"virtual-input-s0-v1");
    if(adf_set_input_enabled && full_adf_set_input_owner_init())
        record("FULL_ADF_SET_INPUT_FAULT ","process-owner-inherited; resource entry will refuse before locks");
    const char *output_profile=getenv("MENU_ADF_SET_OUTPUT");
    full_adf_set_output_enabled=adf_set_input_enabled && output_profile &&
        same_name(output_profile,"virtual-output-nochange-v1") &&
        !getenv("MENU_OBSERVE_SELFTEST");
    const char *const output_prerequisites[][2]={
        {"MENU_BACKUP_SYNC","virtual-primary-v1"},{"MENU_CP_BACKGROUND","virtual-mode3-cold-v1"},
        {"MENU_UDATE_DISTRIBUTION","virtual-roundtrip-v1"},{"MENU_TOUCH_PANEL","virtual-config-v1"},
        {"MENU_TCIN_DETECT","virtual-inactive-v1"},{"MENU_DFS_SELECTOR","virtual-selector-v1"},
        {"MENU_AUDIO_BOOT_CONFIG","1"},{"MENU_PIN_REGISTRY","1"},
        {"MENU_PIN_CONTROL_MEMORY","1"},{"MENU_PIN_CONNECTION","cold"}};
    const char *output_missing=full_adf_set_output_enabled?"none":"input-profile-or-selftest";
    for(unsigned int i=0;full_adf_set_output_enabled && i<sizeof output_prerequisites/sizeof *output_prerequisites;i++) {
        if(!same_name(getenv(output_prerequisites[i][0]),output_prerequisites[i][1])) {
            full_adf_set_output_enabled=0;output_missing=output_prerequisites[i][0];
        }
    }
    if(full_adf_set_output_enabled && full_adf_set_output_owner_init()) {
        full_adf_set_output_enabled=0;output_missing="owner-init";
        record("FULL_ADF_SET_OUTPUT_FAULT ","process-owner-inherited; output profile refused before locks");
    }
    if(output_profile) {
        char text[260];snprintf(text,sizeof text,"requested=%s enabled=%u first_missing=%s pid=%d before_fork=1 ap_consumed=0 capture_verified=0",
            output_profile,(unsigned int)full_adf_set_output_enabled,output_missing,getpid());
        record("FULL_ADF_SET_OUTPUT_PROFILE ",text);
    }
    const char *bb_profile=getenv("MENU_BB_SET_MODE");
    full_bb_set_mode_enabled=full_adf_set_output_enabled && bb_profile &&
        same_name(bb_profile,FULL_BB_SET_MODE_PROFILE) && !getenv("MENU_OBSERVE_SELFTEST");
    const char *bb_missing=full_bb_set_mode_enabled?"none":"output-profile-or-selftest";
    if(full_bb_set_mode_enabled && full_bb_set_mode_owner_init()) {
        full_bb_set_mode_enabled=0;bb_missing="owner-init";
    }
    if(full_bb_set_mode_enabled) {
        struct full_bb_set_mode_snapshot bb_initial={0};full_bb_set_mode_snapshot(&bb_initial);
        char text[340];snprintf(text,sizeof text,
            "pid=%d owner_pid=%d initialized=%u state_word=%u state_epoch=%u prefix_messages=%u config_initialized=%u source_initialization_count=1 before_any_BB_input=1 original_cp_executed=0 live_CP_RAM_read=0 capture_verified=0",
            getpid(),bb_initial.owner_pid,bb_initial.initialized,bb_initial.state_word,bb_initial.state_epoch,
            bb_initial.prefix_messages,bb_initial.config_initialized);
        record("FULL_BB_SET_MODE_OWNER_INIT ",text);
    }
    if(bb_profile) {
        char text[280];snprintf(text,sizeof text,"requested=%s enabled=%u first_missing=%s pid=%d before_fork=1 source_state_policy=public_CP_data_initializer1 not_live_CP_RAM_read=1 capture_verified=0",
            bb_profile,(unsigned int)full_bb_set_mode_enabled,bb_missing,getpid());
        record("FULL_BB_SET_MODE_PROFILE ",text);
    }
    const char *imaging_connect_profile=getenv("MENU_IMAGING_CONNECT");
    imaging_pin_connection_enabled=full_bb_set_mode_enabled && imaging_connect_profile &&
        same_name(imaging_connect_profile,FULL_IMAGING_PIN_CONNECTION_PROFILE);
    const char *imaging_missing=imaging_pin_connection_enabled?"none":"BB-profile-or-profile-value";
    if(imaging_pin_connection_enabled && full_imaging_pin_connection_owner_init()) {
        imaging_pin_connection_enabled=0;imaging_missing="owner-init";
    }
    if(imaging_connect_profile) {
        struct full_imaging_pin_connection_snapshot initial={0};full_imaging_pin_connection_snapshot(&initial);
        char text[400];snprintf(text,sizeof text,
            "requested=%s enabled=%u first_missing=%s pid=%d owner_pid=%d initialized=%u cache=%u,%u,%u,%u,%u before_any_input=1 connection_verified=0 capture_verified=0",
            imaging_connect_profile,(unsigned int)imaging_pin_connection_enabled,imaging_missing,getpid(),initial.owner_pid,initial.initialized,
            initial.format.cache[0],initial.format.cache[1],initial.format.cache[2],initial.format.cache[3],initial.format.cache[4]);
        record("FULL_IMAGING_PIN_CONNECT_PROFILE ",text);
    }
    const char *imaging_control_profile=getenv("MENU_IMAGING_CONTROL_CONNECT");
    imaging_control_connection_enabled=imaging_pin_connection_enabled && imaging_control_profile &&
        same_name(imaging_control_profile,FULL_IMAGING_CONTROL_CONNECTION_PROFILE);
    const char *control_missing=imaging_control_connection_enabled?"none":"first-edge-profile-or-profile-value";
    if(imaging_control_connection_enabled && full_imaging_control_connection_owner_init()) {
        imaging_control_connection_enabled=0;control_missing="owner-init";
    }
    if(imaging_control_profile) {
        struct full_imaging_control_connection_snapshot initial={0};full_imaging_control_connection_snapshot(&initial);
        char text[360];snprintf(text,sizeof text,
            "requested=%s enabled=%u first_missing=%s pid=%d owner_pid=%d initialized=%u marker_known=%u before_any_input=1 connection_verified=0 capture_verified=0",
            imaging_control_profile,(unsigned int)imaging_control_connection_enabled,control_missing,getpid(),initial.owner_pid,initial.initialized,initial.peer_marker_known);
        record("FULL_IMAGING_CONTROL_CONNECT_PROFILE ",text);
    }
    const char *imaging_adf_profile=getenv("MENU_IMAGING_ADF_CONNECT");
    imaging_adf_connection_enabled=imaging_control_connection_enabled && imaging_adf_profile &&
        same_name(imaging_adf_profile,FULL_IMAGING_ADF_CONNECTION_PROFILE);
    const char *adf_connection_missing=imaging_adf_connection_enabled?"none":"control-edge-profile-or-profile-value";
    if(imaging_adf_connection_enabled && full_imaging_adf_connection_owner_init()) {
        imaging_adf_connection_enabled=0;adf_connection_missing="owner-init";
    }
    if(imaging_adf_profile) {
        struct full_imaging_adf_connection_snapshot initial={0};full_imaging_adf_connection_snapshot(&initial);
        char text[360];snprintf(text,sizeof text,
            "requested=%s enabled=%u first_missing=%s pid=%d owner_pid=%d initialized=%u no_format_checked=%u before_any_input=1 connection_verified=0 capture_verified=0",
            imaging_adf_profile,(unsigned int)imaging_adf_connection_enabled,adf_connection_missing,getpid(),initial.owner_pid,initial.initialized,initial.no_format_checked);
        record("FULL_IMAGING_ADF_CONNECT_PROFILE ",text);
    }
    const char *infrabb_vef_profile=getenv("MENU_INFRABB_VEF_CONNECT");
    infrabb_vef_connection_enabled=imaging_adf_connection_enabled && infrabb_vef_profile &&
        same_name(infrabb_vef_profile,FULL_INFRABB_VEF_CONNECTION_PROFILE);
    const char *infrabb_vef_missing=infrabb_vef_connection_enabled?"none":"ADF-edge-profile-or-profile-value";
    if(infrabb_vef_connection_enabled && full_infrabb_vef_connection_owner_init()) {
        infrabb_vef_connection_enabled=0;infrabb_vef_missing="owner-init";
    }
    if(infrabb_vef_profile) {
        struct full_infrabb_vef_connection_snapshot initial={0};full_infrabb_vef_connection_snapshot(&initial);
        char text[360];snprintf(text,sizeof text,
            "requested=%s enabled=%u first_missing=%s pid=%d owner_pid=%d initialized=%u unadmitted_count=%u before_any_input=1 connection_verified=0 capture_verified=0",
            infrabb_vef_profile,(unsigned int)infrabb_vef_connection_enabled,infrabb_vef_missing,getpid(),initial.owner_pid,initial.initialized,initial.unadmitted_count);
        record("FULL_INFRABB_VEF_CONNECT_PROFILE ",text);
    }
    const char *infrabb_vef_control_profile=getenv("MENU_INFRABB_VEF_CONTROL_CONNECT");
    infrabb_vef_control_connection_enabled=infrabb_vef_connection_enabled && infrabb_vef_control_profile &&
        same_name(infrabb_vef_control_profile,FULL_INFRABB_VEF_CONTROL_CONNECTION_PROFILE);
    const char *infrabb_vef_control_missing=infrabb_vef_control_connection_enabled?"none":"VEF-data-edge-profile-or-profile-value";
    if(infrabb_vef_control_connection_enabled && full_infrabb_vef_control_connection_owner_init()) {
        infrabb_vef_control_connection_enabled=0;infrabb_vef_control_missing="owner-init";
    }
    if(infrabb_vef_control_profile) {
        struct full_infrabb_vef_control_connection_snapshot initial={0};full_infrabb_vef_control_connection_snapshot(&initial);
        char text[400];snprintf(text,sizeof text,
            "requested=%s enabled=%u first_missing=%s pid=%d owner_pid=%d initialized=%u unadmitted_count=%u before_any_input=1 connection_verified=0 capture_verified=0",
            infrabb_vef_control_profile,(unsigned int)infrabb_vef_control_connection_enabled,infrabb_vef_control_missing,getpid(),initial.owner_pid,initial.initialized,initial.unadmitted_count);
        record("FULL_INFRABB_VEF_CONTROL_CONNECT_PROFILE ",text);
    }
    const char *vef_pinmem_input_profile=getenv("MENU_VEF_PINMEM_INPUT_CONNECT");
    vef_pinmem_input_connection_enabled=infrabb_vef_control_connection_enabled && vef_pinmem_input_profile &&
        same_name(vef_pinmem_input_profile,FULL_VEF_PINMEM_INPUT_CONNECTION_PROFILE);
    const char *vef_pinmem_input_missing=vef_pinmem_input_connection_enabled?"none":"VEF-control-edge-profile-or-profile-value";
    if(vef_pinmem_input_connection_enabled && full_vef_pinmem_input_connection_owner_init()) {
        vef_pinmem_input_connection_enabled=0;vef_pinmem_input_missing="owner-init";
    }
    if(vef_pinmem_input_profile) {
        struct full_vef_pinmem_input_connection_snapshot initial={0};full_vef_pinmem_input_connection_snapshot(&initial);
        char text[420];snprintf(text,sizeof text,
            "requested=%s enabled=%u first_missing=%s pid=%d owner_pid=%d initialized=%u unadmitted_count=%u record_bound=%u before_any_input=1 connection_verified=0 capture_verified=0",
            vef_pinmem_input_profile,(unsigned int)vef_pinmem_input_connection_enabled,vef_pinmem_input_missing,getpid(),initial.owner_pid,initial.initialized,initial.unadmitted_count,initial.record_bound);
        record("FULL_VEF_PINMEM_INPUT_CONNECT_PROFILE ",text);
    }
    const char *vef_pinmem_control_profile=getenv("MENU_VEF_PINMEM_CONTROL_CONNECT");
    vef_pinmem_control_connection_enabled=vef_pinmem_input_connection_enabled && vef_pinmem_control_profile &&
        same_name(vef_pinmem_control_profile,FULL_VEF_PINMEM_CONTROL_CONNECTION_PROFILE);
    const char *vef_pinmem_control_missing=vef_pinmem_control_connection_enabled?"none":"sixth-edge-profile-or-profile-value";
    if(vef_pinmem_control_connection_enabled && full_vef_pinmem_control_connection_owner_init()) {
        vef_pinmem_control_connection_enabled=0;vef_pinmem_control_missing="owner-init";
    }
    if(vef_pinmem_control_profile) {
        struct full_vef_pinmem_control_connection_snapshot initial={0};full_vef_pinmem_control_connection_snapshot(&initial);
        char text[420];snprintf(text,sizeof text,
            "requested=%s enabled=%u first_missing=%s pid=%d owner_pid=%d initialized=%u before_any_input=1 connection_verified=0 capture_verified=0",
            vef_pinmem_control_profile,(unsigned int)vef_pinmem_control_connection_enabled,vef_pinmem_control_missing,getpid(),initial.owner_pid,initial.initialized);
        record("FULL_VEF_PINMEM_CONTROL_CONNECT_PROFILE ",text);
    }
    const char *pinmem_peer_profile=getenv("MENU_PINMEM_PEER_CONNECT");
    pinmem_peer_connections_enabled=vef_pinmem_control_connection_enabled && pinmem_peer_profile &&
        same_name(pinmem_peer_profile,FULL_PINMEM_PEER_CONNECTIONS_PROFILE);
    const char *pinmem_peer_missing=pinmem_peer_connections_enabled?"none":"seventh-edge-profile-or-profile-value";
    if(pinmem_peer_connections_enabled && (full_scalar_connection_owner_init() ||
            full_adf_connection_owner_init() || full_pinmem_drawinfo_connection_owner_init())) {
        pinmem_peer_connections_enabled=0;pinmem_peer_missing="owner-init";
    }
    if(pinmem_peer_profile) {
        struct scalar_connection_snapshot scalar={0},adf={0},drawinfo={0};
        full_scalar_connection_snapshot(&scalar);full_adf_connection_snapshot(&adf);full_pinmem_drawinfo_connection_snapshot(&drawinfo);
        char text[500];snprintf(text,sizeof text,
            "requested=%s enabled=%u first_missing=%s pid=%d owner_pids=%d,%d,%d initialized=%u,%u,%u before_any_input=1 connections_verified=0 capture_verified=0",
            pinmem_peer_profile,(unsigned int)pinmem_peer_connections_enabled,pinmem_peer_missing,getpid(),
            scalar.owner_pid,adf.owner_pid,drawinfo.owner_pid,scalar.initialized,adf.initialized,drawinfo.initialized);
        record("FULL_PINMEM_PEER_CONNECT_PROFILE ",text);
    }
    const char *pinmem_hdmi_video_profile=getenv("MENU_PINMEM_HDMI_VIDEO_CONNECT");
    pinmem_hdmi_video_connection_enabled=pinmem_peer_connections_enabled && pinmem_hdmi_video_profile &&
        same_name(pinmem_hdmi_video_profile,FULL_PINMEM_HDMI_VIDEO_CONNECTION_PROFILE);
    const char *pinmem_hdmi_video_missing=pinmem_hdmi_video_connection_enabled?"none":"PinMem-peer-chain-profile-or-profile-value";
    if(pinmem_hdmi_video_connection_enabled && (full_hdmi_video_state_owner_init() ||
            full_pinmem_hdmi_video_connection_owner_init())) {
        pinmem_hdmi_video_connection_enabled=0;pinmem_hdmi_video_missing="owner-init";
    }
    if(pinmem_hdmi_video_profile) {
        struct full_pinmem_hdmi_video_connection_snapshot initial={0};
        struct full_hdmi_video_state_snapshot hdmi_initial={0};
        full_pinmem_hdmi_video_connection_snapshot(&initial);full_hdmi_video_state_snapshot(&hdmi_initial);
        char text[640];snprintf(text,sizeof text,
            "requested=%s enabled=%u first_missing=%s pid=%d owner_pid=%d initialized=%u hdmi_owner_pid=%d hdmi_initialized=%u hdmi_state=%u initializing=%u hdmi_history_known=%u source_gate_known=%u source_gate=%u source_history_known=%u before_any_input=1 original_cp_executed=0 hardware_verified=0 frames_verified=0 connection_verified=0 capture_verified=0",
            pinmem_hdmi_video_profile,(unsigned int)pinmem_hdmi_video_connection_enabled,pinmem_hdmi_video_missing,getpid(),
            initial.connection.owner_pid,initial.connection.initialized,hdmi_initial.owner_pid,hdmi_initial.initialized,
            hdmi_initial.state_id,hdmi_initial.current_initializing,hdmi_initial.history_known,
            initial.source_gate_known,initial.source_gate,initial.source_history_known);
        record("FULL_PINMEM_HDMI_VIDEO_CONNECT_PROFILE ",text);
    }
    const char *pinmem_osd_profile=getenv("MENU_PINMEM_OSD_CONNECT");
    pinmem_osd_connection_enabled=pinmem_peer_connections_enabled && pinmem_osd_profile &&
        same_name(pinmem_osd_profile,FULL_PINMEM_OSD_CONNECTION_PROFILE);
    const char *pinmem_osd_missing=pinmem_osd_connection_enabled?"none":"PinMem-peer-chain-profile-or-profile-value";
    if(pinmem_osd_connection_enabled && full_pinmem_osd_connection_owner_init()) {
        pinmem_osd_connection_enabled=0;pinmem_osd_missing="owner-init";
    }
    if(pinmem_osd_profile) {
        struct full_pinmem_osd_connection_snapshot initial={0};full_pinmem_osd_connection_snapshot(&initial);
        char text[460];snprintf(text,sizeof text,
            "requested=%s enabled=%u first_missing=%s pid=%d owner_pid=%d initialized=%u before_any_input=1 original_cp_executed=0 hardware_verified=0 metadata_ready=0 gpe_ready=0 frames_verified=0 connection_verified=0 capture_verified=0",
            pinmem_osd_profile,(unsigned int)pinmem_osd_connection_enabled,pinmem_osd_missing,getpid(),initial.owner_pid,initial.initialized);
        record("FULL_PINMEM_OSD_CONNECT_PROFILE ",text);
    }
    const char *adf_hdmi_audio_profile=getenv("MENU_ADF_HDMI_AUDIO_CONNECT");
    adf_hdmi_audio_connection_enabled=pinmem_peer_connections_enabled && adf_hdmi_audio_profile &&
        same_name(adf_hdmi_audio_profile,FULL_ADF_HDMI_AUDIO_CONNECTION_PROFILE);
    const char *adf_hdmi_audio_missing=adf_hdmi_audio_connection_enabled?"none":"PinMem-peer-chain-profile-or-profile-value";
    if(adf_hdmi_audio_connection_enabled && full_adf_hdmi_audio_connection_owner_init()) {
        adf_hdmi_audio_connection_enabled=0;adf_hdmi_audio_missing="owner-init";
    }
    if(adf_hdmi_audio_profile) {
        struct full_adf_hdmi_audio_connection_snapshot initial={0};full_adf_hdmi_audio_connection_snapshot(&initial);
        char text[420];snprintf(text,sizeof text,
            "requested=%s enabled=%u first_missing=%s pid=%d owner_pid=%d initialized=%u before_any_input=1 connection_verified=0 capture_verified=0",
            adf_hdmi_audio_profile,(unsigned int)adf_hdmi_audio_connection_enabled,adf_hdmi_audio_missing,getpid(),initial.owner_pid,initial.initialized);
        record("FULL_ADF_HDMI_AUDIO_CONNECT_PROFILE ",text);
    }
    if(pinmem_hdmi_video_connection_enabled) {
        real_backup_get_datasize=real_dlsym((void *)-1,"Backup_get_datasize");
        real_backup_nread=real_dlsym((void *)-1,"Backup_nread");
        int rc=real_backup_get_datasize && real_backup_nread?
            full_hdmi_video_state_bind_backup(hdmi_video_backup_read):-1021;
        if(!rc)rc=full_hdmi_video_state_bind_kernel_observer(full_hdmi_upm_receipt);
        if(rc)pinmem_hdmi_video_connection_enabled=0;
        char text[240];snprintf(text,sizeof text,
            "pid=%d size_api=%u bounded_read_api=%u bind_rc=%d enabled=%u before_any_input=1 reads=0 original_cp_executed=0 capture_verified=0",
            getpid(),(unsigned int)(real_backup_get_datasize!=0),(unsigned int)(real_backup_nread!=0),rc,
            (unsigned int)pinmem_hdmi_video_connection_enabled);
        record("FULL_HDMI_VIDEO_BACKUP_BIND ",text);
    }
    const char *cp302c_profile=getenv("MENU_CP302C_NO_TRANSITION");
    const char *cp302c_diagnostic_profile=getenv("MENU_CP302C_DIAGNOSTIC");
    int cp302c_strict_requested=cp302c_profile && *cp302c_profile;
    int cp302c_diagnostic_requested=cp302c_diagnostic_profile && *cp302c_diagnostic_profile;
    cp302c_diagnostic_enabled=!cp302c_strict_requested &&
        same_name(cp302c_diagnostic_profile,FULL_CP302C_DIAGNOSTIC_PROFILE);
    cp302c_no_transition_enabled=pinmem_hdmi_video_connection_enabled && pinmem_osd_connection_enabled &&
        adf_hdmi_audio_connection_enabled && same_name(getenv("MENU_CP_BACKGROUND"),"virtual-mode3-cold-v1") &&
        ((!cp302c_diagnostic_requested && same_name(cp302c_profile,FULL_CP302C_NO_TRANSITION_PROFILE)) ||
         cp302c_diagnostic_enabled);
    cp302c_diagnostic_enabled=cp302c_diagnostic_enabled && cp302c_no_transition_enabled;
    const char *cp302c_missing=cp302c_no_transition_enabled?"none":"all13-public-background-chain-or-profile";
    if(cp302c_no_transition_enabled && ((cp302c_diagnostic_enabled?
            native_cp302c_diagnostic_owner_init():native_cp302c_owner_init()) ||
            native_cp_background_bind_free_observer(observe_cp302c_3007_free))) {
        cp302c_no_transition_enabled=cp302c_diagnostic_enabled=0;cp302c_missing="owner-or-observer-init";
    }
    if(cp302c_profile || cp302c_diagnostic_profile) {
        struct native_cp302c_snapshot initial={0};native_cp302c_snapshot(&initial);
        char text[640];snprintf(text,sizeof text,
            "requested=%s enabled=%u first_missing=%s pid=%d owner_pid=%d initialized=%u history_valid=%u current_known=%u current=%u before_any_input=1 diagnostic_only=%u no_transition_only=%u normal_3041_supported=0 mode_transition_verified=0 module_completion_verified=0 original_cp_executed=0 capture_verified=0",
            cp302c_diagnostic_requested?cp302c_diagnostic_profile:(cp302c_profile?cp302c_profile:""),
            (unsigned int)cp302c_no_transition_enabled,cp302c_missing,getpid(),initial.owner_pid,
            initial.initialized,initial.history_valid,initial.current_known,initial.current,
            (unsigned int)cp302c_diagnostic_enabled,(unsigned int)(cp302c_no_transition_enabled && !cp302c_diagnostic_enabled));
        record(cp302c_diagnostic_requested?"NATIVE_CP302C_DIAGNOSTIC_PROFILE ":"NATIVE_CP302C_NOCONVERT_PROFILE ",text);
    }
    const char *cp_notification_profile=getenv("MENU_CP_NOTIFICATION_CONTROL");
    cp_notification_control_enabled=cp302c_diagnostic_enabled &&
        same_name(cp_notification_profile,FULL_CP_NOTIFICATION_MODE0_PROFILE);
    const char *cp_notification_missing=cp_notification_control_enabled?"none":"diagnostic-302c-chain-or-profile";
    if(cp_notification_control_enabled && (native_cp_notification_owner_init() ||
            cp_parameter_batch_init(&cp_parameter_batch_state,true) ||
            cp_output_policy_init(&cp_output_policy_state,true))) {
        cp_notification_control_enabled=0;cp_notification_missing="owner-init";
    }
    if(cp_notification_profile) {
        struct native_cp_notification_snapshot initial={0};native_cp_notification_snapshot(&initial);
        char text[440];snprintf(text,sizeof text,
            "requested=%s enabled=%u first_missing=%s pid=%d owner_pid=%d initialized=%u virtual_mode_policy=%u notification_mode=%u before_any_input=1 source_CP_RAM_read=0 native_verified=0 EE_verified=0 capture_verified=0",
            cp_notification_profile,(unsigned int)cp_notification_control_enabled,cp_notification_missing,getpid(),
            initial.owner_pid,initial.initialized,initial.virtual_mode_policy,initial.notification_mode);
        record("NATIVE_CP_NOTIFICATION_PROFILE ",text);
    }
    const char *capture_format_profile=getenv("MENU_CP_CAPTURE_FORMAT");
    int owned_state_requested=same_name(capture_format_profile,"virtual-cp-owned-state-v1");
    cp_capture_format_enabled=cp_notification_control_enabled &&
        (same_name(capture_format_profile,FULL_CP_CAPTURE_FORMAT_DIAGNOSTIC_PROFILE) ||
         same_name(capture_format_profile,FULL_CP_STARTUP_DIAGNOSTIC_PROFILE) ||
         same_name(capture_format_profile,FULL_CP_EE_DIAGNOSTIC_PROFILE) ||
         same_name(capture_format_profile,FULL_CP_MOVIE_FORMAT_DIAGNOSTIC_PROFILE) || owned_state_requested);
    const char *capture_format_missing=cp_capture_format_enabled?"none":"notification-predecessor-or-profile";
    if(cp_capture_format_enabled && native_cp_capture_format_diagnostic_owner_init()) {
        cp_capture_format_enabled=0;capture_format_missing="owner-init";
    }
    if(capture_format_profile) {
        struct native_cp_capture_format_diagnostic_snapshot initial={0};
        native_cp_capture_format_diagnostic_snapshot(&initial);
        char text[400];snprintf(text,sizeof text,
            "requested=%s enabled=%u first_missing=%s pid=%d owner_pid=%d initialized=%u diagnostic_only=%u no_publication=%u before_any_input=1 business_applied=0 source_dependency_closed=0 native_verified=0 EE_verified=0 capture_verified=0",
            capture_format_profile,(unsigned int)cp_capture_format_enabled,capture_format_missing,getpid(),
            initial.owner_pid,initial.initialized,initial.diagnostic_only,initial.no_publication);
        record("NATIVE_CP_CAPTURE_FORMAT_DIAGNOSTIC_PROFILE ",text);
    }
    cp_startup_controls_enabled=cp_capture_format_enabled &&
        (same_name(capture_format_profile,FULL_CP_STARTUP_DIAGNOSTIC_PROFILE) ||
         same_name(capture_format_profile,FULL_CP_EE_DIAGNOSTIC_PROFILE) ||
         same_name(capture_format_profile,FULL_CP_MOVIE_FORMAT_DIAGNOSTIC_PROFILE) || owned_state_requested);
    if(cp_startup_controls_enabled && native_cp_startup_controls_diagnostic_owner_init())
        cp_startup_controls_enabled=0;
    if(same_name(capture_format_profile,FULL_CP_STARTUP_DIAGNOSTIC_PROFILE) ||
       same_name(capture_format_profile,FULL_CP_EE_DIAGNOSTIC_PROFILE) ||
       same_name(capture_format_profile,FULL_CP_MOVIE_FORMAT_DIAGNOSTIC_PROFILE) || owned_state_requested) {
        char text[300];snprintf(text,sizeof text,
            "requested=%s enabled=%u pid=%d before_any_input=1 diagnostic_only=1 command_count=3 business_applied=0 published=0 generation=0 native_verified=0 EE_verified=0 capture_verified=0",
            capture_format_profile,(unsigned int)cp_startup_controls_enabled,getpid());
        record("NATIVE_CP_STARTUP_DIAGNOSTIC_PROFILE ",text);
    }
    cp_ee_controls_enabled=cp_startup_controls_enabled &&
        (same_name(capture_format_profile,FULL_CP_EE_DIAGNOSTIC_PROFILE) ||
         same_name(capture_format_profile,FULL_CP_MOVIE_FORMAT_DIAGNOSTIC_PROFILE) || owned_state_requested);
    if(cp_ee_controls_enabled && native_cp_ee_controls_diagnostic_owner_init())cp_ee_controls_enabled=0;
    if(same_name(capture_format_profile,FULL_CP_EE_DIAGNOSTIC_PROFILE) ||
       same_name(capture_format_profile,FULL_CP_MOVIE_FORMAT_DIAGNOSTIC_PROFILE) || owned_state_requested) {
        char text[320];snprintf(text,sizeof text,
            "requested=%s enabled=%u pid=%d before_any_input=1 diagnostic_only=1 command_count=3 oneway_4072=1 data_3003_supported=0 business_applied=0 published=0 generation=0 native_verified=0 EE_verified=0 capture_verified=0",
            capture_format_profile,(unsigned int)cp_ee_controls_enabled,getpid());
        record("NATIVE_CP_EE_DIAGNOSTIC_PROFILE ",text);
    }
    cp_movie_format_enabled=cp_ee_controls_enabled &&
        (same_name(capture_format_profile,FULL_CP_MOVIE_FORMAT_DIAGNOSTIC_PROFILE) || owned_state_requested);
    if(cp_movie_format_enabled && native_cp_movie_format_diagnostic_owner_init()) {
        cp_movie_format_enabled=cp_ee_controls_enabled=0;
    }
    if(same_name(capture_format_profile,FULL_CP_MOVIE_FORMAT_DIAGNOSTIC_PROFILE) || owned_state_requested) {
        char text[320];snprintf(text,sizeof text,
            "requested=%s enabled=%u EE_controls_enabled=%u pid=%d before_any_input=1 diagnostic_only=1 request_bytes=20 data_3003_supported=0 business_applied=0 published=0 generation=0 native_verified=0 EE_verified=0 capture_verified=0",
            capture_format_profile,(unsigned int)cp_movie_format_enabled,(unsigned int)cp_ee_controls_enabled,getpid());
        record("NATIVE_CP_MOVIE_FORMAT_DIAGNOSTIC_PROFILE ",text);
    }
    cp_owned_state_enabled=owned_state_requested && cp_movie_format_enabled;
    int owned_parameter_reset_rc=-ENODATA;
    if(cp_owned_state_enabled && (cp_start_state_provider_init(&cp_owned_start_state) ||
       cp_parameter_state_init(&cp_owned_parameters,true) ||
       (owned_parameter_reset_rc=cp_parameter_state_consume_common_stores(&cp_owned_parameters)) ||
       cp_owned_bootstrap_inputs() || native_cp_state_publication_owner_init()))
        cp_owned_state_enabled=0;
    if(cp_owned_state_enabled)native_cp_ee_controls_diagnostic_bind_parameter_state(&cp_owned_parameters);
    if(owned_state_requested) {
        char text[512];snprintf(text,sizeof text,
            "requested=%s enabled=%u pid=%d before_any_input=1 constructor_data_known=0 parameter_reset_store_consumed=%u parameter_reset_bytes=%u parameter_common_local_bytes=%u initialization_complete=0 provider_policy=actual-source-inputs-only repository_fallback=0 full_state_blocks=76 business_applied=0 published=0 EE=0 frame=0 capture=0",
            capture_format_profile,(unsigned int)cp_owned_state_enabled,getpid(),
            (unsigned int)(owned_parameter_reset_rc==0),owned_parameter_reset_rc==0?8u:0u,
            owned_parameter_reset_rc==0?CP_PARAMETER_STATE_COMMON_LOCAL_BYTES:0u);
        record("NATIVE_CP_OWNED_STATE_PROFILE ",text);
    }
    const char *functional_profile=getenv("MENU_FUNCTIONAL_CAMERA");
    functional_camera_enabled=same_name(functional_profile,FCAM_PROFILE) && cp_owned_state_enabled;
    if(functional_camera_enabled && native_functional_camera_control_owner_init())functional_camera_enabled=0;
    if(functional_camera_enabled && native_functional_camera_parameter_owner_init())functional_camera_enabled=0;
    if(functional_camera_enabled && native_functional_camera_crank_owner_init())functional_camera_enabled=0;
    if(functional_camera_enabled && native_functional_camera_movie_format_owner_init())functional_camera_enabled=0;
    if(functional_camera_enabled && native_functional_camera_ou_crank_owner_init())functional_camera_enabled=0;
    if(functional_camera_enabled && full_bb_timecode_control_owner_init())functional_camera_enabled=0;
    functional_bb_timecode_audit_pid=(unsigned int)getpid();
    functional_cp_ou_crank_control_ticket_pid=(unsigned int)getpid();
    functional_cp_crank_control_ticket_pid=(unsigned int)getpid();
    functional_cp_movie_format_ticket_pid=(unsigned int)getpid();
    if(functional_camera_enabled && functional_still_format_owner_init())functional_camera_enabled=0;
    still_format_ticket_pid=(unsigned int)getpid();
    if(functional_camera_enabled && functional_startup_control_owner_init())functional_camera_enabled=0;
    startup_control_ticket_pid=(unsigned int)getpid();
    if(functional_profile){
        char text[360];snprintf(text,sizeof text,
            "requested=%s enabled=%u pid=%d abi=1 functional_model=1 image_bus=RGB888 before_any_input=1 backend_initialized=0 constructor_RPC=0 physical_ASIC_verified=0 original_CP=0 capture_verified=0",
            functional_profile,(unsigned int)functional_camera_enabled,getpid());
        record("FUNCTIONAL_CAMERA_PROFILE ",text);
    }
    software_gpe = getenv("QEMU_SOFTWARE_GPE") && !getenv("MENU_OBSERVE_SELFTEST");
    software_rgba4444 = software_gpe && getenv("QEMU_GPE_RGBA4444");
    headless_osd_enabled = getenv("MENU_HEADLESS_OSD") &&
        same_name(getenv("MENU_HEADLESS_OSD"), "1") && !getenv("MENU_OBSERVE_SELFTEST");
    if (!memory_log && !getenv("MENU_OBSERVE_SELFTEST")) {
        int fd = open("/dev/mem", 2);
        if (fd >= 0) {
            void *area = mmap(0, 65536, 3, 1, fd, 0x4102d0000UL);
            if (area != (void *)-1) memory_log = area;
            if (capid_enabled) {
                capid.address = 0x4102e0000ULL; /* dedicated test reservation, not a real CP address */
                area = mmap(0, 0x5000, 3, 1, fd, (unsigned long)capid.address);
                if (area != (void *)-1) {
                    capid.table = area;
                    unsigned char *bytes = area;
                    for (size_t i = 0; i < sizeof *capid.table; ++i) bytes[i] = 0;
                }
            }
            close(fd);
        }
    }
    if (dmm_enabled) {
        char arguments[4097] = {0};
        int fd = open("/proc/cmdline", 0);
        if (fd >= 0) { long count = read(fd, arguments, 4096); if (count > 0) arguments[count] = 0; close(fd); }
        fd = strstr(arguments, "memrsv=0x00100000@0x41e000000:uc") ? open("/dev/mem", 2) : -1;
        if (fd >= 0) {
            void *area = mmap(0, DMM_TEST_SIZE, 3, 1, fd, DMM_TEST_PHYSICAL);
            if (area != (void *)-1) { dmm.memory = area; dmm.physical = DMM_TEST_PHYSICAL; }
            close(fd);
        }
        record("DMM_SERVICE_INIT ", dmm.memory ? "pool=0x41e000000 CP=0x1e000000 slots=2 size=0x80000" : "pool unavailable");
        fd = dmm.memory && dmm_lut_reserved(arguments) ? open("/dev/mem", 2) : -1;
        if (fd >= 0) {
            void *area = mmap(0, DMM_LUT_MAP_SIZE, 3, 1, fd, DMM_LUT_PHYSICAL);
            if (area != (void *)-1) { dmm.lut_memory = area; dmm.lut_physical = DMM_LUT_PHYSICAL; }
            close(fd);
        }
        record("DMM_LUT_INIT ", dmm.lut_memory ? "unit=0x62a pool=0x41d020000 CP=0x1d020000 slots=1 bytes=0xbca0 original_cp_executed=0" : "pool unavailable");
    }
    int command = open("/proc/self/cmdline", 0);
    if (command >= 0) {
        char text[257];
        long length = read(command, text, 256);
        close(command);
        if (length > 0) {
            for (long i = 0; i < length; ++i) if (!text[i]) text[i] = ' ';
            text[length] = 0;
            record("PROGRAM_ARGS ", text);
        }
    }
}
static void record(const char *prefix, const char *name) {
    /* Mirror a few high-value prefixes to stderr so they survive a guest abort: the console capture
       keeps them even when diag.sh never runs. */
    if (prefix) {
        static const char *mirrored[] = {
            "FULL_HDMIPIN_",
            "FULL_OSDPIN_",
            "FULL_AUDIO_", "FULL_BB_SET_MODE_", "FULL_BB_MODE_",
            "FULL_TOUCH_PANEL_", "FULL_TCIN_", "FULL_VEF_PATH_", "FULL_VEF_RESOURCES_", "FULL_ADF_PROC_", "FULL_ADF_SET_INPUT_", "FULL_ADF_SET_OUTPUT_", "DMM_REQUEST ", "DMM_SERVICE ", "DMM_ALLOC_",
            "FULL_DIG_LEVEL_", "FULL_CP_PERIODIC_",
            "LENS_POSITION_", "FULL_DMM_UNIT_",
            "VIRTUAL_LENS_HUD_", "VIRTUAL_CMOS_", "FAST_SHM_",
            "NATIVE_CP_BACKGROUND_", "NATIVE_CP_FACE_", "NATIVE_CP302C_NOCONVERT_", "NATIVE_CP302C_DIAGNOSTIC_", "NATIVE_CP_NOTIFICATION_", "NATIVE_CP_PARAMETER_BATCH_", "NATIVE_CP_CAPTURE_FORMAT_", "NATIVE_CP_OUTPUT_POLICY_", "NATIVE_CP_STARTUP_DIAGNOSTIC_", "NATIVE_CP_EE_DIAGNOSTIC_", "NATIVE_CP_MOVIE_FORMAT_DIAGNOSTIC_", "NATIVE_CP_STATE_PUBLICATION_", "NATIVE_CP_OWNED_STATE_", "NATIVE_CP_PARAMETER_STATE_", "NATIVE_CP_OWNED_INPUTS ", "FUNCTIONAL_CAMERA_", "FUNCTIONAL_FOCUS_RESET_MODEL ", "FUNCTIONAL_STILL_FORMAT_", "FUNCTIONAL_STILL_FORMAT ", "FUNCTIONAL_STARTUP_CONTROL ", "FUNCTIONAL_STARTUP_CONTROL_", "FUNCTIONAL_MPR_", "FUNCTIONAL_JPEG_CODEC ", "FUNCTIONAL_VDF_PATH_", "FUNCTIONAL_VDF_REFRESH_QUEUE_", "FUNCTIONAL_HISTOGRAM_", "FUNCTIONAL_BACKGROUND_START_", "FUNCTIONAL_FACE_DMM_", "FUNCTIONAL_FACE_SOURCE_", "FUNCTIONAL_LAYOUT_STAGE_", "FUNCTIONAL_CP_ZOOM", "FUNCTIONAL_CP_PARAMETER_BANK_", "FUNCTIONAL_CP_CRANK_CONTROL_", "FUNCTIONAL_CP_MOVIE_FORMAT_", "FUNCTIONAL_CP_OU_CRANK_CONTROL_", "FUNCTIONAL_BB_TIMECODE_", "NATIVE_BB_TIMECODE_INPUT_AUDIT ",
            "FULL_MEDIA_MOUNT_", "CP3006_", "ISSUE4_SAVELOAD_", "ISSUE4_SEM_", "ISSUE4_CV_", "KEY_DIAG ",
            "FULL_RM_FILE_",
            "GUI_PROPERTY_",
            "GUI_MODEL_",
            "BT_ERROR_",
            "POWER_", "SHUTDOWN_", "APO_", "SD_ACK_",
            "INPUT_EVENT32 ", "CAPTURE_INHIBIT_SOURCE ", "EE_TRANSITION_TRACE ",
            "SHUTTER_ROUTE", "SHUTTER_DETAIL_", "SHUTTER_DISPATCH ", "SHUTTER_TARGET ", "SHUTTER_HANDLER ", "SHUTTER_FLOW ", "SHUTTER_API ", "SHUTTER_MODE ", "SYSTEM_MODE ", "EE_SEQUENCE ", "SEQUENCE_QUEUE ", "SEQUENCE_CREATE ", "MODE_FACTORY ", "MODE_DEPENDENCY ", "MODE_WORKER ", "MODE_SCHEDULE ", "CLOCK_SEQUENCE ",
            "LIVEVIEW_",
            "JPEG_",
            "OSD_SUBMIT_MODE ",
            "MODE_ICON_VALUE ", "MODE_ICON_CONSUMER ",
            "FULL_DRAWINFO_",
            "FULL_PIN_",
            "SEQ_FINISH_LIMIT ", "HDMI_PHOTO_REQUEST ", "HDMI_PHOTO_SERVICE ", "PIN_HDMI_SERVICE ", "PIN_QUERY ", "PIN_CONTROL_REQUEST ", "FULL_INFRABB_", "FULL_INFRAIMAGING_", "FULL_IMAGING_PIN_CONNECT_", "FULL_IMAGING_CONTROL_CONNECT_", "FULL_IMAGING_ADF_CONNECT_", "FULL_INFRABB_VEF_CONNECT_", "FULL_INFRABB_VEF_FORWARD_", "FULL_INFRABB_VEF_CONTROL_CONNECT_", "FULL_VEF_PINMEM_INPUT_CONNECT_", "FULL_VEF_", "FULL_PINMEM_", "FULL_SCALAR_", "FULL_ADF_",
            "FULL_HDMI_", "FULL_VDF_", "PIPELINE_REQ ", "PIPELINE_REPLY ", "PIPELINE_VREQ ", "PIPELINE_VREPLY ", "PIPELINE_VFAIL ", "PIPELINE_ARM ", "PIPELINE_ARM_FAILED ", "PIPELINE_FAILED ", "PIPELINE_NO_REPLY ", "APPLOG ", "APPFW_LOG ", "DATE_ADD_CALL ", "OPT_WORKER_ENTER ", "OPT_SEND_ENTER ", "OPT_READY ", "ASSERT_CALLER ", "NULL_OBJ_SITE ", "BOOT_FACTOR_BRANCH ", "BOOT_POST_EE ", "HONEST_HOOK ", "HONEST_HOOK_FAILED ", "HONEST_ROUTE ", "HONEST_ROUTE_SYNC ", "REG_747 ", "REG_ASYNC ", "REG_SYNC ", "DYNAMIC_ID ", "SHOOTING_ENTER ", "RUN_I_RET ", "RUN_I_GATE ", "MODE_TRANSITION ", "ENTER_REC_STILL ", "UPM_MODEL_ERROR ", "BOOT_FATAL_409 ", "BOOT_FATAL_COMMON ", "RETURN_HANDLE ", "SEQ4BD_CREATE ", "SEQ4BD_STAGE ", "SEQ4BD_MADE ", "KEY_INJECT ", "OBJ_DISPATCH ", "BOOT_FULFIL ", "SYNC_CALL ", "SYNC_MSG ", "AVBBC ", "BUSPOWER ", "CRYPT_LIB ", "CP_TIME_SERVICE ", "CP_RELEASE_SERVICE ", "XFer_REQ ", "ASYNC_SEND ", "SEQ_BOOT_RUN_ENTER ", "SEQ_QUEUE_LOOP ", "SEQ_DEP_WAIT ", "SEQ_DEQUEUE ", "BOOT_SEQ_STEP ", "SEQ_FACTORY ", "SEQ_BOOT_CTOR ", "SEQ_FINISH ", "POOL_WORKER ", "ENTRY_PROBE_", "SYNC_DIRECT ", "MENU_CONTROLLER_SEEN ", "MENU_CTOR_PROBE", "BUILD2_", "MENU_INIT_SKIPPED ", "MODE_SENTINELS", "MODE_SLOT ", "MODE_SLOT4 ", "POINTER_SCAN ", "MODE_ACTIVATE", "FORCE_OPEN_", "FORCE_OPEN_FIELDS ", "FORCE_OPEN_SKIPPED ", "OBSERVER_READY ", "FORCE_SET_ENTER ", "MENU_BUILD_", "MENU_OPEN_", "MENU_INIT_", "MENU_APPLY_", "MANAGER_", "FORCE_SET_BEGIN ", "FORCE_SET ", "CREATE_SCREEN_", "VIEW_SLOT_CALLED ", "FACTORY_CALL ", "CTOR_", "BLIT", "OPEN_SET", "SCREEN_REGISTRY", "OSD_", "FRAME_", "VIEW_CONTENT", "RESOURCE_", "GPE_RGBA_" };
        for (unsigned int i = 0; i < sizeof mirrored / sizeof mirrored[0]; ++i) {
            const char *want = mirrored[i];
            unsigned int k = 0;
            while (want[k] && prefix[k] == want[k]) ++k;
            if (!want[k]) {
                char line[4096];
                int n = snprintf(line, sizeof line, "OBS %s%s\n", prefix, name ? name : "");
                if (n > 0) {
                    if ((unsigned int)n >= sizeof line) { n = sizeof line - 1;line[n-1]='\n'; }
                    /* stderr is redirected into /tmp/im.log by the launcher, so mirror into the kernel
                       log instead: /dev/kmsg lines land in the console capture even if the guest aborts. */
                    static int kmsg = -2;
                    /* /dev/kmsg drops messages under printk_ratelimit; /dev/console does not. */
                    if (kmsg == -2) kmsg = open("/dev/console", 1);
                    if (kmsg >= 0) { long ignored = write(kmsg, line, (unsigned long)n); (void)ignored; }
                    else { long ignored = write(2, line, (unsigned long)n); (void)ignored; }
                }
                break;
            }
        }
    }
#ifdef MENU_OBSERVE_TRANSPORT_SELFTEST
    return;
#endif
    if (!name) return;
    size_t length = 0, plen = 0;
    while (name[length] && length < 1024) ++length;
    while (prefix[plen]) ++plen;
    if (memory_log) {
        unsigned int count = (unsigned int)(plen + length + 1);
        unsigned int offset = __atomic_fetch_add((unsigned int *)memory_log, count,
                                                 __ATOMIC_RELAXED) + 8;
        if (offset + count < 65536) {
            for (size_t i = 0; i < plen; ++i) memory_log[offset + i] = prefix[i];
            for (size_t i = 0; i < length; ++i) memory_log[offset + plen + i] = name[i];
            memory_log[offset + count - 1] = '\n';
        }
    }
    int fd = open("/tmp/menu-load.log", 0x441, 0644);
    if (fd >= 0) {
        write(fd, prefix, plen); write(fd, name, length);
        write(fd, "\n", 1); close(fd);
    }
}
#include "gpe-bind.h"
void *dlopen(const char *name, int flags) {
    if (!real_dlopen) initialize();
    if (getenv("MENU_CRYPT_LIB")) {
        char executable[128];long length=readlink("/proc/self/exe",executable,sizeof executable);
        static int crypt_attempted;
        if (menu_crypto_load_request(executable,length,name) &&
                !__atomic_exchange_n(&crypt_attempted,1,__ATOMIC_ACQ_REL)) load_crypt_library();
    }
    record("BEGIN ", name);
    if (flags & 8) { /* RTLD_DEEPBIND hides a library's osal IPC calls from these hooks; strip it. */
        char text[100];
        snprintf(text, sizeof text, "stripped DEEPBIND for %s (requested=%#x)", name, flags);
        record("LOADER_DEEPBIND ", text);
        flags &= ~8;
    }
    if (same_name(name, "libgpe.so") || same_name(name, "/usr/lib/libgpe.so")) {
        char text[100];
        snprintf(text, sizeof text, "requested=%#x effective=%#x software=%d", flags, flags, software_gpe);
        record("GPE_LOADER_FLAGS ", text);
    }
    void *handle = real_dlopen(name, flags);
    if (handle) patch_bt_null_load();
    if(handle && !__atomic_load_n(&real_bt_error_place,__ATOMIC_ACQUIRE)) {
        void *method=real_dlsym(handle,"_ZN8BTUtils_6BTBlog10errorPlaceEtj");
        if(method && method!=(void *)observe_bt_error_place)
            __atomic_store_n(&real_bt_error_place,(void (*)(void *,unsigned short,unsigned int))method,__ATOMIC_RELEASE);
    }
    record(handle ? "LOADED " : "FAILED ", name);
    if(handle && (same_name(name,"libInfraMediaCommon.so") || same_name(name,"/usr/lib/libInfraMediaCommon.so") ||
                  same_name(name,"libInfraFsys.so") || same_name(name,"/usr/lib/libInfraFsys.so"))) {
        void *method=real_dlsym(handle,"mcmn_drv_open");
        if(method && method!=(void *)mcmn_drv_open)
            __atomic_store_n(&real_media_open,(unsigned int (*)(const char *,unsigned int,void **))method,__ATOMIC_RELEASE);
        if(same_name(name,"libInfraFsys.so") || same_name(name,"/usr/lib/libInfraFsys.so"))
            vcmos_resolve_handle(handle);
    }
    if(handle && (same_name(name,"libmpr.so") || same_name(name,"/usr/lib/libmpr.so"))) {
        vcmos_resolve_mpr_handle(handle);
    }
    if(handle && rm_file_enabled && (same_name(name,"libInfraMediaCommon.so") || same_name(name,"/usr/lib/libInfraMediaCommon.so"))) {
        struct full_imaging_io io={real_allocate_msg,real_free_msg,real_set_source,real_send_msg,real_msg_size,real_get_source,record};
        int rc=native_rm_file_start("/image_mmca","/tmp/rm-file.claim",&io,real_reg_async,real_unreg_async,real_stat_msgq);
        char text[120];snprintf(text,sizeof text,"result=%d default_off=1 file_backend_global_nand_unsupported=1",rc);
        record(rc?"FULL_RM_FILE_FAILED ":"FULL_RM_FILE_BOUND ",text);
    }
    if (handle && (getenv("MENU_FRAME_OBSERVE") || headless_osd_enabled) &&
        (same_name(name, "libObj.so") || same_name(name, "/usr/lib/libObj.so"))) {
        real_notify_draw = real_dlsym(handle, "_ZN2ux6wgtsys12WidgetSystem10notifyDrawEv");
        real_draw_framebuffer = real_dlsym(handle, "_ZN2ux6gfxeng14GraphicsEngine15drawFramebufferEv");
        start_headless_osd();
    }
    if (handle && getenv("MENU_OSD_OBSERVE") &&
        (same_name(name, "libObj.so") || same_name(name, "/usr/lib/libObj.so")))
        install_osd_observers(handle);
    if (handle && (same_name(name, "libInfraKikiLogGenerator.so") ||
                   same_name(name, "/usr/lib/libInfraKikiLogGenerator.so"))) {
        void *notify = real_dlsym(handle, "kikilog_set_notify_cb");
        if (notify) real_kikilog_notify = notify;
    }
    if (handle && (same_name(name, "libgpe.so") || same_name(name, "/usr/lib/libgpe.so"))) {
        real_gpe_fill = real_dlsym(handle, gpe_bind_anchor);
        real_gpe_blit = real_dlsym(handle, "_ZN5mpgpe12GpermBitBlitENS_3GpeENS_7IntCoreEPjRKNS_12BitBlitParamE");
        real_worker_fill = real_dlsym(handle, "_ZN5mpgpe8FillRectENS_3GpeENS_7IntCoreEjjRKNS_13FillRectParamE");
        real_worker_blit = real_dlsym(handle, "_ZN5mpgpe7BitBlitENS_3GpeENS_7IntCoreEjjRKNS_12BitBlitParamE");
        real_worker_flush = real_dlsym(handle, "_ZN5mpgpe5FlushENS_3GpeENS_7IntCoreEjjRKNS_10FlushParamE");
        real_draw_complete = real_dlsym(handle, "_ZN5mpgpe7message12SendDrawCompEjPKvm");
        real_draw_initialize = real_dlsym(handle, "_ZN5mpgpe14InitializeDrawENS_3GpeE");
        real_gperm_initialize = real_dlsym(handle, "_ZNK5mpgpe5Gperm4InitEv");
        if (software_gpe) {
            Dl_info info = {0};
            const unsigned long replacements[5] = {
                (unsigned long)software_draw_initialize, (unsigned long)software_fill_worker,
                (unsigned long)software_blit_worker, (unsigned long)software_gperm_initialize,
                (unsigned long)software_flush_worker
            };
            const char *family = 0;
            const char *error = "GPE image anchor unavailable";
            static unsigned long bind_mutex[6];
            static int (*volatile bind_lock)(void *) = pthread_mutex_lock;
            static int (*volatile bind_unlock)(void *) = pthread_mutex_unlock;
            void *image_anchor = real_gpe_fill;
            if (image_anchor && real_dladdr && real_dladdr(image_anchor, &info) && info.dli_fbase) {
                if (bind_lock(bind_mutex)) error = "GPE bind mutex unavailable";
                else {
                    error = gpe_bind_workers((unsigned long)info.dli_fbase, image_anchor, replacements, &family);
                    if (bind_unlock(bind_mutex)) error = "GPE bind mutex unlock failed";
                }
            }
            record(error ? "GPE_WORKER_BIND_FAILED " : "GPE_WORKER_BIND ",
                   error ? error : family);
            if (!error) record("GPE_WORKER_BIND_READBACK ",
                               "five public JUMP_SLOTs verified; original page permissions restored");
        }
    }
    return handle;
}
void observe_bt_error_place(void *self,unsigned short group,unsigned int line) {
    patch_bt_null_load();
    int saved=*__errno_location();char text[260];
    unsigned long *frame=__builtin_frame_address(0),fp=frame[0];
    Dl_info info={0};if(real_dladdr)real_dladdr(__builtin_return_address(0),&info);
    snprintf(text,sizeof text,"group=%#x line=%u caller=%s+%#lx fp=%#lx",group,line,
             info.dli_fname?info.dli_fname:"unknown",info.dli_fbase?(unsigned long)__builtin_return_address(0)-(unsigned long)info.dli_fbase:0,fp);
    record("BT_ERROR_PLACE ",text);
    if(fp>=(unsigned long)frame && fp-(unsigned long)frame<0x40000) {
        int fd=open("/proc/self/mem",0);unsigned char bytes[0xd0];
        if(fd>=0 && pread(fd,bytes,sizeof bytes,(long)(fp+0x40))==sizeof bytes) {
            for(unsigned int offset=0;offset<sizeof bytes;offset+=64) {
                unsigned int n=sizeof bytes-offset;if(n>64)n=64;char raw[129];
                for(unsigned int i=0;i<n;i++)snprintf(raw+2*i,3,"%02x",bytes[offset+i]);
                snprintf(text,sizeof text,"line=%u fp_offset=%u raw=%s",line,0x40+offset,raw);
                record("BT_ERROR_STACK ",text);
            }
        }
        if(fd>=0)close(fd);
    }
    *__errno_location()=saved;
    int diagnostic=!getenv("MENU_OBSERVE_SELFTEST") &&
        same_name(getenv("MENU_VIRTUAL_UPM_PROFILE"),"diagnostic-v1");
    /* Only the explicit virtual diagnostic may suppress a null logger call. */
    if(!self && diagnostic) {
        record("BT_ERROR_NULL_SELF ","virtual diagnostic: original call skipped");
        *__errno_location()=saved;
        return;
    }
    void (*original)(void *,unsigned short,unsigned int)=__atomic_load_n(&real_bt_error_place,__ATOMIC_ACQUIRE);
    if(!original)original=real_dlsym((void *)-1,"_ZN8BTUtils_6BTBlog10errorPlaceEtj");
    if(!original || original==observe_bt_error_place) {
        record("BT_ERROR_NO_ORIGINAL ","original logger unavailable");
        if(!diagnostic) __builtin_trap();
        *__errno_location()=saved;
        return;
    }
    *__errno_location()=saved;
    original(self,group,line);
}
/* appFw reaches uxengine_init2 through its own lazy PLT stub at appFw+0x165fe30
   (R_AARCH64_JUMP_SLOT at appFw+0x5bc2720, verified in the original file). The stub
   is rewritten to an indirect jump through this wrapper so entry and return are
   directly observable. The library file is not modified; the loaded text page is
   patched in place after the expected stub bytes are verified. */
static void *observe_uxengine_init2(void *argument) {
    record("ENTER ", "uxengine_init2");
    void *result = real_uxengine_init2(argument);
    record("RETURN ", "uxengine_init2");
    return result;
}
/* No libgcc __clear_cache/outline-atomics helpers in this guest root, so the
   instruction cache is maintained with the architectural maintenance ops. */
static void clear_cache_range(void *start, size_t length) {
    unsigned long ctr;
    unsigned long step;
    unsigned long address = (unsigned long)start & ~63UL;
    unsigned long end = (unsigned long)start + length;
    __asm__ __volatile__("mrs %0, ctr_el0" : "=r"(ctr));
    step = 4UL << ((ctr >> 16) & 0xf);
    if (!step) step = 64;
    __asm__ __volatile__("dsb ish" ::: "memory");
    for (; address < end; address += step)
        __asm__ __volatile__("ic ivau, %0" :: "r"(address) : "memory");
    __asm__ __volatile__("dsb ish; isb" ::: "memory");
}

/* The virtual diagnostic may neutralize two verified BT logger entry points in
   the exact library's executable mapping; the library file is never modified. */
static unsigned long bt_patch_state;
static int bt_map_line_matches(const char *line, size_t length) {
    static const char path[]="/usr/lib/libBTUtils.so";
    size_t n=sizeof path-1;
    return length>n && line[length-n-1]==' ' && !memcmp(line+length-n,path,n);
}
static unsigned int bt_patch_busy;
static int bt_patch_enter(void) {
    return !__atomic_exchange_n(&bt_patch_busy,1u,__ATOMIC_ACQUIRE);
}
static void bt_patch_leave(void) {
    __atomic_store_n(&bt_patch_busy,0u,__ATOMIC_RELEASE);
}
static void patch_bt_null_load(void) {
    if (getenv("MENU_OBSERVE_SELFTEST") ||
        !same_name(getenv("MENU_VIRTUAL_UPM_PROFILE"),"diagnostic-v1")) return;
    if (__atomic_load_n(&bt_patch_state,__ATOMIC_ACQUIRE) || !bt_patch_enter()) return;
    if (__atomic_load_n(&bt_patch_state,__ATOMIC_ACQUIRE)) { bt_patch_leave(); return; }
    static char maps[262144]; static int diag;
    int fd=open("/proc/self/maps",0);
    ssize_t total=0;
    if (fd>=0) {
        ssize_t got;
        while (total<(ssize_t)sizeof maps-1 &&
               (got=read(fd,maps+total,(size_t)(sizeof maps-1-total)))>0) total+=got;
        close(fd);
    }
    int hit=0,patched=0,already=0; unsigned long base=0;
    if (total>0) {
        maps[total]=0;
        for (char *line=maps; line && *line; ) {
            char *next=strchr(line,'\n');
            if (bt_map_line_matches(line,next?(size_t)(next-line):(size_t)(maps+total-line))) {
                ++hit;
                unsigned long start=0,end=0,offset=0; char perms[8]={0}; char *q=line;
                while ((*q>='0'&&*q<='9')||(*q>='a'&&*q<='f')) {start=start*16+(unsigned long)(*q<='9'?*q-'0':*q-'a'+10);++q;}
                if (*q=='-') ++q;
                while ((*q>='0'&&*q<='9')||(*q>='a'&&*q<='f')) {end=end*16+(unsigned long)(*q<='9'?*q-'0':*q-'a'+10);++q;}
                while (*q==' ') ++q;
                for (int i=0;i<4 && q[i] && q[i]!=' ';i++) perms[i]=q[i];
                while (*q && *q!=' ') ++q;
                while (*q==' ') ++q;
                if (q[0]=='0' && (q[1]=='x'||q[1]=='X')) q+=2;
                while ((*q>='0'&&*q<='9')||(*q>='a'&&*q<='f')) {offset=offset*16+(unsigned long)(*q<='9'?*q-'0':*q-'a'+10);++q;}
                if (start && end>=start && end-start>=4 && offset<=start && perms[2]=='x') {
                    /* Make both record entry points a bare "ret" so no BT log is ever emitted:
                       the level-load neutralisation alone still reached the IPC send path and
                       aborted there (svc, r8=0x87). */
                    static const unsigned long sites[2]={0x371cUL,0x3770UL};
                    static const unsigned int expected[2]={0xa9be7bfdu,0xa9bd7bfdu};
                    base=start-offset;
                    for (int i=0;i<2;i++) {
                        if (base>~0UL-sites[i]) continue;
                        unsigned int *target=(unsigned int *)(base+sites[i]);
                        if ((unsigned long)target < start || (unsigned long)target > end-4) continue;
                        if (*(volatile unsigned int *)target==0xd65f03c0u) { ++already; continue; }
                        if (*(volatile unsigned int *)target!=expected[i]) continue;
                        unsigned long page=(unsigned long)target & ~0xfffUL;
                        if (mprotect((void *)page,4096,7)!=0) continue;
                        *target=0xd65f03c0u;   /* ret */
                        clear_cache_range(target,4);
                        mprotect((void *)page,4096,5);
                        ++patched;
                    }
                }
            }
            if (!next) break;
            line=next+1;
        }
    }
    if (diag++<3) {
        char text[200];
        snprintf(text,sizeof text,"fd_ok=%d total=%ld hit=%d base=%#lx patched=%d already=%d",
                 fd>=0,(long)total,hit,base,patched,already);
        record("BT_ERROR_PATCH_PROBE ",text);
    }
    if (patched+already==2) {
        __atomic_store_n(&bt_patch_state,1UL,__ATOMIC_RELEASE);
        record("BT_ERROR_NULL_LOAD_PATCHED ","libBTUtils.so record entry points -> ret (virtual diagnostic, memory only)");
    }
    bt_patch_leave();
}
static unsigned int patch_uxengine_init2(unsigned long base) {
    unsigned char *stub = (unsigned char *)(base + 0x165fe30UL);
    unsigned long page = (unsigned long)stub & ~0xfffUL;
    unsigned int expected[2] = {0xf0022b10u, 0xf9439211u}; /* adrp x16,#0x5bc2000 ; ldr x17,[x16,#0x720] */
    unsigned int jump[2] = {0x58000051u, 0xd61f0220u};   /* ldr x17, #8 ; br x17 */
    unsigned long target = (unsigned long)observe_uxengine_init2;
    if (!real_uxengine_init2) {
        void *symbol = real_dlsym(0, "uxengine_init2");
        if (!symbol) return 2;
        real_uxengine_init2 = symbol;
    }
    if (*(unsigned int *)stub != expected[0] || *(unsigned int *)(stub + 4) != expected[1]) return 3;
    if (mprotect((void *)page, 4096, 7) != 0) return 4;
    ((unsigned int *)stub)[0] = jump[0];
    ((unsigned int *)stub)[1] = jump[1];
    for (int i = 0; i < 8; ++i) stub[8 + i] = (unsigned char)(target >> (8 * i));
    clear_cache_range(stub, 16);
    if (mprotect((void *)page, 4096, 5) != 0) return 5;
    return 1;
}
/* Zero-injection sentinel for "did the model ever create a screen?". The view vtable is at
   RUNTIME VA base+0x58dbf38 (its file offset is 0x58cbf38: everything from .data.rel.ro onward is
   mapped +0x10000 in memory, so the earlier sentinel at 0x58cbf38 landed on a plain data table and
   could never fire - see force-screen/REPORT.md section 0). .rela.dyn confirms
   *0x58dbf38 = base+0x17cdb00 = view::create_screen, so slot 0 is patched here; replacing that slot with this wrapper
   logs the call without touching any library file or guest state. Signature per the debug name:
   virtual void view::create_screen(int, const ds_create_screen_param*, size_t,
                                    display_orientation_t, const bool*, const char*, const uint32_t*);
   - so the first eight integer arguments are forwarded verbatim. */
static void *(*real_create_screen)(void *, void *, void *, void *, void *, void *, void *, void *);
/* Read-only reconnaissance of the screen factory table. The dispatcher 0x1e4bacc loads its base
   from the GOT slot VA 0x5b4cfd0 -> VA 0x51f7810 and indexes 96-byte entries (per force-screen/REPORT.md
   section 2); entry+0x00 is the factory and entry+0x10 the numeric screen id. The real device's screen
   id counter sits at 604/605, so ids in 480..700 are the menu candidates. No writes, no calls. */
static void dump_factory_table(void) {
    if (!appfw_base) return;
    const unsigned char *table = (const unsigned char *)(appfw_base + 0x51f7810UL);
    unsigned int total = 0, shown = 0;
    for (unsigned int i = 0; i < 864; ++i) {
        const unsigned char *entry = table + (unsigned long)i * 96;
        unsigned long fn = *(const unsigned long *)entry;
        unsigned int id = *(const unsigned int *)(entry + 0x10);
        if (!fn) continue;
        ++total;
        if (id < 480 || id > 700) continue;
        char text[160];
        snprintf(text, sizeof text, "idx=%u fn=appFw+%#lx id=%u", i, fn - appfw_base, id);
        record("FACTORY_ENTRY ", text);
        if (++shown >= 60) break;
    }
    /* The id field at +0x10 is zero in the file image (the loader fills it), so the only way to learn
       the real screen ids is to read the table at runtime. Emit every id compactly: 12 per line. */
    char line[160];
    unsigned int written = 0;
    line[0] = 0;
    for (unsigned int i = 0; i < 864; ++i) {
        const unsigned char *entry = table + (unsigned long)i * 96;
        if (!*(const unsigned long *)entry) continue;
        unsigned int id = *(const unsigned int *)(entry + 0x10);
        char piece[16];
        int n = snprintf(piece, sizeof piece, "%s%u", written ? "," : "", id);
        if (n <= 0) break;
        for (int k = 0; piece[k]; ++k) line[written++] = piece[k];
        if (written > sizeof line - 24) {
            line[written] = 0;
            record("FACTORY_IDS ", line);
            written = 0;
            line[0] = 0;
        }
    }
    if (written) { line[written] = 0; record("FACTORY_IDS ", line); }
    char text[128];
    snprintf(text, sizeof text, "scanned=864 non_null=%u logged=%u (id window 480..700)", total, shown);
    record("FACTORY_TABLE ", text);
}
/* Injectable BB/CP event sequence aimed at the task_main thread (queue [appFw+0x910fa20]).
   bb-events/REPORT.md decoded that switch: only {frame=0x200d, code=0x1148} calls
   promise set_value (hash node 0x910f960), 0x1118 pushes internal event 0xd1 and 0x132b pushes 0x75
   while decrementing [0x910fa24]. Inject them in order and log the surrounding state so we can see
   whether any waiting caller wakes up. */
static void log_app_state(const char *tag) {
    if (!appfw_base) return;
    char text[256];
    snprintf(text, sizeof text,
             "%s promise_flag=%lu promise_ptr=%#lx hash_910f960=%#lx counter_910fa24=%lu hm_910fa1c=%#x tm_910fa20=%#x",
             tag,
             (unsigned long)*(volatile unsigned int *)(appfw_base + 0x910f9fc),
             (unsigned long)*(volatile unsigned long *)(appfw_base + 0x910fa00),
             (unsigned long)*(volatile unsigned long *)(appfw_base + 0x910f960),
             (unsigned long)*(volatile unsigned int *)(appfw_base + 0x910fa24),
             *(volatile unsigned int *)(appfw_base + 0x910fa1c),
             *(volatile unsigned int *)(appfw_base + 0x910fa20));
    record("APP_STATE ", text);
}
static int deliver_bb_event(unsigned int queue, unsigned int frame, unsigned int code, unsigned int extra) {
    void *msg = 0;
    if (real_allocate_msg(queue, &msg, 48, 1)) return -1;
    unsigned char *b = msg;
    for (int i = 0; i < 48; ++i) b[i] = 0;
    b[0] = frame & 0xff; b[1] = frame >> 8;
    b[2] = code & 0xff; b[3] = code >> 8;
    b[4] = 48; b[5] = 1;
    b[6] = extra & 0xff; b[7] = (extra >> 8) & 0xff;
    real_set_source(msg, 0x91ca0816);
    int result = real_send_msg(queue, msg);
    char text[128];
    snprintf(text, sizeof text, "frame=%#x code=%#x to queue %#x result=%d", frame, code, queue, result);
    record(result ? "TASK_MAIN_EVENT_FAILED " : "TASK_MAIN_EVENT ", text);
    if (result) real_free_msg(queue, msg);
    return result;
}
static void task_main_probe(void) {
    if (!appfw_base || !real_allocate_msg || !real_send_msg || !real_set_source || !real_free_msg) return;
    unsigned int queue = *(volatile unsigned int *)(appfw_base + 0x910fa20);
    if (!queue) { record("TASK_MAIN_EVENT ", "queue [0x910fa20] is zero"); return; }
    log_app_state("before");
    deliver_bb_event(queue, 0x200d, 0x1148, 0);
    log_app_state("after_1148");
    deliver_bb_event(queue, 0x200d, 0x1118, 0);
    log_app_state("after_1118");
    deliver_bb_event(queue, 0x200d, 0x132b, 0);
    log_app_state("after_132b");
}
/* Direct render poke: the model builds 28 screens but nothing is ever painted (the software GPE only
   sees one 640x480 fill and a flush). WidgetSystem is the ux widget root; driving its draw entry after
   the screens exist is the cheapest way to find out whether a populated widget tree can paint at all. */
/* The dispatcher's third argument is *(mgr+0x38) for idx <= 0x35f, so the value our factory hook sees
   cannot be turned back into mgr. The one function that receives the real manager (mov x22, x0 at
   0x1e770f0) is at 0x1e770e4 and is called from a single site. Patch its entry with a 16-byte stub
   (ldr x16,#8 / br x16 / .quad trampoline) and have the trampoline capture x0, replay the original
   prologue and continue at 0x1e770e4+16. Loaded literally, so no +-128 MB branch range limit. */
static unsigned long captured_manager;
static void *manager_continue_address;
/* An entry probe must preserve the original LR and all ABI argument registers across its C call. */
#define PROBE_SAVE_ARGS \
"    sub sp, sp, #0xe0\n" \
"    stp x0, x1, [sp, #0]\n" \
"    stp x2, x3, [sp, #16]\n" \
"    stp x4, x5, [sp, #32]\n" \
"    stp x6, x7, [sp, #48]\n" \
"    stp x8, x30, [sp, #64]\n" \
"    stp q0, q1, [sp, #80]\n" \
"    stp q2, q3, [sp, #112]\n" \
"    stp q4, q5, [sp, #144]\n" \
"    stp q6, q7, [sp, #176]\n" \
"    mrs x16, nzcv\n" \
"    str x16, [sp, #208]\n"
#define PROBE_RESTORE_ARGS \
"    ldr x16, [sp, #208]\n" \
"    msr nzcv, x16\n" \
"    ldp q6, q7, [sp, #176]\n" \
"    ldp q4, q5, [sp, #144]\n" \
"    ldp q2, q3, [sp, #112]\n" \
"    ldp q0, q1, [sp, #80]\n" \
"    ldp x8, x30, [sp, #64]\n" \
"    ldp x6, x7, [sp, #48]\n" \
"    ldp x4, x5, [sp, #32]\n" \
"    ldp x2, x3, [sp, #16]\n" \
"    ldp x0, x1, [sp, #0]\n" \
"    add sp, sp, #0xe0\n"
void capture_manager(unsigned long candidate) {
    captured_manager = candidate;
    char text[128];
    snprintf(text, sizeof text, "manager=%#lx (captured at 0x1e770e4 entry)", candidate);
    record("MANAGER_CAPTURED ", text);
}
__asm__(
".text\n"
".globl manager_probe_trampoline\n"
".type manager_probe_trampoline, %function\n"
"manager_probe_trampoline:\n"
PROBE_SAVE_ARGS
"    bl capture_manager\n"
PROBE_RESTORE_ARGS
"    stp x29, x30, [sp, #-0x80]!\n"      /* 原函数前 4 条指令 */
"    mov x29, sp\n"
"    stp x21, x22, [sp, #0x20]\n"
"    mov x22, x0\n"
"    adrp x16, manager_continue_address\n"
"    ldr x16, [x16, #:lo12:manager_continue_address]\n"
"    br x16\n"
);
extern void manager_probe_trampoline(void);
/* Entry probes for the natural boot chain. sequence_boot::run (0x305e9b8) is the model sequence the
   UI future in boot_start_seq waits on; 0x368059c / 0x36804c8 are appFw's own loggers, which are the
   only visible trace of what a sequence body actually did (the firmware ships that text to kikilog).
   Each probe patches 16 bytes of the loaded text page: ldr x16,[pc,#8] / br x16 / .quad trampoline.
   The trampoline saves every ABI argument register, calls one C recorder, restores them, then replays
   the overwritten prologue instructions and continues at entry+16. Nothing is skipped or forced. */
static void *seq_run_continue, *log_varargs_continue, *log_valist_continue, *pool_worker_continue, *seq_finish_continue;
static void *bootseq_continue, *bootfactory_continue, *bootctor_continue;
static void *queue_loop_continue, *dep_wait_continue, *xfer_continue, *factor_branch_continue, *post_ee_continue, *run_i_gate_continue, *run_i_gate_long, *seq4bd_continue, *seq4bd_req_continue, *seq4bd_make_continue, *null_obj_continue;
/* Read by the entry trampolines to rebuild position-dependent instructions (adrp). */
unsigned long observe_appfw_base;
static unsigned int seq_run_seen, log_seen;
void capture_seq_boot_run(unsigned long this_object) {
    seq_run_seen = 1;
    char text[160];
    snprintf(text, sizeof text, "this=%#lx caller=%p", this_object, __builtin_return_address(0));
    record("SEQ_BOOT_RUN_ENTER ", text);
}
static void format_string_at(unsigned long pointer, char *out, unsigned int capacity) {
    unsigned int n = 0;
    out[0] = 0;
    if (!appfw_base || pointer <= appfw_base || pointer - appfw_base >= 0xa00000UL) return;
    const char *source = (const char *)pointer;
    while (n + 1 < capacity && source[n] >= 0x20 && source[n] < 0x7f) { out[n] = source[n]; ++n; }
    out[n] = 0;
}
void capture_appfw_log_varargs(unsigned long level, unsigned long format, unsigned long caller,
                                unsigned long a2, unsigned long a3, unsigned long a4) {
    if (log_seen < 400) {
        char text[224], fmt[72];
        format_string_at(format, fmt, sizeof fmt);
        snprintf(text, sizeof text, "lv=%lu tid=%ld caller=appFw+%#lx fmt=\"%s\" a2=%#lx a3=%#lx a4=%#lx",
                 level, syscall(178), (unsigned long)(caller - appfw_base), fmt,
                 a2, a3, a4);
        record("APPFW_LOG ", text);
    }
    ++log_seen;
}
void capture_appfw_log_valist(unsigned long format, unsigned long a1, unsigned long caller,
                               unsigned long a2, unsigned long a3, unsigned long a4) {
    if (log_seen < 400) {
        char text[224], fmt[72];
        char s1[48], s2[48];
        format_string_at(format, fmt, sizeof fmt);
        format_string_at(a1, s1, sizeof s1);
        format_string_at(a2, s2, sizeof s2);
        /* The caller keeps the printf arguments in x1..x4, so a3/a4 are the numeric ones
           (line number and the error code of "%s%s(%d) Error: [0x%08X]"). */
        snprintf(text, sizeof text,
                 "tid=%ld caller=appFw+%#lx fmt=\"%s\" s1=\"%s\" s2=\"%s\" n3=%lu code=%#lx",
                 syscall(178), (unsigned long)(caller - appfw_base), fmt, s1, s2, a3, a4);
        record("APPFW_LOG ", text);
    }
    ++log_seen;
}
__asm__(
".text\n"
".globl seq_run_probe_trampoline\n"
".type seq_run_probe_trampoline, %function\n"
"seq_run_probe_trampoline:\n"
PROBE_SAVE_ARGS
"    bl capture_seq_boot_run\n"
PROBE_RESTORE_ARGS
"    .inst 0xa9b77bfd\n"          /* stp x29,x30,[sp,#-0x90]!  (verified original) */
"    .inst 0x910003fd\n"          /* mov x29,sp */
"    .inst 0xa90153f3\n"          /* stp x19,x20,[sp,#16] */
"    adrp x16, :got:observe_appfw_base\n"
"    ldr x16, [x16, :got_lo12:observe_appfw_base]\n"
"    movz x17, #0x4000\n"
"    movk x17, #0x4c1, lsl #16\n"
"    add x20, x16, x17\n"         /* adrp x20,#0x4c14000 replayed against the real image base */
"    adrp x16, seq_run_continue\n"
"    ldr x16, [x16, #:lo12:seq_run_continue]\n"
"    br x16\n"
".globl log_varargs_probe_trampoline\n"
".type log_varargs_probe_trampoline, %function\n"
"log_varargs_probe_trampoline:\n"
PROBE_SAVE_ARGS
"    ldr x3, [sp, #16]\n"      /* original x2 */
"    ldr x4, [sp, #24]\n"      /* original x3 */
"    ldr x5, [sp, #32]\n"      /* original x4 */
"    mov x2, x30\n"            /* caller */
"    bl capture_appfw_log_varargs\n"
PROBE_RESTORE_ARGS
"    stp x29, x30, [sp, #-0x130]!\n"
"    mov x29, sp\n"
"    stp x19, x20, [sp, #0x10]\n"
"    sxth w20, w0\n"
"    adrp x16, log_varargs_continue\n"
"    ldr x16, [x16, #:lo12:log_varargs_continue]\n"
"    br x16\n"
".globl log_valist_probe_trampoline\n"
".type log_valist_probe_trampoline, %function\n"
"log_valist_probe_trampoline:\n"
PROBE_SAVE_ARGS
"    ldr x3, [sp, #16]\n"      /* original x2 */
"    ldr x4, [sp, #24]\n"      /* original x3 */
"    ldr x5, [sp, #32]\n"      /* original x4 */
"    mov x2, x30\n"
"    bl capture_appfw_log_valist\n"
PROBE_RESTORE_ARGS
"    sub sp, sp, #0x200\n"
"    stp x29, x30, [sp, #-32]!\n"
"    mov x29, sp\n"
"    str x19, [sp, #16]\n"
"    adrp x16, log_valist_continue\n"
"    ldr x16, [x16, #:lo12:log_valist_continue]\n"
"    br x16\n"
);
__asm__(
".text\n"
".globl pool_worker_probe_trampoline\n"
".type pool_worker_probe_trampoline, %function\n"
"pool_worker_probe_trampoline:\n"
PROBE_SAVE_ARGS
"    bl capture_pool_worker\n"
PROBE_RESTORE_ARGS
"    stp x29, x30, [sp, #-32]!\n"
"    mov x29, sp\n"
"    stp x19, x20, [sp, #16]\n"
"    mov x19, x0\n"
"    adrp x16, pool_worker_continue\n"
"    ldr x16, [x16, #:lo12:pool_worker_continue]\n"
"    br x16\n"
".globl seq_finish_probe_trampoline\n"
".type seq_finish_probe_trampoline, %function\n"
"seq_finish_probe_trampoline:\n"
PROBE_SAVE_ARGS
"    mov x2, x30\n"
"    bl capture_seq_finish\n"
PROBE_RESTORE_ARGS
"    stp x29, x30, [sp, #-32]!\n"
"    mov x29, sp\n"
"    stp x19, x20, [sp, #16]\n"
"    mov x19, x1\n"
"    adrp x16, seq_finish_continue\n"
"    ldr x16, [x16, #:lo12:seq_finish_continue]\n"
"    br x16\n"
);
extern void pool_worker_probe_trampoline(void), seq_finish_probe_trampoline(void);
extern void seq_run_probe_trampoline(void), log_varargs_probe_trampoline(void), log_valist_probe_trampoline(void);
static unsigned int pool_worker_seen, seq_finish_seen;
void capture_pool_worker(unsigned long pool, unsigned long id, unsigned long third) {
    if (pool_worker_seen < 16) {
        char text[160];
        snprintf(text, sizeof text, "n=%u pool_or_obj=%#lx id=%lu third=%#lx caller=appFw+%#lx",
                 ++pool_worker_seen, pool, id & 0xffffffffUL, third,
                 (unsigned long)((unsigned long)__builtin_return_address(0) - appfw_base));
        record("POOL_WORKER ", text);
    } else ++pool_worker_seen;
}
void capture_seq_finish(unsigned long group, unsigned long node, unsigned long caller) {
    unsigned int id = node ? *(const unsigned int *)(node + 0x10) : 0xffffffffU;
    unsigned long cookie = node ? *(const unsigned long *)(node + 0x18) : 0;
    unsigned int count = __atomic_add_fetch(&seq_finish_seen, 1, __ATOMIC_RELAXED);
    if (count <= 40 || id == 0x4bd || id == 0x2a) {
        char text[224];
        snprintf(text, sizeof text, "n=%u action=metadata_erase_enter group=%#lx node=%#lx id=%#x cookie=%#lx caller=appFw+%#lx",
                 count, group, node, id, cookie, caller - appfw_base);
        record("SEQ_FINISH ", text);
    }
    if (count == 41)
        record("SEQ_FINISH_LIMIT ", "first 40 general records; 0x2a and 0x4bd remain unbounded; not an object-destruction census");
}
static unsigned int boot_seq_seen, boot_factory_seen, boot_ctor_seen;
void capture_boot_start_seq(unsigned long transaction, unsigned long second, unsigned long third) {
    if (boot_seq_seen++ < 8) {
        char text[160];
        snprintf(text, sizeof text, "n=%u transaction=%#lx second=%#lx third=%#lx",
                 boot_seq_seen, transaction, second, third);
        record("BOOT_SEQ_STEP ", text);
    }
}
void capture_boot_factory(unsigned long manager, unsigned long id, unsigned long payload) {
    if (boot_factory_seen++ < 16) {
        char text[160];
        snprintf(text, sizeof text, "n=%u manager=%#lx id=%#lx payload=%#lx",
                 boot_factory_seen, manager, id & 0xffffffffUL, payload);
        record("SEQ_FACTORY ", text);
    }
}
void capture_boot_ctor(unsigned long object, unsigned long param) {
    if (boot_ctor_seen++ < 16) {
        char text[160];
        snprintf(text, sizeof text, "n=%u object=%#lx param=%#lx promise=%#lx",
                 boot_ctor_seen, object, param, param ? *(unsigned long *)param : 0);
        record("SEQ_BOOT_CTOR ", text);
    }
}
__asm__(
".text\n"
".globl bootseq_probe_trampoline\n"
".type bootseq_probe_trampoline, %function\n"
"bootseq_probe_trampoline:\n"
PROBE_SAVE_ARGS
"    bl capture_boot_start_seq\n"
PROBE_RESTORE_ARGS
"    stp x29, x30, [sp, #-0xf0]!\n"
"    mov x29, sp\n"
"    stp x19, x20, [sp, #0x10]\n"
"    add x19, x29, #0xd0\n"
"    adrp x16, bootseq_continue\n"
"    ldr x16, [x16, #:lo12:bootseq_continue]\n"
"    br x16\n"
".globl bootfactory_probe_trampoline\n"
".type bootfactory_probe_trampoline, %function\n"
"bootfactory_probe_trampoline:\n"
PROBE_SAVE_ARGS
"    bl capture_boot_factory\n"
PROBE_RESTORE_ARGS
"    stp x29, x30, [sp, #-32]!\n"
"    mov x29, sp\n"
"    str x19, [sp, #16]\n"
"    mov x19, x0\n"
"    adrp x16, bootfactory_continue\n"
"    ldr x16, [x16, #:lo12:bootfactory_continue]\n"
"    br x16\n"
".globl bootctor_probe_trampoline\n"
".type bootctor_probe_trampoline, %function\n"
"bootctor_probe_trampoline:\n"
PROBE_SAVE_ARGS
"    bl capture_boot_ctor\n"
PROBE_RESTORE_ARGS
"    sub sp, sp, #0x70\n"
"    stp x29, x30, [sp, #0x10]\n"
"    add x29, sp, #0x10\n"
"    stp x19, x20, [sp, #0x20]\n"
"    adrp x16, bootctor_continue\n"
"    ldr x16, [x16, #:lo12:bootctor_continue]\n"
"    br x16\n"
);
extern void bootseq_probe_trampoline(void), bootfactory_probe_trampoline(void), bootctor_probe_trampoline(void);
static unsigned int queue_loop_seen, dep_wait_seen;
void capture_mode_worker(unsigned long control) {
    int saved_errno = *__errno_location();
    unsigned int id = 0, first = 0xffffffffU, second = 0xffffffffU;
    unsigned long begin = 0, end = 0;
    int fd = open("/proc/self/mem", 0);
    long id_bytes = fd < 0 ? -1 : pread(fd, &id, 4, (long)(control + 0x8));
    long begin_bytes = -1, end_bytes = -1, first_bytes = -1, second_bytes = -1;
    if (fd >= 0 && (id == 0x2f || id == 0x83)) {
        begin_bytes = pread(fd, &begin, 8, (long)(control + 0x1a0));
        end_bytes = pread(fd, &end, 8, (long)(control + 0x1a8));
        if (begin_bytes == 8 && end_bytes == 8 && begin && end >= begin + 0x18)
            first_bytes = pread(fd, &first, 4, (long)(begin + 0x10));
        if (begin_bytes == 8 && end_bytes == 8 && begin && end >= begin + 0x30)
            second_bytes = pread(fd, &second, 4, (long)(begin + 0x28));
    }
    if (fd >= 0) close(fd);
    if (id == 0x2f || id == 0x83) {
        static unsigned int seen;
        unsigned int n = __atomic_add_fetch(&seen, 1, __ATOMIC_RELAXED);
        if (n <= 16) {
            unsigned long deps = begin && end >= begin ? (end - begin) / 0x18 : 0;
            char text[360];
            snprintf(text, sizeof text,
                     "n=%u tid=%ld sequence_id=%#x deps=%lu first_dep=%#x second_dep=%#x control=%#lx reads=%ld/%ld/%ld/%ld/%ld observation_only=1",
                     n, syscall(178), id, deps, first, second, control,
                     id_bytes, begin_bytes, end_bytes, first_bytes, second_bytes);
            record("MODE_WORKER ", text);
        }
    }
    *__errno_location() = saved_errno;
}
void capture_queue_loop(unsigned long manager, unsigned long group_struct, unsigned long unused) {
    if (queue_loop_seen < 12) {
        char text[176];
        snprintf(text, sizeof text, "n=%u manager=%#lx group=%#lx waiters_now=%#lx",
                 ++queue_loop_seen, manager, group_struct,
                 group_struct ? *(unsigned long *)(group_struct + 0x20) : 0);
        record("SEQ_QUEUE_LOOP ", text);
    } else ++queue_loop_seen;
}
void capture_dep_wait(unsigned long descriptor, unsigned long unused1, unsigned long unused2) {
    if (descriptor) capture_mode_worker(descriptor);
    if (descriptor && dep_wait_seen < 24) {
        char text[176];
        unsigned long deps = descriptor;
        unsigned long begin = *(unsigned long *)(deps + 0x1a0), end = *(unsigned long *)(deps + 0x1a8);
        unsigned long first = (begin && end > begin) ? *(unsigned int *)(begin + 0x10) : 0xffffffffUL;
        unsigned long second = (begin && end >= begin + 0x30) ? *(unsigned int *)(begin + 0x28) : 0xffffffffUL;
        snprintf(text, sizeof text, "n=%u id=%u deps=%lu first_dep=%lu second_dep=%lu",
                 ++dep_wait_seen, *(unsigned int *)(deps + 8),
                 end > begin ? (end - begin) / 0x18 : 0, first, second);
        record("SEQ_DEP_WAIT ", text);
    } else ++dep_wait_seen;
}
__asm__(
".text\n"
".globl queue_loop_probe_trampoline\n"
".type queue_loop_probe_trampoline, %function\n"
"queue_loop_probe_trampoline:\n"
PROBE_SAVE_ARGS
"    bl capture_queue_loop\n"
PROBE_RESTORE_ARGS
"    stp x29, x30, [sp, #-0x80]!\n"
"    mov x2, #0x4400\n"
"    mov x29, sp\n"
"    stp x25, x26, [sp, #0x40]\n"
"    adrp x16, queue_loop_continue\n"
"    ldr x16, [x16, #:lo12:queue_loop_continue]\n"
"    br x16\n"
".globl dep_wait_probe_trampoline\n"
".type dep_wait_probe_trampoline, %function\n"
"dep_wait_probe_trampoline:\n"
PROBE_SAVE_ARGS
"    bl capture_dep_wait\n"
PROBE_RESTORE_ARGS
"    .inst 0xa9bd7bfd\n"          /* stp x29,x30,[sp,#-48]! */
"    .inst 0xb201f3e2\n"          /* mov x2,#0xaaaaaaaaaaaaaaaa */
"    .inst 0xf2955562\n"          /* movk x2,#0xaaab */
"    .inst 0x910003fd\n"          /* mov x29,sp  (was missing: x29 stayed at the caller's frame) */
"    adrp x16, dep_wait_continue\n"
"    ldr x16, [x16, #:lo12:dep_wait_continue]\n"
"    br x16\n"
);
extern void queue_loop_probe_trampoline(void), dep_wait_probe_trampoline(void);
static int arm_entry_probe(unsigned long target, const unsigned int expected[4], void *trampoline,
                           void *continue_address, const char *label);
static int dep_wait_probe_armed;
static void install_dep_wait_probe(unsigned long base) {
    if (dep_wait_probe_armed) return;
    dep_wait_probe_armed = 1;
    dep_wait_continue = (void *)(base + 0x303cb84UL + 16);
    arm_entry_probe(base + 0x303cb84UL, (const unsigned int[4]){0xa9bd7bfd, 0xb201f3e2, 0xf2955562, 0x910003fd},
                    (void *)dep_wait_probe_trampoline, dep_wait_continue, "predecessor wait 0x303cb84");
}
/* 0x3599b68(payload_ptr, payload, w2=destination SID, w3=source id) is the "allocate an async message
   for a destination, then send it" helper. The group-0 sequence worker blocks on the future of one such
   request, so logging the destination here names the subsystem that never answers. Read-only. */
static unsigned int xfer_seen;
void capture_xfer(unsigned long payload_ptr, unsigned long payload, unsigned long destination) {
    if (xfer_seen < 200) {
        char text[192];
        /* Callers of this helper do not all pass a readable payload pointer (one site passes a small
           integer; dereferencing it cost a SEGV at 0xc). Only read when the destination is the CP/lens
           request queue we are studying AND the pointer/length pass a plausibility check; otherwise
           record the registers alone. */
        unsigned int dest = (unsigned int)(destination & 0xffffffffUL);
        char words[64];
        words[0] = 0;
        if (dest == 0x90030001U && payload_ptr >= 0x100000UL && payload_ptr < 0x800000000000UL &&
            payload >= 4 && payload <= 64) {
            const unsigned int *source = (const unsigned int *)payload_ptr;
            unsigned int count = (unsigned int)(payload / 4);
            if (count > 8) count = 8;
            int used = 0;
            for (unsigned int i = 0; i < count && used < (int)sizeof words - 12; ++i)
                used += snprintf(words + used, sizeof words - used, "%s%08x", i ? "," : "", source[i]);
        }
        snprintf(text, sizeof text, "n=%u dest=%#x arg0=%#lx len=%#lx w=%s",
                 ++xfer_seen, dest, payload_ptr, payload, words[0] ? words : "(not-read)");
        record("XFer_REQ ", text);
    } else ++xfer_seen;
}
__asm__(
".text\n"
".globl xfer_probe_trampoline\n"
".type xfer_probe_trampoline, %function\n"
"xfer_probe_trampoline:\n"
PROBE_SAVE_ARGS
"    mov x2, x2\n"
"    bl capture_xfer\n"
PROBE_RESTORE_ARGS
"    stp x29, x30, [sp, #-64]!\n"
"    mov x29, sp\n"
"    stp x19, x20, [sp, #16]\n"
"    mov x19, x1\n"
"    adrp x16, xfer_continue\n"
"    ldr x16, [x16, #:lo12:xfer_continue]\n"
"    br x16\n"
);
extern void xfer_probe_trampoline(void);
/* 0x305b9a0 is the jump-table target for boot factor > 3 (and the shared epilogue): reaching it
   without the run completing means the factor was out of range. Four position-independent
   instructions are replayed; nothing is skipped. */
void capture_factor_branch(unsigned long unused0, unsigned long unused1, unsigned long unused2) {
    record("BOOT_FACTOR_BRANCH ", "reached 0x305b9a0 = factor>3 silent-return epilogue");
}
__asm__(
".text\n"
".globl factor_branch_probe_trampoline\n"
".type factor_branch_probe_trampoline, %function\n"
"factor_branch_probe_trampoline:\n"
PROBE_SAVE_ARGS
"    bl capture_factor_branch\n"
PROBE_RESTORE_ARGS
"    mov sp, x29\n"
"    ldp x19, x20, [sp, #16]\n"
"    ldp x21, x22, [sp, #32]\n"
"    ldp x23, x24, [sp, #48]\n"
"    adrp x16, factor_branch_continue\n"
"    ldr x16, [x16, #:lo12:factor_branch_continue]\n"
"    br x16\n"
);
extern void factor_branch_probe_trampoline(void);
/* Relocate both CBNZ targets explicitly: the long path requires byte500==0 && byte501!=0.
   The field meanings are not established. Raw branch encodings cannot be moved into this library. */
void capture_run_i_gate(unsigned long x19, unsigned long unused1, unsigned long unused2) {
    char text[192];
    unsigned int a = 0, b = 0;
    if (x19) {
        a = *(volatile unsigned char *)(x19 + 500);
        b = *(volatile unsigned char *)(x19 + 501);
    }
    snprintf(text, sizeof text, "x19=%#lx byte500=%u byte501=%u -> %s", x19, a, b,
             a ? "normal path (0x305bcbc)" : (b ? "long branch (0x305e8b4)" : "normal path (0x305bcbc)"));
    record("RUN_I_GATE ", text);
}
__asm__(
".text\n"
".globl run_i_gate_probe_trampoline\n"
".type run_i_gate_probe_trampoline, %function\n"
"run_i_gate_probe_trampoline:\n"
/* Mid-function observation must also preserve volatile registers not used for ABI arguments. */
"    sub sp, sp, #0x1d0\n"
"    stp x9, x10, [sp, #0]\n"
"    stp x11, x12, [sp, #16]\n"
"    stp x13, x14, [sp, #32]\n"
"    stp x15, x16, [sp, #48]\n"
"    stp x17, x18, [sp, #64]\n"
"    stp q8, q9, [sp, #80]\n"
"    stp q10, q11, [sp, #112]\n"
"    stp q12, q13, [sp, #144]\n"
"    stp q14, q15, [sp, #176]\n"
"    stp q16, q17, [sp, #208]\n"
"    stp q18, q19, [sp, #240]\n"
"    stp q20, q21, [sp, #272]\n"
"    stp q22, q23, [sp, #304]\n"
"    stp q24, q25, [sp, #336]\n"
"    stp q26, q27, [sp, #368]\n"
"    stp q28, q29, [sp, #400]\n"
"    stp q30, q31, [sp, #432]\n"
PROBE_SAVE_ARGS
"    mov x0, x19\n"                /* x19 is callee-saved and NOT part of PROBE_SAVE_ARGS, so the
                                       first capture argument was the caller's x0 (measured: 0). */
"    bl capture_run_i_gate\n"
PROBE_RESTORE_ARGS
"    ldp q30, q31, [sp, #432]\n"
"    ldp q28, q29, [sp, #400]\n"
"    ldp q26, q27, [sp, #368]\n"
"    ldp q24, q25, [sp, #336]\n"
"    ldp q22, q23, [sp, #304]\n"
"    ldp q20, q21, [sp, #272]\n"
"    ldp q18, q19, [sp, #240]\n"
"    ldp q16, q17, [sp, #208]\n"
"    ldp q14, q15, [sp, #176]\n"
"    ldp q12, q13, [sp, #144]\n"
"    ldp q10, q11, [sp, #112]\n"
"    ldp q8, q9, [sp, #80]\n"
"    ldp x17, x18, [sp, #64]\n"
"    ldp x15, x16, [sp, #48]\n"
"    ldp x13, x14, [sp, #32]\n"
"    ldp x11, x12, [sp, #16]\n"
"    ldp x9, x10, [sp, #0]\n"
"    add sp, sp, #0x1d0\n"
"    .inst 0x3947d260\n"          /* ldrb w0,[x19,#500] */
"    cbnz w0, .Lrun_i_gate_normal\n"
"    .inst 0x3947d660\n"          /* ldrb w0,[x19,#501] */
"    cbnz w0, .Lrun_i_gate_long\n"
".Lrun_i_gate_normal:\n"
"    adrp x16, run_i_gate_continue\n"
"    ldr x16, [x16, #:lo12:run_i_gate_continue]\n"
"    br x16\n"
".Lrun_i_gate_long:\n"
"    adrp x16, run_i_gate_long\n"
"    ldr x16, [x16, #:lo12:run_i_gate_long]\n"
"    br x16\n"
);
extern void run_i_gate_probe_trampoline(void);
/* boot_start_seq looks up sequence 0x4bd (model::sequence_still_record); 0x272fdfc skips creation when
   the lookup succeeds, so reaching 0x272fe00 proves the object was ABSENT at that moment. That is the
   object whose missing mutex later turns into pthread_mutex_lock(NULL+0x2a0). Four replayed
   instructions: mov x0,x19 / mov x2,#0 / mov w1,#1 / str wzr,[x29,#208]. */
void capture_seq_4bd_create(unsigned long unused0, unsigned long unused1, unsigned long unused2) {
    record("SEQ4BD_CREATE ", "lookup(0x4bd) returned NULL -> create branch taken at 0x272fe00");
}
__asm__(
".text\n"
".globl seq4bd_probe_trampoline\n"
".type seq4bd_probe_trampoline, %function\n"
"seq4bd_probe_trampoline:\n"
PROBE_SAVE_ARGS
"    bl capture_seq_4bd_create\n"
PROBE_RESTORE_ARGS
"    .inst 0xaa1303e0\n"          /* mov x0,x19 */
"    .inst 0xd2800002\n"          /* mov x2,#0 */
"    .inst 0x52800021\n"          /* mov w1,#1 */
"    .inst 0xb900d3bf\n"          /* str wzr,[x29,#208] */
"    adrp x16, seq4bd_continue\n"
"    ldr x16, [x16, #:lo12:seq4bd_continue]\n"
"    br x16\n"
);
extern void seq4bd_probe_trampoline(void);
/* These are entry observations only; generic create_sequence hits do not identify a 4bd request. */
void capture_seq4bd_stage(unsigned long stage, unsigned long unused1, unsigned long unused2) {
    char text[96];
    snprintf(text, sizeof text, "stage=%lu reached", stage);
    record("SEQ4BD_STAGE ", text);
}
__asm__(
".text\n"
".globl seq4bd_req_probe_trampoline\n"
".type seq4bd_req_probe_trampoline, %function\n"
"seq4bd_req_probe_trampoline:\n"
PROBE_SAVE_ARGS
"    mov x0, #1\n"
"    bl capture_seq4bd_stage\n"
PROBE_RESTORE_ARGS
"    .inst 0xa9ba7bfd\n"          /* stp x29,x30,[sp,#-96]! */
"    .inst 0x910003fd\n"          /* mov x29,sp */
"    .inst 0xa90153f3\n"          /* stp x19,x20,[sp,#16] */
"    .inst 0xaa0003f4\n"          /* mov x20,x0 */
"    adrp x16, seq4bd_req_continue\n"
"    ldr x16, [x16, #:lo12:seq4bd_req_continue]\n"
"    br x16\n"
);
extern void seq4bd_req_probe_trampoline(void);
__asm__(
".text\n"
".globl seq4bd_make_probe_trampoline\n"
".type seq4bd_make_probe_trampoline, %function\n"
"seq4bd_make_probe_trampoline:\n"
PROBE_SAVE_ARGS
"    mov x0, #2\n"
"    bl capture_seq4bd_stage\n"
PROBE_RESTORE_ARGS
"    .inst 0xd10343ff\n"          /* sub sp,sp,#0xd0 */
"    .inst 0x528005e0\n"          /* mov w0,#0x2f */
"    .inst 0xa9037bfd\n"          /* stp x29,x30,[sp,#48] */
"    .inst 0x9100c3fd\n"          /* add x29,sp,#0x30 */
"    adrp x16, seq4bd_make_continue\n"
"    ldr x16, [x16, #:lo12:seq4bd_make_continue]\n"
"    br x16\n"
);
extern void seq4bd_make_probe_trampoline(void);
/* 0x305bbec is the join run_i takes when it skips the EE-cap block (w21==0). Reaching it proves the
   boot-factor/EE gate was passed and the failure is later in run_i. Four PI instructions replayed. */
void capture_post_ee(unsigned long unused0, unsigned long unused1, unsigned long unused2) {
    record("BOOT_POST_EE ", "reached 0x305bbec (EE block skipped, run_i continues)");
}
__asm__(
".text\n"
".globl post_ee_probe_trampoline\n"
".type post_ee_probe_trampoline, %function\n"
"post_ee_probe_trampoline:\n"
PROBE_SAVE_ARGS
"    bl capture_post_ee\n"
PROBE_RESTORE_ARGS
"    .inst 0x910503b4\n"          /* add x20,x29,#0x140 */
"    .inst 0x9103c3b5\n"          /* add x21,x29,#0xf0 */
"    .inst 0xaa1503e0\n"          /* mov x0,x21 */
"    .inst 0x910363b9\n"          /* add x25,x29,#0xd8 */
"    adrp x16, post_ee_continue\n"
"    ldr x16, [x16, #:lo12:post_ee_continue]\n"
"    br x16\n"
);
extern void post_ee_probe_trampoline(void);
/* 0x34f0cc0 is where run_i's tail dereferences a NULL object (SEGV at 0x4 in run-dls3qbqa).
   Log the object and the caller before the same instructions execute, then replay them faithfully:
   if the object is still NULL the guest faults exactly as it does without the probe, but we then
   know which call site and which object handle are involved. Numbers only, no speculative reads. */
static unsigned int null_obj_seen;
void capture_null_obj(unsigned long object, unsigned long caller) {
    if (null_obj_seen++ < 8) {
        unsigned long inner = 0, plus8 = 0;
        if (object && object < 0x800000000000UL && object >= 0x100000UL) {
            inner = *(unsigned long *)object;
            plus8 = *(unsigned long *)(object + 8);
        }
        char text[224];
        snprintf(text, sizeof text, "n=%u object=%#lx inner=%#lx obj_plus8=%#lx caller=appFw+%#lx",
                 null_obj_seen, object, inner, plus8,
                 (unsigned long)(caller - appfw_base));
        record("NULL_OBJ_SITE ", text);
    }
}
__asm__(
".text\n"
".globl null_obj_probe_trampoline\n"
".type null_obj_probe_trampoline, %function\n"
"null_obj_probe_trampoline:\n"
PROBE_SAVE_ARGS
"    mov x1, x30\n"
"    bl capture_null_obj\n"
PROBE_RESTORE_ARGS
"    ldr x1, [x0]\n"
"    ldr w2, [x1, #4]\n"
"    sub w2, w2, #2\n"
"    cmp w2, #1\n"
"    adrp x16, null_obj_continue\n"
"    ldr x16, [x16, #:lo12:null_obj_continue]\n"
"    br x16\n"
);
extern void null_obj_probe_trampoline(void);
/* Every probe verifies the four instructions it is about to overwrite against the expected original
   words. A mismatch aborts the patch instead of silently running a replay that does not match the
   real prologue - that exact mistake (replaying the wrong four instructions) cost a whole
   investigation round. */
/* The optional PLT probe records only raw numeric assert arguments; it must not
   follow a potentially damaged guest frame before tail-calling the real assert. */
void (*g_real_assert_fail)(const char *, const char *, unsigned int, const char *);
static unsigned int assert_seen;
void capture_assert_call(unsigned long expr, unsigned long file, unsigned long line,
                         unsigned long func, unsigned long frame) {
    if (assert_seen++ >= 8) return;
    char text[288];
    snprintf(text, sizeof text,
             "n=%u expr=%#lx file=%#lx line=%lu func=%#lx frame=%#lx",
             assert_seen, expr, file, line & 0xffffffffUL, func, frame);
    record("ASSERT_CALLER ", text);
}
__asm__(
".text\n"
".globl assert_probe_trampoline\n"
".type assert_probe_trampoline, %function\n"
"assert_probe_trampoline:\n"
PROBE_SAVE_ARGS
"    mov x4, x29\n"                 /* frame of lib::assert::notify_model_system_error */
"    bl capture_assert_call\n"
PROBE_RESTORE_ARGS
"    adrp x16, :got:g_real_assert_fail\n"
"    ldr x16, [x16, :got_lo12:g_real_assert_fail]\n"
"    ldr x16, [x16]\n"
"    br x16\n"
);
extern void assert_probe_trampoline(void);

/* Global assert entry: the appFw-only PLT probe above cannot see assertions raised inside other
   guest libraries. Record the assertion text/file/line for every caller, then forward to the real
   libc entry so the guest still aborts exactly as it would without the observer. */
static void (*real_assert_fail_global)(const char *,const char *,unsigned int,const char *);
extern void abort(void);
void __assert_fail(const char *assertion,const char *file,unsigned int line,const char *function) {
    char text[320];
    snprintf(text,sizeof text,"gl expr=\"%.100s\" file=\"%.100s\" line=%u func=\"%.60s\"",
             assertion?assertion:"(null)",file?file:"(null)",line,function?function:"(null)");
    record("ASSERT_CALLER ",text);
    {   /* Record only the direct caller; a damaged stack must not be traversed. */
        Dl_info info={0};
        unsigned long ra=(unsigned long)__builtin_return_address(0);
        if(real_dladdr) real_dladdr((void *)ra,&info);
        char t2[300];
        snprintf(t2,sizeof t2,"ret=%s+%#lx",info.dli_fname?info.dli_fname:"unknown",
                 info.dli_fbase?(unsigned long)(ra-(unsigned long)info.dli_fbase):0UL);
        record("ASSERT_CALLER ",t2);
    }
    if(!real_assert_fail_global) {
        real_assert_fail_global=(void (*)(const char *,const char *,unsigned int,const char *))
            dlvsym((void *)-1,"__assert_fail","GLIBC_2.17");
    }
    if(!real_assert_fail_global || real_assert_fail_global==__assert_fail) abort();
    real_assert_fail_global(assertion,file,line,function);
}
/* date_time_add_seconds(src7, seconds, dst7) is what run_i calls right before the assert at
   0x305b99c; a rejected source date makes it return non-zero and the firmware asserts. Record the
   source bytes and the second count so a bad (e.g. all-zero) date is visible instead of inferred. */
static unsigned int date_add_seen;
void capture_date_add(unsigned long source, unsigned long seconds, unsigned long destination) {
    if (date_add_seen++ >= 8) return;
    unsigned int v = 0;
    if (source > 0x100000UL && source < 0x800000000000UL) {
        const unsigned char *b = (const unsigned char *)source;
        v = (unsigned int)b[0] | (unsigned int)b[1] << 8 | (unsigned int)b[2] << 16 | (unsigned int)b[3] << 24;
    }
    char text[200];
    snprintf(text, sizeof text, "n=%u src=%#lx secs=%lu(0x%lx) dst=%#lx srcw=%#x tid=%ld",
             date_add_seen, source, seconds, seconds, destination, v, syscall(178));
    record("DATE_ADD_CALL ", text);
}
__asm__(
".text\n"
".globl date_add_probe_trampoline\n"
".type date_add_probe_trampoline, %function\n"
"date_add_probe_trampoline:\n"
PROBE_SAVE_ARGS
"    bl capture_date_add\n"
PROBE_RESTORE_ARGS
"    .inst 0xa9bc7bfd\n"          /* stp x29,x30,[sp,#-64]! */
"    .inst 0x910003fd\n"          /* mov x29,sp */
"    .inst 0xf9000bf3\n"          /* str x19,[sp,#16] */
"    .inst 0xaa0203f3\n"          /* mov x19,x2 */
"    adrp x16, date_add_continue\n"
"    ldr x16, [x16, #:lo12:date_add_continue]\n"
"    br x16\n"
);
extern void date_add_probe_trampoline(void);
static void *date_add_continue;
static void install_assert_probe(unsigned long base) {
    g_real_assert_fail = (void (*)(const char *, const char *, unsigned int, const char *))
        real_dlsym((void *)-1, "__assert_fail");
    if (!g_real_assert_fail) { record("ASSERT_PROBE_FAILED ", "no __assert_fail"); return; }
    unsigned long page = base + 0x5bc2000UL;
    if (mprotect((void *)page, 4096, 3) != 0) { record("ASSERT_PROBE_FAILED ", "GOT page"); return; }
    *(unsigned long *)(base + 0x5bc27c8UL) = (unsigned long)assert_probe_trampoline;
    record("ASSERT_PROBE_ARMED ", "appFw __assert_fail GOT slot 0x5bc27c8");
}
static int page_original_prot(unsigned long page) {
    /* Honest restore: remember the page's real mapping (an RWX code island
       must stay RWX after the probe patch, not be downgraded to r-x). */
    int fd = open("/proc/self/maps", 0);
    if (fd < 0) return 5;
    char buf[16384];
    long got = pread(fd, buf, sizeof buf - 1, 0);
    close(fd);
    if (got <= 0) return 5;
    buf[got] = 0;
    char *line = buf, *next;
    while (line && *line) {
        next = strchr(line, '\n');
        if (next) *next = 0;
        unsigned long lo, hi;
        char perms[8] = {0};
        if (sscanf(line, "%lx-%lx %5s", &lo, &hi, perms) == 3 && lo <= page && page < hi) {
            int prot = 0;
            if (perms[0] == 'r') prot |= 1;
            if (perms[1] == 'w') prot |= 2;
            if (perms[2] == 'x') prot |= 4;
            return prot ? prot : 5;
        }
        line = next ? next + 1 : 0;
    }
    return 5;
}

static int arm_entry_probe(unsigned long target, const unsigned int expected[4], void *trampoline,
                           void *continue_address, const char *label) {
    (void)continue_address;
    unsigned long page = target & ~0xfffUL;
    /* The 16-byte patch (two instructions plus the trampoline pointer) can
       straddle into the next page (e.g. target 0x1b04ff8 sits 8 bytes before
       a read-only boundary); both pages must be writable for the patch. */
    unsigned long end_page = (target + 15) & ~0xfffUL;
    for (int i = 0; i < 4; ++i) {
        if (((const unsigned int *)target)[i] != expected[i]) {
            char text[160];
            snprintf(text, sizeof text, "slot %d is %#010x, expected %#010x", i,
                     ((const unsigned int *)target)[i], expected[i]);
            record("ENTRY_PROBE_MISMATCH ", label);
            record("ENTRY_PROBE_MISMATCH_DETAIL ", text);
            return -EILSEQ;
        }
    }
    int prot_page = page_original_prot(page);
    int prot_end = end_page != page ? page_original_prot(end_page) : prot_page;
    if (mprotect((void *)page, 4096, 7) != 0) {
        int error = *__errno_location();
        record("ENTRY_PROBE_FAILED ", label);
        return -error;
    }
    if (end_page != page && mprotect((void *)end_page, 4096, 7) != 0) {
        int error = *__errno_location();
        mprotect((void *)page, 4096, prot_page);
        record("ENTRY_PROBE_FAILED_CROSSPAGE ", label);
        return -error;
    }
    unsigned int *code = (unsigned int *)target;
    code[0] = 0x58000050;                        /* ldr x16, [pc, #8] */
    code[1] = 0xd61f0200;                        /* br  x16 */
    *(unsigned long *)(target + 8) = (unsigned long)trampoline;
    clear_cache_range((void *)target, 16);
    int rc = 0;
    if (mprotect((void *)page, 4096, prot_page) != 0 ||
        (end_page != page && mprotect((void *)end_page, 4096, prot_end) != 0)) {
        rc = -*__errno_location();
        record("ENTRY_PROBE_REPROTECT_FAILED ", label);
    }
    record("ENTRY_PROBE_ARMED ", label);
    return rc;
}
/* Software virtual lens & exposure HUD support (MENU_VIRTUAL_LENS_HUD=1).
 * On ILCE-7CM2 (model_index=25), appFw.so offloads view_mp_aperture/shutter_speed/iso_sensitivity
 * to CP's hardware MP-OSD plane by setting param.use_cp_mp_draw=1 (+0x2b8 / +0x2c1), which causes
 * AP's own built-in view_text/view_icon renderers at +0x181b660/+0x181d05c/+0x181ca04 to return
 * early. Clearing use_cp_mp_draw on entry enables appFw's own native AP OSD widgets, while
 * sending verified type-6 notifications (0x2044/0x201b/0x200e/0x2036) to 0x80020002 feeds
 * deterministic virtual lens & exposure values through the real OSAL queue. */
static int virtual_lens_hud_enabled;
static unsigned int virtual_lens_hud_boot_published, virtual_lens_hud_hud_published;
static unsigned int virtual_lens_hud_ap_logs, virtual_lens_hud_ss_logs, virtual_lens_hud_iso_logs;
static void *virtual_hud_aperture_continue, *virtual_hud_shutter_continue, *virtual_hud_iso_continue;
static struct virtual_lens_hud_state virtual_lens_hud_current;
static int virtual_lens_hud_send_one(const unsigned char *payload, unsigned int bytes) {
    if (!payload || !bytes || !real_allocate_msg || !real_set_source || !real_send_msg || !real_free_msg)
        return -1021;
    void *msg = 0;
    int rc = real_allocate_msg(VIRTUAL_LENS_HUD_AP_DEST, &msg, bytes, 1);
    if (rc || !msg) return rc ? rc : -1024;
    memcpy(msg, payload, bytes);
    real_set_source(msg, VIRTUAL_LENS_HUD_CP_SOURCE);
    rc = real_send_msg(VIRTUAL_LENS_HUD_AP_DEST, msg);
    if (rc) real_free_msg(VIRTUAL_LENS_HUD_AP_DEST, msg);
    return rc;
}
static void virtual_lens_hud_publish_state(const char *reason) {
    if (!virtual_lens_hud_enabled || functional_camera_enabled || cp_owned_state_enabled) return;
    int saved_errno = *__errno_location();
    unsigned char m2044[VIRTUAL_LENS_HUD_2044_BYTES];
    unsigned char m201b[VIRTUAL_LENS_HUD_201B_BYTES];
    unsigned char m200e[VIRTUAL_LENS_HUD_200E_BYTES];
    unsigned char m2036[VIRTUAL_LENS_HUD_2036_BYTES];
    int n2044 = virtual_lens_hud_encode_2044(&virtual_lens_hud_current, m2044, sizeof m2044);
    int n201b = virtual_lens_hud_encode_201b(&virtual_lens_hud_current, m201b, sizeof m201b);
    int n200e = virtual_lens_hud_encode_200e(&virtual_lens_hud_current, m200e, sizeof m200e);
    int n2036 = virtual_lens_hud_encode_2036(&virtual_lens_hud_current, m2036, sizeof m2036);
    int rc2044 = n2044 > 0 ? virtual_lens_hud_send_one(m2044, (unsigned int)n2044) : n2044;
    int rc201b = n201b > 0 ? virtual_lens_hud_send_one(m201b, (unsigned int)n201b) : n201b;
    int rc200e = n200e > 0 ? virtual_lens_hud_send_one(m200e, (unsigned int)n200e) : n200e;
    int rc2036 = n2036 > 0 ? virtual_lens_hud_send_one(m2036, (unsigned int)n2036) : n2036;
    char text[256];
    snprintf(text, sizeof text,
             "reason=%s tid=%ld rc_2044=%d rc_201b=%d rc_200e=%d rc_2036=%d aperture=%u shutter=%u/%u iso_cp=%#x virtual_lens_model=1 original_CP=0",
             reason ? reason : "unknown", syscall(178), rc2044, rc201b, rc200e, rc2036,
             (unsigned int)virtual_lens_hud_current.aperture_x100,
             (unsigned int)virtual_lens_hud_current.shutter_num,
             (unsigned int)virtual_lens_hud_current.shutter_den,
             (unsigned int)virtual_lens_hud_current.iso_cp_byte);
    record("VIRTUAL_LENS_HUD_PUBLISHED ", text);
    *__errno_location() = saved_errno;
}
static void vcmos_post_work(unsigned int flags);
static int fast_shm_is_active(void);
static unsigned char *fast_shm_playback_bg_ptr(void);
static void fast_shm_set_playback_bg(int active);
static void fast_shm_touch_blink(void);
static void fast_shm_request_video_stop(void);
static void fast_shm_notify_rec_toggle(unsigned int code);
static unsigned int fast_shm_set_mode_switch(unsigned int status);
static unsigned int fast_shm_get_mode_switch(void);
static void fast_shm_process_video_xfers(void);
static unsigned int vcmos_pb_bg_active;
static unsigned int vcmos_in_playback_screen;
static unsigned int vcmos_s1_held;
static void vcmos_clear_playback_bg(void) {
    unsigned int was_active = __atomic_exchange_n(&vcmos_pb_bg_active, 0u, __ATOMIC_ACQ_REL);
    if (was_active) {
        if (fast_shm_is_active()) {
            fast_shm_set_playback_bg(0);
        } else {
            unlink(VIRTUAL_PLAYBACK_BG_PATH);
        }
        record("VIRTUAL_CMOS_PLAYBACK_BG_CLEARED ", "left playback screen");
    } else if (fast_shm_is_active()) {
        fast_shm_set_playback_bg(0);
    }
}
static void virtual_lens_hud_schedule_publish(const char *reason) {
    (void)reason;
    if (!virtual_lens_hud_enabled || functional_camera_enabled || cp_owned_state_enabled) return;
    if (__atomic_exchange_n(&virtual_lens_hud_hud_published, 1u, __ATOMIC_ACQ_REL)) return;
    vcmos_post_work(1u);
}
void virtual_hud_aperture_enter(unsigned long view) {
    if (!virtual_lens_hud_enabled || view < 0x100000UL || view >= 0x800000000000UL) return;
    int saved_errno = *__errno_location();
    unsigned char *p = (unsigned char *)view;
    unsigned int prev_mp = p[0x2b8];
    p[0x2b8] = 0u;
    if (p[0x2a4]) vcmos_clear_playback_bg();
    virtual_lens_hud_schedule_publish("hud-aperture");
    unsigned int count = __atomic_fetch_add(&virtual_lens_hud_ap_logs, 1u, __ATOMIC_RELAXED);
    if (count < 4u) {
        char text[224];
        unsigned int ap_inh = appfw_base ? (unsigned int)*(const unsigned char *)(appfw_base + 0x833360aUL) : 255u;
        unsigned int ss_inh = appfw_base ? (unsigned int)*(const unsigned char *)(appfw_base + 0x8333604UL) : 255u;
        unsigned int ps_inh = appfw_base ? (unsigned int)*(const unsigned char *)(appfw_base + 0x8333437UL) : 255u;
        snprintf(text, sizeof text,
                 "kind=aperture n=%u visible=%u prev_cp_mp=%u aperture_x100=%u hide=%u x=%u y=%u inh=%u,%u,%u",
                 count, (unsigned int)p[0x2a4], prev_mp,
                 (unsigned int)*(const unsigned short *)(p + 0x2ba),
                 *(const unsigned int *)(p + 0x2bc),
                 *(const unsigned int *)(p + 0x290), *(const unsigned int *)(p + 0x294),
                 ap_inh, ss_inh, ps_inh);
        record("VIRTUAL_LENS_HUD_WIDGET ", text);
    }
    *__errno_location() = saved_errno;
}
void virtual_hud_shutter_enter(unsigned long view) {
    if (!virtual_lens_hud_enabled || view < 0x100000UL || view >= 0x800000000000UL) return;
    int saved_errno = *__errno_location();
    unsigned char *p = (unsigned char *)view;
    unsigned int prev_mp = p[0x2b8];
    p[0x2b8] = 0u;
    virtual_lens_hud_schedule_publish("hud-shutter");
    unsigned int count = __atomic_fetch_add(&virtual_lens_hud_ss_logs, 1u, __ATOMIC_RELAXED);
    if (count < 4u) {
        char text[192];
        snprintf(text, sizeof text,
                 "kind=shutter n=%u visible=%u prev_cp_mp=%u num=%u den=%u x=%u y=%u",
                 count, (unsigned int)p[0x2a4], prev_mp,
                 *(const unsigned int *)(p + 0x2bc), *(const unsigned int *)(p + 0x2c0),
                 *(const unsigned int *)(p + 0x290), *(const unsigned int *)(p + 0x294));
        record("VIRTUAL_LENS_HUD_WIDGET ", text);
    }
    *__errno_location() = saved_errno;
}
void virtual_hud_iso_enter(unsigned long view) {
    if (!virtual_lens_hud_enabled || view < 0x100000UL || view >= 0x800000000000UL) return;
    int saved_errno = *__errno_location();
    unsigned char *p = (unsigned char *)view;
    unsigned int prev_mp = p[0x2c1];
    p[0x2c1] = 0u;
    virtual_lens_hud_schedule_publish("hud-iso");
    unsigned int count = __atomic_fetch_add(&virtual_lens_hud_iso_logs, 1u, __ATOMIC_RELAXED);
    if (count < 4u) {
        char text[192];
        snprintf(text, sizeof text,
                 "kind=iso n=%u visible=%u prev_cp_mp=%u mode=%u flag50=%u x=%u y=%u",
                 count, (unsigned int)p[0x2a4], prev_mp,
                 *(const unsigned int *)(p + 0x2bc), (unsigned int)p[0x2c8],
                 *(const unsigned int *)(p + 0x290), *(const unsigned int *)(p + 0x294));
        record("VIRTUAL_LENS_HUD_WIDGET ", text);
    }
    *__errno_location() = saved_errno;
}
/* ---- Exact appFw dial leaf probes (synced 1:1 with native Sony focus & mode logic) ---- */
static void *virtual_dial_aperture_continue, *virtual_dial_shutter_continue, *virtual_dial_progshift_continue;
static void *virtual_dial_iso_up_continue, *virtual_dial_iso_dn_continue;
static void *virtual_dial_iso_up2_continue, *virtual_dial_iso_dn2_continue;
static void *virtual_pb_read_still_continue, *virtual_pb_create_yc_continue;
static unsigned int virtual_dial_logs;
static void virtual_dial_log(const char *kind, int delta) {
    unsigned int n = __atomic_fetch_add(&virtual_dial_logs, 1u, __ATOMIC_RELAXED);
    if (n < 32u) {
        char text[192];
        snprintf(text, sizeof text, "kind=%s n=%u delta=%d aperture=%u shutter=%u/%u iso_cp=%#x",
                 kind, n, delta,
                 (unsigned int)virtual_lens_hud_current.aperture_x100,
                 (unsigned int)virtual_lens_hud_current.shutter_num,
                 (unsigned int)virtual_lens_hud_current.shutter_den,
                 (unsigned int)virtual_lens_hud_current.iso_cp_byte);
        record("VIRTUAL_LENS_HUD_DIAL ", text);
    }
}
void virtual_dial_aperture_enter(unsigned long ctx, int delta) {
    (void)ctx;
    if (!virtual_lens_hud_enabled || functional_camera_enabled || cp_owned_state_enabled || !delta) return;
    int saved_errno = *__errno_location();
    if (virtual_lens_hud_step_aperture(&virtual_lens_hud_current, delta) == 0) {
        virtual_dial_log("aperture", delta);
        vcmos_post_work(1u);
    }
    *__errno_location() = saved_errno;
}
void virtual_dial_shutter_enter(unsigned long ctx, int delta, unsigned int flag) {
    (void)ctx; (void)flag;
    if (!virtual_lens_hud_enabled || functional_camera_enabled || cp_owned_state_enabled || !delta) return;
    int saved_errno = *__errno_location();
    if (virtual_lens_hud_step_shutter(&virtual_lens_hud_current, delta) == 0) {
        virtual_dial_log("shutter", delta);
        vcmos_post_work(1u);
    }
    *__errno_location() = saved_errno;
}
void virtual_dial_progshift_enter(unsigned long ctx, int delta) {
    (void)ctx;
    if (!virtual_lens_hud_enabled || functional_camera_enabled || cp_owned_state_enabled || !delta) return;
    int saved_errno = *__errno_location();
    if (virtual_lens_hud_program_shift(&virtual_lens_hud_current, delta) == 0) {
        virtual_dial_log("progshift", delta);
        vcmos_post_work(1u);
    }
    *__errno_location() = saved_errno;
}
void virtual_dial_iso_enter(unsigned long ctx, int delta) {
    (void)ctx;
    if (!virtual_lens_hud_enabled || functional_camera_enabled || cp_owned_state_enabled || !delta) return;
    int saved_errno = *__errno_location();
    if (virtual_lens_hud_step_iso(&virtual_lens_hud_current, delta) == 0) {
        virtual_dial_log("iso", delta);
        vcmos_post_work(1u);
    }
    *__errno_location() = saved_errno;
}
static void vcmos_queue_pb_path(const char *path);
void virtual_pb_read_still_enter(unsigned long req, unsigned long resp);
void virtual_pb_create_yc_enter(unsigned long self);
__asm__(
".text\n"
".globl virtual_hud_aperture_trampoline\n"
".type virtual_hud_aperture_trampoline, %function\n"
"virtual_hud_aperture_trampoline:\n"
PROBE_SAVE_ARGS
"    bl virtual_hud_aperture_enter\n"
PROBE_RESTORE_ARGS
"    .inst 0xa9bc7bfd\n"
"    .inst 0x910003fd\n"
"    .inst 0x394a9001\n"
"    .inst 0xa90153f3\n"
"    adrp x16, virtual_hud_aperture_continue\n"
"    ldr x16, [x16, #:lo12:virtual_hud_aperture_continue]\n"
"    br x16\n"
".globl virtual_hud_shutter_trampoline\n"
".type virtual_hud_shutter_trampoline, %function\n"
"virtual_hud_shutter_trampoline:\n"
PROBE_SAVE_ARGS
"    bl virtual_hud_shutter_enter\n"
PROBE_RESTORE_ARGS
"    .inst 0xa9bc7bfd\n"
"    .inst 0x910003fd\n"
"    .inst 0x394a9002\n"
"    .inst 0xa90153f3\n"
"    adrp x16, virtual_hud_shutter_continue\n"
"    ldr x16, [x16, #:lo12:virtual_hud_shutter_continue]\n"
"    br x16\n"
".globl virtual_hud_iso_trampoline\n"
".type virtual_hud_iso_trampoline, %function\n"
"virtual_hud_iso_trampoline:\n"
PROBE_SAVE_ARGS
"    bl virtual_hud_iso_enter\n"
PROBE_RESTORE_ARGS
"    .inst 0xa9bc7bfd\n"
"    .inst 0x910003fd\n"
"    .inst 0x394a9002\n"
"    .inst 0xa90153f3\n"
"    adrp x16, virtual_hud_iso_continue\n"
"    ldr x16, [x16, #:lo12:virtual_hud_iso_continue]\n"
"    br x16\n"
".globl virtual_dial_aperture_trampoline\n"
".type virtual_dial_aperture_trampoline, %function\n"
"virtual_dial_aperture_trampoline:\n"
PROBE_SAVE_ARGS
"    bl virtual_dial_aperture_enter\n"
PROBE_RESTORE_ARGS
"    .inst 0xa9ba7bfd\n"
"    .inst 0xd2800022\n"
"    .inst 0x910003fd\n"
"    .inst 0xf90013f5\n"
"    adrp x16, virtual_dial_aperture_continue\n"
"    ldr x16, [x16, #:lo12:virtual_dial_aperture_continue]\n"
"    br x16\n"
".globl virtual_dial_shutter_trampoline\n"
".type virtual_dial_shutter_trampoline, %function\n"
"virtual_dial_shutter_trampoline:\n"
PROBE_SAVE_ARGS
"    bl virtual_dial_shutter_enter\n"
PROBE_RESTORE_ARGS
"    .inst 0xa9b97bfd\n"
"    .inst 0x910003fd\n"
"    .inst 0xf90013f5\n"
"    .inst 0xaa0003f5\n"
"    adrp x16, virtual_dial_shutter_continue\n"
"    ldr x16, [x16, #:lo12:virtual_dial_shutter_continue]\n"
"    br x16\n"
".globl virtual_dial_progshift_trampoline\n"
".type virtual_dial_progshift_trampoline, %function\n"
"virtual_dial_progshift_trampoline:\n"
PROBE_SAVE_ARGS
"    bl virtual_dial_progshift_enter\n"
PROBE_RESTORE_ARGS
"    .inst 0xa9ba7bfd\n"
"    .inst 0xd2800022\n"
"    .inst 0x910003fd\n"
"    .inst 0xf90013f5\n"
"    adrp x16, virtual_dial_progshift_continue\n"
"    ldr x16, [x16, #:lo12:virtual_dial_progshift_continue]\n"
"    br x16\n"
".globl virtual_dial_iso_up_trampoline\n"
".type virtual_dial_iso_up_trampoline, %function\n"
"virtual_dial_iso_up_trampoline:\n"
PROBE_SAVE_ARGS
"    bl virtual_dial_iso_enter\n"
PROBE_RESTORE_ARGS
"    .inst 0xa9ba7bfd\n"
"    .inst 0xd2800022\n"
"    .inst 0x910003fd\n"
"    .inst 0xf90013f5\n"
"    adrp x16, virtual_dial_iso_up_continue\n"
"    ldr x16, [x16, #:lo12:virtual_dial_iso_up_continue]\n"
"    br x16\n"
".globl virtual_dial_iso_dn_trampoline\n"
".type virtual_dial_iso_dn_trampoline, %function\n"
"virtual_dial_iso_dn_trampoline:\n"
PROBE_SAVE_ARGS
"    bl virtual_dial_iso_enter\n"
PROBE_RESTORE_ARGS
"    .inst 0xa9ba7bfd\n"
"    .inst 0xd2800022\n"
"    .inst 0x910003fd\n"
"    .inst 0xf90013f5\n"
"    adrp x16, virtual_dial_iso_dn_continue\n"
"    ldr x16, [x16, #:lo12:virtual_dial_iso_dn_continue]\n"
"    br x16\n"
".globl virtual_dial_iso_up2_trampoline\n"
".type virtual_dial_iso_up2_trampoline, %function\n"
"virtual_dial_iso_up2_trampoline:\n"
PROBE_SAVE_ARGS
"    bl virtual_dial_iso_enter\n"
PROBE_RESTORE_ARGS
"    .inst 0xa9ba7bfd\n"
"    .inst 0xd2800022\n"
"    .inst 0x910003fd\n"
"    .inst 0xf90013f5\n"
"    adrp x16, virtual_dial_iso_up2_continue\n"
"    ldr x16, [x16, #:lo12:virtual_dial_iso_up2_continue]\n"
"    br x16\n"
".globl virtual_dial_iso_dn2_trampoline\n"
".type virtual_dial_iso_dn2_trampoline, %function\n"
"virtual_dial_iso_dn2_trampoline:\n"
PROBE_SAVE_ARGS
"    bl virtual_dial_iso_enter\n"
PROBE_RESTORE_ARGS
"    .inst 0xa9ba7bfd\n"
"    .inst 0xd2800022\n"
"    .inst 0x910003fd\n"
"    .inst 0xf90013f5\n"
"    adrp x16, virtual_dial_iso_dn2_continue\n"
"    ldr x16, [x16, #:lo12:virtual_dial_iso_dn2_continue]\n"
"    br x16\n"
".globl virtual_pb_read_still_trampoline\n"
".type virtual_pb_read_still_trampoline, %function\n"
"virtual_pb_read_still_trampoline:\n"
PROBE_SAVE_ARGS
"    bl virtual_pb_read_still_enter\n"
PROBE_RESTORE_ARGS
"    .inst 0xd11843ff\n"
"    .inst 0xa9ba7bfd\n"
"    .inst 0x910003fd\n"
"    .inst 0xa90153f3\n"
"    adrp x16, virtual_pb_read_still_continue\n"
"    ldr x16, [x16, #:lo12:virtual_pb_read_still_continue]\n"
"    br x16\n"
".globl virtual_pb_create_yc_trampoline\n"
".type virtual_pb_create_yc_trampoline, %function\n"
"virtual_pb_create_yc_trampoline:\n"
PROBE_SAVE_ARGS
"    bl virtual_pb_create_yc_enter\n"
PROBE_RESTORE_ARGS
"    .inst 0xd12e43ff\n"
"    .inst 0xa9ba7bfd\n"
"    .inst 0x910003fd\n"
"    .inst 0xa90153f3\n"
"    adrp x16, virtual_pb_create_yc_continue\n"
"    ldr x16, [x16, #:lo12:virtual_pb_create_yc_continue]\n"
"    br x16\n"
".globl virtual_pb_enqueue_trampoline\n"
".type virtual_pb_enqueue_trampoline, %function\n"
"virtual_pb_enqueue_trampoline:\n"
PROBE_SAVE_ARGS
"    bl virtual_pb_enqueue_intercept\n"
"    mov w17, w0\n"
PROBE_RESTORE_ARGS
"    cbnz w17, 1f\n"
"    .inst 0xa9bb7bfd\n"
"    .inst 0x910003fd\n"
"    .inst 0xa9025bf5\n"
"    .inst 0xaa0003f5\n"
"    adrp x16, virtual_pb_enqueue_continue\n"
"    ldr x16, [x16, #:lo12:virtual_pb_enqueue_continue]\n"
"    br x16\n"
"1:\n"
"    mov x0, #0\n"
"    ret\n"
".globl virtual_pb_start_playback_trampoline\n"
".type virtual_pb_start_playback_trampoline, %function\n"
"virtual_pb_start_playback_trampoline:\n"
PROBE_SAVE_ARGS
"    bl virtual_pb_start_playback_intercept\n"
"    mov w17, w0\n"
PROBE_RESTORE_ARGS
"    cbnz w17, 1f\n"
"    .inst 0xd112c3ff\n"
"    .inst 0xa9ba7bfd\n"
"    .inst 0x910003fd\n"
"    .inst 0xf9400001\n"
"    adrp x16, virtual_pb_start_playback_continue\n"
"    ldr x16, [x16, #:lo12:virtual_pb_start_playback_continue]\n"
"    br x16\n"
"1:\n"
"    ret\n"
".globl virtual_pb_delete_trampoline\n"
".type virtual_pb_delete_trampoline, %function\n"
"virtual_pb_delete_trampoline:\n"
PROBE_SAVE_ARGS
"    bl virtual_pb_delete_intercept\n"
"    mov w17, w0\n"
PROBE_RESTORE_ARGS
"    cbnz w17, 1f\n"
"    .inst 0xa9ba7bfd\n"
"    .inst 0x910003fd\n"
"    .inst 0xa90153f3\n"
"    .inst 0xaa0003f4\n"
"    adrp x16, virtual_pb_delete_continue\n"
"    ldr x16, [x16, #:lo12:virtual_pb_delete_continue]\n"
"    br x16\n"
"1:\n"
"    ret\n"
".globl virtual_pb_on_exit1_trampoline\n"
".type virtual_pb_on_exit1_trampoline, %function\n"
"virtual_pb_on_exit1_trampoline:\n"
PROBE_SAVE_ARGS
"    bl virtual_pb_on_exit1_enter\n"
PROBE_RESTORE_ARGS
"    .inst 0xa9bd7bfd\n"
"    .inst 0x910003fd\n"
"    .inst 0x394c0800\n"
"    .inst 0xa90153f3\n"
"    adrp x16, virtual_pb_on_exit1_continue\n"
"    ldr x16, [x16, #:lo12:virtual_pb_on_exit1_continue]\n"
"    br x16\n"
".globl virtual_pb_on_exit2_trampoline\n"
".type virtual_pb_on_exit2_trampoline, %function\n"
"virtual_pb_on_exit2_trampoline:\n"
PROBE_SAVE_ARGS
"    bl virtual_pb_on_exit_enter\n"
PROBE_RESTORE_ARGS
"    .inst 0xa9bd7bfd\n"
"    .inst 0x910003fd\n"
"    .inst 0x394c2000\n"
"    .inst 0xa90153f3\n"
"    adrp x16, virtual_pb_on_exit2_continue\n"
"    ldr x16, [x16, #:lo12:virtual_pb_on_exit2_continue]\n"
"    br x16\n"
".globl virtual_pb_on_exit_trampoline\n"
".type virtual_pb_on_exit_trampoline, %function\n"
"virtual_pb_on_exit_trampoline:\n"
PROBE_SAVE_ARGS
"    bl virtual_pb_on_exit_enter\n"
PROBE_RESTORE_ARGS
"    .inst 0xa9bd7bfd\n"
"    .inst 0x910003fd\n"
"    .inst 0x394c2000\n"
"    .inst 0xa90153f3\n"
"    adrp x16, virtual_pb_on_exit_continue\n"
"    ldr x16, [x16, #:lo12:virtual_pb_on_exit_continue]\n"
"    br x16\n"
".globl virtual_clock_ctor_trampoline\n"
".type virtual_clock_ctor_trampoline, %function\n"
"virtual_clock_ctor_trampoline:\n"
PROBE_SAVE_ARGS
"    bl virtual_clock_ctor_enter\n"
PROBE_RESTORE_ARGS
"    .inst 0xa9bd7bfd\n"
"    .inst 0x910003fd\n"
"    .inst 0xa90153f3\n"
"    .inst 0xaa0003f3\n"
"    adrp x16, virtual_clock_ctor_continue\n"
"    ldr x16, [x16, #:lo12:virtual_clock_ctor_continue]\n"
"    br x16\n"
);
static void *virtual_pb_enqueue_continue, *virtual_pb_start_playback_continue, *virtual_pb_delete_continue;
static void *virtual_pb_on_exit1_continue, *virtual_pb_on_exit2_continue, *virtual_pb_on_exit_continue;
static void *virtual_clock_ctor_continue;
extern void virtual_hud_aperture_trampoline(void);
extern void virtual_hud_shutter_trampoline(void);
extern void virtual_hud_iso_trampoline(void);
extern void virtual_dial_aperture_trampoline(void);
extern void virtual_dial_shutter_trampoline(void);
extern void virtual_dial_progshift_trampoline(void);
extern void virtual_dial_iso_up_trampoline(void);
extern void virtual_dial_iso_dn_trampoline(void);
extern void virtual_dial_iso_up2_trampoline(void);
extern void virtual_dial_iso_dn2_trampoline(void);
extern void virtual_pb_read_still_trampoline(void);
extern void virtual_pb_create_yc_trampoline(void);
extern void virtual_pb_enqueue_trampoline(void);
extern void virtual_pb_start_playback_trampoline(void);
extern void virtual_pb_delete_trampoline(void);
extern void virtual_pb_on_exit1_trampoline(void);
extern void virtual_pb_on_exit2_trampoline(void);
extern void virtual_pb_on_exit_trampoline(void);
extern void virtual_clock_ctor_trampoline(void);
static void install_virtual_lens_hud_probes(unsigned long base) {
    if (!same_name(getenv("MENU_VIRTUAL_LENS_HUD"), "1")) return;
    virtual_lens_hud_init_defaults(&virtual_lens_hud_current);
    virtual_lens_hud_enabled = 1;
    virtual_hud_aperture_continue = (void *)(base + 0x181b670UL);
    virtual_hud_shutter_continue = (void *)(base + 0x181d06cUL);
    virtual_hud_iso_continue = (void *)(base + 0x181ca14UL);
    virtual_dial_aperture_continue = (void *)(base + 0x264fdf0UL);
    virtual_dial_shutter_continue = (void *)(base + 0x274b208UL);
    virtual_dial_progshift_continue = (void *)(base + 0x2552148UL);
    virtual_dial_iso_up_continue = (void *)(base + 0x26a85dcUL);
    virtual_dial_iso_dn_continue = (void *)(base + 0x26a86ccUL);
    virtual_dial_iso_up2_continue = (void *)(base + 0x26a64fcUL);
    virtual_dial_iso_dn2_continue = (void *)(base + 0x26a65ecUL);
    virtual_pb_read_still_continue = (void *)(base + 0x357b0d4UL);
    virtual_pb_create_yc_continue = (void *)(base + 0x30418d8UL);
    virtual_pb_enqueue_continue = (void *)(base + 0x3228ed0UL);
    virtual_pb_start_playback_continue = (void *)(base + 0x33d1488UL);
    virtual_pb_delete_continue = (void *)(base + 0x24d1a54UL);
    virtual_pb_on_exit1_continue = (void *)(base + 0x224ef54UL);
    virtual_pb_on_exit2_continue = (void *)(base + 0x2250138UL);
    virtual_pb_on_exit_continue = (void *)(base + 0x22518e4UL);
    virtual_clock_ctor_continue = (void *)(base + 0x3109984UL);
    int rc_ap = arm_entry_probe(base + 0x181b660UL,
        (const unsigned int[4]){0xa9bc7bfd, 0x910003fd, 0x394a9001, 0xa90153f3},
        (void *)virtual_hud_aperture_trampoline, virtual_hud_aperture_continue,
        "view_mp_aperture 0x181b660");
    int rc_ss = arm_entry_probe(base + 0x181d05cUL,
        (const unsigned int[4]){0xa9bc7bfd, 0x910003fd, 0x394a9002, 0xa90153f3},
        (void *)virtual_hud_shutter_trampoline, virtual_hud_shutter_continue,
        "view_mp_shutter_speed 0x181d05c");
    int rc_iso = arm_entry_probe(base + 0x181ca04UL,
        (const unsigned int[4]){0xa9bc7bfd, 0x910003fd, 0x394a9002, 0xa90153f3},
        (void *)virtual_hud_iso_trampoline, virtual_hud_iso_continue,
        "view_mp_iso_sensitivity 0x181ca04");
    const unsigned int std_cmd_pro[4] = {0xa9ba7bfd, 0xd2800022, 0x910003fd, 0xf90013f5};
    int rc_dap = arm_entry_probe(base + 0x264fde0UL, std_cmd_pro,
        (void *)virtual_dial_aperture_trampoline, virtual_dial_aperture_continue,
        "dial_aperture 0x264fde0");
    int rc_dss = arm_entry_probe(base + 0x274b1f8UL,
        (const unsigned int[4]){0xa9b97bfd, 0x910003fd, 0xf90013f5, 0xaa0003f5},
        (void *)virtual_dial_shutter_trampoline, virtual_dial_shutter_continue,
        "dial_shutter 0x274b1f8");
    int rc_dps = arm_entry_probe(base + 0x2552138UL, std_cmd_pro,
        (void *)virtual_dial_progshift_trampoline, virtual_dial_progshift_continue,
        "dial_progshift 0x2552138");
    int rc_di1 = arm_entry_probe(base + 0x26a85ccUL, std_cmd_pro,
        (void *)virtual_dial_iso_up_trampoline, virtual_dial_iso_up_continue,
        "dial_iso_up 0x26a85cc");
    int rc_di2 = arm_entry_probe(base + 0x26a86bcUL, std_cmd_pro,
        (void *)virtual_dial_iso_dn_trampoline, virtual_dial_iso_dn_continue,
        "dial_iso_dn 0x26a86bc");
    int rc_di3 = arm_entry_probe(base + 0x26a64ecUL, std_cmd_pro,
        (void *)virtual_dial_iso_up2_trampoline, virtual_dial_iso_up2_continue,
        "dial_iso_up2 0x26a64ec");
    int rc_di4 = arm_entry_probe(base + 0x26a65dcUL, std_cmd_pro,
        (void *)virtual_dial_iso_dn2_trampoline, virtual_dial_iso_dn2_continue,
        "dial_iso_dn2 0x26a65dc");
    int rc_pbr = arm_entry_probe(base + 0x357b0c4UL,
        (const unsigned int[4]){0xd11843ff, 0xa9ba7bfd, 0x910003fd, 0xa90153f3},
        (void *)virtual_pb_read_still_trampoline, virtual_pb_read_still_continue,
        "pb_read_still 0x357b0c4");
    int rc_pby = arm_entry_probe(base + 0x30418c8UL,
        (const unsigned int[4]){0xd12e43ff, 0xa9ba7bfd, 0x910003fd, 0xa90153f3},
        (void *)virtual_pb_create_yc_trampoline, virtual_pb_create_yc_continue,
        "pb_create_yc 0x30418c8");
    int rc_pbe = arm_entry_probe(base + 0x3228ec0UL,
        (const unsigned int[4]){0xa9bb7bfd, 0x910003fd, 0xa9025bf5, 0xaa0003f5},
        (void *)virtual_pb_enqueue_trampoline, virtual_pb_enqueue_continue,
        "pb_enqueue_0x30 0x3228ec0");
    int rc_pbs = arm_entry_probe(base + 0x33d1478UL,
        (const unsigned int[4]){0xd112c3ff, 0xa9ba7bfd, 0x910003fd, 0xf9400001},
        (void *)virtual_pb_start_playback_trampoline, virtual_pb_start_playback_continue,
        "pb_start_playback 0x33d1478");
    int rc_pbd = arm_entry_probe(base + 0x24d1a44UL,
        (const unsigned int[4]){0xa9ba7bfd, 0x910003fd, 0xa90153f3, 0xaa0003f4},
        (void *)virtual_pb_delete_trampoline, virtual_pb_delete_continue,
        "pb_delete_0x62 0x24d1a44");
    int rc_pbx1 = arm_entry_probe(base + 0x224ef44UL,
        (const unsigned int[4]){0xa9bd7bfd, 0x910003fd, 0x394c0800, 0xa90153f3},
        (void *)virtual_pb_on_exit1_trampoline, virtual_pb_on_exit1_continue,
        "pb_on_exit1 0x224ef44");
    int rc_pbx2 = arm_entry_probe(base + 0x2250128UL,
        (const unsigned int[4]){0xa9bd7bfd, 0x910003fd, 0x394c2000, 0xa90153f3},
        (void *)virtual_pb_on_exit2_trampoline, virtual_pb_on_exit2_continue,
        "pb_on_exit2 0x2250128");
    int rc_pbx3 = arm_entry_probe(base + 0x22518d4UL,
        (const unsigned int[4]){0xa9bd7bfd, 0x910003fd, 0x394c2000, 0xa90153f3},
        (void *)virtual_pb_on_exit_trampoline, virtual_pb_on_exit_continue,
        "pb_on_exit3 0x22518d4");
    int rc_pbx = rc_pbx1 ? rc_pbx1 : (rc_pbx2 ? rc_pbx2 : rc_pbx3);
    int rc_clk = arm_entry_probe(base + 0x3109974UL,
        (const unsigned int[4]){0xa9bd7bfd, 0x910003fd, 0xa90153f3, 0xaa0003f3},
        (void *)virtual_clock_ctor_trampoline, virtual_clock_ctor_continue,
        "seq_clock_ctor 0x3109974");
    char text[384];
    snprintf(text, sizeof text,
             "enabled=1 rc_ap=%d rc_ss=%d rc_iso=%d dial_rc=%d,%d,%d,%d,%d,%d,%d pb_rc=%d,%d,%d,%d,%d,%d,%d pbx_rc=%d,%d,%d aperture=%u shutter=%u/%u iso_cp=%#x virtual_lens_model=1",
             rc_ap, rc_ss, rc_iso, rc_dap, rc_dss, rc_dps, rc_di1, rc_di2, rc_di3, rc_di4, rc_pbr, rc_pby,
             rc_pbe, rc_pbs, rc_pbd, rc_pbx, rc_clk, rc_pbx1, rc_pbx2, rc_pbx3,
             (unsigned int)virtual_lens_hud_current.aperture_x100,
             (unsigned int)virtual_lens_hud_current.shutter_num,
             (unsigned int)virtual_lens_hud_current.shutter_den,
             (unsigned int)virtual_lens_hud_current.iso_cp_byte);
    unlink(VIRTUAL_PLAYBACK_FRAME_PATH);
    unlink(VIRTUAL_PLAYBACK_BG_PATH);
    record("VIRTUAL_LENS_HUD_ARMED ", text);
}
/* ---- Software virtual CMOS capture, real sidb registration, and native Playback bg ----
 * Uses ONE persistent worker thread (pipe-woken) and never mutates App32 key codes.
 * Software virtual model only: physical CP/ISP is not involved. */
static unsigned int vcmos_ops_bound, vcmos_mpr_bound, vcmos_blink_seq, vcmos_pb_bg_seq;
static unsigned int vcmos_worker_state, vcmos_work_flags, vcmos_wake_notified;
static unsigned int vcmos_in_apo_sleep, vcmos_wake_in_progress;
static unsigned int apo_saved_media_valid, apo_saved_m1, apo_saved_m2, apo_saved_s110;
static unsigned char apo_saved_s3a8, apo_saved_s3c8;
static long vcmos_wake_started_sec, vcmos_last_mss_reload_sec;
static int vcmos_wake_pipe[2] = {-1, -1};
static unsigned char vcmos_pb_path_lock;
static char vcmos_pb_req_path[264];
static int vcmos_auto_wake_enabled(void) {
    const char *v = getenv("MENU_AUTO_WAKE");
    return !v || !same_name(v, "0");
}
static void apo_snapshot_live_media_state(void) {
    if (!appfw_base) return;
    unsigned char s3a8 = *(const volatile unsigned char *)(appfw_base + 0x7e5d3a8UL);
    if (!s3a8) return;
    apo_saved_s3a8 = s3a8;
    apo_saved_s3c8 = *(const volatile unsigned char *)(appfw_base + 0x7e5d3c8UL);
    apo_saved_m1 = *(const volatile unsigned int *)(appfw_base + 0x7e5d0f8UL + 40UL);
    apo_saved_m2 = *(const volatile unsigned int *)(appfw_base + 0x7e5d0f8UL + 152UL);
    apo_saved_s110 = *(const volatile unsigned int *)(appfw_base + 0x7efd110UL);
    __atomic_store_n(&apo_saved_media_valid, 1u, __ATOMIC_RELEASE);
}
static unsigned int apo_boot_evt_wrapper(unsigned long ctrl) {
    if (!appfw_base) return 1u;
    int saved_errno = *__errno_location();
    unsigned int sl = __atomic_load_n(&vcmos_in_apo_sleep, __ATOMIC_ACQUIRE);
    unsigned int wk = __atomic_load_n(&vcmos_wake_in_progress, __ATOMIC_ACQUIRE);
    volatile unsigned int *s498 = (volatile unsigned int *)(appfw_base + 0x7e5d498UL);
    volatile unsigned int *ck = (volatile unsigned int *)(appfw_base + 0x7e5df08UL);
    const volatile unsigned int *dt = (const volatile unsigned int *)(appfw_base + 0x7e5df40UL);
    volatile unsigned char *clk = (volatile unsigned char *)(appfw_base + 0x7eda8d0UL);
    volatile unsigned char *s3a8 = (volatile unsigned char *)(appfw_base + 0x7e5d3a8UL);
    volatile unsigned char *s3c8 = (volatile unsigned char *)(appfw_base + 0x7e5d3c8UL);
    volatile unsigned int *m1 = (volatile unsigned int *)(appfw_base + 0x7e5d0f8UL + 40UL);
    volatile unsigned int *m2 = (volatile unsigned int *)(appfw_base + 0x7e5d0f8UL + 152UL);
    volatile unsigned int *s110 = (volatile unsigned int *)(appfw_base + 0x7efd110UL);
    const volatile unsigned int *s050 = (const volatile unsigned int *)(appfw_base + 0x7e5c050UL);
    const volatile unsigned int *s71f00 = (const volatile unsigned int *)(appfw_base + 0x7e71f00UL);
    unsigned int saved_s498 = *s498;
    unsigned int pre_s3a8 = *s3a8, pre_s3c8 = *s3c8, pre_m1 = *m1, pre_m2 = *m2, pre_s110 = *s110;
    int warm_resume = (sl || wk) ? 1 : 0;
    if (warm_resume) {
        /* Cold boot's sequence_boot (0x2a) leaves Group 0 parked in its post-promise
         * CameraBackground tail. On APO1 wake-up, process_power_on (0x209dd68) would
         * otherwise see s498==0 && s428==0 and re-enqueue sequence_boot at 0x272ffa4,
         * deadlocking on EventWaiter::wait (0x272ffb0). Taking process_power_on's own
         * warm-resume branch (s498!=0) syncs camera state without re-running 0x2a.
         * Also restore pre-sleep media readiness flags cleared by scr0039_shutdown
         * (0x2743ef0) because the virtual SD card never unmounted during APO1 sleep,
         * allowing rep_boot_controller::can_open_next_screen (0x205eecc) to advance
         * immediately into rep_shooting -> scr0132_0001. */
        *s498 = 1u;
        if (*ck != 0x1bu) *ck = 0x1bu;
        if (*dt != 2u) *clk = 0u;
        if (__atomic_load_n(&apo_saved_media_valid, __ATOMIC_ACQUIRE)) {
            if (!*s3a8 && apo_saved_s3a8) *s3a8 = apo_saved_s3a8;
            if (!*s3c8 && apo_saved_s3c8) *s3c8 = apo_saved_s3c8;
            if (*m1 != apo_saved_m1 && (apo_saved_m1 == 1u || apo_saved_m1 == 2u)) *m1 = apo_saved_m1;
            if (*m2 != apo_saved_m2 && (apo_saved_m2 == 1u || apo_saved_m2 == 2u)) *m2 = apo_saved_m2;
            if (*s110 != 0u && apo_saved_s110 == 0u) *s110 = 0u;
        }
    }
    *__errno_location() = saved_errno;
    void (*fn_key)(void *, int) = (void (*)(void *, int))(appfw_base + 0x188f3f8UL);
    void (*fn_pon)(void *) = (void (*)(void *))(appfw_base + 0x209dd68UL);
    void *key_obj = *(void **)(ctrl + 392UL);
    if (key_obj) fn_key(key_obj, 0);
    fn_pon((void *)ctrl);
    if (warm_resume) {
        *s498 = saved_s498;
        saved_errno = *__errno_location();
        char text[224];
        snprintf(text, sizeof text,
                 "warm_resume=1 dt=%u clk=%u pre=[%u,%u,%u,%u,%u] post=[%u,%u,%u,%u,%u] s050=%u s71f=%u saved=%u",
                 *dt, (unsigned int)*clk,
                 pre_s3a8, pre_s3c8, pre_m1, pre_m2, pre_s110,
                 (unsigned int)*s3a8, (unsigned int)*s3c8, *m1, *m2, *s110,
                 *s050, *s71f00, __atomic_load_n(&apo_saved_media_valid, __ATOMIC_ACQUIRE));
        record("APO_BOOT_WARM_RESUME_DONE ", text);
        *__errno_location() = saved_errno;
    }
    return 1u;
}
static void install_apo_wake_probes(unsigned long base) {
    if (!vcmos_auto_wake_enabled()) return;
    int r1 = arm_entry_probe(base + 0x209f300UL,
        (const unsigned int[4]){0xa9be7bfd, 0x52800001, 0x910003fd, 0xf9000bf3},
        (void *)apo_boot_evt_wrapper, (void *)(base + 0x209f310UL), "apo_boot_evt 0x209f300");
    char text[64];
    snprintf(text, sizeof text, "evt=%d", r1);
    record("APO_WAKE_PROBES_ARMED ", text);
}
static long vcmos_mono_sec(void) {
    long mono[2] = {0, 0};
    return syscall(113, 1, mono) == 0 ? mono[0] : 0L;
}
static struct virtual_cmos_fsys_ops vcmos_ops;
struct vcmos_mpr_ops {
    void (*rec_clear)(void *);
    int (*issue_uid)(unsigned int, unsigned int *, int);
    int (*sidb_update)(unsigned int, const void *, int, int);
    int (*sidb_flush)(unsigned int);
    int (*sidb_select)(unsigned int, unsigned int, void *, int);
    unsigned int (*set_at)(const void *, unsigned int);
    int (*get_record_info)(unsigned int, const char *, void *, int);
    unsigned int (*get_media_id)(void *, char);
    unsigned int (*get_slot_id)(void *, char);
    void *g_msidconv;
};
static struct vcmos_mpr_ops vcmos_mpr;
static void vcmos_resolve_handle(void *handle) {
    if (!real_dlsym) return;
    struct virtual_cmos_fsys_ops cand;
    cand.get_mount_drives = real_dlsym(handle, "Fsys_GetMountDrives");
    cand.mkdir_fn = real_dlsym(handle, "Fsys_Mkdir");
    cand.open_fn = real_dlsym(handle, "Fsys_Open");
    cand.write_fn = real_dlsym(handle, "Fsys_Write");
    cand.read_fn = real_dlsym(handle, "Fsys_Read");
    cand.flush_fn = real_dlsym(handle, "Fsys_Flush");
    cand.close_fn = real_dlsym(handle, "Fsys_Close");
    cand.remove_fn = real_dlsym(handle, "Fsys_Remove");
    cand.flush_volume_fn = real_dlsym(handle, "Fsys_FlushVolume");
    if (cand.get_mount_drives && cand.mkdir_fn && cand.open_fn && cand.write_fn &&
        cand.read_fn && cand.flush_fn && cand.close_fn && cand.remove_fn && cand.flush_volume_fn) {
        vcmos_ops = cand;
        __atomic_store_n(&vcmos_ops_bound, 1u, __ATOMIC_RELEASE);
        record("VIRTUAL_CMOS_FSYS_BOUND ", "libInfraFsys ops resolved");
    }
}
static void vcmos_resolve(void) {
    if (__atomic_load_n(&vcmos_ops_bound, __ATOMIC_ACQUIRE)) return;
    if (real_dlopen) {
        void *h = real_dlopen("libInfraFsys.so", 6 /* RTLD_NOW | RTLD_NOLOAD */);
        if (!h) h = real_dlopen("/usr/lib/libInfraFsys.so", 6);
        if (h) vcmos_resolve_handle(h);
    }
    if (!__atomic_load_n(&vcmos_ops_bound, __ATOMIC_ACQUIRE)) vcmos_resolve_handle((void *)-1);
    if (!__atomic_load_n(&vcmos_ops_bound, __ATOMIC_ACQUIRE)) vcmos_resolve_handle((void *)0);
}
static void vcmos_resolve_mpr_handle(void *handle) {
    if (!real_dlsym || !handle) return;
    struct vcmos_mpr_ops cand;
    __builtin_memset(&cand, 0, sizeof cand);
    cand.rec_clear = real_dlsym(handle, "_ZN4sidb10recordInfo5clearEv");
    cand.issue_uid = real_dlsym(handle, "_ZN4sidb13IssueUniqueIdEjPjb");
    cand.sidb_update = real_dlsym(handle, "_ZN4sidb6UpdateEjRKNS_10recordInfoEbb");
    cand.sidb_flush = real_dlsym(handle, "_ZN4sidb5FlushEj");
    cand.sidb_select = real_dlsym(handle, "_ZN4sidb6SelectEjjPNS_10recordInfoEb");
    cand.set_at = real_dlsym(handle, "_ZNK4sidb3set2atEj");
    cand.get_record_info = real_dlsym(handle, "_ZN3mpr9stillplay13getRecordInfoEjPKcPN4sidb10recordInfoEb");
    cand.get_media_id = real_dlsym(handle, "_ZN3mpr8msidconv25GetMediaIDFromDriveLetterEc");
    cand.get_slot_id = real_dlsym(handle, "_ZN3mpr8msidconv24GetSlotIDFromDriveLetterEc");
    cand.g_msidconv = real_dlsym(handle, "_ZN3mpr10g_msidconvE");
    if (cand.rec_clear && cand.issue_uid && cand.sidb_update && cand.sidb_flush &&
        cand.sidb_select && cand.set_at && cand.get_media_id && cand.get_slot_id && cand.g_msidconv) {
        vcmos_mpr = cand;
        __atomic_store_n(&vcmos_mpr_bound, 1u, __ATOMIC_RELEASE);
        record("VIRTUAL_CMOS_MPR_BOUND ", "libmpr sidb ops resolved");
    }
}
static void vcmos_resolve_mpr(void) {
    if (__atomic_load_n(&vcmos_mpr_bound, __ATOMIC_ACQUIRE)) return;
    if (real_dlopen) {
        void *h = real_dlopen("libmpr.so", 6 /* RTLD_NOW | RTLD_NOLOAD */);
        if (!h) h = real_dlopen("/usr/lib/libmpr.so", 6);
        if (h) vcmos_resolve_mpr_handle(h);
    }
}
static int vcmos_ops_ready(void) {
    if (!__atomic_load_n(&vcmos_ops_bound, __ATOMIC_ACQUIRE)) vcmos_resolve();
    return __atomic_load_n(&vcmos_ops_bound, __ATOMIC_ACQUIRE) != 0;
}
static int vcmos_mpr_ready(void) {
    if (!__atomic_load_n(&vcmos_mpr_bound, __ATOMIC_ACQUIRE)) vcmos_resolve_mpr();
    return __atomic_load_n(&vcmos_mpr_bound, __ATOMIC_ACQUIRE) != 0;
}
static void vcmos_register_sidb(const struct virtual_cmos_capture_result *result) {
    if (!result || !result->path[0] || !vcmos_mpr_ready()) return;
    char drive = result->path[0];
    unsigned int media_id = vcmos_mpr.get_media_id(vcmos_mpr.g_msidconv, drive);
    unsigned int slot_id = vcmos_mpr.get_slot_id(vcmos_mpr.g_msidconv, drive);
    unsigned char *rec = malloc(2048);
    if (!rec) return;
    __builtin_memset(rec, 0, 2048);
    vcmos_mpr.rec_clear(rec);
    int getrec_rc = -999;
    if (vcmos_mpr.get_record_info && slot_id <= 3u) {
        getrec_rc = vcmos_mpr.get_record_info(slot_id, result->path, rec, 0);
    }
    /* Ensure mandatory DCF/STILL fields match Sony sidb::recordInfo layout (libmpr.so 0x9be90..0x9c028). */
    *(unsigned int *)(rec + 0x000) = 1u; /* STILL */
    if (!*(unsigned short *)(rec + 0x00e)) {
        *(unsigned short *)(rec + 0x00c) = 0u;
        *(unsigned short *)(rec + 0x00e) = 2026u;
        rec[0x010] = 11u; rec[0x011] = 22u;
        rec[0x012] = 12u; rec[0x013] = 0u; rec[0x014] = (unsigned char)(result->file_number % 60u);
        *(unsigned short *)(rec + 0x016) = 0u;
    }
    *(unsigned short *)(rec + 0x018) = 100u; /* 100MSDCF */
    *(unsigned short *)(rec + 0x01a) = (unsigned short)(result->file_number & 0xffffu);
    rec[0x01c] = 1u;
    rec[0x0c0] = 1u; /* jpgExist */
    snprintf((char *)(rec + 0x0c1), 262u, "%s", result->path);
    unsigned int uid = 0xffffffffu;
    int uid_rc = -1;
    int upd_rc = -1;
    int flush_rc = -1;
    if (media_id != 0xffffffffu) {
        uid_rc = vcmos_mpr.issue_uid(media_id, &uid, 1);
        if (uid_rc == 0) {
            *(unsigned int *)(rec + 0x004) = uid;
            upd_rc = vcmos_mpr.sidb_update(0xffffffffu, rec, 1, 1);
            if (upd_rc == 0) flush_rc = vcmos_mpr.sidb_flush(media_id);
        }
    }
    free(rec);
    char text[240];
    snprintf(text, sizeof text,
             "drive=%c media=%#x slot=%u getrec_rc=%d uid_rc=%d uid=%#x upd_rc=%d flush_rc=%d path=%s",
             drive, media_id, slot_id, getrec_rc, uid_rc, uid, upd_rc, flush_rc, result->path);
    record("VIRTUAL_CMOS_SIDB_REGISTER ", text);
}
static void vcmos_queue_pb_path(const char *path) {
    if (!path || !path[0]) return;
    while (__atomic_test_and_set(&vcmos_pb_path_lock, __ATOMIC_ACQUIRE)) {}
    snprintf(vcmos_pb_req_path, sizeof vcmos_pb_req_path, "%s", path);
    __atomic_clear(&vcmos_pb_path_lock, __ATOMIC_RELEASE);
    vcmos_post_work(4u);
}
void virtual_pb_read_still_enter(unsigned long req, unsigned long resp) {
    (void)resp;
    if (!virtual_lens_hud_enabled || functional_camera_enabled || cp_owned_state_enabled) return;
    if (!req || req < 0x100000UL || req >= 0x800000000000UL) return;
    int saved_errno = *__errno_location();
    unsigned int index = *(const unsigned int *)(req + 8UL);
    unsigned int dataset = *(const unsigned int *)(req + 20UL);
    char path[264] = "";
    unsigned int uid = 0xffffffffu;
    int sel_rc = -999;
    if (appfw_base && vcmos_mpr_ready()) {
        void *(*get_set)(unsigned int) = (void *(*)(unsigned int))(appfw_base + 0x355513cUL);
        void *set = get_set(dataset);
        if (set) {
            uid = vcmos_mpr.set_at(set, index);
            unsigned char *rec = malloc(2048);
            if (rec) {
                __builtin_memset(rec, 0, 2048);
                vcmos_mpr.rec_clear(rec);
                sel_rc = vcmos_mpr.sidb_select(0xffffffffu, uid, rec, 1);
                if (sel_rc == 0 && rec[0x0c0] && rec[0x0c1]) {
                    snprintf(path, sizeof path, "%.260s", (const char *)(rec + 0x0c1));
                    if (__atomic_load_n(&vcmos_in_playback_screen, __ATOMIC_ACQUIRE)) {
                        vcmos_queue_pb_path(path);
                    }
                }
                free(rec);
            }
        }
    }
    char text[256];
    snprintf(text, sizeof text, "index=%u dataset=%u uid=%#x sel_rc=%d path=%s",
             index, dataset, uid, sel_rc, path[0] ? path : "(none)");
    record("VIRTUAL_CMOS_NATIVE_PLAY_READ ", text);
    *__errno_location() = saved_errno;
}
void virtual_pb_create_yc_enter(unsigned long self) {
    if (!virtual_lens_hud_enabled || functional_camera_enabled || cp_owned_state_enabled) return;
    if (!self || self < 0x100000UL || self >= 0x800000000000UL) return;
    int saved_errno = *__errno_location();
    unsigned int ctype = *(const unsigned int *)(self + 0UL);
    unsigned int index = *(const unsigned int *)(self + 8UL);
    unsigned int dataset = *(const unsigned int *)(self + 5332UL);
    char text[160];
    snprintf(text, sizeof text, "ctype=%u index=%u dataset=%u", ctype, index, dataset);
    record("VIRTUAL_CMOS_NATIVE_CREATE_YC ", text);
    *__errno_location() = saved_errno;
}
static unsigned char vcmos_pb_param_lock;
static unsigned int vcmos_pb_param[4];
int virtual_pb_enqueue_intercept(unsigned long mgr, unsigned int seq_id, unsigned long param_ptr) {
    (void)mgr;
    if (!virtual_lens_hud_enabled || functional_camera_enabled || cp_owned_state_enabled) return 0;
    if (seq_id != 0x30u || !appfw_base || !param_ptr || param_ptr < 0x100000UL || param_ptr >= 0x800000000000UL)
        return 0;
    int saved_errno = *__errno_location();
    const unsigned int *src = (const unsigned int *)param_ptr;
    while (__atomic_test_and_set(&vcmos_pb_param_lock, __ATOMIC_ACQUIRE)) {}
    vcmos_pb_param[0] = src[0];
    vcmos_pb_param[1] = src[1];
    vcmos_pb_param[2] = src[2];
    vcmos_pb_param[3] = 0;
    __atomic_clear(&vcmos_pb_param_lock, __ATOMIC_RELEASE);
    char text[160];
    snprintf(text, sizeof text, "seq=0x%x tid=%ld p=[%#x,%#x,%#x] virtual_playback_dispatch=1 original_CP=0",
             seq_id, syscall(178), src[0], src[1], src[2]);
    record("VIRTUAL_CMOS_NATIVE_PB_ENQUEUE ", text);
    vcmos_post_work(8u);
    *__errno_location() = saved_errno;
    return 1;
}
int virtual_pb_start_playback_intercept(unsigned long obj_addr) {
    if (!virtual_lens_hud_enabled || functional_camera_enabled || cp_owned_state_enabled) return 0;
    if (!appfw_base || !obj_addr || obj_addr < 0x100000UL || obj_addr >= 0x800000000000UL) return 0;
    int saved_errno = *__errno_location();
    const char *jpg_path = (const char *)(obj_addr + 0x193UL);
    int bg_rc = -1;
    unsigned int seq = 0;
    if (jpg_path[0] && vcmos_ops_ready()) {
        seq = __atomic_add_fetch(&vcmos_pb_bg_seq, 1u, __ATOMIC_RELAXED);
        unsigned char *shm_bg = fast_shm_playback_bg_ptr();
        if (shm_bg) {
            bg_rc = virtual_cmos_decode_playback_rgb(&vcmos_ops, jpg_path, shm_bg);
            if (bg_rc == 0) {
                __atomic_store_n(&vcmos_pb_bg_active, 1u, __ATOMIC_RELEASE);
                fast_shm_set_playback_bg(1);
            }
        } else {
            bg_rc = virtual_cmos_render_playback_bg(&vcmos_ops, jpg_path, VIRTUAL_PLAYBACK_BG_PATH, seq);
            if (bg_rc == 0) __atomic_store_n(&vcmos_pb_bg_active, 1u, __ATOMIC_RELEASE);
        }
    }
    char text[256];
    snprintf(text, sizeof text, "tid=%ld bg_rc=%d seq=%u path=%.160s ok=%d virtual_decode=1 original_CP=0",
             syscall(178), bg_rc, seq, jpg_path[0] ? jpg_path : "(empty)", bg_rc == 0 ? 1 : 0);
    record("VIRTUAL_CMOS_NATIVE_PB_START ", text);
    /* Set sequence_playback displayability status (obj+3024 -> model 0x285c16c+2936):
     * 0 = playable still (opens native scr7102_0001_still / 0002 / 0003), 4 = unable to display.
     * Set obj+120 (recorded aspect marker enum -> 0x2d47314 -> prop 0x25c4) to 6 (Off/None);
     * leaving 0 maps to 1:1 Aspect Marker and makes scr7102_0001_still draw 80% dark sidebars. */
    *(unsigned int *)(obj_addr + 120UL) = 6u;
    *(unsigned int *)(obj_addr + 3024UL) = (bg_rc == 0) ? 0u : 4u;
    /* Complete Sony's own sequence_playback::start_playback_exit(obj, ok) to publish real EXIF/OSD
     * metadata and emit MODEL_PLAY_START_OK, opening native scr7102_0001_still. */
    void (*start_pb_exit)(void *, int) = (void (*)(void *, int))(appfw_base + 0x33ce72cUL);
    start_pb_exit((void *)obj_addr, bg_rc == 0 ? 1 : 0);
    *__errno_location() = saved_errno;
    return 1;
}
int virtual_pb_delete_intercept(unsigned long param_ptr, unsigned int sync_flag, unsigned long cb_ptr) {
    (void)param_ptr; (void)sync_flag; (void)cb_ptr;
    if (!virtual_lens_hud_enabled || functional_camera_enabled || cp_owned_state_enabled) return 0;
    if (!appfw_base) return 0;
    int saved_errno = *__errno_location();
    if (__atomic_exchange_n(&vcmos_pb_bg_active, 0u, __ATOMIC_ACQ_REL)) {
        if (fast_shm_is_active()) fast_shm_set_playback_bg(0);
        else unlink(VIRTUAL_PLAYBACK_BG_PATH);
    }
    char text[128];
    snprintf(text, sizeof text, "seq=0x62 tid=%ld sync=%u native_delete_dispatch=1 original_CP=0",
             syscall(178), sync_flag);
    record("VIRTUAL_CMOS_NATIVE_DELETE_ENQUEUE ", text);
    vcmos_post_work(128u);
    *__errno_location() = saved_errno;
    return 1;
}
static void virtual_pb_on_exit_clear_flag(unsigned long self, unsigned long offset) {
    if (!virtual_lens_hud_enabled || functional_camera_enabled || cp_owned_state_enabled) return;
    if (!self || self < 0x100000UL || self >= 0x800000000000UL) return;
    unsigned char *s1_exit_flag = (unsigned char *)(self + offset);
    if (*s1_exit_flag) {
        int saved_errno = *__errno_location();
        *s1_exit_flag = 0u;
        char text[96];
        snprintf(text, sizeof text, "cleared rep_playback+%lu S1-skip flag for clean shooting exit", offset);
        record("VIRTUAL_CMOS_PB_EXIT_NORMALIZED ", text);
        *__errno_location() = saved_errno;
    }
}
void virtual_pb_on_exit1_enter(unsigned long self) {
    virtual_pb_on_exit_clear_flag(self, 770UL);
}
void virtual_pb_on_exit_enter(unsigned long self) {
    virtual_pb_on_exit_clear_flag(self, 776UL);
}
static unsigned char vcmos_clock_param_lock;
static unsigned int vcmos_clock_param[6];
void virtual_clock_ctor_enter(unsigned long self, unsigned long param_ptr) {
    (void)self;
    if (!virtual_lens_hud_enabled || functional_camera_enabled || cp_owned_state_enabled) return;
    if (!param_ptr || param_ptr < 0x100000UL || param_ptr >= 0x800000000000UL) return;
    int saved_errno = *__errno_location();
    const unsigned int *src = (const unsigned int *)param_ptr;
    unsigned int cmd = src[0];
    int handled = (cmd == 0u || cmd == 2u) ? 1 : 0;
    if (handled) {
        while (__atomic_test_and_set(&vcmos_clock_param_lock, __ATOMIC_ACQUIRE)) {}
        for (int i = 0; i < 6; ++i) vcmos_clock_param[i] = src[i];
        __atomic_clear(&vcmos_clock_param_lock, __ATOMIC_RELEASE);
    }
    char text[160];
    snprintf(text, sizeof text, "seq=0x83 cmd=%u handled=%d tid=%ld virtual_clock_dispatch=1 original_CP=0",
             cmd, handled, syscall(178));
    record("VIRTUAL_CMOS_CLOCK_SEQ_ENQUEUE ", text);
    if (handled) vcmos_post_work(256u);
    *__errno_location() = saved_errno;
}
static void vcmos_touch_blink(void) {
    if (fast_shm_is_active()) {
        fast_shm_touch_blink();
        return;
    }
    unsigned int seq = __atomic_add_fetch(&vcmos_blink_seq, 1u, __ATOMIC_RELAXED);
    char tmp[64], buf[32];
    int n = snprintf(tmp, sizeof tmp, "%s.%u", VIRTUAL_SHUTTER_BLINK_PATH, seq);
    if (n <= 0 || n >= (int)sizeof tmp) return;
    int fd = open(tmp, 1 | 0x40 | 0x200 | 0x8000, 0600 /* aarch64 O_WRONLY|O_CREAT|O_TRUNC|O_NOFOLLOW */);
    if (fd < 0) return;
    int m = snprintf(buf, sizeof buf, "%u\n", seq);
    if (m > 0 && write(fd, buf, (unsigned long)m) < 0) { /* marker only */ }
    close(fd);
    if (rename(tmp, VIRTUAL_SHUTTER_BLINK_PATH) != 0) unlink(tmp);
}
static void *vcmos_worker_main(void *arg) {
    (void)arg;
    for (;;) {
        char drain[32];
        if (read(vcmos_wake_pipe[0], drain, sizeof drain) <= 0) {
            if (*__errno_location() == 4 /* EINTR */) continue;
            break;
        }
        __atomic_store_n(&vcmos_wake_notified, 0u, __ATOMIC_RELEASE);
        for (;;) {
            unsigned int flags = __atomic_exchange_n(&vcmos_work_flags, 0u, __ATOMIC_ACQ_REL);
            if (!flags) break;
            if (flags & 1u) {
                virtual_lens_hud_publish_state("dial");
            }
            if (flags & 2u) {
                if (!vcmos_ops_ready()) {
                    record("VIRTUAL_CMOS_FAULT ", "Fsys ops unresolved; no capture");
                } else {
                    struct virtual_lens_hud_state hud_snap = virtual_lens_hud_current;
                    struct virtual_cmos_capture_result result;
                    __builtin_memset(&result, 0, sizeof result);
                    int rc = virtual_cmos_capture_to_sd(&vcmos_ops, VIRTUAL_CMOS_CUSTOM_RGB_PATH, &hud_snap, &result);
                    char text[224];
                    snprintf(text, sizeof text,
                             "rc=%d path=%s source=%s bytes=%lu fnv1a64=%016lx readback=%d software_virtual_cmos=1 physical_CP_ISP=unverified",
                             rc, result.path, result.source, (unsigned long)result.bytes,
                             (unsigned long)result.fnv1a64, result.readback_verified);
                    record("VIRTUAL_CMOS_CAPTURE ", text);
                    if (rc == 0) vcmos_register_sidb(&result);
                }
            }
            if (flags & 4u) {
                char path[264];
                while (__atomic_test_and_set(&vcmos_pb_path_lock, __ATOMIC_ACQUIRE)) {}
                snprintf(path, sizeof path, "%s", vcmos_pb_req_path);
                __atomic_clear(&vcmos_pb_path_lock, __ATOMIC_RELEASE);
                if (path[0] && __atomic_load_n(&vcmos_in_playback_screen, __ATOMIC_ACQUIRE) && vcmos_ops_ready()) {
                    unsigned int seq = __atomic_add_fetch(&vcmos_pb_bg_seq, 1u, __ATOMIC_RELAXED);
                    unsigned char *shm_bg = fast_shm_playback_bg_ptr();
                    int rc;
                    if (shm_bg) {
                        rc = virtual_cmos_decode_playback_rgb(&vcmos_ops, path, shm_bg);
                        if (rc == 0 && __atomic_load_n(&vcmos_in_playback_screen, __ATOMIC_ACQUIRE)) {
                            __atomic_store_n(&vcmos_pb_bg_active, 1u, __ATOMIC_RELEASE);
                            fast_shm_set_playback_bg(1);
                        }
                    } else {
                        rc = virtual_cmos_render_playback_bg(&vcmos_ops, path, VIRTUAL_PLAYBACK_BG_PATH, seq);
                        if (rc == 0 && __atomic_load_n(&vcmos_in_playback_screen, __ATOMIC_ACQUIRE)) {
                            __atomic_store_n(&vcmos_pb_bg_active, 1u, __ATOMIC_RELEASE);
                        } else if (rc == 0) {
                            unlink(VIRTUAL_PLAYBACK_BG_PATH);
                        }
                    }
                    char text[224];
                    snprintf(text, sizeof text, "rc=%d seq=%u path=%s", rc, seq, path);
                    record("VIRTUAL_CMOS_PLAYBACK_BG ", text);
                }
            }
            if ((flags & 8u) && appfw_base) {
                unsigned int param[4];
                while (__atomic_test_and_set(&vcmos_pb_param_lock, __ATOMIC_ACQUIRE)) {}
                param[0] = vcmos_pb_param[0];
                param[1] = vcmos_pb_param[1];
                param[2] = vcmos_pb_param[2];
                param[3] = vcmos_pb_param[3];
                __atomic_clear(&vcmos_pb_param_lock, __ATOMIC_RELEASE);
                void *obj = malloc(0x1bc8UL);
                if (obj) {
                    __builtin_memset(obj, 0, 0x1bc8UL);
                    void (*seq_ctor)(void *, const void *) = (void (*)(void *, const void *))(appfw_base + 0x33cd8fcUL);
                    void (*seq_run)(void *) = (void (*)(void *))(appfw_base + 0x33d1b08UL);
                    void (*seq_dtor)(void *) = (void (*)(void *))(appfw_base + 0x33cd894UL);
                    seq_ctor(obj, param);
                    seq_run(obj);
                    seq_dtor(obj);
                    free(obj);
                }
            }
            if (flags & 16u) {
                ensure_real_send_msg();
                int rc = -1;
                if (real_allocate_msg && real_set_source && real_send_msg && real_free_msg) {
                    const unsigned int queue = 0x80920021u, source = 0x92840747u;
                    void *msg = 0;
                    rc = real_allocate_msg(queue, &msg, 16u, 1u);
                    if (rc == 0 && msg) {
                        unsigned int *w = (unsigned int *)msg;
                        w[0] = 0x00920142u; w[1] = 8u; w[2] = 0u; w[3] = 0u;
                        real_set_source(msg, source);
                        rc = real_send_msg(queue, msg);
                        if (rc != 0) real_free_msg(queue, msg);
                    }
                }
                if (rc != 0) {
                    __atomic_store_n(&vcmos_wake_in_progress, 0u, __ATOMIC_RELEASE);
                    __atomic_store_n(&functional_bb_timecode_wake_episode_pid, 0, __ATOMIC_RELEASE);
                    __atomic_add_fetch(&functional_bb_timecode_wake_episode_generation,1u,__ATOMIC_ACQ_REL);
                }
                char text[128];
                snprintf(text, sizeof text, "queue=0x80920021 src=0x92840747 cmd=0x920142 factor=8 rc=%d", rc);
                record("APO_WAKE_UPM_SENT ", text);
            }
            if ((flags & 32u) && appfw_base) {
                /* Wait briefly for scr0039_boot (0x308) on_enter & create_screen to finish. */
                long req[2] = {0L, 400000000L};
                syscall(101 /* SYS_nanosleep */, req, 0);
                if (__atomic_load_n(&vcmos_in_apo_sleep, __ATOMIC_ACQUIRE) ||
                    __atomic_load_n(&vcmos_wake_in_progress, __ATOMIC_ACQUIRE)) {
                    unsigned char dummy_in[32];
                    unsigned int ack_rc = 0u, reload_rc = 0u;
                    __builtin_memset(dummy_in, 0, sizeof dummy_in);
                    volatile unsigned int *boot_info = (volatile unsigned int *)(appfw_base + 0x7e5dd38UL);
                    volatile unsigned int *poff_factor = (volatile unsigned int *)(appfw_base + 0x7e5dd88UL);
                    unsigned int pf0 = poff_factor[0], pf1 = poff_factor[1], pf2 = poff_factor[2];
                    void (*send_cancel_ack)(const void *, void *) = (void (*)(const void *, void *))(appfw_base + 0x34dac88UL);
                    void (*publish_model_event)(const void *) = (void (*)(const void *))(appfw_base + 0x24cb2d4UL);
                    void (*mss_reload)(const void *, void *) = (void (*)(const void *, void *))(appfw_base + 0x34da608UL);
                    send_cancel_ack(dummy_in, &ack_rc);
                    unsigned int ev[7] = {0x01000090u, 0u, 0u, 0u, 0u, 0u, 0u};
                    publish_model_event(ev);
                    mss_reload(dummy_in, &reload_rc);
                    char text[256];
                    snprintf(text, sizeof text,
                             "ack_rc=%u event=0x01000090 mss_reload_rc=%u bi=%u,%u,%u,%u,%u,%u,%u,%u pf=%u,%u,%u ck=%u dt=%u clk=%u",
                             ack_rc, reload_rc,
                             boot_info[0], boot_info[1], boot_info[2], boot_info[3],
                             boot_info[4], boot_info[5], boot_info[6], boot_info[7],
                             pf0, pf1, pf2,
                             *(const volatile unsigned int *)(appfw_base + 0x7e5df08UL),
                             *(const volatile unsigned int *)(appfw_base + 0x7e5df40UL),
                             (unsigned int)*(const volatile unsigned char *)(appfw_base + 0x7eda8d0UL));
                    record("APO_WAKE_COMPLETE_SENT ", text);
                    if (virtual_lens_hud_enabled) virtual_lens_hud_publish_state("apo-wake");
                }
            }
            if ((flags & 64u) && appfw_base) {
                unsigned char dummy_in[32];
                unsigned int reload_rc = 0u;
                __builtin_memset(dummy_in, 0, sizeof dummy_in);
                void (*mss_reload)(const void *, void *) = (void (*)(const void *, void *))(appfw_base + 0x34da608UL);
                mss_reload(dummy_in, &reload_rc);
                static unsigned int mss_reload_logged;
                unsigned int n = __atomic_add_fetch(&mss_reload_logged, 1u, __ATOMIC_RELAXED);
                if (n <= 8u || !(n & (n - 1u))) {
                    char text[96];
                    snprintf(text, sizeof text, "n=%u rc=%u", n, reload_rc);
                    record("APO_MSS_RELOAD ", text);
                }
            }
            if ((flags & 128u) && appfw_base) {
                /* Let the UI thread finish pushing scr7110_0002 ("正在删除") and
                 * subscribing to event 0x01000019 before sequence_delete_multipul runs. */
                long req[2] = {0, 50000000L};
                syscall(101 /* SYS_nanosleep */, req, 0);
                void *obj = malloc(0x220UL);
                if (obj) {
                    __builtin_memset(obj, 0, 0x220UL);
                    void (*del_ctor)(void *) = (void (*)(void *))(appfw_base + 0x310e384UL);
                    void (*del_run)(void *) = (void (*)(void *))(appfw_base + 0x3093a20UL);
                    void (*del_dtor)(void *) = (void (*)(void *))(appfw_base + 0x30931d4UL);
                    del_ctor(obj);
                    del_run(obj);
                    del_dtor(obj);
                    free(obj);
                    int flush_rc = -1;
                    if (vcmos_ops_ready() && vcmos_ops.flush_volume_fn) {
                        flush_rc = vcmos_ops.flush_volume_fn('A');
                    }
                    char text[128];
                    snprintf(text, sizeof text, "seq=0x62 flush_rc=%d native_mpr_delete=1 original_CP=0", flush_rc);
                    record("VIRTUAL_CMOS_NATIVE_DELETE_DONE ", text);
                }
            }
            if ((flags & 256u) && appfw_base) {
                /* sequence_clock::run_i (0x306f494) calls osal_snd_sync_msg(0x80900141) to the
                 * absent CP RTC service before clearing prop 0x1a76 (0x7eda8d0) and prop 0x1bd
                 * (0x7e5df40) and calling 0x35aae70(0). Complete those AP-local state updates and
                 * sync Backup subsystems 0x02cf / 0x0107 directly without blocking vcmos_worker. */
                unsigned int cparam[6];
                while (__atomic_test_and_set(&vcmos_clock_param_lock, __ATOMIC_ACQUIRE)) {}
                for (int i = 0; i < 6; ++i) cparam[i] = vcmos_clock_param[i];
                __atomic_clear(&vcmos_clock_param_lock, __ATOMIC_RELEASE);
                if (cparam[0] == 0u || cparam[0] == 2u) {
                    *(volatile unsigned char *)(appfw_base + 0x7eda8d0UL) = 0u;
                    *(volatile unsigned int *)(appfw_base + 0x7e5df40UL) = 0u;
                    void (*write_firstboot_done)(unsigned int) =
                        (void (*)(unsigned int))(appfw_base + 0x35aae70UL);
                    write_firstboot_done(0u);
                    int sync_2cf = -999, sync_107 = -999, nread_rc = -999;
                    unsigned char bkp14 = 0xffu;
                    void *bh = 0;
                    if (real_dlopen) {
                        bh = real_dlopen("libbackup.so", 6);
                        if (!bh) bh = real_dlopen("/usr/lib/libbackup.so", 6);
                    }
                    int (*bkp_sync)(unsigned int) = 0;
                    int (*bkp_nread)(unsigned int, void *, int) = 0;
                    if (real_dlsym) {
                        if (bh) {
                            bkp_sync = real_dlsym(bh, "Backup_sync_subsystem");
                            bkp_nread = real_dlsym(bh, "Backup_nread");
                        }
                        if (!bkp_sync) bkp_sync = real_dlsym((void *)-1, "Backup_sync_subsystem");
                        if (!bkp_sync) bkp_sync = real_dlsym((void *)0, "Backup_sync_subsystem");
                        if (!bkp_nread) bkp_nread = real_dlsym((void *)-1, "Backup_nread");
                        if (!bkp_nread) bkp_nread = real_dlsym((void *)0, "Backup_nread");
                    }
                    if (bkp_sync) {
                        sync_2cf = bkp_sync(0x02cfu);
                        sync_107 = bkp_sync(0x0107u);
                    }
                    if (bkp_nread) {
                        nread_rc = bkp_nread(0x02cf0014u, &bkp14, 1);
                    }
                    char text[192];
                    snprintf(text, sizeof text,
                             "seq=0x83 cmd=%u clk_model=%u dt_model=%u sync_2cf=%d sync_107=%d bkp14_rc=%d bkp14=%u",
                             cparam[0],
                             (unsigned int)*(const volatile unsigned char *)(appfw_base + 0x7eda8d0UL),
                             *(const volatile unsigned int *)(appfw_base + 0x7e5df40UL),
                             sync_2cf, sync_107, nread_rc, (unsigned int)bkp14);
                    record("VIRTUAL_CMOS_CLOCK_SEQ_DONE ", text);
                }
            }
            if ((flags & 512u) && appfw_base) {
                /* Without CP completion, two AP-side transition paths can leave stuck locks:
                 * 1) SHUTTER_HALF exiting Playback (0x1aff7b8 / 0x1b3a818) blocks event groups in
                 *    *(appfw_base + 0x7e4ea90) and leaves Playback-active properties stuck at 1:
                 *    prop 0x183 (0x7e5d650), prop 0x252d (0x7efcfb0), prop 0xf65 (0x7e82120),
                 *    prop 0x2525 (0x7efce98) -> inhibiting aperture/shutter/progshift dials.
                 * 2) Pressing REC (0x1f0) without CP movie-rec completion blocks [0x274,0x273] and
                 *    leaves movie-rec state prop 0x22a (0x7e65110) / prop 0x22f (0x7e651b8) != 0,
                 *    which causes 0x179a518 to swallow Playback DELETE/C2 (0x021f0007 -> 0x0100014a)
                 *    and inhibits exposure dials.
                 * Once S1 is released, clear stuck filter locks via Sony's thread-safe 0x250f108,
                 * reset stuck Playback/Movie-Rec flags via Sony's thread-safe setters, and commit
                 * Sony's inhibit solver (0x24cb320). */
                long req[2] = {0L, 45000000L};
                syscall(101 /* SYS_nanosleep */, req, 0);
                if (!__atomic_load_n(&vcmos_s1_held, __ATOMIC_ACQUIRE)) {
                    unsigned int in_pb = __atomic_load_n(&vcmos_in_playback_screen, __ATOMIC_ACQUIRE);
                    void (*filter_set)(unsigned int, unsigned int, unsigned int, unsigned int) =
                        (void (*)(unsigned int, unsigned int, unsigned int, unsigned int))(appfw_base + 0x250f108UL);
                    unsigned char *filter_obj = *(unsigned char *const volatile *)(appfw_base + 0x7e4ea90UL);
                    unsigned int found_grps[32];
                    unsigned int found_masks[32];
                    int nfound = 0;
                    if (filter_obj && !in_pb) {
                        unsigned char *node = *(unsigned char *const volatile *)(filter_obj + 24UL);
                        for (int step = 0; step < 32 && node &&
                             (unsigned long)node >= 0x100000UL && (unsigned long)node < 0x800000000000UL; ++step) {
                            unsigned int grp = *(const volatile unsigned int *)(node + 8UL);
                            unsigned int msk = *(const volatile unsigned int *)(node + 16UL);
                            found_grps[nfound] = grp;
                            found_masks[nfound] = msk;
                            nfound++;
                            node = *(unsigned char *const volatile *)(node + 0UL);
                        }
                        for (int i = 0; i < nfound; ++i) {
                            filter_set(found_grps[i], 0u, 0xffffffffu, 1u);
                        }
                    }
                    unsigned int p183_b = *(const volatile unsigned int *)(appfw_base + 0x7e5d650UL);
                    unsigned int p252d_b = *(const volatile unsigned int *)(appfw_base + 0x7efcfb0UL);
                    unsigned int pf65_b = *(const volatile unsigned int *)(appfw_base + 0x7e82120UL);
                    unsigned int p2525_b = *(const volatile unsigned int *)(appfw_base + 0x7efce98UL);
                    unsigned int p22a_b = *(const volatile unsigned int *)(appfw_base + 0x7e65110UL);
                    unsigned int p22f_b = *(const volatile unsigned int *)(appfw_base + 0x7e651b8UL);
                    unsigned int p34c_b = *(const volatile unsigned int *)(appfw_base + 0x7e67fc8UL);
                    unsigned int p34d_b = *(const volatile unsigned int *)(appfw_base + 0x7e67fe8UL);
                    int reset_any = 0;
                    unsigned int zero = 0u;
                    if (!in_pb) {
                        if (p183_b != 0u) {
                            ((void (*)(const unsigned int *))(appfw_base + 0x2af05d0UL))(&zero);
                            reset_any = 1;
                        }
                        if (p252d_b != 0u) {
                            ((void (*)(const unsigned int *))(appfw_base + 0x2bdf1e0UL))(&zero);
                            reset_any = 1;
                        }
                        if (pf65_b != 0u) {
                            ((void (*)(const unsigned int *))(appfw_base + 0x2b63c18UL))(&zero);
                            reset_any = 1;
                        }
                        if (p2525_b != 0u) {
                            ((void (*)(const unsigned int *))(appfw_base + 0x2bdeb04UL))(&zero);
                            reset_any = 1;
                        }
                    }
                    if (p22a_b != 0u) {
                        ((void (*)(const unsigned int *))(appfw_base + 0x2af46acUL))(&zero);
                        reset_any = 1;
                    }
                    if (p22f_b != 0u) {
                        ((void (*)(const unsigned int *))(appfw_base + 0x2af4b4cUL))(&zero);
                        reset_any = 1;
                    }
                    if (p34c_b != 0u) {
                        ((void (*)(const unsigned int *))(appfw_base + 0x2b033f8UL))(&zero);
                        reset_any = 1;
                    }
                    if (p34d_b != 0u) {
                        ((void (*)(const unsigned int *))(appfw_base + 0x2b034c8UL))(&zero);
                        reset_any = 1;
                    }
                    if (reset_any) {
                        ((void (*)(void))(appfw_base + 0x24cb320UL))();
                    }
                    if (nfound > 0 || reset_any) {
                        int nafter = 0;
                        if (filter_obj) {
                            unsigned char *node = *(unsigned char *const volatile *)(filter_obj + 24UL);
                            for (int step = 0; step < 32 && node &&
                                 (unsigned long)node >= 0x100000UL && (unsigned long)node < 0x800000000000UL; ++step) {
                                nafter++;
                                node = *(unsigned char *const volatile *)(node + 0UL);
                            }
                        }
                        char fbuf[160];
                        int fp = 0;
                        fbuf[0] = '\0';
                        for (int i = 0; i < nfound && fp < (int)sizeof fbuf - 20; ++i) {
                            fp += snprintf(fbuf + fp, sizeof fbuf - (unsigned long)fp,
                                           "%s%#x:%#x", i ? "," : "", found_grps[i], found_masks[i]);
                        }
                        char text[448];
                        snprintf(text, sizeof text,
                                 "nf=%d nafter=%d p183=%u->%u p252d=%u->%u pf65=%u->%u p2525=%u->%u p34d=%u->%u entries=[%s] inh=%u,%u,%u",
                                 nfound, nafter,
                                 p183_b, *(const volatile unsigned int *)(appfw_base + 0x7e5d650UL),
                                 p252d_b, *(const volatile unsigned int *)(appfw_base + 0x7efcfb0UL),
                                 pf65_b, *(const volatile unsigned int *)(appfw_base + 0x7e82120UL),
                                 p2525_b, *(const volatile unsigned int *)(appfw_base + 0x7efce98UL),
                                 p34d_b, *(const volatile unsigned int *)(appfw_base + 0x7e67fe8UL),
                                 fbuf,
                                 (unsigned int)*(const volatile unsigned char *)(appfw_base + 0x833360aUL),
                                 (unsigned int)*(const volatile unsigned char *)(appfw_base + 0x8333604UL),
                                 (unsigned int)*(const volatile unsigned char *)(appfw_base + 0x8333437UL));
                        record("VIRTUAL_CMOS_S1_UNBLOCK_DONE ", text);
                    }
                }
            }
            if (flags & 1024u) {
                fast_shm_process_video_xfers();
            }
        }
    }
    return 0;
}
static void vcmos_ensure_worker(void) {
    unsigned int st = __atomic_load_n(&vcmos_worker_state, __ATOMIC_ACQUIRE);
    if (st == 2u) return;
    unsigned int expected = 0u;
    if (!__atomic_compare_exchange_n(&vcmos_worker_state, &expected, 1u, 0, __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE)) {
        return;
    }
    if (sd_ack_create && pipe(vcmos_wake_pipe) == 0) {
        pthread_t thread = 0;
        if (sd_ack_create(&thread, 0, vcmos_worker_main, 0) == 0) {
            if (sd_ack_detach) sd_ack_detach(thread);
            __atomic_store_n(&vcmos_worker_state, 2u, __ATOMIC_RELEASE);
            return;
        }
        close(vcmos_wake_pipe[0]); close(vcmos_wake_pipe[1]);
        vcmos_wake_pipe[0] = vcmos_wake_pipe[1] = -1;
    }
    __atomic_store_n(&vcmos_worker_state, 0u, __ATOMIC_RELEASE);
}
static void vcmos_post_work(unsigned int flags) {
    __atomic_fetch_or(&vcmos_work_flags, flags, __ATOMIC_ACQ_REL);
    vcmos_ensure_worker();
    if (__atomic_load_n(&vcmos_worker_state, __ATOMIC_ACQUIRE) == 2u && vcmos_wake_pipe[1] >= 0) {
        if (!__atomic_exchange_n(&vcmos_wake_notified, 1u, __ATOMIC_ACQ_REL)) {
            char b = 'w';
            if (write(vcmos_wake_pipe[1], &b, 1) < 0) { /* ignore */ }
        }
    }
}
static void virtual_input_observed(unsigned int *ev) {
    unsigned int code = ev[0], status = ev[2];
    if (code == 0u || code == 0xc000003u) return;
    if (vcmos_auto_wake_enabled() && __atomic_load_n(&vcmos_in_apo_sleep, __ATOMIC_ACQUIRE)) {
        if (status != 0u) {
            long now = vcmos_mono_sec();
            unsigned int st = __atomic_load_n(&vcmos_wake_in_progress, __ATOMIC_ACQUIRE);
            if (st != 0u && now - __atomic_load_n(&vcmos_wake_started_sec, __ATOMIC_ACQUIRE) >= 5L) {
                __atomic_store_n(&vcmos_wake_in_progress, 0u, __ATOMIC_RELEASE);
                __atomic_store_n(&functional_bb_timecode_wake_episode_pid, 0, __ATOMIC_RELEASE);
                __atomic_add_fetch(&functional_bb_timecode_wake_episode_generation,1u,__ATOMIC_ACQ_REL);
            }
            unsigned int expected = 0u;
            if (__atomic_compare_exchange_n(&vcmos_wake_in_progress, &expected, 1u, 0, __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE)) {
                __atomic_add_fetch(&functional_bb_timecode_wake_episode_generation,1u,__ATOMIC_ACQ_REL);
                __atomic_store_n(&functional_bb_timecode_wake_episode_pid, getpid(), __ATOMIC_RELEASE);
                __atomic_store_n(&vcmos_wake_started_sec, now, __ATOMIC_RELEASE);
                char wt[96];
                snprintf(wt, sizeof wt, "code=%#x status=%#x", code, status);
                record("APO_WAKE_TRIGGERED ", wt);
                vcmos_post_work(16u);
            }
        }
        return; /* APO wake remains available under functional-camera profiles. */
    }
    if (functional_camera_enabled || cp_owned_state_enabled) return;
    if (vcmos_auto_wake_enabled()) {
        if (status != 0u) {
            long now = vcmos_mono_sec();
            long prev = __atomic_load_n(&vcmos_last_mss_reload_sec, __ATOMIC_RELAXED);
            if (now - prev >= 2L &&
                __atomic_compare_exchange_n(&vcmos_last_mss_reload_sec, &prev, now, 0, __ATOMIC_ACQ_REL, __ATOMIC_RELAXED)) {
                vcmos_post_work(64u);
            }
        }
    }
    if (!virtual_lens_hud_enabled) return;
    if (code == 0x71c9u) {
        (void)fast_shm_set_mode_switch(status);
    }
    if (code == 0x1f1u) {
        if (status != 0u) {
            __atomic_store_n(&vcmos_s1_held, 1u, __ATOMIC_RELEASE);
        } else {
            __atomic_store_n(&vcmos_s1_held, 0u, __ATOMIC_RELEASE);
            vcmos_post_work(512u);
        }
    }
    if (code == 0x1f0u && status == 0u) {
        vcmos_post_work(512u);
    }
    if (((code == 0x1f0u && status == 1u) ||
         (code == 0xa7u && status == 1u && fast_shm_get_mode_switch() != 1u)) &&
        !__atomic_load_n(&vcmos_in_playback_screen, __ATOMIC_ACQUIRE) &&
        hosd_is_shooting_scene()) {
        fast_shm_notify_rec_toggle(code);
    } else if (code == 0xa7u && status == 1u &&
               fast_shm_get_mode_switch() == 1u &&
               hosd_is_shooting_scene()) {
        vcmos_touch_blink();
        vcmos_post_work(2u);
    }
}
/* Original request objects are observed only during their owning call. */
static unsigned int liveview_request_count, liveview_consume_count, liveview_run_count;
static void *liveview_request_continue, *liveview_consume_continue, *liveview_run_continue;
void capture_liveview_request(unsigned long data, unsigned int flag, unsigned long callback,
                              unsigned long caller) {
    unsigned int count = __atomic_fetch_add(&liveview_request_count, 1, __ATOMIC_RELAXED);
    if (count >= 8) return;
    int saved_errno = *__errno_location();
    char text[192];
    snprintf(text, sizeof text, "n=%u tid=%ld data=%#lx flag=%u callback=%#lx caller=appFw+%#lx",
             count, syscall(178), data, flag, callback, caller-appfw_base);
    record("LIVEVIEW_REQUEST_API ", text);
    *__errno_location() = saved_errno;
}
void capture_liveview_consume(unsigned long object) {
    unsigned int count = __atomic_fetch_add(&liveview_consume_count, 1, __ATOMIC_RELAXED);
    if (count >= 8) return;
    int saved_errno = *__errno_location();
    unsigned int words[2] = {0};
    int fd = open("/proc/self/mem", 0);
    long bytes = fd < 0 ? -1 : pread(fd, words, sizeof words, (long)object);
    if (fd >= 0) close(fd);
    char text[160];
    snprintf(text, sizeof text, "n=%u tid=%ld object=%#lx bytes=%ld id=%#x flag=%u",
             count, syscall(178), object, bytes, words[0], words[1]);
    record("LIVEVIEW_CONSUME ", text);
    *__errno_location() = saved_errno;
}
void capture_liveview_run(unsigned long object) {
    unsigned int count = __atomic_fetch_add(&liveview_run_count, 1, __ATOMIC_RELAXED);
    if (count >= 8) return;
    int saved_errno = *__errno_location();
    char text[128];
    snprintf(text, sizeof text, "n=%u tid=%ld object=%#lx", count, syscall(178), object);
    record("LIVEVIEW_RUN ", text);
    *__errno_location() = saved_errno;
}
__asm__(
".text\n"
".globl liveview_request_trampoline\n"
".type liveview_request_trampoline, %function\n"
"liveview_request_trampoline:\n"
PROBE_SAVE_ARGS
"    mov x3, x30\n"
"    bl capture_liveview_request\n"
PROBE_RESTORE_ARGS
"    .inst 0xa9ba7bfd\n"
"    .inst 0x910003fd\n"
"    .inst 0xa90153f3\n"
"    .inst 0xaa0003f4\n"
"    adrp x16, liveview_request_continue\n"
"    ldr x16, [x16, #:lo12:liveview_request_continue]\n"
"    br x16\n"
".globl liveview_consume_trampoline\n"
".type liveview_consume_trampoline, %function\n"
"liveview_consume_trampoline:\n"
PROBE_SAVE_ARGS
"    bl capture_liveview_consume\n"
PROBE_RESTORE_ARGS
"    .inst 0xa9be7bfd\n"
"    .inst 0x910003fd\n"
"    .inst 0xf9000bf3\n"
"    .inst 0xaa0003f3\n"
"    adrp x16, liveview_consume_continue\n"
"    ldr x16, [x16, #:lo12:liveview_consume_continue]\n"
"    br x16\n"
".globl liveview_run_trampoline\n"
".type liveview_run_trampoline, %function\n"
"liveview_run_trampoline:\n"
PROBE_SAVE_ARGS
"    bl capture_liveview_run\n"
PROBE_RESTORE_ARGS
"    .inst 0xa9b97bfd\n"
"    .inst 0x910003fd\n"
"    .inst 0xa90153f3\n"
"    .inst 0xaa0003f3\n"
"    adrp x16, liveview_run_continue\n"
"    ldr x16, [x16, #:lo12:liveview_run_continue]\n"
"    br x16\n"
);
extern void liveview_request_trampoline(void), liveview_consume_trampoline(void), liveview_run_trampoline(void);
static void install_liveview_trace(unsigned long base) {
    liveview_request_continue = (void *)(base + 0x2502e34UL);
    liveview_consume_continue = (void *)(base + 0x2483198UL);
    liveview_run_continue = (void *)(base + 0x309b83cUL);
    /* Validate every target before changing any entry. */
    const unsigned long offsets[3] = {0x2502e24UL,0x2483188UL,0x309b82cUL};
    const unsigned int expected[3][4] = {
        {0xa9ba7bfd,0x910003fd,0xa90153f3,0xaa0003f4},
        {0xa9be7bfd,0x910003fd,0xf9000bf3,0xaa0003f3},
        {0xa9b97bfd,0x910003fd,0xa90153f3,0xaa0003f3}};
    for (unsigned int i=0; i<3; ++i)
        for (unsigned int j=0; j<4; ++j)
            if (((const unsigned int *)(base+offsets[i]))[j] != expected[i][j]) {
                record("LIVEVIEW_TRACE_REFUSED ", "original entry bytes differ; no probes enabled");
                return;
            }
    arm_entry_probe(base + 0x2502e24UL,
                    (const unsigned int[4]){0xa9ba7bfd,0x910003fd,0xa90153f3,0xaa0003f4},
                    liveview_request_trampoline, liveview_request_continue, "liveview request 0x2502e24");
    arm_entry_probe(base + 0x2483188UL,
                    (const unsigned int[4]){0xa9be7bfd,0x910003fd,0xf9000bf3,0xaa0003f3},
                    liveview_consume_trampoline, liveview_consume_continue, "liveview consume 0x2483188");
    arm_entry_probe(base + 0x309b82cUL,
                    (const unsigned int[4]){0xa9b97bfd,0x910003fd,0xa90153f3,0xaa0003f3},
                    liveview_run_trampoline, liveview_run_continue, "liveview run 0x309b82c");
}
/* This generic JPEG service also serves trimming/movie extraction, not necessarily shutter. */
static unsigned int jpeg_request_count;
static void *jpeg_request_continue;
void capture_jpeg_request(unsigned long input, unsigned long output, unsigned long caller,
                          unsigned long frame) {
    unsigned int count = __atomic_fetch_add(&jpeg_request_count, 1, __ATOMIC_RELAXED);
    if (count >= 8) return;
    int saved_errno = *__errno_location();
    unsigned char bytes[0x90] = {0};
    unsigned long parent[2] = {0};
    int fd = open("/proc/self/mem", 0);
    long size = fd < 0 ? -1 : pread(fd, bytes, sizeof bytes, (long)input);
    long parent_size = fd < 0 ? -1 : pread(fd, parent, sizeof parent, (long)frame);
    if (fd >= 0) close(fd);
    char text[448];
    snprintf(text, sizeof text,
             "n=%u tid=%ld input=%#lx output=%#lx caller=appFw+%#lx frame_bytes=%ld parent_lr=%#lx bytes=%ld",
             count, syscall(178), input, output, caller-appfw_base, parent_size, parent[1], size);
    record("JPEG_REQUEST ", text);
    if (size == (long)sizeof bytes) {
        static const char digits[] = "0123456789abcdef";
        char hex[sizeof bytes * 2 + 1];
        for (unsigned int i=0; i<sizeof bytes; ++i) {
            hex[i*2]=digits[bytes[i]>>4]; hex[i*2+1]=digits[bytes[i]&15];
        }
        hex[sizeof bytes*2]=0;
        snprintf(text, sizeof text, "n=%u input=%s", count, hex);
        record("JPEG_INPUT ", text);
    }
    *__errno_location() = saved_errno;
}
__asm__(
".text\n"
".globl jpeg_request_trampoline\n"
".type jpeg_request_trampoline, %function\n"
"jpeg_request_trampoline:\n"
PROBE_SAVE_ARGS
"    mov x2, x30\n"
"    mov x3, x29\n"
"    bl capture_jpeg_request\n"
PROBE_RESTORE_ARGS
"    .inst 0xd10703ff\n"
"    .inst 0xa9ba7bfd\n"
"    .inst 0x910003fd\n"
"    .inst 0xa90153f3\n"
"    adrp x16, jpeg_request_continue\n"
"    ldr x16, [x16, #:lo12:jpeg_request_continue]\n"
"    br x16\n"
);
extern void jpeg_request_trampoline(void);
static void install_jpeg_request_trace(unsigned long base) {
    jpeg_request_continue = (void *)(base + 0x34f6fe0UL);
    arm_entry_probe(base + 0x34f6fd0UL,
                    (const unsigned int[4]){0xd10703ff,0xa9ba7bfd,0x910003fd,0xa90153f3},
                    jpeg_request_trampoline, jpeg_request_continue, "generic JPEG request 0x34f6fd0");
}
/* Read-only shutter routing: no suppression/manager/event writes or completion calls. */
static void *shutter_key_return_continue, *shutter_route_continue;
static void *shutter_convert_continue, *shutter_event_continue;
void capture_shutter_route(unsigned long stage, unsigned long manager, unsigned long event,
                           unsigned long flag3, unsigned long flag2) {
    int saved_errno = *__errno_location();
    unsigned int words[8] = {0}, state = 0;
    int fd = open("/proc/self/mem", 0);
    long bytes = fd < 0 ? -1 : pread(fd, words, sizeof words, (long)event);
    unsigned int code = stage == 3 ? words[2] : words[0];
    int shutter = stage == 3 ?
        (code == 0x02060000 || code == 0x02060001 || code == 0x02070000 || code == 0x020f0007 ||
         code == 0x02130000 || code == 0x02130001) :
        (code == 0xf || code == 0x1d || code == 0xa7 || code == 0x1f1 || code == 0x1f3);
    if (bytes == sizeof words && shutter && stage < 4) {
        static unsigned int counts[4];
        unsigned int n = __atomic_add_fetch(&counts[stage], 1, __ATOMIC_RELAXED);
        long state_bytes = manager && fd >= 0 ? pread(fd, &state, 4, (long)(manager + 0x3ac)) : -1;
        if (n <= 32) {
            char text[420];
            snprintf(text, sizeof text,
                "stage=%lu n=%u tid=%ld manager=%#lx event=%#lx flags=%#lx/%#lx manager_3ac=%u state_bytes=%ld words=[%#x,%#x,%#x,%#x,%#x,%#x,%#x,%#x]",
                stage, n, syscall(178), manager, event, flag3, flag2, state, state_bytes,
                words[0],words[1],words[2],words[3],words[4],words[5],words[6],words[7]);
            record("SHUTTER_ROUTE ", text);
        }
    }
    if (fd >= 0) close(fd);
    *__errno_location() = saved_errno;
}
__asm__(
".text\n"
".globl shutter_key_return_trampoline\n"
".type shutter_key_return_trampoline, %function\n"
"shutter_key_return_trampoline:\n"
PROBE_SAVE_ARGS
"    mov x0, #0\n"
"    mov x1, #0\n"
"    mov x2, x20\n"
"    mov x3, x21\n"
"    mov x4, #0\n"
"    bl capture_shutter_route\n"
PROBE_RESTORE_ARGS
"    .inst 0x2a1503e0\n"
"    .inst 0xa94153f3\n"
"    .inst 0xa9425bf5\n"
"    .inst 0xa8c87bfd\n"
"    adrp x16, shutter_key_return_continue\n"
"    ldr x16, [x16, #:lo12:shutter_key_return_continue]\n"
"    br x16\n"
".globl shutter_route_trampoline\n"
".type shutter_route_trampoline, %function\n"
"shutter_route_trampoline:\n"
PROBE_SAVE_ARGS
"    mov x4, x2\n"
"    mov x2, x1\n"
"    mov x1, x0\n"
"    mov x0, #1\n"
"    bl capture_shutter_route\n"
PROBE_RESTORE_ARGS
"    .inst 0xd111c3ff\n"
"    .inst 0xa9bb7bfd\n"
"    .inst 0x910003fd\n"
"    .inst 0xa90153f3\n"
"    adrp x16, shutter_route_continue\n"
"    ldr x16, [x16, #:lo12:shutter_route_continue]\n"
"    br x16\n"
".globl shutter_convert_trampoline\n"
".type shutter_convert_trampoline, %function\n"
"shutter_convert_trampoline:\n"
PROBE_SAVE_ARGS
"    mov x2, x4\n"
"    sub x1, x0, #0x58\n"
"    mov x0, #2\n"
"    mov x3, #0\n"
"    mov x4, #0\n"
"    bl capture_shutter_route\n"
PROBE_RESTORE_ARGS
"    .inst 0xa9bb7bfd\n"
"    .inst 0x910003fd\n"
"    .inst 0xa90153f3\n"
"    .inst 0xaa0103f3\n"
"    adrp x16, shutter_convert_continue\n"
"    ldr x16, [x16, #:lo12:shutter_convert_continue]\n"
"    br x16\n"
".globl shutter_event_trampoline\n"
".type shutter_event_trampoline, %function\n"
"shutter_event_trampoline:\n"
PROBE_SAVE_ARGS
"    mov x4, x2\n"
"    mov x2, x1\n"
"    mov x1, x0\n"
"    mov x0, #3\n"
"    bl capture_shutter_route\n"
PROBE_RESTORE_ARGS
"    .inst 0xd11203ff\n"
"    .inst 0xa9ba7bfd\n"
"    .inst 0x910003fd\n"
"    .inst 0xa90153f3\n"
"    adrp x16, shutter_event_continue\n"
"    ldr x16, [x16, #:lo12:shutter_event_continue]\n"
"    br x16\n"
);
extern void shutter_key_return_trampoline(void), shutter_route_trampoline(void);
extern void shutter_convert_trampoline(void), shutter_event_trampoline(void);
static void install_shutter_detail_trace(unsigned long base);
static void install_shutter_route_trace(unsigned long base) {
    const unsigned long offsets[4] = {0x1794fa8,0x1e7a054,0x1792338,0x1e79d64};
    const unsigned int expected[4][4] = {
        {0x2a1503e0,0xa94153f3,0xa9425bf5,0xa8c87bfd},
        {0xd111c3ff,0xa9bb7bfd,0x910003fd,0xa90153f3},
        {0xa9bb7bfd,0x910003fd,0xa90153f3,0xaa0103f3},
        {0xd11203ff,0xa9ba7bfd,0x910003fd,0xa90153f3}};
    for (unsigned int i=0;i<4;i++) for (unsigned int j=0;j<4;j++)
        if (((const unsigned int *)(base+offsets[i]))[j] != expected[i][j]) {
            record("SHUTTER_ROUTE_REFUSED ", "original bytes differ; no routing probes enabled");
            return;
        }
    shutter_key_return_continue=(void *)(base+0x1794fb8);
    shutter_route_continue=(void *)(base+0x1e7a064);
    shutter_convert_continue=(void *)(base+0x1792348);
    shutter_event_continue=(void *)(base+0x1e79d74);
    arm_entry_probe(base+offsets[0],expected[0],shutter_key_return_trampoline,
                    shutter_key_return_continue,"shutter key status return 0x1794fa8");
    arm_entry_probe(base+offsets[1],expected[1],shutter_route_trampoline,
                    shutter_route_continue,"shutter route 0x1e7a054");
    arm_entry_probe(base+offsets[2],expected[2],shutter_convert_trampoline,
                    shutter_convert_continue,"shutter conversion 0x1792338");
    arm_entry_probe(base+offsets[3],expected[3],shutter_event_trampoline,
                    shutter_event_continue,"shutter business event 0x1e79d64");
    install_shutter_detail_trace(base);
}
/* Observe original exclusion writers before their stores; never change a gate. */
static void *capture_inhibit_continue __attribute__((used));
static unsigned int capture_inhibit_seen;
void capture_inhibit_source(unsigned long manager, unsigned int source,
                            unsigned int target, unsigned int inhibit, unsigned long caller) {
    if (target != 0xcb9 || __atomic_fetch_add(&capture_inhibit_seen, 1, __ATOMIC_RELAXED) >= 64) return;
    int saved_errno = *__errno_location();
    unsigned int count = 0;
    int fd = open("/proc/self/mem", 0);
    long got = fd < 0 ? -1 : pread(fd, &count, sizeof count, (long)(appfw_base + 0x7e1c00cUL));
    int read_error = got < 0 ? *__errno_location() : 0;
    int closed = fd < 0 ? -1 : close(fd);
    char text[440];
    snprintf(text, sizeof text,
             "tid=%ld manager=%#lx source=%#x target=%#x inhibit=%u count_before=%u read_bytes=%ld read_errno=%d close_rc=%d caller_app=%#lx phase=before_store original_store_observed=0 observation_only=1 atomic_snapshot=0 capture_verified=0",
             syscall(178), manager, source, target, inhibit & 255u, count, got, read_error, closed,
             caller >= appfw_base ? caller-appfw_base : 0);
    record("CAPTURE_INHIBIT_SOURCE ", text);
    *__errno_location() = saved_errno;
}
__asm__(".text\n.align 2\n"
".globl capture_inhibit_trampoline\n.type capture_inhibit_trampoline, %function\n"
"capture_inhibit_trampoline:\n"
"stp x0,x1,[sp,#-80]!\n"
"stp x2,x3,[sp,#16]\n"
"stp x4,x5,[sp,#32]\n"
"stp x6,x7,[sp,#48]\n"
"stp x8,x30,[sp,#64]\n"
"mov x4,x30\n"
"bl capture_inhibit_source\n"
"ldp x2,x3,[sp,#16]\n"
"ldp x4,x5,[sp,#32]\n"
"ldp x6,x7,[sp,#48]\n"
"ldp x8,x30,[sp,#64]\n"
"ldp x0,x1,[sp],#80\n"
/* Replay the original prologue after observation, including its condition flags. */
"stp x29,x30,[sp,#-96]!\n"
"tst w3,#0xff\n"
"mov x29,sp\n"
"stp x19,x20,[sp,#16]\n"
"adrp x16,capture_inhibit_continue\n"
"ldr x16,[x16,#:lo12:capture_inhibit_continue]\n"
"br x16\n");
extern void capture_inhibit_trampoline(void);
static void install_capture_inhibit_trace(unsigned long base) {
    static const unsigned int expected[4] = {0xa9ba7bfd,0x72001c7f,0x910003fd,0xa90153f3};
    capture_inhibit_continue = (void *)(base + 0x246f414UL);
    arm_entry_probe(base + 0x246f404UL, expected, capture_inhibit_trampoline,
                    capture_inhibit_continue, "capture inhibit original source writer");
}
/* Read-only EE transition probes; no model value or exclusion state is written. */
static void *ee_tail_before_continue __attribute__((used));
static void *ee_tail_after_continue __attribute__((used));
static void *ee_wrapper_continue __attribute__((used));
static unsigned int ee_trace_seen;
void capture_ee_transition(unsigned long phase, unsigned long wrapper,
                           unsigned long pending, unsigned long caller) {
    int saved_errno = *__errno_location();
    unsigned long ptrs[2] = {0,0};
    unsigned int id = 0, current = 0, shadow[8] = {0}, row[6] = {0}, requested = 0;
    int fd = open("/proc/self/mem", 0);
    long rp = fd < 0 ? -1 : pread(fd, ptrs, sizeof ptrs, (long)wrapper);
    long ri = fd < 0 ? -1 : pread(fd, &id, sizeof id, (long)(wrapper+16));
    if (phase == 2 && (ri != 4 || id != 0x304)) {
        if (fd >= 0) close(fd);
        *__errno_location() = saved_errno;
        return;
    }
    if (__atomic_fetch_add(&ee_trace_seen, 1, __ATOMIC_RELAXED) >= 64) {
        if (fd >= 0) close(fd);
        *__errno_location() = saved_errno;
        return;
    }
    long rc = fd < 0 ? -1 : pread(fd, &current, sizeof current, (long)(appfw_base+0x7e67700UL));
    long rs = fd < 0 ? -1 : pread(fd, shadow, sizeof shadow, (long)(appfw_base+0x7e67708UL));
    long rr = fd < 0 ? -1 : pread(fd, row, sizeof row, (long)(appfw_base+0x7e34c58UL));
    long rv = phase != 2 ? 0 : fd < 0 ? -1 : pread(fd, &requested, 4, (long)pending);
    int closed = fd < 0 ? -1 : close(fd);
    char text[760];
    snprintf(text, sizeof text,
             "phase=%lu tid=%ld wrapper=%#lx current_ptr=%#lx shadow_ptr=%#lx model=%#x pending=%#lx requested=%u current=%u shadow=%x,%x,%x,%x,%x,%x,%x,%x exclusion=%x,%x,%x,%x,%x,%x reads=%ld,%ld,%ld,%ld,%ld,%ld close_rc=%d caller_app=%#lx observation_only=1 atomic_snapshot=0 capture_verified=0",
             phase, syscall(178), wrapper, ptrs[0], ptrs[1], id, pending, phase == 2 ? requested : (unsigned int)pending,
             current, shadow[0],shadow[1],shadow[2],shadow[3],shadow[4],shadow[5],shadow[6],shadow[7],
             row[0],row[1],row[2],row[3],row[4],row[5],rp,ri,rc,rs,rr,rv,closed,
             caller >= appfw_base ? caller-appfw_base : 0);
    record("EE_TRANSITION_TRACE ", text);
    *__errno_location() = saved_errno;
}
/* Mid-function sites also retain temporary GPRs and every SIMD register. x16 is the patch IP. */
#define EE_SAVE_LIVE \
"sub sp,sp,#464\n" \
"stp x9,x10,[sp,#0]\n" \
"stp x11,x12,[sp,#16]\n" \
"stp x13,x14,[sp,#32]\n" \
"stp x15,x17,[sp,#48]\n" \
"stp x18,xzr,[sp,#64]\n" \
"stp q8,q9,[sp,#80]\n" \
"stp q10,q11,[sp,#112]\n" \
"stp q12,q13,[sp,#144]\n" \
"stp q14,q15,[sp,#176]\n" \
"stp q16,q17,[sp,#208]\n" \
"stp q18,q19,[sp,#240]\n" \
"stp q20,q21,[sp,#272]\n" \
"stp q22,q23,[sp,#304]\n" \
"stp q24,q25,[sp,#336]\n" \
"stp q26,q27,[sp,#368]\n" \
"stp q28,q29,[sp,#400]\n" \
"stp q30,q31,[sp,#432]\n" \
PROBE_SAVE_ARGS
#define EE_RESTORE_LIVE \
PROBE_RESTORE_ARGS \
"ldp x9,x10,[sp,#0]\n" \
"ldp x11,x12,[sp,#16]\n" \
"ldp x13,x14,[sp,#32]\n" \
"ldp x15,x17,[sp,#48]\n" \
"ldr x18,[sp,#64]\n" \
"ldp q8,q9,[sp,#80]\n" \
"ldp q10,q11,[sp,#112]\n" \
"ldp q12,q13,[sp,#144]\n" \
"ldp q14,q15,[sp,#176]\n" \
"ldp q16,q17,[sp,#208]\n" \
"ldp q18,q19,[sp,#240]\n" \
"ldp q20,q21,[sp,#272]\n" \
"ldp q22,q23,[sp,#304]\n" \
"ldp q24,q25,[sp,#336]\n" \
"ldp q26,q27,[sp,#368]\n" \
"ldp q28,q29,[sp,#400]\n" \
"ldp q30,q31,[sp,#432]\n" \
"add sp,sp,#464\n"
__asm__(".text\n.align 2\n"
".globl ee_tail_before_trampoline\n.type ee_tail_before_trampoline,%function\n"
"ee_tail_before_trampoline:\n"
EE_SAVE_LIVE
"mov x2,x0\nmov x1,x22\nmov x0,#0\nmov x3,x30\nbl capture_ee_transition\n"
EE_RESTORE_LIVE
"strb wzr,[x29,#0xcd]\nstr w0,[x29,#0x90]\nmov x0,x22\nstr x21,[x29,#0xd0]\n"
"adrp x16,ee_tail_before_continue\nldr x16,[x16,#:lo12:ee_tail_before_continue]\nbr x16\n"
".globl ee_tail_after_trampoline\n.type ee_tail_after_trampoline,%function\n"
"ee_tail_after_trampoline:\n"
EE_SAVE_LIVE
"mov x2,#0\nmov x1,x22\nmov x0,#1\nmov x3,x30\nbl capture_ee_transition\n"
EE_RESTORE_LIVE
"str wzr,[x29,#0xa0]\nldr w0,[x20,#0x724]\nmov x1,x23\nstr w0,[x29,#0xb8]\n"
"adrp x16,ee_tail_after_continue\nldr x16,[x16,#:lo12:ee_tail_after_continue]\nbr x16\n"
".globl ee_wrapper_trampoline\n.type ee_wrapper_trampoline,%function\n"
"ee_wrapper_trampoline:\n"
PROBE_SAVE_ARGS
"mov x2,x1\nmov x1,x0\nmov x0,#2\nmov x3,x30\nbl capture_ee_transition\n"
PROBE_RESTORE_ARGS
"stp x29,x30,[sp,#-48]!\nmov x29,sp\nstp x19,x20,[sp,#16]\nmov x19,x0\n"
"adrp x16,ee_wrapper_continue\nldr x16,[x16,#:lo12:ee_wrapper_continue]\nbr x16\n");
extern void ee_tail_before_trampoline(void), ee_tail_after_trampoline(void), ee_wrapper_trampoline(void);
static void install_ee_transition_trace(unsigned long base) {
    static const unsigned int expected[3][4] = {
        {0x390337bf,0xb90093a0,0xaa1603e0,0xf9006bb5},
        {0xb900a3bf,0xb9472680,0xaa1703e1,0xb900bba0},
        {0xa9bd7bfd,0x910003fd,0xa90153f3,0xaa0003f3}
    };
    const unsigned long offsets[3] = {0x339fc60UL,0x339fc84UL,0x338d998UL};
    for (unsigned int i=0;i<3;i++) for (unsigned int j=0;j<4;j++)
        if (((const unsigned int *)(base+offsets[i]))[j] != expected[i][j]) {
            record("EE_TRANSITION_REFUSED ", "original bytes differ; no EE probes installed");
            return;
        }
    ee_tail_before_continue=(void *)(base+offsets[0]+16);
    ee_tail_after_continue=(void *)(base+offsets[1]+16);
    ee_wrapper_continue=(void *)(base+offsets[2]+16);
    arm_entry_probe(base+offsets[0],expected[0],ee_tail_before_trampoline,ee_tail_before_continue,"EE before original write-one call");
    arm_entry_probe(base+offsets[1],expected[1],ee_tail_after_trampoline,ee_tail_after_continue,"EE after original commit call");
    arm_entry_probe(base+offsets[2],expected[2],ee_wrapper_trampoline,ee_wrapper_continue,"EE original wrapper write entry");
}

/* model17c entry observations precede the original setter's prerequisite call and stores. */
static unsigned int model17c_observer_enabled, model17c_observer_seen;
static void *model17c_setter_continue;
static const unsigned int model17c_setter_expected[4] = {
    0xa9bd7bfd, 0xd2800084, 0x910003fd, 0xa90153f3
};
static long model17c_observe_read(int fd, unsigned long pointer, unsigned long offset,
                                void *value, unsigned long size, int *error) {
    if (fd < 0 || !pointer) { *error = fd < 0 ? EBADF : EFAULT; return -1; }
    if (pointer > 0x7fffffffffffffffUL || offset > 0x7fffffffffffffffUL - pointer ||
        size - 1 > 0x7fffffffffffffffUL - pointer - offset) {
        *error = EOVERFLOW;
        return -1;
    }
    long bytes = pread(fd, value, size, (long)(pointer + offset));
    *error = bytes < 0 ? *__errno_location() : 0;
    return bytes;
}
void capture_model17c_setter(unsigned long transaction, unsigned int new_value,
                             unsigned long caller) {
    int saved_errno = *__errno_location();
    if (!__atomic_load_n(&model17c_observer_enabled, __ATOMIC_RELAXED) ||
        __atomic_load_n(&model17c_observer_seen, __ATOMIC_RELAXED) >= 16) return;
    unsigned long current = 0, descriptor = 0, scope = 0, descriptor8 = 0;
    unsigned int model_id = 0, descriptor10 = 0, before = 0;
    long reads[7] = {-1,-1,-1,-1,-1,-1,-1};
    int errors[7] = {ENODATA,ENODATA,ENODATA,ENODATA,ENODATA,ENODATA,ENODATA};
    int fd = open("/proc/self/mem", 0);
    int open_error = fd < 0 ? *__errno_location() : 0;
    reads[2] = model17c_observe_read(fd, transaction, 0x10, &model_id, 4, &errors[2]);
    reads[0] = model17c_observe_read(fd, transaction, 0, &current, 8, &errors[0]);
    int id_match = reads[2] == 4 && model_id == 0x17c;
    int pointer_match = reads[0] == 8 && current == appfw_base + 0x7e5d570UL;
    if (!id_match && !pointer_match && reads[2] == 4 && reads[0] == 8) {
        if (fd >= 0) close(fd);
        *__errno_location() = saved_errno;
        return;
    }
    unsigned int n = __atomic_add_fetch(&model17c_observer_seen, 1, __ATOMIC_RELAXED);
    if (n > 16) {
        if (fd >= 0) close(fd);
        *__errno_location() = saved_errno;
        return;
    }
    reads[1] = model17c_observe_read(fd, transaction, 8, &descriptor, 8, &errors[1]);
    reads[3] = model17c_observe_read(fd, transaction, 0x18, &scope, 8, &errors[3]);
    if (reads[1] == 8) {
        reads[4] = model17c_observe_read(fd, descriptor, 8, &descriptor8, 8, &errors[4]);
        reads[5] = model17c_observe_read(fd, descriptor, 0x10, &descriptor10, 4, &errors[5]);
    }
    if (reads[0] == 8)
        reads[6] = model17c_observe_read(fd, current, 0, &before, 4, &errors[6]);
    int close_rc = fd < 0 ? -1 : close(fd);
    int close_error = fd < 0 ? EBADF : close_rc < 0 ? *__errno_location() : 0;
    long caller_offset = caller >= appfw_base && caller - appfw_base < 0x6000000UL ?
        (long)(caller - appfw_base) : -1;
    char text[1024];
    snprintf(text, sizeof text,
             "site=setter n=%u pid=%d tid=%ld caller_raw=%#lx caller_app=%#lx w1=%#x txn=%#lx current_ptr=%#lx descriptor_ptr=%#lx model_id=%#x scope=%#lx descriptor8=%#lx descriptor10=%#x current_before=%#x identity=%s open_rc=%d open_errno=%d reads=%ld/%ld/%ld/%ld/%ld/%ld/%ld read_errno=%d/%d/%d/%d/%d/%d/%d close_rc=%d close_errno=%d quota=model17c16 observation_only=1 atomic_snapshot=0 phase=before_store original_store_observed=0 return_not_observed=1 original_return_observed=0",
             n, getpid(), syscall(178), caller, caller_offset, new_value, transaction,
             current, descriptor, model_id, scope, descriptor8, descriptor10, before,
             id_match ? "model_id" : pointer_match ? "current_ptr" : "unresolved",
             fd, open_error, reads[0], reads[1], reads[2], reads[3], reads[4], reads[5], reads[6],
             errors[0], errors[1], errors[2], errors[3], errors[4], errors[5], errors[6],
             close_rc, close_error);
    record("SHUTTER_DETAIL_MODEL17C ", text);
    *__errno_location() = saved_errno;
}
static unsigned int model17c_restore_enabled, model17c_restore_seen;
static unsigned long model17c_restore_base, model17c_restore_adrp_page;
static void *model17c_restore_continue __attribute__((used));
static const unsigned int model17c_restore_expected[4] = {
    0xa9be7bfd, 0x910003fd, 0xf9000bf3, 0xf002c573
};
/* This decodes only the pinned fourth instruction at its original PC, never a relocator. */
static int model17c_restore_page(unsigned long base, unsigned int opcode, unsigned long *page) {
    if (!page || !base) return -EFAULT;
    if (base & 0xfffUL) return -ENOTSUP;
    if (base > 0x7fffffffffffffffUL - 0x835f8d3UL) return -EOVERFLOW;
    if (opcode != 0xf002c573u || (opcode & 0x9f00001fu) != 0x90000013u) return -ENOTSUP;
    unsigned int imm21 = ((opcode >> 29) & 3u) | (((opcode >> 5) & 0x7ffffu) << 2);
    long displacement = ((long)(imm21 ^ 0x100000u) - 0x100000L) * 4096L;
    unsigned long original_page = (unsigned long)((long)(0x2aa31c8UL & ~0xfffUL) + displacement);
    unsigned long runtime_page = (unsigned long)((long)((base + 0x2aa31c8UL) & ~0xfffUL) + displacement);
    if (original_page != 0x8352000UL || runtime_page != base + original_page) return -ENOTSUP;
    *page = runtime_page;
    return 0;
}
static unsigned int model17c_publish_enabled, model17c_publish_seen;
static unsigned long model17c_publish_base;
static void *model17c_publish_continue __attribute__((used));
static const unsigned int model17c_publish_expected[4] = {
    0xa9b97bfd, 0x910003fd, 0xa90153f3, 0xaa0003f3
};
/* site 0=restore, 1=pre-arm baseline, 2=descriptor publication; all reads are ordered, not atomic. */
static void model17c_observe_values(unsigned long base, unsigned long caller,
                                   unsigned int n, unsigned int site, unsigned long input) {
    int saved_errno = *__errno_location();
    unsigned int current = 0, saved = 0, descriptor0 = 0, descriptor10 = 0, input_value = 0;
    unsigned long descriptor8 = 0;
    long reads[5];
    int errors[5], input_error = ENODATA;
    int fd = open("/proc/self/mem", 0);
    int open_error = fd < 0 ? *__errno_location() : 0;
    long input_bytes = site == 2 ? model17c_observe_read(fd, input, 0, &input_value, 4, &input_error) : -1;
    reads[0] = model17c_observe_read(fd, base, 0x7e5d570, &current, 4, errors);
    reads[1] = model17c_observe_read(fd, base, 0x835f8d0, &saved, 4, errors + 1);
    reads[2] = model17c_observe_read(fd, base, 0x7e5d578, &descriptor0, 4, errors + 2);
    reads[3] = model17c_observe_read(fd, base, 0x7e5d580, &descriptor8, 8, errors + 3);
    reads[4] = model17c_observe_read(fd, base, 0x7e5d588, &descriptor10, 4, errors + 4);
    int close_rc = fd < 0 ? -1 : close(fd);
    int close_error = fd < 0 ? EBADF : close_rc < 0 ? *__errno_location() : 0;
    long caller_offset = base && caller >= base && caller - base < 0x6000000UL ?
        (long)(caller - base) : -1;
    char text[1536];
    snprintf(text, sizeof text,
             "site=%s n=%u pid=%d tid=%ld base=%#lx caller_raw=%#lx caller_app=%#lx model_id=0x17c input_ptr=%#lx input_u32=%#x input_rc=%ld input_errno=%d current_before=%#x saved_u32=%#x descriptor0=%#x descriptor8=%#lx descriptor10=%#x saved_source=descriptor0_via_2aa319c alias_unproven=1 read_order=current_u32/saved_u32/descriptor0_u32/descriptor8_u64/descriptor10_u32 input_read_before_fields=%u open_rc=%d open_errno=%d reads=%ld/%ld/%ld/%ld/%ld read_errno=%d/%d/%d/%d/%d close_rc=%d close_errno=%d quota=%s observation_only=1 atomic_snapshot=0 phase=%s original_store_observed=0 return_not_observed=1 original_return_observed=0 return_unknown=1",
             site == 1 ? "baseline" : site == 2 ? "publish" : "restore", n, getpid(), syscall(178), base,
             caller, caller_offset, input, input_value, input_bytes, input_error,
             current, saved, descriptor0, descriptor8, descriptor10, site == 2,
             fd, open_error, reads[0], reads[1], reads[2], reads[3], reads[4],
             errors[0], errors[1], errors[2], errors[3], errors[4], close_rc, close_error,
             site == 1 ? "install_attempt" : site == 2 ? "model17c_publish16" : "model17c_restore16",
             site == 1 ? "install_before_arm" : "before_store");
    record(site == 1 ? "SHUTTER_DETAIL_MODEL17C_BASELINE " : "SHUTTER_DETAIL_MODEL17C ", text);
    *__errno_location() = saved_errno;
}
void capture_model17c_restore(unsigned long caller) {
    if (!__atomic_load_n(&model17c_restore_enabled, __ATOMIC_ACQUIRE) ||
        __atomic_load_n(&model17c_restore_seen, __ATOMIC_RELAXED) >= 16) return;
    unsigned int n = __atomic_add_fetch(&model17c_restore_seen, 1, __ATOMIC_RELAXED);
    if (n <= 16) model17c_observe_values(model17c_restore_base, caller, n, 0, 0);
}
void capture_model17c_publish(unsigned long input, unsigned long caller) {
    if (!__atomic_load_n(&model17c_publish_enabled, __ATOMIC_ACQUIRE) ||
        __atomic_load_n(&model17c_publish_seen, __ATOMIC_RELAXED) >= 16) return;
    unsigned int n = __atomic_add_fetch(&model17c_publish_seen, 1, __ATOMIC_RELAXED);
    if (n <= 16) model17c_observe_values(model17c_publish_base, caller, n, 2, input);
}
__asm__(".text\n"
".globl model17c_setter_trampoline\n"
".type model17c_setter_trampoline, %function\n"
"model17c_setter_trampoline:\n"
PROBE_SAVE_ARGS
"    mov x2, x30\n"
"    bl capture_model17c_setter\n"
PROBE_RESTORE_ARGS
"    .inst 0xa9bd7bfd\n"
"    .inst 0xd2800084\n"
"    .inst 0x910003fd\n"
"    .inst 0xa90153f3\n"
"    adrp x16, model17c_setter_continue\n"
"    ldr x16, [x16, #:lo12:model17c_setter_continue]\n"
"    br x16\n"
".globl model17c_restore_trampoline\n"
".type model17c_restore_trampoline, %function\n"
"model17c_restore_trampoline:\n"
PROBE_SAVE_ARGS
"    mov x0, x30\n"
"    bl capture_model17c_restore\n"
PROBE_RESTORE_ARGS
"    .inst 0xa9be7bfd\n"
"    .inst 0x910003fd\n"
"    .inst 0xf9000bf3\n"
"    adrp x16, model17c_restore_adrp_page\n"
"    ldr x19, [x16, #:lo12:model17c_restore_adrp_page]\n"
"    adrp x16, model17c_restore_continue\n"
"    ldr x16, [x16, #:lo12:model17c_restore_continue]\n"
"    br x16\n"
".globl model17c_publish_trampoline\n"
".type model17c_publish_trampoline, %function\n"
"model17c_publish_trampoline:\n"
PROBE_SAVE_ARGS
"    mov x1, x30\n"
"    bl capture_model17c_publish\n"
PROBE_RESTORE_ARGS
"    .inst 0xa9b97bfd\n"
"    .inst 0x910003fd\n"
"    .inst 0xa90153f3\n"
"    .inst 0xaa0003f3\n"
"    adrp x16, model17c_publish_continue\n"
"    ldr x16, [x16, #:lo12:model17c_publish_continue]\n"
"    br x16\n"
);
extern void model17c_setter_trampoline(void);
extern void model17c_restore_trampoline(void);
extern void model17c_publish_trampoline(void);
/* These two entries are only 4-byte aligned; keep the house stub but store its literal as u32s. */
static int model17c_arm_readonly_entry(unsigned long target, const unsigned int expected[4],
                                      void (*trampoline)(void), const char *label) {
    if (memcmp((const void *)target, expected, 16)) return -EILSEQ;
    unsigned long page = target & ~0xfffUL;
    if (mprotect((void *)page, 4096, 7) != 0) return -*__errno_location();
    unsigned int *code = (unsigned int *)target;
    unsigned long address = (unsigned long)trampoline;
    code[0] = 0x58000050u;
    code[1] = 0xd61f0200u;
    code[2] = (unsigned int)address;
    code[3] = (unsigned int)(address >> 32);
    clear_cache_range((void *)target, 16);
    int rc = mprotect((void *)page, 4096, 5) != 0 ? -*__errno_location() : 0;
    record("ENTRY_PROBE_ARMED ", label);
    return rc;
}
static void install_model17c_restore_observer(unsigned long base) {
    int saved_errno = *__errno_location();
    unsigned int original[4] = {0}, patched[4] = {0};
    unsigned long decoded_page = 0, literal_readback = 0;
    long literal_bytes = -1, patch_bytes = -1;
    int literal_error = ENODATA, patch_error = ENODATA, arm_rc = 0, arm_attempted = 0;
    int fd = open("/proc/self/mem", 0);
    int open_error = fd < 0 ? *__errno_location() : 0, read_error = 0;
    long bytes = model17c_observe_read(fd, base, 0x2aa31bc, original, 16, &read_error);
    int rc = fd < 0 ? -open_error : bytes != 16 ? -(read_error ? read_error : EIO) :
        memcmp(original, model17c_restore_expected, sizeof original) ? -EILSEQ :
        model17c_restore_page(base, original[3], &decoded_page);
    if (!rc && model17c_restore_base && model17c_restore_base != base) rc = -ENOTSUP;
    if (!rc) {
        model17c_restore_base = base;
        model17c_restore_adrp_page = decoded_page;
        model17c_restore_continue = (void *)(base + 0x2aa31ccUL);
        literal_bytes = model17c_observe_read(fd, (unsigned long)&model17c_restore_adrp_page,
                                            0, &literal_readback, 8, &literal_error);
        if (literal_bytes != 8) rc = -(literal_error ? literal_error : EIO);
        else if (literal_readback != decoded_page) rc = -EILSEQ;
    }
    if (!rc) {
        __atomic_store_n(&model17c_restore_enabled, 1, __ATOMIC_RELEASE);
        arm_attempted = 1;
        arm_rc = model17c_arm_readonly_entry(base + 0x2aa31bcUL, model17c_restore_expected,
            model17c_restore_trampoline, "model17c restore 0x2aa31bc");
        patch_bytes = model17c_observe_read(fd, base, 0x2aa31bc, patched, 16, &patch_error);
        const unsigned long stub[2] = {0xd61f020058000050UL, (unsigned long)model17c_restore_trampoline};
        rc = arm_rc ? arm_rc : patch_bytes != 16 ? -(patch_error ? patch_error : EIO) :
            memcmp(patched, stub, sizeof patched) ? -EILSEQ : 0;
    }
    int close_rc = fd < 0 ? -1 : close(fd);
    int close_error = fd < 0 ? EBADF : close_rc < 0 ? *__errno_location() : 0;
    char text[768];
    snprintf(text, sizeof text,
             "site=restore pid=%d target=appFw+0x2aa31bc base=%#lx rc=%d errno=%d open_rc=%d open_errno=%d read_rc=%ld read_errno=%d original_words=%08x/%08x/%08x/%08x decoded_page=%#lx literal_read_rc=%ld literal_read_errno=%d literal_readback=%#lx arm_attempted=%d arm_rc=%d arm_errno=%d patch_read_rc=%ld patch_read_errno=%d patch_words=%08x/%08x/%08x/%08x close_rc=%d close_errno=%d observation_only=1 original_store_observed=0 return_not_observed=1",
             getpid(), base, rc, rc < 0 ? -rc : 0, fd, open_error, bytes, read_error,
             original[0], original[1], original[2], original[3], decoded_page,
             literal_bytes, literal_error, literal_readback, arm_attempted, arm_rc,
             arm_rc < 0 ? -arm_rc : 0, patch_bytes, patch_error,
             patched[0], patched[1], patched[2], patched[3], close_rc, close_error);
    record("SHUTTER_DETAIL_MODEL17C_PROBE ", text);
    *__errno_location() = saved_errno;
}
static void install_model17c_publish_observer(unsigned long base) {
    int saved_errno = *__errno_location();
    unsigned int original[4] = {0}, patched[4] = {0};
    int arm_attempted = 0, arm_rc = 0, patch_error = ENODATA;
    long patch_bytes = -1;
    int fd = open("/proc/self/mem", 0);
    int open_error = fd < 0 ? *__errno_location() : 0, read_error = 0;
    long bytes = model17c_observe_read(fd, base, 0x2aeff5c, original, 16, &read_error);
    int rc = fd < 0 ? -open_error : bytes != 16 ? -(read_error ? read_error : EIO) :
        memcmp(original, model17c_publish_expected, sizeof original) ? -EILSEQ :
        !base ? -EFAULT : (base & 0xfffUL) ? -ENOTSUP :
        base > 0x7fffffffffffffffUL - 0x835f8d3UL ? -EOVERFLOW : 0;
    if (!rc && model17c_publish_base && model17c_publish_base != base) rc = -ENOTSUP;
    if (!rc) {
        model17c_publish_base = base;
        model17c_publish_continue = (void *)(base + 0x2aeff6cUL);
        __atomic_store_n(&model17c_publish_enabled, 1, __ATOMIC_RELEASE);
        arm_attempted = 1;
        arm_rc = model17c_arm_readonly_entry(base + 0x2aeff5cUL, model17c_publish_expected,
            model17c_publish_trampoline, "model17c publish 0x2aeff5c");
        patch_bytes = model17c_observe_read(fd, base, 0x2aeff5c, patched, 16, &patch_error);
        const unsigned long stub[2] = {0xd61f020058000050UL, (unsigned long)model17c_publish_trampoline};
        rc = arm_rc ? arm_rc : patch_bytes != 16 ? -(patch_error ? patch_error : EIO) :
            memcmp(patched, stub, sizeof patched) ? -EILSEQ : 0;
    }
    int close_rc = fd < 0 ? -1 : close(fd);
    int close_error = fd < 0 ? EBADF : close_rc < 0 ? *__errno_location() : 0;
    char text[768];
    snprintf(text, sizeof text,
             "site=publish pid=%d target=appFw+0x2aeff5c base=%#lx rc=%d errno=%d open_rc=%d open_errno=%d read_rc=%ld read_errno=%d original_words=%08x/%08x/%08x/%08x arm_attempted=%d arm_rc=%d arm_errno=%d patch_read_rc=%ld patch_read_errno=%d patch_words=%08x/%08x/%08x/%08x close_rc=%d close_errno=%d observation_only=1 original_store_observed=0 return_not_observed=1",
             getpid(), base, rc, rc < 0 ? -rc : 0, fd, open_error, bytes, read_error,
             original[0], original[1], original[2], original[3], arm_attempted, arm_rc,
             arm_rc < 0 ? -arm_rc : 0, patch_bytes, patch_error,
             patched[0], patched[1], patched[2], patched[3], close_rc, close_error);
    record("SHUTTER_DETAIL_MODEL17C_PROBE ", text);
    *__errno_location() = saved_errno;
}
static void install_model17c_observer(unsigned long base) {
    int saved_errno = *__errno_location();
    model17c_observe_values(base, 0, 0, 1, 0);
    unsigned int original[4] = {0};
    int fd = open("/proc/self/mem", 0);
    int open_error = fd < 0 ? *__errno_location() : 0, read_error = 0;
    long bytes = model17c_observe_read(fd, base, 0x267b698, original, 16, &read_error);
    int close_rc = fd < 0 ? -1 : close(fd);
    int close_error = fd < 0 ? EBADF : close_rc < 0 ? *__errno_location() : 0;
    int rc = fd < 0 ? -open_error : bytes != 16 ? -(read_error ? read_error : EIO) :
        memcmp(original, model17c_setter_expected, sizeof original) ? -EILSEQ : 0;
    if (!rc) {
        model17c_setter_continue = (void *)(base + 0x267b6a8UL);
        __atomic_store_n(&model17c_observer_enabled, 1, __ATOMIC_RELAXED);
        rc = arm_entry_probe(base + 0x267b698UL, model17c_setter_expected,
            model17c_setter_trampoline, model17c_setter_continue, "model17c setter 0x267b698");
    }
    char text[512];
    snprintf(text, sizeof text,
             "site=setter pid=%d target=appFw+0x267b698 rc=%d errno=%d open_rc=%d open_errno=%d read_rc=%ld read_errno=%d close_rc=%d close_errno=%d original_words=%08x/%08x/%08x/%08x observation_only=1 original_store_observed=0",
             getpid(), rc, rc < 0 ? -rc : 0, fd, open_error, bytes, read_error, close_rc,
             close_error, original[0], original[1], original[2], original[3]);
    record("SHUTTER_DETAIL_MODEL17C_PROBE ", text);
    install_model17c_restore_observer(base);
    install_model17c_publish_observer(base);
    *__errno_location() = saved_errno;
}
/* Read-only shutter detail probes.  The receiver-return probe at 0x1e79158
   was retired after an isolated AppFw instruction fault; final handlers are
   observed only at their original function entries.  No event, return value or
   manager field is changed. */
static void *shutter_detail_canonical_continue, *shutter_detail_target_continue;
static void *shutter_detail_half_continue, *shutter_detail_release_continue;
static void *shutter_detail_full_continue, *shutter_detail_extra_continue;
static void *shutter_flow_core_continue, *shutter_flow_final_continue, *shutter_flow_send_continue;
static void *shutter_api_call_continue, *shutter_api_wrapper_continue, *shutter_api_execute_continue;
static void *shutter_mode0_continue, *shutter_mode1_continue, *shutter_mode2_continue;
static void *shutter_mode_exec_continue;
static void *shutter_mode_model_continue;
static void *shutter_mode_rep_continue, *shutter_mode_scr_continue, *shutter_mode_exposure_continue;
static void *shutter_mode_feature_continue, *shutter_mode_feature_join_continue;
static void *system_mode_gate_continue, *system_mode_start_continue, *system_mode_write_continue;
static void *system_mode_still_continue, *system_mode_movie_continue;
static void *system_mode_api_start_ee_continue, *system_mode_api_forced_continue;
static void *ee_sequence_request_continue, *ee_sequence_factory_continue, *ee_sequence_run_continue;
static void *ee_sequence_enqueue_continue;
static void *feature_detail_map_continue, *feature_detail_lookup_continue, *feature_detail_check_continue;
static void *ee_sequence_restart_run_continue, *ee_sequence_resume_run_continue;
static void *ee_sequence_still_lower_continue, *ee_sequence_movie_lower_continue;
static void *ee_sequence_still_send_continue, *ee_sequence_movie_send_continue;
static void *sequence_create_continue, *mode_factory_table_continue, *mode_factory_direct_continue;
static void *mode_dependency_continue, *mode_schedule_continue, *clock_sequence_continue;
static int shutter_detail_code(unsigned int code) {
    return code == 0x02060000 || code == 0x02060001 ||
           code == 0x02070000 || code == 0x020f0007 ||
           code == 0x02130000 || code == 0x02130001;
}
static int shutter_detail_mode_code(unsigned int code) {
    return code >= 0x02240000 && code <= 0x02240006;
}
void capture_shutter_detail_dispatch(unsigned long canonical, unsigned long controller,
                                     unsigned long frame) {
    int saved_errno = *__errno_location();
    unsigned int raw = 0;
    int fd = open("/proc/self/mem", 0);
    long bytes = fd < 0 ? -1 : pread(fd, &raw, sizeof raw, (long)(frame + 44));
    if (fd >= 0) close(fd);
    if (bytes == sizeof raw && (shutter_detail_code(raw) || shutter_detail_mode_code(raw))) {
        static unsigned int count;
        unsigned int n = __atomic_add_fetch(&count, 1, __ATOMIC_RELAXED);
        if (n <= 32) {
            char text[256];
            snprintf(text, sizeof text,
                     "n=%u tid=%ld raw=%#x canonical=%#lx controller=%#lx frame=%#lx raw_bytes=%ld",
                     n, syscall(178), raw, canonical, controller, frame, bytes);
            record("SHUTTER_DISPATCH ", text);
        }
    }
    *__errno_location() = saved_errno;
}
void capture_shutter_detail_target(unsigned long object, unsigned long event,
                                   unsigned long frame, unsigned long controller) {
    int saved_errno = *__errno_location();
    unsigned int raw = 0;
    unsigned long vtable = 0, target = 0;
    int fd = open("/proc/self/mem", 0);
    long raw_bytes = fd < 0 ? -1 : pread(fd, &raw, sizeof raw, (long)(frame + 44));
    long vtable_bytes = fd < 0 ? -1 : pread(fd, &vtable, sizeof vtable, (long)object);
    long target_bytes = fd < 0 || vtable_bytes != sizeof vtable ? -1 :
        pread(fd, &target, sizeof target, (long)(vtable + 16));
    if (fd >= 0) close(fd);
    if (raw_bytes == sizeof raw && (shutter_detail_code(raw) || shutter_detail_mode_code(raw))) {
        static unsigned int count;
        unsigned int n = __atomic_add_fetch(&count, 1, __ATOMIC_RELAXED);
        if (n <= 32) {
            long offset = target >= appfw_base && target < appfw_base + 0x6000000UL ?
                (long)(target - appfw_base) : -1;
            char text[384];
            snprintf(text, sizeof text,
                     "n=%u tid=%ld raw=%#x object=%#lx event=%#lx controller=%#lx vtable=%#lx target=%#lx target_appfw_offset=%#lx reads=%ld/%ld/%ld",
                     n, syscall(178), raw, object, event, controller, vtable, target,
                     offset, raw_bytes, vtable_bytes, target_bytes);
            record("SHUTTER_TARGET ", text);
        }
    }
    *__errno_location() = saved_errno;
}
void capture_shutter_detail_handler(unsigned long object, unsigned long event,
                                    unsigned long handler) {
    int saved_errno = *__errno_location();
    unsigned int words[4] = {0}, state[4] = {0};
    int fd = open("/proc/self/mem", 0);
    long event_bytes = fd < 0 ? -1 : pread(fd, words, sizeof words, (long)event);
    long state0 = fd < 0 ? -1 : pread(fd, state, 4, (long)(appfw_base + 0x7e5c408UL));
    long state1 = fd < 0 ? -1 : pread(fd, state+1, 4, (long)(appfw_base + 0x7e5d428UL));
    long state2 = fd < 0 ? -1 : pread(fd, state+2, 4, (long)(appfw_base + 0x7e71f00UL));
    long state3 = fd < 0 ? -1 : pread(fd, state+3, 4, (long)(appfw_base + 0x7e5d498UL));
    if (fd >= 0) close(fd);
    if (event_bytes == sizeof words &&
        (shutter_detail_code(words[3]) || words[3] == 0x020f0000)) {
        static unsigned int count;
        unsigned int n = __atomic_add_fetch(&count, 1, __ATOMIC_RELAXED);
        if (n <= 32) {
            char text[448];
            snprintf(text, sizeof text,
                     "n=%u tid=%ld handler=appFw+%#lx object=%#lx event=%#lx code=%#x state_c408=%#x state_d428=%#x state_71f00=%#x state_d498=%#x reads=%ld/%ld/%ld/%ld/%ld",
                     n, syscall(178), handler, object, event, words[3], state[0], state[1],
                     state[2], state[3], event_bytes, state0, state1, state2, state3);
            record("SHUTTER_HANDLER ", text);
        }
    }
    *__errno_location() = saved_errno;
}
void capture_shutter_flow(unsigned long site, unsigned long a0, unsigned long a1,
                          unsigned long a2, unsigned long a3) {
    int saved_errno = *__errno_location();
    if (site > 2) { *__errno_location() = saved_errno; return; }
    unsigned int code = 0, id = 0, state[3] = {0};
    long code_bytes = -1, id_bytes = -1, state0 = -1, state1 = -1, state2 = -1;
    unsigned int press_gate[3] = {0}, direct_gate[5] = {0};
    unsigned char inhibit = 0, direct_block = 0;
    long local_bytes = -1, transition_bytes = -1, inhibit_bytes = -1, duplicate_bytes = -1;
    long direct_reads[6] = {-1, -1, -1, -1, -1, -1};
    int fd = open("/proc/self/mem", 0);
    if (site == 0) code_bytes = fd < 0 ? -1 : pread(fd, &code, 4, (long)(a0 + 12));
    if (site == 1) code_bytes = fd < 0 ? -1 : pread(fd, &code, 4, (long)(a0 - 0x10));
    if (site == 2) id_bytes = fd < 0 ? -1 : pread(fd, &id, 4, (long)a1);
    if (site < 2) {
        state0 = fd < 0 ? -1 : pread(fd, state, 4, (long)(appfw_base + 0x7e5d428UL));
        state1 = fd < 0 ? -1 : pread(fd, state+1, 4, (long)(appfw_base + 0x7e5d498UL));
        state2 = fd < 0 ? -1 : pread(fd, state+2, 4, (long)(appfw_base + 0x7e5c408UL));
    }
    if (site == 0 && code_bytes == 4 && code == 0x02070000 && fd >= 0) {
        /* Inputs to the direct dispatch preceding the screen-controller event. */
        static const unsigned long offsets[] = {0x7e6efb0UL, 0x7ed9ac0UL, 0x7e6f070UL, 0x7e82310UL};
        direct_reads[0] = pread(fd, direct_gate, 4, (long)a1);
        for (unsigned int i = 0; i < sizeof offsets / sizeof offsets[0]; ++i)
            direct_reads[i + 1] = pread(fd, direct_gate + i + 1, 4, (long)(appfw_base + offsets[i]));
        direct_reads[5] = pread(fd, &direct_block, 1, (long)(appfw_base + 0x8333ba5UL));
    }
    if (site == 1 && code_bytes == 4 && code == 0x02070000) {
        local_bytes = fd < 0 ? -1 : pread(fd, press_gate, 4, (long)a0);
        transition_bytes = fd < 0 ? -1 : pread(fd, press_gate+1, 4, (long)(appfw_base + 0x7e67fc8UL));
        inhibit_bytes = fd < 0 ? -1 : pread(fd, &inhibit, 1, (long)(appfw_base + 0x83337e3UL));
        duplicate_bytes = fd < 0 ? -1 : pread(fd, press_gate+2, 4, (long)(appfw_base + 0x7e5d570UL));
    }
    if (fd >= 0) close(fd);
    int match = site < 2 ? code_bytes == 4 &&
        (shutter_detail_code(code) || code == 0x020f0000) :
        id_bytes == 4 && (id == 0x347 || id == 0x40a || id == 0x37f || id == 0x3d80);
    if (match) {
        static unsigned int counts[3];
        unsigned int n = __atomic_add_fetch(&counts[site], 1, __ATOMIC_RELAXED);
        if (n <= 32) {
            const char *name = site == 0 ? "core" : site == 1 ? "final" : "send";
            char text[768];
            int written = snprintf(text, sizeof text,
                     "site=%s n=%u tid=%ld a0=%#lx a1=%#lx a2=%#lx a3=%#lx code=%#x id=%#x state_d428=%#x state_d498=%#x state_c408=%#x reads=%ld/%ld/%ld/%ld/%ld press_local=%#x transition_67fc8=%#x inhibit_83337e3=%#x duplicate_d570=%#x gate_reads=%ld/%ld/%ld/%ld observation_only=1 atomic_snapshot=0 original_branch_observed=0",
                     name, n, syscall(178), a0, a1, a2, a3, code, id,
                     state[0], state[1], state[2], code_bytes, id_bytes, state0, state1, state2,
                     press_gate[0], press_gate[1], inhibit, press_gate[2],
                     local_bytes, transition_bytes, inhibit_bytes, duplicate_bytes);
            if (site == 0 && code == 0x02070000 && written >= 0 && (size_t)written < sizeof text) {
                snprintf(text + written, sizeof text - (size_t)written,
                         " direct_inputs_v=1 direct_class=%#x direct_6efb0=%#x direct_d9ac0=%#x direct_6f070=%#x direct_82310=%#x direct_33ba5=%#x direct_reads=%ld/%ld/%ld/%ld/%ld/%ld",
                         direct_gate[0], direct_gate[1], direct_gate[2], direct_gate[3], direct_gate[4], direct_block,
                         direct_reads[0], direct_reads[1], direct_reads[2], direct_reads[3], direct_reads[4], direct_reads[5]);
            }
            record("SHUTTER_FLOW ", text);
        }
    }
    *__errno_location() = saved_errno;
}
void capture_shutter_api(unsigned long site, unsigned long a0, unsigned long a1,
                         unsigned long a2, unsigned long a3, unsigned long caller) {
    int saved_errno = *__errno_location();
    if (site > 2) { *__errno_location() = saved_errno; return; }
    unsigned int state[4] = {0};
    int fd = open("/proc/self/mem", 0);
    long option = fd < 0 ? -1 : pread(fd, state, 4, (long)(appfw_base + 0x7e5d498UL));
    long mode = fd < 0 ? -1 : pread(fd, state+1, 4, (long)(appfw_base + 0x7e5d428UL));
    long ee = fd < 0 ? -1 : pread(fd, state+2, 4, (long)(appfw_base + 0x7e67700UL));
    long transition = fd < 0 ? -1 : pread(fd, state+3, 4, (long)(appfw_base + 0x7e67fc8UL));
    if (fd >= 0) close(fd);
    static unsigned int counts[3];
    unsigned int n = __atomic_add_fetch(&counts[site], 1, __ATOMIC_RELAXED);
    if (n <= 32) {
        const char *name = site == 0 ? "call" : site == 1 ? "wrapper" : "execute";
        long caller_offset = caller >= appfw_base && caller < appfw_base + 0x6000000UL ?
            (long)(caller - appfw_base) : -1;
        char text[512];
        snprintf(text, sizeof text,
                 "site=%s n=%u tid=%ld a0=%#lx a1=%#lx a2=%#lx a3=%#lx caller=appFw+%#lx option_d498=%#x mode_d428=%#x ee_67700=%#x transition_67fc8=%#x reads=%ld/%ld/%ld/%ld",
                 name, n, syscall(178), a0, a1, a2, a3, caller_offset,
                 state[0], state[1], state[2], state[3], option, mode, ee, transition);
        record("SHUTTER_API ", text);
    }
    *__errno_location() = saved_errno;
}
void capture_shutter_mode(unsigned long site, unsigned long event,
                          unsigned long a1, unsigned long a2) {
    int saved_errno = *__errno_location();
    if (site > 2) { *__errno_location() = saved_errno; return; }
    unsigned int code = 0, state[8] = {0};
    int fd = open("/proc/self/mem", 0);
    long code_bytes = fd < 0 ? -1 : pread(fd, &code, 4, (long)(event + 12));
    long sw = fd < 0 ? -1 : pread(fd, state, 4, (long)(appfw_base + 0x7ee4778UL));
    long dial = fd < 0 ? -1 : pread(fd, state+1, 4, (long)(appfw_base + 0x7ee4750UL));
    long raw = fd < 0 ? -1 : pread(fd, state+2, 4, (long)(appfw_base + 0x7ecad30UL));
    long ee = fd < 0 ? -1 : pread(fd, state+3, 4, (long)(appfw_base + 0x7e67700UL));
    long transition = fd < 0 ? -1 : pread(fd, state+4, 4, (long)(appfw_base + 0x7e67fc8UL));
    long gate0 = fd < 0 ? -1 : pread(fd, state+5, 4, (long)(appfw_base + 0x7e5c050UL));
    long gate1 = fd < 0 ? -1 : pread(fd, state+6, 4, (long)(appfw_base + 0x7eddbc8UL));
    long gate2 = fd < 0 ? -1 : pread(fd, state+7, 4, (long)(appfw_base + 0x7e71a70UL));
    if (fd >= 0) close(fd);
    if (code_bytes == 4 && code >= 0x02240000 && code <= 0x02240006) {
        static unsigned int counts[3];
        unsigned int n = __atomic_add_fetch(&counts[site], 1, __ATOMIC_RELAXED);
        if (n <= 32) {
            char text[448];
            snprintf(text, sizeof text,
                     "site=mode%lu n=%u tid=%ld event=%#lx a1=%#lx a2=%#lx code=%#x switch=%#x dial=%#x raw_main=%#x ee_67700=%#x transition_67fc8=%#x gate_c050=%#x gate_dbc8=%#x gate_71a70=%#x reads=%ld/%ld/%ld/%ld/%ld/%ld/%ld/%ld/%ld",
                     site, n, syscall(178), event, a1, a2, code, state[0], state[1],
                     state[2], state[3], state[4], state[5], state[6], state[7],
                     code_bytes, sw, dial, raw, ee, transition, gate0, gate1, gate2);
            record("SHUTTER_MODE ", text);
        }
    }
    *__errno_location() = saved_errno;
}
void capture_shutter_mode_exec(unsigned long event, unsigned long mode,
                               unsigned long flag, unsigned long gate) {
    int saved_errno = *__errno_location();
    unsigned int code = 0, state[3] = {0};
    int fd = open("/proc/self/mem", 0);
    long code_bytes = fd < 0 ? -1 : pread(fd, &code, 4, (long)(event + 12));
    long mode_bytes = fd < 0 ? -1 : pread(fd, state, 4, (long)(appfw_base + 0x7e5d428UL));
    long ee_bytes = fd < 0 ? -1 : pread(fd, state+1, 4, (long)(appfw_base + 0x7e67700UL));
    long transition_bytes = fd < 0 ? -1 : pread(fd, state+2, 4, (long)(appfw_base + 0x7e67fc8UL));
    if (fd >= 0) close(fd);
    static unsigned int count;
    unsigned int n = __atomic_add_fetch(&count, 1, __ATOMIC_RELAXED);
    if (n <= 32) {
        char text[384];
        snprintf(text, sizeof text,
                 "site=exec n=%u tid=%ld event=%#lx mode=%#lx flag=%#lx gate=%#lx code=%#x current_d428=%#x ee_67700=%#x transition_67fc8=%#x reads=%ld/%ld/%ld/%ld",
                 n, syscall(178), event, mode, flag, gate, code, state[0], state[1], state[2],
                 code_bytes, mode_bytes, ee_bytes, transition_bytes);
        record("SHUTTER_MODE ", text);
    }
    *__errno_location() = saved_errno;
}
void capture_shutter_mode_model(unsigned long object, unsigned long event,
                                unsigned long caller) {
    int saved_errno = *__errno_location();
    unsigned int code = 0, argument = 0, state[7] = {0};
    int fd = open("/proc/self/mem", 0);
    long code_bytes = fd < 0 ? -1 : pread(fd, &code, 4, (long)(event + 12));
    long argument_bytes = fd < 0 ? -1 : pread(fd, &argument, 4, (long)(event + 16));
    long gate0 = fd < 0 ? -1 : pread(fd, state, 4, (long)(appfw_base + 0x7e5c050UL));
    long gate1 = fd < 0 ? -1 : pread(fd, state+1, 4, (long)(appfw_base + 0x7eddbc8UL));
    long gate2 = fd < 0 ? -1 : pread(fd, state+2, 4, (long)(appfw_base + 0x7e71a70UL));
    long ee = fd < 0 ? -1 : pread(fd, state+3, 4, (long)(appfw_base + 0x7e67700UL));
    long transition = fd < 0 ? -1 : pread(fd, state+4, 4, (long)(appfw_base + 0x7e67fc8UL));
    long sw = fd < 0 ? -1 : pread(fd, state+5, 4, (long)(appfw_base + 0x7ee4778UL));
    long dial = fd < 0 ? -1 : pread(fd, state+6, 4, (long)(appfw_base + 0x7ee4750UL));
    if (fd >= 0) close(fd);
    if (code_bytes == 4 && (shutter_detail_mode_code(code) ||
                            code == 0x04000005 || code == 0x04000032)) {
        static unsigned int count;
        unsigned int n = __atomic_add_fetch(&count, 1, __ATOMIC_RELAXED);
        if (n <= 32) {
            long caller_offset = caller >= appfw_base && caller < appfw_base + 0x6000000UL ?
                (long)(caller - appfw_base) : -1;
            char text[512];
            snprintf(text, sizeof text,
                     "site=model n=%u tid=%ld object=%#lx event=%#lx code=%#x argument=%#x switch=%#x dial=%#x gate_c050=%#x gate_dbc8=%#x gate_71a70=%#x ee_67700=%#x transition_67fc8=%#x reads=%ld/%ld/%ld/%ld/%ld/%ld/%ld/%ld/%ld caller=appFw+%#lx",
                     n, syscall(178), object, event, code, argument, state[5], state[6],
                     state[0], state[1], state[2], state[3], state[4], code_bytes,
                     argument_bytes, gate0, gate1, gate2, ee, transition, sw, dial, caller_offset);
            record("SHUTTER_MODE ", text);
        }
    }
    *__errno_location() = saved_errno;
}
void capture_shutter_mode_change(unsigned long site, unsigned long a0, unsigned long a1,
                                 unsigned long a2, unsigned long a3, unsigned long a4,
                                 unsigned long a5, unsigned long caller) {
    int saved_errno = *__errno_location();
    if (site > 2) { *__errno_location() = saved_errno; return; }
    unsigned int state[5] = {0};
    int fd = open("/proc/self/mem", 0);
    long sw = fd < 0 ? -1 : pread(fd, state, 4, (long)(appfw_base + 0x7ee4778UL));
    long dial = fd < 0 ? -1 : pread(fd, state+1, 4, (long)(appfw_base + 0x7ee4750UL));
    long raw = fd < 0 ? -1 : pread(fd, state+2, 4, (long)(appfw_base + 0x7ecad30UL));
    long ee = fd < 0 ? -1 : pread(fd, state+3, 4, (long)(appfw_base + 0x7e67700UL));
    long transition = fd < 0 ? -1 : pread(fd, state+4, 4, (long)(appfw_base + 0x7e67fc8UL));
    if (fd >= 0) close(fd);
    static unsigned int counts[3];
    unsigned int n = __atomic_add_fetch(&counts[site], 1, __ATOMIC_RELAXED);
    if (n <= 32) {
        const char *name = site == 0 ? "rep_boot" : site == 1 ? "scr0039" : "exposure";
        long caller_offset = caller >= appfw_base && caller < appfw_base + 0x6000000UL ?
            (long)(caller - appfw_base) : -1;
        char text[512];
        snprintf(text, sizeof text,
                 "site=%s n=%u tid=%ld a0=%#lx a1=%#lx a2=%#lx a3=%#lx a4=%#lx a5=%#lx switch=%#x dial=%#x raw_main=%#x ee_67700=%#x transition_67fc8=%#x reads=%ld/%ld/%ld/%ld/%ld caller=appFw+%#lx",
                 name, n, syscall(178), a0, a1, a2, a3, a4, a5, state[0], state[1],
                 state[2], state[3], state[4], sw, dial, raw, ee, transition, caller_offset);
        record("SHUTTER_MODE ", text);
    }
    *__errno_location() = saved_errno;
}
void capture_shutter_mode_feature(unsigned long site, unsigned long result,
                                  unsigned long prior, unsigned long changed,
                                  unsigned long event) {
    int saved_errno = *__errno_location();
    if (site > 1) { *__errno_location() = saved_errno; return; }
    unsigned int code = 0;
    int fd = open("/proc/self/mem", 0);
    long code_bytes = fd < 0 ? -1 : pread(fd, &code, 4, (long)(event + 12));
    if (fd >= 0) close(fd);
    if (code_bytes == 4 && (shutter_detail_mode_code(code) ||
                            code == 0x04000005 || code == 0x04000032)) {
        static unsigned int counts[2];
        unsigned int n = __atomic_add_fetch(&counts[site], 1, __ATOMIC_RELAXED);
        if (n <= 32) {
            char text[320];
            snprintf(text, sizeof text,
                     "site=%s n=%u tid=%ld event=%#lx code=%#x result=%#lx prior=%#lx changed=%#lx reads=%ld",
                     site ? "feature_or_exec_join" : "feature_available",
                     n, syscall(178), event, code, result, prior, changed, code_bytes);
            record("SHUTTER_MODE ", text);
        }
    }
    *__errno_location() = saved_errno;
}
void capture_system_mode(unsigned long site, unsigned long a0,
                         unsigned long a1, unsigned long caller) {
    int saved_errno = *__errno_location();
    if (site > 6) { *__errno_location() = saved_errno; return; }
    unsigned int state[7] = {0}, queue_ready = 0;
    int fd = open("/proc/self/mem", 0);
    long sys = fd < 0 ? -1 : pread(fd, state, 4, (long)(appfw_base + 0x7e5d428UL));
    long option = fd < 0 ? -1 : pread(fd, state+1, 4, (long)(appfw_base + 0x7e5d498UL));
    long sw = fd < 0 ? -1 : pread(fd, state+2, 4, (long)(appfw_base + 0x7ee4778UL));
    long dial = fd < 0 ? -1 : pread(fd, state+3, 4, (long)(appfw_base + 0x7ee4750UL));
    long remote = fd < 0 ? -1 : pread(fd, state+4, 4, (long)(appfw_base + 0x7e825f0UL));
    long ee = fd < 0 ? -1 : pread(fd, state+5, 4, (long)(appfw_base + 0x7e67700UL));
    long transition = fd < 0 ? -1 : pread(fd, state+6, 4, (long)(appfw_base + 0x7e67fc8UL));
    long queue = fd < 0 ? -1 : pread(fd, &queue_ready, 1, (long)(appfw_base + 0x7e4e608UL));
    if (fd >= 0) close(fd);
    static unsigned int counts[7];
    unsigned int n = __atomic_add_fetch(&counts[site], 1, __ATOMIC_RELAXED);
    unsigned int limit = site == 2 ? 64 : 24;
    if (n <= limit) {
        const char *names[7] = {"gate", "start", "write", "still", "movie", "api_start_ee", "api_forced"};
        long caller_offset = caller >= appfw_base && caller < appfw_base + 0x6000000UL ?
            (long)(caller - appfw_base) : -1;
        char text[512];
        snprintf(text, sizeof text,
                 "site=%s n=%u tid=%ld a0=%#lx a1=%#lx system_mode=%#x option=%#x switch=%#x dial=%#x remote=%#x ee_67700=%#x transition_67fc8=%#x queue_ready=%u reads=%ld/%ld/%ld/%ld/%ld/%ld/%ld/%ld caller=appFw+%#lx",
                 names[site], n, syscall(178), a0, a1, state[0], state[1], state[2],
                 state[3], state[4], state[5], state[6], queue_ready, sys, option, sw, dial,
                 remote, ee, transition, queue, caller_offset);
        record("SYSTEM_MODE ", text);
    }
    *__errno_location() = saved_errno;
}
void capture_ee_sequence(unsigned long site, unsigned long a0, unsigned long a1,
                         unsigned long a2, unsigned long a3, unsigned long caller) {
    int saved_errno = *__errno_location();
    if (site > 9) { *__errno_location() = saved_errno; return; }
    unsigned int state[5] = {0}, object_id = 0, type = 0, argument = 0, queue_ready = 0;
    unsigned long control = 0;
    int fd = open("/proc/self/mem", 0);
    long sys = fd < 0 ? -1 : pread(fd, state, 4, (long)(appfw_base + 0x7e5d428UL));
    long option = fd < 0 ? -1 : pread(fd, state+1, 4, (long)(appfw_base + 0x7e5d498UL));
    long sw = fd < 0 ? -1 : pread(fd, state+2, 4, (long)(appfw_base + 0x7ee4778UL));
    long ee = fd < 0 ? -1 : pread(fd, state+3, 4, (long)(appfw_base + 0x7e67700UL));
    long transition = fd < 0 ? -1 : pread(fd, state+4, 4, (long)(appfw_base + 0x7e67fc8UL));
    long queue = fd < 0 ? -1 : pread(fd, &queue_ready, 1, (long)(appfw_base + 0x7e4e608UL));
    long control_bytes = -1, id_bytes = -1, type_bytes = -1, argument_bytes = -1;
    if (site == 2) {
        control_bytes = fd < 0 ? -1 : pread(fd, &control, 8, (long)(a0 + 0x8));
        if (fd >= 0 && control_bytes == 8)
            id_bytes = pread(fd, &object_id, 4, (long)(control + 0x8));
        type_bytes = fd < 0 ? -1 : pread(fd, &type, 4, (long)(a0 + 0x18));
        argument_bytes = fd < 0 ? -1 : pread(fd, &argument, 4, (long)(a0 + 0x20));
    }
    if (fd >= 0) close(fd);
    static unsigned int counts[10];
    unsigned int n = __atomic_add_fetch(&counts[site], 1, __ATOMIC_RELAXED);
    if (n <= 24) {
        const char *names[10] = {"request", "factory", "run", "enqueue", "restart_run", "resume_run",
                                 "still_lower", "movie_lower", "still_send", "movie_send"};
        long caller_offset = caller >= appfw_base && caller < appfw_base + 0x6000000UL ?
            (long)(caller - appfw_base) : -1;
        char text[512];
        snprintf(text, sizeof text,
                 "site=%s n=%u tid=%ld a0=%#lx a1=%#lx a2=%#lx a3=%#lx object_id=%#x type=%#x argument=%#x system_mode=%#x option=%#x switch=%#x ee_67700=%#x transition_67fc8=%#x queue_ready=%u reads=%ld/%ld/%ld/%ld/%ld/%ld/%ld/%ld/%ld/%ld caller=appFw+%#lx",
                 names[site], n, syscall(178), a0, a1, a2, a3, object_id, type,
                 argument, state[0], state[1], state[2], state[3], state[4], queue_ready, sys,
                 option, sw, ee, transition, queue, control_bytes, id_bytes, type_bytes, argument_bytes, caller_offset);
        record("EE_SEQUENCE ", text);
    }
    *__errno_location() = saved_errno;
}
void capture_sequence_create(unsigned long caller) {
    int saved_errno = *__errno_location();
    static unsigned int seen;
    unsigned int n = __atomic_add_fetch(&seen, 1, __ATOMIC_RELAXED);
    if (n > 64) { *__errno_location() = saved_errno; return; }
    unsigned long head = 0;
    int fd = open("/proc/self/mem", 0);
    long bytes = fd < 0 ? -1 : pread(fd, &head, 8, (long)(appfw_base + 0x7e4e5d0UL));
    if (fd >= 0) close(fd);
    char text[256];
    snprintf(text, sizeof text,
             "n=%u tid=%ld queue_head=%#lx caller=appFw+%#lx reads=%ld observation_only=1",
             n, syscall(178), head, caller - appfw_base, bytes);
    record("SEQUENCE_CREATE ", text);
    *__errno_location() = saved_errno;
}
void capture_mode_factory(unsigned long site, unsigned long a0,
                          unsigned long a1, unsigned long caller) {
    int saved_errno = *__errno_location();
    if (site > 1) { *__errno_location() = saved_errno; return; }
    unsigned int id = site ? (unsigned int)a1 : 0;
    int fd = open("/proc/self/mem", 0);
    long bytes = site ? 0 : (fd < 0 ? -1 : pread(fd, &id, 4, (long)a0));
    if (fd >= 0) close(fd);
    static unsigned int counts[2];
    unsigned int n = __atomic_add_fetch(&counts[site], 1, __ATOMIC_RELAXED);
    if (n <= 24) {
        char text[320];
        snprintf(text, sizeof text,
                 "site=%s n=%u tid=%ld request_id=%#x a0=%#lx a1=%#lx caller=appFw+%#lx id_read=%ld observation_only=1",
                 site ? "direct" : "table", n, syscall(178), id, a0, a1,
                 caller - appfw_base, bytes);
        record("MODE_FACTORY ", text);
    }
    *__errno_location() = saved_errno;
}
void capture_mode_dependency(unsigned long object, unsigned long predecessor,
                             unsigned long caller) {
    int saved_errno = *__errno_location();
    unsigned int id = 0, predecessor_id = 0;
    unsigned long control = 0, predecessor_control = 0;
    int fd = open("/proc/self/mem", 0);
    long control_bytes = fd < 0 ? -1 : pread(fd, &control, 8, (long)(object + 0x8));
    long id_bytes = -1, predecessor_control_bytes = -1, predecessor_bytes = -1;
    if (fd >= 0 && control_bytes == 8)
        id_bytes = pread(fd, &id, 4, (long)(control + 0x8));
    if (fd >= 0)
        predecessor_control_bytes = pread(fd, &predecessor_control, 8, (long)(predecessor + 0x8));
    if (fd >= 0 && predecessor_control_bytes == 8)
        predecessor_bytes = pread(fd, &predecessor_id, 4, (long)(predecessor_control + 0x8));
    if (fd >= 0) close(fd);
    if (id == 0x2f) {
        static unsigned int seen;
        unsigned int n = __atomic_add_fetch(&seen, 1, __ATOMIC_RELAXED);
        if (n <= 16) {
            char text[320];
            snprintf(text, sizeof text,
                     "n=%u tid=%ld new_id=%#x predecessor_id=%#x object=%#lx predecessor=%#lx caller=appFw+%#lx reads=%ld/%ld/%ld/%ld observation_only=1",
                     n, syscall(178), id, predecessor_id, object, predecessor,
                     caller - appfw_base, control_bytes, id_bytes,
                     predecessor_control_bytes, predecessor_bytes);
            record("MODE_DEPENDENCY ", text);
        }
    }
    *__errno_location() = saved_errno;
}
void capture_mode_schedule(unsigned long manager, unsigned long object,
                           unsigned int id, unsigned long caller) {
    int saved_errno = *__errno_location();
    static unsigned int seen;
    unsigned int n = __atomic_add_fetch(&seen, 1, __ATOMIC_RELAXED);
    if (n > 256 && id != 0x111 && id != 0x7e) { *__errno_location() = saved_errno; return; }
    int group = -1;
    unsigned long current = 0, queued = 0, control = 0;
    unsigned int stop = 0xffffffffU, current_id = 0xffffffffU;
    int fd = open("/proc/self/mem", 0);
    long group_bytes = fd < 0 ? -1 : pread(fd, &group, 4,
        (long)(appfw_base + 0x4c020c8UL + (unsigned long)id * 4UL));
    long current_bytes = -1, stop_bytes = -1, queued_bytes = -1;
    long control_bytes = -1, current_id_bytes = -1;
    unsigned long group_base = 0;
    if (fd >= 0 && group_bytes == 4 && group >= 0 && group < 64) {
        group_base = manager + 0x310UL + (unsigned long)group * 0x90UL;
        current_bytes = pread(fd, &current, 8, (long)(group_base + 0x88));
        stop_bytes = pread(fd, &stop, 4, (long)(group_base + 0x8));
        queued_bytes = pread(fd, &queued, 8, (long)(group_base + 0x20));
    }
    if (fd >= 0 && current_bytes == 8 && current) {
        control_bytes = pread(fd, &control, 8, (long)(current + 0x8));
        if (control_bytes == 8)
            current_id_bytes = pread(fd, &current_id, 4, (long)(control + 0x8));
    }
    if (fd >= 0) close(fd);
    char text[640];
    snprintf(text, sizeof text,
             "n=%u tid=%ld sequence_id=%#x group=%d current_id=%#x queued=%lu stop=%#x manager=%#lx object=%#lx group_base=%#lx caller=appFw+%#lx reads=%ld/%ld/%ld/%ld/%ld/%ld observation_only=1 quota=%s caller_raw=%#lx atomic_snapshot=0 original_return_observed=0 original_branch_observed=0",
             n, syscall(178), id, group, current_id, queued, stop, manager, object,
             group_base, caller - appfw_base, group_bytes, current_bytes, stop_bytes,
             queued_bytes, control_bytes, current_id_bytes, id == 0x111 ? "target111" : (id == 0x7e ? "target7e" : "generic"), caller);
    record("MODE_SCHEDULE ", text);
    *__errno_location() = saved_errno;
}
void capture_clock_sequence(unsigned long object, unsigned long caller) {
    int saved_errno = *__errno_location();
    static unsigned int seen;
    unsigned int n = __atomic_add_fetch(&seen, 1, __ATOMIC_RELAXED);
    if (n > 16) { *__errno_location() = saved_errno; return; }
    unsigned int id = 0, selector = 0xffffffffU, flag = 0xffffffffU;
    unsigned long control = 0;
    int fd = open("/proc/self/mem", 0);
    long control_bytes = fd < 0 ? -1 : pread(fd, &control, 8, (long)(object + 0x8));
    long id_bytes = -1, selector_bytes = -1, flag_bytes = -1;
    if (fd >= 0 && control_bytes == 8)
        id_bytes = pread(fd, &id, 4, (long)(control + 0x8));
    if (fd >= 0) {
        selector_bytes = pread(fd, &selector, 4, (long)(object + 0x10));
        flag_bytes = pread(fd, &flag, 4, (long)(object + 0x44));
    }
    if (fd >= 0) close(fd);
    char text[320];
    snprintf(text, sizeof text,
             "n=%u tid=%ld sequence_id=%#x case=%#x flag_44=%#x object=%#lx caller=appFw+%#lx reads=%ld/%ld/%ld/%ld observation_only=1",
             n, syscall(178), id, selector, flag, object, caller - appfw_base,
             control_bytes, id_bytes, selector_bytes, flag_bytes);
    record("CLOCK_SEQUENCE ", text);
    *__errno_location() = saved_errno;
}
static unsigned long feature_watch_tid;
void capture_feature_detail(unsigned long site, unsigned long a0,
                            unsigned long a1, unsigned long caller) {
    int saved_errno = *__errno_location();
    long tid = syscall(178);
    if (site > 2 || (site == 0 && a1 != 0x8d) ||
        (site > 0 && __atomic_load_n(&feature_watch_tid, __ATOMIC_RELAXED) != (unsigned long)tid)) {
        *__errno_location() = saved_errno;
        return;
    }
    if (site == 0) __atomic_store_n(&feature_watch_tid, (unsigned long)tid, __ATOMIC_RELAXED);
    static unsigned int counts[3];
    unsigned int n = __atomic_add_fetch(&counts[site], 1, __ATOMIC_RELAXED);
    if (n > 32) { *__errno_location() = saved_errno; return; }
    const char *names[3] = {"map", "lookup", "check"};
    long caller_offset = caller >= appfw_base && caller < appfw_base + 0x6000000UL ?
        (long)(caller - appfw_base) : -1;
    char text[384];
    if (site < 2) {
        snprintf(text, sizeof text,
                 "site=feature_%s n=%u tid=%ld object=%#lx feature=%#lx caller=appFw+%#lx",
                 names[site], n, tid, a0, a1, caller_offset);
    } else {
        unsigned int product_index = 0, product_id = 0, desc_id = 0;
        unsigned char group = 0x12;
        unsigned short available = 0;
        int fd = open("/proc/self/mem", 0);
        long product_bytes = fd < 0 ? -1 : pread(fd, &product_index, 4, (long)(appfw_base + 0x5bc35b0UL));
        long id_bytes = -1, group_bytes = -1;
        if (fd >= 0 && product_bytes == 4 && product_index < 26)
            id_bytes = pread(fd, &product_id, 4, (long)(appfw_base + 0x370ce60UL + product_index * 4UL));
        if (fd >= 0 && id_bytes == 4) {
            if (product_id >= 1 && product_id <= 26)
                group_bytes = pread(fd, &group, 1, (long)(appfw_base + 0x3dcf200UL + product_id - 1));
            else
                group_bytes = 1; /* Original out-of-range fallback is group 0x12. */
        }
        long desc_bytes = fd < 0 ? -1 : pread(fd, &desc_id, 4, (long)a0);
        long avail_bytes = fd < 0 || group_bytes != 1 ? -1 :
            pread(fd, &available, 2, (long)(a0 + 0x20UL + group * 2UL));
        if (fd >= 0) close(fd);
        snprintf(text, sizeof text,
                 "site=feature_check n=%u tid=%ld desc=%#lx desc_id=%#x product_index=%u product_id=%u group=%u available=%u reads=%ld/%ld/%ld/%ld/%ld caller=appFw+%#lx",
                 n, tid, a0, desc_id, product_index, product_id, group, available,
                 product_bytes, id_bytes, group_bytes, desc_bytes, avail_bytes, caller_offset);
    }
    record("SHUTTER_MODE ", text);
    *__errno_location() = saved_errno;
}
#define SYSTEM_MODE_CAPTURE(site) \
"    mov x3, x30\n" \
"    mov x2, x1\n" \
"    mov x1, x0\n" \
"    mov x0, #" #site "\n" \
"    bl capture_system_mode\n"
#define EE_SEQUENCE_CAPTURE(site) \
"    mov x5, x30\n" \
"    mov x4, x3\n" \
"    mov x3, x2\n" \
"    mov x2, x1\n" \
"    mov x1, x0\n" \
"    mov x0, #" #site "\n" \
"    bl capture_ee_sequence\n"
#define FEATURE_DETAIL_CAPTURE(site) \
"    mov x3, x30\n" \
"    mov x2, x1\n" \
"    mov x1, x0\n" \
"    mov x0, #" #site "\n" \
"    bl capture_feature_detail\n"
#define MODE_FACTORY_CAPTURE(site) \
"    mov x3, x30\n" \
"    mov x2, x1\n" \
"    mov x1, x0\n" \
"    mov x0, #" #site "\n" \
"    bl capture_mode_factory\n"
__asm__(
".text\n"
".globl shutter_detail_canonical_trampoline\n"
".type shutter_detail_canonical_trampoline, %function\n"
"shutter_detail_canonical_trampoline:\n"
PROBE_SAVE_ARGS
"    mov x2, x29\n"
"    mov x1, x19\n"
"    bl capture_shutter_detail_dispatch\n"
PROBE_RESTORE_ARGS
"    .inst 0x52a04223\n"
"    .inst 0xb9402fa2\n"
"    .inst 0x6b03001f\n"
"    .inst 0xf94013a1\n"
"    adrp x16, shutter_detail_canonical_continue\n"
"    ldr x16, [x16, #:lo12:shutter_detail_canonical_continue]\n"
"    br x16\n"
".globl shutter_detail_target_trampoline\n"
".type shutter_detail_target_trampoline, %function\n"
"shutter_detail_target_trampoline:\n"
PROBE_SAVE_ARGS
"    mov x3, x19\n"
"    mov x2, x29\n"
"    bl capture_shutter_detail_target\n"
PROBE_RESTORE_ARGS
"    .inst 0xf9400003\n"
"    .inst 0xf9400bf3\n"
"    .inst 0xf9400863\n"
"    .inst 0xa8c37bfd\n"
"    adrp x16, shutter_detail_target_continue\n"
"    ldr x16, [x16, #:lo12:shutter_detail_target_continue]\n"
"    br x16\n"
".globl shutter_detail_half_trampoline\n"
".type shutter_detail_half_trampoline, %function\n"
"shutter_detail_half_trampoline:\n"
PROBE_SAVE_ARGS
"    movz x2, #0xa818\n"
"    movk x2, #0x1b3, lsl #16\n"
"    bl capture_shutter_detail_handler\n"
PROBE_RESTORE_ARGS
"    .inst 0xa9b77bfd\n"
"    .inst 0x910003fd\n"
"    .inst 0xa90153f3\n"
"    .inst 0x9101c3b3\n"
"    adrp x16, shutter_detail_half_continue\n"
"    ldr x16, [x16, #:lo12:shutter_detail_half_continue]\n"
"    br x16\n"
".globl shutter_detail_release_trampoline\n"
".type shutter_detail_release_trampoline, %function\n"
"shutter_detail_release_trampoline:\n"
PROBE_SAVE_ARGS
"    movz x2, #0xf508\n"
"    movk x2, #0x1af, lsl #16\n"
"    bl capture_shutter_detail_handler\n"
PROBE_RESTORE_ARGS
"    .inst 0xa9bc7bfd\n"
"    .inst 0x910003fd\n"
"    .inst 0xa90153f3\n"
"    .inst 0x9100e3b3\n"
"    adrp x16, shutter_detail_release_continue\n"
"    ldr x16, [x16, #:lo12:shutter_detail_release_continue]\n"
"    br x16\n"
".globl shutter_detail_full_trampoline\n"
".type shutter_detail_full_trampoline, %function\n"
"shutter_detail_full_trampoline:\n"
PROBE_SAVE_ARGS
"    movz x2, #0x4dc0\n"
"    movk x2, #0x1b5, lsl #16\n"
"    bl capture_shutter_detail_handler\n"
PROBE_RESTORE_ARGS
"    .inst 0xa9bc7bfd\n"
"    .inst 0x910003fd\n"
"    .inst 0xa90153f3\n"
"    .inst 0x9100e3b4\n"
"    adrp x16, shutter_detail_full_continue\n"
"    ldr x16, [x16, #:lo12:shutter_detail_full_continue]\n"
"    br x16\n"
".globl shutter_detail_extra_trampoline\n"
".type shutter_detail_extra_trampoline, %function\n"
"shutter_detail_extra_trampoline:\n"
PROBE_SAVE_ARGS
"    movz x2, #0x3a6c\n"
"    movk x2, #0x1b2, lsl #16\n"
"    bl capture_shutter_detail_handler\n"
PROBE_RESTORE_ARGS
"    .inst 0xa9b87bfd\n"
"    .inst 0x910003fd\n"
"    .inst 0xa9025bf5\n"
"    .inst 0x910123b5\n"
"    adrp x16, shutter_detail_extra_continue\n"
"    ldr x16, [x16, #:lo12:shutter_detail_extra_continue]\n"
"    br x16\n"
".globl shutter_flow_core_trampoline\n"
".type shutter_flow_core_trampoline, %function\n"
"shutter_flow_core_trampoline:\n"
PROBE_SAVE_ARGS
"    mov x4, x3\n"
"    mov x3, x2\n"
"    mov x2, x1\n"
"    mov x1, x0\n"
"    mov x0, #0\n"
"    bl capture_shutter_flow\n"
PROBE_RESTORE_ARGS
"    .inst 0xa9b67bfd\n"
"    .inst 0x910003fd\n"
"    .inst 0xa90363f7\n"
"    .inst 0xaa0003f8\n"
"    adrp x16, shutter_flow_core_continue\n"
"    ldr x16, [x16, #:lo12:shutter_flow_core_continue]\n"
"    br x16\n"
".globl shutter_flow_final_trampoline\n"
".type shutter_flow_final_trampoline, %function\n"
"shutter_flow_final_trampoline:\n"
PROBE_SAVE_ARGS
"    mov x4, x3\n"
"    mov x3, x2\n"
"    mov x2, x1\n"
"    mov x1, x0\n"
"    mov x0, #1\n"
"    bl capture_shutter_flow\n"
PROBE_RESTORE_ARGS
"    .inst 0xa9bb7bfd\n"
"    .inst 0x910003fd\n"
"    .inst 0xa9025bf5\n"
"    .inst 0x2a0103f6\n"
"    adrp x16, shutter_flow_final_continue\n"
"    ldr x16, [x16, #:lo12:shutter_flow_final_continue]\n"
"    br x16\n"
".globl shutter_flow_send_trampoline\n"
".type shutter_flow_send_trampoline, %function\n"
"shutter_flow_send_trampoline:\n"
PROBE_SAVE_ARGS
"    mov x4, x3\n"
"    mov x3, x2\n"
"    mov x2, x1\n"
"    mov x1, x0\n"
"    mov x0, #2\n"
"    bl capture_shutter_flow\n"
PROBE_RESTORE_ARGS
"    .inst 0xa9bb7bfd\n"
"    .inst 0x910003fd\n"
"    .inst 0xa9025bf5\n"
"    .inst 0xaa0003f5\n"
"    adrp x16, shutter_flow_send_continue\n"
"    ldr x16, [x16, #:lo12:shutter_flow_send_continue]\n"
"    br x16\n"
".globl shutter_api_call_trampoline\n"
".type shutter_api_call_trampoline, %function\n"
"shutter_api_call_trampoline:\n"
PROBE_SAVE_ARGS
"    mov x5, x30\n"
"    mov x4, x3\n"
"    mov x3, x2\n"
"    mov x2, x1\n"
"    mov x1, x0\n"
"    mov x0, #0\n"
"    bl capture_shutter_api\n"
PROBE_RESTORE_ARGS
"    .inst 0xa9b97bfd\n"
"    .inst 0x910003fd\n"
"    .inst 0xf90013f5\n"
"    .inst 0xaa0003f5\n"
"    adrp x16, shutter_api_call_continue\n"
"    ldr x16, [x16, #:lo12:shutter_api_call_continue]\n"
"    br x16\n"
".globl shutter_api_wrapper_trampoline\n"
".type shutter_api_wrapper_trampoline, %function\n"
"shutter_api_wrapper_trampoline:\n"
PROBE_SAVE_ARGS
"    mov x5, x30\n"
"    mov x4, x3\n"
"    mov x3, x2\n"
"    mov x2, x1\n"
"    mov x1, x0\n"
"    mov x0, #1\n"
"    bl capture_shutter_api\n"
PROBE_RESTORE_ARGS
"    .inst 0xa9bc7bfd\n"
"    .inst 0x910003fd\n"
"    .inst 0xa90153f3\n"
"    .inst 0x9100e3b3\n"
"    adrp x16, shutter_api_wrapper_continue\n"
"    ldr x16, [x16, #:lo12:shutter_api_wrapper_continue]\n"
"    br x16\n"
".globl shutter_api_execute_trampoline\n"
".type shutter_api_execute_trampoline, %function\n"
"shutter_api_execute_trampoline:\n"
PROBE_SAVE_ARGS
"    mov x5, x30\n"
"    mov x4, x3\n"
"    mov x3, x2\n"
"    mov x2, x1\n"
"    mov x1, x0\n"
"    mov x0, #2\n"
"    bl capture_shutter_api\n"
PROBE_RESTORE_ARGS
"    .inst 0xa9b77bfd\n"
"    .inst 0x910003fd\n"
"    .inst 0xa90153f3\n"
"    .inst 0x910183b4\n"
"    adrp x16, shutter_api_execute_continue\n"
"    ldr x16, [x16, #:lo12:shutter_api_execute_continue]\n"
"    br x16\n"
".globl shutter_mode0_trampoline\n"
".type shutter_mode0_trampoline, %function\n"
"shutter_mode0_trampoline:\n"
PROBE_SAVE_ARGS
"    mov x3, x2\n"
"    mov x2, x1\n"
"    mov x1, x0\n"
"    mov x0, #0\n"
"    bl capture_shutter_mode\n"
PROBE_RESTORE_ARGS
"    .inst 0xd10403ff\n"
"    .inst 0xa9037bfd\n"
"    .inst 0x9100c3fd\n"
"    .inst 0x910343a4\n"
"    adrp x16, shutter_mode0_continue\n"
"    ldr x16, [x16, #:lo12:shutter_mode0_continue]\n"
"    br x16\n"
".globl shutter_mode1_trampoline\n"
".type shutter_mode1_trampoline, %function\n"
"shutter_mode1_trampoline:\n"
PROBE_SAVE_ARGS
"    mov x3, x2\n"
"    mov x2, x1\n"
"    mov x1, x0\n"
"    mov x0, #1\n"
"    bl capture_shutter_mode\n"
PROBE_RESTORE_ARGS
"    .inst 0xd10403ff\n"
"    .inst 0xa9037bfd\n"
"    .inst 0x9100c3fd\n"
"    .inst 0x910343a4\n"
"    adrp x16, shutter_mode1_continue\n"
"    ldr x16, [x16, #:lo12:shutter_mode1_continue]\n"
"    br x16\n"
".globl shutter_mode2_trampoline\n"
".type shutter_mode2_trampoline, %function\n"
"shutter_mode2_trampoline:\n"
PROBE_SAVE_ARGS
"    mov x3, x2\n"
"    mov x2, x1\n"
"    mov x1, x0\n"
"    mov x0, #2\n"
"    bl capture_shutter_mode\n"
PROBE_RESTORE_ARGS
"    .inst 0xd10403ff\n"
"    .inst 0xa9037bfd\n"
"    .inst 0x9100c3fd\n"
"    .inst 0x910343a4\n"
"    adrp x16, shutter_mode2_continue\n"
"    ldr x16, [x16, #:lo12:shutter_mode2_continue]\n"
"    br x16\n"
".globl shutter_mode_exec_trampoline\n"
".type shutter_mode_exec_trampoline, %function\n"
"shutter_mode_exec_trampoline:\n"
PROBE_SAVE_ARGS
"    bl capture_shutter_mode_exec\n"
PROBE_RESTORE_ARGS
"    .inst 0xa9b87bfd\n"
"    .inst 0x910003fd\n"
"    .inst 0xf90013f5\n"
"    .inst 0xaa0003f5\n"
"    adrp x16, shutter_mode_exec_continue\n"
"    ldr x16, [x16, #:lo12:shutter_mode_exec_continue]\n"
"    br x16\n"
".globl shutter_mode_model_trampoline\n"
".type shutter_mode_model_trampoline, %function\n"
"shutter_mode_model_trampoline:\n"
PROBE_SAVE_ARGS
"    mov x2, x30\n"
"    bl capture_shutter_mode_model\n"
PROBE_RESTORE_ARGS
"    .inst 0xd103c3ff\n"
"    .inst 0xa9037bfd\n"
"    .inst 0x9100c3fd\n"
"    .inst 0x910303a4\n"
"    adrp x16, shutter_mode_model_continue\n"
"    ldr x16, [x16, #:lo12:shutter_mode_model_continue]\n"
"    br x16\n"
".globl shutter_mode_rep_trampoline\n"
".type shutter_mode_rep_trampoline, %function\n"
"shutter_mode_rep_trampoline:\n"
PROBE_SAVE_ARGS
"    mov x7, x30\n"
"    mov x6, x5\n"
"    mov x5, x4\n"
"    mov x4, x3\n"
"    mov x3, x2\n"
"    mov x2, x1\n"
"    mov x1, x0\n"
"    mov x0, #0\n"
"    bl capture_shutter_mode_change\n"
PROBE_RESTORE_ARGS
"    .inst 0xa9b57bfd\n"
"    .inst 0x910003fd\n"
"    .inst 0xa9025bf5\n"
"    .inst 0x910203b5\n"
"    adrp x16, shutter_mode_rep_continue\n"
"    ldr x16, [x16, #:lo12:shutter_mode_rep_continue]\n"
"    br x16\n"
".globl shutter_mode_scr_trampoline\n"
".type shutter_mode_scr_trampoline, %function\n"
"shutter_mode_scr_trampoline:\n"
PROBE_SAVE_ARGS
"    mov x7, x30\n"
"    mov x6, x5\n"
"    mov x5, x4\n"
"    mov x4, x3\n"
"    mov x3, x2\n"
"    mov x2, x1\n"
"    mov x1, x0\n"
"    mov x0, #1\n"
"    bl capture_shutter_mode_change\n"
PROBE_RESTORE_ARGS
"    .inst 0xd11203ff\n"
"    .inst 0xa9ba7bfd\n"
"    .inst 0x910003fd\n"
"    .inst 0xa90153f3\n"
"    adrp x16, shutter_mode_scr_continue\n"
"    ldr x16, [x16, #:lo12:shutter_mode_scr_continue]\n"
"    br x16\n"
".globl shutter_mode_exposure_trampoline\n"
".type shutter_mode_exposure_trampoline, %function\n"
"shutter_mode_exposure_trampoline:\n"
PROBE_SAVE_ARGS
"    mov x7, x30\n"
"    mov x6, x5\n"
"    mov x5, x4\n"
"    mov x4, x3\n"
"    mov x3, x2\n"
"    mov x2, x1\n"
"    mov x1, x0\n"
"    mov x0, #2\n"
"    bl capture_shutter_mode_change\n"
PROBE_RESTORE_ARGS
"    .inst 0xa9b57bfd\n"
"    .inst 0x910003fd\n"
"    .inst 0xf90013f5\n"
"    .inst 0xaa0003f5\n"
"    adrp x16, shutter_mode_exposure_continue\n"
"    ldr x16, [x16, #:lo12:shutter_mode_exposure_continue]\n"
"    br x16\n"
".globl shutter_mode_feature_trampoline\n"
".type shutter_mode_feature_trampoline, %function\n"
"shutter_mode_feature_trampoline:\n"
PROBE_SAVE_ARGS
"    mov x4, x24\n"
"    mov x3, x25\n"
"    mov x2, x23\n"
"    mov x1, x22\n"
"    mov x0, #0\n"
"    bl capture_shutter_mode_feature\n"
PROBE_RESTORE_ARGS
"    .inst 0x52800061\n"
"    .inst 0xb9400f00\n"
"    .inst 0x72a04481\n"
"    .inst 0x6b01001f\n"
"    adrp x16, shutter_mode_feature_continue\n"
"    ldr x16, [x16, #:lo12:shutter_mode_feature_continue]\n"
"    br x16\n"
".globl shutter_mode_feature_join_trampoline\n"
".type shutter_mode_feature_join_trampoline, %function\n"
"shutter_mode_feature_join_trampoline:\n"
PROBE_SAVE_ARGS
"    mov x4, x24\n"
"    mov x3, x25\n"
"    mov x2, x23\n"
"    mov x1, x22\n"
"    mov x0, #1\n"
"    bl capture_shutter_mode_feature\n"
PROBE_RESTORE_ARGS
"    .inst 0x2a1503f6\n"
"    .inst 0x52800017\n"
"    .inst 0xb9400f00\n"
"    .inst 0x528000a1\n"
"    adrp x16, shutter_mode_feature_join_continue\n"
"    ldr x16, [x16, #:lo12:shutter_mode_feature_join_continue]\n"
"    br x16\n"
".globl system_mode_gate_trampoline\n"
".type system_mode_gate_trampoline, %function\n"
"system_mode_gate_trampoline:\n"
PROBE_SAVE_ARGS
SYSTEM_MODE_CAPTURE(0)
PROBE_RESTORE_ARGS
"    .inst 0xa9b87bfd\n"
"    .inst 0x910003fd\n"
"    .inst 0xa9025bf5\n"
"    .inst 0x910123b6\n"
"    adrp x16, system_mode_gate_continue\n"
"    ldr x16, [x16, #:lo12:system_mode_gate_continue]\n"
"    br x16\n"
".globl system_mode_start_trampoline\n"
".type system_mode_start_trampoline, %function\n"
"system_mode_start_trampoline:\n"
PROBE_SAVE_ARGS
SYSTEM_MODE_CAPTURE(1)
PROBE_RESTORE_ARGS
"    .inst 0xa9b97bfd\n"
"    .inst 0x910003fd\n"
"    .inst 0xa90153f3\n"
"    .inst 0x910103b4\n"
"    adrp x16, system_mode_start_continue\n"
"    ldr x16, [x16, #:lo12:system_mode_start_continue]\n"
"    br x16\n"
".globl system_mode_write_trampoline\n"
".type system_mode_write_trampoline, %function\n"
"system_mode_write_trampoline:\n"
PROBE_SAVE_ARGS
SYSTEM_MODE_CAPTURE(2)
PROBE_RESTORE_ARGS
"    .inst 0xa9b57bfd\n"
"    .inst 0x910003fd\n"
"    .inst 0xa90153f3\n"
"    .inst 0x910243b3\n"
"    adrp x16, system_mode_write_continue\n"
"    ldr x16, [x16, #:lo12:system_mode_write_continue]\n"
"    br x16\n"
".globl system_mode_still_trampoline\n"
".type system_mode_still_trampoline, %function\n"
"system_mode_still_trampoline:\n"
PROBE_SAVE_ARGS
SYSTEM_MODE_CAPTURE(3)
PROBE_RESTORE_ARGS
"    .inst 0xa9b67bfd\n"
"    .inst 0x910003fd\n"
"    .inst 0xa90153f3\n"
"    .inst 0x910203b3\n"
"    adrp x16, system_mode_still_continue\n"
"    ldr x16, [x16, #:lo12:system_mode_still_continue]\n"
"    br x16\n"
".globl system_mode_movie_trampoline\n"
".type system_mode_movie_trampoline, %function\n"
"system_mode_movie_trampoline:\n"
PROBE_SAVE_ARGS
SYSTEM_MODE_CAPTURE(4)
PROBE_RESTORE_ARGS
"    .inst 0xa9b77bfd\n"
"    .inst 0x910003fd\n"
"    .inst 0xa90153f3\n"
"    .inst 0x9101c3b3\n"
"    adrp x16, system_mode_movie_continue\n"
"    ldr x16, [x16, #:lo12:system_mode_movie_continue]\n"
"    br x16\n"
".globl system_mode_api_start_ee_trampoline\n"
".type system_mode_api_start_ee_trampoline, %function\n"
"system_mode_api_start_ee_trampoline:\n"
PROBE_SAVE_ARGS
SYSTEM_MODE_CAPTURE(5)
PROBE_RESTORE_ARGS
"    .inst 0xa9bc7bfd\n"
"    .inst 0xd2800002\n"
"    .inst 0xd2800001\n"
"    .inst 0x910003fd\n"
"    adrp x16, system_mode_api_start_ee_continue\n"
"    ldr x16, [x16, #:lo12:system_mode_api_start_ee_continue]\n"
"    br x16\n"
".globl system_mode_api_forced_trampoline\n"
".type system_mode_api_forced_trampoline, %function\n"
"system_mode_api_forced_trampoline:\n"
PROBE_SAVE_ARGS
SYSTEM_MODE_CAPTURE(6)
PROBE_RESTORE_ARGS
"    .inst 0xa9bc7bfd\n"
"    .inst 0xd2800002\n"
"    .inst 0xd2800001\n"
"    .inst 0x910003fd\n"
"    adrp x16, system_mode_api_forced_continue\n"
"    ldr x16, [x16, #:lo12:system_mode_api_forced_continue]\n"
"    br x16\n"
".globl ee_sequence_request_trampoline\n"
".type ee_sequence_request_trampoline, %function\n"
"ee_sequence_request_trampoline:\n"
PROBE_SAVE_ARGS
EE_SEQUENCE_CAPTURE(0)
PROBE_RESTORE_ARGS
"    .inst 0xa9be7bfd\n"
"    .inst 0x910003fd\n"
"    .inst 0xf9000bf3\n"
"    .inst 0xaa0003f3\n"
"    adrp x16, ee_sequence_request_continue\n"
"    ldr x16, [x16, #:lo12:ee_sequence_request_continue]\n"
"    br x16\n"
".globl ee_sequence_enqueue_trampoline\n"
".type ee_sequence_enqueue_trampoline, %function\n"
"ee_sequence_enqueue_trampoline:\n"
PROBE_SAVE_ARGS
EE_SEQUENCE_CAPTURE(3)
PROBE_RESTORE_ARGS
"    .inst 0xa9ba7bfd\n"
"    .inst 0x910003fd\n"
"    .inst 0xa90153f3\n"
"    .inst 0xaa0003f4\n"
"    adrp x16, ee_sequence_enqueue_continue\n"
"    ldr x16, [x16, #:lo12:ee_sequence_enqueue_continue]\n"
"    br x16\n"
".globl ee_sequence_factory_trampoline\n"
".type ee_sequence_factory_trampoline, %function\n"
"ee_sequence_factory_trampoline:\n"
PROBE_SAVE_ARGS
EE_SEQUENCE_CAPTURE(1)
PROBE_RESTORE_ARGS
"    .inst 0xa9bc7bfd\n"
"    .inst 0x910003fd\n"
"    .inst 0xa90153f3\n"
"    .inst 0xaa0003f3\n"
"    adrp x16, ee_sequence_factory_continue\n"
"    ldr x16, [x16, #:lo12:ee_sequence_factory_continue]\n"
"    br x16\n"
".globl ee_sequence_run_trampoline\n"
".type ee_sequence_run_trampoline, %function\n"
"ee_sequence_run_trampoline:\n"
PROBE_SAVE_ARGS
EE_SEQUENCE_CAPTURE(2)
PROBE_RESTORE_ARGS
"    .inst 0xa9bc7bfd\n"
"    .inst 0x910003fd\n"
"    .inst 0xa90153f3\n"
"    .inst 0xaa0003f3\n"
"    adrp x16, ee_sequence_run_continue\n"
"    ldr x16, [x16, #:lo12:ee_sequence_run_continue]\n"
"    br x16\n"
".globl ee_sequence_restart_run_trampoline\n"
".type ee_sequence_restart_run_trampoline, %function\n"
"ee_sequence_restart_run_trampoline:\n"
PROBE_SAVE_ARGS
EE_SEQUENCE_CAPTURE(4)
PROBE_RESTORE_ARGS
"    .inst 0xd10bc3ff\n"
"    .inst 0xa9ba7bfd\n"
"    .inst 0x910003fd\n"
"    .inst 0xa9025bf5\n"
"    adrp x16, ee_sequence_restart_run_continue\n"
"    ldr x16, [x16, #:lo12:ee_sequence_restart_run_continue]\n"
"    br x16\n"
".globl ee_sequence_resume_run_trampoline\n"
".type ee_sequence_resume_run_trampoline, %function\n"
"ee_sequence_resume_run_trampoline:\n"
PROBE_SAVE_ARGS
EE_SEQUENCE_CAPTURE(5)
PROBE_RESTORE_ARGS
"    .inst 0xa9bc7bfd\n"
"    .inst 0x910003fd\n"
"    .inst 0xb9401c01\n"
"    .inst 0xa90153f3\n"
"    adrp x16, ee_sequence_resume_run_continue\n"
"    ldr x16, [x16, #:lo12:ee_sequence_resume_run_continue]\n"
"    br x16\n"
".globl ee_sequence_still_lower_trampoline\n"
".type ee_sequence_still_lower_trampoline, %function\n"
"ee_sequence_still_lower_trampoline:\n"
PROBE_SAVE_ARGS
EE_SEQUENCE_CAPTURE(6)
PROBE_RESTORE_ARGS
"    .inst 0xa9be7bfd\n"
"    .inst 0x910003fd\n"
"    .inst 0xa90153f3\n"
"    .inst 0xaa0003f3\n"
"    adrp x16, ee_sequence_still_lower_continue\n"
"    ldr x16, [x16, #:lo12:ee_sequence_still_lower_continue]\n"
"    br x16\n"
".globl ee_sequence_movie_lower_trampoline\n"
".type ee_sequence_movie_lower_trampoline, %function\n"
"ee_sequence_movie_lower_trampoline:\n"
PROBE_SAVE_ARGS
EE_SEQUENCE_CAPTURE(7)
PROBE_RESTORE_ARGS
"    .inst 0xa9be7bfd\n"
"    .inst 0x910003fd\n"
"    .inst 0xa90153f3\n"
"    .inst 0xaa0003f3\n"
"    adrp x16, ee_sequence_movie_lower_continue\n"
"    ldr x16, [x16, #:lo12:ee_sequence_movie_lower_continue]\n"
"    br x16\n"
".globl ee_sequence_still_send_trampoline\n"
".type ee_sequence_still_send_trampoline, %function\n"
"ee_sequence_still_send_trampoline:\n"
PROBE_SAVE_ARGS
EE_SEQUENCE_CAPTURE(8)
PROBE_RESTORE_ARGS
"    .inst 0xa9bb7bfd\n"
"    .inst 0xd2800202\n"
"    .inst 0x910003fd\n"
"    .inst 0xa90153f3\n"
"    adrp x16, ee_sequence_still_send_continue\n"
"    ldr x16, [x16, #:lo12:ee_sequence_still_send_continue]\n"
"    br x16\n"
".globl ee_sequence_movie_send_trampoline\n"
".type ee_sequence_movie_send_trampoline, %function\n"
"ee_sequence_movie_send_trampoline:\n"
PROBE_SAVE_ARGS
EE_SEQUENCE_CAPTURE(9)
PROBE_RESTORE_ARGS
"    .inst 0xa9bb7bfd\n"
"    .inst 0x910003fd\n"
"    .inst 0xb9400000\n"
"    .inst 0xf9000bf3\n"
"    adrp x16, ee_sequence_movie_send_continue\n"
"    ldr x16, [x16, #:lo12:ee_sequence_movie_send_continue]\n"
"    br x16\n"
".globl sequence_create_trampoline\n"
".type sequence_create_trampoline, %function\n"
"sequence_create_trampoline:\n"
PROBE_SAVE_ARGS
"    mov x0, x30\n"
"    bl capture_sequence_create\n"
PROBE_RESTORE_ARGS
"    .inst 0xd10343ff\n"
"    .inst 0x528005e0\n"
"    .inst 0xa9037bfd\n"
"    .inst 0x9100c3fd\n"
"    adrp x16, sequence_create_continue\n"
"    ldr x16, [x16, #:lo12:sequence_create_continue]\n"
"    br x16\n"
".globl mode_factory_table_trampoline\n"
".type mode_factory_table_trampoline, %function\n"
"mode_factory_table_trampoline:\n"
PROBE_SAVE_ARGS
MODE_FACTORY_CAPTURE(0)
PROBE_RESTORE_ARGS
"    .inst 0xa9be7bfd\n"
"    .inst 0x910003fd\n"
"    .inst 0xf9000bf3\n"
"    .inst 0xaa0003f3\n"
"    adrp x16, mode_factory_table_continue\n"
"    ldr x16, [x16, #:lo12:mode_factory_table_continue]\n"
"    br x16\n"
".globl mode_factory_direct_trampoline\n"
".type mode_factory_direct_trampoline, %function\n"
"mode_factory_direct_trampoline:\n"
PROBE_SAVE_ARGS
MODE_FACTORY_CAPTURE(1)
PROBE_RESTORE_ARGS
"    .inst 0xa9bc7bfd\n"
"    .inst 0x910003fd\n"
"    .inst 0xa9025bf5\n"
"    .inst 0xaa0003f5\n"
"    adrp x16, mode_factory_direct_continue\n"
"    ldr x16, [x16, #:lo12:mode_factory_direct_continue]\n"
"    br x16\n"
".globl mode_dependency_trampoline\n"
".type mode_dependency_trampoline, %function\n"
"mode_dependency_trampoline:\n"
PROBE_SAVE_ARGS
"    mov x2, x30\n"
"    bl capture_mode_dependency\n"
PROBE_RESTORE_ARGS
"    .inst 0xa9b87bfd\n"
"    .inst 0x910003fd\n"
"    .inst 0xa90153f3\n"
"    .inst 0x910143b4\n"
"    adrp x16, mode_dependency_continue\n"
"    ldr x16, [x16, #:lo12:mode_dependency_continue]\n"
"    br x16\n"
".globl mode_schedule_trampoline\n"
".type mode_schedule_trampoline, %function\n"
"mode_schedule_trampoline:\n"
PROBE_SAVE_ARGS
"    mov x3, x30\n"
"    bl capture_mode_schedule\n"
PROBE_RESTORE_ARGS
"    .inst 0xa9b77bfd\n"
"    .inst 0x910003fd\n"
"    .inst 0xa9025bf5\n"
"    .inst 0x910243b6\n"
"    adrp x16, mode_schedule_continue\n"
"    ldr x16, [x16, #:lo12:mode_schedule_continue]\n"
"    br x16\n"
".globl clock_sequence_trampoline\n"
".type clock_sequence_trampoline, %function\n"
"clock_sequence_trampoline:\n"
PROBE_SAVE_ARGS
"    mov x1, x30\n"
"    bl capture_clock_sequence\n"
PROBE_RESTORE_ARGS
"    .inst 0xa9bb7bfd\n"
"    .inst 0x910003fd\n"
"    .inst 0xb9401001\n"
"    .inst 0xa90153f3\n"
"    adrp x16, clock_sequence_continue\n"
"    ldr x16, [x16, #:lo12:clock_sequence_continue]\n"
"    br x16\n"
".globl feature_detail_map_trampoline\n"
".type feature_detail_map_trampoline, %function\n"
"feature_detail_map_trampoline:\n"
PROBE_SAVE_ARGS
FEATURE_DETAIL_CAPTURE(0)
PROBE_RESTORE_ARGS
"    .inst 0xa9be7bfd\n"
"    .inst 0x910003fd\n"
"    .inst 0xf9400002\n"
"    .inst 0xa90153f3\n"
"    adrp x16, feature_detail_map_continue\n"
"    ldr x16, [x16, #:lo12:feature_detail_map_continue]\n"
"    br x16\n"
".globl feature_detail_lookup_trampoline\n"
".type feature_detail_lookup_trampoline, %function\n"
"feature_detail_lookup_trampoline:\n"
PROBE_SAVE_ARGS
FEATURE_DETAIL_CAPTURE(1)
PROBE_RESTORE_ARGS
"    .inst 0xa9bd7bfd\n"
"    .inst 0x910003fd\n"
"    .inst 0xa90153f3\n"
"    .inst 0x9100c3b4\n"
"    adrp x16, feature_detail_lookup_continue\n"
"    ldr x16, [x16, #:lo12:feature_detail_lookup_continue]\n"
"    br x16\n"
".globl feature_detail_check_trampoline\n"
".type feature_detail_check_trampoline, %function\n"
"feature_detail_check_trampoline:\n"
PROBE_SAVE_ARGS
FEATURE_DETAIL_CAPTURE(2)
PROBE_RESTORE_ARGS
"    .inst 0xa9be7bfd\n"
"    .inst 0x910003fd\n"
"    .inst 0xf9000bf3\n"
"    .inst 0xaa0003f3\n"
"    adrp x16, feature_detail_check_continue\n"
"    ldr x16, [x16, #:lo12:feature_detail_check_continue]\n"
"    br x16\n"
);
extern void shutter_detail_canonical_trampoline(void), shutter_detail_target_trampoline(void);
extern void shutter_detail_half_trampoline(void), shutter_detail_release_trampoline(void);
extern void shutter_detail_full_trampoline(void), shutter_detail_extra_trampoline(void);
extern void shutter_flow_core_trampoline(void), shutter_flow_final_trampoline(void), shutter_flow_send_trampoline(void);
extern void shutter_api_call_trampoline(void), shutter_api_wrapper_trampoline(void), shutter_api_execute_trampoline(void);
extern void shutter_mode0_trampoline(void), shutter_mode1_trampoline(void), shutter_mode2_trampoline(void);
extern void shutter_mode_exec_trampoline(void);
extern void shutter_mode_model_trampoline(void);
extern void shutter_mode_rep_trampoline(void), shutter_mode_scr_trampoline(void);
extern void shutter_mode_exposure_trampoline(void);
extern void shutter_mode_feature_trampoline(void), shutter_mode_feature_join_trampoline(void);
extern void system_mode_gate_trampoline(void), system_mode_start_trampoline(void);
extern void system_mode_write_trampoline(void), system_mode_still_trampoline(void), system_mode_movie_trampoline(void);
extern void system_mode_api_start_ee_trampoline(void), system_mode_api_forced_trampoline(void);
extern void ee_sequence_request_trampoline(void), ee_sequence_factory_trampoline(void), ee_sequence_run_trampoline(void);
extern void ee_sequence_enqueue_trampoline(void);
extern void feature_detail_map_trampoline(void), feature_detail_lookup_trampoline(void);
extern void feature_detail_check_trampoline(void);
extern void ee_sequence_restart_run_trampoline(void), ee_sequence_resume_run_trampoline(void);
extern void ee_sequence_still_lower_trampoline(void), ee_sequence_movie_lower_trampoline(void);
extern void ee_sequence_still_send_trampoline(void), ee_sequence_movie_send_trampoline(void);
extern void sequence_create_trampoline(void), mode_factory_table_trampoline(void), mode_factory_direct_trampoline(void);
extern void mode_dependency_trampoline(void), mode_schedule_trampoline(void), clock_sequence_trampoline(void);
static void enable_sequence_queue_observer(unsigned long base);
/* Read-only power-on entry observations. */
static unsigned int poweron_observer_enabled[2], poweron_observer_seen[2];
static unsigned long poweron_observer_base;
static void *poweron_dispatch_continue __attribute__((used));
static void *poweron_callback_continue __attribute__((used));
static const unsigned int poweron_dispatch_expected[4] = {
    0xa9bc7bfdu, 0x910003fdu, 0xa90153f3u, 0xaa0003f3u
};
static const unsigned int poweron_callback_expected[4] = {
    0xa9be7bfdu, 0x52800001u, 0x910003fdu, 0xf9000bf3u
};
static void poweron_observe_gate(unsigned long controller, unsigned int raw,
                                 unsigned long caller, unsigned int site, unsigned int n) {
    int saved_errno = *__errno_location();
    unsigned long vptr = 0;
    unsigned short field300 = 0;
    unsigned char field302 = 0, field303 = 0;
    unsigned int current17c = 0, model_m = 0, model_k = 0;
    long reads[7];
    int errors[7];
    int fd = open("/proc/self/mem", 0);
    int open_error = fd < 0 ? *__errno_location() : 0;
    reads[0] = model17c_observe_read(fd, controller, 0, &vptr, 8, errors);
    reads[1] = model17c_observe_read(fd, controller, 0x300, &field300, 2, errors + 1);
    reads[2] = model17c_observe_read(fd, controller, 0x302, &field302, 1, errors + 2);
    reads[3] = model17c_observe_read(fd, controller, 0x303, &field303, 1, errors + 3);
    reads[4] = model17c_observe_read(fd, poweron_observer_base, 0x7e5d570, &current17c, 4, errors + 4);
    reads[5] = model17c_observe_read(fd, poweron_observer_base, 0x7e6a7c8, &model_m, 4, errors + 5);
    reads[6] = model17c_observe_read(fd, poweron_observer_base, 0x7e739a8, &model_k, 4, errors + 6);
    int close_rc = fd < 0 ? -1 : close(fd);
    int close_error = fd < 0 ? EBADF : close_rc < 0 ? *__errno_location() : 0;
    char text[1536];
    snprintf(text, sizeof text,
             "site=%s n=%u pid=%d tid=%ld base=%#lx controller=%#lx caller_raw=%#lx caller_app=%#lx raw_u32=%#x raw_known=%u numeric_route_match=%u vptr=%#lx field300=%#x field302=%#x field303=%#x current17c=%#x model_m=%#x model_k=%#x open_rc=%d open_errno=%d reads=%ld/%ld/%ld/%ld/%ld/%ld/%ld read_errno=%d/%d/%d/%d/%d/%d/%d close_rc=%d close_errno=%d quota=poweron_entry16 observation_only=1 atomic_snapshot=0 phase=entry original_branch_observed=0 original_store_observed=0 original_return_observed=0 event_id_unverified=1 producer_unknown=1 capture_verified=0",
             site ? "callback" : "dispatch", n, getpid(), syscall(178), poweron_observer_base,
             controller, caller, caller >= poweron_observer_base ? caller - poweron_observer_base : ~0UL,
             raw, site ? 0u : 1u, site ? 0u : 1u, vptr, (unsigned int)field300,
             (unsigned int)field302, (unsigned int)field303, current17c, model_m, model_k,
             fd, open_error, reads[0], reads[1], reads[2], reads[3], reads[4], reads[5], reads[6],
             errors[0], errors[1], errors[2], errors[3], errors[4], errors[5], errors[6], close_rc, close_error);
    record("SHUTTER_DETAIL_POWERON ", text);
    *__errno_location() = saved_errno;
}
void capture_poweron_dispatch(unsigned long controller, unsigned int raw, unsigned long caller) {
    if (!__atomic_load_n(&poweron_observer_enabled[0], __ATOMIC_ACQUIRE) ||
        (raw & 0xff000fffu) != 0x01000090u ||
        __atomic_load_n(&poweron_observer_seen[0], __ATOMIC_RELAXED) >= 16) return;
    unsigned int n = __atomic_add_fetch(&poweron_observer_seen[0], 1, __ATOMIC_RELAXED);
    if (n <= 16) poweron_observe_gate(controller, raw, caller, 0, n);
}
void capture_poweron_callback(unsigned long controller, unsigned long caller) {
    if (!__atomic_load_n(&poweron_observer_enabled[1], __ATOMIC_ACQUIRE) ||
        __atomic_load_n(&poweron_observer_seen[1], __ATOMIC_RELAXED) >= 16) return;
    unsigned int n = __atomic_add_fetch(&poweron_observer_seen[1], 1, __ATOMIC_RELAXED);
    if (n <= 16) poweron_observe_gate(controller, 0, caller, 1, n);
}
__asm__(
".text\n"
".globl poweron_dispatch_trampoline\n"
".type poweron_dispatch_trampoline, %function\n"
"poweron_dispatch_trampoline:\n"
PROBE_SAVE_ARGS
"    mov w1, w2\n"
"    mov x2, x30\n"
"    bl capture_poweron_dispatch\n"
PROBE_RESTORE_ARGS
"    .inst 0xa9bc7bfd\n"
"    .inst 0x910003fd\n"
"    .inst 0xa90153f3\n"
"    .inst 0xaa0003f3\n"
"    adrp x16, poweron_dispatch_continue\n"
"    ldr x16, [x16, #:lo12:poweron_dispatch_continue]\n"
"    br x16\n"
".globl poweron_callback_trampoline\n"
".type poweron_callback_trampoline, %function\n"
"poweron_callback_trampoline:\n"
PROBE_SAVE_ARGS
"    mov x1, x30\n"
"    bl capture_poweron_callback\n"
PROBE_RESTORE_ARGS
"    .inst 0xa9be7bfd\n"
"    .inst 0x52800001\n"
"    .inst 0x910003fd\n"
"    .inst 0xf9000bf3\n"
"    adrp x16, poweron_callback_continue\n"
"    ldr x16, [x16, #:lo12:poweron_callback_continue]\n"
"    br x16\n"
);
extern void poweron_dispatch_trampoline(void);
extern void poweron_callback_trampoline(void);
static void install_poweron_observers(unsigned long base) {
    int saved_errno = *__errno_location();
    const unsigned long offsets[2] = {0x1951844UL, 0x209f300UL};
    const unsigned int *expected[2] = {poweron_dispatch_expected, poweron_callback_expected};
    void (*trampolines[2])(void) = {poweron_dispatch_trampoline, poweron_callback_trampoline};
    void **continuations[2] = {&poweron_dispatch_continue, &poweron_callback_continue};
    int invalid = !base ? -EFAULT : (base & 0xfffUL) ? -ENOTSUP :
        base > 0x7fffffffffffffffUL - 0x7e739abUL ? -EOVERFLOW :
        poweron_observer_base && poweron_observer_base != base ? -ENOTSUP : 0;
    for (unsigned int site = 0; site < 2; site++) {
        unsigned int original[4] = {0}, patched[4] = {0};
        int fd = invalid ? -1 : open("/proc/self/mem", 0);
        int open_error = invalid ? ENODATA : fd < 0 ? *__errno_location() : 0;
        int read_error = invalid ? -invalid : ENODATA, patch_error = ENODATA;
        long bytes = invalid ? -1 : model17c_observe_read(fd, base, offsets[site], original, 16, &read_error);
        long patch_bytes = -1;
        int arm_attempted = 0, arm_rc = 0;
        int rc = invalid ? invalid : fd < 0 ? -open_error : bytes != 16 ? -(read_error ? read_error : EIO) :
            memcmp(original, expected[site], sizeof original) ? -EILSEQ : 0;
        if (!rc) {
            poweron_observer_base = base;
            *continuations[site] = (void *)(base + offsets[site] + 16UL);
            arm_attempted = 1;
            arm_rc = model17c_arm_readonly_entry(base + offsets[site], expected[site], trampolines[site],
                site ? "poweron callback 0x209f300" : "poweron dispatcher 0x1951844");
            patch_bytes = model17c_observe_read(fd, base, offsets[site], patched, 16, &patch_error);
            const unsigned long stub[2] = {0xd61f020058000050UL, (unsigned long)trampolines[site]};
            rc = arm_rc ? arm_rc : patch_bytes != 16 ? -(patch_error ? patch_error : EIO) :
                memcmp(patched, stub, sizeof patched) ? -EILSEQ : 0;
        }
        __atomic_store_n(&poweron_observer_enabled[site], rc ? 0u : 1u, __ATOMIC_RELEASE);
        int close_rc = fd < 0 ? -1 : close(fd);
        int close_error = fd < 0 ? EBADF : close_rc < 0 ? *__errno_location() : 0;
        char text[768];
        snprintf(text, sizeof text,
                 "site=%s pid=%d target=appFw+%#lx base=%#lx rc=%d errno=%d open_rc=%d open_errno=%d read_rc=%ld read_errno=%d original_words=%08x/%08x/%08x/%08x arm_attempted=%d arm_rc=%d arm_errno=%d patch_read_rc=%ld patch_read_errno=%d patch_words=%08x/%08x/%08x/%08x close_rc=%d close_errno=%d observation_only=1 original_branch_observed=0 original_store_observed=0 original_return_observed=0",
                 site ? "callback" : "dispatch", getpid(), offsets[site], base, rc, rc < 0 ? -rc : 0,
                 fd, open_error, bytes, read_error, original[0], original[1], original[2], original[3],
                 arm_attempted, arm_rc, arm_rc < 0 ? -arm_rc : 0, patch_bytes, patch_error,
                 patched[0], patched[1], patched[2], patched[3], close_rc, close_error);
        record("SHUTTER_DETAIL_POWERON_PROBE ", text);
    }
    *__errno_location() = saved_errno;
}
static void install_shutter_detail_trace(unsigned long base) {
    const char *mode = getenv("MENU_INPUT_ROUTE_DETAIL");
    if (!mode) return; /* Experimental detail probes are independently opt-in. */
    int all = same_name(mode, "1");
    int handlers = all || same_name(mode, "handlers");
    int flows = all || same_name(mode, "flow");
    int selected[49] = {all || same_name(mode, "canonical"),
                       all || same_name(mode, "target"), handlers, handlers, handlers, handlers,
                       flows, flows, flows, flows, flows, flows, flows, flows, flows, flows, flows,
                       flows, flows, flows, flows, flows, flows, flows, flows, flows, flows,
                       flows, flows, flows, flows, flows, flows, flows, flows, flows, flows, flows,
                       flows, flows, flows, flows, flows, flows, flows, flows, flows, flows, flows};
    if (!selected[0] && !selected[1] && !handlers && !flows) {
        record("SHUTTER_DETAIL_REFUSED ", "unknown detail selection; no detail probes enabled");
        return;
    }
    const unsigned long offsets[49] = {0x1ac6710,0x1ac67d4,0x1b3a818,0x1aff508,0x1b54dc0,0x1b23a6c,
                                      0x1b54444,0x1af16dc,0x1af1584,0x2688f44,0x2688eac,0x2688a08,
                                      0x1b489f4,0x1b496e8,0x1b4a000,0x26b8428,0x1b25cb0,
                                      0x205fcd0,0x209dd68,0x26cb0ec,0x1b4987c,0x1b49a34,
                                      0x26c96b0,0x26c9534,0x25d38d0,0x26c8ed4,0x26c91d8,
                                      0x2489564,0x3274f90,0x347618c,0x24e9eb4,
                                      0x1b5a09c,0x1b6f8f4,0x1b76980,0x26c9848,0x26c915c,
                                      0x3418e58,0x30aba88,0x24cc968,0x248ff44,0x32c6edc,
                                      0x34cb808,0x34cb948,0x3546040,0x35461e8,0x303d93c,0x303cb84,0x3222ad0,0x306f494};
    const unsigned int expected[49][4] = {
        {0x52a04223,0xb9402fa2,0x6b03001f,0xf94013a1},
        {0xf9400003,0xf9400bf3,0xf9400863,0xa8c37bfd},
        {0xa9b77bfd,0x910003fd,0xa90153f3,0x9101c3b3},
        {0xa9bc7bfd,0x910003fd,0xa90153f3,0x9100e3b3},
        {0xa9bc7bfd,0x910003fd,0xa90153f3,0x9100e3b4},
        {0xa9b87bfd,0x910003fd,0xa9025bf5,0x910123b5},
        {0xa9b67bfd,0x910003fd,0xa90363f7,0xaa0003f8},
        {0xa9bb7bfd,0x910003fd,0xa9025bf5,0x2a0103f6},
        {0xa9bb7bfd,0x910003fd,0xa9025bf5,0xaa0003f5},
        {0xa9b97bfd,0x910003fd,0xf90013f5,0xaa0003f5},
        {0xa9bc7bfd,0x910003fd,0xa90153f3,0x9100e3b3},
        {0xa9b77bfd,0x910003fd,0xa90153f3,0x910183b4},
        {0xd10403ff,0xa9037bfd,0x9100c3fd,0x910343a4},
        {0xd10403ff,0xa9037bfd,0x9100c3fd,0x910343a4},
        {0xd10403ff,0xa9037bfd,0x9100c3fd,0x910343a4},
        {0xa9b87bfd,0x910003fd,0xf90013f5,0xaa0003f5},
        {0xd103c3ff,0xa9037bfd,0x9100c3fd,0x910303a4},
        {0xa9b57bfd,0x910003fd,0xa9025bf5,0x910203b5},
        {0xd11203ff,0xa9ba7bfd,0x910003fd,0xa90153f3},
        {0xa9b57bfd,0x910003fd,0xf90013f5,0xaa0003f5},
        {0x52800061,0xb9400f00,0x72a04481,0x6b01001f},
        {0x2a1503f6,0x52800017,0xb9400f00,0x528000a1},
        {0xa9b87bfd,0x910003fd,0xa9025bf5,0x910123b6},
        {0xa9b97bfd,0x910003fd,0xa90153f3,0x910103b4},
        {0xa9b57bfd,0x910003fd,0xa90153f3,0x910243b3},
        {0xa9b67bfd,0x910003fd,0xa90153f3,0x910203b3},
        {0xa9b77bfd,0x910003fd,0xa90153f3,0x9101c3b3},
        {0xa9be7bfd,0x910003fd,0xf9000bf3,0xaa0003f3},
        {0xa9bc7bfd,0x910003fd,0xa90153f3,0xaa0003f3},
        {0xa9bc7bfd,0x910003fd,0xa90153f3,0xaa0003f3},
        {0xa9ba7bfd,0x910003fd,0xa90153f3,0xaa0003f4},
        {0xa9be7bfd,0x910003fd,0xf9400002,0xa90153f3},
        {0xa9bd7bfd,0x910003fd,0xa90153f3,0x9100c3b4},
        {0xa9be7bfd,0x910003fd,0xf9000bf3,0xaa0003f3},
        {0xa9bc7bfd,0xd2800002,0xd2800001,0x910003fd},
        {0xa9bc7bfd,0xd2800002,0xd2800001,0x910003fd},
        {0xd10bc3ff,0xa9ba7bfd,0x910003fd,0xa9025bf5},
        {0xa9bc7bfd,0x910003fd,0xb9401c01,0xa90153f3},
        {0xd10343ff,0x528005e0,0xa9037bfd,0x9100c3fd},
        {0xa9be7bfd,0x910003fd,0xf9000bf3,0xaa0003f3},
        {0xa9bc7bfd,0x910003fd,0xa9025bf5,0xaa0003f5},
        {0xa9be7bfd,0x910003fd,0xa90153f3,0xaa0003f3},
        {0xa9be7bfd,0x910003fd,0xa90153f3,0xaa0003f3},
        {0xa9bb7bfd,0xd2800202,0x910003fd,0xa90153f3},
        {0xa9bb7bfd,0x910003fd,0xb9400000,0xf9000bf3},
        {0xa9b87bfd,0x910003fd,0xa90153f3,0x910143b4},
        {0xa9bd7bfd,0xb201f3e2,0xf2955562,0x910003fd},
        {0xa9b77bfd,0x910003fd,0xa9025bf5,0x910243b6},
        {0xa9bb7bfd,0x910003fd,0xb9401001,0xa90153f3}};
    for (unsigned int i=0;i<49;i++) if (selected[i]) for (unsigned int j=0;j<4;j++)
        if (((const unsigned int *)(base+offsets[i]))[j] != expected[i][j]) {
            record("SHUTTER_DETAIL_REFUSED ", "original bytes differ; detail probes disabled");
            return;
        }
    shutter_detail_canonical_continue=(void *)(base+0x1ac6720);
    shutter_detail_target_continue=(void *)(base+0x1ac67e4);
    shutter_detail_half_continue=(void *)(base+0x1b3a828);
    shutter_detail_release_continue=(void *)(base+0x1aff518);
    shutter_detail_full_continue=(void *)(base+0x1b54dd0);
    shutter_detail_extra_continue=(void *)(base+0x1b23a7c);
    shutter_flow_core_continue=(void *)(base+0x1b54454);
    shutter_flow_final_continue=(void *)(base+0x1af16ec);
    shutter_flow_send_continue=(void *)(base+0x1af1594);
    shutter_api_call_continue=(void *)(base+0x2688f54);
    shutter_api_wrapper_continue=(void *)(base+0x2688ebc);
    shutter_api_execute_continue=(void *)(base+0x2688a18);
    shutter_mode0_continue=(void *)(base+0x1b48a04);
    shutter_mode1_continue=(void *)(base+0x1b496f8);
    shutter_mode2_continue=(void *)(base+0x1b4a010);
    shutter_mode_exec_continue=(void *)(base+0x26b8438);
    shutter_mode_model_continue=(void *)(base+0x1b25cc0);
    shutter_mode_rep_continue=(void *)(base+0x205fce0);
    shutter_mode_scr_continue=(void *)(base+0x209dd78);
    shutter_mode_exposure_continue=(void *)(base+0x26cb0fc);
    shutter_mode_feature_continue=(void *)(base+0x1b4988c);
    shutter_mode_feature_join_continue=(void *)(base+0x1b49a44);
    system_mode_gate_continue=(void *)(base+0x26c96c0);
    system_mode_start_continue=(void *)(base+0x26c9544);
    system_mode_write_continue=(void *)(base+0x25d38e0);
    system_mode_still_continue=(void *)(base+0x26c8ee4);
    system_mode_movie_continue=(void *)(base+0x26c91e8);
    system_mode_api_start_ee_continue=(void *)(base+0x26c9858);
    system_mode_api_forced_continue=(void *)(base+0x26c916c);
    ee_sequence_request_continue=(void *)(base+0x2489574);
    ee_sequence_enqueue_continue=(void *)(base+0x24e9ec4);
    feature_detail_map_continue=(void *)(base+0x1b5a0ac);
    feature_detail_lookup_continue=(void *)(base+0x1b6f904);
    feature_detail_check_continue=(void *)(base+0x1b76990);
    ee_sequence_restart_run_continue=(void *)(base+0x3418e68);
    ee_sequence_resume_run_continue=(void *)(base+0x30aba98);
    sequence_create_continue=(void *)(base+0x24cc978);
    mode_factory_table_continue=(void *)(base+0x248ff54);
    mode_factory_direct_continue=(void *)(base+0x32c6eec);
    mode_dependency_continue=(void *)(base+0x303d94c);
    mode_schedule_continue=(void *)(base+0x3222ae0);
    clock_sequence_continue=(void *)(base+0x306f4a4);
    ee_sequence_still_lower_continue=(void *)(base+0x34cb818);
    ee_sequence_movie_lower_continue=(void *)(base+0x34cb958);
    ee_sequence_still_send_continue=(void *)(base+0x3546050);
    ee_sequence_movie_send_continue=(void *)(base+0x35461f8);
    ee_sequence_factory_continue=(void *)(base+0x3274fa0);
    ee_sequence_run_continue=(void *)(base+0x347619c);
    if (selected[0]) arm_entry_probe(base+offsets[0],expected[0],shutter_detail_canonical_trampoline,
                    shutter_detail_canonical_continue,"shutter canonical event 0x1ac6710");
    if (selected[1]) arm_entry_probe(base+offsets[1],expected[1],shutter_detail_target_trampoline,
                    shutter_detail_target_continue,"shutter selected target 0x1ac67d4");
    if (selected[2]) arm_entry_probe(base+offsets[2],expected[2],shutter_detail_half_trampoline,
                    shutter_detail_half_continue,"shutter half handler 0x1b3a818");
    if (selected[3]) arm_entry_probe(base+offsets[3],expected[3],shutter_detail_release_trampoline,
                    shutter_detail_release_continue,"shutter release handler 0x1aff508");
    if (selected[4]) arm_entry_probe(base+offsets[4],expected[4],shutter_detail_full_trampoline,
                    shutter_detail_full_continue,"shutter full handler 0x1b54dc0");
    if (selected[5]) arm_entry_probe(base+offsets[5],expected[5],shutter_detail_extra_trampoline,
                    shutter_detail_extra_continue,"shutter extra handler 0x1b23a6c");
    if (selected[6]) arm_entry_probe(base+offsets[6],expected[6],shutter_flow_core_trampoline,
                    shutter_flow_core_continue,"shutter full core 0x1b54444");
    if (selected[7]) arm_entry_probe(base+offsets[7],expected[7],shutter_flow_final_trampoline,
                    shutter_flow_final_continue,"shutter final event 0x1af16dc");
    if (selected[8]) arm_entry_probe(base+offsets[8],expected[8],shutter_flow_send_trampoline,
                    shutter_flow_send_continue,"shutter screen event send 0x1af1584");
    if (selected[9]) arm_entry_probe(base+offsets[9],expected[9],shutter_api_call_trampoline,
                    shutter_api_call_continue,"shutter capture API call 0x2688f44");
    if (selected[10]) arm_entry_probe(base+offsets[10],expected[10],shutter_api_wrapper_trampoline,
                    shutter_api_wrapper_continue,"shutter capture API wrapper 0x2688eac");
    if (selected[11]) arm_entry_probe(base+offsets[11],expected[11],shutter_api_execute_trampoline,
                    shutter_api_execute_continue,"shutter execute cap seq 0x2688a08");
    if (selected[12]) arm_entry_probe(base+offsets[12],expected[12],shutter_mode0_trampoline,
                    shutter_mode0_continue,"mode handler 0x1b489f4");
    if (selected[13]) arm_entry_probe(base+offsets[13],expected[13],shutter_mode1_trampoline,
                    shutter_mode1_continue,"mode handler 0x1b496e8");
    if (selected[14]) arm_entry_probe(base+offsets[14],expected[14],shutter_mode2_trampoline,
                    shutter_mode2_continue,"mode handler 0x1b4a000");
    if (selected[15]) arm_entry_probe(base+offsets[15],expected[15],shutter_mode_exec_trampoline,
                    shutter_mode_exec_continue,"mode executor 0x26b8428");
    if (selected[16]) arm_entry_probe(base+offsets[16],expected[16],shutter_mode_model_trampoline,
                    shutter_mode_model_continue,"mode model handler 0x1b25cb0");
    if (selected[17]) arm_entry_probe(base+offsets[17],expected[17],shutter_mode_rep_trampoline,
                    shutter_mode_rep_continue,"rep_boot mode change 0x205fcd0");
    if (selected[18]) arm_entry_probe(base+offsets[18],expected[18],shutter_mode_scr_trampoline,
                    shutter_mode_scr_continue,"scr0039 mode change 0x209dd68");
    if (selected[19]) arm_entry_probe(base+offsets[19],expected[19],shutter_mode_exposure_trampoline,
                    shutter_mode_exposure_continue,"mode exposure change 0x26cb0ec");
    if (selected[20]) arm_entry_probe(base+offsets[20],expected[20],shutter_mode_feature_trampoline,
                    shutter_mode_feature_continue,"mode feature available 0x1b4987c");
    if (selected[21]) arm_entry_probe(base+offsets[21],expected[21],shutter_mode_feature_join_trampoline,
                    shutter_mode_feature_join_continue,"mode feature/executor join 0x1b49a34");
    if (selected[22]) arm_entry_probe(base+offsets[22],expected[22],system_mode_gate_trampoline,
                    system_mode_gate_continue,"system mode gate 0x26c96b0");
    if (selected[23]) arm_entry_probe(base+offsets[23],expected[23],system_mode_start_trampoline,
                    system_mode_start_continue,"system mode start 0x26c9534");
    if (selected[24]) arm_entry_probe(base+offsets[24],expected[24],system_mode_write_trampoline,
                    system_mode_write_continue,"system mode write 0x25d38d0");
    if (selected[25]) arm_entry_probe(base+offsets[25],expected[25],system_mode_still_trampoline,
                    system_mode_still_continue,"system mode still 0x26c8ed4");
    if (selected[26]) arm_entry_probe(base+offsets[26],expected[26],system_mode_movie_trampoline,
                    system_mode_movie_continue,"system mode movie 0x26c91d8");
    if (selected[27]) arm_entry_probe(base+offsets[27],expected[27],ee_sequence_request_trampoline,
                    ee_sequence_request_continue,"EE sequence request 0x2489564");
    if (selected[28]) arm_entry_probe(base+offsets[28],expected[28],ee_sequence_factory_trampoline,
                    ee_sequence_factory_continue,"EE sequence factory 0x3274f90");
    if (selected[29]) arm_entry_probe(base+offsets[29],expected[29],ee_sequence_run_trampoline,
                    ee_sequence_run_continue,"EE sequence run 0x347618c");
    if (selected[30]) arm_entry_probe(base+offsets[30],expected[30],ee_sequence_enqueue_trampoline,
                    ee_sequence_enqueue_continue,"EE sequence enqueue 0x24e9eb4");
    if (selected[31]) arm_entry_probe(base+offsets[31],expected[31],feature_detail_map_trampoline,
                    feature_detail_map_continue,"feature map 0x1b5a09c");
    if (selected[32]) arm_entry_probe(base+offsets[32],expected[32],feature_detail_lookup_trampoline,
                    feature_detail_lookup_continue,"feature descriptor lookup 0x1b6f8f4");
    if (selected[33]) arm_entry_probe(base+offsets[33],expected[33],feature_detail_check_trampoline,
                    feature_detail_check_continue,"feature descriptor check 0x1b76980");
    if (selected[34]) arm_entry_probe(base+offsets[34],expected[34],system_mode_api_start_ee_trampoline,
                    system_mode_api_start_ee_continue,"start EE API 0x26c9848");
    if (selected[35]) arm_entry_probe(base+offsets[35],expected[35],system_mode_api_forced_trampoline,
                    system_mode_api_forced_continue,"start EE forced API 0x26c915c");
    if (selected[36]) arm_entry_probe(base+offsets[36],expected[36],ee_sequence_restart_run_trampoline,
                    ee_sequence_restart_run_continue,"EE restart run 0x3418e58");
    if (selected[37]) arm_entry_probe(base+offsets[37],expected[37],ee_sequence_resume_run_trampoline,
                    ee_sequence_resume_run_continue,"EE resume run 0x30aba88");
    if (selected[38]) arm_entry_probe(base+offsets[38],expected[38],sequence_create_trampoline,
                    sequence_create_continue,"model create_sequence 0x24cc968");
    if (selected[39]) arm_entry_probe(base+offsets[39],expected[39],mode_factory_table_trampoline,
                    mode_factory_table_continue,"mode transition table factory 0x248ff44");
    if (selected[40]) arm_entry_probe(base+offsets[40],expected[40],mode_factory_direct_trampoline,
                    mode_factory_direct_continue,"mode transition direct factory 0x32c6edc");
    if (selected[41]) arm_entry_probe(base+offsets[41],expected[41],ee_sequence_still_lower_trampoline,
                    ee_sequence_still_lower_continue,"EE still lower 0x34cb808");
    if (selected[42]) arm_entry_probe(base+offsets[42],expected[42],ee_sequence_movie_lower_trampoline,
                    ee_sequence_movie_lower_continue,"EE movie lower 0x34cb948");
    if (selected[43]) arm_entry_probe(base+offsets[43],expected[43],ee_sequence_still_send_trampoline,
                    ee_sequence_still_send_continue,"EE still send 0x3546040");
    if (selected[44]) arm_entry_probe(base+offsets[44],expected[44],ee_sequence_movie_send_trampoline,
                    ee_sequence_movie_send_continue,"EE movie send 0x35461e8");
    if (selected[45]) arm_entry_probe(base+offsets[45],expected[45],mode_dependency_trampoline,
                    mode_dependency_continue,"mode transition dependency 0x303d93c");
    if (selected[46]) install_dep_wait_probe(base);
    if (selected[47]) arm_entry_probe(base+offsets[47],expected[47],mode_schedule_trampoline,
                    mode_schedule_continue,"mode transition schedule 0x3222ad0");
    if (selected[48]) arm_entry_probe(base+offsets[48],expected[48],clock_sequence_trampoline,
                    clock_sequence_continue,"sequence clock run 0x306f494");
    if (flows) enable_sequence_queue_observer(base);
    const char *model17c_runtime_ro = getenv("MENU_MODEL17C_RUNTIME_OBSERVE");
    if (flows && !(model17c_runtime_ro && same_name(model17c_runtime_ro,
            "virtual-model17c-runtime-ro-v1"))) install_model17c_observer(base);
    if (flows) install_poweron_observers(base);
}
/* Natural startup frontier: mode transition, enter-rec-still and boot run_i return.
   Separate from MENU_ENTRY_PROBES so the known BOOT_FULFIL +8 continuation hazard is not enabled.
   Every site replays its exact original 16-byte prologue and preserves NZCV/errno/args. */
static unsigned int mode_transition_seen, enter_rec_still_seen;
void capture_mode_transition(unsigned long object, unsigned long caller) {
    if (mode_transition_seen++ >= 8) return;
    int saved_errno = *__errno_location();
    unsigned int selector[2] = {0}, previous[2] = {0};
    int fd = open("/proc/self/mem", 0);
    long have_selector = fd < 0 ? -1 : pread(fd, selector, sizeof selector, (long)(object + 0xf724UL));
    long have_previous = fd < 0 ? -1 : pread(fd, previous, 4, (long)(appfw_base + 0x7e5d450UL));
    have_previous |= fd < 0 ? -1 : pread(fd, previous+1, 4, (long)(appfw_base + 0x7e5d4c8UL));
    if (fd >= 0) close(fd);
    char text[320];
    snprintf(text, sizeof text,
             "n=%u tid=%ld object=%#lx mode=%#x source=%#x prev=%#x/%#x reads=%ld/%ld caller=appFw+%#lx",
             mode_transition_seen, syscall(178), object, selector[0], selector[1],
             previous[0], previous[1], have_selector, have_previous, caller-appfw_base);
    record("MODE_TRANSITION ", text);
    *__errno_location() = saved_errno;
}
void capture_enter_rec_still(unsigned long object, unsigned long caller) {
    if (enter_rec_still_seen++ >= 8) return;
    int saved_errno = *__errno_location();
    unsigned int ee[3] = {0};
    int fd = open("/proc/self/mem", 0);
    long have_ee = fd < 0 ? -1 : pread(fd, ee, 4, (long)(appfw_base + 0x7e5c240UL));
    have_ee |= fd < 0 ? -1 : pread(fd, ee+1, 4, (long)(appfw_base + 0x7e5dd40UL));
    have_ee |= fd < 0 ? -1 : pread(fd, ee+2, 4, (long)(appfw_base + 0x7e67700UL));
    if (fd >= 0) close(fd);
    char text[288];
    snprintf(text, sizeof text, "n=%u tid=%ld object=%#lx ee_enable=%u source=%u ee_status=%u reads=%ld caller=appFw+%#lx",
             enter_rec_still_seen, syscall(178), object, ee[0], ee[1], ee[2], have_ee, caller-appfw_base);
    record("ENTER_REC_STILL ", text);
    *__errno_location() = saved_errno;
}
__asm__(
".text\n"
".globl mode_transition_trampoline\n"
".type mode_transition_trampoline, %function\n"
"mode_transition_trampoline:\n"
PROBE_SAVE_ARGS
"    mov x1, x30\n"
"    bl capture_mode_transition\n"
PROBE_RESTORE_ARGS
"    .inst 0xa9b67bfd\n"
"    .inst 0x910003fd\n"
"    .inst 0xa90363f7\n"
"    .inst 0x9101c3b7\n"
"    adrp x16, mode_transition_continue\n"
"    ldr x16, [x16, #:lo12:mode_transition_continue]\n"
"    br x16\n"
);
extern void mode_transition_trampoline(void);
static void *mode_transition_continue;
__asm__(
".text\n"
".globl enter_rec_still_trampoline\n"
".type enter_rec_still_trampoline, %function\n"
"enter_rec_still_trampoline:\n"
PROBE_SAVE_ARGS
"    mov x1, x30\n"
"    bl capture_enter_rec_still\n"
PROBE_RESTORE_ARGS
"    .inst 0xd13a03ff\n"
"    .inst 0xa9ba7bfd\n"
"    .inst 0x910003fd\n"
"    .inst 0xa90153f3\n"
"    adrp x16, enter_rec_still_continue\n"
"    ldr x16, [x16, #:lo12:enter_rec_still_continue]\n"
"    br x16\n"
);
extern void enter_rec_still_trampoline(void);
static void *enter_rec_still_continue;
static unsigned int upm_model_error_seen, boot_fatal_409_seen, boot_fatal_common_seen;
void capture_upm_model_error(unsigned long error, unsigned long output, unsigned long frame) {
    if (upm_model_error_seen++ >= 16) return;
    int saved_errno = *__errno_location();
    unsigned long caller = 0;
    unsigned int previous = 0;
    int fd = open("/proc/self/mem", 0);
    long have_caller = fd < 0 ? -1 : pread(fd, &caller, sizeof caller, (long)(frame + 8));
    long have_previous = fd < 0 ? -1 : pread(fd, &previous, sizeof previous, (long)output);
    if (fd >= 0) close(fd);
    char text[320];
    snprintf(text, sizeof text,
             "n=%u tid=%ld error=%#lx output=%#lx previous=%#x frame=%#lx caller=appFw+%#lx reads=%ld/%ld",
             upm_model_error_seen, syscall(178), error, output, previous, frame,
             caller - appfw_base, have_caller, have_previous);
    record("UPM_MODEL_ERROR ", text);
    *__errno_location() = saved_errno;
}
void capture_boot_fatal_409(unsigned long frame) {
    if (boot_fatal_409_seen++ >= 4) return;
    int saved_errno = *__errno_location();
    unsigned int error = 0;
    int fd = open("/proc/self/mem", 0);
    long have_error = fd < 0 ? -1 : pread(fd, &error, sizeof error, (long)(frame + 240));
    if (fd >= 0) close(fd);
    char text[192];
    snprintf(text, sizeof text, "n=%u tid=%ld line=409 error=%#x frame=%#lx read=%ld",
             boot_fatal_409_seen, syscall(178), error, frame, have_error);
    record("BOOT_FATAL_409 ", text);
    *__errno_location() = saved_errno;
}
__asm__(
".text\n"
".globl upm_model_error_trampoline\n"
".type upm_model_error_trampoline, %function\n"
"upm_model_error_trampoline:\n"
PROBE_SAVE_ARGS
"    mov x1, x21\n"
"    mov x2, x29\n"
"    bl capture_upm_model_error\n"
PROBE_RESTORE_ARGS
"    .inst 0xf9401bf7\n"
"    .inst 0xa94153f3\n"
"    .inst 0xb90002a0\n"
"    .inst 0xa9425bf5\n"
"    adrp x16, upm_model_error_continue\n"
"    ldr x16, [x16, #:lo12:upm_model_error_continue]\n"
"    br x16\n"
);
extern void upm_model_error_trampoline(void);
static void *upm_model_error_continue;
__asm__(
".text\n"
".globl boot_fatal_409_trampoline\n"
".type boot_fatal_409_trampoline, %function\n"
"boot_fatal_409_trampoline:\n"
PROBE_SAVE_ARGS
"    mov x0, x29\n"
"    bl capture_boot_fatal_409\n"
PROBE_RESTORE_ARGS
"    .inst 0xb940f3a3\n"
"    .inst 0x52803322\n"
"    .inst 0xaa1403e1\n"
"    adrp x16, boot_fatal_409_continue\n"
"    ldr x16, [x16, #:lo12:boot_fatal_409_continue]\n"
"    br x16\n"
);
extern void boot_fatal_409_trampoline(void);
static void *boot_fatal_409_continue;
void capture_boot_fatal_common(unsigned long line, unsigned long error, unsigned long frame) {
    if (boot_fatal_common_seen++ >= 8) return;
    int saved_errno = *__errno_location();
    char text[192];
    snprintf(text, sizeof text, "n=%u tid=%ld line=%lu error=%#lx frame=%#lx",
             boot_fatal_common_seen, syscall(178), line, error, frame);
    record("BOOT_FATAL_COMMON ", text);
    *__errno_location() = saved_errno;
}
__asm__(
".text\n"
".globl boot_fatal_common_trampoline\n"
".type boot_fatal_common_trampoline, %function\n"
"boot_fatal_common_trampoline:\n"
PROBE_SAVE_ARGS
"    mov x0, x2\n"
"    mov x1, x3\n"
"    mov x2, x29\n"
"    bl capture_boot_fatal_common\n"
PROBE_RESTORE_ARGS
"    mov x1, x21\n"
"    adrp x16, boot_fatal_format_page\n"
"    ldr x16, [x16, #:lo12:boot_fatal_format_page]\n"
"    mov x0, x16\n"
"    add x0, x0, #0xba3\n"
"    adrp x16, boot_fatal_common_continue\n"
"    ldr x30, [x16, #:lo12:boot_fatal_common_continue]\n"
"    adrp x16, boot_fatal_logger\n"
"    ldr x16, [x16, #:lo12:boot_fatal_logger]\n"
"    br x16\n"
);
extern void boot_fatal_common_trampoline(void);
static void *boot_fatal_common_continue, *boot_fatal_format_page, *boot_fatal_logger;
static void install_natural_start_trace(unsigned long base) {
    mode_transition_continue = (void *)(base + 0x33aa0e0UL);
    enter_rec_still_continue = (void *)(base + 0x339d45cUL);
    upm_model_error_continue = (void *)(base + 0x359e8c8UL);
    boot_fatal_409_continue = (void *)(base + 0x305b974UL);
    boot_fatal_common_continue = (void *)(base + 0x305b980UL);
    boot_fatal_format_page = (void *)(base + 0x48bf000UL);
    boot_fatal_logger = (void *)(base + 0x36804c8UL);
    arm_entry_probe(base + 0x33aa0d0UL,
                    (const unsigned int[4]){0xa9b67bfd,0x910003fd,0xa90363f7,0x9101c3b7},
                    (void *)mode_transition_trampoline, mode_transition_continue, "mode transition 0x33aa0d0");
    arm_entry_probe(base + 0x339d44cUL,
                    (const unsigned int[4]){0xd13a03ff,0xa9ba7bfd,0x910003fd,0xa90153f3},
                    (void *)enter_rec_still_trampoline, enter_rec_still_continue, "enter rec still 0x339d44c");
    arm_entry_probe(base + 0x359e8b8UL,
                    (const unsigned int[4]){0xf9401bf7,0xa94153f3,0xb90002a0,0xa9425bf5},
                    (void *)upm_model_error_trampoline, upm_model_error_continue, "UPM model error 0x359e8b8");
    /* Equivalent branch-target continuation, not a literal replay of the original B at 0x305be30. */
    arm_entry_probe(base + 0x305be24UL,
                    (const unsigned int[4]){0xb940f3a3,0x52803322,0xaa1403e1,0x17fffed1},
                    (void *)boot_fatal_409_trampoline, boot_fatal_409_continue, "boot fatal line 409 0x305be24");
    /* Preserve the original logger, format pointer and LR=0x305b980 exactly. */
    arm_entry_probe(base + 0x305b970UL,
                    (const unsigned int[4]){0xaa1503e1,0x9000c320,0x912e8c00,0x941892d3},
                    (void *)boot_fatal_common_trampoline, boot_fatal_common_continue, "boot fatal common 0x305b970");
}
/* sequence_boot::run (0x305e9b8) calls run_i (0x305e730? no: 0x305b730) and, immediately after it
   returns, fulfils the promise the UI thread is blocked on:
       305e9e4  bl  run_i
       305e9e8  ldr x0,[x19,#16]      ; promise
       305e9ec  bl  0x2e06480(P)      ; fulfil
   So "run_i returned" is the exact gate for the shooting screen. Observing 0x305e9e8 tells us
   whether the boot sequence body ever completed, which nothing else in the log shows: the
   APPFW_LOG with caller=appFw+0x305e9e0 only proves run_i was *entered*.
   Read-only: the trampoline replays the two overwritten instructions and continues. */
/* run_i's last gate before its source-level `assert at` (sequence/sequence_boot.cpp:1436) is
   0x34caa48(obj, arg); it forwards to 0x350c6fc, which switches on *(u32*)obj and treats a value
   above 4 as the error branch. Recording the object's first word and the eventual return value
   shows whether the firmware asked for a state we never provided, instead of guessing from logs.
   Read-only: the trampoline replays the four overwritten instructions and continues. */
/* run_i (0x305b730) has exactly one `ret`, at 0x305b9bc, reached by the sequential epilogue
   0x305b9b0 (ldp x25/x26, ldp x27/x28, ldp x29/x30). No branch or jump table targets those four
   instructions (checked by scanning every B/BL/B.cond/CBZ/CBNZ/TBZ/TBNZ in run_i's range), so
   patching the epilogue entry observes "run_i returned" without altering any control flow.
   That return is the gate for the UI promise: run() calls run_i and then fulfils it. */
/* 0x205eecc is the function that runs after boot_start_seq's future (0x2e07044) returns and is
   the gate in front of rep_shooting selecting screen 0x235/0x17f/0xa8. Nothing in the log shows
   whether it is ever entered, so observe it directly: a probe here separates "boot sequence never
   got that far" from "it got there but picked a different branch". */
static unsigned int shooting_enter_seen;
void capture_shooting_enter(unsigned long object) {
    if (shooting_enter_seen++ < 4) {
        char text[128];
        snprintf(text, sizeof text, "n=%u tid=%ld this=%#lx", shooting_enter_seen, syscall(178), object);
        record("SHOOTING_ENTER ", text);
    }
}
__asm__(
".text\n"
".globl shooting_enter_trampoline\n"
".type shooting_enter_trampoline, %function\n"
"shooting_enter_trampoline:\n"
PROBE_SAVE_ARGS
"    bl capture_shooting_enter\n"
PROBE_RESTORE_ARGS
"    .inst 0xa9bc7bfd\n"            /* stp x29,x30,[sp,#-64]! */
"    .inst 0x910003fd\n"            /* mov x29,sp */
"    .inst 0xa9025bf5\n"            /* stp x21,x22,[sp,#32] */
"    .inst 0xaa0003f5\n"            /* mov x21,x0 */
"    adrp x16, shooting_enter_continue\n"
"    ldr x16, [x16, #:lo12:shooting_enter_continue]\n"
"    br x16\n"
);
extern void shooting_enter_trampoline(void);
static void *shooting_enter_continue;
static void install_shooting_probe(unsigned long base) {
    shooting_enter_continue = (void *)(base + 0x205eeccUL + 16);
    arm_entry_probe(base + 0x205eeccUL,
                    (const unsigned int[4]){0xa9bc7bfd, 0x910003fd, 0xa9025bf5, 0xaa0003f5},
                    (void *)shooting_enter_trampoline, shooting_enter_continue, "shooting gate 0x205eecc");
}
static unsigned int run_i_returned_seen;
void capture_run_i_return(unsigned long object, unsigned long frame) {
    if (run_i_returned_seen++ < 4) {
        char text[144];
        snprintf(text, sizeof text, "n=%u tid=%ld object=%#lx frame=%#lx",
                 run_i_returned_seen, syscall(178), object, frame);
        record("RUN_I_RET ", text);
    }
}
__asm__(
".text\n"
".globl run_i_return_trampoline\n"
".type run_i_return_trampoline, %function\n"
"run_i_return_trampoline:\n"
PROBE_SAVE_ARGS
"    mov x1, x29\n"
"    bl capture_run_i_return\n"
PROBE_RESTORE_ARGS
"    .inst 0xa9446bf9\n"            /* ldp x25,x26,[sp,#64] */
"    .inst 0xa94573fb\n"            /* ldp x27,x28,[sp,#80] */
"    .inst 0xa8d47bfd\n"            /* ldp x29,x30,[sp],#320 */
"    .inst 0xd65f03c0\n"            /* ret */
"    adrp x16, run_i_return_continue\n"
"    ldr x16, [x16, #:lo12:run_i_return_continue]\n"
"    br x16\n"
);
extern void run_i_return_trampoline(void);
static void *run_i_return_continue;
static void install_run_i_return_probe(unsigned long base) {
    /* The trampoline ends with `ret`, so the continuation is never taken; it exists only to keep
       the probe macro shape identical to the others. Point it at the real return address. */
    run_i_return_continue = (void *)(base + 0x305b9c0UL);
    arm_entry_probe(base + 0x305b9b0UL,
                    (const unsigned int[4]){0xa9446bf9, 0xa94573fb, 0xa8d47bfd, 0xd65f03c0},
                    (void *)run_i_return_trampoline, run_i_return_continue, "run_i return 0x305b9b0");
}
static unsigned int obj_dispatch_seen;
void capture_obj_dispatch(unsigned long object, unsigned long argument) {
    if (obj_dispatch_seen++ < 8) {
        unsigned int kind = 0xffffffffU;
        if (object > 0x100000UL && object < 0x800000000000UL) kind = *(unsigned int *)object;
        char text[176];
        snprintf(text, sizeof text, "n=%u tid=%ld obj=%#lx kind=%#x arg=%#lx",
                 obj_dispatch_seen, syscall(178), object, kind, argument);
        record("OBJ_DISPATCH ", text);
    }
}
__asm__(
".text\n"
".globl obj_dispatch_trampoline\n"
".type obj_dispatch_trampoline, %function\n"
"obj_dispatch_trampoline:\n"
PROBE_SAVE_ARGS
"    bl capture_obj_dispatch\n"
PROBE_RESTORE_ARGS
"    .inst 0xa9be7bfd\n"            /* stp x29,x30,[sp,#-32]! */
"    .inst 0x910003fd\n"            /* mov x29,sp */
"    .inst 0xa90153f3\n"            /* stp x19,x20,[sp,#16] */
"    .inst 0xaa0003f3\n"            /* mov x19,x0 */
"    adrp x16, obj_dispatch_continue\n"
"    ldr x16, [x16, #:lo12:obj_dispatch_continue]\n"
"    br x16\n"
);
extern void obj_dispatch_trampoline(void);
static void *obj_dispatch_continue;
static unsigned int boot_fulfil_seen;
void capture_boot_fulfil(unsigned long seq_object, unsigned long promise) {
    if (boot_fulfil_seen++ < 4) {
        char text[160];
        snprintf(text, sizeof text, "n=%u tid=%ld seq=%#lx promise=%#lx run_i_returned=1",
                 boot_fulfil_seen, syscall(178), seq_object, promise);
        record("BOOT_FULFIL ", text);
    }
}
__asm__(
".text\n"
".globl boot_fulfil_trampoline\n"
".type boot_fulfil_trampoline, %function\n"
"boot_fulfil_trampoline:\n"
PROBE_SAVE_ARGS
"    ldr x0, [x19, #16]\n"          /* promise, as the original does before the call */
"    mov x1, x19\n"
"    bl capture_boot_fulfil\n"
PROBE_RESTORE_ARGS
"    .inst 0xf9400a60\n"            /* ldr x0,[x19,#16] */
"    .inst 0x97f69ea5\n"            /* bl 0x2e06480 */
"    adrp x16, boot_fulfil_continue\n"
"    ldr x16, [x16, #:lo12:boot_fulfil_continue]\n"
"    br x16\n"
);
extern void boot_fulfil_trampoline(void);
static void *boot_fulfil_continue;
static void *power_notice_continue;
static void install_issue4_sequence_probe(unsigned long base) {
    mode_schedule_continue=(void *)(base+0x3222ae0UL);
    arm_entry_probe(base+0x3222ad0UL,
        (const unsigned int[4]){0xa9b77bfd,0x910003fd,0xa9025bf5,0x910243b6},
        (void *)mode_schedule_trampoline,mode_schedule_continue,"issue4 sequence schedule 0x3222ad0");
}
static unsigned int power_notice_seen;
void capture_power_notice(void *message,unsigned long caller) {
    unsigned int words[4],length=real_msg_size?real_msg_size(message):0;
    unsigned int count=__atomic_add_fetch(&power_notice_seen,1,__ATOMIC_RELAXED);
    if(count>64 && (count&(count-1)))return;
    if(!power_notice_decode(message,length,words)) {
        /* The preserved original CBZ guarantees non-NULL; the callback itself reads its first word. */
        unsigned int command=*(const unsigned int *)message;
        char text[160];snprintf(text,sizeof text,"n=%u ptr=%p cmd=%#x osal_bytes=%u caller=%#lx",count,message,command,length,caller);
        record("POWER_NOTICE_UNDECODED ",text);return;
    }
    long mono[2]={-1,0},wall[2]={-1,0};
    syscall(113,1,mono);syscall(113,0,wall);
    char text[300];
    snprintf(text,sizeof text,"n=%u tid=%ld cmd=%#x src=%#x bytes=%u word4=%#x word8=%#x wordc=%#x mono=%ld.%09ld wall=%ld.%09ld caller=%#lx",
        count,syscall(178),words[0],real_get_source?real_get_source(message):0,length,
        words[1],words[2],words[3],mono[0],mono[1],wall[0],wall[1],caller);
    record("POWER_NOTICE ",text);
}
__asm__(
".text\n"
".globl power_notice_trampoline\n"
".type power_notice_trampoline, %function\n"
"power_notice_trampoline:\n"
PROBE_SAVE_ARGS
"    mov x1, x30\n"
"    bl capture_power_notice\n"
PROBE_RESTORE_ARGS
"    .inst 0xa9b97bfd\n"
"    .inst 0x528028e1\n"
"    .inst 0x72a01241\n"
"    .inst 0x910003fd\n"
"    adrp x16, power_notice_continue\n"
"    ldr x16, [x16, #:lo12:power_notice_continue]\n"
"    br x16\n"
);
extern void power_notice_trampoline(void);
static void *power_model_continue,*shutdown_enter_continue;
void capture_power_model(unsigned long self,const unsigned int *event,unsigned long caller) {
    (void)self;
    if(event[2]!=0x0100003cU && event[2]!=0x0100003dU && event[2]!=0x0100003eU)return;
    char text[220];
    const unsigned int *state=(const unsigned int *)(appfw_base+0x7e5dd88UL);
    snprintf(text,sizeof text,"event=%#x state=[%#x,%#x,%#x] caller=%#lx",event[2],state[0],state[1],state[2],caller);
    record("POWER_MODEL ",text);
}
void capture_shutdown_enter(unsigned long self,unsigned long caller) {
    (void)self;
    const unsigned int *state=(const unsigned int *)(appfw_base+0x7e5dd88UL);
    char text[220];long mono[2]={-1,0};syscall(113,1,mono);
    snprintf(text,sizeof text,"state=[%#x,%#x,%#x] mono=%ld.%09ld caller=%#lx",state[0],state[1],state[2],mono[0],mono[1],caller);
    record("SHUTDOWN_ENTER ",text);
}
__asm__(
".text\n"
".globl power_model_trampoline\n"
".type power_model_trampoline, %function\n"
"power_model_trampoline:\n"
PROBE_SAVE_ARGS
"    mov x2, x30\n"
"    bl capture_power_model\n"
PROBE_RESTORE_ARGS
"    .inst 0xa9b77bfd\n"
"    .inst 0x910003fd\n"
"    .inst 0xa90153f3\n"
"    .inst 0xaa0003f4\n"
"    adrp x16, power_model_continue\n"
"    ldr x16, [x16, #:lo12:power_model_continue]\n"
"    br x16\n"
".globl shutdown_enter_trampoline\n"
".type shutdown_enter_trampoline, %function\n"
"shutdown_enter_trampoline:\n"
PROBE_SAVE_ARGS
"    mov x1, x30\n"
"    bl capture_shutdown_enter\n"
PROBE_RESTORE_ARGS
"    .inst 0xa9b97bfd\n"
"    .inst 0x910003fd\n"
"    .inst 0xa90153f3\n"
"    .inst 0x910103b4\n"
"    adrp x16, shutdown_enter_continue\n"
"    ldr x16, [x16, #:lo12:shutdown_enter_continue]\n"
"    br x16\n"
);
extern void power_model_trampoline(void),shutdown_enter_trampoline(void);
static void *resume_on_continue,*resume_cancel_continue;
void capture_power_resume_route(unsigned long self,unsigned long caller,unsigned long route) {
    char text[180];snprintf(text,sizeof text,"route=%s this=%#lx caller=%#lx tid=%ld original_forwarded=1",
        route?"shutdown-cancel-20a079c":"shutdown-on-20a073c",self,caller,syscall(178));
    record("POWER_RESUME_ROUTE ",text);
}
#define RESUME_ROUTE_TRAMPOLINE(NAME, ROUTE, NEXT) \
".globl " NAME "\n.type " NAME ", %function\n" NAME ":\n" \
PROBE_SAVE_ARGS \
"    mov x1, x30\n    mov x2, #" ROUTE "\n    bl capture_power_resume_route\n" \
PROBE_RESTORE_ARGS \
"    .inst 0xa9bd7bfd\n    .inst 0x910003fd\n    .inst 0xa90153f3\n    .inst 0x9100a3b3\n" \
"    adrp x16, " NEXT "\n    ldr x16, [x16, #:lo12:" NEXT "]\n    br x16\n"
__asm__(".text\n"
RESUME_ROUTE_TRAMPOLINE("resume_on_trampoline","0","resume_on_continue")
RESUME_ROUTE_TRAMPOLINE("resume_cancel_trampoline","1","resume_cancel_continue")
);
#undef RESUME_ROUTE_TRAMPOLINE
extern void resume_on_trampoline(void),resume_cancel_trampoline(void);
static void *power_on_sequence_continue,*power_cancel_sequence_continue;
void capture_power_sequence(const unsigned char *self,unsigned long caller,unsigned long kind) {
    static unsigned int seen[2];
    unsigned int n=__atomic_add_fetch(&seen[kind?1:0],1,__ATOMIC_RELAXED);
    if(n>8 && (n&(n-1)))return;
    char text[300];snprintf(text,sizeof text,"kind=%s n=%u tid=%ld this=%p vtable_app=%#lx byte18=%u word1c=%#x word20=%#x word24=%#x caller_app=%#lx observation_only=1",
        kind?"power_off_cancel-33dccb8":"power_on-33dcf50",n,syscall(178),self,
        *(const unsigned long *)self-appfw_base,self[0x18],*(const unsigned int *)(self+0x1c),
        *(const unsigned int *)(self+0x20),*(const unsigned int *)(self+0x24),caller-appfw_base);
    record("POWER_SEQUENCE_ENTER ",text);
}
#define POWER_SEQUENCE_TRAMPOLINE(NAME, KIND, THIRD, FOURTH, NEXT) \
".globl " NAME "\n.type " NAME ", %function\n" NAME ":\n" \
PROBE_SAVE_ARGS \
"    mov x1, x30\n    mov x2, #" KIND "\n    bl capture_power_sequence\n" \
PROBE_RESTORE_ARGS \
"    .inst 0xa9ba7bfd\n    .inst 0x910003fd\n    .inst " THIRD "\n    .inst " FOURTH "\n" \
"    adrp x16, " NEXT "\n    ldr x16, [x16, #:lo12:" NEXT "]\n    br x16\n"
__asm__(".text\n"
POWER_SEQUENCE_TRAMPOLINE("power_on_sequence_trampoline","0","0xf90013f5","0xaa0003f5","power_on_sequence_continue")
POWER_SEQUENCE_TRAMPOLINE("power_cancel_sequence_trampoline","1","0xa90153f3","0xaa0003f4","power_cancel_sequence_continue")
);
#undef POWER_SEQUENCE_TRAMPOLINE
extern void power_on_sequence_trampoline(void),power_cancel_sequence_trampoline(void);
static void *power_request_continue,*power_queue_continue;
static void *volatile power_request_skip;
void capture_power_request_gate(unsigned long handle,unsigned long value,unsigned long argument,unsigned long gate,unsigned long caller) {
    static unsigned int seen[2];
    unsigned long relative=caller-appfw_base;
    unsigned int n=__atomic_add_fetch(&seen[relative==0x262aafcUL],1,__ATOMIC_RELAXED);
    if(n>8 && (n&(n-1)))return;
    char text[240];snprintf(text,sizeof text,"request=0x100 n=%u tid=%ld handle=%#lx value=%lu argument=%#lx original_gate=%lu caller_app=%#lx observation_only=1",
        n,syscall(178),handle,value,argument,gate,relative);
    record("POWER_REQUEST_GATE ",text);
}
void capture_power_queue_enter(const unsigned char *queue,const unsigned long *holder,unsigned long caller) {
    if(caller-appfw_base!=0x24d8778UL)return;
    static unsigned int seen;
    unsigned int n=__atomic_add_fetch(&seen,1,__ATOMIC_RELAXED);
    if(n>8 && (n&(n-1)))return;
    char text[200];snprintf(text,sizeof text,"request=0x100 n=%u tid=%ld queue_app=%#lx held_object=%#lx observation_only=1",
        n,syscall(178),(unsigned long)queue-appfw_base,*holder);
    record("POWER_QUEUE_ENTER ",text);
}
static unsigned int sequence_queue_observer_enabled;
void capture_sequence_queue_enter(const unsigned char *queue,const unsigned long *holder,unsigned long caller) {
    int saved_errno=*__errno_location();
    if(!__atomic_load_n(&sequence_queue_observer_enabled,__ATOMIC_RELAXED)) {
        *__errno_location()=saved_errno;
        return;
    }
    unsigned long vector=0,items=0,request=0,predicate=0;
    unsigned int id=0;
    unsigned char request_flag=0;
    int fd=open("/proc/self/mem",0);
    long hv=fd<0?-1:pread(fd,&vector,8,(long)holder);
    long iv=-1,ri=-1,ib=-1,pb=-1,fb=-1;
    if(fd>=0 && hv==8)iv=pread(fd,&items,8,(long)vector);
    if(fd>=0 && iv==8)ri=pread(fd,&request,8,(long)items);
    if(fd>=0 && ri==8)ib=pread(fd,&id,4,(long)request);
    if(fd>=0 && ib==4) {
        pb=pread(fd,&predicate,8,(long)(request+8));
        fb=pread(fd,&request_flag,1,(long)(request+0x10));
    }
    if(fd>=0)close(fd);
    if(ib!=4) {
        static unsigned int unresolved;
        unsigned int n=__atomic_add_fetch(&unresolved,1,__ATOMIC_RELAXED);
        if(n<=4) {
            char text[320];
            snprintf(text,sizeof text,"site=enqueue_unresolved n=%u tid=%ld queue_app=%#lx holder=%#lx vector=%#lx items=%#lx request=%#lx caller_app=%#lx reads=%ld/%ld/%ld/%ld observation_only=1",
                n,syscall(178),(unsigned long)queue-appfw_base,(unsigned long)holder,
                vector,items,request,caller-appfw_base,hv,iv,ri,ib);
            record("SEQUENCE_QUEUE ",text);
        }
    }
    else if(id==0x2f || id==0x12a || id==0x297 || id==0x2b7 || id==0x7e) {
        static unsigned int seen[2];
        unsigned int n=__atomic_add_fetch(&seen[id==0x7e],1,__ATOMIC_RELAXED);
        if(n<=(id==0x7e?16U:32U)) {
            char text[640];
            long tid=syscall(178);
            snprintf(text,sizeof text,"site=enqueue n=%u tid=%ld request_id=%#x queue_app=%#lx vector=%#lx request=%#lx predicate=%#lx request_flag=%#x caller_app=%#lx reads=%ld/%ld/%ld/%ld/%ld/%ld observation_only=1 quota=%s producer_tid=%ld caller_raw=%#lx atomic_snapshot=0 original_return_observed=0 predicate_return_observed=0",
                n,tid,id,(unsigned long)queue-appfw_base,vector,request,predicate,
                request_flag,caller-appfw_base,hv,iv,ri,ib,pb,fb,
                id==0x7e?"target7e":"generic",tid,caller);
            record("SEQUENCE_QUEUE ",text);
        }
    }
    *__errno_location()=saved_errno;
}
__asm__(".text\n"
".globl power_request_trampoline\n.type power_request_trampoline, %function\npower_request_trampoline:\n"
PROBE_SAVE_ARGS
"    mov x0, x20\n    mov w1, w21\n    mov x2, x22\n    mov w3, w23\n    ldr x4, [x29, #8]\n    bl capture_power_request_gate\n"
PROBE_RESTORE_ARGS
"    cbz w23, 1f\n    .inst 0xaa1603e2\n    .inst 0x2a1503e1\n    .inst 0xaa1403e0\n"
"    adrp x16, power_request_continue\n    ldr x16, [x16, #:lo12:power_request_continue]\n    br x16\n"
"1:\n    adrp x16, power_request_skip\n    ldr x16, [x16, #:lo12:power_request_skip]\n    br x16\n"
".globl power_queue_trampoline\n.type power_queue_trampoline, %function\npower_queue_trampoline:\n"
PROBE_SAVE_ARGS
"    mov x2, x30\n    bl capture_power_queue_enter\n"
PROBE_RESTORE_ARGS
PROBE_SAVE_ARGS
"    mov x2, x30\n    bl capture_sequence_queue_enter\n"
PROBE_RESTORE_ARGS
"    .inst 0xa9be7bfd\n    .inst 0x910003fd\n    .inst 0xa90153f3\n    .inst 0xaa0003f3\n"
"    adrp x16, power_queue_continue\n    ldr x16, [x16, #:lo12:power_queue_continue]\n    br x16\n"
);
extern void power_request_trampoline(void),power_queue_trampoline(void);
static int request_queue_probe_armed;
static void install_request_queue_probe(unsigned long base) {
    if(request_queue_probe_armed)return;
    request_queue_probe_armed=1;
    power_queue_continue=(void *)(base+0x24cba2cUL);
    arm_entry_probe(base+0x24cba1cUL,(const unsigned int[4]){0xa9be7bfd,0x910003fd,0xa90153f3,0xaa0003f3},
        (void *)power_queue_trampoline,power_queue_continue,"original shared request queue insertion 0x24cba1c");
}
static void enable_sequence_queue_observer(unsigned long base) {
    __atomic_store_n(&sequence_queue_observer_enabled,1,__ATOMIC_RELAXED);
    install_request_queue_probe(base);
}
static void *osd_submit_continue;
static unsigned long observed_mode_view_params[3];
static unsigned int observed_mode_model_values[3];
void capture_osd_submit_mode(unsigned long self,const unsigned char *message,unsigned long caller) {
    (void)self;
    static unsigned int prior=~0u,budget,guard;
    unsigned int expected=0;
    if(!__atomic_compare_exchange_n(&guard,&expected,1,0,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE))return;
    unsigned int mode=*(const unsigned int *)(appfw_base+0x7ee4750UL);
    if(mode!=prior){prior=mode;budget=4;}
    if(!budget){__atomic_store_n(&guard,0,__ATOMIC_RELEASE);return;}
    --budget;
    __atomic_store_n(&guard,0,__ATOMIC_RELEASE);
    unsigned long base=(unsigned long)real_draw_framebuffer-0x174dbcUL;
    unsigned long manager=*(unsigned long *)(base+0x2ebde0UL),fb=manager?*(unsigned long *)(manager+8):0;
    unsigned long on=fb?*(unsigned long *)(fb+0x68):0,off=fb?*(unsigned long *)(fb+0x70):0;
    unsigned int on_id=~0u,off_id=~0u;
    unsigned long on_phys=0,off_phys=0;
    if(fb && ((on==fb+0x20 && off==fb+0x40)||(on==fb+0x40 && off==fb+0x20))) {
        on_id=*(unsigned int *)(on+0x10);off_id=*(unsigned int *)(off+0x10);
        on_phys=*(unsigned long *)(on+0x18);off_phys=*(unsigned long *)(off+0x18);
    }
    char hex[97],text[400];
    for(unsigned int i=0;i<48;i++)snprintf(hex+2*i,3,"%02x",message[i]);
    snprintf(text,sizeof text,"tid=%ld mode=%u raw48=%s on_id=%#x off_id=%#x on_phys=%#lx off_phys=%#lx caller=%#lx metadata_observation_non_atomic=1",
        syscall(178),mode,hex,on_id,off_id,on_phys,off_phys,caller);
    record("OSD_SUBMIT_MODE ",text);
}
__asm__(
".text\n"
".globl osd_submit_trampoline\n"
".type osd_submit_trampoline, %function\n"
"osd_submit_trampoline:\n"
PROBE_SAVE_ARGS
"    mov x2, x30\n"
"    bl capture_osd_submit_mode\n"
PROBE_RESTORE_ARGS
"    .inst 0xa9bc7bfd\n"
"    .inst 0x910003fd\n"
"    .inst 0xa90153f3\n"
"    .inst 0xaa0003f4\n"
"    adrp x16, osd_submit_continue\n"
"    ldr x16, [x16, #:lo12:osd_submit_continue]\n"
"    br x16\n"
);
extern void osd_submit_trampoline(void);
static void *mode_icon_continue;
void capture_mode_icon_value(unsigned long a0,unsigned long a1,unsigned long a2,const unsigned int *model,unsigned long caller) {
    (void)a0;(void)a2;
    unsigned long relative=caller-appfw_base;
    if(relative==0x1d2c394UL || relative==0x1d2c3b4UL || relative==0x1d2c3d4UL) {
        unsigned int slot=(relative-0x1d2c394UL)/0x20;
        __atomic_store_n(&observed_mode_model_values[slot],model[0],__ATOMIC_RELAXED);
        __atomic_store_n(&observed_mode_view_params[slot],a1,__ATOMIC_RELEASE);
    }
    static unsigned int count,changes,prior_dial=~0u,prior_icon=~0u,prior_kind=~0u,guard;
    unsigned int n=__atomic_add_fetch(&count,1,__ATOMIC_RELAXED);
    unsigned int dial=*(const unsigned int *)(appfw_base+0x7ee4750UL),expected=0;
    int changed=0;
    if(__atomic_compare_exchange_n(&guard,&expected,1,0,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE)) {
        if(dial!=prior_dial || model[0]!=prior_icon || model[0x60/4]!=prior_kind) {
            prior_dial=dial;prior_icon=model[0];prior_kind=model[0x60/4];
            ++changes;changed=changes<=64 || !(changes&(changes-1));
        }
        __atomic_store_n(&guard,0,__ATOMIC_RELEASE);
    }
    if(n>8 && (n&(n-1)) && !changed)return;
    int saved_errno=*__errno_location();long stamp[2]={0,0};long clock_rc=syscall(113,1,stamp);
    char text[320];snprintf(text,sizeof text,"n=%u tid=%ld dial=%u icon_model0=%u icon_model60=%u model=%p param=%#lx caller_app=%#lx mono_rc=%ld mono=%ld.%09ld observation_only=1",
        n,syscall(178),dial,model[0],model[0x60/4],model,a1,relative,clock_rc,stamp[0],stamp[1]);
    record("MODE_ICON_VALUE ",text);
    *__errno_location()=saved_errno;
}
__asm__(
".text\n"
".globl mode_icon_trampoline\n"
".type mode_icon_trampoline, %function\n"
"mode_icon_trampoline:\n"
PROBE_SAVE_ARGS
"    mov x4, x30\n"
"    bl capture_mode_icon_value\n"
PROBE_RESTORE_ARGS
"    .inst 0xa9bc7bfd\n"
"    .inst 0x12800000\n"
"    .inst 0x910003fd\n"
"    .inst 0xa90153f3\n"
"    adrp x16, mode_icon_continue\n"
"    ldr x16, [x16, #:lo12:mode_icon_continue]\n"
"    br x16\n"
);
extern void mode_icon_trampoline(void);
static void *mode_icon_consumer_continue;
static void *volatile mode_icon_set_image_return,*volatile mode_icon_set_image_target;
void capture_mode_icon_consumer(const unsigned char *widget,unsigned long caller,unsigned long selected,unsigned long phase) {
    unsigned int resource=*(const unsigned int *)(widget+0x214);
    unsigned int matched=0;int family=0;
    for(unsigned int i=0;i<3;i++)
        if(__atomic_load_n(&observed_mode_view_params[i],__ATOMIC_ACQUIRE)==(unsigned long)(widget+0x1d8))matched|=1u<<i;
    const unsigned int *ids=(const unsigned int *)(appfw_base+0x41b23a0UL);
    if(resource!=~0u)for(unsigned int i=0;i<18;i++)if(resource==ids[i]){family=1;break;}
    if(!matched && !family)return;
    static unsigned int guard,prior=~0u,budget;
    unsigned int expected=0,dial=*(const unsigned int *)(appfw_base+0x7ee4750UL);
    if(!__atomic_compare_exchange_n(&guard,&expected,1,0,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE))return;
    if(prior!=dial){prior=dial;budget=32;}
    if(!budget){__atomic_store_n(&guard,0,__ATOMIC_RELEASE);return;}
    --budget;__atomic_store_n(&guard,0,__ATOMIC_RELEASE);
    int saved_errno=*__errno_location();long stamp[2]={0,0};long clock_rc=syscall(113,1,stamp);
    char models[64]="-";unsigned int used=0;
    if(matched) {
        models[0]=0;
        for(unsigned int i=0;i<3;i++)if(matched&(1u<<i)) {
            int written=snprintf(models+used,sizeof models-used,"%s%u:%u",used?";":"",i,
                __atomic_load_n(&observed_mode_model_values[i],__ATOMIC_ACQUIRE));
            if(written>0 && (unsigned int)written<sizeof models-used)used+=(unsigned int)written;
        }
    }
    char text[448];snprintf(text,sizeof text,"stage=%lu tid=%ld widget=%p param=%#lx tracked_mask=%#x last_model0=%s icon_family=%d dial=%u raw_resource=%#x selected_valid=%u selected_resource=%#lx byte204=%u caller=%#lx mono_rc=%ld mono=%ld.%09ld policy=first32_per_dial visibility_unproven=1 non_atomic_metadata=1 observation_only=1",
        phase,syscall(178),(const void *)widget,(unsigned long)(widget+0x1d8),matched,models,family,dial,resource,phase==1,selected,widget[0x204],caller,clock_rc,stamp[0],stamp[1]);
    record("MODE_ICON_CONSUMER ",text);
    *__errno_location()=saved_errno;
}
__asm__(".text\n"
".globl mode_icon_consumer_trampoline\n.type mode_icon_consumer_trampoline, %function\nmode_icon_consumer_trampoline:\n"
PROBE_SAVE_ARGS
"    mov x1, x30\n    mov x2, #0\n    mov x3, #0\n    bl capture_mode_icon_consumer\n"
PROBE_RESTORE_ARGS
"    .inst 0xa9b97bfd\n    .inst 0x910003fd\n    .inst 0x39481001\n    .inst 0xa90153f3\n"
"    adrp x16, mode_icon_consumer_continue\n    ldr x16, [x16, #:lo12:mode_icon_consumer_continue]\n    br x16\n"
".globl mode_icon_set_image_trampoline\n.type mode_icon_set_image_trampoline, %function\nmode_icon_set_image_trampoline:\n"
PROBE_SAVE_ARGS
"    mov w2, w0\n    mov x0, x19\n    ldr x1, [x29, #8]\n    mov x3, #1\n    bl capture_mode_icon_consumer\n"
PROBE_RESTORE_ARGS
"    .inst 0x2a0003e1\n    .inst 0xaa1403e0\n    .inst 0x12800fe2\n"
"    adrp x30, mode_icon_set_image_return\n    ldr x30, [x30, #:lo12:mode_icon_set_image_return]\n"
"    adrp x16, mode_icon_set_image_target\n    ldr x16, [x16, #:lo12:mode_icon_set_image_target]\n    br x16\n"
);
extern void mode_icon_consumer_trampoline(void),mode_icon_set_image_trampoline(void);
static void install_osd_submit_probe(void) {
    unsigned long base=(unsigned long)real_draw_framebuffer-0x174dbcUL;
    osd_submit_continue=(void *)(base+0xf7948UL);
    arm_entry_probe(base+0xf7938UL,(const unsigned int[4]){0xa9bc7bfd,0x910003fd,0xa90153f3,0xaa0003f4},
        (void *)osd_submit_trampoline,osd_submit_continue,"original OSD update message 0xf7938");
    mode_icon_continue=(void *)(appfw_base+0x23a7af4UL);
    arm_entry_probe(appfw_base+0x23a7ae4UL,(const unsigned int[4]){0xa9bc7bfd,0x12800000,0x910003fd,0xa90153f3},
        (void *)mode_icon_trampoline,mode_icon_continue,"original exposure mode icon translator 0x23a7ae4");
    mode_icon_consumer_continue=(void *)(appfw_base+0x17eb1b4UL);
    arm_entry_probe(appfw_base+0x17eb1a4UL,(const unsigned int[4]){0xa9b97bfd,0x910003fd,0x39481001,0xa90153f3},
        (void *)mode_icon_consumer_trampoline,mode_icon_consumer_continue,"original view_icon resource consumer 0x17eb1a4");
    mode_icon_set_image_return=(void *)(appfw_base+0x17eb5bcUL);
    mode_icon_set_image_target=(void *)(appfw_base+0x165f100UL);
    arm_entry_probe(appfw_base+0x17eb5acUL,(const unsigned int[4]){0x2a0003e1,0xaa1403e0,0x12800fe2,0x97f9ced2},
        (void *)mode_icon_set_image_trampoline,mode_icon_set_image_return,"original setImage arguments (BL and original LR replayed)");
}
/* Original normal POWER OFF chain, read-only.  Every site is an original appFw
   function entry whose first instructions are replayed by the trampoline.  A
   replaced BL is reissued through an absolute target, never replayed. */
static unsigned int poweroff_seen[16];
static void *poweroff_tail_target, *poweroff_cleanup_target;
void capture_poweroff_site(unsigned int tag, unsigned long a0, unsigned long a1,
                           unsigned long a2, unsigned long a3, unsigned long caller) {
    if (tag > 14 || __atomic_fetch_add(&poweroff_seen[tag], 1, __ATOMIC_RELAXED) >= 16) return;
    int saved_errno = *__errno_location();
    int fd = open("/proc/self/mem", 0);
    unsigned int peek[3] = {0, 0, 0};
    unsigned long vptr = 0, word1c = 0, f12f0 = 0, f12f4 = 0, flag = 0;
    long got = 0;
    if (fd >= 0) {
        switch (tag) {
        case 2: case 3: got = pread(fd, peek, sizeof peek, (long)a1); break;
        case 5: case 7:
            got = pread(fd, &vptr, 8, (long)a0);
            if (got == 8) {
                pread(fd, &word1c, 4, (long)(a0 + 0x1c));
                pread(fd, &f12f0, 4, (long)(a0 + 0x12f0));
                pread(fd, &f12f4, 4, (long)(a0 + 0x12f4));
            }
            break;
        case 8: got = pread(fd, &f12f0, 4, (long)(a0 + 0x12f0)); break;
        case 9: got = pread(fd, &f12f4, 4, (long)(a0 + 0x12f4)); break;
        case 10: got = pread(fd, &vptr, 8, (long)a0); break;
        case 11: got = pread(fd, &flag, 1, (long)(appfw_base + 0x8838af8UL)); break;
        default: break;
        }
        close(fd);
    }
    const char *prefix = "POWER_SITE";
    switch (tag) {
    case 1: prefix = "POWER_DISPATCH"; break;
    case 2: prefix = "POWER_HANDLER"; break;
    case 3: prefix = "POWER_OFF_FACTOR"; break;
    case 4: prefix = "POWER_OFF_REQUEST"; break;
    case 5: prefix = "POWER_OFF_SEQUENCE"; break;
    case 6: prefix = "POWER_OFF_SEQUENCE_REQUEST"; break;
    case 7: prefix = "SHUTDOWN_SEQUENCE"; break;
    case 8: prefix = "SHUTDOWN_SOUND_COMPLETE"; break;
    case 9: prefix = "SHUTDOWN_PANEL_COMPLETE"; break;
    case 10: prefix = "SHUTDOWN_TAIL"; break;
    case 11: prefix = "BACKUP_SYNC_PRODUCER"; break;
    case 13: prefix = "BACKUP_SYNC_ALL_RC"; break;
    case 14: prefix = "BACKUP_SYNC_SID_RC"; break;
    }
    char text[380];
    snprintf(text, sizeof text,
        "tag=%u tid=%ld a0=%#lx a1=%#lx a2=%#lx a3=%#lx caller_app=%#lx peek=%#x/%#x/%#x got=%ld vptr_app=%#lx word1c=%#lx field12f0=%#lx field12f4=%#lx flag=%#lx site_event=%#x request=%#x published=%#x rc=%d observation_only=1",
        tag, syscall(178), a0, a1, a2, a3, caller >= appfw_base ? caller - appfw_base : 0,
        peek[0], peek[1], peek[2], got,
        vptr >= appfw_base ? vptr - appfw_base : vptr, word1c, f12f0, f12f4, flag,
        tag == 1 ? (unsigned int)a2 : 0xffffffffU,
        tag == 4 ? 0xfaU : tag == 6 ? 0xfeU : 0U,
        tag == 10 ? 0x01000091U : 0U,
        tag == 13 || tag == 14 ? (int)a1 : -1);
    record(prefix, text);
    *__errno_location() = saved_errno;
}
#define POWEROFF_TRAMPOLINE(NAME, TAG, I1, I2, I3, I4, NEXT) \
".globl " NAME "\n.type " NAME ", %function\n" NAME ":\n" \
PROBE_SAVE_ARGS \
"    mov x5, x30\n" \
"    mov x4, x3\n    mov x3, x2\n    mov x2, x1\n    mov x1, x0\n    mov x0, #" TAG "\n" \
"    bl capture_poweroff_site\n" \
PROBE_RESTORE_ARGS \
"    .inst " I1 "\n    .inst " I2 "\n    .inst " I3 "\n    .inst " I4 "\n" \
"    adrp x16, " NEXT "\n    ldr x16, [x16, #:lo12:" NEXT "]\n    br x16\n"
__asm__(".text\n"
POWEROFF_TRAMPOLINE("poweroff_dispatch_trampoline", "1", "0xa9be7bfd", "0x910003fd", "0xa90153f3", "0xaa0003f3", "poweroff_dispatch_continue")
POWEROFF_TRAMPOLINE("poweroff_handler_trampoline", "2", "0xa9bb7bfd", "0x910003fd", "0xa90153f3", "0x9100e3b4", "poweroff_handler_continue")
POWEROFF_TRAMPOLINE("poweroff_factor_trampoline", "3", "0xa9b67bfd", "0x910003fd", "0xa90153f3", "0x910203b3", "poweroff_factor_continue")
POWEROFF_TRAMPOLINE("poweroff_request_fa_trampoline", "4", "0xa9bd7bfd", "0x910003fd", "0xa90153f3", "0xaa0003f3", "poweroff_request_fa_continue")
POWEROFF_TRAMPOLINE("poweroff_request_fe_trampoline", "6", "0xa9bd7bfd", "0x910003fd", "0xa90153f3", "0xaa0003f3", "poweroff_request_fe_continue")
POWEROFF_TRAMPOLINE("poweroff_off_run_trampoline", "5", "0xa9bb7bfd", "0x910003fd", "0xf8414001", "0xb9401c00", "poweroff_off_run_continue")
POWEROFF_TRAMPOLINE("poweroff_shutdown_run_trampoline", "7", "0xd11c03ff", "0xa9ba7bfd", "0x910003fd", "0xa90153f3", "poweroff_shutdown_run_continue")
POWEROFF_TRAMPOLINE("poweroff_sound_trampoline", "8", "0xa9bd7bfd", "0x910003fd", "0xa90153f3", "0xaa0003f4", "poweroff_sound_continue")
POWEROFF_TRAMPOLINE("poweroff_panel_trampoline", "9", "0xa9bd7bfd", "0x910003fd", "0xa90153f3", "0xaa0003f4", "poweroff_panel_continue")
POWEROFF_TRAMPOLINE("poweroff_backup_trampoline", "11", "0xa9bb7bfd", "0x910003fd", "0xa90153f3", "0xaa0003f3", "poweroff_backup_continue")
);
#define POWEROFF_RETURN_TRAMPOLINE(NAME, TAG) \
".globl " NAME "\n.type " NAME ", %function\n" NAME ":\n" \
PROBE_SAVE_ARGS \
"    mov x5, x30\n    mov w1, w0\n    mov x0, #" TAG "\n" \
"    bl capture_poweroff_site\n" \
PROBE_RESTORE_ARGS \
"    .inst 0xa8c17bfd\n" \
"    adrp x16, poweroff_cleanup_target\n    ldr x16, [x16, #:lo12:poweroff_cleanup_target]\n    br x16\n"
__asm__(".text\n"
POWEROFF_RETURN_TRAMPOLINE("poweroff_backup_all_trampoline", "13")
POWEROFF_RETURN_TRAMPOLINE("poweroff_backup_sid_trampoline", "14")
".globl poweroff_tail_trampoline\n.type poweroff_tail_trampoline, %function\npoweroff_tail_trampoline:\n"
PROBE_SAVE_ARGS
"    mov x5, x30\n    mov x0, #10\n    bl capture_poweroff_site\n"
PROBE_RESTORE_ARGS
"    mov x1, #0x1c\n"
"    adrp x16, poweroff_tail_target\n    ldr x16, [x16, #:lo12:poweroff_tail_target]\n    br x16\n"
);
extern void poweroff_dispatch_trampoline(void), poweroff_handler_trampoline(void);
extern void poweroff_factor_trampoline(void), poweroff_request_fa_trampoline(void);
extern void poweroff_request_fe_trampoline(void), poweroff_off_run_trampoline(void);
extern void poweroff_shutdown_run_trampoline(void), poweroff_sound_trampoline(void);
extern void poweroff_panel_trampoline(void), poweroff_backup_trampoline(void);
extern void poweroff_backup_all_trampoline(void), poweroff_backup_sid_trampoline(void);
extern void poweroff_tail_trampoline(void);
static void *poweroff_dispatch_continue, *poweroff_handler_continue, *poweroff_factor_continue;
static void *poweroff_request_fa_continue, *poweroff_request_fe_continue;
static void *poweroff_off_run_continue, *poweroff_shutdown_run_continue;
static void *poweroff_sound_continue, *poweroff_panel_continue, *poweroff_backup_continue;
static int poweroff_probe_armed;
/* One-word patch: the neighbours 0x24cb2dc and 0x35aa8dc are live functions, so
   the 16-byte entry stub used elsewhere would overwrite them. */
static int arm_branch_probe(unsigned long target, unsigned int expected, void *trampoline,
                            const char *label) {
    if (*(const unsigned int *)target != expected) {
        record("ENTRY_PROBE_MISMATCH ", label);
        return -EILSEQ;
    }
    long delta = (long)((unsigned long)trampoline - target);
    if ((delta & 3) || delta < -(1L << 27) || delta >= (1L << 27)) {
        record("ENTRY_PROBE_RANGE ", label);
        return -ERANGE;
    }
    unsigned long page = target & ~0xfffUL;
    if (mprotect((void *)page, 4096, 7) != 0) {
        record("ENTRY_PROBE_FAILED ", label);
        return -*__errno_location();
    }
    *(unsigned int *)target = 0x14000000U | (((unsigned int)(delta >> 2)) & 0x03ffffffU);
    clear_cache_range((void *)target, 4);
    int rc = 0;
    if (mprotect((void *)page, 4096, 5) != 0) rc = -*__errno_location();
    record("ENTRY_PROBE_ARMED ", label);
    return rc;
}
static void install_poweroff_observers(unsigned long base) {
    if (poweroff_probe_armed || !base) return;
    poweroff_probe_armed = 1;
    poweroff_tail_target = (void *)(base + 0x3599a00UL);
    poweroff_cleanup_target = (void *)(base + 0x368278cUL);
    poweroff_dispatch_continue = (void *)(base + 0x1ad5274UL);
    poweroff_handler_continue = (void *)(base + 0x1b05008UL);
    poweroff_factor_continue = (void *)(base + 0x2707b34UL);
    poweroff_request_fa_continue = (void *)(base + 0x24949bcUL);
    poweroff_request_fe_continue = (void *)(base + 0x2494b2cUL);
    poweroff_off_run_continue = (void *)(base + 0x3465988UL);
    poweroff_shutdown_run_continue = (void *)(base + 0x33daf48UL);
    poweroff_sound_continue = (void *)(base + 0x33dac9cUL);
    poweroff_panel_continue = (void *)(base + 0x33dacf0UL);
    poweroff_backup_continue = (void *)(base + 0x2f3ac6cUL);
    arm_entry_probe(base+0x1ad5264UL,(const unsigned int[4]){0xa9be7bfd,0x910003fd,0xa90153f3,0xaa0003f3},(void *)poweroff_dispatch_trampoline,poweroff_dispatch_continue,"original master dispatch 0x1ad5264");
    arm_entry_probe(base+0x1b04ff8UL,(const unsigned int[4]){0xa9bb7bfd,0x910003fd,0xa90153f3,0x9100e3b4},(void *)poweroff_handler_trampoline,poweroff_handler_continue,"original TACT_POWER_OFF handler 0x1b04ff8");
    arm_entry_probe(base+0x2707b24UL,(const unsigned int[4]){0xa9b67bfd,0x910003fd,0xa90153f3,0x910203b3},(void *)poweroff_factor_trampoline,poweroff_factor_continue,"original off factor 0x2707b24");
    arm_entry_probe(base+0x24949acUL,(const unsigned int[4]){0xa9bd7bfd,0x910003fd,0xa90153f3,0xaa0003f3},(void *)poweroff_request_fa_trampoline,poweroff_request_fa_continue,"original request 0xfa gate 0x24949ac");
    arm_entry_probe(base+0x2494b1cUL,(const unsigned int[4]){0xa9bd7bfd,0x910003fd,0xa90153f3,0xaa0003f3},(void *)poweroff_request_fe_trampoline,poweroff_request_fe_continue,"original request 0xfe gate 0x2494b1c");
    arm_entry_probe(base+0x3465978UL,(const unsigned int[4]){0xa9bb7bfd,0x910003fd,0xf8414001,0xb9401c00},(void *)poweroff_off_run_trampoline,poweroff_off_run_continue,"original sequence_set_off_factor run 0x3465978");
    arm_entry_probe(base+0x33daf38UL,(const unsigned int[4]){0xd11c03ff,0xa9ba7bfd,0x910003fd,0xa90153f3},(void *)poweroff_shutdown_run_trampoline,poweroff_shutdown_run_continue,"original sequence_power_off run 0x33daf38");
    arm_entry_probe(base+0x33dac8cUL,(const unsigned int[4]){0xa9bd7bfd,0x910003fd,0xa90153f3,0xaa0003f4},(void *)poweroff_sound_trampoline,poweroff_sound_continue,"original system_sound completion 0x33dac8c");
    arm_entry_probe(base+0x33dace0UL,(const unsigned int[4]){0xa9bd7bfd,0x910003fd,0xa90153f3,0xaa0003f4},(void *)poweroff_panel_trampoline,poweroff_panel_continue,"original panel_out completion 0x33dace0");
    arm_entry_probe(base+0x2f3ac5cUL,(const unsigned int[4]){0xa9bb7bfd,0x910003fd,0xa90153f3,0xaa0003f3},(void *)poweroff_backup_trampoline,poweroff_backup_continue,"original backup sync producer 0x2f3ac5c");
    arm_branch_probe(base+0x24cb2d4UL,0xd2800381U,(void *)poweroff_tail_trampoline,"original 0x01000091 publish 0x24cb2d4");
    arm_branch_probe(base+0x35aa8d4UL,0xa8c17bfdU,(void *)poweroff_backup_sid_trampoline,"original Backup_sync_subsystem return 0x35aa8d4");
    arm_branch_probe(base+0x35aa8ecUL,0xa8c17bfdU,(void *)poweroff_backup_all_trampoline,"original Backup_sync_all return 0x35aa8ec");
}
static void install_power_notice_probe(unsigned long base) {
    /* Keep the original entry's CBZ; these following four instructions are position independent. */
    power_notice_continue=(void *)(base+0x35a3a54UL);
    arm_entry_probe(base+0x35a3a44UL,(const unsigned int[4]){0xa9b97bfd,0x528028e1,0x72a01241,0x910003fd},
        (void *)power_notice_trampoline,power_notice_continue,"original UPM callback_off_cmd 0x35a3a44");
    power_model_continue=(void *)(base+0x1b23e68UL);
    arm_entry_probe(base+0x1b23e58UL,(const unsigned int[4]){0xa9b77bfd,0x910003fd,0xa90153f3,0xaa0003f4},
        (void *)power_model_trampoline,power_model_continue,"original power model handler 0x1b23e58");
    shutdown_enter_continue=(void *)(base+0x20a0bd4UL);
    arm_entry_probe(base+0x20a0bc4UL,(const unsigned int[4]){0xa9b97bfd,0x910003fd,0xa90153f3,0x910103b4},
        (void *)shutdown_enter_trampoline,shutdown_enter_continue,"original shutdown enter 0x20a0bc4");
    resume_on_continue=(void *)(base+0x20a074cUL);
    resume_cancel_continue=(void *)(base+0x20a07acUL);
    arm_entry_probe(base+0x20a073cUL,(const unsigned int[4]){0xa9bd7bfd,0x910003fd,0xa90153f3,0x9100a3b3},
        (void *)resume_on_trampoline,resume_on_continue,"original shutdown power-on route");
    arm_entry_probe(base+0x20a079cUL,(const unsigned int[4]){0xa9bd7bfd,0x910003fd,0xa90153f3,0x9100a3b3},
        (void *)resume_cancel_trampoline,resume_cancel_continue,"original shutdown cancel route");
    power_on_sequence_continue=(void *)(base+0x33dcf60UL);
    power_cancel_sequence_continue=(void *)(base+0x33dccc8UL);
    arm_entry_probe(base+0x33dcf50UL,(const unsigned int[4]){0xa9ba7bfd,0x910003fd,0xf90013f5,0xaa0003f5},
        (void *)power_on_sequence_trampoline,power_on_sequence_continue,"original sequence_power_on run");
    arm_entry_probe(base+0x33dccb8UL,(const unsigned int[4]){0xa9ba7bfd,0x910003fd,0xa90153f3,0xaa0003f4},
        (void *)power_cancel_sequence_trampoline,power_cancel_sequence_continue,"original sequence_power_off_cancel run");
    power_request_continue=(void *)(base+0x24d8738UL);
    power_request_skip=(void *)(base+0x24d8780UL);
    arm_entry_probe(base+0x24d8728UL,(const unsigned int[4]){0x340002d7,0xaa1603e2,0x2a1503e1,0xaa1403e0},
        (void *)power_request_trampoline,power_request_continue,"original request100 gate (both CBZ outcomes replayed)");
    install_request_queue_probe(base);
}

static void install_boot_entry_probes(unsigned long base) {
    observe_appfw_base = base;
    seq_run_continue = (void *)(base + 0x305e9b8UL + 16);
    log_varargs_continue = (void *)(base + 0x368059cUL + 16);
    log_valist_continue = (void *)(base + 0x36804c8UL + 16);
    /* The 4th destroyed instruction here is an adrp, so this probe needs the image base to replay it.
       It stays opt-in: "run entered" is already visible without patching anything, as the APPFW_LOG
       record whose caller is appFw+0x305e9e0 (the return address of run's first log call). */
    if (getenv("MENU_PROBE_SEQ_RUN"))
        arm_entry_probe(base + 0x305e9b8UL, (const unsigned int[4]){0xa9b77bfd, 0x910003fd, 0xa90153f3, 0xd000ddb4}, (void *)seq_run_probe_trampoline, seq_run_continue, "sequence_boot::run 0x305e9b8");
    arm_entry_probe(base + 0x368059cUL, (const unsigned int[4]){0xa9ad7bfd, 0x910003fd, 0xa90153f3, 0x13003c14}, (void *)log_varargs_probe_trampoline, log_varargs_continue, "appFw log 0x368059c");
    arm_entry_probe(base + 0x36804c8UL, (const unsigned int[4]){0xd10803ff, 0xa9be7bfd, 0x910003fd, 0xf9000bf3}, (void *)log_valist_probe_trampoline, log_valist_continue, "appFw log 0x36804c8");
    pool_worker_continue = (void *)(base + 0x34b8efcUL + 16);
    seq_finish_continue = (void *)(base + 0x31ac094UL + 16);
    arm_entry_probe(base + 0x34b8efcUL, (const unsigned int[4]){0xa9be7bfd, 0x910003fd, 0xa90153f3, 0xaa0003f3}, (void *)pool_worker_probe_trampoline, pool_worker_continue, "pool worker 0x34b8efc");
    arm_entry_probe(base + 0x31ac094UL, (const unsigned int[4]){0xa9be7bfd, 0x910003fd, 0xa90153f3, 0xaa0103f3}, (void *)seq_finish_probe_trampoline, seq_finish_continue, "sequence unregister 0x31ac094");
    bootseq_continue = (void *)(base + 0x272ef3cUL + 16);
    bootfactory_continue = (void *)(base + 0x2490020UL + 16);
    bootctor_continue = (void *)(base + 0x31c7c94UL + 16);
    arm_entry_probe(base + 0x272ef3cUL, (const unsigned int[4]){0xa9b17bfd, 0x910003fd, 0xa90153f3, 0x910343b3}, (void *)bootseq_probe_trampoline, bootseq_continue, "boot_start_seq body 0x272ef3c");
    arm_entry_probe(base + 0x2490020UL, (const unsigned int[4]){0xa9be7bfd, 0x910003fd, 0xf9000bf3, 0xaa0003f3}, (void *)bootfactory_probe_trampoline, bootfactory_continue, "0x2a factory 0x2490020");
    arm_entry_probe(base + 0x31c7c94UL, (const unsigned int[4]){0xd101c3ff, 0xa9017bfd, 0x910043fd, 0xa90253f3}, (void *)bootctor_probe_trampoline, bootctor_continue, "sequence_boot ctor 0x31c7c94");
    queue_loop_continue = (void *)(base + 0x3209d48UL + 16);
    install_dep_wait_probe(base);
    arm_entry_probe(base + 0x3209d48UL, (const unsigned int[4]){0xa9b87bfd, 0xd2888002, 0x910003fd, 0xa9046bf9}, (void *)queue_loop_probe_trampoline, queue_loop_continue, "group queue loop 0x3209d48");
    /* 0x305e9e8 is `ldr x0,[x19,#16]` right after run_i returns; replacing it with a call into the
       trampoline keeps the two original instructions and adds the observation. */
    obj_dispatch_continue = (void *)(base + 0x34caa48UL + 16);
    arm_entry_probe(base + 0x34caa48UL, (const unsigned int[4]){0xa9be7bfd, 0x910003fd, 0xa90153f3, 0xaa0003f3},
                    (void *)obj_dispatch_trampoline, obj_dispatch_continue, "run_i line1436 gate 0x34caa48");
    boot_fulfil_continue = (void *)(base + 0x305e9e8UL + 8);
    arm_entry_probe(base + 0x305e9e8UL, (const unsigned int[4]){0xf9400a60, 0x97f69ea5, 0xb9407661, 0xd000dda0},
                    (void *)boot_fulfil_trampoline, boot_fulfil_continue, "run_i returned 0x305e9e8");
    xfer_continue = (void *)(base + 0x3599b68UL + 16);
    arm_entry_probe(base + 0x3599b68UL, (const unsigned int[4]){0xa9bc7bfd, 0x910003fd, 0xa90153f3, 0xaa0103f3}, (void *)xfer_probe_trampoline, xfer_continue, "async request build 0x3599b68");
    factor_branch_continue = (void *)(base + 0x305b9a0UL + 16);
    arm_entry_probe(base + 0x305b9a0UL, (const unsigned int[4]){0x910003bf, 0xa94153f3, 0xa9425bf5, 0xa94363f7}, (void *)factor_branch_probe_trampoline, factor_branch_continue, "boot factor >3 epilogue 0x305b9a0");
    seq4bd_req_continue = (void *)(base + 0x25018d4UL + 16);
    arm_entry_probe(base + 0x25018d4UL, (const unsigned int[4]){0xa9ba7bfd, 0x910003fd, 0xa90153f3, 0xaa0003f4},
                    (void *)seq4bd_req_probe_trampoline, seq4bd_req_continue, "0x4bd create request 0x25018d4");
    seq4bd_make_continue = (void *)(base + 0x24cc968UL + 16);
    arm_entry_probe(base + 0x24cc968UL, (const unsigned int[4]){0xd10343ff, 0x528005e0, 0xa9037bfd, 0x9100c3fd},
                    (void *)seq4bd_make_probe_trampoline, seq4bd_make_continue, "model::create_sequence 0x24cc968");
    seq4bd_continue = (void *)(base + 0x272fe10UL + 0);
    arm_entry_probe(base + 0x272fe00UL, (const unsigned int[4]){0xaa1303e0, 0xd2800002, 0x52800021, 0xb900d3bf},
                    (void *)seq4bd_probe_trampoline, seq4bd_continue, "boot_start_seq 0x4bd create 0x272fe00");
    run_i_gate_continue = (void *)(base + 0x305bcacUL + 16);
    run_i_gate_long = (void *)(base + 0x305e8b4UL);
    if (getenv("MENU_RUN_I_GATE"))
        arm_entry_probe(base + 0x305bcacUL, (const unsigned int[4]){0x3947d260, 0x35000060, 0x3947d660, 0x35015fe0},
                    (void *)run_i_gate_probe_trampoline, run_i_gate_continue, "run_i EE-join gate 0x305bcac");
    post_ee_continue = (void *)(base + 0x305bbecUL + 16);
    arm_entry_probe(base + 0x305bbecUL, (const unsigned int[4]){0x910503b4, 0x9103c3b5, 0xaa1503e0, 0x910363b9}, (void *)post_ee_probe_trampoline, post_ee_continue, "run_i post-EE join 0x305bbec");
    null_obj_continue = (void *)(base + 0x34f0cc0UL + 16);
    date_add_continue = (void *)(base + 0x36ecce8UL + 16);
    arm_entry_probe(base + 0x36ecce8UL, (const unsigned int[4]){0xa9bc7bfd, 0x910003fd, 0xf9000bf3, 0xaa0203f3}, (void *)date_add_probe_trampoline, date_add_continue, "date_time_add_seconds 0x36ecce8");
    arm_entry_probe(base + 0x34f0cc0UL, (const unsigned int[4]){0xf9400001, 0xb9400422, 0x51000842, 0x7100045f}, (void *)null_obj_probe_trampoline, null_obj_continue, "NULL object deref site 0x34f0cc0");

}
static void install_manager_probe(unsigned long base) {
    unsigned long target = base + 0x1e770e4UL;
    manager_continue_address = (void *)(target + 16);
    unsigned long page = target & ~0xfffUL;
    if (mprotect((void *)page, 4096, 7) != 0) {
        record("MANAGER_PROBE_FAILED ", "code page not writable");
        return;
    }
    unsigned int *code = (unsigned int *)target;
    code[0] = 0x58000050;                       /* ldr x16, [pc, #8] */
    code[1] = 0xd61f0200;                       /* br  x16 */
    *(unsigned long *)(target + 8) = (unsigned long)manager_probe_trampoline;
    clear_cache_range((void *)target, 16);
    char text[160];
    snprintf(text, sizeof text, "patched 0x1e770e4 -> trampoline=%p continue=%p",
             (void *)manager_probe_trampoline, manager_continue_address);
    record("MANAGER_PROBE_ARMED ", text);
}
/* libc entry points this file uses that are not declared elsewhere (freestanding build). */
extern char *strchr(const char *, int);
extern int dup2(int, int);
extern int sscanf(const char *, const char *, ...);

/* Menu-open attempt: rep_menu_controller is constructed by the framework through its vtable
   (runtime VA base+0x5b0c558, typeinfo base+0x5b0c530); init is slot 4 = base+0x20633c8 and it opens
   one of the menu screens 0x2c8/0x2c9/0x2ca chosen by *(u32*)(base+0x7ed79a8). Nothing in the app
   instantiates it in QEMU, so find an existing instance by scanning writable memory for a pointer to
   that vtable and, if one exists, drive it ourselves. */
static unsigned long find_pointer_in_memory(unsigned long want) {
    int maps = open("/proc/self/maps", 0);
    if (maps < 0) return 0;
    char buffer[8192];
    unsigned long found = 0;
    unsigned long scanned = 0;
    int used = 0;
    for (;;) {
        int n = read(maps, buffer + used, sizeof buffer - 1 - used);
        if (n <= 0) break;
        used += n;
        buffer[used] = 0;
        char *line = buffer;
        char *next;
        while ((next = strchr(line, '\n'))) {
            *next = 0;
            unsigned long start = 0, end = 0;
            char perms[8] = {0};
            /* MEASURED BUG: scanning every writable mapping also matched the observer's own log text.
               The previous run reported instance=0x003d646e756f6640, whose bytes spell ASCII
               "@found=", then read a "vtable" out of string data and crashed. Controller objects are
               heap/anon mappings, so skip any file-backed mapping (the only thing with a '/'). */
            if (sscanf(line, "%lx-%lx %7s", &start, &end, perms) == 3 && perms[0] == 'r' && perms[1] == 'w'
                && !strchr(line, '/')) {
                /* No address window: the instance sat ~1.2 GB away from appFw, which an earlier
                   ±512 MB heuristic wrongly excluded. Bound the scan by total bytes instead. */
                if (scanned < 0x60000000UL && end > start && end - start <= 0x40000000UL) {
                    unsigned long cursor = (start + 7) & ~7UL;
                    while (cursor + 8 <= end && scanned < 0x60000000UL) {
                        unsigned long value = *(volatile unsigned long *)cursor;
                        scanned += 8;
                        if (value == want) { found = cursor; break; }
                        cursor += 8;
                    }
                }
            }
            if (found) break;
            line = next + 1;
        }
        if (found) break;
        used = 0;
    }
    close(maps);
    {
        char text[96];
        snprintf(text, sizeof text, "scanned=%lu MB found=%#lx", scanned >> 20, found);
        record("POINTER_SCAN ", text);
    }
    return found;
}
/* Narrower menu-open attempt: skip rep_menu_controller::init (it runs transactions and constructs
   locals, and aborted when driven out of band) and call its last step directly, open_screen(this,
   &id1, &id2, &id3), with the id the application's own selector already points at. */
static unsigned int menu_open_attempts;
static void try_menu_open_screen(unsigned long instance) {
    if (!appfw_base || menu_open_attempts || !instance) return;
    if (!getenv("MENU_OPEN_SCREEN")) return;
    menu_open_attempts = 1;
    unsigned int selector = *(volatile unsigned int *)(appfw_base + 0x7ed79a8UL);
    unsigned int ids[3];
    ids[0] = selector <= 2 ? 0x2c8u + selector : 0x4b7u;
    ids[1] = 0x4b7u;
    ids[2] = 0x4b7u;
    char text[200];
    snprintf(text, sizeof text, "instance=%#lx selector=%u -> opening id1=%#x id2=%#x id3=%#x",
             instance, selector, ids[0], ids[1], ids[2]);
    record("MENU_OPEN_CALL ", text);
    typedef void (*open_t)(void *, void *, void *, void *);
    open_t open_screen = (open_t)(appfw_base + 0x2063270UL);
    open_screen((void *)instance, &ids[0], &ids[1], &ids[2]);
    record("MENU_OPEN_RETURNED ", "rep_menu_controller::open_screen returned");
}
/* Natural construction path for the menu controller (grok/menu-trigger-grok): factory table entry 838
   (id 0x346) carries aux 0x1d159f0, which builds the controller for a screen id using the per-id
   workspace at 0x7603190 + id*0x5000. Building it ourselves avoids the framework-side dispatch that
   aborted. Fields are logged before any virtual call so a bad object is visible instead of fatal. */
/* The launcher redirects the application's stdout/stderr into /tmp/im.log, so assert() messages vanish
   when the guest aborts. With MENU_STDIO_KMSG=1 send both to /dev/kmsg instead: they then appear in the
   console capture, which is the only channel that survives an abort. */
static void redirect_stdio_to_kmsg(void) {
    int console = open("/dev/console", 1);
    if (console < 0) { record("STDIO_KMSG_FAILED ", "/dev/console not writable"); return; }
    dup2(console, 1);
    dup2(console, 2);
    record("STDIO_KMSG_ACTIVE ", "stdout/stderr now go to /dev/console");
}
/* Observation only: wrap slot 4 (init) of all five mode-controller vtables so we can see which modes the
   framework actually activates in QEMU. Forwarding is 1:1, so this changes no behaviour. */
static const unsigned long mode_vtables[5] = { 0x5b0c4f0UL, 0x5b0c558UL, 0x5b0c5c0UL, 0x5b0c628UL, 0x5b0c690UL };
static void *(*mode_slot4_original[5])(void *, void *);
static const char *mode_slot4_names[5] = { "boot", "menu", "playback", "shooting", "single_playback" };
static unsigned int mode_slot4_calls[5];
static void *observe_mode_slot4(unsigned int index, void *a0, void *a1) {
    ++mode_slot4_calls[index];
    char text[160];
    snprintf(text, sizeof text, "mode=%s call=%u this=%p id_ptr=%p id=%#x", mode_slot4_names[index],
             mode_slot4_calls[index], a0, a1, a1 ? *(const unsigned int *)a1 : 0);
    record("MODE_SLOT4 ", text);
    if (mode_slot4_original[index]) return mode_slot4_original[index](a0, a1);
    return 0;
}
#define MODE_TRAMPOLINE(N) \
    static void *observe_mode_slot4_##N(void *a0, void *a1) { return observe_mode_slot4(N, a0, a1); }
MODE_TRAMPOLINE(0) MODE_TRAMPOLINE(1) MODE_TRAMPOLINE(2) MODE_TRAMPOLINE(3) MODE_TRAMPOLINE(4)
static void *(*const mode_slot4_wrapper[5])(void *, void *) = {
    observe_mode_slot4_0, observe_mode_slot4_1, observe_mode_slot4_2, observe_mode_slot4_3, observe_mode_slot4_4,
};
static void install_mode_sentinels(unsigned long base) {
    unsigned int armed = 0;
    for (unsigned int i = 0; i < 5; ++i) {
        unsigned long *slot = (unsigned long *)(base + mode_vtables[i] + 4 * 8);
        unsigned long page = (unsigned long)slot & ~0xfffUL;
        if (mprotect((void *)page, 4096, 7) != 0) continue;
        if (!*slot) continue;
        mode_slot4_original[i] = (void *(*)(void *, void *))*slot;
        *slot = (unsigned long)mode_slot4_wrapper[i];
        ++armed;
    }
    char text[96];
    snprintf(text, sizeof text, "armed=%u of 5 mode-controller init slots", armed);
    record("MODE_SENTINELS ", text);
}
/* Retain explicit diagnostics for legacy switches whose missing arguments could corrupt live pools. */
static unsigned int controller2_attempts;
static void try_build_controller2(void) {
    if (!getenv("MENU_BUILD_CONTROLLER2") || controller2_attempts) return;
    controller2_attempts = 1;
    record("BUILD2_DISABLED ", "legacy ctor ABI and workspace index were wrong; use framework lifecycle");
}
static unsigned int controller_build_attempts;
static void try_build_controller(void) {
    if (!getenv("MENU_BUILD_CONTROLLER") || controller_build_attempts) return;
    controller_build_attempts = 1;
    record("MENU_BUILD_DISABLED ", "legacy aux ABI omitted required arguments; shared workspace is live");
}
/* Generic mode-controller activation. All five rep_* controllers share one vtable layout (stride 0x68,
   slot 4 = init): boot 0x5b0c4f0, menu 0x5b0c558, playback 0x5b0c5c0, shooting 0x5b0c628,
   single_playback 0x5b0c690 - so "the framework activates a mode" is exactly vtable[4](obj, &screen_id).
   MENU_ACTIVATE_MODE=<0..4|boot|menu|playback|shooting|single> drives the instance we find on the heap. */
/* MEASURED CORRECTION: the previous order was off by one. Read the length-prefixed Itanium name
   each vtable stores at +0x48 (vtable+72 -> name string):
     0x5b0c4f0 "19rep_menu_controller"
     0x5b0c558 "23rep_playback_controller"
     0x5b0c5c0 "23rep_shooting_controller"        <- the real shooting controller
     0x5b0c628 "30rep_single_playback_controller"
     0x5b0c690 "23s_025_008_43_controller"
   So a previous MENU_ACTIVATE_MODE=shooting drove 0x5b0c628, i.e. single_playback - which is why it
   could never produce a shooting screen. There is no "boot" controller in this set. */
static const char *mode_names[5] = { "menu", "playback", "shooting", "single_playback", "s02500843" };
static unsigned int mode_activate_attempts;
static void try_activate_mode(void) {
    if (!appfw_base || mode_activate_attempts) return;
    const char *spec = getenv("MENU_ACTIVATE_MODE");
    if (!spec || !*spec) return;
    mode_activate_attempts = 1;
    int index = -1;
    if (spec[0] >= '0' && spec[0] <= '9') index = spec[0] - '0';
    else for (int i = 0; i < 5; ++i) {
        const char *n = mode_names[i];
        int k = 0;
        while (n[k] && spec[k] == n[k]) ++k;
        if (!n[k]) { index = i; break; }
    }
    if (index < 0 || index > 4) { record("MODE_ACTIVATE ", "bad MENU_ACTIVATE_MODE value"); return; }
    char text[200];
    snprintf(text, sizeof text, "mode=%s vtable=appFw+%#lx scanning heap...", mode_names[index], mode_vtables[index]);
    record("MODE_ACTIVATE_START ", text);
    unsigned long instance = find_pointer_in_memory(appfw_base + mode_vtables[index]);
    if (!instance) { record("MODE_ACTIVATE_NO_INSTANCE ", "no instance of that controller on the heap"); return; }
    typedef void (*init_t)(void *, void *);
    init_t init = (init_t)(*(unsigned long *)(*(unsigned long *)instance + 4 * 8));
    unsigned int screen_id = 0x4b7;
    snprintf(text, sizeof text, "instance=%#lx slot4=%#lx calling init(&id=%#x)",
             instance, (unsigned long)init, screen_id);
    record("MODE_ACTIVATE_CALL ", text);
    init((void *)instance, &screen_id);
    record("MODE_ACTIVATE_RETURNED ", "controller init returned");
}
/* MEASURED: the full-heap scan in try_activate_mode never finishes (it walks up to 1.5 GB and the
   run ended right after MODE_ACTIVATE_START). The UI manager already holds controller pointers - the
   apply path prints boot_controller at +0x330 - so read the slots directly instead of scanning.
   Dereference is guarded by a snapshot of the process's writable mappings so a stale slot cannot
   take the run down with SIGSEGV. */
static int addr_in_writable_map(unsigned long addr) {
    int maps = open("/proc/self/maps", 0);
    if (maps < 0) return 0;
    static char buffer[8192];
    int used = 0, hit = 0;
    for (;;) {
        int n = read(maps, buffer + used, sizeof buffer - 1 - used);
        if (n <= 0) break;
        used += n;
        buffer[used] = 0;
        char *line = buffer, *next;
        while ((next = strchr(line, '\n'))) {
            *next = 0;
            unsigned long start = 0, end = 0;
            char perms[8] = {0};
            if (sscanf(line, "%lx-%lx %7s", &start, &end, perms) == 3 &&
                perms[0] == 'r' && perms[1] == 'w' && addr >= start && addr + 8 <= end) { hit = 1; break; }
            line = next + 1;
        }
        if (hit) break;
        used = 0;
    }
    return hit;
}
static void dump_manager_slots(void) {
    if (!getenv("MENU_MODE_SLOTS") || !captured_manager || !appfw_base) return;
    static unsigned int done;
    if (done) return;
    if ((unsigned int)syscall(178) != ui_thread_id) return;
    done = 1;
    unsigned long m = captured_manager;
    for (unsigned int off = 0x300; off <= 0x3f8; off += 8) {
        unsigned long p = *(unsigned long *)(m + off);
        if (!p || !addr_in_writable_map(p)) continue;
        unsigned long vt = *(unsigned long *)p;
        char text[160];
        snprintf(text, sizeof text, "off=%#x ptr=%#lx vtable_rel=%ld slot4_rel=%ld",
                 off, p, vt ? (long)(vt - appfw_base) : -1L,
                 vt && addr_in_writable_map(vt) ? -1L : (vt ? (long)(*(unsigned long *)(vt + 32) - appfw_base) : -1L));
        record("MODE_SLOT ", text);
    }
}
static unsigned int menu_init_attempts;
static void try_menu_init(void) {
    if (!appfw_base || menu_init_attempts) return;
    if (!getenv("MENU_MENU_INIT") && !getenv("MENU_OPEN_SCREEN")) return;
    if (getenv("MENU_BUILD_CONTROLLER2")) { record("MENU_INIT_SKIPPED ", "using the locally built controller instead"); return; }
    unsigned long vtable = appfw_base + 0x5b0c558UL;
    unsigned int *selector = (unsigned int *)(appfw_base + 0x7ed79a8UL);
    char text[200];
    snprintf(text, sizeof text, "selector_before=%u vtable=appFw+0x5b0c558 scanning...", *selector);
    record("MENU_INIT_START ", text);
    unsigned long instance = captured_menu_controller;
    if (!instance) {
        /* Only fall back to the (slow) scan when we were not able to grab the constructor's object -
           inside the init window the scan is too slow and destabilises the guest. */
        if (getenv("MENU_FORCE_IN_FACTORY")) {
            record("MENU_INIT_NO_CAPTURE ", "ctor probe has not seen the controller and scanning is unsafe here");
            return;
        }
        instance = find_pointer_in_memory(vtable);
    }
    if (!instance) { record("MENU_INIT_NO_INSTANCE ", "no writable pointer to the rep_menu_controller vtable"); return; }
    /* Only now is this attempt spent: a hook point that fired before the framework constructed the
       controller must leave the next hook point free to try again. */
    menu_init_attempts = 1;
    void *instance_manager = *(void **)((char *)instance + 0x180);
    snprintf(text, sizeof text, "instance=%#lx selector=%u vtable=%p manager_180=%p field_178=%#lx",
             instance, *selector, *(void **)instance, instance_manager,
             *(unsigned long *)((char *)instance + 0x178));
    record("MENU_INIT_INSTANCE ", text);
    if (!instance_manager) {
        /* grok: init() dereferences [this+0x180]; an instance without a manager cannot be driven. */
        record("MENU_INIT_UNUSABLE ", "instance+0x180 (manager) is null; skipping init");
        return;
    }
    if (getenv("MENU_OPEN_SCREEN")) {
        /* The caller asked for the narrower path; keep the selector untouched. */
        try_menu_open_screen(instance);
        return;
    }
    if (getenv("MENU_INIT_LOG_ONLY")) {
        record("MENU_INIT_LOG_ONLY ", "scan only; no virtual call");
        return;
    }
    if (getenv("MENU_INIT_SELECTOR")) {
        unsigned int value = (unsigned int)(getenv("MENU_INIT_SELECTOR")[0] - '0');
        unsigned int *mirror = (unsigned int *)(appfw_base + 0x83d9d00UL);   /* publishing function copies this back */
        *selector = value;
        *mirror = value;                                                      /* keep them consistent */
        snprintf(text, sizeof text, "selector and mirror set to %u", value);
        record("MENU_INIT_SELECTOR_SET ", text);
    }
    unsigned int screen_id = 0x4b7;                  /* any id outside the 0x2c8..0x2ca / 0x346 set */
    typedef void (*init_t)(void *, void *);
    init_t init = (init_t)(appfw_base + 0x20633c8UL);
    snprintf(text, sizeof text, "calling init(this=%#lx, id=%#x)", instance, screen_id);
    record("MENU_INIT_CALL ", text);
    init((void *)instance, &screen_id);
    record("MENU_INIT_RETURNED ", "rep_menu_controller::init returned");
}
/* The framework constructs the menu controller itself (an instance with vtable 0x5b0c558 exists on the
   heap), but scanning for it inside the init window is far too slow. Capture it at the constructor
   entry instead - the ctor is menu-specific (it hardcodes w1=0x346 at 0x1d1586c) and x0 is the object
   under construction, so a 16-byte entry stub gives us the pointer in microseconds. */
void capture_menu_controller(unsigned long candidate) {
    if (!captured_menu_controller) {
        captured_menu_controller = candidate;
        char text[144];
        snprintf(text, sizeof text, "object=%#lx (from the rep_menu_controller ctor at 0x1d15858)", candidate);
        record("MENU_CONTROLLER_SEEN ", text);
    }
}
__asm__(
".text\n"
".globl menu_ctor_trampoline\n"
".type menu_ctor_trampoline, %function\n"
"menu_ctor_trampoline:\n"
PROBE_SAVE_ARGS
"    bl capture_menu_controller\n"
PROBE_RESTORE_ARGS
"    sub sp, sp, #0x1c0\n"              /* 原函数前 4 条 */
"    stp x29, x30, [sp, #0x140]\n"
"    add x29, sp, #0x140\n"
"    stp x23, x24, [sp, #0x170]\n"
"    adrp x16, menu_ctor_continue\n"
"    ldr x16, [x16, #:lo12:menu_ctor_continue]\n"
"    br x16\n"
);
extern void menu_ctor_trampoline(void);
static void *menu_ctor_continue;
static void install_menu_ctor_probe(unsigned long base) {
    unsigned long target = base + 0x1d15858UL;
    menu_ctor_continue = (void *)(target + 16);
    unsigned long page = target & ~0xfffUL;
    if (mprotect((void *)page, 4096, 7) != 0) { record("MENU_CTOR_PROBE_FAILED ", "code page not writable"); return; }
    unsigned int *code = (unsigned int *)target;
    code[0] = 0x58000050;                       /* ldr x16, [pc, #8] */
    code[1] = 0xd61f0200;                       /* br  x16 */
    *(unsigned long *)(target + 8) = (unsigned long)menu_ctor_trampoline;
    clear_cache_range((void *)target, 16);
    record("MENU_CTOR_PROBE_ARMED ", "0x1d15858 patched");
}
/* Manager slot3 enqueues (owner, screen, previous, true, false); it does not render synchronously.
   MENU_OPEN_SET=owner,screen[,previous] defaults previous to owner. Mutation requires EXECUTE. */
static int parse_open_set(const char *spec, unsigned int ids[3]) {
    for (unsigned int slot = 0; slot < 3; ++slot) {
        unsigned int value = 0, digits = 0, radix = 10;
        if (spec[0] == '0' && (spec[1] == 'x' || spec[1] == 'X')) { radix = 16; spec += 2; }
        for (;;) {
            unsigned int digit;
            if (*spec >= '0' && *spec <= '9') digit = (unsigned int)(*spec - '0');
            else if (*spec >= 'a' && *spec <= 'f') digit = (unsigned int)(*spec - 'a' + 10);
            else if (*spec >= 'A' && *spec <= 'F') digit = (unsigned int)(*spec - 'A' + 10);
            else break;
            if (digit >= radix) return 0;
            value = value * radix + digit;
            if (value >= 0x4b7) return 0;
            ++spec; ++digits;
        }
        if (!digits) return 0;
        ids[slot] = value;
        if (!*spec) {
            if (slot == 0) return 0;
            if (slot == 1) ids[2] = ids[0];
            return 1;
        }
        if (*spec++ != ',') return 0;
    }
    return 0;
}
static unsigned int open_set_attempts;
/* Input injection. The 32-byte InfraInput event layout and the MENU key code come from the firmware's
   own conversion tables: +0 key code 0x1ab maps to UIBIZ 0x13, +8 status 1 with +0x14 repeat count 0
   selects MENU_ON 0x0201000f (table A:0x5bc2b60, MENU entry 0x5bc2bb0). The template must go through
   App::input_infra_callback (source 0x005503e0); send_event uses 0x00830128 and bypasses this
   conversion entirely, so it can never produce a key event. Opt-in: MENU_INJECT_KEY=press|pressrelease. */
static unsigned int inject_key_done;
static unsigned int card_error_rendered;
static unsigned int last_input_screen;
static unsigned long long live_key_last_seq;
static unsigned int live_key_code,live_key_status;
static volatile unsigned int live_key_pending;
static volatile unsigned int live_key_stop;
extern int strcmp(const char *, const char *);
extern size_t strlen(const char *);
extern int usleep(unsigned int);
static unsigned int sd_ack_worker_started,sd_ack_start_failures;
static void *sd_ack_retry_worker(void *unused) {
    (void)unused;
    for(;;) {
        file_media_flush_cancel_retry_fn();
        usleep(100000);
    }
    return 0;
}
static void start_sd_ack_retry_worker(void) {
    if(!file_media_flush_cancel_retry_fn || !sd_ack_create || !sd_ack_detach)return;
    unsigned int expected=0;
    if(!__atomic_compare_exchange_n(&sd_ack_worker_started,&expected,1,0,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE))return;
    pthread_t thread;int rc=sd_ack_create(&thread,0,sd_ack_retry_worker,0);
    if(rc) {
        __atomic_store_n(&sd_ack_worker_started,0,__ATOMIC_RELEASE);
        unsigned int n=__atomic_add_fetch(&sd_ack_start_failures,1,__ATOMIC_RELAXED);
        if(n<=8 || !(n&(n-1))) {
            char text[100];snprintf(text,sizeof text,"pid=%d rc=%d failures=%u",getpid(),rc,n);
            record("SD_ACK_RETRY_WORKER_FAILED ",text);
        }
    } else {
        char text[120];snprintf(text,sizeof text,"pid=%d thread=%#lx detach_rc=%d ack_only=1",getpid(),thread,sd_ack_detach(thread));
        record("SD_ACK_RETRY_WORKER ",text);
    }
}
static void *live_key_worker(void *unused) {
    (void)unused;
    const char *path=getenv("MENU_LIVE_KEY_FILE");
    if(!path || strcmp(path,"/tmp/menu-key.request"))return 0;
    while(!__atomic_load_n(&live_key_stop,__ATOMIC_ACQUIRE)) {
        int fd=open(path,0);char buffer[96];
        if(fd>=0) {
            long n=read(fd,buffer,sizeof buffer-1);close(fd);
            if(n>0) {
                unsigned int code=0,status=0;unsigned long long seq=0;buffer[n]=0;
                if(sscanf(buffer,"%x %x %llu",&code,&status,&seq)==3 && seq>live_key_last_seq &&
                   !__atomic_load_n(&live_key_pending,__ATOMIC_ACQUIRE) &&
                   status<=1 && (code==0x1ab||code==0x1ac||code==0x3||code==0x30||
                                 code==0x15||code==0x1af||code==0x1f8)) {
                    /* The verified MENU/confirm path runs on the UI thread after drawFramebuffer.
                       Only record the request here; the UI thread performs the callback. */
                    live_key_code=code;live_key_status=status;live_key_last_seq=seq;
                    __atomic_store_n(&live_key_pending,1,__ATOMIC_RELEASE);
                    char text[120];snprintf(text,sizeof text,"queued pid=%ld seq=%llu key=%#x status=%u",(long)getpid(),seq,code,status);
                    record("KEY_INJECT ",text);
                }
            }
        }
        usleep(20000);
    }
    return 0;
}
static void start_live_key_worker(void) {
    static unsigned int started;
    if(started || !getenv("MENU_LIVE_KEY_FILE"))return;
    int (*create)(pthread_t *,const void *,void *(*)(void *),void *)=real_dlsym((void *)-1,"pthread_create");
    if(!create)return;
    pthread_t thread;
    if(!create(&thread,0,live_key_worker,0))started=1;
}
static unsigned int auto_last_screen_gen, auto_steps;
static unsigned int create_screen_calls;
static void try_inject_key(void) {
    if (!appfw_base) return;
    const char *early_mode = getenv("MENU_INJECT_KEY");
    if (early_mode && !strcmp(early_mode, "auto-firstboot")) {
        /* Scripted first-setup walk: one CONFIRM per newly created screen, always on the
           original UI thread at frame return (the only channel measured to be consumed). */
        if (!__atomic_load_n(&create_screen_returned, __ATOMIC_ACQUIRE) ||
            __atomic_load_n(&create_screen_active, __ATOMIC_ACQUIRE)) return;
        if ((unsigned int)syscall(178) != ui_thread_id) return;
        unsigned int gen = __atomic_load_n(&create_screen_calls, __ATOMIC_ACQUIRE);
        if (gen < 2 || gen == auto_last_screen_gen || auto_steps >= 26) return;
        auto_last_screen_gen = gen; ++auto_steps;
        unsigned char ev[32];
        for (unsigned int i = 0; i < 32; ++i) ev[i] = 0;
        ev[0] = 0xac; ev[1] = 0x01; ev[8] = 1;
        typedef void (*callback_type)(int, const void *);
        callback_type cb = (callback_type)(appfw_base + 0x17988b4UL);
        /* dlg_rec203 (0x431) defaults to "set now"; step down once so the walk continues
           to the following setup page instead of re-entering the date screen. */
        if (__atomic_load_n(&last_input_screen, __ATOMIC_ACQUIRE) == 0x431) {
            unsigned char down[32];
            for (unsigned int i = 0; i < 32; ++i) down[i] = 0;
            down[0] = 0x30; down[8] = 1;
            cb(0, down);
            down[8] = 0;
            cb(0, down);
            record("KEY_INJECT ", "auto-firstboot DOWN sent on dlg_rec203");
        }
        char note[128];
        snprintf(note, sizeof note, "auto-firstboot step=%u gate_screen_calls=%u", auto_steps, gen);
        record("KEY_INJECT ", note);
        cb(0, ev);
        ev[8] = 0;
        cb(0, ev);
        snprintf(note, sizeof note, "auto-firstboot CONFIRM ON+OFF sent step=%u", auto_steps);
        record("KEY_INJECT ", note);
        return;
    }
    if (inject_key_done) return;
    if (!__atomic_load_n(&create_screen_returned, __ATOMIC_ACQUIRE) ||
        __atomic_load_n(&create_screen_active, __ATOMIC_ACQUIRE)) return;
    if ((unsigned int)syscall(178) != ui_thread_id) return;
    const char *mode = getenv("MENU_INJECT_KEY");
    if (!mode || !*mode) return;
    int language=strcmp(mode,"language-pressrelease")==0;
    int confirm=strcmp(mode,"confirm-pressrelease")==0 || language;
    if(language && __atomic_load_n(&last_input_screen,__ATOMIC_ACQUIRE)!=0x12d)return;
    if(confirm && !language && !__atomic_load_n(&card_error_rendered,__ATOMIC_ACQUIRE))return;
    inject_key_done = 1;
    if (strcmp(mode, "press") && strcmp(mode, "pressrelease") && !confirm) {
        record("KEY_INJECT ", "invalid mode; no event submitted");
        return;
    }
    unsigned char event[32];
    for (unsigned int i = 0; i < 32; ++i) event[i] = 0;
    event[0] = confirm?0xac:0xab; event[1] = 0x01; /* existing native input map: ENTER/MENU */
    event[8] = 1;                                   /* status ON */
    typedef void (*callback_type)(int, const void *);
    callback_type callback = (callback_type)(appfw_base + 0x17988b4UL);
    record("KEY_INJECT ", language?"submitting CONFIRM ON after original language screen frame":confirm?"submitting CONFIRM ON after original card-error render":"submitting MENU ON after frame return");
    callback(0, event);
    record("KEY_INJECT ", confirm?"CONFIRM ON sent through App::input_infra_callback":"MENU ON sent through App::input_infra_callback");
    if (strcmp(mode, "pressrelease") == 0 || confirm) {
        event[8] = 0;                               /* status OFF = release */
        callback(0, event);
        record("KEY_INJECT ", confirm?"CONFIRM OFF sent (release)":"MENU OFF sent (release)");
    }
}
static void try_open_set(void) {
    if (!appfw_base || open_set_attempts) return;
    if (!__atomic_load_n(&create_screen_returned, __ATOMIC_ACQUIRE) ||
        __atomic_load_n(&create_screen_active, __ATOMIC_ACQUIRE) ||
        (unsigned int)syscall(178) != ui_thread_id) return;
    if (!captured_manager) {
        if (getenv("MENU_OPEN_SET_LOG_ONLY")) { record("MENU_OPEN_SET_WAIT ", "manager not captured yet"); open_set_attempts = 0; }
        return;
    }
    const char *spec = getenv("MENU_OPEN_SET");
    if (!spec || !*spec) return;
    open_set_attempts = 1;
    void **vtable = *(void ***)captured_manager;
    char text[224];
    if ((unsigned long)vtable != appfw_base + 0x5b0c480UL ||
        (unsigned long)vtable[3] != appfw_base + 0x1e77dd8UL) {
        record("OPEN_SET_NO_VTABLE ", "manager vtable does not match verified ABI");
        return;
    }
    if (!getenv("MENU_OPEN_SET_EXECUTE") || getenv("MENU_OPEN_SET_LOG_ONLY")) {
        snprintf(text, sizeof text,
                 "manager=%#lx vtable=%p slots=%p %p %p %p (log only; no call)",
                 captured_manager, (void *)vtable, vtable[0], vtable[1], vtable[2], vtable[3]);
        record("MENU_OPEN_SET_LOG_ONLY ", text);
        open_set_attempts = 1;
        return;
    }
    unsigned int ids[3];
    if (!parse_open_set(spec, ids)) {
        record("OPEN_SET_BAD_IDS ", "expected owner,screen[,previous], all below 0x4b7");
        return;
    }
    snprintf(text, sizeof text, "manager=%#lx slot3=%p owner=%#x screen=%#x previous=%#x",
             captured_manager, vtable[3], ids[0], ids[1], ids[2]);
    record("OPEN_SET_CALL ", text);
    typedef void (*open_t)(void *, void *, void *, void *, int, int);
    open_t open_screen = (open_t)vtable[3];
    open_screen((void *)captured_manager, &ids[0], &ids[1], &ids[2], 1, 0);
    record("OPEN_SET_RETURNED ", "manager enqueue returned; no claim of display completion");
}
static int ctor_census_attempts_used_class;
/* Bounded sample of objects passing through the shared base ctor; overflow is explicitly logged.
   Classification is deferred until create_screen has returned on the original UI thread. */
static unsigned long captured_objects[16];
static unsigned int captured_object_count;
void capture_controller_object(unsigned long pointer) {
    if (pointer) {
        unsigned int index = __atomic_fetch_add(&captured_object_count, 1, __ATOMIC_RELAXED);
        if (index >= 16) {
            if (index == 16) record("CTOR_CAPTURE_LIMIT ", "first 16 objects only; later constructors still run");
            return;
        }
        __atomic_store_n(&captured_objects[index], pointer, __ATOMIC_RELEASE);
        char text[96];
        snprintf(text, sizeof text, "obj[%u]=%#lx", index, pointer);
        record("CTOR_OBJECT ", text);
    }
}
__asm__(
".text\n"
".globl base_ctor_trampoline\n"
".type base_ctor_trampoline, %function\n"
"base_ctor_trampoline:\n"
PROBE_SAVE_ARGS
"    bl capture_controller_object\n"
PROBE_RESTORE_ARGS
"    stp x29, x30, [sp, #-0x50]!\n"
"    mov x29, sp\n"
"    stp x19, x20, [sp, #0x10]\n"
"    mov x19, x0\n"
"    adrp x16, base_ctor_continue\n"
"    ldr x16, [x16, #:lo12:base_ctor_continue]\n"
"    br x16\n"
);
extern void base_ctor_trampoline(void);
static void *base_ctor_continue;
static void install_base_ctor_probe(unsigned long base) {
    unsigned long target = base + 0x1ac61f8UL;
    base_ctor_continue = (void *)(target + 16);
    unsigned long page = target & ~0xfffUL;
    if (mprotect((void *)page, 4096, 7) != 0) { record("CTOR_PROBE_FAILED ", "page not writable"); return; }
    unsigned int *code = (unsigned int *)target;
    code[0] = 0x58000050;
    code[1] = 0xd61f0200;
    *(unsigned long *)(target + 8) = (unsigned long)base_ctor_trampoline;
    clear_cache_range((void *)target, 16);
    record("CTOR_PROBE_ARMED ", "0x1ac61f8 patched");
}
static unsigned int ctor_census_processed;
static void ctor_census_and_activate(void) {
    if (!appfw_base || !__atomic_load_n(&create_screen_returned, __ATOMIC_ACQUIRE) ||
        __atomic_load_n(&create_screen_active, __ATOMIC_ACQUIRE) ||
        (unsigned int)syscall(178) != ui_thread_id) return;
    unsigned int count = __atomic_load_n(&captured_object_count, __ATOMIC_ACQUIRE);
    if (count > 16) count = 16;
    const char *want = getenv("MENU_ACTIVATE_CAPTURED");
    for (unsigned int i = ctor_census_processed; i < count; ++i) {
        unsigned long object = __atomic_load_n(&captured_objects[i], __ATOMIC_ACQUIRE);
        if (!object) break;
        ctor_census_processed = i + 1;
        unsigned long vptr = *(unsigned long *)object;
        const char *klass = vptr == appfw_base + 0x5b0e298UL ? "scr0039_boot" : "unknown";
        for (unsigned int k = 0; k < 5; ++k)
            if (vptr == appfw_base + mode_vtables[k]) klass = mode_names[k];
        char text[176];
        snprintf(text, sizeof text, "obj=%#lx vptr=appFw+%#lx class=%s manager_180=%p",
                 object, vptr ? vptr - appfw_base : 0, klass, *(void **)((char *)object + 0x180));
        record("CTOR_CENSUS ", text);
        if (want && klass[0] != 'u' && vptr != appfw_base + 0x5b0e298UL && !ctor_census_attempts_used_class) {
            int match = 1;
            for (int k = 0; want[k] || klass[k]; ++k)
                if (want[k] != klass[k]) { match = 0; break; }
            if (match) {
                void *manager = *(void **)((char *)object + 0x180);
                if (!manager) { record("CTOR_ACTIVATE_SKIPPED ", "manager field is null"); continue; }
                ctor_census_attempts_used_class = 1;
                unsigned long init = *(unsigned long *)(vptr + 4 * 8);
                unsigned int screen_id = 0x4b7;
                snprintf(text, sizeof text, "activating class=%s obj=%#lx init=%#lx", klass, object, init);
                record("CTOR_ACTIVATE_CALL ", text);
                typedef void (*init_t)(void *, void *);
                ((init_t)init)((void *)object, &screen_id);
                record("CTOR_ACTIVATE_RETURNED ", "controller init returned");
            }
        }
    }
}
static int ux_render_attempts;
static void ux_render_poke(const char *why) {
    if (!real_dlsym) return;
    static void *(*get_wgtsys)(void);
    static int (*notify_draw)(void *);
    if (!get_wgtsys) get_wgtsys = real_dlsym((void *)-1, "_ZN2ux6wgtsys12WidgetSystem15sys_getInstanceEv");
    if (!notify_draw) notify_draw = real_dlsym((void *)-1, "_ZN2ux6wgtsys12WidgetSystem10notifyDrawEv");
    if (!get_wgtsys || !notify_draw) {
        record("UX_RENDER_POKE ", "WidgetSystem entry points not found");
        return;
    }
    void *widget_system = get_wgtsys();
    if (!widget_system) { record("UX_RENDER_POKE ", "WidgetSystem instance is NULL"); return; }
    unsigned int attempt = ++ux_render_attempts;
    int draw_result = notify_draw(widget_system);
    char text[192];
    snprintf(text, sizeof text, "attempt=%u why=%s wgtsys=%p notifyDraw=%d", attempt, why, widget_system, draw_result);
    record("UX_RENDER_POKE ", text);
}
/* Screen factory capture. The dispatcher 0x1e4bacc calls factory(id[w0], ctx[x1], mgr+0x40|[mgr+0x38][x2],
   id[w3], idx[w4], param[w5]) - so w4 tells one shared wrapper which table entry it stands for, and the
   originals can be re-read from the saved copy. Writing the table (VA 0x51f7810, .data.rel.ro) only fills
   in the mgr/param context the application itself uses, which is exactly what a forced call would need. */
#define FACTORY_TABLE_ENTRIES 864
static unsigned long *factory_table_address;
static void *(*factory_original[FACTORY_TABLE_ENTRIES])(void *, void *, void *, void *, void *, void *);
static unsigned int factory_capture_count;
static void *captured_mgr_arg;
static unsigned int forced_dispatch_done;

/* Force the application to build another screen set. mgr = the x2 the application itself passed minus
   0x40 (dispatch() derives x2 from mgr), so once we have seen one factory call we hold every input the
   dispatcher needs. Indices come from MENU_FORCE_SET as a comma-separated list. */
static void force_screen_set(const char *why) {
    const char *spec = getenv("MENU_FORCE_SET");
    if (!spec || !*spec) return;
    {
        char diag[176];
        snprintf(diag, sizeof diag, "why=%s done=%u mgr=%#lx base=%#lx spec=%s",
                 why, forced_dispatch_done, captured_manager, appfw_base, spec);
        record("FORCE_SET_ENTER ", diag);
    }
    if (forced_dispatch_done || !captured_manager || !appfw_base) return;
    forced_dispatch_done = 1;
    typedef void *(*dispatch_t)(void *, int, int);
    dispatch_t dispatch = (dispatch_t)(appfw_base + 0x1e4baccUL);
    unsigned int current = 0;
    const char *cursor = spec;
    for (;;) {
        if (*cursor >= '0' && *cursor <= '9') {
            current = current * 10 + (unsigned int)(*cursor - '0');
        } else {
            if (current) {
                /* Log before the call so a crash inside the dispatcher still leaves a trace in /dev/kmsg. */
                char begin[160];
                snprintf(begin, sizeof begin, "begin why=%s idx=%u mgr=%p (mgr_arg=%p)",
                         why, current, (void *)captured_manager, (void *)captured_mgr_arg);
                record("FORCE_SET_BEGIN ", begin);
                void *set = dispatch((void *)captured_manager, (int)current, 0);
                char text[160];
                snprintf(text, sizeof text, "why=%s idx=%u returned=%p", why, current, set);
                record("FORCE_SET ", text);
                if (set && getenv("MENU_FORCE_OPEN_AFTER")) {
                    /* Second half of the same in-init window: hand the freshly built controller to
                       open_screen so it actually pushes its screen, exactly as init's tail does. */
                    unsigned int selector = *(volatile unsigned int *)(appfw_base + 0x7ed79a8UL);
                    unsigned int ids[3];
                    ids[0] = selector <= 2 ? 0x2c8u + selector : 0x4b7u;
                    ids[1] = 0x4b7u;
                    ids[2] = 0x4b7u;
                    void *manager_field = *(void **)((char *)set + 0x180);
                    unsigned long field_178 = *(unsigned long *)((char *)set + 0x178);
                    char open_text[240];
                    snprintf(open_text, sizeof open_text,
                             "controller=%p vtable=%p manager_180=%p field_178=%#lx selector=%u id1=%#x",
                             set, *(void **)set, manager_field, field_178, selector, ids[0]);
                    record("FORCE_OPEN_FIELDS ", open_text);
                    if (!manager_field) {
                        record("FORCE_OPEN_SKIPPED ", "object+0x180 (manager) is null; open_screen would dereference it");
                        return;
                    }
                    record("FORCE_OPEN_BEGIN ", "manager field is non-null; calling open_screen");
                    typedef void (*open_t)(void *, void *, void *, void *);
                    open_t open_screen = (open_t)(appfw_base + 0x2063270UL);
                    open_screen(set, &ids[0], &ids[1], &ids[2]);
                    record("FORCE_OPEN_RETURNED ", "open_screen returned inside init");
                }
            } else {
                record("FORCE_SET ", "ignored an empty index in MENU_FORCE_SET");
            }
            current = 0;
            if (*cursor == 0) break;
        }
        ++cursor;
    }
}
static void *observe_factory_entry(void *a0, void *a1, void *a2, void *a3, void *a4, void *a5) {
    unsigned long index = (unsigned long)a4;
    if (!captured_mgr_arg) captured_mgr_arg = a2;
    if (factory_capture_count < 60 && index < FACTORY_TABLE_ENTRIES) {
        ++factory_capture_count;
        char text[224];
        snprintf(text, sizeof text,
                 "idx=%lu id=%#lx (w0=%#lx w3=%#lx) ctx=%p mgr_arg=%p param=%#lx vtable_hint=0x1e4bacc",
                 index, (unsigned long)a3, (unsigned long)a0, (unsigned long)a3, a1, a2, (unsigned long)a5);
        record("FACTORY_CALL ", text);
    }
    void *result = 0;
    if (index < FACTORY_TABLE_ENTRIES && factory_original[index])
        result = factory_original[index](a0, a1, a2, a3, a4, a5);
    /* Optional in-init trigger: the manager is only usable while Application_System_Init runs, so with
       MENU_FORCE_IN_FACTORY=1 fire here (the manager is mid-use but valid) instead of in the message loop. */
    if (getenv("MENU_FORCE_IN_FACTORY")) force_screen_set("in_factory_during_init");
    /* Same in-init window: init() wraps its body in transactions, so driving it from the message loop
       aborted; calling it while Application_System_Init runs is the supported context. */
    if (getenv("MENU_FORCE_IN_FACTORY") && getenv("MENU_MENU_INIT")) try_menu_init();
    /* (open-set is driven from the init window only: the manager is invalid afterwards) */
    if (getenv("MENU_OPEN_SET")) try_open_set();
    if (getenv("MENU_FORCE_IN_FACTORY") && getenv("MENU_ACTIVATE_MODE")) try_activate_mode();
    if (getenv("MENU_FORCE_IN_FACTORY")) try_build_controller2();
    if (getenv("MENU_FORCE_IN_FACTORY") && getenv("MENU_MENU_INIT")) try_menu_init();
    return result;
}
static void install_factory_capture(unsigned long base) {
    factory_table_address = (unsigned long *)(base + 0x51f7810UL);
    unsigned long page = (unsigned long)factory_table_address & ~0xfffUL;
    if (mprotect((void *)page, 0x200000, 7) != 0) {
        record("FACTORY_HOOK_FAILED ", "factory table page is not writable");
        return;
    }
    unsigned int patched = 0;
    for (unsigned int i = 0; i < FACTORY_TABLE_ENTRIES; ++i) {
        unsigned long *slot = factory_table_address + (unsigned long)i * 12;   /* 96 bytes = 12 words */
        if (!*slot) continue;
        factory_original[i] = (void *(*)(void *, void *, void *, void *, void *, void *))*slot;
        *slot = (unsigned long)observe_factory_entry;
        ++patched;
    }
    char text[128];
    snprintf(text, sizeof text, "patched=%u table=appFw+%#lx", patched, 0x51f7810UL);
    record("FACTORY_HOOK_ARMED ", text);
}
/* Read-only: the factory looks its builder up in a .bss registry at VA 0x7603168 keyed by screen id
   (adrp x6,#0x7603000; add x6,x6,#0x168; ldr x19,[x6,w0,sxtw#3]). Enumerating the non-null entries
   tells us exactly which screen sets the application has registered - a much shorter candidate list for
   the menu than the 864-entry factory table. */
static void dump_screen_registry(void) {
    if (!appfw_base) return;
    const unsigned long *registry = (const unsigned long *)(appfw_base + 0x7603168UL);
    char line[180];
    unsigned int written = 0, count = 0;
    line[0] = 0;
    for (unsigned int i = 0; i < 4096; ++i) {
        if (!registry[i]) continue;
        ++count;
        char piece[24];
        int n = snprintf(piece, sizeof piece, "%s%u:appFw+%#lx", written ? " " : "", i,
                         (unsigned long)registry[i] - appfw_base);
        if (n <= 0) break;
        for (int k = 0; piece[k] && written < sizeof line - 32; ++k) line[written++] = piece[k];
        if (written > sizeof line - 40) {
            line[written] = 0;
            record("SCREEN_REGISTRY ", line);
            written = 0; line[0] = 0;
        }
    }
    if (written) { line[written] = 0; record("SCREEN_REGISTRY ", line); }
    char text[96];
    snprintf(text, sizeof text, "non_null=%u of 4096", count);
    record("SCREEN_REGISTRY_TOTAL ", text);
}
static unsigned long captured_dialog_presenter;
static unsigned int captured_dialog_call,dialog_value_count,last_dialog_value=0xffffffffU;
static void capture_dialog_presenter(int fd,unsigned long caller_fp,unsigned int call) {
    unsigned long p=0,vptr=0,getter=0,table=0,method=0;unsigned int screen=0;
    unsigned short index=0xffff;unsigned int index_known=0;
    if(caller_fp>0x7fffffffffffffdfUL || pread(fd,&p,8,(long)(caller_fp+0x10))!=8 ||
       !p || p>0x7fffffffffffd51fUL || pread(fd,&vptr,8,(long)p)!=8 ||
       vptr!=appfw_base+0x59590b8UL || pread(fd,&screen,4,(long)(p+0x30))!=4 || screen!=0x322 ||
       pread(fd,&getter,8,(long)(p+0x2ac8))!=8 || !getter || getter>0x7ffffffffffffff7UL ||
       pread(fd,&table,8,(long)getter)!=8 || !table || table>0x7ffffffffffffff7UL ||
       pread(fd,&method,8,(long)table)!=8)return;
    if(table==appfw_base+0x59128c0UL && method==appfw_base+0x1882dc8UL &&
       getter<=0x7fffffffffffffedUL && pread(fd,&index,2,(long)(getter+0x10))==2)index_known=1;
    captured_dialog_presenter=p;captured_dialog_call=call;dialog_value_count=0;last_dialog_value=0xffffffffU;
    char text[300];snprintf(text,sizeof text,"call=%u screen=%#x presenter=%#lx getter=%#lx getter_vtable=%#lx method=%#lx method_appFw_offset=%#lx index_known=%u module_index=%#x",
                           call,screen,p,getter,table,method,method>=appfw_base?method-appfw_base:0,index_known,index);
    record("RESOURCE_DIALOG_GETTER_CAPTURED ",text);
}
static void capture_dialog_resource(void) {
    if(!captured_dialog_presenter || dialog_value_count>=16)return;
    int saved_errno=*__errno_location();int fd=open("/proc/self/mem",0);
    unsigned long p=captured_dialog_presenter,vptr=0,array=0,param=0;unsigned int screen=0,kind=0,value=0;
    if(fd>=0 && pread(fd,&vptr,8,(long)p)==8 && vptr==appfw_base+0x59590b8UL &&
       pread(fd,&screen,4,(long)(p+0x30))==4 && screen==0x322 &&
       pread(fd,&array,8,(long)(p+0x28))==8 && array && array<=0x7fffffffffffffbfUL &&
       pread(fd,&kind,4,(long)(array+0x30))==4 && kind==2 &&
       pread(fd,&param,8,(long)(array+0x38))==8 && param && param<=0x7fffffffffffffcbUL &&
       pread(fd,&value,4,(long)(param+0x30))==4 && value!=last_dialog_value) {
        last_dialog_value=value;dialog_value_count++;
        if(value==0x0200a73bU)__atomic_store_n(&card_error_rendered,1,__ATOMIC_RELEASE);
        char text[260];snprintf(text,sizeof text,"call=%u sample=%u tid=%ld screen=%#x presenter=%#lx text_param=%#lx text_resource=%#x source=original-view-string-param",
                               captured_dialog_call,dialog_value_count,syscall(178),screen,p,param,value);
        record("RESOURCE_DIALOG_VALUE ",text);
    }
    if(fd>=0)close(fd);
    *__errno_location()=saved_errno;
}
static void capture_dialog_frames(unsigned long first,unsigned int call) {
    int saved_errno=*__errno_location();
    int fd=open("/proc/self/mem",0);
    unsigned long fp=first;
    unsigned int count=0;
    for(unsigned int depth=0;fd>=0 && depth<16;depth++) {
        unsigned long words[2];
        if(fp<first || fp-first>0x40000UL || fp%16 ||
           fp>0x7fffffffffffffefUL || pread(fd,words,sizeof words,(long)fp)!=(long)sizeof words)break;
        char text[240];
        unsigned long lr=words[1];
        snprintf(text,sizeof text,"call=%u tid=%ld depth=%u fp=%#lx lr=%#lx appFw_offset=%#lx in_appFw=%u",
                 call,syscall(178),depth,fp,lr,lr>=appfw_base?lr-appfw_base:0,
                 appfw_base && lr>=appfw_base && lr-appfw_base<0x6000000UL);
        record("CREATE_SCREEN_DIALOG_FRAME ",text);count++;
        if(lr==appfw_base+0x1e795ecUL) {
            unsigned long event=0;unsigned int group=0,screen=0,extra=0;
            /* 1e78870 saves caller x21 at fp+20; 1e78dbc keeps its input event in x21. */
            if(pread(fd,&event,8,(long)(fp+0x20))==8 && event>=4096 && event<0x8000000000UL &&
               pread(fd,&group,4,(long)(words[0]+0xa4))==4 &&
               pread(fd,&screen,4,(long)(words[0]+0xa8))==4 &&
               pread(fd,&extra,4,(long)(words[0]+0xc8))==4 && screen==0x30c) {
                snprintf(text,sizeof text,"call=%u event=%#lx queue_group=%#x target=%#x extra=%#x",call,event,group,screen,extra);
                record("CREATE_SCREEN_SYSTEM_CAUSE ",text);
                unsigned char data[0x178];
                if(pread(fd,data,sizeof data,(long)event)==sizeof data)for(unsigned int offset=0;offset<sizeof data;offset+=64) {
                    unsigned int n=sizeof data-offset;if(n>64)n=64;char raw[129];
                    for(unsigned int j=0;j<n;j++)snprintf(raw+2*j,3,"%02x",data[offset+j]);
                    snprintf(text,sizeof text,"call=%u offset=%u raw=%s",call,offset,raw);
                    record("CREATE_SCREEN_SYSTEM_EVENT ",text);
                }
            }
        }
        if(depth==0 && lr==appfw_base+0x1d56688UL && words[0]>fp &&
           words[0]-first<=0x40000UL && !(words[0]&15))
            capture_dialog_presenter(fd,words[0],call);
        if(words[0]<=fp)break;
        fp=words[0];
    }
    if(fd>=0)close(fd);
    if(!count)record("CREATE_SCREEN_DIALOG_TRACE_UNAVAILABLE ","no-readable-bounded-frame");
    *__errno_location()=saved_errno;
}
static void *observe_create_screen(void *a0, void *a1, void *a2, void *a3, void *a4, void *a5, void *a6, void *a7) {
    __atomic_add_fetch(&create_screen_active, 1, __ATOMIC_RELEASE);
    unsigned int id = (unsigned int)(unsigned long)a1;
    unsigned long count = (unsigned long)a3;
    unsigned int orientation = (unsigned int)(unsigned long)a4;
    /* ds_create_screen_param is 52 (0x34) bytes per entry; +0 is the screen kind, which is also the
       index into the ctor tables at VA 0x51b82a0 / 0x51b8790. Log the first kinds so we can tell the
       menu screen apart from whatever this boot actually creates. */
    char kinds[200];
    unsigned int written = 0;
    kinds[0] = 0;
    if (a2 && count && count <= 64) {
        const unsigned char *params = a2;
        for (unsigned long i = 0; i < count && i < 20 && written < sizeof kinds - 12; ++i) {
            unsigned int kind = *(const unsigned int *)(params + i * 52);
            char piece[16];
            int n = snprintf(piece, sizeof piece, "%s%u", i ? "," : "", kind);
            if (n <= 0) break;
            for (int k = 0; piece[k] && written < sizeof kinds - 1; ++k) kinds[written++] = piece[k];
            kinds[written] = 0;
        }
    }
    char text[320];
    snprintf(text, sizeof text, "call=%u id=%#x count=%lu orientation=%u this=%p kinds=[%s]",
             ++create_screen_calls, id, count, orientation, a0, kinds);
    record("CREATE_SCREEN_ARGS ", text);
    static unsigned int system_error_traces;
    if((id==0x322 || (id==0x30c && system_error_traces++<3)) && getenv("MENU_DMM_UNIT_CONFIG"))
        capture_dialog_frames((unsigned long)__builtin_frame_address(0),create_screen_calls);
    if (create_screen_calls == 1) {
        dump_factory_table();
        /* The view owns an arena base/capacity/used tuple here, not display handles. */
        const unsigned char *self = a0;
        char info[200];
        unsigned long arena = self ? *(const unsigned long *)(self + 0x3e98) : 0;
        unsigned int capacity = self ? *(const unsigned int *)(self + 0x3ea0) : 0;
        unsigned int used = self ? *(const unsigned int *)(self + 0x3ea4) : 0;
        unsigned long screens = self ? *(const unsigned long *)(self + 0x3e90) : 0;
        unsigned long first = self ? *(const unsigned long *)(self + 0x3ec8) : 0;
        unsigned long vtable = self ? *(const unsigned long *)self : 0;
        snprintf(info, sizeof info,
                 "this=%p vtable=appFw+%#lx count_slot=%lu arena=%#lx capacity=%u used=%u screen0=%#lx",
                 a0, vtable ? vtable - appfw_base : 0, screens, arena, capacity, used, first);
        record("CREATE_SCREEN_STATE ", info);
    }
    record("CREATE_SCREEN_CALLED ", "view::create_screen entered (vtable sentinel at VA 0x58dbf38)");
    if (!real_create_screen) {
        __atomic_sub_fetch(&create_screen_active, 1, __ATOMIC_RELEASE);
        return 0;
    }
    if (!ui_thread_id) {
        ui_thread_id=(unsigned int)syscall(178);
        char thread[100];snprintf(thread,sizeof thread,"pid=%d tid=%u",getpid(),ui_thread_id);
        record("CREATE_SCREEN_UI_THREAD ",thread);
    }
    void *result = real_create_screen(a0, a1, a2, a3, a4, a5, a6, a7);
    __atomic_store_n(&last_input_screen,id,__ATOMIC_RELEASE);
    if (id == 0x344u || id == 0x345u || id == 0x23u || id == 0x26u || id == 0x28u) {
        fast_shm_request_video_stop();
        __atomic_store_n(&vcmos_in_playback_screen, 1u, __ATOMIC_RELEASE);
        hosd_set_screen_liveview(0);
        if (virtual_lens_hud_enabled && appfw_base &&
            (*(const volatile unsigned int *)(appfw_base + 0x7e65110UL) |
             *(const volatile unsigned int *)(appfw_base + 0x7e651b8UL) |
             *(const volatile unsigned int *)(appfw_base + 0x7e67fc8UL) |
             *(const volatile unsigned int *)(appfw_base + 0x7e67fe8UL)) != 0u) {
            vcmos_post_work(512u);
        }
    } else if (id == 0x177u || id == 0x178u) {
        /* Keep playback background visible behind delete-confirmation overlays. */
        hosd_set_screen_liveview(0);
    } else if (id == 0u && count >= 100u) {
        __atomic_store_n(&vcmos_in_playback_screen, 0u, __ATOMIC_RELEASE);
        vcmos_clear_playback_bg();
        hosd_set_screen_liveview(1);
        if (virtual_lens_hud_enabled && appfw_base && !__atomic_load_n(&vcmos_s1_held, __ATOMIC_ACQUIRE)) {
            unsigned char *fobj = *(unsigned char *const volatile *)(appfw_base + 0x7e4ea90UL);
            unsigned char *fhead = fobj ? *(unsigned char *const volatile *)(fobj + 24UL) : 0;
            unsigned int stuck = *(const volatile unsigned int *)(appfw_base + 0x7e5d650UL) |
                                 *(const volatile unsigned int *)(appfw_base + 0x7efcfb0UL) |
                                 *(const volatile unsigned int *)(appfw_base + 0x7e82120UL) |
                                 *(const volatile unsigned int *)(appfw_base + 0x7efce98UL) |
                                 *(const volatile unsigned int *)(appfw_base + 0x7e65110UL) |
                                 *(const volatile unsigned int *)(appfw_base + 0x7e651b8UL) |
                                 *(const volatile unsigned int *)(appfw_base + 0x7e67fc8UL) |
                                 *(const volatile unsigned int *)(appfw_base + 0x7e67fe8UL);
            if (fhead || stuck != 0u) vcmos_post_work(512u);
        }
    } else if (id == 0x343u) {
        __atomic_store_n(&vcmos_in_playback_screen, 0u, __ATOMIC_RELEASE);
        vcmos_clear_playback_bg();
    } else {
        __atomic_store_n(&vcmos_in_playback_screen, 0u, __ATOMIC_RELEASE);
        vcmos_clear_playback_bg();
        hosd_set_screen_liveview(0);
    }
    if (id == 0x309u) {
        fast_shm_request_video_stop();
        __atomic_store_n(&vcmos_in_apo_sleep, 1u, __ATOMIC_RELEASE);
        __atomic_store_n(&vcmos_wake_in_progress, 0u, __ATOMIC_RELEASE);
        __atomic_store_n(&functional_bb_timecode_wake_episode_pid, 0, __ATOMIC_RELEASE);
        __atomic_add_fetch(&functional_bb_timecode_wake_episode_generation,1u,__ATOMIC_ACQ_REL);
        vcmos_clear_playback_bg();
        record("APO_SLEEP_ENTERED ", "screen=0x309 awaiting_input_to_wake=1");
    } else if (id == 0x308u) {
        if (vcmos_auto_wake_enabled()) {
            unsigned int expected = 1u;
            if (__atomic_compare_exchange_n(&vcmos_wake_in_progress, &expected, 2u, 0, __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE)) {
                record("APO_WAKE_BOOT_SCREEN ", "screen=0x308 posting_cancel_complete=1");
                vcmos_post_work(32u);
            }
        }
    } else if ((id != 0u && id != 0x344u && id != 0x345u && id != 0x347u) || (id == 0u && count >= 100u)) {
        apo_snapshot_live_media_state();
        unsigned int was_sleeping = __atomic_exchange_n(&vcmos_in_apo_sleep, 0u, __ATOMIC_ACQ_REL);
        unsigned int was_waking = __atomic_exchange_n(&vcmos_wake_in_progress, 0u, __ATOMIC_ACQ_REL);
        if (was_sleeping || was_waking) {
            char aw[96];
            snprintf(aw, sizeof aw, "screen=%#x count=%lu was_sleep=%u was_wake=%u", id, count, was_sleeping, was_waking);
            record("APO_WAKE_RESUMED ", aw);
            if (virtual_lens_hud_enabled) vcmos_post_work(1u);
        }
    }
    if (getenv("MENU_FORCE_IN_FACTORY") && getenv("MENU_MENU_INIT")) try_menu_init();
    snprintf(text, sizeof text, "call=%u returned=%p", create_screen_calls, result);
    record("CREATE_SCREEN_RETURN ", text);
    /* The model is alive here: 28 screens just got created. Read the real display state and,
       when asked, push the task_main event sequence that bb-events decoded. */
    if (a0) {
        char state[224];
        snprintf(state, sizeof state, "count_slot=%lu screen0=%#lx screen1=%#lx arena=%#lx",
                 *(const unsigned long *)((const unsigned char *)a0 + 0x3e90),
                 *(const unsigned long *)((const unsigned char *)a0 + 0x3ec8),
                 *(const unsigned long *)((const unsigned char *)a0 + 0x3ed0),
                 *(const unsigned long *)((const unsigned char *)a0 + 0x3e98));
        record("CREATE_SCREEN_POST ", state);
    }
    if (create_screen_calls == 1 && getenv("MENU_SCREEN_REGISTRY")) dump_screen_registry();
    if (getenv("MENU_TASK_MAIN_EVENTS") && create_screen_calls == 1) task_main_probe();
    if (getenv("MENU_UX_NOTIFY_DRAW")) {
        ux_render_poke("after_create_screen");
        ux_render_poke("after_create_screen_repeat");
    }
    __atomic_add_fetch(&create_screen_returned, 1, __ATOMIC_RELEASE);
    __atomic_sub_fetch(&create_screen_active, 1, __ATOMIC_RELEASE);
    return result;
}
/* The view vtable (runtime VA base+0x58dbf38) has create_screen in slot 0 and nine more methods in
   slots 1..10 (0x17b37ac, 0x17ce838, 0x17b3810, 0x17b388c, 0x17b3894, 0x17ceb44, 0x17cf43c,
   0x17cef74, 0x17b3920, 0x17b38c8 per force-screen/REPORT.md section 1). Creation and display are
   separate operations, so watch every slot to find which one submits a screen to the display. */
static void *(*real_view_slot[11])(void *, void *, void *, void *, void *, void *, void *, void *);
static unsigned int view_slot_calls[11];
static void record_view_content(void *object) {
    const unsigned char *view = object;
    if (!view) return;
    unsigned long count = *(const unsigned long *)(view + 0x3e90);
    unsigned long arena = *(const unsigned long *)(view + 0x3e98);
    unsigned int capacity = *(const unsigned int *)(view + 0x3ea0);
    unsigned int used = *(const unsigned int *)(view + 0x3ea4);
    char text[224];
    snprintf(text, sizeof text, "count=%lu arena=%#lx capacity=%u used=%u update_state=%u draw_state=%u",
             count, arena, capacity, used, *(unsigned int *)(appfw_base + 0x5c1efe4),
             *(unsigned int *)(appfw_base + 0x5c1efe0));
    record("VIEW_CONTENT_STATE ", text);
    if (count > 1000 || !arena || capacity > 0x2000000 || used > capacity || arena + used < arena) return;
    unsigned long end = arena + used;
    unsigned int widgets = 0;
    for (unsigned long i = 0; i < count; ++i) {
        unsigned int kind = *(const unsigned int *)(view + 0x10 + 16 * i);
        unsigned long param = *(const unsigned long *)(view + 0x18 + 16 * i);
        unsigned long widget = *(const unsigned long *)(view + 0x3ec8 + 8 * i);
        if (widget) ++widgets;
        if (i >= 32) continue;
        int valid = param >= arena && param <= end && end - param >= 0x44;
        int show = -1, content = -1;
        if (valid && (kind == 0 || kind == 38 || kind == 101)) {
            show = *(const unsigned char *)(param + 0x2c);
            if (kind == 0) content = *(const int *)(param + 0x3c);
            if (kind == 38) content = *(const int *)(param + 0x30);
            if (kind == 101) content = *(const unsigned char *)(param + 0x40);
        }
        snprintf(text, sizeof text, "item=%lu kind=%u widget=%#lx param=%#lx param_in_arena=%d show=%d content=%d",
                 i, kind, widget, param, valid, show, content);
        record("VIEW_CONTENT_ITEM ", text);
    }
    snprintf(text, sizeof text, "widgets=%u count=%lu sampled=%lu", widgets, count, count < 32 ? count : 32);
    record("VIEW_CONTENT_TOTAL ", text);
}
static void *observe_view_slot_entry(unsigned int slot, void *a0, void *a1, void *a2, void *a3,
                                     void *a4, void *a5, void *a6, void *a7) {
    unsigned int call = ++view_slot_calls[slot];
    if (getenv("MENU_FORCE_IN_FACTORY") && getenv("MENU_MENU_INIT")) try_menu_init();
    if (call <= 3) {
        char text[160];
        snprintf(text, sizeof text, "slot=%u call=%u this=%p a1=%#lx a2=%p a3=%#lx",
                 slot, call, a0, (unsigned long)a1, a2, (unsigned long)a3);
        record("VIEW_SLOT_CALLED ", text);
    }
    if (!real_view_slot[slot]) return 0;
    void *result = real_view_slot[slot](a0, a1, a2, a3, a4, a5, a6, a7);
    if (slot == 2 && call <= 2 && getenv("MENU_FRAME_OBSERVE")) record_view_content(a0);
    return result;
}
#define VIEW_SLOT_TRAMPOLINE(N) \
    static void *observe_view_slot_##N(void *a0, void *a1, void *a2, void *a3, void *a4, void *a5, void *a6, void *a7) { \
        return observe_view_slot_entry(N, a0, a1, a2, a3, a4, a5, a6, a7); \
    }
VIEW_SLOT_TRAMPOLINE(1) VIEW_SLOT_TRAMPOLINE(2) VIEW_SLOT_TRAMPOLINE(3) VIEW_SLOT_TRAMPOLINE(4)
VIEW_SLOT_TRAMPOLINE(5) VIEW_SLOT_TRAMPOLINE(6) VIEW_SLOT_TRAMPOLINE(7) VIEW_SLOT_TRAMPOLINE(8)
VIEW_SLOT_TRAMPOLINE(9) VIEW_SLOT_TRAMPOLINE(10)
static void *(*const view_slot_wrapper[11])(void *, void *, void *, void *, void *, void *, void *, void *) = {
    0,
    observe_view_slot_1, observe_view_slot_2, observe_view_slot_3, observe_view_slot_4,
    observe_view_slot_5, observe_view_slot_6, observe_view_slot_7, observe_view_slot_8,
    observe_view_slot_9, observe_view_slot_10,
};
static void install_create_screen_sentinel(unsigned long base) {
    char ack_bind[180];snprintf(ack_bind,sizeof ack_bind,"pid=%d pending=%p retry=%p create=%p detach=%p",getpid(),
        file_media_flush_pending_fn,file_media_flush_cancel_retry_fn,sd_ack_create,sd_ack_detach);
    record("SD_ACK_BIND ",ack_bind);
    unsigned long slot_address = base + 0x58dbf38UL;   /* runtime VA, not the file offset */
    unsigned long page = slot_address & ~0xfffUL;
    if (mprotect((void *)page, 4096, 3) != 0) {
        record("CREATE_SCREEN_SENTINEL_FAILED ", "vtable page is not writable");
        return;
    }
    real_create_screen = (void *(*)(void *, void *, void *, void *, void *, void *, void *, void *))
        *(unsigned long *)slot_address;
    *(unsigned long *)slot_address = (unsigned long)observe_create_screen;
    /* Sanity check: the original slot must point inside appFw's own image (create_screen = base+0x17cdb00). */
    char text[200];
    unsigned long delta = (unsigned long)real_create_screen - base;
    snprintf(text, sizeof text, "slot=%#lx original=%#lx (appFw+%#lx; expect 0x17cdb00) wrapper=%#lx",
             slot_address, (unsigned long)real_create_screen, delta, (unsigned long)observe_create_screen);
    record("CREATE_SCREEN_SENTINEL ", text);
    /* Arm slots 1..10 with forwarding wrappers so we can see which of the other view methods
       (activate / enter display layer / open) the application actually reaches. */
    for (unsigned int slot = 1; slot <= 10; ++slot) {
        unsigned long *slot_pointer = (unsigned long *)(base + 0x58dbf38UL + slot * 8UL);
        if (!*slot_pointer) continue;
        real_view_slot[slot] = (void *(*)(void *, void *, void *, void *, void *, void *, void *, void *))*slot_pointer;
        *slot_pointer = (unsigned long)view_slot_wrapper[slot];
    }
    char slots[160];
    snprintf(slots, sizeof slots, "armed slots 1..10: originals appFw+%#lx,%#lx,%#lx,%#lx,%#lx",
             (unsigned long)real_view_slot[1] - base, (unsigned long)real_view_slot[2] - base,
             (unsigned long)real_view_slot[3] - base, (unsigned long)real_view_slot[4] - base,
             (unsigned long)real_view_slot[5] - base);
    record("VIEW_SLOTS_ARMED ", slots);
    {
        /* Which process loaded us, and which of our switches this process can actually see? */
        extern int getpid(void);
        int pid = getpid();
        char env_text[384];
        snprintf(env_text, sizeof env_text, "pid=%d base=%#lx MENU_FORCE_SET=%s MENU_FORCE_IN_FACTORY=%s FACTORY_HOOK=%s CTOR_CENSUS=%s OPEN_SET=%s OPEN_SET_LOG_ONLY=%s",
                 pid, appfw_base,
                 getenv("MENU_FORCE_SET") ? getenv("MENU_FORCE_SET") : "(unset)",
                 getenv("MENU_FORCE_IN_FACTORY") ? "1" : "(unset)",
                 getenv("MENU_FACTORY_HOOK") ? "1" : "(unset)",
                 getenv("MENU_CTOR_CENSUS") ? "1" : "(unset)",
                 getenv("MENU_OPEN_SET") ? getenv("MENU_OPEN_SET") : "(unset)",
                 getenv("MENU_OPEN_SET_LOG_ONLY") ? "1" : "(unset)");
        record("OBSERVER_READY ", env_text);
    }
    if (getenv("MENU_SYNC_DIRECT")) install_sync_direct_probe(appfw_base);
    if (getenv("MENU_ASYNC_SEND")) install_async_send_probe(appfw_base);
    if (getenv("MENU_ENTRY_PROBES")) install_boot_entry_probes(appfw_base);
    if (getenv("MENU_POWER_OBSERVE")) install_power_notice_probe(appfw_base);
    if (getenv("MENU_POWEROFF_OBSERVE") && !getenv("MENU_OBSERVE_SELFTEST")) install_poweroff_observers(appfw_base);
    if (getenv("MENU_OSD_SUBMIT_TRACE") && real_draw_framebuffer)install_osd_submit_probe();
    if (getenv("MENU_ASSERT_PROBE")) install_assert_probe(appfw_base);
    if (getenv("MENU_OPTION_PROBES")) install_option_probes();
    if (getenv("MENU_ENTRY_PROBES")) install_run_i_return_probe(appfw_base);
    if (getenv("MENU_ENTRY_PROBES")) install_shooting_probe(appfw_base);
    if (getenv("MENU_NATURAL_START_TRACE")) {
        install_natural_start_trace(appfw_base);
        install_run_i_return_probe(appfw_base);
        install_shooting_probe(appfw_base);
    }
    if (getenv("MENU_SYNC_MSG_HOOK")) install_sync_msg_probe(appfw_base);
    if (getenv("MENU_SYNC_CALL_PROBE")) install_sync_call_probe(appfw_base);
    if (getenv("MENU_CP_BACKGROUND") && same_name(getenv("MENU_ISSUE4_SEM_TRACE"),"1")) install_issue4_sequence_probe(appfw_base);
    if (getenv("MENU_LIVEVIEW_TRACE") && !getenv("MENU_OBSERVE_SELFTEST")) install_liveview_trace(base);
    if (getenv("MENU_JPEG_REQUEST_TRACE") && !getenv("MENU_OBSERVE_SELFTEST")) install_jpeg_request_trace(base);
    if (getenv("MENU_INPUT_ROUTE_TRACE") && !getenv("MENU_OBSERVE_SELFTEST")) install_shutter_route_trace(base);
    if (getenv("MENU_CAPTURE_INHIBIT_TRACE") && !getenv("MENU_OBSERVE_SELFTEST")) install_capture_inhibit_trace(base);
    if (getenv("MENU_CAPTURE_INHIBIT_TRACE") && !getenv("MENU_OBSERVE_SELFTEST")) install_ee_transition_trace(base);
    /* Only now are appFw and its dependencies (libMWF, libosal_*) mapped, so the module can
       resolve them. Starting it earlier crashed bootin.elf with SIGTRAP inside dlopen. */
    if (getenv("MENU_BUSPOWER") && !getenv("MENU_OBSERVE_SELFTEST")) start_bus_power_module();
    if (getenv("MENU_INFRA_AVBBC") && !getenv("MENU_OBSERVE_SELFTEST")) start_avbbc_module();
    if (!getenv("MENU_OBSERVE_SELFTEST")) install_pipeline_endpoint();
    if (getenv("MENU_MODE_SENTINELS")) install_mode_sentinels(appfw_base);
    if (getenv("MENU_STDIO_KMSG")) redirect_stdio_to_kmsg();
    if (getenv("MENU_FACTORY_HOOK")) install_factory_capture(base);
    /* MEASURED BUG: MENU_MODE_SLOTS was missing from this gate, so captured_manager stayed 0 and
   dump_manager_slots() returned immediately - the run produced zero MODE_SLOT records even though
   the string was linked in. Any probe that reads the manager must be listed here. */
    if (getenv("MENU_FORCE_SET") || getenv("MENU_BUILD_CONTROLLER2") || getenv("MENU_OPEN_SET") ||
        getenv("MENU_APPLY_MENU") || getenv("MENU_MODE_SLOTS")) install_manager_probe(base);
    if (getenv("MENU_MENU_INIT") || getenv("MENU_BUILD2_THEN_INIT") || getenv("MENU_APPLY_MENU")) install_menu_ctor_probe(base);
    if (getenv("MENU_CTOR_CENSUS") || getenv("MENU_ACTIVATE_CAPTURED")) install_base_ctor_probe(base);
}
static int functional_focus_reset_apply(const unsigned char[16],struct full_imaging_focus_reset_receipt *);
static int functional_focus_query_read(const unsigned char[12],unsigned char[128]);
static void *observe_application_init(void *argument) {
    record("ENTER ", "Application_System_Init");
    if(functional_camera_enabled){
        int rc=functional_mpr_memory_enable(record);
        if(!rc)rc=functional_jpeg_codec_enable(record);
        if(!rc)rc=full_imaging_functional_enable();
        if(!rc)rc=full_imaging_functional_bind_focus_reset(functional_focus_reset_apply);
        if(!rc)rc=full_imaging_functional_bind_focus_query(functional_focus_query_read);
        if(!rc)rc=functional_capture_enable(record);
        char text[180];snprintf(text,sizeof text,
            "pid=%d device_setup_rc=%d constructor_RPC=0 physical_ASIC_verified=0 capture_verified=0",getpid(),rc);
        record("FUNCTIONAL_CAMERA_APPLICATION_SETUP ",text);
        if(rc)functional_camera_setup_error=rc;
    }
    if(!functional_camera_enabled && same_name(getenv("MENU_LENS_POSITION"),"virtual-unavailable-v1")){
        int rc=full_imaging_functional_enable();lens_position_enabled=!rc;
        char text[160];snprintf(text,sizeof text,"enabled=%u setup_rc=%d position_available=0 capture_verified=0",lens_position_enabled,rc);
        record("LENS_POSITION_PROFILE ",text);
    }
    if (getenv("MENU_MEDIA_INIT_WATCH") && !getenv("MENU_OBSERVE_SELFTEST") &&
        appfw_base && !(appfw_base & 4095UL)) {
        static volatile unsigned int media_init_gate_active;
        char text[192];
        /* Read only: fault in the zero-fill page before the host observes it.
           This does not initialize or replace the original field value. */
        unsigned int prior_still = *(volatile unsigned int *)(appfw_base + 0x7e6e7f0UL);
        media_init_gate_active = 1;
        snprintf(text, sizeof text, "MEDIA_INIT_GATE pid=%d base=%#lx wait_us=10000000 gate=%#lx prior_still=%u",
                 getpid(), appfw_base, (unsigned long)&media_init_gate_active, prior_still);
        record("OBSERVER_READY ", text);
        /* Explicit debug pacing only: no app/BKP/queue state is changed.
           Always continue naturally even if no host debugger connects. */
        usleep(10000000);
        media_init_gate_active = 0;
    }
    void *result = real_application_init(argument);
    /* Original 0x1796918 returns an OSAL thread handle, not an error pointer. */
    char init_result[96];
    snprintf(init_result, sizeof init_result, "Application_System_Init handle=%p", result);
    record("RETURN_HANDLE ", init_result);
    /* Post-init view-object walk: Application global [appfw+0x5f645e8] -> object;
       find the qword in object[0..0x2000) whose pointee starts with the view
       vtable (appfw+0x58cbf38, slot0=create_screen). In-process reads, no OOM.
       Temporarily disabled: binary-size shift correlates with a deterministic
       init-time UIPC ioctl abort (libc+0xc1cbc) under icount. */
#if 0
    if (appfw_base && !getenv("MENU_OBSERVE_SELFTEST")) {
        unsigned long *root = (unsigned long *)(appfw_base + 0x5f645e8);
        unsigned long object = *root;
        char text[140];
        snprintf(text, sizeof text, "object=%#lx", object);
        record("VTWALK_ROOT ", text);
        if (object > 0x7f00000000UL && object < 0x800000000000UL) {
            unsigned long vtable = appfw_base + 0x58cbf38;
            int hits = 0;
            for (unsigned long off = 0; off < 0x2000 && hits < 12; off += 8) {
                unsigned long candidate = *(unsigned long *)(object + off);
                if (candidate < 0x7f00000000UL || candidate > 0x800000000000UL) continue;
                unsigned long first = *(unsigned long *)candidate;
                if (first == vtable) {
                    snprintf(text, sizeof text, "obj_off=%#lx ptr=%#lx", off, candidate);
                    record("VTWALK_VIEW ", text);
                    ++hits;
                }
            }
            snprintf(text, sizeof text, "vtable=%#lx hits=%d", vtable, hits);
            record("VTWALK_DONE ", text);
        }
    }
#endif
    /* Resident-page heap scan for the view object: read /proc/self/maps, scan
       only RESIDENT pages (mincore) of small anonymous rw- mappings for qwords
       equal to the view vtable (appfw+0x58dbf38/0x58cbf38). No page-in, no OOM. */
    if (appfw_base && !getenv("MENU_OBSERVE_SELFTEST")) {
        static const char maps_path[] = "/proc/self/maps";
        int mfd = open(maps_path, 0);
        if (mfd >= 0) {
            char all[32768];
            long cap = 0, got;
            while (cap < (long)sizeof all - 1 && (got = read(mfd, all + cap, sizeof all - 1 - cap)) > 0) cap += got;
            all[cap < 0 ? 0 : cap] = 0;
            close(mfd);
            unsigned long vt1 = appfw_base + 0x58dbf38, vt2 = appfw_base + 0x58cbf38;
            char line[320];
            const char *p = all;
            int regions = 0;
            unsigned long hits[16];
            int nhit = 0;
            while (*p && nhit < 16) {
                const char *e = p;
                while (*e && *e != '\n') ++e;
                int len = e - p;
                if (len > 0 && len < 300) {
                    const char *q = p;
                    unsigned long lo = 0, hi = 0;
                    while (*q >= '0' && *q <= '9' || (*q >= 'a' && *q <= 'f')) { lo = lo * 16 + (*q >= 'a' ? *q - 'a' + 10 : *q - '0'); ++q; }
                    if (*q == '-') ++q;
                    while (*q >= '0' && *q <= '9' || (*q >= 'a' && *q <= 'f')) { hi = hi * 16 + (*q >= 'a' ? *q - 'a' + 10 : *q - '0'); ++q; }
                    while (*q == ' ') ++q;
                    if (*q == 'r' && q[1] == 'w' && lo >= 0x7f00000000UL && hi - lo <= 0x1000000UL) {
                        ++regions;
                        for (unsigned long page = lo; page + 4096 <= hi && nhit < 16; page += 4096) {
                            unsigned char vec = 0;
                            if (syscall(232, page, 4096, &vec) != 0) continue;  /* mincore */
                            if (!(vec & 1)) continue;
                            for (unsigned long off = 0; off < 4096 && nhit < 16; off += 8) {
                                unsigned long v = *(unsigned long *)(page + off);
                                if (v == vt1 || v == vt2) hits[nhit++] = page + off;
                            }
                        }
                    }
                }
                p = *e ? e + 1 : e;
            }
            char text[160];
            snprintf(text, sizeof text, "regions=%d hits=%d", regions, nhit);
            record("HEAPSCAN_DONE ", text);
            for (int i = 0; i < nhit && i < 8; ++i) {
                snprintf(text, sizeof text, "addr=%#lx", hits[i]);
                record("HEAPSCAN_VIEW ", text);
            }
        }
    }
    return result;
}
static int observe_updater_init(void) {
    record("ENTER ", "udtr_ufp_init");
    int result = real_updater_init();
    char text[64];
    snprintf(text, sizeof text, "udtr_ufp_init=%d", result);
    record("RETURN ", text);
    return result;
}
static int observe_updater_exit(void) {
    record("ENTER ", "udtr_ufp_exit");
    int result = real_updater_exit();
    char text[64];
    snprintf(text, sizeof text, "udtr_ufp_exit=%d", result);
    record("RETURN ", text);
    return result;
}
static int same_name(const char *name, const char *expected) {
    size_t i = 0;
    while (name && name[i] && name[i] == expected[i]) ++i;
    return name && !name[i] && !expected[i];
}
static int capid_send(unsigned int destination, void *request) {
    if (!capid.table || !real_allocate_msg || !real_free_msg || !real_get_source || !real_set_source || !real_msg_size)
        return -1021;
    if (!request) return -1024;
    unsigned int input_size = real_msg_size(request);
    if (input_size < (destination == 0x9004015e ? 24U : 16U)) return -1024;
    unsigned int *words = request;
    unsigned int operation = destination == 0x9004015e ? words[1] : words[2];
    unsigned int source = real_get_source(request);
    unsigned int size = destination == 0x9004015e ? (operation == 0x1000 ? 16 : operation == 0x1003 ? 0 : 8) : 24;
    if (destination == 0x9004015e && (words[0] || words[2] || words[3] || words[4] || words[5])) return -1024;
    void *reply = 0;
    int result = size ? real_allocate_msg(source, &reply, size, 1) : 0;
    if (result) return result;
    pthread_mutex_lock(cap_lock);
    long owner = syscall(178);
    struct cap_service previous = capid;
    struct cap_table previous_table = *capid.table;
    if (destination == 0x9004015e) {
        unsigned char unused[16];
        result = cap_control(&capid, operation, owner, reply ? reply : unused, &size);
    } else {
        result = cap_sync(&capid, request, input_size, reply);
    }
    if (!result && size) {
        real_set_source(reply, destination);
        result = real_send_msg(source, reply);
    }
    if (result) {
        *capid.table = previous_table;
        capid = previous; /* failed delivery leaves the request and service state unchanged */
    }
    char text[160];
    snprintf(text, sizeof text, "tid=%ld dest=%#x op=%#x source=%#x result=%d header=%u,%u,%u,%u,%u initialized=%d",
             owner, destination, operation, source, result, capid.table->header[0], capid.table->header[1],
             capid.table->header[2], capid.table->header[3], capid.table->header[4], capid.initialized);
    record("CAPID_SERVICE ", text);
    pthread_mutex_unlock(cap_lock);
    if (result) {
        if (reply) real_free_msg(source, reply);
        return result;
    }
    real_free_msg(destination, request); /* a successful virtual send consumes the request */
    return 0;
}
static int sa_address_send(void *request) {
    if (!real_allocate_msg || !real_free_msg || !real_set_source || !real_msg_size) return -1021;
    if (!request || real_msg_size(request) < 80) return -1024;
    const unsigned int *words = request;
    if (words[3] || !words[2]) return -1024; /* reply qid is zero-extended u32 at +8 */
    unsigned int source = words[2];
    void *reply = 0;
    int result = real_allocate_msg(source, &reply, 80, 1);
    if (result) return result;
    result = sa_address_reply(request, reply);
    if (!result) {
        const unsigned char *bytes = reply;
        char text[160];
        snprintf(text, sizeof text, "source=%#x status=%u detail=%u first=%#llx",
                 source, bytes[6], bytes[7], ((const unsigned long long *)reply)[2]);
        record("SA_ADDRESS_REPLY ", text);
        real_set_source(reply, 0x00930101);
        result = real_send_msg(source, reply);
    }
    if (result) { real_free_msg(source, reply); return result; }
    real_free_msg(0x00930101, request);
    return 0;
}
static int display_info_send(void *request) {
    if (!real_allocate_msg || !real_msg_size || !real_get_source || !real_set_source || !real_free_msg) return -1021;
    unsigned int source = real_get_source(request);
    if (!source) return -1024;
    void *reply = 0;
    int result = real_allocate_msg(source, &reply, 18, 1);
    if (result) return result;
    result = display_info_reply(&virtual_display, request, real_msg_size(request), reply);
    if (!result) { real_set_source(reply, 0x92840747); result = real_send_msg(source, reply); }
    if (result) { real_free_msg(source, reply); return result; }
    char geometry[140];
    snprintf(geometry, sizeof geometry, "virtual panel=%ux%u aspect=%u evf=%ux%u aspect=%u",
             virtual_display.panel_width, virtual_display.panel_height, virtual_display.panel_aspect,
             virtual_display.evf_width, virtual_display.evf_height, virtual_display.evf_aspect);
    record("DISPLAY_INFO_SERVICE ", geometry);
    real_free_msg(0x92840747, request);
    return 0;
}
static int yuv_layout_send(void *request) {
    if (!real_allocate_msg || !real_msg_size || !real_get_source || !real_set_source || !real_free_msg) return -1021;
    unsigned int source = real_get_source(request);
    if (!source) return -1024;
    void *reply = 0;
    int result = real_allocate_msg(source, &reply, 12, 1);
    if (result) return result;
    result = yuv_layout_reply(request, real_msg_size(request), reply);
    if (!result) { real_set_source(reply, 0x92840747); result = real_send_msg(source, reply); }
    if (result) { real_free_msg(source, reply); return result; }
    record("YUV_LAYOUT_SERVICE ", "observed 640x480 layout accepted; original 0x114c status 0");
    real_free_msg(0x92840747, request);
    return 0;
}
/* Reactive CP stand-in: whenever the application blocks on one of the sequence queues it
   allocated for boot sequence 42 (the 0x81cf61xx family, excluding the BB dispatcher queue
   itself), deliver the one event shape the dispatcher is known to accept, exactly once per
   queue. Those queues receive nothing at all in QEMU, which is where the model stalls. */
static void sequence_event_deliver(unsigned int queue, unsigned int ordinal) {
    if (!real_allocate_msg || !real_send_msg || !real_set_source || !real_free_msg) return;
    void *msg = 0;
    if (real_allocate_msg(queue, &msg, 48, 1)) { record("SEQ_EVENT ", "alloc failed"); return; }
    unsigned char *b = msg;
    for (int i = 0; i < 48; ++i) b[i] = 0;
    b[0] = 0x03; b[1] = 0x20;   /* frame 0x2003 */
    b[2] = 0x01; b[3] = 0x82;   /* code 0x8201 */
    b[4] = 48;
    const char *sel = getenv("MENU_SEQ_EVENT_SEL");
    b[10] = (sel && sel[0] >= '0' && sel[0] <= '9') ? (unsigned char)(sel[0] - '0') : 3;
    real_set_source(msg, 0x92840747);
    int result = real_send_msg(queue, msg);
    char text[144];
    if (result) {
        real_free_msg(queue, msg);
        snprintf(text, sizeof text, "send failed queue=%#x result=%d ordinal=%u", queue, result, ordinal);
        record("SEQ_EVENT_FAILED ", text);
        return;
    }
    snprintf(text, sizeof text, "delivered 0x2003/0x8201 to sequence queue %#x (ordinal %u)", queue, ordinal);
    record("SEQ_EVENT_DELIVERED ", text);
}
static void bb_output_ready_event(void) {
    /* Also directly trigger a UX render pass: WidgetSystem::notifyDraw() on the
       singleton. This bypasses the model key processing that never fires in
       QEMU (no CP events), but exercises the real UX→GPE render path. */
    if (real_dlsym) {
        static void *(*get_wgtsys)(void);
        static int (*notify_draw)(void *);
        if (!get_wgtsys) get_wgtsys = real_dlsym((void *)-1, "_ZN2ux6wgtsys12WidgetSystem15sys_getInstanceEv");
        if (!notify_draw) notify_draw = real_dlsym((void *)-1, "_ZN2ux6wgtsys12WidgetSystem10notifyDrawEv");
        if (get_wgtsys && notify_draw) {
            void *wgtsys = get_wgtsys();
            if (wgtsys) {
                int draw_result = notify_draw(wgtsys);
                char text[120];
                snprintf(text, sizeof text, "wgtsys=%p notifyDraw=%d (direct UX render trigger)", wgtsys, draw_result);
                record("UX_RENDER_TRIGGER ", text);
            } else {
                record("UX_RENDER_TRIGGER ", "WidgetSystem::sys_getInstance returned NULL");
            }
        } else {
            record("UX_RENDER_TRIGGER ", "sys_getInstance or notifyDraw not found");
        }
    }

    /* The CP event dispatcher (appFw 0x34e65f8) reads its queue from [appFw+0x910fa1c]
       via helper 0x3510fa4 and accepts exactly: frame u16 0x2003 @+0, code u16 0x8201 @+2,
       u16 3 @+0xa; it then stores u32 @+0x1c into global 0x910f9fc and fulfils a std::promise
       (0x34e6508) that a waiting AppFw sequence holds. On real hardware CP sends this after
       the output pipeline starts. Delivered once, in that accepted format; the stored value
       0 is the neutral/success reading. */
    if (!appfw_base || !real_allocate_msg || !real_send_msg || !real_set_source || !real_free_msg) return;
    unsigned int queue = *(volatile unsigned int *)(appfw_base + 0x910fa1c);
    if (!queue) { record("BB_OUTPUT_READY ", "dispatcher queue id is zero; skipped"); return; }
    void *msg = 0;
    if (real_allocate_msg(queue, &msg, 48, 1)) { record("BB_OUTPUT_READY ", "alloc failed"); return; }
    unsigned char *b = msg;
    for (int i = 0; i < 48; ++i) b[i] = 0;
    b[0] = 0x03; b[1] = 0x20;  /* frame 0x2003 */
    b[2] = 0x01; b[3] = 0x82;  /* code 0x8201 */
    b[4] = 48;                 /* size u16 */
    b[10] = 3;                 /* [+0xa] == 3 selector */
    real_set_source(msg, 0x92840747);
    int result = real_send_msg(queue, msg);
    if (result) { real_free_msg(queue, msg); record("BB_OUTPUT_READY ", "send failed"); return; }
    char text[120];
    snprintf(text, sizeof text, "delivered 0x2003/0x8201 [+a]=3 value=0 to dispatcher queue %#x", queue);
    record("BB_OUTPUT_READY ", text);
}
static int plane_config_send(void *request) {
    if (!real_allocate_msg || !real_msg_size || !real_get_source || !real_set_source || !real_free_msg) return -1021;
    unsigned int source = real_get_source(request);
    if (!source) return -1024;
    void *reply = 0;
    int result = real_allocate_msg(source, &reply, 12, 1);
    if (result) return result;
    result = plane_config_reply(request, real_msg_size(request), reply);
    if (!result) { real_set_source(reply, 0x92840747); result = real_send_msg(source, reply); }
    if (result) { real_free_msg(source, reply); return result; }
    record("PLANE_CONFIG_SERVICE ", "observed 680-byte 0x147 plane table accepted; original 0x1147 status 0");
    /* CP sends a second, asynchronous SetOutputComp after the output pipeline settles
       ("[ADF][OUT] SetOutputComp:BootExit err %x replyId %x", cpapp-b string file+0x6f1ec).
       AppFw's async waiter (0x34e6afc region) receives ANY message on the reply queue,
       frees it unread (0x34e6b14), releases the dynamic id (0x359a218 = osal_dynamic_id
       release, type bit 0x40) and tears the queue down; content is not consulted.
       Deliver the same original 12-byte completion format as that async notification. */
    void *async_reply = 0;
    int async_result = real_allocate_msg(source, &async_reply, 12, 1);
    if (!async_result) {
        async_result = plane_config_reply(request, real_msg_size(request), async_reply);
        if (!async_result) { real_set_source(async_reply, 0x92840747); async_result = real_send_msg(source, async_reply); }
    }
    if (!async_result) record("PLANE_CONFIG_ASYNC_COMP ", "original-format async SetOutputComp delivered to reply queue (waiter is content-agnostic)");
    else { if (async_reply) real_free_msg(source, async_reply); record("PLANE_CONFIG_ASYNC_COMP ", "async SetOutputComp delivery failed"); }
    if (!async_result) {
        if (getenv("MENU_BB_READY_LATE")) {
            bb_ready_pending = 1;
            record("BB_OUTPUT_READY ", "deferred: MENU_BB_READY_LATE=1 holds the 0x2003/0x8201 fulfilment until after the cold-boot chain and an injected key");
        } else {
            if (bb_ready_inject_enabled) bb_output_ready_event();
        }
        /* Plane completion must not rewrite AppFw business state. In particular,
           +0x7e6e7f0 is the still recording-media selection, not an input gate. */
    }
    real_free_msg(0x92840747, request);
    return 0;
}
static int pin_disconnect_send(void *request) {
    if (!real_allocate_msg || !real_msg_size || !real_get_source || !real_set_source || !real_free_msg) return -1021;
    unsigned int source = real_get_source(request);
    if (!source) return -1024;
    void *reply = 0;
    int result = real_allocate_msg(source, &reply, 16, 1);
    if (result) return result;
    result = pin_disconnect_reply(request, real_msg_size(request), reply);
    if (!result) { real_set_source(reply, 0x909c015b); result = real_send_msg(source, reply); }
    if (result) { real_free_msg(source, reply); return result; }
    char text[100];
    snprintf(text, sizeof text, "mode=%u; original 0x8101 completion status 0", ((const unsigned char *)request)[8]);
    record("PIN_DISCONNECT_SERVICE ", text);
    real_free_msg(0x909c015b, request);
    return 0;
}
/* Experimental registry service for the boot-sequence subscriptions.
   The model sends 13 subscriptions (0xf02..0xf0e, group 0x2a) to 0x811006e9 through appFw+0x36e8118's
   constructor and then waits. Nothing on this side ever answers them, so this optional service echoes a
   completion back to the sender's queue. Disabled unless QEMU_SUBSCRIPTION_SERVICE=1. */
static int subscription_service(unsigned int destination, void *request) {
    if (!request || !real_allocate_msg || !real_get_source || !real_set_source || !real_send_msg || !real_msg_size)
        return -1021;
    unsigned int source = real_get_source(request);
    unsigned int size = real_msg_size(request);
    if (!size || size > 64) size = 20;
    {
        char seen[96];
        snprintf(seen, sizeof seen, "code=%#x bytes=%u source=%#x",
                 size >= 4 ? (((const unsigned char *)request)[2] | (((const unsigned char *)request)[3] << 8)) : 0,
                 size, source);
        record("SUBSCRIPTION_SEEN ", seen);
    }
    void *reply = 0;
    int result = real_allocate_msg(source, &reply, size, 1);
    if (result) {
        /* The subscription messages carry a poison source (0xa5a5a5a5), so a reply cannot go back
           to the sender. The real registry lives on the CP/BB side; the WBI snapshot pairs
           0x811006e9 with 0x81106114, so that is the candidate event queue. */
        if (getenv("QEMU_SUBSCRIPTION_EVENT")) {
            void *event_message = 0;
            int allocated = real_allocate_msg(0x81106114, &event_message, size, 1);
            if (!allocated) {
                const unsigned char *in_bytes = request;
                unsigned char *out_bytes = event_message;
                for (unsigned int i = 0; i < size; ++i) out_bytes[i] = in_bytes[i];
                real_set_source(event_message, 0x811006e9);
                int sent = real_send_msg(0x81106114, event_message);
                char event_text[128];
                snprintf(event_text, sizeof event_text, "event to 0x81106114 code=%#x result=%d",
                         size >= 4 ? (in_bytes[2] | (in_bytes[3] << 8)) : 0, sent);
                record(sent ? "SUBSCRIPTION_EVENT_FAILED " : "SUBSCRIPTION_EVENT ", event_text);
                if (sent) real_free_msg(0x81106114, event_message);
            } else {
                char event_text[96];
                snprintf(event_text, sizeof event_text, "event alloc failed=%d for 0x81106114", allocated);
                record("SUBSCRIPTION_EVENT_FAILED ", event_text);
            }
        }
        char text[96];
        snprintf(text, sizeof text, "alloc_failed=%d source=%#x; message left for the original path", result, source);
        record("SUBSCRIPTION_UNHANDLED ", text);
        return -1;   /* the hook falls through to real_send_msg */
    }
    const unsigned char *in = request;
    unsigned char *out = reply;
    for (unsigned int i = 0; i < size; ++i) out[i] = in[i];
    real_set_source(reply, destination);
    result = real_send_msg(source, reply);
    char text[128];
    snprintf(text, sizeof text, "code=%#x bytes=%u source=%#x reply_result=%d",
             size >= 4 ? (in[2] | (in[3] << 8)) : 0, size, source, result);
    record(result ? "SUBSCRIPTION_REPLY_FAILED " : "SUBSCRIPTION_REPLY ", text);
    if (result) real_free_msg(source, reply);
    real_free_msg(destination, request);
    return result;
}
static int hdmi_parameter_send(unsigned int destination, void *request) {
    if (!request || !real_allocate_msg || !real_get_source || !real_set_source || !real_free_msg || !real_msg_size)
        return -1021;
    unsigned int source = real_get_source(request);
    void *reply = 0;
    int result = real_allocate_msg(source, &reply, 12, 1);
    if (result) return result;
    pthread_mutex_lock(cap_lock);
    struct hdmi_format_state previous = hdmi_format;
    struct hdmi_photo_state previous_photo = hdmi_photo;
    int photo = destination == 0x909a015a;
    result = photo ? hdmi_photo_reply(&hdmi_photo, request, real_msg_size(request), reply) :
                     hdmi_format_reply(&hdmi_format, request, real_msg_size(request), reply);
    if (!result) {
        real_set_source(reply, destination);
        result = real_send_msg(source, reply);
    }
    if (result) { hdmi_format = previous; hdmi_photo = previous_photo; }
    char text[128];
    if (photo)
        snprintf(text, sizeof text, "source=%#x premium=%u preset6=%u applied=%u result=%d completion=0x8102",
                 source, hdmi_photo.premium, hdmi_photo.desired_preset6, hdmi_photo.applied, result);
    else
        snprintf(text, sizeof text, "source=%#x format=%u applied=%u result=%d completion=0x132f",
                 source, hdmi_format.format, hdmi_format.applied, result);
    record(photo ? "HDMI_PHOTO_SERVICE " : "HDMI_FORMAT_SERVICE ", text);
    pthread_mutex_unlock(cap_lock);
    if (result) { real_free_msg(source, reply); return result; }
#ifndef MENU_OBSERVE_TRANSPORT_SELFTEST
    int fd = open(photo ? "/tmp/hdmi-photo-state.bin" : "/tmp/hdmi-format-state.bin", 0x241, 0644);
    if (fd >= 0) {
        write(fd, photo ? (void *)&hdmi_photo : (void *)&hdmi_format,
              photo ? sizeof hdmi_photo : sizeof hdmi_format);
        close(fd);
    }
#endif
    real_free_msg(destination, request);
    return 0;
}
int osal_dynamic_id(unsigned int type, unsigned int owner, unsigned long value) {
    if (!real_dynamic_id) __builtin_trap();
    int result = real_dynamic_id(type, owner, value);
    unsigned int id = (unsigned int)value;
    if (!(type & 0x40)) id = result == 0 && value ? *(unsigned int *)value : 0;
    char text[128];
    snprintf(text, sizeof text, "type=%#x owner=%#x result=%d id=%#x caller=%p",
             type, owner, result, id,
             __builtin_return_address(0));
    if (result != 0 || owner == 0x1cf || owner == 0x3e) record("DYNAMIC_ID ", text);
    return result;
}
/* Registration records are filtered to keep the log readable, but the filter used to
   drop the whole input queue family (0x7a804c / 0x7ae0xx / 0x807a0020). Those are the
   I-InputMain / I-InputEvent receive queues, so their registrations - and therefore the
   key-event handlers - were invisible in every earlier run. */
static int trace_registration(unsigned int id) {
    unsigned int family = (id >> 16) & 0xff;
    if (id == 0x5503e0 || family == 0x55 || family == 0x7a || family == 0x3e ||
        (pinmem_hdmi_video_connection_enabled && family == 0x2a)) return 1;
    return ((id >> 16) & 0xfff) == 0x1cf;
}
int osal_reg_sync_msg_queue_cb(unsigned int id, void **handle, void *callback, unsigned long argument) {
    if (!real_reg_sync) __builtin_trap();
    int result = real_reg_sync(id, handle, callback, argument);
    char text[160];
    snprintf(text, sizeof text, "id=%#x result=%d callback=%p arg=%#lx queue=%p caller=%p",
             id, result, callback, argument, handle ? *handle : 0, __builtin_return_address(0));
    if (result != 0 || trace_registration(id)) record("REG_SYNC ", text);
    if (getenv("MENU_OSD_OBSERVE") && (((id >> 16) & 0xfff) == 0x280 || ((id >> 16) & 0xfff) == 0x288))
        record("OSD_REGISTER_SYNC ", text);
    return result;
}
int osal_reg_msg_queue_cb(unsigned int id, void **handle, void *callback, unsigned long argument) {
    if (!real_reg_async) __builtin_trap();
    int result = real_reg_async(id, handle, callback, argument);
    Dl_info info;
    const char *module = "?";
    unsigned long offset = 0;
    void *caller = __builtin_return_address(0);
    if (real_dladdr && real_dladdr(caller, &info) && info.dli_fbase) {
        module = info.dli_fname ? info.dli_fname : "?";
        offset = (unsigned long)caller - (unsigned long)info.dli_fbase;
    }
    char text[240];
    snprintf(text, sizeof text, "id=%#x result=%d callback=%p arg=%#lx queue=%p caller=%s+%#lx",
             id, result, callback, argument, handle ? *handle : 0, module, offset);
    if (!getenv("MENU_REG_SILENT") ||
        (pinmem_hdmi_video_connection_enabled && ((id >> 16) & 0xff) == 0x2a)) record("REG_ASYNC ", text);
    /* run_i blocks in DataflowInfraReceiver::ReceiveASync with timeout=-1 waiting for a reply
       from 0x92840747, and the kernel drops that send ("Skip snd to 0x747"). Recording every
       registration whose low id is 0x747, or whose module prefix is 0x9284, answers statically
       unanswerable question: does anything register that endpoint at all? */
    if ((id & 0xffff) == 0x747 || ((id >> 16) & 0xffff) == 0x9284)
        record("REG_747 ", text);
    if (getenv("MENU_OSD_OBSERVE") && (((id >> 16) & 0xfff) == 0x280 || ((id >> 16) & 0xfff) == 0x288))
        record("OSD_REGISTER_ASYNC ", text);
    return result;
}
/* Inline success reply for the kernel-served version queue: get_lensversion
   (appFw+0x359ab08) sends {cmd=7} via infra_sync_call; upm.ko answers status=1
   (no lens power) which maps to model error 0x151. A successful sync send leaves
   the reply in the caller's message buffer, so writing it here and returning 0
   reproduces the original contract. Reply: halfword +4 status 0, halfwords +6/+8
   version, word +0x18 flag (all zero = generic lens, version 0). */
static int version_transport_reply(unsigned int id, void *message) {
    if (id != 0x004b024e || !message || !real_msg_size || real_msg_size(message) < 36 ||
        *(const unsigned int *)message != 7) return -1024;
    char text[128];
    snprintf(text, sizeof text, "tid=%ld bytes=%u source=%#x caller=%p",
             syscall(178), real_msg_size(message),
             real_get_source ? real_get_source(message) : 0, __builtin_return_address(0));
    record("LENS_VERSION_REQUEST ", text);
    for (unsigned int i = 4; i < 36; ++i) ((unsigned char *)message)[i] = 0;
    record("LENS_VERSION_SERVICE ", "inline sync reply: status 0, version 0, flag 0");
    return 0;
}
/* API-entry observations, including nested entries; never an IPC delivery count. */
static void audit_cp_background_input(unsigned int id,void *message,const char *entry,void *caller) {
    if((id!=NATIVE_CP_BACKGROUND_SID && id!=0x90040193u) ||
       !same_name(getenv("MENU_CP_BACKGROUND"),"virtual-mode3-cold-v1"))return;
    int saved_errno=*__errno_location();
    static unsigned int sequence;
    unsigned int ordinal=__atomic_add_fetch(&sequence,1,__ATOMIC_RELAXED);
    unsigned int size_known=message && real_msg_size,source_known=message && real_get_source;
    unsigned int bytes=size_known?real_msg_size(message):0,source=source_known?real_get_source(message):0;
    unsigned int bytes_complete=size_known && bytes<=4096,complete=bytes_complete && source_known;
    char text[448];snprintf(text,sizeof text,
        "pid=%d tid=%ld sequence=%u entry=%s pointer=%p destination=%#x bytes=%u source=%#x size_known=%u source_known=%u bytes_complete=%u complete=%u producer_return=%p consumed=0 state_verified=0 capture_verified=0",
        getpid(),syscall(178),ordinal,entry,message,id,bytes,source,size_known,source_known,bytes_complete,complete,caller);
    record("NATIVE_CP_BACKGROUND_INPUT_AUDIT ",text);
    if(id==NATIVE_CP_BACKGROUND_SID && bytes==24 && message &&
       ((const unsigned char *)message)[0]==0 && ((const unsigned char *)message)[2]==6 &&
       ((const unsigned char *)message)[3]==0x30) {
        char route[320];snprintf(route,sizeof route,
            "functional=%u source=%#x allocate=%p free=%p set_source=%p send=%p size=%p get_source=%p",
            (unsigned int)functional_camera_enabled,source,real_allocate_msg,real_free_msg,
            real_set_source,real_send_msg,real_msg_size,real_get_source);
        record("CP3006_ENTRY ",route);
    }
    if(cp302c_no_transition_enabled)
        native_cp302c_observe_input(id,message,source,bytes,entry);
    if(bytes_complete)for(unsigned int offset=0;offset<bytes;offset+=128) {
        unsigned int count=bytes-offset;if(count>128)count=128;
        char raw[257],line[384];const unsigned char *p=message;
        for(unsigned int i=0;i<count;i++)snprintf(raw+2*i,3,"%02x",p[offset+i]);
        raw[2*count]=0;snprintf(line,sizeof line,"pid=%d tid=%ld sequence=%u offset=%u bytes=%u raw=%s",
            getpid(),syscall(178),ordinal,offset,count,raw);
        record("NATIVE_CP_BACKGROUND_INPUT_AUDIT_BYTES ",line);
    }
    *__errno_location()=saved_errno;
}
/* Bisect: the osal_snd_sync_direct interposition correlates with a NULL
   MonQueue::GetQueueRemain crash (libMWF+0x409d0) during late boot — both crashing
   builds exported it, the good build did not. Keep the function compiled but do
   not interpose (no dlsym redirect, no PLT export) until the mechanism is understood. */
#if 0
int osal_snd_sync_direct(unsigned int id, void *message) {
    if (!real_send_sync_direct) __builtin_trap();
    if (id == 0x004b024e) {
        char probe[128];
        unsigned int probe_size = real_msg_size && message ? real_msg_size(message) : 0;
        snprintf(probe, sizeof probe, "tid=%ld bytes=%u word0=%#x caller=%p",
                 syscall(178), probe_size, message ? *(const unsigned int *)message : 0,
                 __builtin_return_address(0));
        record("SYNC_DIRECT_HIT ", probe);
        int serviced = version_transport_reply(id, message);
        if (!serviced) return 0;
    }
    int result = real_send_sync_direct(id, message);
    char text[140];
    snprintf(text, sizeof text, "tid=%ld dest=%#x result=%d caller=%p",
             syscall(178), id, result, __builtin_return_address(0));
    record("SND_SYNC_DIRECT ", text);
    return result;
}
#endif
static void trace_media_mount_sync(const char *phase,unsigned int id,void *message,int result) {
    if(id!=0x00b08170U || !getenv("MENU_DMM_UNIT_CONFIG") || !message || !real_msg_size)return;
    int saved_errno=*__errno_location();unsigned int n=real_msg_size(message);
    if(n>=16 && n<=64) {
        const unsigned char *p=message;char raw[129],text[360];
        for(unsigned int i=0;i<n;i++)snprintf(raw+2*i,3,"%02x",p[i]);
        snprintf(text,sizeof text,"tid=%ld destination=%#x message=%p bytes=%u api=%#x type=%#x media=%#x initial_error=%#x transport=%d raw=%s",
                 syscall(178),id,message,n,((const unsigned short *)p)[0],((const unsigned short *)p)[1],((const unsigned int *)p)[2],
                 ((const unsigned int *)p)[3],result,raw);
        record(phase,text);
    }
    *__errno_location()=saved_errno;
}
static int trace_media_mount_completion(const char *phase,unsigned int id,void *message) {
    if(!getenv("MENU_DMM_UNIT_CONFIG") || !message || !real_msg_size)return 0;
    int matched=0;
    int saved_errno=*__errno_location();unsigned int n=real_msg_size(message);
    if(n>=16 && n<=64) {
        const unsigned short *h=message;const unsigned int *w=message;
        if((h[0]==0x1000 || h[0]==0x1002) && (h[1]==1 || h[1]==2 || h[1]==4) && w[2]==0x1000) {
            matched=1;
            char raw[129],text[360];const unsigned char *p=message;
            for(unsigned int i=0;i<n;i++)snprintf(raw+2*i,3,"%02x",p[i]);
            snprintf(text,sizeof text,"tid=%ld id=%#x message=%p bytes=%u source=%#x api=%#x type=%#x media=%#x service_error=%#x raw=%s",
                     syscall(178),id,message,n,real_get_source?real_get_source(message):0,h[0],h[1],w[2],w[3],raw);
            record(phase,text);
        }
    }
    *__errno_location()=saved_errno;
    return matched;
}
int osal_stat_msgq(unsigned int id,void *stats) {
    if(!real_stat_msgq)__builtin_trap();
    int result=real_stat_msgq(id,stats),saved_errno=*__errno_location();
    if(id==0x80d9016eU && getenv("MENU_DMM_UNIT_CONFIG")) {
        const unsigned int *w=stats;char text[220];
        snprintf(text,sizeof text,"tid=%ld id=%#x output=%p result=%d word0=%#x word1=%#x caller=%p",
                 syscall(178),id,stats,result,(!result && w)?w[0]:0,(!result && w)?w[1]:0,__builtin_return_address(0));
        record("FULL_MEDIA_MOUNT_RM_STAT ",text);
    }
    *__errno_location()=saved_errno;
    return result;
}
unsigned int mcmn_drv_open(const char *name,unsigned int flags,void **handle) {
    unsigned int (*call)(const char *,unsigned int,void **)=__atomic_load_n(&real_media_open,__ATOMIC_ACQUIRE);
    if(!call){record("FULL_MEDIA_MOUNT_FORWARD_MISSING ","mcmn_drv_open");__builtin_trap();}
    int entry_errno=*__errno_location(),trace=getenv("MENU_DMM_UNIT_CONFIG")!=0;
    if(trace) {
        char text[220];snprintf(text,sizeof text,"tid=%ld path=%.80s flags=%#x output=%p",
                               syscall(178),name?name:"(null)",flags,handle);
        record("FULL_MEDIA_MOUNT_DEVICE_OPEN_ENTER ",text);
    }
    *__errno_location()=entry_errno;
    unsigned int result=call(name,flags,handle);int result_errno=*__errno_location();
    if(trace) {
        char text[240];snprintf(text,sizeof text,"tid=%ld path=%.80s result=%#x errno=%d handle=%p",
                               syscall(178),name?name:"(null)",result,result_errno,(!result && handle)?*handle:0);
        record("FULL_MEDIA_MOUNT_DEVICE_OPEN_RETURN ",text);
    }
    *__errno_location()=result_errno;
    return result;
}
static void trace_media_rm_sync(const char *phase,unsigned int id,void *message,int result) {
    if(id!=0x80d9016eU || !getenv("MENU_DMM_UNIT_CONFIG") || !message || !real_msg_size)return;
    int saved_errno=*__errno_location();unsigned int n=real_msg_size(message);char text[800];
    if(n && n<=256) {
        const unsigned char *p=message;char raw[513];
        for(unsigned int i=0;i<n;i++)snprintf(raw+2*i,3,"%02x",p[i]);
        snprintf(text,sizeof text,"tid=%ld destination=%#x message=%p bytes=%u transport=%d raw=%s",
                 syscall(178),id,message,n,result,raw);
    } else snprintf(text,sizeof text,"tid=%ld destination=%#x message=%p bytes=%u transport=%d payload_skipped=bounded_256",
                    syscall(178),id,message,n,result);
    record(phase,text);*__errno_location()=saved_errno;
}
static unsigned int issue4_sem_records;
static int issue4_sem_trace_enabled(void *caller) {
    const char *value=getenv("MENU_ISSUE4_SEM_TRACE");
    Dl_info info={0};if(real_dladdr)real_dladdr(caller,&info);
    if(!info.dli_fname)return 0;
    if(strstr(info.dli_fname,"/usr/lib/appFw.so")) {
        unsigned long caller_va=info.dli_fbase && (uintptr_t)caller>=(uintptr_t)info.dli_fbase?
            (unsigned long)((uintptr_t)caller-(uintptr_t)info.dli_fbase):0;
        if(caller_va<0x3000000UL || caller_va>=0x3700000UL)return 0;
    } else if(!strstr(info.dli_fname,"/usr/lib/libObj.so") &&
              !strstr(info.dli_fname,"/usr/lib/libSaveLoadSettings.so") &&
              !strstr(info.dli_fname,"/usr/lib/libosal_udate.so"))return 0;
    return value && value[0]=='1' && !value[1] &&
        __atomic_add_fetch(&issue4_sem_records,1,__ATOMIC_RELAXED)<=256;
}
static void issue4_sem_trace(const char *operation,unsigned int id,unsigned int timeout,
                             int returned,int result,void *caller) {
    Dl_info info={0};if(real_dladdr)real_dladdr(caller,&info);
    int saved_errno=*__errno_location();char text[420];
    snprintf(text,sizeof text,
        "op=%s tid=%ld id=%#x timeout=%#x returned=%u result=%d caller=%p module=%s caller_va=%#lx",
        operation,syscall(178),id,timeout,(unsigned int)returned,result,caller,
        info.dli_fname?info.dli_fname:"unknown",
        info.dli_fbase && (uintptr_t)caller>=(uintptr_t)info.dli_fbase?
            (unsigned long)((uintptr_t)caller-(uintptr_t)info.dli_fbase):0);
    record("ISSUE4_SEM_",text);*__errno_location()=saved_errno;
}
int osal_wai_sem_tmo(unsigned int id,unsigned int timeout) {
    static int (*next)(unsigned int,unsigned int);
    if(!next)next=real_dlsym((void *)-1,"osal_wai_sem_tmo");
    if(!next)__builtin_trap();
    void *caller=__builtin_return_address(0);int trace=issue4_sem_trace_enabled(caller);
    if(trace)issue4_sem_trace("wait_enter",id,timeout,0,0,caller);
    int result=next(id,timeout);
    if(trace)issue4_sem_trace("wait_return",id,timeout,1,result,caller);
    return result;
}
int osal_sig_sem(unsigned int id) {
    static int (*next)(unsigned int);
    if(!next)next=real_dlsym((void *)-1,"osal_sig_sem");
    if(!next)__builtin_trap();
    void *caller=__builtin_return_address(0);int trace=issue4_sem_trace_enabled(caller);
    if(trace)issue4_sem_trace("signal_enter",id,0,0,0,caller);
    int result=next(id);
    if(trace)issue4_sem_trace("signal_return",id,0,1,result,caller);
    return result;
}
static void issue4_saveload_trace(const char *operation,unsigned int type,unsigned int size,
                                  unsigned char result,int returned,void *caller) {
    if(!same_name(getenv("MENU_ISSUE4_SEM_TRACE"),"1"))return;
    int saved_errno=*__errno_location();char text[260];
    snprintf(text,sizeof text,"op=%s tid=%ld type=%#x size=%u returned=%u result=%u caller=%p",
        operation,syscall(178),type,size,(unsigned int)returned,(unsigned int)result,caller);
    record("ISSUE4_SAVELOAD_",text);*__errno_location()=saved_errno;
}
unsigned char _ZN18SaveLoadSettingsIf13requestToReadENS_11RequestTypeEPhjPj(
    unsigned int type,unsigned char *buffer,unsigned int size,unsigned int *out_size) {
    static unsigned char (*next)(unsigned int,unsigned char *,unsigned int,unsigned int *);
    if(!next)next=real_dlsym((void *)-1,"_ZN18SaveLoadSettingsIf13requestToReadENS_11RequestTypeEPhjPj");
    if(!next)__builtin_trap();
    issue4_saveload_trace("read_enter",type,size,0,0,__builtin_return_address(0));
    unsigned char result=next(type,buffer,size,out_size);
    issue4_saveload_trace("read_return",type,size,result,1,__builtin_return_address(0));return result;
}
unsigned char _ZN18SaveLoadSettingsIf14requestToCheckENS_11RequestTypeEPKhjj(
    unsigned int type,const unsigned char *buffer,unsigned int size,unsigned int arg3) {
    static unsigned char (*next)(unsigned int,const unsigned char *,unsigned int,unsigned int);
    if(!next)next=real_dlsym((void *)-1,"_ZN18SaveLoadSettingsIf14requestToCheckENS_11RequestTypeEPKhjj");
    if(!next)__builtin_trap();
    issue4_saveload_trace("check_enter",type,size,0,0,__builtin_return_address(0));
    unsigned char result=next(type,buffer,size,arg3);
    issue4_saveload_trace("check_return",type,size,result,1,__builtin_return_address(0));return result;
}
void _ZN18SaveLoadSettingsIf14requestToWriteENS_11RequestTypeEPKhjj(
    unsigned int type,const unsigned char *buffer,unsigned int size,unsigned int arg3) {
    static void (*next)(unsigned int,const unsigned char *,unsigned int,unsigned int);
    if(!next)next=real_dlsym((void *)-1,"_ZN18SaveLoadSettingsIf14requestToWriteENS_11RequestTypeEPKhjj");
    if(!next)__builtin_trap();
    issue4_saveload_trace("write_enter",type,size,0,0,__builtin_return_address(0));
    next(type,buffer,size,arg3);
    issue4_saveload_trace("write_return",type,size,0,1,__builtin_return_address(0));
}
static void *issue4_condition;
static void issue4_log_current_sequence(void) {
    if(!appfw_base)return;
    const unsigned char *group=(const unsigned char *)(appfw_base+0x910a418UL);
    unsigned long queued=*(const volatile unsigned long *)(group+0x20);
    const unsigned char *current=*(unsigned char *const volatile *)(group+0x88);
    const unsigned char *vptr=0,*typeinfo=0;
    const char *name=0;
    if((uintptr_t)current>=0x100000UL && (uintptr_t)current<0x800000000000UL)
        vptr=*(unsigned char *const volatile *)current;
    if((uintptr_t)vptr>=appfw_base+16UL && (uintptr_t)vptr<appfw_base+0x9200000UL)
        typeinfo=*(unsigned char *const volatile *)(vptr-8);
    if((uintptr_t)typeinfo>=appfw_base && (uintptr_t)typeinfo<appfw_base+0x9200000UL-8)
        name=*(char *const volatile *)(typeinfo+8);
    if((uintptr_t)name<appfw_base || (uintptr_t)name>=appfw_base+0x9200000UL)name=0;
    char text[300];snprintf(text,sizeof text,
        "op=current tid=%ld group=%p current=%p queued=%lu vptr=%p type=%s",
        syscall(178),group,current,queued,vptr,name?name:"unknown");
    record("ISSUE4_CV_",text);
}
void _ZNSt18condition_variable4waitERSt11unique_lockISt5mutexE(void *condition,void *lock) {
    static void (*next)(void *,void *);
    if(!next)next=real_dlsym((void *)-1,"_ZNSt18condition_variable4waitERSt11unique_lockISt5mutexE");
    if(!next)__builtin_trap();
    void *caller=__builtin_return_address(0);
    if(appfw_base && same_name(getenv("MENU_ISSUE4_SEM_TRACE"),"1") &&
       (caller==(void *)(appfw_base+0x2e070b0UL) ||
       caller==(void *)(appfw_base+0x2e071c0UL))) {
        __atomic_store_n(&issue4_condition,condition,__ATOMIC_RELEASE);
        int saved_errno=*__errno_location();char text[180];
        issue4_log_current_sequence();
        snprintf(text,sizeof text,"op=wait tid=%ld condition=%p lock=%p caller_va=%#lx",
            syscall(178),condition,lock,(unsigned long)((uintptr_t)caller-appfw_base));
        record("ISSUE4_CV_",text);*__errno_location()=saved_errno;
    }
    next(condition,lock);
}
void _ZNSt18condition_variable10notify_oneEv(void *condition) {
    static void (*next)(void *);
    if(!next)next=real_dlsym((void *)-1,"_ZNSt18condition_variable10notify_oneEv");
    if(!next)__builtin_trap();
    if(condition && condition==__atomic_load_n(&issue4_condition,__ATOMIC_ACQUIRE)) {
        int saved_errno=*__errno_location();void *caller=__builtin_return_address(0);Dl_info info={0};
        if(real_dladdr)real_dladdr(caller,&info);
        char text[300];snprintf(text,sizeof text,
            "op=notify tid=%ld condition=%p caller=%p base=%p caller_va=%#lx",
            syscall(178),condition,caller,info.dli_fbase,
            info.dli_fbase && (uintptr_t)caller>=(uintptr_t)info.dli_fbase?
                (unsigned long)((uintptr_t)caller-(uintptr_t)info.dli_fbase):0);
        record("ISSUE4_CV_",text);*__errno_location()=saved_errno;
    }
    next(condition);
}
int _ZN3MWF12EventWrapper11SendAndRecvEPviS1_i(void *self,void *data,int bytes,void *reply,int reply_bytes) {
    static int (*next)(void *,void *,int,void *,int);
    int entry_errno=*__errno_location();
    int (*call)(void *,void *,int,void *,int)=__atomic_load_n(&next,__ATOMIC_ACQUIRE);
    if(!call) {
        call=real_dlsym?real_dlsym((void *)-1,"_ZN3MWF12EventWrapper11SendAndRecvEPviS1_i"):0;
        if(!call){record("FULL_MEDIA_MOUNT_FORWARD_MISSING ","MWF::EventWrapper::SendAndRecv");__builtin_trap();}
        __atomic_store_n(&next,call,__ATOMIC_RELEASE);
    }
    const unsigned int *w=data;const unsigned short *h=data;
    int issue4=same_name(getenv("MENU_ISSUE4_SEM_TRACE"),"1") &&
        data && bytes==48 && w[0]>=0x1001 && w[0]<=0x1003;
    if(issue4) {
        char text[180];snprintf(text,sizeof text,"op=mwf_enter tid=%ld cmd=%#x self=%p reply=%p bytes=%d/%d",
            syscall(178),w[0],self,reply,bytes,reply_bytes);
        record("ISSUE4_SAVELOAD_",text);
    }
    int trace=getenv("MENU_DMM_UNIT_CONFIG") && data && bytes==228 && w[0]==0x1000 && h[2]==3 && h[3]==0xcc && w[6]==0x1000;
    if(trace) {
        char text[180];snprintf(text,sizeof text,"tid=%ld self=%p data=%p bytes=%d media=%#x reply=%p reply_bytes=%d",
                               syscall(178),self,data,bytes,w[6],reply,reply_bytes);
        record("FULL_MEDIA_MOUNT_CONFIG_QUERY_ENTER ",text);
    }
    *__errno_location()=entry_errno;
    int result=call(self,data,bytes,reply,reply_bytes),result_errno=*__errno_location();
    if(issue4) {
        char text[180];snprintf(text,sizeof text,"op=mwf_return tid=%ld cmd=%#x result=%d status=%#x",
            syscall(178),w[0],result,w[2]);
        record("ISSUE4_SAVELOAD_",text);
    }
    if(trace) {
        char raw[129],text[300];const unsigned char *p=data;
        for(unsigned int i=0;i<64;i++)snprintf(raw+2*i,3,"%02x",p[i]);
        snprintf(text,sizeof text,"tid=%ld self=%p data=%p result=%#x errno=%d business=%#x config_valid_byte=%u raw_first64=%s",
                 syscall(178),self,data,(unsigned int)result,result_errno,w[5],p[28],raw);
        record("FULL_MEDIA_MOUNT_CONFIG_QUERY_RETURN ",text);
    }
    *__errno_location()=result_errno;
    return result;
}
static void native_face_sdk_observation(unsigned int stage,unsigned int id,void *message,unsigned int bytes,int result,void *caller) {
    if(!functional_camera_enabled || id!=0x02820746u)return;
    int saved_errno=*__errno_location();Dl_info info={0};
    if(real_dladdr && caller)real_dladdr(caller,&info);
    char raw[97]={0},text[600];unsigned int sampled=0;
    if(message && bytes==48 && (stage==2 || stage==3)) {
        const unsigned char *p=message;
        for(unsigned int i=0;i<48;i++)snprintf(raw+2*i,3,"%02x",p[i]);
        sampled=48;
    }
    snprintf(text,sizeof text,
        "pid=%d tid=%ld stage=%u destination=%#x message=%p bytes=%u actual_rc=%d actual_rc_defined=%u caller_pc=%p library_base=%p caller_va=%#lx sampled=%u raw=%s kernel_result_defined=%u observation_only=1 source_memory_ready=0 native_pin=0 physical_verified=0 capture_verified=0",
        getpid(),syscall(178),stage,id,message,bytes,result,(unsigned int)(stage!=2),caller,info.dli_fbase,
        info.dli_fbase && (uintptr_t)caller>=(uintptr_t)info.dli_fbase?(unsigned long)((uintptr_t)caller-(uintptr_t)info.dli_fbase):0,
        sampled,raw,(unsigned int)(stage==3 && result==0 && sampled==48));
    record("FUNCTIONAL_FACE_DMM_SDK_OBSERVATION ",text);*__errno_location()=saved_errno;
}
/* UPM diagnostic fixture: unsupported layouts always use the original transport. */
static int upm_diagnostic_match(unsigned int id, const void *message, unsigned int bytes, int sync) {
    const unsigned char *p=message;
    unsigned int mid;
    if(!p || bytes<4)return 0;
    mid=(unsigned int)p[0]|((unsigned int)p[1]<<8)|((unsigned int)p[2]<<16)|((unsigned int)p[3]<<24);
    if(sync) {
        return (id==0x80924127u && mid==0x00920111u && bytes==40) ||
            (id==0x80920901u && (mid==3u || mid==4u) && bytes==20) ||
            (id==0x80924220u && (mid==0x00920118u || mid==0x00920202u) && bytes==16) ||
            (id==0x80924222u && mid==0x00920118u && bytes==16) ||
            (id==0x80924223u && mid==0x00920112u && bytes==8) ||
            (id==0x809243d8u && mid==0x00920112u && bytes==36) ||
            (id==0x809245dcu && mid==0x00920112u && bytes==12);
    }
    return (id==0x80920021u && mid==0x0092016eu && bytes==16) ||
        (id==0x80920572u && (mid==0x00920114u || mid==0x00920117u || mid==0x0092011fu) && bytes==16) ||
        (id==0x80920860u && (mid==0x00920112u || mid==0x00920138u) && bytes==8) ||
        (id==0x80920871u && mid==2u && bytes==208) ||
        (id==0x809208d0u && mid==0x00920112u && bytes==8);
}
static int upm_diagnostic_enabled(void) {
    return !getenv("MENU_OBSERVE_SELFTEST") &&
        same_name(getenv("MENU_VIRTUAL_UPM_PROFILE"),"diagnostic-v1");
}
int osal_snd_sync_msg(unsigned int id, void *message) {
    audit_cp_background_input(id,message,"sync",__builtin_return_address(0));
    if (upm_diagnostic_enabled() && real_msg_size && message &&
        upm_diagnostic_match(id,message,real_msg_size(message),1)) {
        unsigned int bytes=(real_msg_size&&message)?real_msg_size(message):0; unsigned int mid=0;
        if(bytes>=4&&message){const unsigned char*w=message;mid=(unsigned)w[0]|((unsigned)w[1]<<8)|((unsigned)w[2]<<16)|((unsigned)w[3]<<24);}
        /* The boot-info consumer rejects zero; 1 is a synthetic diagnostic fixture,
           not an identified or physically verified power-on response. */
        unsigned int boottype = 0;
        if (message && bytes>=8) {
            unsigned int *w=(unsigned int *)message;
            boottype = (mid==0x00920111u) ? 1u : 0u;
            if (mid==0x00920111u) {
                /* Diagnostic fixture only: the original reply fields are not yet reconstructed. */
                unsigned int words = bytes/4;
                for (unsigned int k=1;k<words;k++) w[k]=1u;
                w[1]=1u;
            } else {
                w[1]=boottype;
                for (unsigned int i=8;i<bytes;i++) ((unsigned char *)message)[i]=0;
            }
        }
        { char t[150];
          snprintf(t,sizeof t,"dst=0x%08x msg=0x%08x bytes=%u virtual_reply=%u physical_compatible=0",id,mid,bytes,boottype);
          record("POWER_UPM_SYNC ",t); }
        return 0;
    }
    if (!real_send_sync) __builtin_trap();
    if(functional_camera_enabled && id==0x02820746u && message && real_msg_size) {
        int saved_errno=*__errno_location();
        native_face_sdk_observation(2,id,message,real_msg_size(message),0,__builtin_return_address(0));
        *__errno_location()=saved_errno;
    }
    trace_media_mount_sync("FULL_MEDIA_MOUNT_ENTER ",id,message,0);
    trace_media_rm_sync("FULL_MEDIA_MOUNT_RM_SYNC_ENTER ",id,message,0);
    /* appFw's own logger (0x367fa80 / 0x36804c8) ships "%4X %s %s" text to SID 0x008f013a and
       0x008f013a only stores it in the guest ulog. Mirror the text to the console so the firmware's
       own lines (sequence_boot::run, boot_factor, out_result, ...) survive a guest abort. Read-only. */
    if (id == 0x008f013a && message && real_msg_size) {
        unsigned int size = real_msg_size(message);
        if (size > 2) {
            const char *text = (const char *)message + 2;
            char line[72];
            unsigned int n = 0, limit = size - 2;
            if (limit > sizeof line - 1) limit = sizeof line - 1;
            while (n < limit && text[n]) { line[n] = text[n]; ++n; }
            line[n] = 0;
            if (n) record("APPLOG ", line);
        }
    }
    if (id == 0x004b024e) {
        char probe[128];
        unsigned int probe_size = real_msg_size && message ? real_msg_size(message) : 0;
        snprintf(probe, sizeof probe, "tid=%ld bytes=%u word0=%#x source=%#x caller=%p",
                 syscall(178), probe_size, message ? *(const unsigned int *)message : 0,
                 (real_get_source && message) ? real_get_source(message) : 0,
                 __builtin_return_address(0));
        record("VERSION_TRANSPORT_HIT ", probe);
        int serviced = version_transport_reply(id, message);
        if (!serviced) return 0;
    }
    if (0 && id == 0x80924127 && message && real_msg_size && real_msg_size(message) >= 40) {
        /* Sensor GetInh/GetState sync query {0x92,0x111} (or sibling subcodes).
           Reply all-zero: status 0, no inhibit flags, no state — the same shape
           a real sensor returns when nothing inhibits the indicator. */
        unsigned int request = *(const unsigned int *)message;
        char text[140];
        snprintf(text, sizeof text, "tid=%ld request=%#x source=%#x caller=%p",
                 syscall(178), request,
                 real_get_source ? real_get_source(message) : 0, __builtin_return_address(0));
        record("SENSOR_GETINH_REQUEST ", text);
        for (unsigned int i = 4; i < 40; ++i) ((unsigned char *)message)[i] = 0;
        if (!__atomic_fetch_add(&sensor_service_count, 1, __ATOMIC_RELAXED))
            record("SENSOR_GETINH_SERVICE ", "first 0x80924127 reply: all-zero 40-byte sensor state");
        return 0;
    }
    if (0 && id == 0x003e014d && message && real_msg_size && real_msg_size(message) >= 8) {
        /* backup_sync_msg reads only the reply status word at +4 (libbackup+0x1ae8).
           Reply success so the after-UUD settings sync can complete instead of
           retrying forever against the absent CP backup queue. Sparse logging:
           the daemon issues tens of thousands of these per run. */
        unsigned int n = __atomic_fetch_add(&backup_service_count, 1, __ATOMIC_RELAXED);
        if (n < 5 || (n % 5000) == 0) {
            char text[140];
            snprintf(text, sizeof text, "tid=%ld n=%u bytes=%u cmd=%#x source=%#x caller=%p",
                     syscall(178), n + 1, real_msg_size(message), ((const unsigned int *)message)[2],
                     real_get_source ? real_get_source(message) : 0, __builtin_return_address(0));
            record("BACKUP_SYNC_REQUEST ", text);
        }
        ((unsigned int *)message)[1] = 0;  /* reply status at +4: success */
        if (!n) record("BACKUP_SYNC_SERVICE ", "first 0x3e014d reply: status 0 (writes acknowledged, no CP storage)");
        return 0;
    }
    int version = id == 0x004b024e && message && real_msg_size && real_msg_size(message) >= 10 && *(unsigned int *)message == 5;
    if (!version && message && real_msg_size) {
        unsigned int size = real_msg_size(message);
        unsigned int code = size >= 4 ? ((const unsigned short *)message)[1] : 0;
        char text[170];
        snprintf(text, sizeof text, "tid=%ld dest=%#x code=%#x bytes=%u source=%#x caller=%p",
                 syscall(178), id, code, size,
                 real_get_source ? real_get_source(message) : 0, __builtin_return_address(0));
        record("SND_SYNC_OTHER ", text);
    }
    int result = real_send_sync(id, message);
    if(functional_camera_enabled && id==0x02820746u && message && real_msg_size) {
        int saved_errno=*__errno_location();
        native_face_sdk_observation(3,id,message,real_msg_size(message),result,__builtin_return_address(0));
        *__errno_location()=saved_errno;
    }
    trace_media_mount_sync("FULL_MEDIA_MOUNT_RETURN ",id,message,result);
    trace_media_rm_sync("FULL_MEDIA_MOUNT_RM_SYNC_RETURN ",id,message,result);
    if (version) {
        const unsigned short *p = message;
        char text[120];
        snprintf(text, sizeof text, "transport=%d status=%u major=%u minor=%u source=original provider/dat4", result, p[2], p[3], p[4]);
        record("CURRENT_VERSION_RESULT ", text);
    }
    return result;
}
static unsigned int capture_dmm_creator(unsigned long first,unsigned long caller,unsigned int sample) {
    int saved_errno=*__errno_location(),fd=open("/proc/self/mem",0);
    unsigned long fp=first,returns[4]={0};unsigned int count=0,caller_matches=0;
    for(unsigned int depth=0;fd>=0 && depth<8;depth++) {
        unsigned long words[2];
        if(first<0x10000UL || fp<first || fp-first>0x40000UL || fp%16 ||
           fp>0x800000000000UL-sizeof words || pread(fd,words,sizeof words,(long)fp)!=(long)sizeof words)break;
        unsigned long lr=words[1];
        unsigned int in_app=appfw_base && lr>=appfw_base && lr-appfw_base<0x51a6cffUL;
        if(depth<4)returns[depth]=in_app?lr-appfw_base:0;
        if(!depth)caller_matches=lr==caller;
        char text[280];
        snprintf(text,sizeof text,"sample=%u tid=%ld depth=%u fp=%#lx lr=%#lx appFw_offset=%#lx in_appFw=%u caller_matches=%u frame_candidate_only=1",
            sample,syscall(178),depth,fp,lr,in_app?lr-appfw_base:0,in_app,caller_matches);
        record("DMM_ALLOC_FRAME ",text);count++;
        if(words[0]<=fp)break;
        fp=words[0];
    }
    if(fd>=0)close(fd);
    unsigned int creator=caller_matches?dmm_speech_initial_creator(returns,count<4?count:4):0;
    char text[220];snprintf(text,sizeof text,"sample=%u tid=%ld frames=%u caller_matches=%u creator_kind=%u gate_admission_unchanged=1",
        sample,syscall(178),count,caller_matches,creator);
    record("DMM_ALLOC_CREATOR ",text);*__errno_location()=saved_errno;return creator;
}
static int dmm_send(void *request,unsigned long caller,unsigned long frame) {
    if (!real_allocate_msg || !real_free_msg || !real_get_source || !real_set_source || !real_msg_size || !real_send_msg)
        return -1021;
    unsigned int source = real_get_source(request);
    if (!source) return -1024;
    unsigned int creator=0,sample=0;
    if(vef_path_enabled && ((const unsigned short *)request)[0]==0x20) {
        static unsigned int allocation_traces;
        sample=__atomic_add_fetch(&allocation_traces,1,__ATOMIC_RELAXED);
        if(sample && sample<=16)creator=capture_dmm_creator(frame,caller,sample);
    }
    Dl_info caller_info={0};int saved_errno=*__errno_location();
    if(real_dladdr)real_dladdr((void *)caller,&caller_info);
    *__errno_location()=saved_errno;
    void *reply = 0;
    int result = real_allocate_msg(source, &reply, 40, 1);
    if (result) return result;
    pthread_mutex_lock(cap_lock);
    struct dmm_service previous = dmm;
    result = dmm_service_reply(&dmm, request, real_msg_size(request), reply);
    unsigned int handle = 0, size = 0;
    unsigned long long address = 0;
    int status = -1024;
    if (!result) {
        handle = ((unsigned int *)reply)[3]; size = ((unsigned int *)reply)[8];
        address = ((unsigned long long *)reply)[3]; status = ((short *)reply)[1];
        if(((const unsigned short *)request)[0]==0x20 && !status && (handle&0x3ff)<2 &&
           dmm.slots[handle&0x3ff].allocated && dmm.slots[handle&0x3ff].handle==handle)
            dmm.slots[handle&0x3ff].creator_kind=creator;
    }
    if (!result) {
        real_set_source(reply, 0x9061003c);
        result = real_send_msg(source, reply);
    }
    if (result) dmm = previous;
    char text[700];
    snprintf(text, sizeof text, "pid=%d tid=%ld source=%#x op=%#x transport=%d status=%d handle=%#x address=%#llx size=%#x slots=%d/%d opens=%u/%u caller=%s+%#lx caller_raw=%#lx sample=%u creator_kind=%u allocation_count=%llu lifecycle_changed=%u slot_epochs=%llu/%llu slot_creators=%u/%u",
             getpid(),syscall(178),source, ((unsigned short *)request)[0], result,
             status, handle, address, size, dmm.slots[0].allocated, dmm.slots[1].allocated,
             dmm.slots[0].open_count, dmm.slots[1].open_count,
             caller_info.dli_fname?caller_info.dli_fname:"unknown",
             caller_info.dli_fbase?caller-(unsigned long)caller_info.dli_fbase:0,caller,
             sample,creator,dmm.allocations,dmm.lifecycle_changed,
             dmm.slots[0].allocation_epoch,dmm.slots[1].allocation_epoch,
             dmm.slots[0].creator_kind,dmm.slots[1].creator_kind);
    record("DMM_SERVICE ", text);
    if ((((const unsigned short *)request)[0] == 0x20 && ((const unsigned int *)request)[1] == 0x62a) ||
        (((const unsigned short *)request)[0] != 0x20 && (((const unsigned int *)request)[2] & 0x3ff) == DMM_LUT_INDEX)) {
        snprintf(text, sizeof text, "tid=%ld unit=0x62a transport=%d status=%d handle=%#x address=%#llx bytes=%#x allocated=%d opens=%u allocation_count=%llu lifecycle_changed=%u original_cp_executed=0 capture_verified=0",
                 syscall(178), result, status, handle, address, size, dmm.lut_slot.allocated,
                 dmm.lut_slot.open_count, dmm.lut_allocations, dmm.lut_lifecycle_changed);
        record("DMM_LUT_SERVICE ", text);
    }
    pthread_mutex_unlock(cap_lock);
    if (result) { real_free_msg(source, reply); return result; }
    real_free_msg(0x9061003c, request);
    return 0;
}
static int hdmi_video_backup_read(unsigned int key,void *out,unsigned int capacity,unsigned int *length) {
    if((key>>16)==0x009a || key==0x010704fd) {
        int saved_errno=*__errno_location(),fd=open("/seed-backup.bin",0);
        if(length)*length=0;
        int rc=fd<0?-1021:full_hdmi_public_backup_read(fd,key,out,capacity,length);
        if(fd>=0 && close(fd))rc=-1021;
        char text[320];snprintf(text,sizeof text,
            "pid=%d tid=%ld key=%#x capacity=%u stored_bytes=%u rc=%d source=pinned-public-CP-bank bank_offset=0xed000 AP_runtime_value_claimed=0 verified_absent=%u capture_verified=0",
            getpid(),syscall(178),key,capacity,length?*length:0,rc,(unsigned int)(rc==1));
        record("FULL_HDMI_VIDEO_BACKUP_READ ",text);*__errno_location()=saved_errno;return rc;
    }
    int saved_errno=*__errno_location(),size=-1,read_rc=-1,size_errno=0,read_errno=0,rc=-1021;
    unsigned int copied=0;const char *reason="invalid-arguments-or-missing-API";
    if(length)*length=0;
    if(length && (!capacity || out) && capacity<=0x7fffffffU && real_backup_get_datasize && real_backup_nread) {
        *__errno_location()=0;size=real_backup_get_datasize(key);size_errno=*__errno_location();
        if(size<0)reason="size-error-not-verified-absence";
        else {
            *length=(unsigned int)size;copied=*length<capacity?*length:capacity;
            if(!copied){rc=0;reason="present-no-copy";}
            else {
                *__errno_location()=0;read_rc=real_backup_nread(key,out,(int)copied);read_errno=*__errno_location();
                if(read_rc==(int)copied){rc=0;reason="bounded-read-complete";}
                else reason=read_rc<0?"read-error":"short-or-invalid-read";
            }
        }
    }
    char text[360];snprintf(text,sizeof text,
        "pid=%d tid=%ld key=%#x capacity=%u stored_bytes=%d copy_bytes=%u read_rc=%d size_errno=%d read_errno=%d rc=%d reason=%s verified_absent=0 private_bytes_logged=0 capture_verified=0",
        getpid(),syscall(178),key,capacity,size,copied,read_rc,size_errno,read_errno,rc,reason);
    record("FULL_HDMI_VIDEO_BACKUP_READ ",text);*__errno_location()=saved_errno;return rc;
}
static int tracked_native_reserve_resources(int adf) {
    static const char *const prefixes[]={
        "FULL_VEF","FULL_ADF_PROC","FULL_ADF_SET_INPUT","FULL_ADF_SET_OUTPUT","FULL_BB_SET_MODE",
        "FULL_IMAGING_PIN_CONNECT","FULL_IMAGING_CONTROL_CONNECT","FULL_IMAGING_ADF_CONNECT",
        "FULL_INFRABB_VEF_CONNECT","FULL_INFRABB_VEF_CONTROL_CONNECT","FULL_VEF_PINMEM_INPUT_CONNECT",
        "FULL_VEF_PINMEM_CONTROL_CONNECT","FULL_SCALAR_CONNECT","FULL_ADF_CONNECT","FULL_PINMEM_DRAWINFO_CONNECT",
        "FULL_PINMEM_HDMI_VIDEO_CONNECT","FULL_PINMEM_OSD_CONNECT","FULL_ADF_HDMI_AUDIO_CONNECT",
        "NATIVE_CP302C_NOCONVERT","NATIVE_CP_NOTIFICATION","NATIVE_CP_CAPTURE_FORMAT_DIAGNOSTIC",
        "NATIVE_CP_STARTUP_DIAGNOSTIC","NATIVE_CP_EE_DIAGNOSTIC","NATIVE_CP_MOVIE_FORMAT_DIAGNOSTIC","NATIVE_CP_STATE_PUBLICATION",
        "FUNCTIONAL_CAMERA_CONTROL","FUNCTIONAL_VDF_PATH","FUNCTIONAL_CP_ZOOM","FUNCTIONAL_HISTOGRAM","FUNCTIONAL_BACKGROUND_START",
        "FUNCTIONAL_STILL_FORMAT","FUNCTIONAL_STARTUP_CONTROL","FUNCTIONAL_CAPTURE","FUNCTIONAL_CP_PARAMETER_BANK","FUNCTIONAL_CP_CRANK_CONTROL","FUNCTIONAL_CP_MOVIE_FORMAT","FUNCTIONAL_CP_OU_CRANK_CONTROL","FUNCTIONAL_BB_TIMECODE"};
    if(adf<0 || (unsigned int)adf>=sizeof prefixes/sizeof prefixes[0] || !prefixes[adf])return -1021;
    const char *prefix=prefixes[adf];char tag[100];
    if(adf==37 && __atomic_load_n(&functional_bb_timecode_control_used,__ATOMIC_ACQUIRE)) {
        struct full_bb_timecode_snapshot timecode={0};full_bb_timecode_control_snapshot(&timecode);
        if(timecode.command==0x0409u || timecode.command==0x040au)prefix="FUNCTIONAL_BB_TIMECODE_PRESET";
    }
    if(adf!=37 && __atomic_load_n(&functional_bb_timecode_control_used,__ATOMIC_ACQUIRE)) {
        struct full_bb_timecode_snapshot timecode={0};full_bb_timecode_control_snapshot(&timecode);
        if(timecode.owner_pid!=getpid() || !timecode.initialized || timecode.busy || timecode.guard_held ||
           timecode.faults || timecode.inflight || timecode.pending_commit || timecode.retained_request ||
           timecode.live_reply || timecode.retained_reply || timecode.retained_cleanup) {
            snprintf(tag,sizeof tag,"%s_RESOURCES_REFUSED ",prefix);
            record(tag,"functional_bb_timecode_control_live_or_faulted=1 capture_verified=0");return -ENODATA;
        }
    }
    if(adf!=36 && __atomic_load_n(&functional_cp_ou_crank_control_used,__ATOMIC_ACQUIRE)) {
        struct native_functional_camera_ou_crank_snapshot ou={0};
        native_functional_camera_ou_crank_snapshot(&ou);
        if(ou.owner_pid!=getpid() || !ou.initialized || ou.busy || ou.guard_held || ou.guard_fault || ou.faults ||
           ou.retained_request || ou.releasing || (ou.owned && !ou.complete)) {
            snprintf(tag,sizeof tag,"%s_RESOURCES_REFUSED ",prefix);
            record(tag,"functional_cp_ou_crank_control_live_or_faulted=1 capture_verified=0");return -ENODATA;
        }
    }
    if(adf!=35 && __atomic_load_n(&functional_cp_movie_format_used,__ATOMIC_ACQUIRE)) {
        struct native_functional_camera_movie_format_snapshot movie={0};
        native_functional_camera_movie_format_snapshot(&movie);
        if(movie.owner_pid!=getpid() || !movie.initialized || movie.busy || movie.guard_held || movie.faults ||
           movie.retained_request || movie.retained_reply || movie.request_releasing || movie.reply_releasing ||
           movie.reply_inspecting || movie.send_inflight || (movie.owned && !movie.complete)) {
            snprintf(tag,sizeof tag,"%s_RESOURCES_REFUSED ",prefix);
            record(tag,"functional_cp_movie_format_live_or_faulted=1 capture_verified=0");return -ENODATA;
        }
    }
    if(adf!=34 && __atomic_load_n(&functional_cp_crank_control_used,__ATOMIC_ACQUIRE)) {
        struct native_functional_camera_crank_snapshot crank={0};
        native_functional_camera_crank_snapshot(&crank);
        if(crank.owner_pid!=getpid() || !crank.initialized || crank.busy || crank.guard_held || crank.faults ||
           crank.retained_request || crank.retained_reply || crank.request_releasing || crank.reply_releasing ||
           crank.reply_inspecting || crank.send_inflight || (crank.owned && !crank.complete)) {
            snprintf(tag,sizeof tag,"%s_RESOURCES_REFUSED ",prefix);
            record(tag,"functional_cp_crank_control_live_or_faulted=1 capture_verified=0");return -ENODATA;
        }
    }
    if(adf!=33 && __atomic_load_n(&functional_cp_parameter_bank_used,__ATOMIC_ACQUIRE)) {
        struct native_functional_camera_parameter_snapshot bank={0};
        native_functional_camera_parameter_snapshot(&bank);
        if(bank.owner_pid!=getpid() || !bank.initialized || bank.busy || bank.guard_held || bank.faults ||
           bank.releasing || bank.retained_request || (bank.owned && !bank.request_freed)) {
            snprintf(tag,sizeof tag,"%s_RESOURCES_REFUSED ",prefix);
            record(tag,"functional_cp_parameter_bank_live_or_faulted=1 capture_verified=0");return -ENODATA;
        }
    }
    if(adf!=31 && __atomic_load_n(&functional_startup_control_used,__ATOMIC_ACQUIRE)) {
        struct functional_startup_control_snapshot startup={0};functional_startup_control_snapshot(&startup);
        if(startup.owner_pid!=getpid() || !startup.initialized || startup.busy || startup.guard_held || startup.faults ||
           startup.retained || (startup.requests && !startup.ap_consumed)) {
            snprintf(tag,sizeof tag,"%s_RESOURCES_REFUSED ",prefix);
            record(tag,"functional_startup_control_live_or_faulted=1 capture_verified=0");return -ENODATA;
        }
    }
    if(adf!=30 && __atomic_load_n(&functional_still_format_used,__ATOMIC_ACQUIRE)) {
        struct functional_still_format_snapshot format={0};functional_still_format_snapshot(&format);
        if(format.owner_pid!=getpid() || !format.initialized || format.busy || format.guard_held || format.faults ||
           format.retained || (format.requests && !format.ap_consumed)) {
            snprintf(tag,sizeof tag,"%s_RESOURCES_REFUSED ",prefix);
            record(tag,"functional_still_format_live_or_faulted=1 capture_verified=0");return -ENODATA;
        }
    }
    /* Only prior owners are inspected; current endpoint callbacks need no private lock. */
    if(adf>=2) {
        struct full_adf_proc_snapshot procSnapshot={0};
        struct full_adf_set_input_snapshot inputSnapshot={0};
        struct full_adf_set_output_snapshot outputSnapshot={0};
        full_adf_proc_snapshot(&procSnapshot);
        int prior_idle=procSnapshot.owner_pid==getpid() && procSnapshot.configured &&
            procSnapshot.clean_completion==1 && procSnapshot.ap_consumed==1 &&
            procSnapshot.request_freed==1 && procSnapshot.reply_freed==1 &&
            !procSnapshot.busy && !procSnapshot.worker_active && !procSnapshot.guard_held &&
            !procSnapshot.faults && !procSnapshot.pending_config && !procSnapshot.queued_config &&
            !procSnapshot.source5_pending && !procSnapshot.live_reply &&
            !procSnapshot.retained_request && !procSnapshot.retained_reply && !procSnapshot.retained_cleanup;
        if(adf>=3) {
            full_adf_set_input_snapshot(&inputSnapshot);
            prior_idle=prior_idle && inputSnapshot.owner_pid==getpid() && inputSnapshot.configured &&
                inputSnapshot.clean_completion==1 && inputSnapshot.ap_consumed==1 &&
                inputSnapshot.request_freed==1 && inputSnapshot.reply_freed==1 &&
                !inputSnapshot.busy && !inputSnapshot.worker_active && !inputSnapshot.guard_held &&
                !inputSnapshot.faults && !inputSnapshot.pending_config && !inputSnapshot.digital_pending &&
                !inputSnapshot.live_reply && !inputSnapshot.retained_request &&
                !inputSnapshot.retained_reply && !inputSnapshot.retained_cleanup;
        }
        if(adf>=4) {
            full_adf_set_output_snapshot(&outputSnapshot);
            prior_idle=prior_idle && outputSnapshot.owner_pid==getpid() && outputSnapshot.configured &&
                outputSnapshot.clean_completion==1 && outputSnapshot.ap_consumed==1 &&
                outputSnapshot.request_freed==1 && outputSnapshot.reply_freed==1 &&
                !outputSnapshot.busy && !outputSnapshot.worker_active && !outputSnapshot.guard_held &&
                !outputSnapshot.faults && !outputSnapshot.retained_request && !outputSnapshot.live_reply &&
                !outputSnapshot.retained_reply && !outputSnapshot.retained_cleanup;
        }
        char text[500];snprintf(text,sizeof text,
            "pid=%d tid=%ld accepted=%u proc_ap_consumed=%u input_ap_consumed=%u output_ap_consumed=%u output_faults=%u current_request_retained_expected=1 capture_verified=0",
            getpid(),syscall(178),(unsigned int)prior_idle,procSnapshot.ap_consumed,inputSnapshot.ap_consumed,
            outputSnapshot.ap_consumed,outputSnapshot.faults);
        snprintf(tag,sizeof tag,"%s_RESOURCE_DEPENDENCIES ",prefix);record(tag,text);
        if(!prior_idle)return -1021;
    }
    int rc=full_vef_resources_lock();
    if(rc) {
        snprintf(tag,sizeof tag,"%s_RESOURCES_FAULT ",prefix);record(tag,"process-owner-or-resource-lock-refused");
        return rc;
    }
    struct full_vef_resource_snapshot resources={0};
    long speech_read_before=-1,speech_read_after=-1;
    unsigned long speech_address=appfw_base+0x5f66b08UL;
    resources.appfw_base=appfw_base;resources.speech_address=speech_address;
    int speech_fd=appfw_base>=0x10000UL && appfw_base<0x7ff0000000UL?open("/proc/self/mem",0):-1;
    if(speech_fd>=0)speech_read_before=pread(speech_fd,resources.speech_before,sizeof resources.speech_before,(long)speech_address);
    pthread_mutex_lock(cap_lock);
    resources.dmm_enabled=dmm_enabled;resources.dmm=dmm;
    pthread_mutex_unlock(cap_lock);
    pin_control_snapshot(&resources.control);
    full_pin_connection_snapshot(&resources.connection);
    full_vef_snapshot(&resources.vef);
    full_pinmem_snapshot(&resources.pinmem);
    if(speech_fd>=0) {
        speech_read_after=pread(speech_fd,resources.speech_after,sizeof resources.speech_after,(long)speech_address);
        close(speech_fd);
    }
    resources.speech_read_before=speech_read_before;resources.speech_read_after=speech_read_after;
    char speech_hex_before[0x121]={0},speech_hex_after[0x121]={0},speech_text[950];
    if(speech_read_before==sizeof resources.speech_before)
        for(unsigned int i=0;i<sizeof resources.speech_before;i++)snprintf(speech_hex_before+2*i,3,"%02x",resources.speech_before[i]);
    if(speech_read_after==sizeof resources.speech_after)
        for(unsigned int i=0;i<sizeof resources.speech_after;i++)snprintf(speech_hex_after+2*i,3,"%02x",resources.speech_after[i]);
    snprintf(speech_text,sizeof speech_text,
        "pid=%d tid=%ld appfw_base=%#lx table_va=0x5f66b08 address=%#lx bytes=144 reads=%ld/%ld unchanged=%u atomic_snapshot=0 raw_before=%s raw_after=%s ownership_verified=0",
        getpid(),syscall(178),appfw_base,speech_address,speech_read_before,speech_read_after,
        (unsigned int)(speech_read_before==sizeof resources.speech_before && speech_read_after==sizeof resources.speech_after &&
                       !memcmp(resources.speech_before,resources.speech_after,sizeof resources.speech_before)),speech_hex_before,speech_hex_after);
    snprintf(tag,sizeof tag,"%s_RESOURCES_TTS_TABLE ",prefix);record(tag,speech_text);
    /* Only edge11 may resume its own canonical S7=2/P0=0 pending lease.
     * Normalize the pending bit on the guard copy; the endpoint rechecks the
     * complete saved registries under this reservation before doing work. */
    unsigned int owned_pending=0;
    if(adf==15) {
        struct full_pinmem_hdmi_video_connection_snapshot video={0};
        struct full_vef_snapshot peer={0};
        static const unsigned int source_key[4]={4,2,0,FULL_PINMEM_CP},peer_key[4]={4,1,0,FULL_HDMI_PIN_CP};
        full_pinmem_hdmi_video_connection_snapshot(&video);full_hdmi_pin_snapshot(&peer);
        owned_pending=video.connection.owner_pid==getpid() && video.connection.initialized &&
            video.connection.started && video.connection.native_guarded && video.connection.busy &&
            !video.connection.guard_held && !video.connection.faults && video.request_owned && video.progressing &&
            video.source_gate_known && !video.source_gate && video.source_history_known &&
            video.peer_waiting && !video.peer_ready && video.connection.pending_event6==1 &&
            video.connection.event6_enqueued==1 && !video.connection.event6_consumed && !video.connection.event6_inflight &&
            video.connection.context_kind==2 && video.connection.phase==1 && video.connection.wait_primary==6 &&
            !video.connection.wait_secondary && video.connection.keep_pending==1 &&
            video.connection.retained_request && video.connection.event6_answer && video.connection.event6_body &&
            !video.connection.retained_cleanup && !video.connection.live_reply && !video.connection.queued &&
            !video.connection.releasing_reply && video.connection.retained_messages==1 &&
            resources.pinmem.pending==1 && resources.pinmem.pins[7].state==2 &&
            !memcmp(resources.pinmem.pins[7].self,source_key,sizeof source_key) &&
            !memcmp(resources.pinmem.pins[7].peer,peer_key,sizeof peer_key) &&
            peer.initialized && peer.owner_sid==FULL_HDMI_PIN_CP && peer.registry_objects==2 &&
            !peer.faults && !peer.pending && !peer.live_replies && !peer.retained_request && !peer.retained_reply &&
            !peer.pins[0].state && !memcmp(peer.pins[0].self,peer_key,sizeof peer_key) &&
            !memcmp(peer.pins[0].peer,source_key,sizeof source_key);
    }
    struct full_vef_resource_snapshot admissibility=resources;
    if(owned_pending)admissibility.pinmem.pending=0;
    unsigned int dmm_domain=full_vef_resource_dmm_domain(&resources);
    int admissible=full_vef_resources_admissible(&admissibility) &&
        (adf<3 || dmm_domain==FULL_VEF_DMM_SPEECH_INITIAL);
    char text[1400];
    snprintf(text,sizeof text,
        "tid=%ld accepted=%u dmm_enabled=%u dmm_bound=%u dmm_slots=%d/%d dmm_opens=%u/%u dmm_handles=%#x/%#x dmm_generations=%u/%u dmm_epochs=%llu/%llu dmm_creators=%u/%u dmm_allocation_count=%llu dmm_lifecycle_changed=%u dmm_domain=%u foreign_speech_kept=%u data_frozen=0 control_bound=%u control_live=%u control_faults=%u allocations=%llu releases=%llu connection_started=%u connections=%llu format_pending=%u blocked=%u format_consumed=%u buffer_released=%u connection_reply_frees=%llu connection_faults=%u vef_init=%u vef_owner=%#x vef_objects=%u vef_pending=%u vef_live=%u vef_retained=%u vef_faults=%u pinmem_init=%u pinmem_owner=%#x pinmem_objects=%u pinmem_pending=%u pinmem_live=%u pinmem_retained=%u pinmem_faults=%u global_dmm_idle_verified=0 original_cp_executed=0 capture_verified=0",
        syscall(178),(unsigned int)admissible,resources.dmm_enabled,
        (unsigned int)(resources.dmm.memory!=0 && resources.dmm.physical==DMM_TEST_PHYSICAL),
        resources.dmm.slots[0].allocated,resources.dmm.slots[1].allocated,
        resources.dmm.slots[0].open_count,resources.dmm.slots[1].open_count,
        resources.dmm.slots[0].handle,resources.dmm.slots[1].handle,
        resources.dmm.slots[0].generation,resources.dmm.slots[1].generation,
        resources.dmm.slots[0].allocation_epoch,resources.dmm.slots[1].allocation_epoch,
        resources.dmm.slots[0].creator_kind,resources.dmm.slots[1].creator_kind,
        resources.dmm.allocations,resources.dmm.lifecycle_changed,dmm_domain,
        (unsigned int)(dmm_domain==FULL_VEF_DMM_SPEECH_INITIAL),
        resources.control.bound,resources.control.live,resources.control.faults,
        resources.control.allocations,resources.control.releases,
        resources.connection.started,resources.connection.connections,resources.connection.format_pending,
        resources.connection.blocked_requests,resources.connection.format_consumed,resources.connection.buffer_released,
        resources.connection.native_reply_frees,resources.connection.faults,
        resources.vef.initialized,resources.vef.owner_sid,resources.vef.registry_objects,
        resources.vef.pending,resources.vef.live_replies,
        (unsigned int)(resources.vef.retained_request!=0 || resources.vef.retained_reply!=0),resources.vef.faults,
        resources.pinmem.initialized,resources.pinmem.owner_sid,resources.pinmem.registry_objects,
        resources.pinmem.pending,resources.pinmem.live_replies,
        (unsigned int)(resources.pinmem.retained_request!=0 || resources.pinmem.retained_reply!=0),resources.pinmem.faults);
    snprintf(tag,sizeof tag,"%s_RESOURCES_%s ",prefix,admissible?"RESERVED":"REFUSED");record(tag,text);
    if(!admissible) {full_vef_resources_unlock();return -1021;}
    return 0;
}
static int vef_path_reserve_resources(void) {return tracked_native_reserve_resources(0);}
static int adf_proc_reserve_resources(void) {return tracked_native_reserve_resources(1);}
static int adf_set_input_reserve_resources(void) {return tracked_native_reserve_resources(2);}
static int adf_set_output_reserve_resources(void) {return tracked_native_reserve_resources(3);}
static int bb_set_mode_reserve_resources(void) {return tracked_native_reserve_resources(4);}
static int imaging_pin_connection_reserve_resources(void) {return tracked_native_reserve_resources(5);}
static int imaging_control_connection_reserve_resources(void) {return tracked_native_reserve_resources(6);}
static int imaging_adf_connection_reserve_resources(void) {return tracked_native_reserve_resources(7);}
static int infrabb_vef_connection_reserve_resources(void) {return tracked_native_reserve_resources(8);}
static int infrabb_vef_control_connection_reserve_resources(void) {return tracked_native_reserve_resources(9);}
static int vef_pinmem_input_connection_reserve_resources(void) {return tracked_native_reserve_resources(10);}
static int vef_pinmem_control_connection_reserve_resources(void) {return tracked_native_reserve_resources(11);}
static int pinmem_scalar_connection_reserve_resources(void) {return tracked_native_reserve_resources(12);}
static int pinmem_adf_connection_reserve_resources(void) {return tracked_native_reserve_resources(13);}
static int pinmem_drawinfo_connection_reserve_resources(void) {return tracked_native_reserve_resources(14);}
static int pinmem_hdmi_video_connection_reserve_resources(void) {return tracked_native_reserve_resources(15);}
static int pinmem_osd_connection_reserve_resources(void) {return tracked_native_reserve_resources(16);}
static int adf_hdmi_audio_connection_reserve_resources(void) {return tracked_native_reserve_resources(17);}
static int cp302c_no_transition_reserve_resources(void) {return tracked_native_reserve_resources(18);}
static int cp302c_no_transition_predecessors_ready(void) {
    struct full_pinmem_hdmi_video_connection_snapshot video={0};
    struct full_pinmem_osd_connection_snapshot osd={0};
    struct full_adf_hdmi_audio_connection_snapshot audio={0};
    struct full_osd_pool_snapshot pool={0};
    full_pinmem_hdmi_video_connection_snapshot(&video);full_pinmem_osd_connection_snapshot(&osd);
    full_adf_hdmi_audio_connection_snapshot(&audio);full_osd_pool_snapshot(&pool);
    int pid=getpid();
    int ready=video.connection.owner_pid==pid && video.connection.initialized &&
        video.connection.clean_completion==1 && video.connection.ap_consumed==1 &&
        video.connection.connections==1 && video.connection.request_freed==1 && video.connection.reply_freed==1 &&
        !video.connection.busy && !video.progressing && !video.connection.guard_held && !video.connection.faults &&
        !video.request_owned && !video.connection.live_reply && !video.connection.retained_request &&
        !video.connection.retained_cleanup && !video.connection.retained_messages && !video.connection.releasing_reply &&
        !video.connection.pending_event6 && !video.connection.event6_inflight && video.peer_ready==1 &&
        video.source_gate_known==1 && !video.source_gate && video.source_history_known==1 &&
        osd.owner_pid==pid && osd.initialized && osd.clean_completion==1 && osd.ap_consumed==1 &&
        osd.connections==1 && osd.request_freed==1 && osd.reply_freed==1 && osd.metadata_ready==1 &&
        !osd.busy && !osd.guard_held && !osd.faults && !osd.live_reply && !osd.retained_request &&
        !osd.retained_cleanup && !osd.retained_messages && !osd.releasing_reply && !osd.pending_event6 && !osd.event6_inflight &&
        audio.owner_pid==pid && audio.initialized && audio.clean_completion==1 && audio.ap_consumed==1 &&
        audio.connections==1 && audio.request_freed==1 && audio.reply_freed==1 && !audio.busy && !audio.guard_held &&
        !audio.faults && !audio.live_reply && !audio.retained_request && !audio.retained_cleanup &&
        !audio.retained_messages && !audio.releasing_reply && audio.marker_owner_pid==pid &&
        audio.marker_known==1 && audio.marker_value==1 && audio.marker_writes==1 &&
        pool.owner_pid==(unsigned int)pid && pool.initialized && !pool.faults && pool.live==16 &&
        pool.allocations==16 && pool.shares==16 && pool.opens==16 && !pool.releases;
    for(unsigned int i=0;i<FULL_OSD_POOL_SLOTS;i++)
        ready=ready && pool.slots[i].live && pool.slots[i].owners==2 && pool.slots[i].open_count==2 &&
            pool.slots[i].creator_open==1 && pool.slots[i].consumer_open==1;
    char text[320];snprintf(text,sizeof text,
        "pid=%d tid=%ld accepted=%u video_AP_consumed=%u OSD_AP_consumed=%u audio_AP_consumed=%u OSD_live=%u OSD_owners_each=2 OSD_opens_each=2 global_DMM_idle_claimed=0 capture_verified=0",
        pid,syscall(178),(unsigned int)ready,video.connection.ap_consumed,osd.ap_consumed,audio.ap_consumed,pool.live);
    record(cp302c_diagnostic_enabled?"NATIVE_CP302C_DIAGNOSTIC_ALL13_READBACK ":"NATIVE_CP302C_NOCONVERT_ALL13_READBACK ",text);return ready;
}
static void observe_cp302c_3007_free(unsigned int destination,const unsigned char wire[12]) {
    if(!cp302c_no_transition_enabled)return;
    int saved_errno=*__errno_location();struct native_cp302c_snapshot prior={0},after={0};
    native_cp302c_snapshot(&prior);long tid=syscall(178);
    int rc=native_cp302c_observe_3007_reply_freed(NATIVE_CP_BACKGROUND_SID,destination,wire,12,0,0,
                                               prior.predecessor_sender_tid,tid);
    native_cp302c_snapshot(&after);
    char text[320];snprintf(text,sizeof text,
        "pid=%d tid=%ld sender=%ld destination=%#x reply_bytes=12 real_send_already_returned=1 actual_free_rc=0 observe_rc=%d predecessor_completed=%u history_valid=%u current_known=%u current=%u mode_transition_verified=0 capture_verified=0",
        getpid(),tid,prior.predecessor_sender_tid,destination,rc,after.predecessor_completed,after.history_valid,after.current_known,after.current);
    record(cp302c_diagnostic_enabled?"NATIVE_CP302C_DIAGNOSTIC_3007_FREE_OBSERVED ":"NATIVE_CP302C_NOCONVERT_3007_FREE_OBSERVED ",text);*__errno_location()=saved_errno;
}
static int cp_notification_reserve_resources(void) {return tracked_native_reserve_resources(19);}
static int cp_notification_predecessors_ready_for(long sender) {
    struct native_cp302c_snapshot prior={0};native_cp302c_snapshot(&prior);
    int ready=prior.owner_pid==getpid() && prior.initialized && prior.diagnostic==1 &&
        prior.diagnostic_transport==1 && prior.requests==1 && prior.clean_completion==1 &&
        prior.ap_consumed==1 && prior.request_freed==1 && prior.reply_freed==1 &&
        !prior.send_rc && !prior.request_free_rc && !prior.reply_free_rc && !prior.faults &&
        !prior.busy && !prior.guard_held && !prior.retained_request && !prior.live_reply &&
        !prior.retained_cleanup && sender>0 && prior.sender_tid==prior.waiter_tid && prior.sender_tid==sender &&
        !prior.history_valid && !prior.current_known && !prior.no_transition &&
        !prior.mode_transition && !prior.module_complete && !prior.capture;
    if(ready)ready=cp302c_no_transition_predecessors_ready();
    char text[280];snprintf(text,sizeof text,
        "pid=%d tid=%ld accepted=%u diagnostic_302c_AP_consumed=%u original_sender=%ld waiter=%ld CP_history_verified=0 EE_verified=0 capture_verified=0",
        getpid(),syscall(178),(unsigned int)ready,prior.ap_consumed,prior.sender_tid,prior.waiter_tid);
    record("NATIVE_CP_NOTIFICATION_PREDECESSORS ",text);return ready;
}
static int cp_notification_predecessors_ready(void) {return cp_notification_predecessors_ready_for(syscall(178));}
static int cp_parameter_config_receive(unsigned int id,void *request,int *result) {
    if(!cp_notification_control_enabled || id!=NATIVE_CP_NOTIFICATION_SID || !request ||
       !result || !real_msg_size || !real_get_source || !real_free_msg)return 0;
    unsigned int bytes=real_msg_size(request);const unsigned char *wire=request;
    if(bytes<4 || wire[0]!=5)return 0;
    unsigned int command=wire[2]|(unsigned int)wire[3]<<8;
    int policy=command==0x40f9;
    if(command!=0x4063 && !policy)return 0;
    *result=-1021;
    if(cp_parameter_batch_state.owner_pid!=getpid() || cp_output_policy_state.owner_pid!=getpid() ||
       bytes!=(policy?CP_OUTPUT_POLICY_BYTES:CP_PARAMETER_BATCH_BYTES) ||
       real_get_source(request)!=CP_PARAMETER_BATCH_SOURCE || !cp_notification_predecessors_ready())return 1;
    struct native_cp_notification_snapshot prior={0};native_cp_notification_snapshot(&prior);
    if(prior.owner_pid!=getpid() || !prior.initialized || prior.requests!=1 ||
       !prior.clean_completion || !prior.ap_consumed || !prior.reply_freed ||
       prior.reply_free_rc || prior.faults || prior.busy || prior.guard_held ||
       prior.retained_request || prior.live_reply || prior.retained_cleanup ||
       prior.sender_tid!=syscall(178) || prior.sender_tid!=prior.waiter_tid)return 1;
    pthread_mutex_lock(cp_parameter_batch_mutex);
    if(cp_parameter_batch_retained_request) { pthread_mutex_unlock(cp_parameter_batch_mutex);return 1; }
    const unsigned char *saved=NULL;int copied=0;unsigned int known_mask=0;
    if(policy) {
        struct cp_output_policy_snapshot readback={0};
        int rc=cp_output_policy_stage(&cp_output_policy_state,CP_OUTPUT_POLICY_SOURCE,id,request,bytes);
        copied=rc==CP_OUTPUT_POLICY_CONFIG_CONSUMED &&
            !cp_output_policy_snapshot(&cp_output_policy_state,CP_OUTPUT_POLICY_KNOWN_MASK,&readback) &&
            readback.config_consumed && !readback.semantic_applied && !readback.published &&
            !memcmp(readback.bytes,request,bytes);
        known_mask=readback.known_mask;saved=cp_output_policy_state.state.bytes;
    } else {
        int rc=cp_parameter_batch_stage(&cp_parameter_batch_state,CP_PARAMETER_BATCH_SOURCE,id,request,bytes);
        copied=rc==CP_PARAMETER_BATCH_STAGED && !cp_parameter_batch_state.semantic_applied &&
            !memcmp(cp_parameter_batch_state.bytes,request,bytes);
        for(unsigned int i=0;i<CP_PARAMETER_BATCH_MASK_WORDS;i++)
            copied=copied && !cp_parameter_batch_state.semantic_consumed[i];
        saved=cp_parameter_batch_state.bytes;
    }
    if(!copied) { pthread_mutex_unlock(cp_parameter_batch_mutex);return 1; }
    if(!policy && cp_owned_state_enabled) {
        pthread_mutex_lock(cp_owned_state_mutex);
        int consumed=cp_parameter_state_consume(&cp_owned_parameters,CP_PARAMETER_BATCH_SOURCE,id,request,bytes);
        unsigned char override=0;int override_rc=cp_parameter_state_read(&cp_owned_parameters,
            CP_PARAMETER_STATE_OVERRIDE_MODE_OFFSET,&override,1);
        pthread_mutex_unlock(cp_owned_state_mutex);
        char data_text[300];snprintf(data_text,sizeof data_text,
            "pid=%d tid=%ld bytes=%u consume_result=%d override_read_rc=%d override_input=%u business_complete=%u generation_advanced=0 original_CP=0 capture=0",
            getpid(),syscall(178),bytes,consumed,override_rc,(unsigned int)override,
            (unsigned int)(consumed==CP_PARAMETER_STATE_COMPLETE));
        record("NATIVE_CP_PARAMETER_STATE_CONSUMED ",data_text);
        if(consumed<0) {pthread_mutex_unlock(cp_parameter_batch_mutex);*result=consumed;return 1;}
    }
    unsigned long long hash=14695981039346656037ULL;
    for(unsigned int i=0;i<bytes;i++) { hash^=saved[i];hash*=1099511628211ULL; }
    cp_parameter_batch_retained_request=request;
    pthread_mutex_unlock(cp_parameter_batch_mutex);
    int freed=real_free_msg(id,request);
    pthread_mutex_lock(cp_parameter_batch_mutex);
    if(!freed)cp_parameter_batch_retained_request=NULL;
    unsigned int retained=cp_parameter_batch_retained_request!=NULL;
    pthread_mutex_unlock(cp_parameter_batch_mutex);
    char text[420];snprintf(text,sizeof text,
        "pid=%d tid=%ld bytes=%u slots=%u copied_readback=1 config_fields=%u known_mask=%u wire_fnv1a=%016llx request_free_rc=%d request_retained=%u stage_only=1 semantic_applied=0 semantic_slots=0 generation_advanced=0 published=0 ACK_sent=0 original_CP_executed=0 EE_verified=0 capture_verified=0",
        getpid(),syscall(178),bytes,policy?0u:190u,policy?4u:0u,known_mask,hash,freed,retained);
    record(policy?"NATIVE_CP_OUTPUT_POLICY_CONSUMED ":"NATIVE_CP_PARAMETER_BATCH_STAGED ",text);*result=0;return 1;
}
static int cp_capture_format_reserve_resources(void) {return tracked_native_reserve_resources(20);}
static int cp_capture_format_predecessors_ready_for(long sender) {
    if(!cp_notification_predecessors_ready_for(sender))return 0;
    struct native_cp_notification_snapshot prior={0};native_cp_notification_snapshot(&prior);
    int ready=prior.owner_pid==getpid() && prior.initialized && prior.requests==1 &&
        prior.clean_completion==1 && prior.ap_consumed==1 && prior.request_freed==1 && prior.reply_freed==1 &&
        !prior.faults && !prior.busy && !prior.guard_held && !prior.send_rc && !prior.request_free_rc &&
        !prior.reply_free_rc && !prior.retained_request && !prior.live_reply && !prior.retained_cleanup &&
        prior.sender_tid==sender && prior.sender_tid==prior.waiter_tid &&
        prior.d018_consumed==1 && prior.d018_readback==1 && prior.startup_sticky==1;
    pthread_mutex_lock(cp_parameter_batch_mutex);
    unsigned int staged=cp_parameter_batch_state.staged,applied=cp_parameter_batch_state.semantic_applied;
    struct cp_output_policy_snapshot policy={0};
    int policy_ready=!cp_output_policy_snapshot(&cp_output_policy_state,CP_OUTPUT_POLICY_KNOWN_MASK,&policy) &&
        policy.known_mask==CP_OUTPUT_POLICY_KNOWN_MASK && policy.config_consumed &&
        !policy.semantic_applied && !policy.published && !policy.ee && !policy.capture;
    ready=ready && cp_parameter_batch_state.owner_pid==getpid() && staged && !applied &&
        policy_ready && !cp_parameter_batch_retained_request;
    pthread_mutex_unlock(cp_parameter_batch_mutex);
    char text[360];snprintf(text,sizeof text,
        "pid=%d tid=%ld accepted=%u original_4073_AP_consumed=%u batch_bytes_staged=%u batch_semantic_applied=%u output_policy_consumed=%u output_policy_known_mask=%u business_applied=0 generation_advanced=0 EE_verified=0 capture_verified=0",
        getpid(),syscall(178),(unsigned int)ready,prior.ap_consumed,staged,applied,
        (unsigned int)policy.config_consumed,policy.known_mask);
    record("NATIVE_CP_CAPTURE_FORMAT_DIAGNOSTIC_PREDECESSORS ",text);return ready;
}
static int functional_still_format_reserve_resources(void) {return tracked_native_reserve_resources(30);}
static int functional_still_format_predecessors_ready(void) {
    long sender=syscall(178);
    if(!cp_capture_format_predecessors_ready_for(sender) || !cp302c_no_transition_predecessors_ready())return 0;
    struct native_cp_capture_format_diagnostic_snapshot prior={0};
    struct functional_vdf_path_snapshot path={0};
    struct functional_still_format_snapshot format={0};
    native_cp_capture_format_diagnostic_snapshot(&prior);functional_vdf_path_snapshot(&path);
    functional_still_format_snapshot(&format);
    int ready=prior.owner_pid==getpid() && prior.initialized && prior.requests==1 && prior.diagnostic_only &&
        prior.no_publication && prior.clean_completion && prior.ap_consumed && prior.request_freed && prior.reply_freed &&
        !prior.busy && !prior.guard_held && !prior.faults && !prior.send_rc && !prior.request_free_rc && !prior.reply_free_rc &&
        !prior.retained_request && !prior.live_reply && !prior.retained_cleanup && prior.sender_tid==sender &&
        prior.waiter_tid==sender && prior.reply_free_destination==0x80020002u && prior.reply_free_source==0x90030001u &&
        prior.reply_free_bytes==12 && !memcmp(prior.reply_wire,prior.freed_reply_wire,12) &&
        path.owner_pid==getpid() && path.initialized && path.model_initialized && path.model_complete && path.ap_consumed &&
        path.model_instance && (!format.state_valid || format.model_instance==path.model_instance) &&
        path.canonical_config[0]==1 && path.canonical_config[1]==5 && path.canonical_config[2]==5 &&
        !path.busy && !path.guard_held && !path.faults && !path.leases[0].pointer && !path.leases[1].pointer &&
        !path.leases[0].releasing && !path.leases[1].releasing && !path.leases[1].send_inflight;
    char text[320];snprintf(text,sizeof text,
        "pid=%d tid=%ld accepted=%u initial_diagnostic_requests=%u initial_diagnostic_AP_consumed=%u VDF_AP_consumed=%u model_instance=%llu source_business_equivalent=0 physical_ASIC_verified=0 capture_verified=0",
        getpid(),sender,(unsigned int)ready,prior.requests,prior.ap_consumed,path.ap_consumed,(unsigned long long)path.model_instance);
    record("FUNCTIONAL_STILL_FORMAT_PREDECESSORS ",text);return ready;
}
static int cp_capture_format_predecessors_ready(void) {return cp_capture_format_predecessors_ready_for(syscall(178));}
static int cp_startup_controls_reserve_resources(void) {return tracked_native_reserve_resources(21);}
static int cp_startup_controls_predecessors_ready_for(long sender) {
    if(!cp_capture_format_predecessors_ready_for(sender))return 0;
    struct native_cp_capture_format_diagnostic_snapshot prior={0};
    native_cp_capture_format_diagnostic_snapshot(&prior);
    int ready=prior.owner_pid==getpid() && prior.initialized && prior.diagnostic_only==1 &&
        prior.no_publication==1 && prior.requests==1 && prior.clean_completion==1 && prior.ap_consumed==1 &&
        prior.queued==1 && prior.request_freed==1 && prior.reply_freed==1 &&
        !prior.faults && !prior.busy && !prior.guard_held && !prior.send_rc &&
        !prior.request_free_rc && !prior.reply_free_rc && !prior.retained_request && !prior.live_reply &&
        !prior.retained_cleanup && prior.sender_tid==sender && prior.sender_tid==prior.waiter_tid &&
        prior.reply_free_destination==0x80020002u && prior.reply_free_source==NATIVE_CP_CAPTURE_FORMAT_SID &&
        prior.reply_free_bytes==12 && !memcmp(prior.reply_wire,prior.freed_reply_wire,12) &&
        !prior.source_business_applied && !prior.current_known && !prior.source_dependency_closed &&
        !prior.generation && !prior.pending_complete && !prior.native_verified && !prior.ee && !prior.frame && !prior.capture;
    char text[250];snprintf(text,sizeof text,
        "pid=%d tid=%ld accepted=%u original_402d_AP_consumed=%u diagnostic_only=1 business_applied=0 EE_verified=0 capture_verified=0",
        getpid(),syscall(178),(unsigned int)ready,prior.ap_consumed);
    record("NATIVE_CP_STARTUP_DIAGNOSTIC_PREDECESSORS ",text);return ready;
}
static int cp_startup_controls_predecessors_ready(void) {return cp_startup_controls_predecessors_ready_for(syscall(178));}
static int cp_ee_controls_reserve_resources(void) {return tracked_native_reserve_resources(22);}
static int cp_ee_controls_predecessors_ready(void) {
    struct native_cp_startup_controls_diagnostic_snapshot prior={0};
    struct native_cp_capture_format_diagnostic_snapshot format={0};
    native_cp_startup_controls_diagnostic_snapshot(&prior);
    native_cp_capture_format_diagnostic_snapshot(&format);
    long sender=format.sender_tid;
    int ready=prior.owner_pid==getpid() && prior.initialized && prior.diagnostic_only==1 &&
        prior.requests>=2 && prior.completed==prior.requests && !prior.busy && !prior.guard_held &&
        !prior.faults && !prior.business_applied && !prior.source_dependencies_closed &&
        !prior.published && !prior.configured && !prior.generation && !prior.native_cp &&
        !prior.ee && !prior.frame && !prior.capture && sender>0;
    unsigned int required=0;
    for(unsigned int i=0;i<CP_STARTUP_CONTROLS_COMMANDS;i++) {
        const struct native_cp_startup_controls_diagnostic_lease *s=&prior.leases[i];
        ready=ready && !s->busy && !s->guard_held && !s->faults && !s->retained_request &&
            !s->live_reply && !s->retained_cleanup;
        if(!s->requests) {ready=ready && s->opcode==0x40c8;continue;}
        ready=ready && s->requests==1 && s->clean_completion==1 && s->ap_consumed==1 && s->queued==1 &&
            s->request_freed==1 && s->reply_freed==1 && !s->allocate_rc && !s->send_rc &&
            !s->request_free_rc && !s->reply_free_rc && s->sender_tid==sender && s->waiter_tid==sender &&
            s->source==0x80020002u && s->request_destination==NATIVE_CP_STARTUP_CONTROLS_SID &&
            s->destination==0x80020002u && s->reply_free_destination==0x80020002u &&
            s->reply_free_source==NATIVE_CP_STARTUP_CONTROLS_SID && s->reply_free_bytes==12 &&
            !memcmp(s->reply_wire,s->freed_reply_wire,12);
        if(s->opcode==0x4014)required|=1;
        else if(s->opcode==0x4057)required|=2;
        else if(s->opcode!=0x40c8)ready=0;
    }
    ready=ready && required==3;
    /* The next parallel worker may differ; each earlier pair keeps its own sender. */
    if(ready)ready=cp_startup_controls_predecessors_ready_for(sender);
    char text[300];snprintf(text,sizeof text,
        "pid=%d tid=%ld accepted=%u predecessor_sender=%ld required_controls=%u completed=%u diagnostic_only=1 data_3003_supported=0 business_applied=0 EE_verified=0 capture_verified=0",
        getpid(),syscall(178),(unsigned int)ready,sender,required,prior.completed);
    record("NATIVE_CP_EE_DIAGNOSTIC_PREDECESSORS ",text);return ready;
}
static int functional_startup_control_reserve_resources(void) {return tracked_native_reserve_resources(31);}
static int functional_startup_control_predecessors_ready(void) {
    int initial_ready=cp_ee_controls_predecessors_ready();
    int graph_ready=cp302c_no_transition_predecessors_ready();
    struct native_cp_startup_controls_diagnostic_snapshot prior={0};
    struct functional_vdf_path_snapshot path={0};
    struct functional_still_format_snapshot format={0};
    struct functional_startup_control_snapshot startup={0};
    native_cp_startup_controls_diagnostic_snapshot(&prior);functional_vdf_path_snapshot(&path);
    functional_still_format_snapshot(&format);functional_startup_control_snapshot(&startup);
    unsigned int mode_requests=0,mode_consumed=0,settings_requests=0,settings_consumed=0;
    for(unsigned int i=0;i<CP_STARTUP_CONTROLS_COMMANDS;i++) {
        if(prior.leases[i].opcode==0x4014) {mode_requests=prior.leases[i].requests;mode_consumed=prior.leases[i].ap_consumed;}
        if(prior.leases[i].opcode==0x4057) {settings_requests=prior.leases[i].requests;settings_consumed=prior.leases[i].ap_consumed;}
    }
    int ready=initial_ready==1 && graph_ready==1 && mode_requests==1 && mode_consumed==1 &&
        settings_requests==1 && settings_consumed==1 &&
        path.owner_pid==getpid() && path.initialized && path.model_initialized && path.model_complete && path.ap_consumed &&
        path.model_instance && path.canonical_config[0]==1 && path.canonical_config[1]==5 && path.canonical_config[2]==5 &&
        !path.busy && !path.guard_held && !path.faults && !path.leases[0].pointer && !path.leases[1].pointer &&
        !path.leases[0].releasing && !path.leases[1].releasing && !path.leases[1].send_inflight &&
        format.owner_pid==getpid() && format.initialized && format.state_valid && format.model_complete &&
        format.requests && format.completed_cycles==format.requests && format.ap_consumed &&
        !format.busy && !format.guard_held && !format.faults && !format.retained &&
        !format.leases[0].pointer && !format.leases[1].pointer && format.leases[0].freed && format.leases[1].freed &&
        !format.leases[0].releasing && !format.leases[1].releasing && !format.leases[1].send_inflight &&
        format.model_instance==path.model_instance && startup.owner_pid==getpid() && startup.initialized &&
        (!startup.state_valid || startup.model_instance==path.model_instance);
    char text[600];snprintf(text,sizeof text,
        "pid=%d tid=%ld accepted=%u initial_mode_requests=%u initial_mode_AP_consumed=%u initial_settings_requests=%u initial_settings_AP_consumed=%u all13_AP_consumed=%u VDF_AP_consumed=%u still_format_AP_consumed=%u still_format_cycle=%llu model_instance=%llu source_business_equivalent=0 physical_ASIC_verified=0 capture_verified=0",
        getpid(),syscall(178),(unsigned int)ready,mode_requests,mode_consumed,settings_requests,settings_consumed,
        (unsigned int)(graph_ready==1),path.ap_consumed,format.ap_consumed,(unsigned long long)format.cycle,
        (unsigned long long)path.model_instance);
    record("FUNCTIONAL_STARTUP_CONTROL_PREDECESSORS ",text);return ready;
}
static int cp_movie_format_reserve_resources(void) {return tracked_native_reserve_resources(23);}
static int cp_movie_format_predecessors_ready(void) {
    if(!cp_ee_controls_predecessors_ready())return 0;
    struct native_cp_ee_controls_diagnostic_snapshot prior={0};
    native_cp_ee_controls_diagnostic_snapshot(&prior);
    const struct native_cp_ee_controls_diagnostic_lease *s=&prior.leases[0];
    int ready=prior.owner_pid==getpid() && prior.initialized && prior.diagnostic_only==1 &&
        prior.requests==1 && prior.completed==1 && !prior.busy && !prior.guard_held && !prior.faults &&
        !prior.business_applied && !prior.source_dependencies_closed && !prior.published && !prior.configured &&
        !prior.generation && !prior.native_cp && !prior.ee && !prior.frame && !prior.capture &&
        s->opcode==0x409d && s->requests==1 && s->queued==1 && s->clean_completion==1 && s->ap_consumed==1 &&
        s->request_freed==1 && s->reply_freed==1 && !s->busy && !s->guard_held && !s->faults &&
        !s->allocate_rc && !s->send_rc && !s->request_free_rc && !s->reply_free_rc &&
        s->sender_tid==syscall(178) && s->sender_tid==s->waiter_tid &&
        s->source==0x80020002u && s->request_destination==NATIVE_CP_EE_CONTROLS_SID &&
        s->destination==0x80020002u && s->reply_free_destination==0x80020002u &&
        s->reply_free_source==NATIVE_CP_EE_CONTROLS_SID && s->reply_free_bytes==12 &&
        !memcmp(s->reply_wire,s->freed_reply_wire,12) && !s->retained_request && !s->live_reply && !s->retained_cleanup;
    char text[220];snprintf(text,sizeof text,
        "pid=%d tid=%ld accepted=%u original_409d_AP_consumed=%u diagnostic_only=1 business_applied=0 capture_verified=0",
        getpid(),syscall(178),(unsigned int)ready,s->ap_consumed);
    record("NATIVE_CP_MOVIE_FORMAT_DIAGNOSTIC_PREDECESSORS ",text);return ready;
}
static int cp_movie_format_completed(void) {
    struct native_cp_movie_format_diagnostic_snapshot s={0};
    native_cp_movie_format_diagnostic_snapshot(&s);
    return s.owner_pid==getpid() && s.initialized && s.diagnostic_only==1 && s.no_publication==1 &&
        s.requests==1 && s.queued==1 && s.clean_completion==1 && s.ap_consumed==1 &&
        s.request_freed==1 && s.reply_freed==1 && !s.busy && !s.guard_held && !s.faults &&
        !s.allocate_rc && !s.send_rc && !s.request_free_rc && !s.reply_free_rc &&
        s.sender_tid>0 && s.sender_tid==s.waiter_tid && s.source==0x80020002u &&
        s.request_destination==NATIVE_CP_MOVIE_FORMAT_SID && s.destination==0x80020002u &&
        s.reply_free_destination==0x80020002u && s.reply_free_source==NATIVE_CP_MOVIE_FORMAT_SID &&
        s.reply_free_bytes==12 && !memcmp(s.reply_wire,s.freed_reply_wire,12) &&
        !s.retained_request && !s.live_reply && !s.retained_cleanup &&
        s.known_field_mask==CP_MOVIE_FORMAT_KNOWN_MASK && s.virtual_field_mask==CP_MOVIE_FORMAT_KNOWN_MASK &&
        s.virtual_fields_readback==1 && !memcmp(s.virtual_fields,s.virtual_readback,sizeof s.virtual_fields) &&
        s.virtual_fields_consumed==CP_MOVIE_FORMAT_KNOWN_MASK &&
        !s.source_business_applied && !s.current_known && !s.source_dependency_closed && !s.business_applied &&
        !s.source_dependencies_closed && !s.configured && !s.published && !s.generation && !s.pending_complete &&
        !s.native_verified && !s.native_cp && !s.ee && !s.frame && !s.capture;
}
static int cp_ee_controls_after_movie_predecessors_ready(void) {
    return cp_ee_controls_predecessors_ready() && cp_movie_format_completed();
}
static int cp_owned_state_reserve_resources(void) {return tracked_native_reserve_resources(24);}
static int functional_camera_control_reserve_resources(void) {return tracked_native_reserve_resources(25);}
static int functional_cp_parameter_bank_reserve_resources(void) {return tracked_native_reserve_resources(33);}
static int functional_cp_crank_control_reserve_resources(void) {return tracked_native_reserve_resources(34);}
static int functional_cp_movie_format_reserve_resources(void) {return tracked_native_reserve_resources(35);}
static int functional_cp_ou_crank_control_reserve_resources(void) {return tracked_native_reserve_resources(36);}
static int functional_vdf_path_reserve_resources(void) {return tracked_native_reserve_resources(26);}
static int functional_histogram_reserve_resources(void) {return tracked_native_reserve_resources(28);}
static int functional_background_start_reserve_resources(void) {
    int rc=tracked_native_reserve_resources(29);
    if(!rc) {
        rc=fcam_bridge_init(record);
        if(rc)full_vef_resources_unlock();
    }
    return rc;
}
static int functional_cp_zoom_reserve_resources(void) {
    int rc=tracked_native_reserve_resources(27);
    if(!rc && pthread_mutex_lock(cp_owned_state_mutex)){full_vef_resources_unlock();return -EIO;}
    return rc;
}
static void functional_cp_zoom_release_resources(void) {
    pthread_mutex_unlock(cp_owned_state_mutex);full_vef_resources_unlock();
}
static int cp_owned_state_predecessors_ready(void) {
    if(!cp_ee_controls_after_movie_predecessors_ready())return 0;
    struct native_cp_ee_controls_diagnostic_snapshot s={0};native_cp_ee_controls_diagnostic_snapshot(&s);
    const struct native_cp_ee_controls_diagnostic_lease *p=&s.leases[1];
    return s.owner_pid==getpid() && s.initialized && !s.busy && !s.guard_held && !s.faults &&
        p->opcode==0x4072 && p->requests==1 && p->oneway==1 && p->oneway_consumed==1 &&
        p->request_freed==1 && p->clean_completion==1 && !p->request_free_rc && !p->faults &&
        !p->busy && !p->guard_held && !p->retained_request && !p->retained_cleanup && !p->live_reply &&
        !p->queued && !p->reply_freed && !p->ap_consumed && p->virtual_field_mask==3 &&
        p->virtual_fields_readback==1 && p->virtual_fields_consumed==3 &&
        p->source==0x80020002u && p->request_destination==NATIVE_CP_EE_CONTROLS_SID &&
        !memcmp(p->virtual_fields,p->virtual_readback,sizeof p->virtual_fields);
}
static int functional_cp_parameter_bank_predecessors_ready(void) {
    return cp_capture_format_predecessors_ready() && cp_owned_state_predecessors_ready();
}
static int functional_cp_crank_control_predecessors_ready(void) {
    if(!functional_cp_parameter_bank_predecessors_ready())return 0;
    struct native_cp_ee_controls_diagnostic_snapshot prior={0};
    struct native_functional_camera_parameter_snapshot bank={0};
    struct cp_output_policy_snapshot policy={0};
    native_cp_ee_controls_diagnostic_snapshot(&prior);
    native_functional_camera_parameter_snapshot(&bank);
    const struct native_cp_ee_controls_diagnostic_lease *initial=&prior.leases[0];
    pthread_mutex_lock(cp_parameter_batch_mutex);
    int policy_ready=cp_output_policy_state.owner_pid==getpid() && !cp_parameter_batch_retained_request &&
        !cp_output_policy_snapshot(&cp_output_policy_state,CP_OUTPUT_POLICY_KNOWN_MASK,&policy) &&
        policy.config_consumed && !policy.semantic_applied && !policy.published && !policy.cp_native &&
        !policy.ee && !policy.capture && !memcmp(policy.bytes+4,bank.request+4,4);
    pthread_mutex_unlock(cp_parameter_batch_mutex);
    return policy_ready && prior.owner_pid==getpid() && prior.initialized && !prior.busy && !prior.guard_held && !prior.faults &&
        initial->opcode==0x409d && initial->attempts==1 && initial->requests==1 && initial->queued==1 &&
        initial->clean_completion==1 && initial->ap_consumed==1 && initial->request_freed==1 && initial->reply_freed==1 &&
        !initial->busy && !initial->guard_held && !initial->faults && !initial->allocate_rc && !initial->send_rc &&
        !initial->request_free_rc && !initial->reply_free_rc && initial->sender_tid>0 && initial->sender_tid==initial->waiter_tid &&
        !initial->retained_request && !initial->live_reply && !initial->retained_cleanup &&
        bank.owner_pid==getpid() && bank.initialized && bank.model_committed && bank.verified && bank.owned && bank.request_freed &&
        !bank.busy && !bank.guard_held && !bank.faults && !bank.releasing && !bank.retained_request &&
        bank.model_instance && bank.bank_generation && bank.transaction;
}
static int functional_cp_movie_format_predecessors_ready(void) {
    if(!functional_cp_crank_control_predecessors_ready())return 0;
    struct native_functional_camera_parameter_snapshot bank={0};
    struct native_functional_camera_crank_snapshot crank={0};
    struct native_cp_movie_format_diagnostic_snapshot early={0};
    native_functional_camera_parameter_snapshot(&bank);
    native_functional_camera_crank_snapshot(&crank);
    native_cp_movie_format_diagnostic_snapshot(&early);
    return bank.owner_pid==getpid() && bank.initialized && bank.model_committed && bank.verified && bank.owned &&
        bank.request_freed && !bank.busy && !bank.guard_held && !bank.faults && !bank.releasing && !bank.retained_request &&
        crank.owner_pid==getpid() && crank.initialized && crank.model_committed && crank.verified && crank.owned && crank.complete &&
        crank.model_instance==bank.model_instance && crank.bank_generation==bank.bank_generation &&
        crank.bank_transaction==bank.transaction && crank.bank_commits==bank.commits && crank.bank_released==bank.released &&
        crank.transaction && crank.crank_generation && crank.completions && crank.requests==crank.commits &&
        crank.commits==crank.verified_commits && crank.verified_commits==crank.completions &&
        crank.reply_received && crank.reply_consumed && crank.request_freed && crank.reply_freed &&
        crank.sender_tid>0 && crank.receiver_tid>0 && crank.request_free_tid==crank.sender_tid && crank.reply_free_tid==crank.sender_tid &&
        !crank.busy && !crank.guard_held && !crank.faults && !crank.before_rc && !crank.model_rc && !crank.after_rc &&
        !crank.allocate_rc && !crank.send_rc && !crank.request_free_rc && !crank.reply_free_rc && !crank.receive_rc &&
        !crank.request_releasing && !crank.reply_releasing && !crank.reply_inspecting && !crank.send_inflight &&
        !crank.retained_request && !crank.retained_reply &&
        early.owner_pid==getpid() && early.initialized && early.opcode==0x4000 && early.attempts==1 && early.requests==1 &&
        early.queued==1 && early.request_freed==1 && early.reply_freed==1 && early.clean_completion==1 && early.ap_consumed==1 &&
        early.sender_tid>0 && early.sender_tid==early.waiter_tid && !early.allocate_rc && !early.send_rc &&
        !early.request_free_rc && !early.reply_free_rc && !early.busy && !early.guard_held && !early.faults &&
        !early.retained_request && !early.live_reply && !early.retained_cleanup &&
        early.source==FULL_IMAGING_AP && early.request_destination==NATIVE_CP_MOVIE_FORMAT_SID && early.destination==FULL_IMAGING_AP &&
        early.request_bytes==20 && early.known_field_mask==CP_MOVIE_FORMAT_KNOWN_MASK &&
        early.virtual_field_mask==CP_MOVIE_FORMAT_KNOWN_MASK && early.virtual_fields_readback==1 &&
        early.virtual_fields_consumed==CP_MOVIE_FORMAT_KNOWN_MASK &&
        !memcmp(early.virtual_fields,early.virtual_readback,sizeof early.virtual_fields);
}
static uint64_t native_ou_crank_u64(const unsigned char *p) {
    uint64_t value=0;
    for(unsigned int i=0;i<8;i++)value|=(uint64_t)p[i]<<(8*i);
    return value;
}
static uint64_t native_ou_crank_hash(const unsigned char *p,size_t bytes) {
    uint64_t value=UINT64_C(14695981039346656037);
    for(size_t i=0;i<bytes;i++){value^=p[i];value*=UINT64_C(1099511628211);}
    return value;
}
static int functional_cp_ou_crank_control_predecessors_ready(void) {
    if(!functional_cp_movie_format_predecessors_ready())return 0;
    struct native_functional_camera_control_snapshot control={0};
    struct native_functional_camera_parameter_snapshot bank={0};
    struct native_functional_camera_crank_snapshot crank={0};
    struct native_functional_camera_movie_format_snapshot movie={0};
    struct functional_startup_control_snapshot startup={0};
    struct native_cp_ee_controls_diagnostic_snapshot strict={0};
    native_functional_camera_control_snapshot(&control);
    native_functional_camera_parameter_snapshot(&bank);native_functional_camera_crank_snapshot(&crank);
    native_functional_camera_movie_format_snapshot(&movie);functional_startup_control_snapshot(&startup);
    native_cp_ee_controls_diagnostic_snapshot(&strict);
    const struct native_cp_ee_controls_diagnostic_lease *initial=&strict.leases[1];
    int pid=getpid();
    int ready=control.owner_pid==pid && control.initialized && control.functional_model && control.model_initialized && control.business_ready && control.start_complete &&
        control.mode1_complete && control.mode1_cycles_completed && control.mode_complete && control.notification_ap_consumed &&
        control.model_instance==bank.model_instance && !control.busy && !control.guard_held && !control.faults &&
        bank.model_called && !bank.model_rc && !bank.free_rc && !bank.error && bank.commits && bank.commits==bank.released &&
        bank.sender_tid>0 && bank.free_tid==bank.sender_tid &&
        crank.model_called && crank.last_bank_generation==bank.bank_generation && crank.last_crank_generation==crank.crank_generation &&
        movie.owner_pid==pid && movie.initialized && movie.model_called && movie.model_committed && movie.verified && movie.owned && movie.complete &&
        movie.model_instance==bank.model_instance && movie.bank_generation==bank.bank_generation &&
        movie.crank_generation==crank.crank_generation && movie.movie_generation && movie.transaction &&
        movie.last_bank_generation==bank.bank_generation && movie.last_crank_generation==crank.crank_generation &&
        movie.last_movie_generation==movie.movie_generation &&
        movie.bank_transaction==bank.transaction && movie.bank_commits==bank.commits && movie.bank_released==bank.released &&
        movie.crank_transaction==crank.transaction && movie.crank_completions==crank.completions &&
        movie.completions && movie.requests==movie.commits && movie.commits==movie.verified_commits && movie.verified_commits==movie.completions &&
        movie.reply_received && movie.reply_consumed && movie.request_freed && movie.reply_freed &&
        movie.sender_tid>0 && movie.receiver_tid>0 && movie.request_free_tid==movie.sender_tid && movie.reply_free_tid==movie.sender_tid &&
        !movie.busy && !movie.guard_held && !movie.faults && !movie.before_rc && !movie.model_rc && !movie.after_rc && !movie.validation_rc &&
        !movie.allocate_rc && !movie.send_rc && !movie.request_free_rc && !movie.reply_free_rc && !movie.receive_rc && !movie.error &&
        !movie.request_releasing && !movie.reply_releasing && !movie.reply_inspecting && !movie.send_inflight &&
        !movie.retained_request && !movie.retained_reply &&
        startup.owner_pid==pid && startup.initialized && startup.functional_only && startup.state_valid && startup.operation_attempted &&
        startup.model_complete && startup.mode_applied && startup.request_owned && startup.ap_consumed &&
        startup.command==0x4057 && startup.original_wire_bytes==12 && startup.model_instance==bank.model_instance &&
        startup.cycle && startup.cycle==startup.requests && startup.completed_cycles==startup.requests &&
        startup.command_completed[0] && startup.command_completed[1] &&
        startup.command_requests[0]==startup.command_completed[0] && startup.command_requests[1]==startup.command_completed[1] &&
        (uint64_t)startup.command_completed[0]+startup.command_completed[1]==startup.completed_cycles &&
        !startup.busy && !startup.guard_held && !startup.faults && !startup.retained &&
        !startup.state_bridge_rc && !startup.state_validation_rc && !startup.bridge_rc && !startup.validation_rc && !startup.transport_rc &&
        startup.before_config_generation>=movie.config_generation && startup.before_config_generation!=UINT64_MAX &&
        startup.config_generation==startup.before_config_generation+1 && startup.before_frame_generation!=UINT64_MAX &&
        startup.frame_generation==startup.before_frame_generation+1 && startup.lease_generation>startup.before_lease_generation &&
        startup.before_config_generation==native_ou_crank_u64(startup.model_state+FCAM_S_GENERATION) &&
        startup.before_frame_generation==native_ou_crank_u64(startup.model_state+FCAM_S_FRAME_GENERATION) &&
        startup.model_instance==native_ou_crank_u64(startup.model_state+FCAM_S_INSTANCE) &&
        startup.model_instance==native_ou_crank_u64(startup.model_result+8) &&
        startup.state_response.used==128 && startup.state_response.required==128 && !startup.state_response.result_token &&
        startup.state_response.model_instance==bank.model_instance &&
        startup.control_response.used==192 && startup.control_response.required==192 && !startup.control_response.result_token &&
        startup.control_response.model_instance==bank.model_instance &&
        startup.origin.source==FUNCTIONAL_CAMERA_CONTROL_AP && startup.origin.destination==FUNCTIONAL_CAMERA_CONTROL_SID &&
        startup.origin.command==0x4057 && startup.origin.bytes==12 &&
        startup.origin.wire_fnv1a64==native_ou_crank_hash(startup.original_wire,12) && startup.actual_origin_fnv==startup.origin.wire_fnv1a64 &&
        startup.config_generation==native_ou_crank_u64(startup.model_result+16) &&
        startup.frame_generation==native_ou_crank_u64(startup.model_result+24) &&
        startup.lease_generation==native_ou_crank_u64(startup.model_result+32) &&
        startup.result_fnv==native_ou_crank_hash(startup.model_result,sizeof startup.model_result) &&
        startup.current_config40_fnv==native_ou_crank_hash(startup.model_state+8,40) &&
        !memcmp(startup.canonical32,startup.model_result+160,32) &&
        strict.owner_pid==pid && strict.initialized && !strict.busy && !strict.guard_held && !strict.faults &&
        initial->opcode==0x4072 && initial->attempts==1 && initial->requests==1 && initial->oneway==1 &&
        initial->oneway_consumed==1 && initial->request_freed==1 && initial->clean_completion==1 &&
        !initial->request_free_rc && !initial->faults && !initial->busy && !initial->guard_held &&
        !initial->retained_request && !initial->retained_cleanup && !initial->live_reply && !initial->queued &&
        !initial->reply_freed && !initial->ap_consumed;
    for(unsigned int i=0;i<FUNCTIONAL_CAMERA_CONTROL_LEASES;i++) {
        const struct native_cp_state_publication_lease *lease=&control.leases[i];
        ready=ready && !lease->pointer && lease->freed && !lease->releasing && !lease->send_inflight && !lease->faults &&
            !lease->allocate_rc && !lease->send_rc && !lease->free_rc;
    }
    ready=ready && control.leases[1].consumed && control.leases[3].consumed && control.leases[4].consumed;
    for(unsigned int i=0;i<2;i++) {
        const struct native_cp_state_publication_lease *lease=&startup.leases[i];
        ready=ready && lease->role==i+1 && lease->bytes==12 && !lease->pointer && lease->freed &&
            !lease->releasing && !lease->send_inflight && !lease->faults && !lease->allocate_rc && !lease->send_rc && !lease->free_rc &&
            lease->sender_tid>0 && lease->free_tid==lease->sender_tid &&
            lease->wire_fnv1a64==native_ou_crank_hash(i?startup.reply_wire:startup.original_wire,12) &&
            (!i || (lease->queued && lease->received && lease->consumed && lease->receiver_tid>0 &&
                    lease->sender_tid==startup.leases[0].sender_tid));
    }
    return ready;
}
static int cp_owned_bootstrap_inputs(void) {
    int saved_errno=*__errno_location();
    int stage_rc=cp_property_stage_init(&cp_owned_property_stage);
    int profile_rc=-ENODATA,defaults_rc=-ENODATA,copy_rc=-ENODATA,binding_rc=-ENODATA,config_rc=-ENODATA;
    struct cp_start_state_guard guard={(uint32_t)getpid(),2,2,CP_START_STATE_ORIGIN_VIRTUAL_SOURCE,1};
    struct cp_property_stage_readback property={0};
    struct cp_parameter_view_flagb_readback flagb={0};
    if(!stage_rc){
        int fd=open("/seed-backup.bin",0);
        stage_rc=fd<0?-ENODATA:cp_property_stage_load_public_file(&cp_owned_property_stage,&guard,fd,&cp_owned_parameter_import);
        if(fd>=0 && close(fd) && !stage_rc)stage_rc=-EIO;
    }
    if(!stage_rc)stage_rc=cp_property_stage_snapshot(&cp_owned_property_stage,&guard,&property);
    if(!stage_rc)profile_rc=cp_property_stage_deliver_profile(&cp_owned_property_stage,&guard,&cp_owned_start_state);
    if(!stage_rc && !profile_rc)
        defaults_rc=cp_parameter_state_consume_default_stores(&cp_owned_parameters,&cp_owned_parameter_import);
    if(!stage_rc && !profile_rc && !defaults_rc){
        copy_rc=cp_parameter_view_init(&cp_owned_parameter_view);
        guard.sequence_before=guard.sequence_after=4;
        if(!copy_rc)copy_rc=cp_parameter_view_consume_initial_copy(&cp_owned_parameter_view,&guard,&cp_owned_parameters);
        guard.sequence_before=guard.sequence_after=6;
        if(!copy_rc)binding_rc=cp_parameter_view_consume_bank0_binding(&cp_owned_parameter_view,&guard,
            CP_PARAMETER_VIEW_PUBLISHED_VA);
        if(!copy_rc && !binding_rc){
            guard.sequence_before=guard.sequence_after=8;
            config_rc=cp_parameter_view_consume_config_constructor_store(&cp_owned_parameter_view,&guard);
            guard.sequence_before=guard.sequence_after=10;
            if(!config_rc)config_rc=cp_parameter_view_consume_config_copy(&cp_owned_parameter_view,&guard,
                CP_PARAMETER_VIEW_CONFIG_COPY_INITIAL,NULL);
            guard.sequence_before=guard.sequence_after=12;
            if(!config_rc)config_rc=cp_parameter_view_consume_bank3_binding(&cp_owned_parameter_view,&guard,
                CP_PARAMETER_VIEW_BANK3_VA);
            guard.sequence_before=guard.sequence_after=14;
            if(!config_rc)config_rc=cp_parameter_view_consume_flagb_store(&cp_owned_parameter_view,&guard);
            if(!config_rc)config_rc=cp_parameter_view_copy_flagb(&cp_owned_parameter_view,&guard,&flagb);
        }
    }
    char text[1000];snprintf(text,sizeof text,
        "pid=%d stage_rc=%d profile_rc=%d defaults_rc=%d parameter_local_known_bytes=%u parameter_copy_rc=%d bank0_binding_rc=%d config_chain_rc=%d local_flagb_known=%u local_flagb=%u constructor_sequence=%llu config_copy_sequence=%llu bank3_sequence=%llu flagb_store_sequence=%llu source=public-CP-initial-stage parameter_import_selected=%u parameter_defaults_selected=%u mode_property_consumed=%u mode=%u profile_property_consumed=%u profile=%u repository_fallback=0 frozen_stage_used=0 initialization_complete=0 original_CP=0 data_3003_known=0 capture=0",
        getpid(),stage_rc,profile_rc,defaults_rc,defaults_rc==0?CP_PARAMETER_STATE_INITIAL_LOCAL_KNOWN_BYTES:CP_PARAMETER_STATE_COMMON_LOCAL_BYTES,
        copy_rc,binding_rc,config_rc,(unsigned int)(config_rc==0),(unsigned int)flagb.flagb,
        (unsigned long long)flagb.constructor_store_sequence,(unsigned long long)flagb.config_copy_sequence,
        (unsigned long long)flagb.bank3_sequence,(unsigned long long)flagb.flagb_store_sequence,
        (unsigned int)cp_owned_parameter_import.import_selected,
        (unsigned int)cp_owned_parameter_import.defaults_selected,(unsigned int)property.mode_property_known,
        property.mode,(unsigned int)(profile_rc==0),(unsigned int)property.context[4]);
    record("NATIVE_CP_OWNED_INPUTS ",text);
    *__errno_location()=saved_errno;
    return stage_rc?stage_rc:profile_rc?profile_rc:defaults_rc?defaults_rc:copy_rc?copy_rc:binding_rc?binding_rc:config_rc;
}
static int cp_owned_start_provider(void *context,struct cp_start_state_data *data,
                                   struct cp_start_state_guard *guard) {
    (void)context;pthread_mutex_lock(cp_owned_state_mutex);
    *data=cp_owned_start_state.data;
    *guard=(struct cp_start_state_guard){(uint32_t)getpid(),data->source_sequence,data->source_sequence,
        CP_START_STATE_ORIGIN_VIRTUAL_SOURCE,1};
    pthread_mutex_unlock(cp_owned_state_mutex);
    /* No bootstrap/default input is promoted to known by the transport. */
    struct cp_start_state_readback readback={0};int rc=cp_start_state_data_snapshot(data,guard,&readback);
    return rc?rc:readback.data_ready?0:-ENODATA;
}
static int cp_owned_full_provider(void *context,struct cp_state_snapshot *snapshot) {
    (void)context;(void)snapshot;
    /* Whole 76-getter source providers must be complete before mode1 is ACKed. */
    return -ENODATA;
}
static int functional_cp_zoom_prepare(void) {
    if(!cp_owned_parameters.batch.owner_pid)return -ENODATA;
    if(cp_owned_parameters.batch.owner_pid!=getpid())return -EXDEV;
    if(functional_cp_zoom_setup_error)return functional_cp_zoom_setup_error;
    unsigned int binding=__atomic_load_n(&functional_cp_zoom_binding,__ATOMIC_ACQUIRE);
    if(binding==2)return 0;
    if(binding)return -EBUSY;
    unsigned int expected=0;
    if(!__atomic_compare_exchange_n(&functional_cp_zoom_binding,&expected,1,0,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE))
        return expected==2?0:-EBUSY;
    pthread_mutex_lock(cp_owned_state_mutex);
    int rc=functional_cp_zoom_owner_init(&cp_owned_parameters);
    pthread_mutex_unlock(cp_owned_state_mutex);
    if(rc)functional_cp_zoom_setup_error=rc;
    __atomic_store_n(&functional_cp_zoom_binding,rc?3u:2u,__ATOMIC_RELEASE);
    return rc;
}
static int functional_layout_stage_prepare(void) {
    unsigned int binding=__atomic_load_n(&functional_layout_stage_binding,__ATOMIC_ACQUIRE);
    if(binding==2)return 0;
    if(binding)return functional_layout_stage_error?functional_layout_stage_error:-EBUSY;
    unsigned int expected=0;
    if(!__atomic_compare_exchange_n(&functional_layout_stage_binding,&expected,1,0,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE))
        return expected==2?0:-EBUSY;
    int rc=functional_vdf_layout_stage_owner_init();
    functional_layout_stage_error=rc;
    __atomic_store_n(&functional_layout_stage_binding,rc?3u:2u,__ATOMIC_RELEASE);
    return rc;
}
static int functional_layout_stage_bind_model(void) {
    if(!__atomic_load_n(&functional_layout_stage_used,__ATOMIC_ACQUIRE))return 0;
    struct functional_vdf_layout_stage_snapshot staged;
    functional_vdf_layout_stage_snapshot(&staged);
    if(!staged.stage_generation || staged.applied.verified)return 0;
    struct functional_vdf_path_snapshot path;
    functional_vdf_path_snapshot(&path);
    if(path.origin.command!=0x014c || !path.model_complete || path.faults ||
       path.model_result_bytes!=FCAM_LAYOUT_RESULT_BYTES)return -EPROTO;
    unsigned char bank[FCAM_LAYOUT_INPUT_BYTES];uint64_t digest=0;
    int rc=functional_vdf_layout_stage_read_bank(staged.stage_generation,bank,sizeof bank,&digest);
    if(rc)return rc;
    if(memcmp(bank,path.canonical_layout32,sizeof bank) || digest!=staged.bank_fnv1a64)return -ESTALE;
    const struct fcam_bridge_result metadata={.used=path.model_result_bytes,.required=path.model_result_bytes,
        .model_instance=path.model_instance};
    return functional_vdf_layout_stage_bind_applied(staged.stage_generation,getpid(),path.model_instance,
        path.model_result,path.model_result_bytes,&metadata);
}
static int functional_camera_global_queue_bind(void *message,void *original_caller,unsigned int command) {
    if(command!=0x141 && command!=0x148)return -ENOTSUP;
    int saved_errno=*__errno_location(),rc=-ENODATA;
    unsigned int source=message && real_get_source?real_get_source(message):0,first=0,second=0;
    unsigned long global_va=command==0x141?0x910fa30UL:0x910fa20UL;
    unsigned long caller_va=command==0x141?0x34e4f3cUL:0x34e53acUL;
    unsigned long caller_pc=(unsigned long)original_caller,global_address=0;
    long read_before=-1,read_after=-1;
    if(appfw_base>=0x10000UL && appfw_base<0x7ff0000000UL) {
        global_address=appfw_base+global_va;
        if(caller_pc!=appfw_base+caller_va)rc=-ELIBBAD;
        else {
            int fd=open("/proc/self/mem",0);
            if(fd>=0) {
                read_before=pread(fd,&first,sizeof first,(long)global_address);
                read_after=pread(fd,&second,sizeof second,(long)global_address);
                close(fd);
                if(read_before==(long)sizeof first && read_after==(long)sizeof second) {
                    if(!source || source==0xffffffffu || source==FUNCTIONAL_VDF_PATH_SID || first!=second || first!=source)
                        rc=-ESTALE;
                    else rc=command==0x141?functional_vdf_path_bind_refresh_queue(source):functional_histogram_bind_queue(source);
                }
            }
        }
    }
    unsigned int matched=source && source!=0xffffffffu && source!=FUNCTIONAL_VDF_PATH_SID &&
        read_before==(long)sizeof first && read_after==(long)sizeof second && first==second && first==source;
    char text[480];snprintf(text,sizeof text,
        "pid=%d tid=%ld caller_pc=%#lx global_va=%#lx global_address=%#lx source=%#x read_before=%ld read_after=%ld first=%#x second=%#x bind_rc=%d source_match=%u readback_verified=%u capture_verified=0",
        getpid(),syscall(178),caller_pc,global_va,global_address,source,read_before,read_after,first,second,rc,matched,(unsigned int)(!rc && matched));
    record(command==0x141?"FUNCTIONAL_VDF_REFRESH_QUEUE_BOUND ":"FUNCTIONAL_HISTOGRAM_QUEUE_BOUND ",text);
    *__errno_location()=saved_errno;
    return rc;
}
static int functional_histogram_prepare(void) {
    if(functional_camera_setup_error)return functional_camera_setup_error;
    unsigned int binding=__atomic_load_n(&functional_histogram_binding,__ATOMIC_ACQUIRE);
    if(binding==2)return functional_histogram_owner_pid==getpid()?0:-EXDEV;
    if(binding)return -EBUSY;
    unsigned int expected=0;
    if(!__atomic_compare_exchange_n(&functional_histogram_binding,&expected,1,0,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE))
        return expected==2 && functional_histogram_owner_pid==getpid()?0:-EBUSY;
    int rc=functional_histogram_owner_init();
    if(!rc)rc=fcam_bridge_init(record);
    if(!rc)functional_histogram_owner_pid=getpid();else functional_camera_setup_error=rc;
    __atomic_store_n(&functional_histogram_binding,rc?3u:2u,__ATOMIC_RELEASE);
    return rc;
}
static int functional_background_start_prepare(void) {
    if(functional_camera_setup_error)return functional_camera_setup_error;
    unsigned int binding=__atomic_load_n(&functional_background_start_binding,__ATOMIC_ACQUIRE);
    if(binding==2)return functional_background_start_owner_pid==getpid()?0:-EXDEV;
    if(binding)return -EBUSY;
    unsigned int expected=0;
    if(!__atomic_compare_exchange_n(&functional_background_start_binding,&expected,1,0,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE))
        return expected==2 && functional_background_start_owner_pid==getpid()?0:-EBUSY;
    int rc=functional_background_start_owner_init();
    if(!rc)functional_background_start_owner_pid=getpid();else functional_camera_setup_error=rc;
    __atomic_store_n(&functional_background_start_binding,rc?3u:2u,__ATOMIC_RELEASE);
    return rc;
}
static int functional_background_start_bind_original_source(void *caller,unsigned int source) {
    int saved_errno=*__errno_location(),rc=-EPERM;
    Dl_info info={0};unsigned int first=0,second=0;long before=-1,after=-1;
    if((source>>16)==0x8102u && real_dladdr && real_dladdr(caller,&info) && info.dli_fbase && info.dli_fname &&
       (uintptr_t)caller-(uintptr_t)info.dli_fbase==0xeda50u) {
        size_t length=strlen(info.dli_fname);
        if(length>=9 && !strcmp(info.dli_fname+length-9,"libObj.so") && (length==9 || info.dli_fname[length-10]=='/')) {
            int fd=open("/proc/self/mem",0);
            if(fd>=0) {
                before=pread(fd,&first,4,(long)((uintptr_t)caller-4));
                after=pread(fd,&second,4,(long)((uintptr_t)caller-4));close(fd);
            }
            rc=before==4 && after==4 && first==0x97fdb339u && second==first?
                functional_background_start_bind_source_once(source):-ELIBBAD;
        }
    }
    char text[330];snprintf(text,sizeof text,
        "pid=%d tid=%ld caller_pc=%p caller_va=0xeda50 library_base=%p source=%#x reads=%ld/%ld first=%#x second=%#x bind_rc=%d original_cp_modules_verified=0 capture_verified=0",
        getpid(),syscall(178),caller,info.dli_fbase,source,before,after,first,second,rc);
    record("FUNCTIONAL_BACKGROUND_START_SOURCE_BOUND ",text);*__errno_location()=saved_errno;return rc;
}
static void native_background_start_progress(void) {
    if(!__atomic_load_n(&functional_background_start_used,__ATOMIC_ACQUIRE) || functional_background_start_owner_pid!=getpid())return;
    int saved_errno=*__errno_location();functional_background_start_progress();*__errno_location()=saved_errno;
}
static void native_background_start_received(unsigned int id,void *message,unsigned int source,unsigned int bytes) {
    if(!__atomic_load_n(&functional_background_start_used,__ATOMIC_ACQUIRE) || functional_background_start_owner_pid!=getpid())return;
    int saved_errno=*__errno_location();uint64_t cycle=0;
    if(functional_background_start_observe_receive_cycle(id,message,source,bytes,&cycle)==1 && cycle) {
        if(!functional_background_start_ticket.pointer) {
            functional_background_start_ticket.pointer=message;functional_background_start_ticket.destination=id;
            functional_background_start_ticket.cycle=cycle;
        } else record("FUNCTIONAL_BACKGROUND_START_TICKET_RETAINED ","receiver_ticket_already_live=1 no_refresh=1 capture_verified=0");
    }
    *__errno_location()=saved_errno;
}
static int native_background_start_release(unsigned int id,void *message,int *result) {
    if(!__atomic_load_n(&functional_background_start_used,__ATOMIC_ACQUIRE) || functional_background_start_owner_pid!=getpid())return 0;
    int saved_errno=*__errno_location();
    uint64_t cycle=functional_background_start_ticket.pointer==message && functional_background_start_ticket.destination==id?
        functional_background_start_ticket.cycle:0;
    int handled=functional_background_start_release_cycle(id,message,cycle,real_free_msg,record,result);
    if(handled && !*result && cycle) {
        functional_background_start_ticket.pointer=0;functional_background_start_ticket.destination=0;functional_background_start_ticket.cycle=0;
    }
    *__errno_location()=saved_errno;return handled;
}
static void functional_face_native_birth_observe(const struct functional_face_ap_observer *);
static void functional_face_ap_record_event(enum functional_face_ap_event event,const struct functional_face_ap_observer *s) {
    int saved_errno=*__errno_location();char request[81],reply[81],text[1100];
    for(unsigned int i=0;i<40;i++) {
        snprintf(request+2*i,3,"%02x",s->request_wire[i]);
        snprintf(reply+2*i,3,"%02x",s->reply_wire[i]);
    }
    snprintf(text,sizeof text,
        "pid=%d tid=%ld event=%u observation=%llu sender_tid=%lld active=%u source=%#x op=%#x unit=%#x handle=%#x request=%#llx send_seen=%u send_rc=%d received=%u reply=%#llx reply_source=%#x reply_bytes=%u free_attempts=%u free_rc=%d dropped=%llu request_raw=%s reply_raw=%s observation_only=1 native_reply_source_verified=0 allocation_pin_verified=0 native_byte_access_verified=0 physical_verified=0 capture_verified=0",
        getpid(),syscall(178),(unsigned int)event,(unsigned long long)s->sequence,(long long)s->sender_tid,s->active,
        s->source,s->op,s->unit,s->handle,(unsigned long long)s->request,s->send_seen,s->send_result,s->received,
        (unsigned long long)s->reply,s->reply_source,s->reply_bytes,s->free_attempts,s->free_result,
        (unsigned long long)s->dropped,request,reply);
    record("FUNCTIONAL_FACE_DMM_AP_OBSERVATION ",text);
    if(event==FACE_AP_FREE_RETURN)functional_face_native_birth_observe(s);
    *__errno_location()=saved_errno;
}
static uint64_t functional_face_producer_owner(void) {
    /* Explicit process-local software producer, not an original CPPObject. */
    return ((uint64_t)(unsigned int)getpid()<<32)|UINT64_C(0x46414345);
}
static void functional_face_record(const char *prefix,const struct functional_face_runtime_snapshot *s) {
    const struct functional_face_runtime_transaction *t=&s->last_completed;
    for(unsigned int i=0;i<FUNCTIONAL_FACE_RUNTIME_TRANSACTIONS;i++)if(s->transactions[i].active){t=&s->transactions[i];break;}
    char text[1300],tag[96];snprintf(tag,sizeof tag,"%s ",prefix);snprintf(text,sizeof text,
        "pid=%d tid=%ld snapshot_id=%llu owner=%#llx enabled=%u busy=%u live_creators=%u opens=%u shares=%u tickets=%u retained=%u faults=%u actual_receive=%llu actual_request_free=%llu actual_reply_free=%llu ledger_commit=%llu transaction=%llu op=%#x unit=%#x source=%#x sender_tid=%lld dispatch_returned=%u dispatch_rc=%d request_freed=%u request_free_rc=%d observed=%u reply_freed=%u reply_free_rc=%d model_snapshot_rc=%d physical_verified=0 original_cp_verified=0 capture_verified=0",
        getpid(),syscall(178),(unsigned long long)s->snapshot_id,(unsigned long long)s->producer_owner,s->enabled,s->busy,
        s->live_creators,s->opens,s->shares,s->tickets,s->retained,s->faults,(unsigned long long)s->actual_receive,
        (unsigned long long)s->actual_request_free,(unsigned long long)s->actual_reply_free,(unsigned long long)s->ledger_commit,
        (unsigned long long)t->id,t->op,t->unit,t->request_source,(long long)t->sender_tid,t->dispatch_returned,t->dispatch_result,
        t->request_freed,t->request_free_result,t->observed,t->reply_freed,t->reply_free_result,s->model_snapshot_result);
    record(tag,text);
    for(unsigned int i=0;i<FUNCTIONAL_FACE_DMM_UNITS;i++) {
        const struct functional_face_runtime_unit *u=&s->units[i];
        const struct functional_face_dmm_descriptor *d=&u->creator;
        snprintf(text,sizeof text,
            "pid=%d snapshot_id=%llu slot=%u live_creator=%u retired=%u creator_tid=%lld unit=%#x handle=%#x epoch=%llu owner=%#llx reference=%llu logical=%#llx registration=%llu host_view=%#llx bytes=%lu mapped_bytes=%lu receipt_transaction=%llu receipt_nonce=%llu receipt_queue=%#x physical_verified=0 capture_verified=0",
            getpid(),(unsigned long long)s->snapshot_id,i,u->live_creator,u->retired,(long long)u->creator_tid,d->unit,d->handle,
            (unsigned long long)d->epoch,(unsigned long long)d->owner,(unsigned long long)d->reference,(unsigned long long)d->logical,
            (unsigned long long)d->registration,(unsigned long long)d->host_view,(unsigned long)d->bytes,(unsigned long)d->mapped_bytes,
            (unsigned long long)u->receipt.transaction,(unsigned long long)u->receipt.actual.nonce,u->receipt.actual.destination);
        record("FUNCTIONAL_FACE_DMM_UNIT ",text);
    }
    if(s->list.generation || s->list.request) {
        const struct functional_face_runtime_list *l=&s->list;
        char raw[49];for(unsigned int i=0;i<24;i++)snprintf(raw+2*i,3,"%02x",l->wire[i]);
        snprintf(text,sizeof text,
            "pid=%d generation=%u retired=%u gate=%u gate_source=virtual-profile-start original_gate_observed=0 valid=%u count=%u handle=%#x epoch=%llu reference=%llu bytes=%lu logical=%#llx registration=%llu shares_released=%u notify2c_pending=%u request=%p free_rc=%d wire=%s internal0e00_storage=1 event2c_consumed=0 completion=0 original_CP=0 capture_verified=0",
            getpid(),l->generation,l->retired,l->gate,l->valid,l->count,l->span.handle,
            (unsigned long long)l->span.epoch,(unsigned long long)l->span.reference,(unsigned long)l->span.bytes,
            (unsigned long long)l->span.logical,(unsigned long long)l->span.registration,l->shares_released,
            l->notify_pending,(void *)l->request,l->release_result,raw);
        record("NATIVE_CP_FACE_LIST ",text);
    }
}
static int functional_face_original_caller(unsigned int op,void *caller,unsigned int source) {
    unsigned long expected=0;unsigned int instruction=0,first=0,second=0;
    switch(op) {
    case 6:expected=0x3535a68;instruction=0x9784a41b;break;
    case 0x20:expected=0x35522a4;instruction=0x9784320c;break;
    case 0x21:expected=0x3552c60;instruction=0x97842f9d;break;
    case 0x23:expected=0x35524a8;instruction=0x9784318b;break;
    case 0x24:expected=0x3552694;instruction=0x97843110;break;
    case 0x25:expected=0x35528ac;instruction=0x9784308a;break;
    default:return -ENOTSUP;
    }
    Dl_info info={0};long before=-1,after=-1;int rc=-ELIBBAD,saved_errno=*__errno_location();
    if(source && source!=FUNCTIONAL_FACE_DMM_CP && source!=UINT32_MAX && caller && appfw_base && real_dladdr &&
       real_dladdr(caller,&info) && (unsigned long)info.dli_fbase==appfw_base && info.dli_fname &&
       (uintptr_t)caller>=(uintptr_t)info.dli_fbase && (uintptr_t)caller-(uintptr_t)info.dli_fbase==expected) {
        size_t length=strlen(info.dli_fname);
        if(length>=8 && !strcmp(info.dli_fname+length-8,"appFw.so") && (length==8 || info.dli_fname[length-9]=='/')) {
            int fd=open("/proc/self/mem",0);
            if(fd>=0) {
                before=pread(fd,&first,4,(long)((uintptr_t)caller-4));
                after=pread(fd,&second,4,(long)((uintptr_t)caller-4));close(fd);
            }
            if(before==4 && after==4 && first==instruction && second==first)rc=0;
        }
    }
    char text[400];snprintf(text,sizeof text,
        "pid=%d tid=%ld op=%#x caller_pc=%p caller_va=%#lx library_base=%p source=%#x reads=%ld/%ld first=%#x second=%#x rc=%d producer=process-local-software-owner original_cp_verified=0 capture_verified=0",
        getpid(),syscall(178),op,caller,expected,info.dli_fbase,source,before,after,first,second,rc);
    record("FUNCTIONAL_FACE_DMM_SOURCE_BOUND ",text);*__errno_location()=saved_errno;return rc;
}
static int native_functional_face_send(unsigned int id,void *message,void *caller,int *result) {
    if(!functional_camera_enabled || !message || !real_msg_size)return 0;
    unsigned int bytes=real_msg_size(message);
    int list=id==NATIVE_CP_FACE_SID && bytes==24 && ((const unsigned char *)message)[0]==2 && ((const unsigned char *)message)[1]==6;
    if(!list && (id!=FUNCTIONAL_FACE_DMM_CP || bytes!=40))return 0;
    const unsigned int *words=message;unsigned int op=list?6:words[0]&0xffffu,unit=list?0x1db:0;
    if(list) {
        if(words[1]!=0x1db)return 0;
    } else if(op==0x20 || op==0x21) {
        unit=words[1];if(unit<0x1d9 || unit>0x1db)return 0;
    } else if(op==0x23 || op==0x24 || op==0x25) {
        unsigned int index=words[2]&0x3ffu;
        if(!(words[2]&0x8000u) || index<2 || index>4)return 0;
    } else return 0;
    int saved_errno=*__errno_location();
    int rc=functional_face_original_caller(op,caller,real_get_source?real_get_source(message):0);
    if(!rc && functional_camera_setup_error)rc=functional_camera_setup_error;
    struct native_functional_camera_control_snapshot control={0};
    if(!rc) {
        native_functional_camera_control_snapshot(&control);
        if(!control.model_initialized || !control.start_complete || control.faults)rc=-ENODATA;
    }
    const struct full_imaging_io io={real_allocate_msg,real_free_msg,real_set_source,real_send_msg,real_msg_size,real_get_source,record};
    uint64_t owner=functional_face_producer_owner();
    if(!rc)rc=functional_face_runtime_prepare(1,owner,&io,functional_face_record);
    if(!rc) {
        __atomic_store_n(&functional_face_owner_pid,getpid(),__ATOMIC_RELEASE);
        __atomic_store_n(&functional_face_used,1,__ATOMIC_RELEASE);
        if(!unit) {
            /* Only the ledger published by actual receive/free supplies epoch. */
            for(unsigned int i=0;i<FUNCTIONAL_FACE_DMM_UNITS;i++) {
                struct functional_face_dmm_descriptor saved={0};
                if(!functional_face_runtime_lookup_creator(owner,0x1d9+i,&saved) && saved.handle==words[2]) {
                    if(unit){rc=-ENODATA;break;}unit=saved.unit;
                }
            }
            if(!unit)rc=-ESTALE;
        }
    }
    if(rc){*result=rc;*__errno_location()=saved_errno;return 1;}
    const struct functional_face_runtime_caller origin={owner,unit,FUNCTIONAL_FACE_RUNTIME_ACCEPTED,FUNCTIONAL_FACE_RUNTIME_UNIQUE_REFERENCE};
    int handled=list?functional_face_runtime_list_dispatch(id,message,&io,1,&origin,result):
        functional_face_runtime_dispatch(id,message,&io,1,&origin,result);
    *__errno_location()=saved_errno;return handled;
}
static void native_functional_face_received(unsigned int id,void *message) {
    if(functional_camera_enabled && message && real_get_source && real_msg_size) {
        int saved_errno=*__errno_location();
        functional_face_ap_received(&functional_face_ap_state,syscall(178),id,real_get_source(message),message,
            real_msg_size(message),0,functional_face_ap_record_event);
        *__errno_location()=saved_errno;
    }
    if(!__atomic_load_n(&functional_face_used,__ATOMIC_ACQUIRE) ||
       __atomic_load_n(&functional_face_owner_pid,__ATOMIC_ACQUIRE)!=getpid())return;
    int saved_errno=*__errno_location();
    if(functional_face_ticket.actual.reply)record("FUNCTIONAL_FACE_DMM_TICKET_RETAINED ","receiver_ticket_already_live=1 no_refresh=1 capture_verified=0");
    else {
        struct functional_face_runtime_ticket ticket={0};
        if(functional_face_runtime_observe(functional_face_producer_owner(),id,message,0,&ticket)==1)functional_face_ticket=ticket;
    }
    *__errno_location()=saved_errno;
}
static int native_functional_face_release(unsigned int id,void *message,int *result) {
    if(!__atomic_load_n(&functional_face_used,__ATOMIC_ACQUIRE))return 0;
    const struct functional_face_runtime_ticket *ticket=functional_face_ticket.actual.reply==(uintptr_t)message &&
        functional_face_ticket.actual.destination==id?&functional_face_ticket:0;
    if(__atomic_load_n(&functional_face_owner_pid,__ATOMIC_ACQUIRE)!=getpid()) {
        if(ticket){*result=-EXDEV;return 1;}return 0;
    }
    int saved_errno=*__errno_location();
    int handled=functional_face_runtime_release(functional_face_producer_owner(),id,message,ticket,real_free_msg,result);
    if(handled && !*result && ticket)functional_face_ticket=(struct functional_face_runtime_ticket){0};
    *__errno_location()=saved_errno;return handled;
}
static int functional_vdf_prepare(void) {
    if(functional_camera_setup_error)return functional_camera_setup_error;
    unsigned int binding=__atomic_load_n(&functional_vdf_binding,__ATOMIC_ACQUIRE);
    if(binding==2)return 0;
    if(binding)return -EBUSY;
    unsigned int expected=0;
    if(!__atomic_compare_exchange_n(&functional_vdf_binding,&expected,1,0,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE))
        return expected==2?0:-EBUSY;
    int rc=functional_vdf_path_owner_init();
    if(!rc)rc=fcam_bridge_init(record);
    if(rc)functional_camera_setup_error=rc;
    __atomic_store_n(&functional_vdf_binding,rc?3u:2u,__ATOMIC_RELEASE);
    return rc;
}
static uint64_t functional_focus_reset_hash(const unsigned char *p,size_t size){
    uint64_t hash=UINT64_C(14695981039346656037);
    for(size_t i=0;i<size;++i)hash=(hash^p[i])*UINT64_C(1099511628211);
    return hash;
}
static uint64_t functional_focus_reset_u64(const unsigned char *p){
    uint64_t value=0;for(unsigned int i=0;i<8;++i)value|=(uint64_t)p[i]<<(8*i);
    return value;
}
static int functional_focus_reset_apply(const unsigned char original[16],struct full_imaging_focus_reset_receipt *out){
    if(!original || !out || !functional_camera_enabled || functional_camera_setup_error)return -ENODEV;
    if(original[0]!=5 || original[1] || original[2]!=0x3f || original[3]!=0x40)return -ENOTSUP;
    for(unsigned int i=8;i<16;++i)if(original[i])return -ENOTSUP;
    struct native_functional_camera_control_snapshot control={0};
    native_functional_camera_control_snapshot(&control);
    if(control.owner_pid!=getpid() || !control.model_initialized || !control.start_complete ||
       !control.model_instance || control.faults)return -ENODATA;
    *out=(struct full_imaging_focus_reset_receipt){0};out->origin_fnv=functional_focus_reset_hash(original,16);
    const struct fcam_native_origin origin={FULL_IMAGING_AP,FULL_IMAGING_CP,0x403f,16,out->origin_fnv};
    struct fcam_bridge_result state_result={0},model_result={0};
    int rc=fcam_bridge_call(&origin,FCAM_OP_STATE,NULL,0,out->state,sizeof out->state,&state_result);
    if(!rc && (state_result.used!=128 || state_result.required!=128 || state_result.result_token ||
       state_result.model_instance!=control.model_instance || functional_focus_reset_u64(out->state+48)!=control.model_instance))rc=-EPROTO;
    if(!rc){
        out->canonical[0]=0x3f;out->canonical[1]=0x40;out->canonical[2]=8;
        uint64_t hash=functional_focus_reset_hash(out->state+8,40);
        for(unsigned int i=0;i<8;++i)out->canonical[24+i]=(unsigned char)(hash>>(8*i));
        rc=fcam_bridge_call(&origin,FCAM_OP_STARTUP_CONTROL,out->canonical,sizeof out->canonical,
                            out->result,sizeof out->result,&model_result);
        if(!rc && (model_result.used!=192 || model_result.required!=192 || model_result.result_token ||
           model_result.model_instance!=control.model_instance))rc=-EPROTO;
    }
    char text[440];snprintf(text,sizeof text,
        "pid=%d tid=%ld rc=%d native_fnv=%#llx model_instance=%#llx state_used=%lu state_required=%lu result_used=%lu result_required=%lu result_token=%#llx result_fnv=%#llx policy=%s physical_ASIC_verified=0 capture_verified=0",
        getpid(),syscall(178),rc,(unsigned long long)out->origin_fnv,(unsigned long long)control.model_instance,
        (unsigned long)state_result.used,(unsigned long)state_result.required,(unsigned long)model_result.used,
        (unsigned long)model_result.required,(unsigned long long)model_result.result_token,
        (unsigned long long)functional_focus_reset_hash(out->result,192),FULL_IMAGING_FOCUS_RESET_POLICY);
    record("FUNCTIONAL_FOCUS_RESET_MODEL ",text);return rc;
}
static int functional_focus_query_read(const unsigned char original[12],unsigned char state128[128]){
    if(!original || !state128 || !functional_camera_enabled || functional_camera_setup_error)return -ENODEV;
    if(original[0]!=5 || original[1] || original[2]!=0x3e || original[3]!=0x40 ||
       original[8]!=1 || original[9]!=0x0f || original[10]!=1 || original[11])return -ENOTSUP;
    struct native_functional_camera_control_snapshot control={0};
    native_functional_camera_control_snapshot(&control);
    if(control.owner_pid!=getpid() || !control.model_initialized || !control.start_complete ||
       !control.model_instance || control.faults)return -ENODATA;
    uint64_t hash=functional_focus_reset_hash(original,12);
    const struct fcam_native_origin origin={FULL_IMAGING_AP,FULL_IMAGING_CP,0x403e,12,hash};
    struct fcam_bridge_result state_result={0};
    for(unsigned i=0;i<128;++i)state128[i]=0;
    int rc=fcam_bridge_call(&origin,FCAM_OP_STATE,NULL,0,state128,128,&state_result);
    if(!rc && (state_result.used!=128 || state_result.required!=128 || state_result.result_token ||
       state_result.model_instance!=control.model_instance || functional_focus_reset_u64(state128+48)!=control.model_instance))rc=-EPROTO;
    char text[512];snprintf(text,sizeof text,
        "pid=%d tid=%ld rc=%d native_fnv=%#llx model_instance=%#llx state_used=%lu state_required=%lu result_token=%#llx state_fnv=%#llx policy=%s physical_ASIC_verified=0 capture_verified=0",
        getpid(),syscall(178),rc,(unsigned long long)hash,(unsigned long long)control.model_instance,
        (unsigned long)state_result.used,(unsigned long)state_result.required,(unsigned long long)state_result.result_token,
        (unsigned long long)functional_focus_reset_hash(state128,128),FULL_IMAGING_FOCUS_QUERY_POLICY);
    record("FUNCTIONAL_CAMERA_FOCUS_QUERY_MODEL ",text);return rc;
}
static int functional_mpr_prepare(void) {
    if(functional_camera_setup_error)return functional_camera_setup_error;
    unsigned int binding=__atomic_load_n(&functional_mpr_binding,__ATOMIC_ACQUIRE);
    if(binding==2)return 0;
    if(binding)return -EBUSY;
    struct native_functional_camera_control_snapshot control={0};
    native_functional_camera_control_snapshot(&control);
    if(!control.model_initialized || !control.start_complete || control.faults)return -ENODATA;
    unsigned int expected=0;
    if(!__atomic_compare_exchange_n(&functional_mpr_binding,&expected,1,0,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE))
        return expected==2?0:-EBUSY;
    int rc=functional_mpr_codec_owner_init();
    void *anchor=0;Dl_info info={0};
    if(!rc && real_dlopen && real_dlsym){
        functional_mpr_library_handle=real_dlopen("libmpr.so",6); /* NOW|NOLOAD */
        if(functional_mpr_library_handle)
            anchor=real_dlsym(functional_mpr_library_handle,"_ZN3mpr5Codec17CallbackFromAvbbcEPvS1_");
    }
    if(!rc && (!anchor || !real_dladdr || !real_dladdr(anchor,&info) || !info.dli_fbase ||
       (uintptr_t)anchor-(uintptr_t)info.dli_fbase!=0x283e74u))rc=-ELIBBAD;
    if(!rc)rc=functional_mpr_codec_bind((uintptr_t)info.dli_fbase,FUNCTIONAL_MPR_CODEC_LIBRARY_SHA256);
    __atomic_store_n(&functional_mpr_binding,rc?3u:2u,__ATOMIC_RELEASE);
    char text[300];snprintf(text,sizeof text,
        "pid=%d rc=%d library_base=%p host_verified_library_sha256=%s actual_symbol_offset=0x283e74 physical_ASIC_verified=0 capture_verified=0",
        getpid(),rc,info.dli_fbase,FUNCTIONAL_MPR_CODEC_LIBRARY_SHA256);
    record("FUNCTIONAL_MPR_BIND ",text);return rc;
}
static int functional_capture_reserve_resources(void) {return tracked_native_reserve_resources(32);}
static int functional_capture_predecessors_ready(void) {
    if(functional_camera_setup_error || !cp302c_no_transition_predecessors_ready())return 0;
    struct native_functional_camera_control_snapshot control={0};
    struct functional_vdf_path_snapshot path={0};
    struct functional_still_format_snapshot format={0};
    struct full_imaging_snapshot imaging={0};
    native_functional_camera_control_snapshot(&control);functional_vdf_path_snapshot(&path);
    functional_still_format_snapshot(&format);full_imaging_snapshot(&imaging);
    return control.owner_pid==getpid() && control.initialized && control.model_initialized && control.start_complete &&
        control.mode1_complete && control.mode_complete && control.notification_ap_consumed && control.model_instance &&
        !control.busy && !control.guard_held && !control.faults &&
        path.owner_pid==getpid() && path.initialized && path.model_complete && path.ap_consumed &&
        path.model_instance==control.model_instance && !path.busy && !path.guard_held && !path.faults &&
        format.owner_pid==getpid() && format.initialized && format.state_valid && format.model_complete &&
        format.ap_consumed && format.completed_cycles && format.model_instance==control.model_instance &&
        !format.busy && !format.guard_held && !format.faults && !format.retained &&
        imaging.functional_owner_pid==getpid() && imaging.functional_enabled && !imaging.functional_busy &&
        !imaging.suppressed && !(imaging.effective&~FULL_IMAGING_POWER_ON_INHIBIT) && !imaging.live_replies && !imaging.faults;
}
static int functional_bb_timecode_reserve_resources(void) {return tracked_native_reserve_resources(37);}
static int functional_bb_timecode_predecessors_ready(void) {
    struct native_functional_camera_ou_crank_snapshot ou={0};
    struct native_functional_camera_control_snapshot control={0};
    struct native_functional_camera_parameter_snapshot bank={0};
    struct native_functional_camera_crank_snapshot crank={0};
    struct native_functional_camera_movie_format_snapshot movie={0};
    struct full_bb_set_mode_snapshot bb={0};
    native_functional_camera_ou_crank_snapshot(&ou);native_functional_camera_control_snapshot(&control);
    native_functional_camera_parameter_snapshot(&bank);native_functional_camera_crank_snapshot(&crank);
    native_functional_camera_movie_format_snapshot(&movie);full_bb_set_mode_snapshot(&bb);
    int control_ready=control.owner_pid==getpid() && control.initialized && control.functional_model &&
        control.model_initialized && control.business_ready && control.start_complete && control.mode1_complete &&
        control.mode_complete && control.notification_ap_consumed && control.model_instance &&
        !control.busy && !control.guard_held && !control.faults;
    int bb_ready=bb.owner_pid==getpid() && bb.initialized && bb.clean_completion && bb.ap_consumed &&
        !bb.busy && !bb.pending && !bb.guard_held && !bb.faults && !bb.retained_request && !bb.live_reply &&
        !bb.retained_reply && !bb.retained_cleanup;
    int upstream_unstarted=!bank.model_called && !bank.transaction && !bank.commits && !bank.released &&
        !bank.busy && !bank.guard_held && !bank.faults && !bank.retained_request &&
        !bank.model_rc && !bank.free_rc && !bank.error &&
        !crank.model_called && !crank.transaction && !crank.requests && !crank.commits && !crank.completions &&
        !crank.busy && !crank.guard_held && !crank.faults && !crank.retained_request && !crank.retained_reply &&
        !crank.error && !movie.model_called && !movie.transaction && !movie.requests && !movie.commits &&
        !movie.completions && !movie.busy && !movie.guard_held && !movie.faults && !movie.retained_request &&
        !movie.retained_reply && !movie.error;
    int ou_unstarted=!ou.transaction && !ou.requests && !ou.commits && !ou.verified_commits &&
        !ou.completions && !ou.released && !ou.model_called && !ou.model_committed && !ou.verified &&
        !ou.owned && !ou.complete && !ou.busy && !ou.guard_held && !ou.guard_fault && !ou.faults &&
        !ou.releasing && !ou.retained_request && !ou.before_rc && !ou.model_rc && !ou.after_rc &&
        !ou.validation_rc && !ou.free_rc && !ou.error;
    int episode_ready=functional_bb_timecode_dispatch_command==0x0401 && control_ready && bb_ready &&
        bb.operation_mode_valid && bb.operation_mode==0 && upstream_unstarted && ou_unstarted;
    unsigned int episode_generation=__atomic_load_n(&functional_bb_timecode_wake_episode_generation,__ATOMIC_ACQUIRE);
    if(functional_bb_timecode_episode_guard_passed) {
        if(episode_ready && functional_bb_timecode_episode_guard_passed==episode_generation)return 1;
        return 0;
    }
    int episode_pid=__atomic_load_n(&functional_bb_timecode_wake_episode_pid,__ATOMIC_ACQUIRE);
    if(episode_pid==getpid()) {
        if(!episode_ready) {
            int expected=episode_pid;
            if(__atomic_compare_exchange_n(&functional_bb_timecode_wake_episode_pid,&expected,0,0,
                __ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE))
                __atomic_add_fetch(&functional_bb_timecode_wake_episode_generation,1u,__ATOMIC_ACQ_REL);
        } else {
            int expected=episode_pid;
            if(!__atomic_compare_exchange_n(&functional_bb_timecode_wake_episode_pid,&expected,0,0,
                __ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE))return 0;
            if(!episode_generation || episode_generation!=__atomic_load_n(
                &functional_bb_timecode_wake_episode_generation,__ATOMIC_ACQUIRE))return 0;
            functional_bb_timecode_episode_guard_passed=episode_generation;
            return 1;
        }
    }
    if(!functional_cp_ou_crank_control_predecessors_ready())return 0;
    return bb_ready && ou.owner_pid==getpid() && ou.initialized &&
        ou.model_called && ou.model_committed && ou.verified && ou.owned && ou.complete && ou.request_freed &&
        ou.model_instance==control.model_instance && ou.transaction && ou.ou_generation &&
        ou.requests==ou.commits && ou.commits==ou.verified_commits && ou.verified_commits==ou.completions &&
        ou.completions==ou.released && ou.sender_tid>0 && ou.free_tid==ou.sender_tid &&
        !ou.busy && !ou.guard_held && !ou.guard_fault && !ou.faults && !ou.releasing && !ou.retained_request &&
        !ou.before_rc && !ou.model_rc && !ou.after_rc && !ou.validation_rc && !ou.free_rc && !ou.error &&
        ou.config_generation==ou.before_config_generation+1 && ou.mode==0 &&
        native_ou_crank_hash(ou.receipt,sizeof ou.receipt)==ou.receipt_fnv1a64 &&
        !memcmp(ou.receipt+80,ou.after_state,sizeof ou.after_state);
}
static int native_bb_timecode_input_audit(unsigned int destination,void *request,void *caller) {
    if(functional_bb_timecode_audit_pid!=(unsigned int)getpid())return -ESTALE;
    if(!request || !real_msg_size || !real_get_source || real_msg_size(request)!=10)return -ENOTSUP;
    int saved_errno=*__errno_location();unsigned int source=real_get_source(request);
    Dl_info info={0};unsigned long raw_caller=0;int bound=0;
    if(caller && appfw_base && real_dladdr && real_dladdr(caller,&info) && info.dli_fname &&
       (unsigned long)info.dli_fbase==appfw_base && (unsigned long)caller>=appfw_base) {
        size_t length=strlen(info.dli_fname);raw_caller=(unsigned long)caller-appfw_base;
        bound=length>=8 && !strcmp(info.dli_fname+length-8,"appFw.so") &&
            (length==8 || info.dli_fname[length-9]=='/') && raw_caller==0x34e56e8u;
    }
    unsigned long long sequence=__atomic_load_n(&functional_bb_timecode_audit_sequence,__ATOMIC_ACQUIRE);
    for(;;) {
        if(sequence==UINT64_MAX){*__errno_location()=saved_errno;return -EOVERFLOW;}
        if(__atomic_compare_exchange_n(&functional_bb_timecode_audit_sequence,&sequence,sequence+1,0,
            __ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE)){++sequence;break;}
    }
    const unsigned char *p=request;char raw[21],text[700];
    for(unsigned int i=0;i<10;i++)snprintf(raw+2*i,3,"%02x",p[i]);
    snprintf(text,sizeof text,
        "pid=%d tid=%ld sequence=%llu pointer=%p source=%#x destination=0x92840747 command=%#x bytes=10 raw=%s fnv1a64=%016llx producer_return=%p appfw_base=%#lx caller_raw=%#lx original_sender_bound=%u consumed=0 state_verified=0 diagnostic_only=1 original_CP=0 physical_ASIC_verified=0 capture_verified=0",
        getpid(),syscall(178),sequence,request,source,(unsigned int)p[2]|(unsigned int)p[3]<<8,raw,
        (unsigned long long)native_ou_crank_hash(p,10),caller,appfw_base,raw_caller,(unsigned int)bound);
    record("NATIVE_BB_TIMECODE_INPUT_AUDIT ",text);*__errno_location()=saved_errno;
    return destination==FULL_BB_TIMECODE_CONTROL_CP && (source>>28)==8 && (source&0x0fffffffu) && bound?0:-ELIBBAD;
}
static int native_bb_timecode_preset_input_audit(unsigned int destination,void *request,void *caller) {
    if(functional_bb_timecode_audit_pid!=(unsigned int)getpid())return -ESTALE;
    if(!request || !real_msg_size || !real_get_source)return -ENOTSUP;
    unsigned int bytes=real_msg_size(request);const unsigned char *p=request;
    if(bytes!=10 && bytes!=12)return -ENOTSUP;
    unsigned int command=p[2]|(unsigned int)p[3]<<8;
    if(!((command==0x0409u && bytes==10) || (command==0x040au && bytes==12)) ||
       p[0]!=0x0d || p[1]!=0x20 || p[4]!=bytes || p[5] || p[6]!=1 || p[7]!=0x80 ||
       (command==0x0409u && (p[8]>1 || p[9])))return -EINVAL;
    int saved_errno=*__errno_location();unsigned int source=real_get_source(request);
    Dl_info info={0};unsigned long raw_caller=0;int bound=0;
    if(caller && appfw_base && real_dladdr && real_dladdr(caller,&info) && info.dli_fname &&
       (unsigned long)info.dli_fbase==appfw_base && (unsigned long)caller>=appfw_base) {
        size_t length=strlen(info.dli_fname);raw_caller=(unsigned long)caller-appfw_base;
        bound=length>=8 && !strcmp(info.dli_fname+length-8,"appFw.so") &&
            (length==8 || info.dli_fname[length-9]=='/') && raw_caller==0x34e56e8u;
    }
    unsigned long long sequence=__atomic_load_n(&functional_bb_timecode_preset_audit_sequence,__ATOMIC_ACQUIRE);
    for(;;) {
        if(sequence==UINT64_MAX){*__errno_location()=saved_errno;return -EOVERFLOW;}
        if(__atomic_compare_exchange_n(&functional_bb_timecode_preset_audit_sequence,&sequence,sequence+1,0,
            __ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE)){++sequence;break;}
    }
    char raw[25],text[700];
    for(unsigned int i=0;i<bytes;i++)snprintf(raw+2*i,3,"%02x",p[i]);
    snprintf(text,sizeof text,
        "pid=%d tid=%ld sequence=%llu pointer=%p source=%#x destination=0x92840747 command=%#x bytes=%u raw=%s fnv1a64=%016llx producer_return=%p appfw_base=%#lx caller_raw=%#lx original_sender_bound=%u consumed=0 state_verified=0 diagnostic_only=1 original_CP=0 physical_ASIC_verified=0 capture_verified=0",
        getpid(),syscall(178),sequence,request,source,command,bytes,raw,
        (unsigned long long)native_ou_crank_hash(p,bytes),caller,appfw_base,raw_caller,(unsigned int)bound);
    record("NATIVE_BB_TIMECODE_PRESET_INPUT_AUDIT ",text);*__errno_location()=saved_errno;
    return destination==FULL_BB_TIMECODE_CONTROL_CP && (source>>28)==8 && (source&0x0fffffffu) && bound?0:-ELIBBAD;
}
struct functional_face_native_proc_birth {
    int owner_pid,error;int64_t owner_tid;uint64_t observation,allocation_token;unsigned int attempted;
    struct functional_face_proc_unit row;
};
static _Thread_local struct functional_face_native_proc_birth functional_face_native_proc_births[4];
static unsigned int functional_face_native_proc_busy;
/* Protected by proc_busy; software identity is minted only at original birth. */
static uint64_t functional_face_native_allocation_serial;
static int functional_face_native_proc_read(unsigned int unit,unsigned int handle,uint64_t observation,
    unsigned int pass,struct functional_face_proc_unit *out) {
    const size_t capacity=2u*1024u*1024u;unsigned char *raw=malloc(capacity);if(!raw)return -ENOMEM;
    size_t used=0;int rc=0,eof=0,fd=open("/proc/udm/dmm_units",0);
    if(fd<0)rc=-*__errno_location();
    else {
        for(unsigned int tries=0;tries<32 && !eof && !rc;tries++) {
            if(used==capacity){rc=-E2BIG;break;}
            long n=read(fd,raw+used,capacity-used);
            if(n<0)rc=-*__errno_location();else if(!n)eof=1;
            else if((unsigned long)n>capacity-used)rc=-EIO;else used+=(size_t)n;
        }
        if(!rc && !eof)rc=-EIO;
        int closed=close(fd);if(!rc && closed)rc=-*__errno_location();
    }
    struct functional_face_proc_unit row={0};
    if(!rc)rc=functional_face_proc_unit_parse(raw,used,unit,handle,&row);
    if(!rc && (row.row_offset>used || row.row_bytes>used-row.row_offset))rc=-EPROTO;
    uint64_t digest=UINT64_C(14695981039346656037);
    for(size_t i=0;i<used;i++){digest^=raw[i];digest*=UINT64_C(1099511628211);}
    char text[900];snprintf(text,sizeof text,
        "pid=%d tid=%ld birth_observation=%llu pass=%u unit=%#x handle=%#x eof=%d table_bytes=%lu table_fnv=%#llx parse_rc=%d diagnostic_only=1 atomic_snapshot_verified=0 competing_readers_excluded=0 allocation_pin_verified=0 capture_verified=0",
        getpid(),syscall(178),(unsigned long long)observation,pass,unit,handle,eof,(unsigned long)used,(unsigned long long)digest,rc);
    record("FUNCTIONAL_FACE_DMM_PROC_READ ",text);
    if(!rc) {
        for(size_t offset=0;offset<row.row_bytes;offset+=128) {
            size_t n=row.row_bytes-offset;if(n>128)n=128;char hex[257];
            for(size_t i=0;i<n;i++)snprintf(hex+2*i,3,"%02x",raw[row.row_offset+offset+i]);
            snprintf(text,sizeof text,"pid=%d tid=%ld birth_observation=%llu pass=%u row_offset=%lu row_bytes=%lu chunk_offset=%lu chunk_bytes=%lu raw=%s diagnostic_only=1",
                getpid(),syscall(178),(unsigned long long)observation,pass,(unsigned long)row.row_offset,
                (unsigned long)row.row_bytes,(unsigned long)offset,(unsigned long)n,hex);
            record("FUNCTIONAL_FACE_DMM_PROC_ROW ",text);
        }
        *out=row;
    }
    free(raw);return rc;
}
static int functional_face_native_proc_same(const struct functional_face_proc_unit *a,const struct functional_face_proc_unit *b) {
    return a->handle==b->handle && a->unit==b->unit && a->state==b->state && a->owners==b->owners &&
        a->opens==b->opens && a->shares==b->shares && a->generation==b->generation && a->relation==b->relation &&
        a->extent_id==b->extent_id && a->segments==b->segments && a->address==b->address && a->bytes==b->bytes;
}
static void functional_face_native_birth_observe(const struct functional_face_ap_observer *s) {
    if(!functional_camera_enabled || s!=&functional_face_ap_state || s->owner_pid!=getpid() || s->sender_tid!=syscall(178) ||
       s->op!=0x20 || s->unit<0x1d9 || s->unit>0x1dc || s->active || s->free_attempts!=1 || s->free_result)return;
    struct functional_face_ap_birth fact={0};uint32_t handle=0;
    for(unsigned int i=0;i<4;i++)handle|=(uint32_t)s->reply_wire[12+i]<<(8*i);
    if(functional_face_ap_observed_birth(s,syscall(178),s->unit,handle,&fact) || fact.observation_sequence!=s->sequence || fact.any_free_observed)return;
    struct functional_face_native_proc_birth *b=&functional_face_native_proc_births[s->unit-0x1d9];
    if(b->attempted)return;
    int saved_errno=*__errno_location();b->attempted=1;b->owner_pid=getpid();b->owner_tid=syscall(178);b->observation=s->sequence;
    unsigned int expected=0;int locked=__atomic_compare_exchange_n(&functional_face_native_proc_busy,&expected,1,0,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE);
    struct functional_face_proc_unit first={0},second={0};int rc=locked?0:-EBUSY;
    if(!rc)rc=functional_face_native_proc_read(s->unit,handle,s->sequence,1,&first);
    if(!rc)rc=functional_face_native_proc_read(s->unit,handle,s->sequence,2,&second);
    if(!rc && (!functional_face_native_proc_same(&first,&second) || first.state!=1 || first.owners!=1 || first.opens || first.shares))rc=-ESTALE;
    if(!rc && functional_face_native_allocation_serial==UINT64_C(0x0000ffffffffffff))rc=-EOVERFLOW;
    if(!rc) {
        b->row=first;
        b->allocation_token=UINT64_C(0xface000000000000)|++functional_face_native_allocation_serial;
    }
    b->error=rc;if(locked)__atomic_store_n(&functional_face_native_proc_busy,0,__ATOMIC_RELEASE);
    char text[700];snprintf(text,sizeof text,
        "pid=%d tid=%ld birth_observation=%llu unit=%#x handle=%#x capture_rc=%d software_allocation_token=%#llx relation=%#x generation=%u owners=%u opens=%u state=%u address=%#llx bytes=%lu extent_id=%#x diagnostic_only=1 observed_at_original_birth=1 native_birth_complete=0 allocation_pin_verified=0 source_memory_ready=0 physical_verified=0 capture_verified=0",
        getpid(),syscall(178),(unsigned long long)s->sequence,s->unit,handle,rc,(unsigned long long)b->allocation_token,first.relation,first.generation,first.owners,
        first.opens,first.state,(unsigned long long)first.address,(unsigned long)first.bytes,first.extent_id);
    record("FUNCTIONAL_FACE_DMM_PROC_BIRTH ",text);*__errno_location()=saved_errno;
}
struct functional_face_native_dmm_input { uint32_t unit,chip,handle; };
struct functional_face_native_dmm_result { uint32_t unit,handle;uint64_t address;uint32_t bytes,reserved,error,padding; };
_Static_assert(sizeof(struct functional_face_native_dmm_input)==12,"original DMM input ABI");
_Static_assert(sizeof(struct functional_face_native_dmm_result)==32,"original DMM result includes error at +18h");
static int functional_face_native_ap_command(void *context,unsigned int op,unsigned int unit,unsigned int handle,
    struct functional_face_ap_observer *observation) {
    (void)context;
    if(!functional_camera_enabled || !observation || !appfw_base || !real_dladdr || unit<0x1d9 || unit>0x1db)return -ENODATA;
    int saved_errno=*__errno_location();int64_t tid=syscall(178);struct functional_face_ap_birth birth={0};
    int rc=functional_face_ap_observed_birth(&functional_face_ap_state,tid,unit,handle,&birth);
    if(rc){*__errno_location()=saved_errno;return rc;}
    if(functional_face_ap_state.active || functional_face_ap_state.sequence==UINT64_MAX) {
        *__errno_location()=saved_errno;return -EBUSY;
    }
    unsigned long entry=op==0x21?0x3552b3c:op==0x24?0x355258c:op==0x25?0x35527c8:op==0x23?0x35523b0:0;
    if(!entry){*__errno_location()=saved_errno;return -ENOTSUP;}
    if(appfw_base>UINTPTR_MAX-entry){*__errno_location()=saved_errno;return -EOVERFLOW;}
    uintptr_t address=appfw_base+entry;Dl_info info={0};uint64_t first=0,second=0;long a=-1,b=-1;
    if(real_dladdr((void *)address,&info) && (uintptr_t)info.dli_fbase==appfw_base && info.dli_fname) {
        size_t n=strlen(info.dli_fname);
        if(n>=8 && !strcmp(info.dli_fname+n-8,"appFw.so") && (n==8 || info.dli_fname[n-9]=='/')) {
            int fd=open("/proc/self/mem",0);
            if(fd>=0){a=pread(fd,&first,8,(long)address);b=pread(fd,&second,8,(long)address);close(fd);}
        }
    }
    if(a!=8 || b!=8 || first!=UINT64_C(0x910003fda9ba7bfd) || second!=first) {
        *__errno_location()=saved_errno;return -ELIBBAD;
    }
    uint64_t before=functional_face_ap_state.sequence;
    struct functional_face_native_dmm_input input={unit,0,handle};
    struct functional_face_native_dmm_result output={0};int native_error=0;
    if(op==0x21 || op==0x24) {
        ((void (*)(const struct functional_face_native_dmm_input *,struct functional_face_native_dmm_result *))address)(&input,&output);
        native_error=(int)output.error;
    } else if(op==0x25) {
        ((void (*)(const uint32_t *,int *))address)(&input.handle,&native_error);
    } else native_error=((int (*)(uint32_t,unsigned int))address)(handle,0);
    *observation=functional_face_ap_state;
    if(native_error)rc=-EIO;
    else if(observation->owner_pid!=getpid() || observation->sender_tid!=tid || observation->sequence!=before+1 ||
        observation->op!=op || observation->active || !observation->send_seen || observation->send_result ||
        !observation->received || observation->free_attempts!=1 || observation->free_result)rc=-ENODATA;
    else rc=0;
    char text[450];snprintf(text,sizeof text,
        "pid=%d tid=%ld op=%#x unit=%#x handle=%#x helper_va=%#lx birth_observation=%llu transaction=%llu helper_error=%d capture_rc=%d result_storage_bytes=32 original_api_invoked=1 raw_ticket_capture_only=1 allocation_pin_verified=0 physical_verified=0 capture_verified=0",
        getpid(),syscall(178),op,unit,handle,entry,(unsigned long long)birth.observation_sequence,
        (unsigned long long)observation->sequence,native_error,rc);
    record("FUNCTIONAL_FACE_DMM_NATIVE_AP_COMMAND ",text);*__errno_location()=saved_errno;return rc;
}
static unsigned int record_osd_transport(const char *prefix, unsigned int id, const void *message) {
    if (!getenv("MENU_OSD_OBSERVE")) return 0;
    unsigned int local = id & 0x7fffffffu;
    if (local != 0x0280074d && local != 0x0280084d && local != 0x0280084e &&
        local != 0x0288076c && local != 0x028808e1) return 0;
    static unsigned int total;
    unsigned int count = __atomic_add_fetch(&total, 1, __ATOMIC_RELAXED);
    if (count > 128) {
        if (count == 129) record("OSD_TRANSPORT_LIMIT ", "first 128 send/receive observations; later calls forwarded");
        return 0;
    }
    unsigned int size = message && real_msg_size ? real_msg_size((void *)message) : 0;
    unsigned int shown = size < 96 ? size : 96;
    const unsigned char *p = message;
    const char digits[] = "0123456789abcdef";
    char hex[193], text[448];
    for (unsigned int i = 0; i < shown; ++i) { hex[2*i] = digits[p[i] >> 4]; hex[2*i+1] = digits[p[i] & 15]; }
    hex[2*shown] = 0;
    snprintf(text, sizeof text, "call=%u tid=%ld endpoint=%#x source=%#x bytes=%u shown=%u payload=%s",
             count, syscall(178), id, message && real_get_source ? real_get_source((void *)message) : 0,
             size, shown, hex);
    record(prefix, text);
    return count;
}
static void native_hdmi_video_progress(void) {
    if(!pinmem_hdmi_video_connection_enabled)return;
    int saved_errno=*__errno_location();
    full_pinmem_hdmi_video_connection_progress();
    *__errno_location()=saved_errno;
}
static int functional_face_source_current_metadata(void *context,unsigned int unit,unsigned int handle,
    struct functional_face_proc_unit *out) {
    (void)context;
    if(!functional_camera_enabled || !out || unit<0x1d9 || unit>0x1db)return -ENODATA;
    int saved_errno=*__errno_location(),rc=0;int64_t tid=syscall(178);
    const struct functional_face_native_proc_birth *b=&functional_face_native_proc_births[unit-0x1d9];
    struct functional_face_ap_birth fact={0};
    if(!b->attempted || b->error || !b->allocation_token || b->owner_pid!=getpid() || b->owner_tid!=tid ||
       b->row.unit!=unit || b->row.handle!=handle)rc=-ESTALE;
    if(!rc)rc=functional_face_ap_observed_birth(&functional_face_ap_state,tid,unit,handle,&fact);
    if(!rc && fact.observation_sequence!=b->observation)rc=-ESTALE;
    if(!rc && functional_face_ap_state.active)rc=-EBUSY;
    unsigned int expected=0;int locked=0;
    if(!rc) {
        locked=__atomic_compare_exchange_n(&functional_face_native_proc_busy,&expected,1,0,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE);
        if(!locked)rc=-EBUSY;
    }
    struct functional_face_proc_unit first={0},second={0};
    if(!rc)rc=functional_face_native_proc_read(unit,handle,b->observation,3,&first);
    if(!rc)rc=functional_face_native_proc_read(unit,handle,b->observation,4,&second);
    if(!rc && !functional_face_native_proc_same(&first,&second))rc=-ESTALE;
    if(locked)__atomic_store_n(&functional_face_native_proc_busy,0,__ATOMIC_RELEASE);
    if(!rc)*out=first;
    char text[650];snprintf(text,sizeof text,
        "pid=%d tid=%ld unit=%#x handle=%#x birth_observation=%llu native_transaction=%llu software_allocation_token=%#llx rc=%d relation=%#x generation=%u owners=%u opens=%u state=%u address=%#llx bytes=%lu extent_id=%#x shares=%u segments=%u diagnostic_only=1 native_atomicity_verified=0 original_global_writer_exclusion_verified=0 capture_verified=0",
        getpid(),syscall(178),unit,handle,(unsigned long long)b->observation,
        (unsigned long long)functional_face_ap_state.sequence,(unsigned long long)b->allocation_token,rc,
        first.relation,first.generation,first.owners,first.opens,first.state,(unsigned long long)first.address,(unsigned long)first.bytes,
        first.extent_id,first.shares,first.segments);
    record("FUNCTIONAL_FACE_SOURCE_CURRENT_METADATA ",text);*__errno_location()=saved_errno;return rc;
}
struct functional_face_sdk_origin {
    struct functional_face_api_request request;
    struct functional_face_dmm_descriptor destination;
    struct functional_face_ap_birth birth;
    uintptr_t frame,input_pointer;
    uint64_t allocation_token;
    unsigned char api40[40],source_descriptor[8],destination_descriptor[8];
    unsigned int unit,native_metadata_observed;
};
struct functional_face_sdk_frame_reader { int fd;uintptr_t frame; };
static long functional_face_sdk_frame_read(void *opaque,uintptr_t address,void *out,size_t bytes) {
    const struct functional_face_sdk_frame_reader *r=opaque;
    if(!r || r->fd<0 || !out || bytes!=8 || (address!=r->frame+0x68 && address!=r->frame+0x70))return -ERANGE;
    return pread(r->fd,out,bytes,(long)address);
}
static int functional_face_sdk_origin(void *caller,const void *api_pointer,struct functional_face_sdk_origin *out) {
    if(!functional_camera_enabled || !caller || !api_pointer || !out || !appfw_base || !real_dladdr)return -ENODATA;
    int saved_errno=*__errno_location(),rc=-ELIBBAD,fd=-1;uintptr_t p=(uintptr_t)api_pointer;
    struct functional_face_sdk_origin candidate={0};Dl_info info={0};unsigned char first[40],second[40];
    uint64_t code1=0,code2=0,callback1=0,callback2=0;uint32_t context1=0,context2=0;
    if(appfw_base>UINTPTR_MAX-0x35150c8 || (uintptr_t)caller!=appfw_base+0x35150c8 ||
       p<0xb8 || p>INT64_MAX-40 || ((p-0xb8)&15u))goto done;
    if(!real_dladdr(caller,&info) || (uintptr_t)info.dli_fbase!=appfw_base || !info.dli_fname)goto done;
    size_t n=strlen(info.dli_fname);
    if(n<8 || strcmp(info.dli_fname+n-8,"appFw.so") || (n!=8 && info.dli_fname[n-9]!='/'))goto done;
    fd=open("/proc/self/mem",0);if(fd<0){rc=-ENODATA;goto done;}
    if(pread(fd,&code1,8,(long)((uintptr_t)caller-8))!=8 || pread(fd,&code2,8,(long)((uintptr_t)caller-8))!=8 ||
       code1!=UINT64_C(0x978520739102e3a0) || code2!=code1)goto done;
    if(pread(fd,&callback1,8,(long)(appfw_base+0x3514c88))!=8 ||
       pread(fd,&callback2,8,(long)(appfw_base+0x3514c88))!=8 ||
       callback1!=UINT64_C(0x910003fda9b97bfd) || callback2!=callback1)goto done;
    rc=-EIO;
    if(pread(fd,first,40,(long)p)!=40 || pread(fd,second,40,(long)p)!=40)goto done;
    if(memcmp(first,second,40)){rc=-ESTALE;goto done;}
    candidate.frame=p-0xb8;candidate.input_pointer=p;memcpy(candidate.api40,first,40);
    struct functional_face_sdk_frame_reader reader={fd,candidate.frame};
    rc=functional_face_transfer_decode_api40(first,40,functional_face_sdk_frame_read,&reader,&candidate.request);
    if(rc)goto done;
    if(candidate.request.source_descriptor!=candidate.frame+0x68 || candidate.request.destination_descriptor!=candidate.frame+0x70 ||
       candidate.request.callback!=appfw_base+0x3514c88 || candidate.request.callback_context!=candidate.frame+0x60 ||
       candidate.request.input.source_offset || candidate.request.input.destination_offset){rc=-EPROTO;goto done;}
    for(unsigned int i=0;i<4;i++) {
        candidate.source_descriptor[i]=(unsigned char)(candidate.request.input.source_handle>>(8*i));
        candidate.destination_descriptor[i]=(unsigned char)(candidate.request.input.destination_handle>>(8*i));
    }
    if(pread(fd,&context1,4,(long)(candidate.frame+0x60))!=4 ||
       pread(fd,&context2,4,(long)(candidate.frame+0x60))!=4){rc=-EIO;goto done;}
    if(context1!=context2 || context1!=candidate.request.input.source_handle){rc=-ESTALE;goto done;}
    unsigned int bytes=candidate.request.input.bytes;
    candidate.unit=bytes==0x64000?0x1d9:bytes==0xc800?0x1da:bytes==0xd100?0x1db:0;
    if(!candidate.unit){rc=-ENOTSUP;goto done;}
    rc=functional_face_runtime_lookup_creator(functional_face_producer_owner(),candidate.unit,&candidate.destination);
    if(rc)goto done;
    if(candidate.destination.handle!=candidate.request.input.destination_handle || candidate.destination.bytes!=bytes){rc=-ESTALE;goto done;}
    rc=functional_face_ap_observed_birth(&functional_face_ap_state,syscall(178),candidate.unit,
        candidate.request.input.source_handle,&candidate.birth);
    if(rc)goto done;
    if(candidate.birth.any_free_observed){rc=-ESTALE;goto done;}
    const struct functional_face_native_proc_birth *b=&functional_face_native_proc_births[candidate.unit-0x1d9];
    candidate.native_metadata_observed=b->attempted && !b->error && b->owner_pid==getpid() && b->owner_tid==syscall(178) &&
        b->observation==candidate.birth.observation_sequence && b->row.handle==candidate.birth.handle && b->row.unit==candidate.unit;
    if(candidate.native_metadata_observed)candidate.allocation_token=b->allocation_token;
    *out=candidate;
 done:
    if(fd>=0)close(fd);
    char text[650];snprintf(text,sizeof text,
        "pid=%d tid=%ld caller=%p api=%p frame=%#llx unit=%#x rc=%d source_birth=%llu native_metadata_observed=%u original_caller_bound=%u provider_bound=0 source_memory_ready=0 allocation_pin_verified=0 capture_verified=0",
        getpid(),syscall(178),caller,api_pointer,(unsigned long long)candidate.frame,candidate.unit,rc,
        (unsigned long long)candidate.birth.observation_sequence,candidate.native_metadata_observed,rc==0);
    record("FUNCTIONAL_FACE_DMM_API40_ORIGIN ",text);*__errno_location()=saved_errno;return rc;
}
struct functional_face_source_transaction {
    struct functional_face_source_snapshot source;
    struct functional_face_sdk sdk;
    struct functional_face_sdk_origin origin;
    struct functional_face_sdk_frame_reader reader;
    unsigned int initialized,callback_invoked,callback_returned;
};
static _Thread_local struct functional_face_source_transaction functional_face_source_transactions[3];
static int functional_face_source_callback(void *opaque,uintptr_t callback,int32_t status,uintptr_t context) {
    struct functional_face_source_transaction *s=opaque;
    if(!s || status || s->callback_invoked || !s->initialized ||
       s->source.config.owner_pid!=getpid() || s->source.config.owner_tid!=syscall(178) ||
       callback!=s->origin.request.callback || context!=s->origin.request.callback_context ||
       !s->sdk.last.copy.content_complete || s->sdk.last.copy.source_release_result ||
       s->sdk.last.copy.destination_release_result || s->source.owner_live || s->source.open_live ||
       s->source.snapshot_live || s->source.provider_may_retain)return -ESTALE;
    if(!appfw_base || appfw_base>UINTPTR_MAX-0x3514c88 || callback!=appfw_base+0x3514c88 ||
       context!=s->origin.frame+0x60 || !real_dladdr)return -ELIBBAD;
    Dl_info info={0};uint64_t code1=0,code2=0;uint32_t handle1=0,handle2=0;
    if(!real_dladdr((void *)callback,&info) || (uintptr_t)info.dli_fbase!=appfw_base || !info.dli_fname)return -ELIBBAD;
    size_t n=strlen(info.dli_fname);
    if(n<8 || strcmp(info.dli_fname+n-8,"appFw.so") || (n!=8 && info.dli_fname[n-9]!='/'))return -ELIBBAD;
    if(pread(s->reader.fd,&code1,8,(long)callback)!=8 || pread(s->reader.fd,&code2,8,(long)callback)!=8 ||
       code1!=UINT64_C(0x910003fda9b97bfd) || code2!=code1 ||
       pread(s->reader.fd,&handle1,4,(long)context)!=4 || pread(s->reader.fd,&handle2,4,(long)context)!=4 ||
       handle1!=handle2 || handle1!=s->origin.birth.handle)return -ESTALE;
    s->callback_invoked=1;
    char text[700];snprintf(text,sizeof text,
        "pid=%d tid=%ld unit=%#x allocation_token=%#llx model_instance=%#llx snapshot_token=%#llx callback=%#llx context=%#llx source_fnv=%#llx cp_fnv=%#llx actual_original_callback=1 original_sender_started=0 content_readback_complete=1 capture_verified=0",
        getpid(),syscall(178),s->origin.unit,(unsigned long long)s->origin.allocation_token,
        (unsigned long long)s->source.bridge_result.model_instance,(unsigned long long)s->source.bridge_result.result_token,
        (unsigned long long)callback,(unsigned long long)context,(unsigned long long)s->sdk.last.copy.source_digest,
        (unsigned long long)s->sdk.last.copy.destination_digest);
    record("FUNCTIONAL_FACE_SOURCE_CALLBACK_ENTER ",text);
    ((void (*)(int32_t,void *))callback)(0,(void *)context);
    s->callback_returned=1;
    char returned[750];snprintf(returned,sizeof returned,"%s actual_original_callback_returned=1",text);
    record("FUNCTIONAL_FACE_SOURCE_CALLBACK_RETURN ",returned);
    return 0;
}
static int functional_face_try_source_snapshot(const struct functional_face_sdk_origin *origin,int *result) {
    if(!functional_camera_enabled || !origin || !result || !origin->native_metadata_observed ||
       !origin->allocation_token || origin->unit<0x1d9 || origin->unit>0x1db)return 0;
    struct functional_face_source_transaction *s=&functional_face_source_transactions[origin->unit-0x1d9];
    /* shortcut: one original initialization upload per unit; revisit only after native reuse is observed. */
    if(s->initialized)return 0;
    const struct functional_face_native_proc_birth *b=&functional_face_native_proc_births[origin->unit-0x1d9];
    if(b->error || b->allocation_token!=origin->allocation_token || b->owner_pid!=getpid() ||
       b->owner_tid!=syscall(178) || b->observation!=origin->birth.observation_sequence)return 0;
    s->origin=*origin;s->reader=(struct functional_face_sdk_frame_reader){open("/proc/self/mem",0),origin->frame};
    if(s->reader.fd<0)return 0;
    struct functional_face_ap_span span={.domain=0,.unit=origin->unit,.handle=origin->birth.handle,
        .epoch=origin->allocation_token,.owner=(uint64_t)(unsigned int)getpid(),.bytes=origin->request.input.bytes};
    struct functional_face_source_snapshot_config cfg={.saved_source=span,.birth=origin->birth,
        .observer=&functional_face_ap_state,.relation=b->row.relation,.generation=b->row.generation,
        .extent_id=b->row.extent_id,.born=b->row,.read_current_metadata=functional_face_source_current_metadata,
        .destination=origin->destination,.producer_owner=functional_face_producer_owner(),
        .owner_pid=getpid(),.owner_tid=syscall(178),.frame=origin->frame,.api_pointer=origin->input_pointer,
        .original_caller_verified=1,.original_command=functional_face_native_ap_command};
    memcpy(cfg.raw_api40,origin->api40,40);memcpy(cfg.ap_descriptor,origin->source_descriptor,8);
    memcpy(cfg.cp_descriptor,origin->destination_descriptor,8);
    struct functional_face_ap_provider provider={0};
    int rc=functional_face_source_snapshot_init(&s->source,&cfg,&provider);
    struct functional_face_sdk_binding binding={.saved_source=span,.provider=provider,
        .producer_owner=cfg.producer_owner,.owner_pid=getpid(),.owner_tid=syscall(178),
        .read_descriptor=functional_face_sdk_frame_read,.reader_context=&s->reader,
        .invoke_callback=functional_face_source_callback,.callback_context=s};
    if(!rc)rc=functional_face_sdk_init(&s->sdk,&binding);
    if(rc){close(s->reader.fd);*s=(struct functional_face_source_transaction){0};return 0;}
    s->initialized=1;
    struct functional_face_sdk_transaction transaction={0};
    rc=functional_face_sdk_submit(&s->sdk,origin->api40,40,1,0,&transaction);
    char text[700];snprintf(text,sizeof text,
        "pid=%d tid=%ld unit=%#x allocation_token=%#llx rc=%d claimed=%u started=%u source_bytes=%lu cp_written=%lu cp_readback=%lu original_callback_invoked=%u original_callback_returned=%u model_instance=%#llx snapshot_token=%#llx source_fnv=%#llx cp_fnv=%#llx original_sender_started=0 original_global_writer_exclusion_verified=0 physical_ASIC_verified=0 capture_verified=0",
        getpid(),syscall(178),origin->unit,(unsigned long long)origin->allocation_token,rc,transaction.claimed,transaction.started,
        (unsigned long)s->source.bytes_read,(unsigned long)transaction.copy.written,(unsigned long)transaction.copy.readback,
        s->callback_invoked,s->callback_returned,(unsigned long long)s->source.bridge_result.model_instance,
        (unsigned long long)s->source.bridge_result.result_token,(unsigned long long)transaction.copy.source_digest,
        (unsigned long long)transaction.copy.destination_digest);
    record("FUNCTIONAL_FACE_SOURCE_SNAPSHOT_RESULT ",text);
    if(rc && (transaction.claimed || transaction.started || s->source.claimed)) {
        record("FUNCTIONAL_FACE_SOURCE_RETAINED_FAULT ",text);
        for(;;)usleep(10000); /* Keep the original frame alive until owned fault cleanup exits QEMU. */
    }
    if(!rc) {
        close(s->reader.fd);s->reader.fd=-1;*result=0;return 1;
    }
    close(s->reader.fd);*s=(struct functional_face_source_transaction){0};return 0;
}
static int (*real_interchip_transfer_async)(const void *);
int interchip_transfer_async(const void *api_pointer) {
    int before=*__errno_location();
    int (*original)(const void *)=__atomic_load_n(&real_interchip_transfer_async,__ATOMIC_ACQUIRE);
    if(!original && real_dlsym) {
        original=real_dlsym((void *)-1,"interchip_transfer_async");
        if(original && original!=interchip_transfer_async)__atomic_store_n(&real_interchip_transfer_async,original,__ATOMIC_RELEASE);
        else original=0;
    }
    if(!original){*__errno_location()=before;return -ENOSYS;}
    struct functional_face_sdk_origin origin={0};int bound=-ENODATA;
    if(functional_camera_enabled)bound=functional_face_sdk_origin(__builtin_return_address(0),api_pointer,&origin);
    if(!bound) {
        int modeled_result=0;
        if(functional_face_try_source_snapshot(&origin,&modeled_result)){*__errno_location()=before;return modeled_result;}
    }
    *__errno_location()=before;
    int result=original(api_pointer),after=*__errno_location();
    if(functional_camera_enabled) {
        char text[550];snprintf(text,sizeof text,
            "pid=%d tid=%ld api=%p unit=%#x origin_rc=%d actual_sdk_return=%d actual_errno=%d original_sender_invoked=1 callback_invoked_by_model=0 provider_bound=0 source_memory_ready=0 capture_verified=0",
            getpid(),syscall(178),api_pointer,origin.unit,bound,result,after);
        record("FUNCTIONAL_FACE_DMM_API40_RETURN ",text);
    }
    *__errno_location()=after;return result;
}
static void native_hdmi_video_received(unsigned int id,void **message,int result) {
    if(!pinmem_hdmi_video_connection_enabled || result || !message || !*message || !real_get_source || !real_msg_size)return;
    int saved_errno=*__errno_location();
    full_hdmi_video_state_observe_receive(id,*message,real_get_source(*message),real_msg_size(*message));
    native_hdmi_video_progress();
    *__errno_location()=saved_errno;
}
static void native_histogram_received(unsigned int id,void *message,unsigned int source,unsigned int bytes) {
    if(!__atomic_load_n(&functional_histogram_used,__ATOMIC_ACQUIRE) || functional_histogram_owner_pid!=getpid())return;
    int saved_errno=*__errno_location();uint64_t cycle=0;
    int accepted=functional_histogram_observe_receive_cycle(id,message,source,bytes,&cycle);
    if(accepted==1 && cycle && (bytes==FUNCTIONAL_HISTOGRAM_ACK_BYTES || bytes==FUNCTIONAL_HISTOGRAM_NOTIFICATION_BYTES)) {
        struct functional_histogram_receive_ticket *ticket=&functional_histogram_tickets[bytes==FUNCTIONAL_HISTOGRAM_ACK_BYTES?0:1];
        unsigned int empty=0;
        if(__atomic_compare_exchange_n(&ticket->ready,&empty,1,0,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE)) {
            /* Single transaction: publish once; only ready retires ticket ownership. */
            ticket->pointer=message;ticket->destination=id;ticket->cycle=cycle;
            __atomic_store_n(&ticket->ready,2,__ATOMIC_RELEASE);
        } else record("FUNCTIONAL_HISTOGRAM_TICKET_RETAINED ","receiver_ticket_already_live=1 no_refresh=1 capture_verified=0");
    }
    *__errno_location()=saved_errno;
}
static int native_histogram_release(unsigned int id,void *message,int *result) {
    int selected=-1;uint64_t cycle=0;
    if(functional_histogram_owner_pid==getpid())for(unsigned int i=0;i<2;i++) {
        const struct functional_histogram_receive_ticket *ticket=&functional_histogram_tickets[i];
        if(__atomic_load_n(&ticket->ready,__ATOMIC_ACQUIRE)==2 && ticket->pointer==message && ticket->destination==id) {
            selected=(int)i;cycle=ticket->cycle;break;
        }
    }
    int handled=functional_histogram_release_cycle(id,message,cycle,real_free_msg,record,result);
    if(handled && !*result && selected>=0)__atomic_store_n(&functional_histogram_tickets[selected].ready,0,__ATOMIC_RELEASE);
    return handled;
}
static uint64_t native_still_format_ticket_for(unsigned int destination,void *pointer) {
    if(__atomic_load_n(&still_format_ticket_ready,__ATOMIC_ACQUIRE)!=2 ||
       __atomic_load_n(&still_format_ticket_pid,__ATOMIC_RELAXED)!=(unsigned int)getpid())return 0;
    uint64_t cycle=__atomic_load_n(&still_format_ticket_cycle,__ATOMIC_RELAXED);
    unsigned long address=__atomic_load_n(&still_format_ticket_pointer,__ATOMIC_RELAXED);
    unsigned int target=__atomic_load_n(&still_format_ticket_destination,__ATOMIC_RELAXED);
    return cycle && address==(unsigned long)pointer && target==destination &&
        __atomic_load_n(&still_format_ticket_ready,__ATOMIC_ACQUIRE)==2 &&
        __atomic_load_n(&still_format_ticket_cycle,__ATOMIC_RELAXED)==cycle?cycle:0;
}
static void native_still_format_report_fault(void) {
    int saved_errno=*__errno_location();
    struct functional_still_format_snapshot s={0};functional_still_format_snapshot(&s);
    if(s.owner_pid==getpid() && ((s.request_owned && s.faults) || functional_camera_setup_error)) {
        char text[320];snprintf(text,sizeof text,
            "pid=%d tid=%ld cycle=%llu request_owned=%u faults=%u retained=%u transport_rc=%d setup_error=%d original_state_preserved=1 capture_verified=0",
            getpid(),syscall(178),(unsigned long long)s.cycle,s.request_owned,s.faults,s.retained,s.transport_rc,
            functional_camera_setup_error);
        record("FUNCTIONAL_STILL_FORMAT_INTEGRATION_FAULT ",text);
    }
    *__errno_location()=saved_errno;
}
static int native_still_format_real_free(unsigned int destination,void *pointer) {
    uint64_t cycle=native_still_format_ticket_for(destination,pointer);
    int rc=real_free_msg(destination,pointer),saved_errno=*__errno_location();
    if(!rc && cycle) {
        unsigned int expected=2;
        if(__atomic_compare_exchange_n(&still_format_ticket_ready,&expected,1,0,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE)) {
            if(__atomic_load_n(&still_format_ticket_cycle,__ATOMIC_RELAXED)==cycle &&
               __atomic_load_n(&still_format_ticket_pointer,__ATOMIC_RELAXED)==(unsigned long)pointer &&
               __atomic_load_n(&still_format_ticket_destination,__ATOMIC_RELAXED)==destination) {
                /* Clear before the owner publishes AP consumption and admits its next cycle. */
                __atomic_store_n(&still_format_ticket_pointer,0,__ATOMIC_RELAXED);
                __atomic_store_n(&still_format_ticket_destination,0,__ATOMIC_RELAXED);
                __atomic_store_n(&still_format_ticket_cycle,0,__ATOMIC_RELAXED);
                __atomic_store_n(&still_format_ticket_ready,0,__ATOMIC_RELEASE);
            } else {
                __atomic_store_n(&still_format_ticket_ready,2,__ATOMIC_RELEASE);
                functional_camera_setup_error=-ESTALE;
                record("FUNCTIONAL_STILL_FORMAT_TICKET_CLEAR_REFUSED ","cycle_identity_changed=1 actual_original_free_rc=0 capture_verified=0");
            }
        } else {
            functional_camera_setup_error=-ESTALE;
            record("FUNCTIONAL_STILL_FORMAT_TICKET_CLEAR_REFUSED ","ticket_not_stable=1 actual_original_free_rc=0 capture_verified=0");
        }
    }
    *__errno_location()=saved_errno;return rc;
}
static int native_still_format_send(unsigned int destination,void *pointer) {
    int saved_errno=*__errno_location();
    struct functional_still_format_snapshot s={0};functional_still_format_snapshot(&s);
    if(s.owner_pid!=getpid() || !s.initialized || !s.request_owned || !s.model_complete || !s.leases[0].freed ||
       !s.cycle || s.leases[1].pointer!=pointer || s.leases[1].destination!=destination ||
       s.leases[1].source!=FUNCTIONAL_STILL_FORMAT_SID || s.leases[1].bytes!=12 ||
       s.leases[1].sender_tid!=syscall(178) || !s.leases[1].send_inflight || s.faults ||
       !real_msg_size || !real_get_source || real_msg_size(pointer)!=12 ||
       real_get_source(pointer)!=FUNCTIONAL_STILL_FORMAT_SID || memcmp(pointer,s.reply_wire,12) ||
       __atomic_load_n(&still_format_ticket_pid,__ATOMIC_RELAXED)!=(unsigned int)getpid()) {
        *__errno_location()=saved_errno;return -EPROTO;
    }
    unsigned int expected=0;
    if(!__atomic_compare_exchange_n(&still_format_ticket_ready,&expected,1,0,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE)) {
        *__errno_location()=saved_errno;return -EBUSY;
    }
    __atomic_store_n(&still_format_ticket_pointer,(unsigned long)pointer,__ATOMIC_RELAXED);
    __atomic_store_n(&still_format_ticket_destination,destination,__ATOMIC_RELAXED);
    __atomic_store_n(&still_format_ticket_cycle,s.cycle,__ATOMIC_RELAXED);
    __atomic_store_n(&still_format_ticket_ready,2,__ATOMIC_RELEASE);
    unsigned int cookie=s.reply_wire[4]|(unsigned int)s.reply_wire[5]<<8|
        (unsigned int)s.reply_wire[6]<<16|(unsigned int)s.reply_wire[7]<<24;
    char reply[25],text[400];
    for(unsigned int i=0;i<12;i++)snprintf(reply+2*i,3,"%02x",s.reply_wire[i]);
    snprintf(text,sizeof text,
        "pid=%d tid=%ld cycle=%llu pointer=%p destination=%#x source=%#x bytes=12 cookie=%#x reply=%s before_actual_send=1 physical_ASIC_verified=0 capture_verified=0",
        getpid(),syscall(178),(unsigned long long)s.cycle,pointer,destination,FUNCTIONAL_STILL_FORMAT_SID,cookie,reply);
    record("FUNCTIONAL_STILL_FORMAT_TICKET_BOUND ",text);
    *__errno_location()=saved_errno;return real_send_msg(destination,pointer);
}
static void native_still_format_received(unsigned int destination,void *pointer,unsigned int source,unsigned int bytes) {
    uint64_t cycle=native_still_format_ticket_for(destination,pointer);
    (void)functional_still_format_observe_receive_cycle(destination,pointer,source,bytes,cycle);
    native_still_format_report_fault();
}
static int native_functional_still_format_release(unsigned int destination,void *pointer,int *result) {
    uint64_t cycle=native_still_format_ticket_for(destination,pointer);
    int handled=functional_still_format_release_cycle(destination,pointer,native_still_format_real_free,record,result,cycle);
    if(handled)native_still_format_report_fault();
    return handled;
}
static uint64_t native_startup_control_ticket_for(unsigned int destination,void *pointer) {
    if(__atomic_load_n(&startup_control_ticket_ready,__ATOMIC_ACQUIRE)!=2 ||
       __atomic_load_n(&startup_control_ticket_pid,__ATOMIC_RELAXED)!=(unsigned int)getpid())return 0;
    uint64_t cycle=__atomic_load_n(&startup_control_ticket_cycle,__ATOMIC_RELAXED);
    unsigned long address=__atomic_load_n(&startup_control_ticket_pointer,__ATOMIC_RELAXED);
    unsigned int target=__atomic_load_n(&startup_control_ticket_destination,__ATOMIC_RELAXED);
    return cycle && address==(unsigned long)pointer && target==destination &&
        __atomic_load_n(&startup_control_ticket_ready,__ATOMIC_ACQUIRE)==2 &&
        __atomic_load_n(&startup_control_ticket_cycle,__ATOMIC_RELAXED)==cycle?cycle:0;
}
static void native_startup_control_report_fault(void) {
    int saved_errno=*__errno_location();
    struct functional_startup_control_snapshot s={0};functional_startup_control_snapshot(&s);
    if(s.owner_pid==getpid() && ((s.request_owned && s.faults) || functional_camera_setup_error)) {
        char text[320];snprintf(text,sizeof text,
            "pid=%d tid=%ld cycle=%llu request_owned=%u faults=%u retained=%u transport_rc=%d setup_error=%d original_state_preserved=1 capture_verified=0",
            getpid(),syscall(178),(unsigned long long)s.cycle,s.request_owned,s.faults,s.retained,s.transport_rc,
            functional_camera_setup_error);
        record("FUNCTIONAL_STARTUP_CONTROL_INTEGRATION_FAULT ",text);
    }
    *__errno_location()=saved_errno;
}
static int native_startup_control_real_free(unsigned int destination,void *pointer) {
    uint64_t cycle=native_startup_control_ticket_for(destination,pointer);
    int rc=real_free_msg(destination,pointer),saved_errno=*__errno_location();
    if(!rc && cycle) {
        unsigned int expected=2;
        if(__atomic_compare_exchange_n(&startup_control_ticket_ready,&expected,1,0,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE)) {
            if(__atomic_load_n(&startup_control_ticket_cycle,__ATOMIC_RELAXED)==cycle &&
               __atomic_load_n(&startup_control_ticket_pointer,__ATOMIC_RELAXED)==(unsigned long)pointer &&
               __atomic_load_n(&startup_control_ticket_destination,__ATOMIC_RELAXED)==destination) {
                /* Clear before the owner publishes AP consumption and admits its next cycle. */
                __atomic_store_n(&startup_control_ticket_pointer,0,__ATOMIC_RELAXED);
                __atomic_store_n(&startup_control_ticket_destination,0,__ATOMIC_RELAXED);
                __atomic_store_n(&startup_control_ticket_cycle,0,__ATOMIC_RELAXED);
                __atomic_store_n(&startup_control_ticket_ready,0,__ATOMIC_RELEASE);
            } else {
                __atomic_store_n(&startup_control_ticket_ready,2,__ATOMIC_RELEASE);
                functional_camera_setup_error=-ESTALE;
                record("FUNCTIONAL_STARTUP_CONTROL_TICKET_CLEAR_REFUSED ","cycle_identity_changed=1 actual_original_free_rc=0 capture_verified=0");
            }
        } else {
            functional_camera_setup_error=-ESTALE;
            record("FUNCTIONAL_STARTUP_CONTROL_TICKET_CLEAR_REFUSED ","ticket_not_stable=1 actual_original_free_rc=0 capture_verified=0");
        }
    }
    *__errno_location()=saved_errno;return rc;
}
static int native_startup_control_send(unsigned int destination,void *pointer) {
    int saved_errno=*__errno_location();
    struct functional_startup_control_snapshot s={0};functional_startup_control_snapshot(&s);
    if(s.owner_pid!=getpid() || !s.initialized || !s.request_owned || !s.model_complete || !s.leases[0].freed ||
       !s.cycle || s.leases[1].pointer!=pointer || s.leases[1].destination!=destination ||
       s.leases[1].source!=FUNCTIONAL_STARTUP_CONTROL_SID || s.leases[1].bytes!=12 ||
       s.leases[1].sender_tid!=syscall(178) || !s.leases[1].send_inflight || s.faults ||
       !real_msg_size || !real_get_source || real_msg_size(pointer)!=12 ||
       real_get_source(pointer)!=FUNCTIONAL_STARTUP_CONTROL_SID || memcmp(pointer,s.reply_wire,12) ||
       __atomic_load_n(&startup_control_ticket_pid,__ATOMIC_RELAXED)!=(unsigned int)getpid()) {
        *__errno_location()=saved_errno;return -EPROTO;
    }
    unsigned int expected=0;
    if(!__atomic_compare_exchange_n(&startup_control_ticket_ready,&expected,1,0,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE)) {
        *__errno_location()=saved_errno;return -EBUSY;
    }
    __atomic_store_n(&startup_control_ticket_pointer,(unsigned long)pointer,__ATOMIC_RELAXED);
    __atomic_store_n(&startup_control_ticket_destination,destination,__ATOMIC_RELAXED);
    __atomic_store_n(&startup_control_ticket_cycle,s.cycle,__ATOMIC_RELAXED);
    __atomic_store_n(&startup_control_ticket_ready,2,__ATOMIC_RELEASE);
    unsigned int cookie=s.reply_wire[4]|(unsigned int)s.reply_wire[5]<<8|
        (unsigned int)s.reply_wire[6]<<16|(unsigned int)s.reply_wire[7]<<24;
    char reply[25],text[400];
    for(unsigned int i=0;i<12;i++)snprintf(reply+2*i,3,"%02x",s.reply_wire[i]);
    snprintf(text,sizeof text,
        "pid=%d tid=%ld cycle=%llu pointer=%p destination=%#x source=%#x bytes=12 cookie=%#x reply=%s before_actual_send=1 physical_ASIC_verified=0 capture_verified=0",
        getpid(),syscall(178),(unsigned long long)s.cycle,pointer,destination,FUNCTIONAL_STARTUP_CONTROL_SID,cookie,reply);
    record("FUNCTIONAL_STARTUP_CONTROL_TICKET_BOUND ",text);
    *__errno_location()=saved_errno;return real_send_msg(destination,pointer);
}
static void native_startup_control_received(unsigned int destination,void *pointer,unsigned int source,unsigned int bytes) {
    uint64_t cycle=native_startup_control_ticket_for(destination,pointer);
    (void)functional_startup_control_observe_receive_cycle(destination,pointer,source,bytes,cycle);
    native_startup_control_report_fault();
}
static int native_functional_startup_control_release(unsigned int destination,void *pointer,int *result) {
    uint64_t cycle=native_startup_control_ticket_for(destination,pointer);
    int handled=functional_startup_control_release_cycle(destination,pointer,native_startup_control_real_free,record,result,cycle);
    if(handled)native_startup_control_report_fault();
    return handled;
}
static void native_pin_peer_allocated(unsigned int,void **,int,unsigned int);
static void native_crank_allocated(unsigned int,void **,int,unsigned int);
static void native_movie_format_allocated(unsigned int,void **,int,unsigned int);
static int native_crank_allocate(unsigned int destination,void **pointer,unsigned int bytes,unsigned int count) {
    struct native_functional_camera_crank_snapshot crank={0};
    native_functional_camera_crank_snapshot(&crank);
    if(!crank.transaction || !crank.owned || !crank.verified || !real_allocate_msg ||
       functional_cp_crank_control_ticket_pid!=(unsigned int)getpid())return -ESTALE;
    int rc=real_allocate_msg(destination,pointer,bytes,count);
    native_pin_peer_allocated(destination,pointer,rc,count);
    native_crank_allocated(destination,pointer,rc,count);
    native_movie_format_allocated(destination,pointer,rc,count);
    if(pointer && *pointer && count==1) {
        pthread_mutex_lock(functional_cp_crank_control_ticket_mutex);
        if(functional_cp_crank_control_ticket.transaction!=crank.transaction) {
            functional_cp_crank_control_ticket.request=0;functional_cp_crank_control_ticket.reply=0;
        }
        functional_cp_crank_control_ticket.transaction=crank.transaction;
        functional_cp_crank_control_ticket.request=crank.request_pointer;
        functional_cp_crank_control_ticket.request_destination=crank.origin.destination;
        functional_cp_crank_control_ticket.reply=*pointer;
        functional_cp_crank_control_ticket.reply_destination=destination;
        pthread_mutex_unlock(functional_cp_crank_control_ticket_mutex);
    }
    return rc;
}
static int native_crank_send(unsigned int destination,void *pointer) {
    struct native_functional_camera_crank_snapshot crank={0};
    native_functional_camera_crank_snapshot(&crank);
    if(!real_send_msg || !crank.transaction || !crank.owned || !crank.verified ||
       crank.reply_pointer!=pointer || functional_cp_crank_control_ticket_pid!=(unsigned int)getpid())return -ESTALE;
    pthread_mutex_lock(functional_cp_crank_control_ticket_mutex);
    int captured=functional_cp_crank_control_ticket.reply==pointer &&
        functional_cp_crank_control_ticket.reply_destination==destination &&
        functional_cp_crank_control_ticket.transaction==crank.transaction;
    pthread_mutex_unlock(functional_cp_crank_control_ticket_mutex);
    if(!captured)return -ESTALE;
    return real_send_msg(destination,pointer);
}
static uint64_t native_crank_ticket_for(unsigned int destination,void *pointer) {
    if(functional_cp_crank_control_ticket_pid!=(unsigned int)getpid())return 0;
    pthread_mutex_lock(functional_cp_crank_control_ticket_mutex);
    uint64_t ticket=((functional_cp_crank_control_ticket.request==pointer &&
             functional_cp_crank_control_ticket.request_destination==destination) ||
            (functional_cp_crank_control_ticket.reply==pointer &&
             functional_cp_crank_control_ticket.reply_destination==destination))?
        functional_cp_crank_control_ticket.transaction:0;
    pthread_mutex_unlock(functional_cp_crank_control_ticket_mutex);return ticket;
}
static void native_crank_received(unsigned int destination,void *pointer,unsigned int source,unsigned int bytes) {
    const struct native_functional_camera_crank_receive event={source,bytes};
    int result;
    (void)native_functional_camera_crank_release(destination,pointer,0,record,&result,
        native_crank_ticket_for(destination,pointer),&event);
}
static int native_movie_format_allocate(unsigned int destination,void **pointer,unsigned int bytes,unsigned int count) {
    struct native_functional_camera_movie_format_snapshot movie={0};
    native_functional_camera_movie_format_snapshot(&movie);
    if(!movie.transaction || !movie.owned || !movie.verified || !real_allocate_msg ||
       functional_cp_movie_format_ticket_pid!=(unsigned int)getpid())return -ESTALE;
    int rc=real_allocate_msg(destination,pointer,bytes,count);
    native_pin_peer_allocated(destination,pointer,rc,count);
    native_crank_allocated(destination,pointer,rc,count);
    native_movie_format_allocated(destination,pointer,rc,count);
    if(!rc && pointer && *pointer && count==1) {
        pthread_mutex_lock(functional_cp_movie_format_ticket_mutex);
        if(functional_cp_movie_format_ticket.transaction!=movie.transaction) {
            functional_cp_movie_format_ticket.request=0;functional_cp_movie_format_ticket.reply=0;
        }
        functional_cp_movie_format_ticket.transaction=movie.transaction;
        functional_cp_movie_format_ticket.request=movie.request_pointer;
        functional_cp_movie_format_ticket.request_destination=movie.origin.destination;
        functional_cp_movie_format_ticket.reply=*pointer;
        functional_cp_movie_format_ticket.reply_destination=destination;
        pthread_mutex_unlock(functional_cp_movie_format_ticket_mutex);
    }
    return rc;
}
static int native_movie_format_send(unsigned int destination,void *pointer) {
    struct native_functional_camera_movie_format_snapshot movie={0};
    native_functional_camera_movie_format_snapshot(&movie);
    if(!real_send_msg || !movie.transaction || !movie.owned || !movie.verified || movie.reply_pointer!=pointer ||
       functional_cp_movie_format_ticket_pid!=(unsigned int)getpid())return -ESTALE;
    pthread_mutex_lock(functional_cp_movie_format_ticket_mutex);
    int captured=functional_cp_movie_format_ticket.reply==pointer &&
        functional_cp_movie_format_ticket.reply_destination==destination &&
        functional_cp_movie_format_ticket.transaction==movie.transaction;
    pthread_mutex_unlock(functional_cp_movie_format_ticket_mutex);
    if(!captured)return -ESTALE;
    return real_send_msg(destination,pointer);
}
static uint64_t native_movie_format_ticket_for(unsigned int destination,void *pointer) {
    if(functional_cp_movie_format_ticket_pid!=(unsigned int)getpid())return 0;
    pthread_mutex_lock(functional_cp_movie_format_ticket_mutex);
    uint64_t ticket=((functional_cp_movie_format_ticket.request==pointer &&
             functional_cp_movie_format_ticket.request_destination==destination) ||
            (functional_cp_movie_format_ticket.reply==pointer &&
             functional_cp_movie_format_ticket.reply_destination==destination))?
        functional_cp_movie_format_ticket.transaction:0;
    pthread_mutex_unlock(functional_cp_movie_format_ticket_mutex);return ticket;
}
static void native_movie_format_received(unsigned int destination,void *pointer,unsigned int source,unsigned int bytes) {
    const struct native_functional_camera_movie_format_receive event={source,bytes};
    int result;
    (void)native_functional_camera_movie_format_release(destination,pointer,0,record,&result,
        native_movie_format_ticket_for(destination,pointer),&event);
}
static void native_cp_state_received(unsigned int id,void **message,int result) {
    if(functional_camera_enabled && !result && message && *message && real_get_source && real_msg_size &&
       __atomic_load_n(&functional_bb_timecode_control_used,__ATOMIC_ACQUIRE)) {
        int saved_errno=*__errno_location();
        (void)full_bb_timecode_control_observe_receive(id,*message,real_get_source(*message),real_msg_size(*message));
        *__errno_location()=saved_errno;
    }
    if((!cp_owned_state_enabled && !functional_camera_enabled) || result || !message || !*message || !real_get_source || !real_msg_size)return;
    int saved_errno=*__errno_location();
    if(functional_camera_enabled){
        if(__atomic_load_n(&functional_cp_movie_format_used,__ATOMIC_ACQUIRE))
            native_movie_format_received(id,*message,real_get_source(*message),real_msg_size(*message));
        if(__atomic_load_n(&functional_cp_crank_control_used,__ATOMIC_ACQUIRE))
            native_crank_received(id,*message,real_get_source(*message),real_msg_size(*message));
        if(__atomic_load_n(&functional_startup_control_used,__ATOMIC_ACQUIRE))
            native_startup_control_received(id,*message,real_get_source(*message),real_msg_size(*message));
        if(__atomic_load_n(&functional_still_format_used,__ATOMIC_ACQUIRE))
            native_still_format_received(id,*message,real_get_source(*message),real_msg_size(*message));
        native_functional_face_received(id,*message);
        native_background_start_received(id,*message,real_get_source(*message),real_msg_size(*message));
        native_histogram_received(id,*message,real_get_source(*message),real_msg_size(*message));
        if(__atomic_load_n(&functional_layout_stage_used,__ATOMIC_ACQUIRE)) {
            uint64_t ticket=0;
            int accepted=functional_vdf_layout_stage_observe_receive_cycle(id,*message,real_get_source(*message),real_msg_size(*message),&ticket);
            if(accepted==1) {
                if(!functional_layout_stage_ticket.pointer) {
                    functional_layout_stage_ticket.pointer=*message;functional_layout_stage_ticket.destination=id;
                    functional_layout_stage_ticket.cycle=ticket;
                } else record("FUNCTIONAL_LAYOUT_STAGE_TICKET_RETAINED ","receiver_ticket_already_live=1 no_refresh=1 capture_verified=0");
            }
        }
        if(__atomic_load_n(&functional_vdf_path_used,__ATOMIC_ACQUIRE)) {
            uint64_t ticket=0;
            int accepted=functional_vdf_path_observe_receive_cycle(id,*message,real_get_source(*message),real_msg_size(*message),&ticket);
            if(accepted==1) {
                if(!functional_vdf_ticket.pointer) {
                    functional_vdf_ticket.pointer=*message;functional_vdf_ticket.destination=id;functional_vdf_ticket.cycle=ticket;
                } else record("FUNCTIONAL_VDF_PATH_TICKET_RETAINED ","receiver-ticket-already-live no_refresh=1 capture_verified=0");
            }
        }
        functional_camera_events_observe_receive(id,*message,real_get_source(*message),real_msg_size(*message));
        const struct full_imaging_io io={real_allocate_msg,real_free_msg,real_set_source,
            real_send_msg,real_msg_size,real_get_source,record};
        functional_jpeg_codec_observe_received(id,*message,&io);
        functional_capture_observe_received(id,*message);
        full_imaging_functional_observe_receive(id,*message,real_get_source(*message),real_msg_size(*message));
        if(__atomic_load_n(&functional_mpr_codec_used,__ATOMIC_ACQUIRE))
            functional_mpr_codec_observe_received(id,*message,&io);
    } else native_cp_state_publication_observe_receive(id,*message,real_get_source(*message),real_msg_size(*message));
    *__errno_location()=saved_errno;
}
static void native_pin_peer_received(unsigned int id,void **message,int result) {
    if(result || !message || !*message || !__atomic_load_n(&pinmem_peer_connections_used,__ATOMIC_ACQUIRE))return;
    int saved_errno=*__errno_location();
    const unsigned long long tickets[3]={full_scalar_connection_observe_receive(id,*message),
        full_adf_connection_observe_receive(id,*message),full_pinmem_drawinfo_connection_observe_receive(id,*message)};
    for(unsigned int i=0;i<3;i++)if(tickets[i]){
        char text[260];snprintf(text,sizeof text,"pid=%d tid=%ld endpoint=%u pointer=%p destination=%#x receive_ticket=%llu outer_successful_receive=1 capture_verified=0",getpid(),syscall(178),i,*message,id,tickets[i]);
        record("PIN_PEER_REAL_RECEIVE ",text);
    }
    *__errno_location()=saved_errno;
}
/* The shipped OSAL exports this low-level receive as well as the public one.
 * Public receives call it through the PLT: observe once, after the outer call. */
int u_osal_rcv_msg_tmo(unsigned int id,void **message,long timeout) {
    if(!real_u_rcv_msg_tmo)__builtin_trap();
    unsigned int outer=native_receive_depth++;
    int result=real_u_rcv_msg_tmo(id,message,timeout);
    native_receive_depth--;
    if(!outer) {
        native_pin_peer_received(id,message,result);
        native_hdmi_video_received(id,message,result);
        native_cp_state_received(id,message,result);
    }
    return result;
}
int osal_rcv_msg_tmo(unsigned int id, void **message, long timeout) {
    if (!real_rcv_msg_tmo) __builtin_trap();
    /* Live interaction: the original input loop itself polls 0x5503e0. Feed the queued key
       here as a real allocated message, so the AppFw thread consumes it through its own
       receive path (the same path that handled the scripted first-setup walk). */
    if (id == 0x5503e0) {
        static unsigned int seen_diag;
        if (seen_diag < 3 && __atomic_load_n(&live_key_pending, __ATOMIC_ACQUIRE)) {
            seen_diag++;
            char dg[200];
            snprintf(dg, sizeof dg, "diag appfw=%d alloc=%d src=%d send=%d pending=%u tid=%ld",
                     appfw_base != 0, real_allocate_msg != 0, real_set_source != 0,
                     real_send_msg != 0, __atomic_load_n(&live_key_pending, __ATOMIC_ACQUIRE), syscall(178));
            record("KEY_DIAG ", dg);
        }
    }
    if (id == 0x5503e0 && appfw_base && real_allocate_msg && real_set_source &&
        real_send_msg && __atomic_load_n(&live_key_pending, __ATOMIC_ACQUIRE)) {
        unsigned int code, status;
        if (__atomic_load_n(&live_key_pending, __ATOMIC_ACQUIRE)) {
            code = live_key_code; status = live_key_status;
            __atomic_store_n(&live_key_pending,0,__ATOMIC_RELEASE);
            void *km = 0;
            if (!real_allocate_msg(0x5503e0U, &km, 32, 1) && km) {
                unsigned char *ev = km;
                for (unsigned int i = 0; i < 32; ++i) ev[i] = 0;
                ev[0] = code & 0xff; ev[1] = (code >> 8) & 0xff; ev[8] = status;
                real_set_source(km, 0x5503e0U);
                int sent = real_send_msg(0x5503e0U, km);
                char kt[150];
                snprintf(kt, sizeof kt, "loop posted key=%#x status=%u send=%d tid=%ld",
                         code, status, sent, syscall(178));
                record("KEY_INJECT ", kt);
                if (sent) real_free_msg(0x5503e0U, km);
            } else record("KEY_INJECT ", "loop allocation failed");
        }
    }
    if (sequence_event_enabled && appfw_base) {
        unsigned int dispatcher = *(volatile unsigned int *)(appfw_base + 0x910fa1c);
        if ((id >> 16) == 0x81cf && id != dispatcher) {
            static unsigned int delivered[16];
            static unsigned int delivered_count;
            int already = 0;
            for (unsigned int i = 0; i < delivered_count && i < 16; ++i)
                if (delivered[i] == id) { already = 1; break; }
            if (!already && delivered_count < 16) {
                delivered[delivered_count++] = id;
                sequence_event_deliver(id, delivered_count);
            }
        }
    }
    /* Record each (tid, queue, timeout) tuple once: full receive-map without flooding. */
    static struct { unsigned int tid, queue; long timeout; } seen[256];
    static unsigned int seen_count;
    unsigned int tid = (unsigned int)syscall(178);
    int trace = timeout < 0 || (id >> 16) == 0x81cf || id == 0x5503e0;
    int known = 0;
    for (unsigned int i = 0; i < seen_count && i < 256; ++i)
        if (seen[i].tid == tid && seen[i].queue == id && seen[i].timeout == timeout) { known = 1; break; }
    if (!known) {
        unsigned int slot = __atomic_fetch_add(&seen_count, 1, __ATOMIC_RELAXED);
        if (slot < 256) { seen[slot].tid = tid; seen[slot].queue = id; seen[slot].timeout = timeout; }
        Dl_info info;
        const char *module = "?";
        unsigned long offset = 0;
        void *caller = __builtin_return_address(0);
        if (real_dladdr && real_dladdr(caller, &info) && info.dli_fbase) {
            module = info.dli_fname ? info.dli_fname : "?";
            offset = (unsigned long)caller - (unsigned long)info.dli_fbase;
        }
        char text[240];
        snprintf(text, sizeof text, "tid=%u queue=%#x timeout=%ld caller=%s+%#lx", tid, id, timeout, module, offset);
        record("RCV_SITE ", text);
        if (getenv("MENU_OSD_OBSERVE") && (((id >> 16) & 0xfff) == 0x280 || ((id >> 16) & 0xfff) == 0x288))
            record("OSD_RECEIVER_SITE ", text);
    }
    char text[240];
    if (trace) {
        Dl_info info;
        const char *module = "?";
        unsigned long offset = 0;
        void *caller = __builtin_return_address(0);
        if (real_dladdr && real_dladdr(caller, &info) && info.dli_fbase) {
            module = info.dli_fname ? info.dli_fname : "?";
            offset = (unsigned long)caller - (unsigned long)info.dli_fbase;
        }
        snprintf(text, sizeof text, "tid=%ld queue=%#x timeout=%ld enter caller=%s+%#lx", syscall(178), id, timeout, module, offset);
        record("RCV_MSG_WAIT ", text);
    }
    unsigned int outer=native_receive_depth++;
    int result = real_rcv_msg_tmo(id, message, timeout);
    native_receive_depth--;
    if(!outer) {
        native_pin_peer_received(id,message,result);
        native_hdmi_video_received(id,message,result);
        native_cp_state_received(id,message,result);
    }
    if (!result && id == 0x005503e0 && message && *message &&
        (getenv("MENU_INJECT_KEY") || getenv("MENU_OBSERVE_INPUT")) && real_msg_size && real_get_source &&
        real_msg_size(*message) == 32 && real_get_source(*message) == 0x005503e0) {
        const unsigned int *event = *message;
        if (event[0] == 0x1ab || event[0] == 0x1ac || event[0] == 0x3 || event[0] == 0x30 ||
            event[0] == 0x15 || event[0] == 0x1af) {
            char key_text[128];
            const char *name = event[0]==0x1ab?"MENU":event[0]==0x1ac?"CONFIRM":event[0]==0x3?"UP":
                               event[0]==0x30?"DOWN":event[0]==0x15?"LEFT":"RIGHT";
            snprintf(key_text, sizeof key_text, "App queue received %s key=%#x status=%u repeat=%u",
                     name,event[0], event[2], event[5]);
            record("KEY_INJECT ", key_text);
        }
    }
    if (!result && message && *message && id == 0x5503e0) {
        unsigned int *ev = *message;
        if(getenv("MENU_OBSERVE_INPUT") && real_msg_size && real_msg_size(*message)==32) {
            static unsigned int count;
            unsigned int n=__atomic_add_fetch(&count,1,__ATOMIC_RELAXED);
            if(n<=128 || !(n&(n-1))) {
                char text[260];snprintf(text,sizeof text,"n=%u tid=%ld words=[%#x,%#x,%#x,%#x,%#x,%#x,%#x,%#x]",
                    n,syscall(178),ev[0],ev[1],ev[2],ev[3],ev[4],ev[5],ev[6],ev[7]);
                record("INPUT_EVENT32 ",text);
            }
        }
        char kt[160];
        snprintf(kt, sizeof kt, "tid=%ld pid=%ld code=%#x status=%u bytes=%u",
                 syscall(178), (long)getpid(), ev[0], (unsigned int)ev[2], real_msg_size ? real_msg_size(*message) : 0);
        record("KEY_RECV ", kt);
        if (real_msg_size && real_get_source && real_msg_size(*message) == 32 &&
            real_get_source(*message) == 0x5503e0) virtual_input_observed(ev);
    }
    if (!result && message && *message) record_osd_transport("OSD_TRANSPORT_RECEIVE ", id, *message);
    if (!result && id == 0x807a0020 && bb_ready_pending) bb_key_seen = 1;
    if (trace) {
        unsigned int code = 0, size = 0;
        if (!result && message && *message && real_msg_size) {
            size = real_msg_size(*message);
            if (size >= 4) code = ((const unsigned short *)*message)[1];
        }
        snprintf(text, sizeof text, "tid=%ld queue=%#x timeout=%ld result=%d reply_code=%#x bytes=%u",
                 syscall(178), id, timeout, result, code, size);
        record("RCV_MSG_TMO ", text);
    }
    return result;
}
static unsigned int lens_pool_lookup_flags(void *message, unsigned int *from) {
    pthread_mutex_lock(lens_pool_lock);
    unsigned int flags = 0;
    for (int i = 0; i < LENS_POOL_SLOTS; ++i)
        if (lens_pool[i].live && lens_pool[i].message == message) {
            flags = lens_pool[i].live;
            *from = lens_pool[i].borrowed_from;
            lens_pool[i].live = 0;
            break;
        }
    pthread_mutex_unlock(lens_pool_lock);
    return flags;
}
static unsigned int lens_pool_lookup(void *message) {
    unsigned int from = 0;
    lens_pool_lookup_flags(message, &from);
    return from;
}
static void native_crank_allocated(unsigned int id,void **message,int result,unsigned int count) {
    (void)id;
    if(result || count!=1 || !message || !*message ||
       !__atomic_load_n(&functional_cp_crank_control_used,__ATOMIC_ACQUIRE) ||
       functional_cp_crank_control_ticket_pid!=(unsigned int)getpid())return;
    pthread_mutex_lock(functional_cp_crank_control_ticket_mutex);
    if(functional_cp_crank_control_ticket.request==*message) {
        functional_cp_crank_control_ticket.request=0;functional_cp_crank_control_ticket.request_destination=0;
    }
    if(functional_cp_crank_control_ticket.reply==*message) {
        functional_cp_crank_control_ticket.reply=0;functional_cp_crank_control_ticket.reply_destination=0;
    }
    if(!functional_cp_crank_control_ticket.request && !functional_cp_crank_control_ticket.reply)
        functional_cp_crank_control_ticket.transaction=0;
    pthread_mutex_unlock(functional_cp_crank_control_ticket_mutex);
}
static void native_movie_format_allocated(unsigned int id,void **message,int result,unsigned int count) {
    (void)id;
    if(result || count!=1 || !message || !*message ||
       !__atomic_load_n(&functional_cp_movie_format_used,__ATOMIC_ACQUIRE) ||
       functional_cp_movie_format_ticket_pid!=(unsigned int)getpid())return;
    pthread_mutex_lock(functional_cp_movie_format_ticket_mutex);
    if(functional_cp_movie_format_ticket.request==*message) {
        functional_cp_movie_format_ticket.request=0;functional_cp_movie_format_ticket.request_destination=0;
    }
    if(functional_cp_movie_format_ticket.reply==*message) {
        functional_cp_movie_format_ticket.reply=0;functional_cp_movie_format_ticket.reply_destination=0;
    }
    if(!functional_cp_movie_format_ticket.request && !functional_cp_movie_format_ticket.reply)
        functional_cp_movie_format_ticket.transaction=0;
    pthread_mutex_unlock(functional_cp_movie_format_ticket_mutex);
}
static int native_ou_crank_real_free(unsigned int destination,void *pointer) {
    if(functional_cp_ou_crank_control_ticket_pid!=(unsigned int)getpid())return -ESTALE;
    int saved_errno=*__errno_location();
    if(!real_free_msg || pthread_mutex_lock(functional_cp_ou_crank_control_ticket_mutex))return -EIO;
    struct native_functional_camera_ou_crank_snapshot ou={0};
    native_functional_camera_ou_crank_snapshot(&ou);
    int captured=ou.owner_pid==getpid() && ou.initialized && ou.verified && ou.owned && ou.transaction &&
        ou.retained_request==pointer && ou.request_pointer==pointer && ou.origin.destination==destination && !ou.request_freed;
    if(captured) {
        functional_cp_ou_crank_control_ticket.request=pointer;
        functional_cp_ou_crank_control_ticket.destination=destination;
        functional_cp_ou_crank_control_ticket.transaction=ou.transaction;
    }
    pthread_mutex_unlock(functional_cp_ou_crank_control_ticket_mutex);
    *__errno_location()=saved_errno;
    return captured?real_free_msg(destination,pointer):-ESTALE;
}
static int native_ou_crank_ticket_for(unsigned int destination,void *pointer,uint64_t *ticket) {
    if(!ticket)return -EINVAL;
    *ticket=0;
    if(functional_cp_ou_crank_control_ticket_pid!=(unsigned int)getpid())return -ESTALE;
    int saved_errno=*__errno_location();
    if(pthread_mutex_lock(functional_cp_ou_crank_control_ticket_mutex)){*__errno_location()=saved_errno;return -EIO;}
    if(functional_cp_ou_crank_control_ticket.request==pointer && functional_cp_ou_crank_control_ticket.destination==destination)
        *ticket=functional_cp_ou_crank_control_ticket.transaction;
    pthread_mutex_unlock(functional_cp_ou_crank_control_ticket_mutex);
    *__errno_location()=saved_errno;return 0;
}
static int native_functional_ou_crank_release(unsigned int destination,void *pointer,int *result) {
    if(functional_cp_ou_crank_control_ticket_pid!=(unsigned int)getpid()){*result=-ESTALE;return 1;}
    uint64_t ticket=0;
    int rc=native_ou_crank_ticket_for(destination,pointer,&ticket);
    if(rc){*result=rc;return 1;}
    return native_functional_camera_ou_crank_release(destination,pointer,real_free_msg,record,result,ticket);
}
static void native_ou_crank_allocated(unsigned int id,void **message,int result,unsigned int count) {
    (void)id;
    if(result || count!=1 || !message || !*message ||
       !__atomic_load_n(&functional_cp_ou_crank_control_used,__ATOMIC_ACQUIRE) ||
       functional_cp_ou_crank_control_ticket_pid!=(unsigned int)getpid())return;
    int saved_errno=*__errno_location();
    if(pthread_mutex_lock(functional_cp_ou_crank_control_ticket_mutex))return;
    if(functional_cp_ou_crank_control_ticket.request==*message) {
        functional_cp_ou_crank_control_ticket.request=0;functional_cp_ou_crank_control_ticket.destination=0;
        functional_cp_ou_crank_control_ticket.transaction=0;
    }
    pthread_mutex_unlock(functional_cp_ou_crank_control_ticket_mutex);*__errno_location()=saved_errno;
}
static int native_tracked_allocate_msg(unsigned int id,void **message,unsigned int size,unsigned int count) {
    if(!native_real_allocate_msg)__builtin_trap();
    int result=native_real_allocate_msg(id,message,size,count),saved_errno=*__errno_location();
    if(__atomic_load_n(&functional_bb_timecode_control_used,__ATOMIC_ACQUIRE) &&
       !result && count==1 && message && *message) {
        /* Retire historical addresses only; never change the allocator's result. */
        (void)full_bb_timecode_control_observe_allocate(id,*message,size,count,result);
    }
    native_movie_format_allocated(id,message,result,count);
    native_ou_crank_allocated(id,message,result,count);
    *__errno_location()=saved_errno;
    return result;
}
static void native_pin_peer_allocated(unsigned int id,void **message,int result,unsigned int count) {
    if(result || count!=1 || !message || !*message)return;
    if(functional_cp_parameter_bank_ticket.pointer==*message) {
        functional_cp_parameter_bank_ticket.pointer=0;functional_cp_parameter_bank_ticket.destination=0;
        functional_cp_parameter_bank_ticket.transaction=0;
    }
    if(!__atomic_load_n(&pinmem_peer_connections_used,__ATOMIC_ACQUIRE))return;
    int saved_errno=*__errno_location();
    const unsigned long long generations[3]={full_scalar_connection_observe_allocate(id,*message),
        full_adf_connection_observe_allocate(id,*message),full_pinmem_drawinfo_connection_observe_allocate(id,*message)};
    for(unsigned int i=0;i<3;i++)if(generations[i]){
        char text[280];snprintf(text,sizeof text,"pid=%d tid=%ld endpoint=%u pointer=%p destination=%#x allocation_generation=%llu allocator=osal_valloc_msg_wait actual_successful_return=1 capture_verified=0",getpid(),syscall(178),i,*message,id,generations[i]);
        record("PIN_PEER_REAL_ALLOCATION ",text);
    }
    *__errno_location()=saved_errno;
}
int osal_valloc_msg_wait(unsigned int id, void **message, unsigned int size, unsigned int count) {
    if (!real_allocate_msg) __builtin_trap();
    if (id == 0x004b024e) {
        char probe[96];
        snprintf(probe, sizeof probe, "tid=%ld size=%u count=%u", syscall(178), size, count);
        record("VERSION_VALLOC_HIT ", probe);
    }
    if (0 && id == 0x80924127 && size == 40 && count == 1 && message) {
        /* libObj sensor GetInh/GetState family (clients at libObj+0xcc07c/+0xed6e0):
           valloc 40 bytes from the absent 0x8092-node sensor queue, sync query
           {0x92,0x111,...}. Without a reply the CInfraIndctr lazy-init at
           libObj+0xc7cfc leaves its [0x28] sub-object dangling and the next
           indicator log SEGVs (run-7fan0f7i/8bgy9uuw at libObj+0xc7ce4). */
        extern void *malloc(unsigned long);
        unsigned char *raw = malloc(16 + 40);
        if (!raw) return -1024;
        for (int i = 0; i < 56; ++i) raw[i] = 0;
        *(unsigned int *)(raw + 8) = 40;
        *message = raw + 16;
        pthread_mutex_lock(lens_pool_lock);
        int slot = -1;
        for (int i = 0; i < LENS_POOL_SLOTS; ++i)
            if (!lens_pool[i].live) { slot = i; break; }
        if (slot >= 0) {
            lens_pool[slot].live = 2;
            lens_pool[slot].message = *message;
            lens_pool[slot].borrowed_from = 0;
        }
        pthread_mutex_unlock(lens_pool_lock);
        record("SENSOR_POOL_ALLOC ", "malloc'd 40 bytes with osal header");
        return 0;
    }
    if (0 && id == 0x003e014d && size == 112 && count == 1 && message && !backup_service_enabled) {
        /* Diagnostic-only path: with the reply service disabled the valloc keeps
           failing exactly as before (silent return 0 + infinite retry), but the
           first commands are logged so the reply policy can be made selective. */
        return real_allocate_msg(id, message, size, count);
    }
    if (0 && id == 0x003e014d && size == 112 && count == 1 && message) {
        /* libbackup backup_sync_msg (libbackup+0x1a10) vallocs 112 bytes from the
           CP-side backup queue; without it every call fails silently (returns 0 with
           the result word untouched) and the daemon retries forever (39k+ per run).
           The message never enters a kernel queue (the sync send is serviced inline),
           so a malloc'd buffer with the 16-byte osal header (size at -8, src at -0xc)
           satisfies osal_msg_size/get_msg_src exactly. */
        extern void *malloc(unsigned long);
        unsigned char *raw = malloc(16 + 112);
        if (!raw) return -1024;
        for (int i = 0; i < 128; ++i) raw[i] = 0;
        *(unsigned int *)(raw + 8) = 112;
        *message = raw + 16;
        pthread_mutex_lock(lens_pool_lock);
        int slot = -1;
        for (int i = 0; i < LENS_POOL_SLOTS; ++i)
            if (!lens_pool[i].live) { slot = i; break; }
        if (slot >= 0) {
            lens_pool[slot].live = 2;  /* 2 = malloc'd, free with free(raw) */
            lens_pool[slot].message = *message;
            lens_pool[slot].borrowed_from = 0;
        }
        pthread_mutex_unlock(lens_pool_lock);
        record("BACKUP_POOL_ALLOC ", slot >= 0 ? "malloc'd 112 bytes with osal header" : "map full; leak instead of wrong free");
        return 0;
    }
    if (id == 0x912503d0 && size == 20 && count == 1 && message) {
        /* Borrow the ulog queue pool: the CP updater queue does not exist in QEMU. */
        int result = real_allocate_msg(0x8f013a, message, 20, 1);
        native_pin_peer_allocated(0x8f013a,message,result,1);
        native_crank_allocated(0x8f013a,message,result,1);
        native_movie_format_allocated(0x8f013a,message,result,1);
        if (!result) {
            pthread_mutex_lock(lens_pool_lock);
            int slot = -1;
            for (int i = 0; i < LENS_POOL_SLOTS; ++i)
                if (!lens_pool[i].live) { slot = i; break; }
            if (slot >= 0) {
                lens_pool[slot].live = 1;
                lens_pool[slot].message = *message;
                lens_pool[slot].borrowed_from = 0x8f013a;
            }
            pthread_mutex_unlock(lens_pool_lock);
            record("LENS_POOL_ALLOC ", slot >= 0 ? "borrowed 20 bytes from 0x8f013a" : "map full; free will passthrough");
        }
        return result;
    }
    int result=real_allocate_msg(id, message, size, count),saved_errno=*__errno_location();
    native_pin_peer_allocated(id,message,result,count);
    native_crank_allocated(id,message,result,count);
    native_movie_format_allocated(id,message,result,count);
    native_face_sdk_observation(1,id,!result && message?*message:0,size,result,__builtin_return_address(0));
    *__errno_location()=saved_errno;return result;
}
static __attribute__((noinline)) void native_pin_format_readback(void) {
    struct pin_connection_snapshot state;
    full_pin_connection_snapshot(&state);
    if (!state.format_consumed) return;
    struct pin_control_snapshot pool;
    pin_control_snapshot(&pool);
    char text[400];
    snprintf(text, sizeof text,
             "tid=%ld handle=%#x format_cpu_consumed=%u buffer_released=%u live=%u pin_index=%u ordinal=%u code=%u component=%u encoded_flags=%u width=%u height=%u camera_startup_verified=0",
             syscall(178), state.buffer_handle, state.format_consumed, state.buffer_released, pool.live,
             state.format_current.pin_index, state.format_current.ordinal, state.format_current.code,
             state.format_current.component, state.format_current.encoded_flags,
             state.format_current.width, state.format_current.height);
    record("FULL_PIN_FORMAT_PERSISTENT_READBACK ", text);
}
int osal_free_msg(unsigned int id, void *message) {
    if (!real_free_msg) __builtin_trap();
    int ou_result;
    if(__atomic_load_n(&functional_cp_ou_crank_control_used,__ATOMIC_ACQUIRE) &&
       native_functional_ou_crank_release(id,message,&ou_result))return ou_result;
    int media_mount_trace=trace_media_mount_completion("FULL_MEDIA_MOUNT_FREE_ENTER ",id,message);
    int vdf_result;
    if(functional_camera_enabled && functional_capture_release_notification(id,message,&vdf_result))return vdf_result;
    if(functional_camera_enabled && full_imaging_release_reply(id,message,real_free_msg,record,&vdf_result))return vdf_result;
    if(__atomic_load_n(&functional_startup_control_used,__ATOMIC_ACQUIRE) &&
       native_functional_startup_control_release(id,message,&vdf_result))return vdf_result;
    if(__atomic_load_n(&functional_still_format_used,__ATOMIC_ACQUIRE) &&
       native_functional_still_format_release(id,message,&vdf_result))return vdf_result;
    if(native_functional_face_release(id,message,&vdf_result))return vdf_result;
    if(native_background_start_release(id,message,&vdf_result))return vdf_result;
    if(__atomic_load_n(&functional_histogram_used,__ATOMIC_ACQUIRE) &&
       native_histogram_release(id,message,&vdf_result))return vdf_result;
    if(__atomic_load_n(&functional_layout_stage_used,__ATOMIC_ACQUIRE)) {
        uint64_t ticket=functional_layout_stage_ticket.pointer==message && functional_layout_stage_ticket.destination==id?
            functional_layout_stage_ticket.cycle:0;
        if(functional_vdf_layout_stage_release_cycle(id,message,ticket,real_free_msg,record,&vdf_result)) {
            if(!vdf_result && ticket) {
                functional_layout_stage_ticket.pointer=0;functional_layout_stage_ticket.destination=0;functional_layout_stage_ticket.cycle=0;
            }
            return vdf_result;
        }
    }
    if(__atomic_load_n(&functional_cp_zoom_used,__ATOMIC_ACQUIRE) &&
       functional_cp_zoom_release(id,message,real_free_msg,record,&vdf_result))return vdf_result;
    if(__atomic_load_n(&functional_vdf_path_used,__ATOMIC_ACQUIRE)) {
        uint64_t ticket=functional_vdf_ticket.pointer==message && functional_vdf_ticket.destination==id?
            functional_vdf_ticket.cycle:0;
        if(functional_vdf_path_release_cycle(id,message,ticket,real_free_msg,record,&vdf_result)) {
            if(!vdf_result && ticket) {
                functional_vdf_ticket.pointer=0;functional_vdf_ticket.destination=0;functional_vdf_ticket.cycle=0;
            }
            return vdf_result;
        }
    }
    if(__atomic_load_n(&functional_cp_movie_format_used,__ATOMIC_ACQUIRE) &&
       native_functional_camera_movie_format_release(id,message,real_free_msg,record,&vdf_result,
           native_movie_format_ticket_for(id,message),0))return vdf_result;
    if(__atomic_load_n(&functional_cp_crank_control_used,__ATOMIC_ACQUIRE) &&
       native_functional_camera_crank_release(id,message,real_free_msg,record,&vdf_result,
           native_crank_ticket_for(id,message),0))return vdf_result;
    if(__atomic_load_n(&functional_cp_parameter_bank_used,__ATOMIC_ACQUIRE)) {
        uint64_t ticket=functional_cp_parameter_bank_ticket.pointer==message &&
            functional_cp_parameter_bank_ticket.destination==id?functional_cp_parameter_bank_ticket.transaction:0;
        if(native_functional_camera_parameter_release(id,message,real_free_msg,record,&vdf_result,ticket)) {
            /* Keep the completed event ticket until a real allocation reuses its pointer. */
            return vdf_result;
        }
    }
    if(__atomic_load_n(&functional_camera_control_used,__ATOMIC_ACQUIRE) &&
       functional_camera_events_release(id,message,real_free_msg,record,&vdf_result))return vdf_result;
    if(__atomic_load_n(&functional_mpr_codec_used,__ATOMIC_ACQUIRE)){
        const struct full_imaging_io io={real_allocate_msg,real_free_msg,real_set_source,
            real_send_msg,real_msg_size,real_get_source,record};
        if(functional_mpr_codec_release_if_owned(id,message,&io,&vdf_result))return vdf_result;
    }
    if(pinmem_hdmi_video_connection_enabled &&
       full_hdmi_video_state_release(id,message,real_free_msg,record,&vdf_result)) {
        native_hdmi_video_progress();return vdf_result;
    }
    if(__atomic_load_n(&pinmem_hdmi_video_connection_used,__ATOMIC_ACQUIRE) &&
       full_pinmem_hdmi_video_connection_release(id,message,real_free_msg,record,&vdf_result))return vdf_result;
    if(__atomic_load_n(&pinmem_osd_connection_used,__ATOMIC_ACQUIRE) &&
       full_pinmem_osd_connection_release(id,message,real_free_msg,record,&vdf_result))return vdf_result;
    if(__atomic_load_n(&cp302c_no_transition_used,__ATOMIC_ACQUIRE) &&
       native_cp302c_release_reply(id,message,real_free_msg,record,&vdf_result))return vdf_result;
    if(__atomic_load_n(&cp_notification_control_used,__ATOMIC_ACQUIRE) &&
       native_cp_notification_release_reply(id,message,real_free_msg,record,&vdf_result))return vdf_result;
    if(__atomic_load_n(&cp_capture_format_used,__ATOMIC_ACQUIRE) &&
       native_cp_capture_format_diagnostic_release_reply(id,message,real_free_msg,record,&vdf_result))return vdf_result;
    if(__atomic_load_n(&cp_owned_state_used,__ATOMIC_ACQUIRE) &&
       native_cp_state_publication_release(id,message,real_free_msg,record,&vdf_result))return vdf_result;
    if(__atomic_load_n(&cp_movie_format_used,__ATOMIC_ACQUIRE) &&
       native_cp_movie_format_diagnostic_release_reply(id,message,real_free_msg,record,&vdf_result))return vdf_result;
    if(__atomic_load_n(&cp_ee_controls_used,__ATOMIC_ACQUIRE) &&
       native_cp_ee_controls_diagnostic_release_reply(id,message,real_free_msg,record,&vdf_result))return vdf_result;
    if(__atomic_load_n(&cp_startup_controls_used,__ATOMIC_ACQUIRE) &&
       native_cp_startup_controls_diagnostic_release_reply(id,message,real_free_msg,record,&vdf_result))return vdf_result;
    if (native_cp_background_release(id,message,real_free_msg,record,&vdf_result)) {
        char text[180];snprintf(text,sizeof text,"tid=%ld owner=%#x message=%p caller=%p rc=%d",
            syscall(178),id,message,__builtin_return_address(0),vdf_result);
        record("NATIVE_CP_BACKGROUND_FREE_CALLER ",text);
        return vdf_result;
    }
    if(rm_file_enabled && native_rm_file_release(id,message,real_free_msg,record,&vdf_result))return vdf_result;
    if (__atomic_load_n(&pin_connection_used, __ATOMIC_ACQUIRE) &&
        full_pin_connection_release(id, message, real_free_msg, record, &vdf_result)) {
        if (!vdf_result) native_pin_format_readback();
        return vdf_result;
    }
    if (__atomic_load_n(&vef_path_used, __ATOMIC_ACQUIRE) &&
        full_vef_path_release_reply(id, message, real_free_msg, record, &vdf_result))
        return vdf_result;
    if (__atomic_load_n(&adf_proc_used, __ATOMIC_ACQUIRE) &&
        full_adf_proc_release_reply(id, message, real_free_msg, record, &vdf_result))
        return vdf_result;
    if (__atomic_load_n(&adf_set_input_used, __ATOMIC_ACQUIRE) &&
        full_adf_set_input_release_reply(id, message, real_free_msg, record, &vdf_result))
        return vdf_result;
    if (__atomic_load_n(&adf_set_output_used, __ATOMIC_ACQUIRE) &&
        full_adf_set_output_release_reply(id, message, real_free_msg, record, &vdf_result))
        return vdf_result;
    if (__atomic_load_n(&vef_pinmem_control_connection_used, __ATOMIC_ACQUIRE) &&
        full_vef_pinmem_control_connection_release(id, message, real_free_msg, record, &vdf_result))
        return vdf_result;
    if (__atomic_load_n(&pinmem_peer_connections_used, __ATOMIC_ACQUIRE) &&
        (full_scalar_connection_release(id, message, real_free_msg, record, &vdf_result) ||
         full_adf_connection_release(id, message, real_free_msg, record, &vdf_result) ||
         full_pinmem_drawinfo_connection_release(id, message, real_free_msg, record, &vdf_result))) {
        int saved_errno=*__errno_location();char text[260];
        snprintf(text,sizeof text,"pid=%d tid=%ld pointer=%p destination=%#x caller=%p rc=%d caller_module_identity_verified=0 capture_verified=0",
            getpid(),syscall(178),message,id,__builtin_return_address(0),vdf_result);
        record("PIN_PEER_NATIVE_FREE_ORIGIN ",text);
        *__errno_location()=saved_errno;return vdf_result;
    }
    if (__atomic_load_n(&adf_hdmi_audio_connection_used, __ATOMIC_ACQUIRE) &&
        full_adf_hdmi_audio_connection_release(id, message, real_free_msg, record, &vdf_result)) {
        if(!vdf_result)native_background_start_progress();
        return vdf_result;
    }
    if (__atomic_load_n(&vef_pinmem_input_connection_used, __ATOMIC_ACQUIRE) &&
        full_vef_pinmem_input_connection_release(id, message, real_free_msg, record, &vdf_result))
        return vdf_result;
    if (__atomic_load_n(&infrabb_vef_control_connection_used, __ATOMIC_ACQUIRE) &&
        full_infrabb_vef_control_connection_release(id, message, real_free_msg, record, &vdf_result))
        return vdf_result;
    if (__atomic_load_n(&infrabb_vef_connection_used, __ATOMIC_ACQUIRE) &&
        full_infrabb_vef_connection_release(id, message, real_free_msg, record, &vdf_result))
        return vdf_result;
    if (__atomic_load_n(&imaging_adf_connection_used, __ATOMIC_ACQUIRE) &&
        full_imaging_adf_connection_release(id, message, real_free_msg, record, &vdf_result))
        return vdf_result;
    if (__atomic_load_n(&imaging_control_connection_used, __ATOMIC_ACQUIRE) &&
        full_imaging_control_connection_release(id, message, real_free_msg, record, &vdf_result))
        return vdf_result;
    if (__atomic_load_n(&imaging_pin_connection_used, __ATOMIC_ACQUIRE) &&
        full_imaging_pin_connection_release(id, message, real_free_msg, record, &vdf_result))
        return vdf_result;
    if (__atomic_load_n(&functional_bb_timecode_control_used, __ATOMIC_ACQUIRE) &&
        full_bb_timecode_control_release_reply(id, message, real_free_msg, record, &vdf_result))
        return vdf_result;
    if (__atomic_load_n(&bb_set_mode_used, __ATOMIC_ACQUIRE) &&
        full_bb_set_mode_release_reply(id, message, real_free_msg, record, &vdf_result))
        return vdf_result;
    if (__atomic_load_n(&tcin_config_used, __ATOMIC_ACQUIRE) &&
        full_tcin_release_reply(id, message, real_free_msg, record, &vdf_result))
        return vdf_result;
    if (__atomic_load_n(&touch_config_used, __ATOMIC_ACQUIRE) &&
        full_touch_panel_release_reply(id, message, real_free_msg, record, &vdf_result))
        return vdf_result;
    if (__atomic_load_n(&vdf_config_used, __ATOMIC_ACQUIRE) &&
        full_vdf_release_reply(id, message, real_free_msg, record, &vdf_result))
        return vdf_result;
    if (__atomic_load_n(&hdmi_config_used, __ATOMIC_ACQUIRE) &&
        full_hdmi_release_reply(id, message, real_free_msg, record, &vdf_result))
        return vdf_result;
    if (__atomic_load_n(&audio_config_used, __ATOMIC_ACQUIRE) &&
        full_audio_release_reply(id, message, real_free_msg, record, &vdf_result))
        return vdf_result;
    if (__atomic_load_n(&dig_level_used, __ATOMIC_ACQUIRE) &&
        native_dig_level_release(id, message, real_free_msg, record, &vdf_result))
        return vdf_result;
    if (__atomic_load_n(&dmm_unit_used, __ATOMIC_ACQUIRE) &&
        native_dmm_unit_release(id, message, real_free_msg, record, &vdf_result))
        return vdf_result;
    if (__atomic_load_n(&pin_registry_used, __ATOMIC_ACQUIRE) &&
        (full_vef_release_reply(id, message, real_free_msg, record, &vdf_result) ||
         full_pinmem_release_reply(id, message, real_free_msg, record, &vdf_result) ||
         full_scalar_release_reply(id, message, real_free_msg, record, &vdf_result) ||
         full_adf_release_reply(id, message, real_free_msg, record, &vdf_result) ||
         full_hdmi_pin_release_reply(id, message, real_free_msg, record, &vdf_result) ||
         native_osdpin_release_reply(id, message, real_free_msg, record, &vdf_result) ||
         native_drawinfo_release_reply(id, message, real_free_msg, record, &vdf_result) ||
         native_infraimaging_release_reply(id, message, real_free_msg, record, &vdf_result) ||
         native_infrabb_release_reply(id, message, real_free_msg, record, &vdf_result)))
        return vdf_result;
    if (id == 0x912503d0 && message) {
        unsigned int from = 0;
        unsigned int flags = lens_pool_lookup_flags(message, &from);
        if (flags == 2) { extern void free(void *); free((char *)message - 16); return 0; }
        if (from) return real_free_msg(from, message);
    }
    int result=real_free_msg(id,message),saved_errno=*__errno_location();
    if(functional_camera_enabled)
        functional_face_ap_freed(&functional_face_ap_state,syscall(178),id,message,result,functional_face_ap_record_event);
    if(functional_camera_enabled)(void)functional_jpeg_codec_observe_freed(id,message,result);
    if(functional_camera_enabled)functional_capture_observe_freed(id,message,result,(uintptr_t)__builtin_return_address(0));
    if(functional_camera_enabled && id==0x02820746u)
        native_face_sdk_observation(4,id,message,0,result,__builtin_return_address(0));
    if(media_mount_trace) {
        char text[180];snprintf(text,sizeof text,"tid=%ld id=%#x message=%p result=%d caller=%p",
                               syscall(178),id,message,result,__builtin_return_address(0));
        record("FULL_MEDIA_MOUNT_FREE_RETURN ",text);
    }
    *__errno_location()=saved_errno;
    return result;
}
/* Virtual CP release-inhibit endpoint (SID 0x90040193, command 0x403d).
   Evidence (analysis/qemu-boot-research/main-screen-entry/cp-cmd/REPORT.md):
   - appFw sends a 16-byte request here from execute_infra_cmd_i (0x353a4ec) and waits for a 12-byte
     reply it copies into its own buffer, then accepts the call only when reply+8 == 0xf000
     (0x353a4f0..0x353a4f8).
   - The real CP producer is cpapp-b.bin file offset 0x9dc4de: it allocates 12 bytes, writes
     type=1, cmd=0x403d, echoes the request token, status 0xf000, source=0x90040193,
     destination=0x80020002, and sends asynchronously.
   - The original defers that reply only while a release is active (0x9d9642 reason mask 0x8000).
     This virtual camera has no active release, so the "no active release" branch (immediate reply)
     is the honest one; the deferral branch is NOT implemented and is recorded as such.
   - This consumes the request: appFw still owns and frees its own buffer, so this function must not
     free it. If the allocation or send fails we refuse to answer instead of inventing success. */
static int cp_release_service(unsigned int destination, void *request) {
    if (!real_allocate_msg || !real_send_msg || !real_free_msg || !real_set_source || !real_msg_size || !real_get_source)
        return -1021;
    if (!request) return -1024;
    unsigned int size = real_msg_size(request);
    if (size < 16) return -1024;
    const unsigned short *half = request;
    unsigned int type = *(const unsigned char *)request;
    unsigned int command = half[1];
    if (type != 5 || command != 0x403d) return -1024;
    const unsigned int *words = request;
    unsigned int token = words[1];
    unsigned int source = real_get_source(request);
    void *reply = 0;
    int result = real_allocate_msg(source, &reply, 12, 1);
    if (result || !reply) return result ? result : -1024;
    unsigned char *body = reply;
    body[0] = 1;                       /* reply type */
    body[1] = 0;                       /* deterministic zero; CP does not guarantee this byte */
    body[2] = (unsigned char)(command & 0xff);
    body[3] = (unsigned char)(command >> 8);
    *(unsigned int *)(body + 4) = token; /* echo the real request token */
    *(unsigned int *)(body + 8) = 0xf000; /* status: success */
    real_set_source(reply, destination);
    result = real_send_msg(source, reply);
    if (result) real_free_msg(source, reply);
    char text[224];
    snprintf(text, sizeof text,
             "cmd=%#x bytes=%u token=%#x source=%#x result=%d request=%08x,%08x,%08x,%08x",
             command, size, token, source, result, words[0], words[1], words[2], words[3]);
    record("CP_RELEASE_SERVICE ", text);
    if (result) record("CP_RELEASE_SERVICE_FAILED ", "reply not delivered; request left unanswered");
    return result;
}
/* SID 0x90280964 is the Darwin (CP) time service. OptionInstaller::TimeManagement::
   initialize_time_manager asks it for the power-off time and the total time, then blocks in
   osal_rcv_msg_tmo(reply_queue, -1) waiting for the answer. Nothing in this emulated camera
   registers that SID, and the transport used to report success anyway, so the worker thread of
   libInfraOptionInstall parked there forever and never reached its ready=1 store
   (libInfraOptionInstall 0xc61c) - which in turn kept every 0x01ae852d license query at
   "not ready" and made sequence_boot::run_i assert.
   The firmware has its own documented fallback for an absent CP: when osal_snd_msg fails it
   reads the same values from the backup subsystem (label_163f0 -> read_from_backup) instead of
   waiting. Reporting the real "no such destination" error therefore hands control to the
   firmware's own degradation path instead of inventing a reply. The reply contract, recovered
   from the shipped library, is recorded in the report for a future real endpoint:
   reply byte+2 == 0, cmd1 requires u32+4 == 1, cmd2 requires (byte+4 & 0xc1) == 0xc1, and
   u32+8 carries the value in both rounds. */
/* Every sync OSAL request goes through one helper (appFw 0x3599c6c: valloc -> memcpy ->
   osal_snd_sync_msg -> copy_back). Hooking osal_snd_sync_msg only shows that helper's own frame,
   so the real client of a failing request stays invisible. This entry probe records the helper's
   caller (x30), the raw destination value, the request length and the first body word, which is
   what identifies the subsystem that asked. Replays the overwritten instructions verbatim. */
static unsigned int sync_call_seen;
void capture_sync_call(unsigned long caller, unsigned long body, unsigned long length,
                       unsigned long raw_id) {
    if (sync_call_seen++ >= 40) return;
    unsigned int first = 0;
    if (body > 0x100000UL && body < 0x800000000000UL) first = *(unsigned int *)body;
    char text[200];
    snprintf(text, sizeof text, "n=%u tid=%ld caller=appFw+%#lx raw=%#x id=%#x len=%lu body0=%08x",
             sync_call_seen, syscall(178), (unsigned long)(caller - appfw_base), (unsigned int)raw_id,
             (unsigned int)(raw_id & 0x7fff), length, first);
    record("SYNC_CALL ", text);
}
__asm__(
".text\n"
".globl sync_call_trampoline\n"
".type sync_call_trampoline, %function\n"
"sync_call_trampoline:\n"
"    mov x3, x2\n"                  /* raw id (w2) */
"    mov x2, x1\n"                  /* length */
"    mov x1, x0\n"                  /* body */
"    mov x0, x30\n"                 /* caller of the helper */
PROBE_SAVE_ARGS
"    bl capture_sync_call\n"
PROBE_RESTORE_ARGS
"    .inst 0xa9bb7bfd\n"            /* stp x29,x30,[sp,#-80]! */
"    .inst 0x910003fd\n"            /* mov x29,sp */
"    .inst 0xa90153f3\n"            /* stp x19,x20,[sp,#16] */
"    .inst 0x2a0203f4\n"            /* mov w20,w2 */
"    adrp x16, sync_call_continue\n"
"    ldr x16, [x16, #:lo12:sync_call_continue]\n"
"    br x16\n"
);
extern void sync_call_trampoline(void);
static void *sync_call_continue;
static void start_bus_power_module(void) {
    void *handle = real_dlopen("libBusPower.so", 1 | 0x100 /* RTLD_LAZY | RTLD_GLOBAL */);
    char text[256];
    if (!handle) {
        typedef const char *(*dlerror_type)(void);
        dlerror_type get_error = (dlerror_type)real_dlsym((void *)-1, "dlerror");
        const char *reason = get_error ? get_error() : 0;
        snprintf(text, sizeof text, "dlopen failed: %s", reason && *reason ? reason : "(no dlerror)");
        record("BUSPOWER ", text);
        return;
    }
    typedef void (*init_type)(void);
    init_type bus_power_init = (init_type)real_dlsym(handle, "BusPower_Init");
    if (!bus_power_init) { record("BUSPOWER ", "lib loaded but BusPower_Init missing"); return; }
    record("BUSPOWER ", "calling BusPower_Init (firmware's own module entry)");
    bus_power_init();
    record("BUSPOWER ", "BusPower_Init returned");
}
static void install_sync_call_probe(unsigned long base) {
    sync_call_continue = (void *)(base + 0x3599c6cUL + 16);
    arm_entry_probe(base + 0x3599c6cUL, (const unsigned int[4]){0xa9bb7bfd, 0x910003fd, 0xa90153f3, 0x2a0203f4},
                    (void *)sync_call_trampoline, sync_call_continue, "sync_call 0x3599c6c");
}
static unsigned int cp_time_unavailable;

int osal_snd_msg(unsigned int id, void *message) {
    audit_cp_background_input(id,message,"async",__builtin_return_address(0));
    /* Virtual UPM peer: the board has no battery/power IC, so nobody answers module 0x809208D0.
       AppFw treats that as a fatal model-system error (upm_add_battery_check -> abort).
       Accept the message as a virtual power service, log it, and consume it like a real queue
       would (success path does not free, the receiver owns it). Virtual only: physical=0. */
    if (upm_diagnostic_enabled() && real_free_msg && real_msg_size && message &&
        upm_diagnostic_match(id,message,real_msg_size(message),0)) {
        unsigned int bytes=(real_msg_size&&message)?real_msg_size(message):0;
        unsigned int mid=0;
        if (bytes>=4 && message) {
            const unsigned char *w=message;
            mid=(unsigned)w[0]|((unsigned)w[1]<<8)|((unsigned)w[2]<<16)|((unsigned)w[3]<<24);
        }
        char text[140];
        snprintf(text,sizeof text,"dst=0x%08x msg=0x%08x bytes=%u virtual_accept=1 physical_compatible=0",id,mid,bytes);
        record("POWER_UPM_VIRTUAL ",text);
        if (real_free_msg && message) real_free_msg(id, message);
        return 0;
    }
    if(lens_position_enabled && !functional_camera_enabled && id==FULL_IMAGING_LENS_POSITION_CP) {
        const struct full_imaging_io lens_io={real_allocate_msg,real_free_msg,real_set_source,
            real_send_msg,real_msg_size,real_get_source,record};
        int result;
        if(full_imaging_functional_dispatch(id,message,&lens_io,&result))return result;
    }
    if(functional_camera_enabled) {
        const struct full_imaging_io capture_io={real_allocate_msg,real_free_msg,real_set_source,
            real_send_msg,real_msg_size,real_get_source,record};
        int capture_result;
        if(functional_capture_terminal_send(id,message,&capture_io,&capture_result))return capture_result;
        if(functional_capture_dmm(id,message,&capture_io,(uintptr_t)__builtin_return_address(0),&capture_result))return capture_result;
        const struct native_cp_state_publication_guard capture_guard={functional_capture_reserve_resources,
            full_vef_resources_unlock,functional_capture_predecessors_ready};
        if(functional_capture_dispatch(id,message,&capture_io,&capture_guard,&capture_result))return capture_result;
        if(full_imaging_functional_dispatch(id,message,&capture_io,&capture_result))return capture_result;
    }
    if(cp302c_no_transition_enabled && id==NATIVE_CP_BACKGROUND_SID) {
        __atomic_store_n(&cp302c_no_transition_used,1,__ATOMIC_RELEASE);
        const struct full_imaging_io io={real_allocate_msg,real_free_msg,real_set_source,
            real_send_msg,real_msg_size,real_get_source,record};
        const struct native_cp302c_guard guard={cp302c_no_transition_reserve_resources,
            full_vef_resources_unlock,cp302c_no_transition_predecessors_ready};
        int result;
        if(native_cp302c_dispatch(id,message,&io,&guard,1,&result))return result;
    }
    if(functional_camera_enabled && id==FUNCTIONAL_HISTOGRAM_SID && message && real_msg_size) {
        const unsigned char *wire=message;unsigned int bytes=real_msg_size(message);
        if(bytes>=4 && wire[0]==0x0d && wire[1]==0x20 && wire[2]==0x48 && wire[3]==1) {
            if(bytes!=FUNCTIONAL_HISTOGRAM_REQUEST_BYTES || wire[4]!=12 || wire[5] || wire[6]!=1 || wire[7]!=0x80)return -ENOTSUP;
            if(functional_camera_setup_error)return functional_camera_setup_error;
            if(!cp302c_no_transition_predecessors_ready())return -ENODATA;
            int rc=functional_histogram_prepare();if(rc)return rc;
            rc=functional_camera_global_queue_bind(message,__builtin_return_address(0),0x148);if(rc)return rc;
            const struct full_imaging_io io={real_allocate_msg,real_free_msg,real_set_source,real_send_msg,real_msg_size,real_get_source,record};
            const struct native_cp_state_publication_guard guard={functional_histogram_reserve_resources,full_vef_resources_unlock,cp302c_no_transition_predecessors_ready};
            __atomic_store_n(&functional_histogram_used,1,__ATOMIC_RELEASE);
            int result;if(functional_histogram_dispatch(id,message,&io,&guard,1,&result))return result;
            return -ENOTSUP;
        }
    }
    if(functional_camera_enabled && id==FUNCTIONAL_VDF_PATH_SID && message && real_msg_size) {
        const unsigned char *wire=message;
        unsigned int bytes=real_msg_size(message);
        if(bytes>=4 && wire[0]==0x0d && wire[1]==0x20 && wire[3]==0x01 &&
           (wire[2]==0x38 || wire[2]==0x53 || wire[2]==0x4c || wire[2]==0x52 || wire[2]==0x62 || wire[2]==0x63 || wire[2]==0x70 || wire[2]==0x41 || wire[2]==0x5e ||
            wire[2]==0x11 || wire[2]==0x66 || wire[2]==0x67 || wire[2]==0x5f || wire[2]==0x28)) {
            unsigned int required=wire[2]==0x38?FUNCTIONAL_VDF_PATH_REQUEST_BYTES:
                wire[2]==0x53?FUNCTIONAL_VDF_ZEBRA_REQUEST_BYTES:
                wire[2]==0x4c?FUNCTIONAL_VDF_LAYOUT_REQUEST_BYTES:
                wire[2]==0x52?FUNCTIONAL_VDF_PEAKING_REQUEST_BYTES:
                wire[2]==0x62?FUNCTIONAL_VDF_FLAG_REQUEST_BYTES:
                wire[2]==0x63?FUNCTIONAL_VDF_ZERO6_REQUEST_BYTES:
                wire[2]==0x70?FUNCTIONAL_VDF_EFRAMING_OUTPUT_REQUEST_BYTES:
                wire[2]==0x5e?FUNCTIONAL_VDF_BIT_WIDTH_REQUEST_BYTES:
                wire[2]==0x11 || wire[2]==0x66?36u:wire[2]==0x67?10u:wire[2]==0x5f?12u:wire[2]==0x28?20u:FUNCTIONAL_VDF_REFRESH_REQUEST_BYTES;
            if(bytes!=required || wire[4]!=required || wire[5] || wire[6]!=1 || wire[7]!=0x80)
                return -ENOTSUP;
            if(functional_camera_setup_error)return functional_camera_setup_error;
            int route_ready=cp302c_no_transition_predecessors_ready();
            if(!route_ready) {
                if(wire[2]!=0x4c)return -ENODATA;
                const struct full_imaging_io stage_io={real_allocate_msg,real_free_msg,real_set_source,
                    real_send_msg,real_msg_size,real_get_source,record};
                if(full_bb_set_mode_enabled) {
                    int observed=full_bb_set_mode_observe_input(id,message,&stage_io);
                    if(observed)return observed;
                }
                int prepared=functional_layout_stage_prepare();if(prepared)return prepared;
                __atomic_store_n(&functional_layout_stage_used,1,__ATOMIC_RELEASE);
                int staged;
                if(functional_vdf_layout_stage_dispatch(id,message,&stage_io,1,route_ready,&staged))return staged;
                return -ENOTSUP;
            }
            int prepared=functional_vdf_prepare();if(prepared)return prepared;
            if(wire[2]==0x41) {
                int bound=functional_camera_global_queue_bind(message,__builtin_return_address(0),0x141);
                if(bound)return bound;
            }
            const struct full_imaging_io io={real_allocate_msg,real_free_msg,real_set_source,
                real_send_msg,real_msg_size,real_get_source,record};
            const struct native_cp_state_publication_guard guard={functional_vdf_path_reserve_resources,
                full_vef_resources_unlock,cp302c_no_transition_predecessors_ready};
            __atomic_store_n(&functional_vdf_path_used,1,__ATOMIC_RELEASE);
            int result;
            if(functional_vdf_path_dispatch(id,message,&io,&guard,1,&result)) {
                if(!result && required==FUNCTIONAL_VDF_LAYOUT_REQUEST_BYTES) {
                    int bound=functional_layout_stage_bind_model();
                    if(bound) {
                        functional_layout_stage_error=bound;functional_camera_setup_error=bound;
                        char failure[128];snprintf(failure,sizeof failure,"rc=%d validated_late_layout_bound=0 capture_verified=0",bound);
                        record("FUNCTIONAL_LAYOUT_STAGE_BIND_FAILED ",failure);
                    }
                }
                return result;
            }
            return -ENOTSUP;
        }
    }
    if(functional_camera_enabled && id==FUNCTIONAL_JPEG_CODEC_SID){
        if(functional_camera_setup_error)return functional_camera_setup_error;
        const struct full_imaging_io io={real_allocate_msg,real_free_msg,real_set_source,
            real_send_msg,real_msg_size,real_get_source,record};
        int result;
        if(functional_jpeg_codec_dispatch(id,message,&io,&result))return result;
    }
    if(functional_camera_enabled && id==FUNCTIONAL_CAMERA_CONTROL_SID && message && real_msg_size) {
        const unsigned char *wire=message;unsigned int bytes=real_msg_size(message);
        if(bytes>=4 && wire[0]==5 && wire[2]==0x63 && wire[3]==0x40) {
            pthread_mutex_lock(cp_parameter_batch_mutex);
            int post_initial=cp_parameter_batch_state.owner_pid==getpid() && cp_parameter_batch_state.staged;
            pthread_mutex_unlock(cp_parameter_batch_mutex);
            if(post_initial) {
                if(bytes!=FCAM_CP_PARAMETER_BANK_BYTES)return -EMSGSIZE;
                if(functional_camera_setup_error)return functional_camera_setup_error;
                if(!real_get_source || real_get_source(message)!=CP_PARAMETER_BATCH_SOURCE)return -EPERM;
                if(!functional_cp_parameter_bank_predecessors_ready())return -ENODATA;
                int init_rc=fcam_bridge_init(record);if(init_rc)return init_rc;
                const struct full_imaging_io io={real_allocate_msg,real_free_msg,real_set_source,
                    real_send_msg,real_msg_size,real_get_source,record};
                const struct native_cp_state_publication_guard guard={functional_cp_parameter_bank_reserve_resources,
                    full_vef_resources_unlock,functional_cp_parameter_bank_predecessors_ready};
                __atomic_store_n(&functional_cp_parameter_bank_used,1,__ATOMIC_RELEASE);
                int result;
                if(native_functional_camera_parameter_dispatch(id,message,&io,&guard,1,&result)) {
                    struct native_functional_camera_parameter_snapshot bank={0};
                    native_functional_camera_parameter_snapshot(&bank);
                    if(bank.owned && bank.transaction && (bank.retained_request==message ||
                       (bank.request_freed && bank.request_pointer==message))) {
                        functional_cp_parameter_bank_ticket.pointer=message;functional_cp_parameter_bank_ticket.destination=id;
                        functional_cp_parameter_bank_ticket.transaction=bank.transaction;
                    }
                    return result;
                }
                return -ENOTSUP;
            }
        }
    }
    if(functional_camera_enabled && id==FUNCTIONAL_CAMERA_CONTROL_SID){
        const struct full_imaging_io io={real_allocate_msg,real_free_msg,real_set_source,
            real_send_msg,real_msg_size,real_get_source,record};
        const struct native_cp_state_publication_guard guard={functional_camera_control_reserve_resources,
            full_vef_resources_unlock,cp_owned_state_predecessors_ready};
        const unsigned char *wire=message;
        unsigned int bytes=message && real_msg_size?real_msg_size(message):0;
        unsigned int command=bytes>=4?wire[2]|(unsigned int)wire[3]<<8:0;
        if(bytes>=4 && wire[0]==0 && command==0x3006) {
            if(bytes!=FUNCTIONAL_BACKGROUND_START_REQUEST_BYTES)return -ENOTSUP;
            int prepared=functional_background_start_prepare();if(prepared)return prepared;
            int bound=functional_background_start_bind_original_source(__builtin_return_address(0),real_get_source?real_get_source(message):0);
            if(bound)return bound;
            const struct native_cp_state_publication_guard background_guard={functional_background_start_reserve_resources,
                full_vef_resources_unlock,cp302c_no_transition_predecessors_ready};
            __atomic_store_n(&functional_background_start_used,1,__ATOMIC_RELEASE);
            int result;
            if(functional_background_start_dispatch(id,message,&io,&background_guard,1,&result))return result;
            return -ENOTSUP;
        }
        if(bytes>=4 && wire[0]==5 && command==0x4001) {
            /* CP354768 only stores zoom configuration; the background profile owns these stores. */
            if(same_name(getenv("MENU_CP_BACKGROUND"),"virtual-mode3-cold-v1")) {
                int config_result;
                if(native_cp_background_dispatch(id,message,&io,1,&config_result))return config_result;
                return -ENOTSUP;
            }
            if(bytes!=CP_PARAMETER_ZOOM_BYTES)return -EMSGSIZE;
            if(!real_get_source || real_get_source(message)!=CP_PARAMETER_BATCH_SOURCE)return -EPERM;
            if(!cp_owned_state_enabled || !cp302c_no_transition_predecessors_ready())return -ENODATA;
            int prepared=functional_cp_zoom_prepare();if(prepared)return prepared;
            uint64_t previous=__atomic_load_n(&functional_cp_zoom_sequence,__ATOMIC_RELAXED);
            for(;;) {
                if(previous>UINT64_MAX-2)return -EOVERFLOW;
                if(__atomic_compare_exchange_n(&functional_cp_zoom_sequence,&previous,previous+2,0,
                    __ATOMIC_RELAXED,__ATOMIC_RELAXED))break;
            }
            const struct cp_start_state_guard data_guard={(uint32_t)getpid(),previous+2,previous+2,
                CP_START_STATE_ORIGIN_VIRTUAL_SOURCE,1};
            const struct native_cp_state_publication_guard zoom_guard={functional_cp_zoom_reserve_resources,
                functional_cp_zoom_release_resources,cp302c_no_transition_predecessors_ready};
            __atomic_store_n(&functional_cp_zoom_used,1,__ATOMIC_RELEASE);
            int result;
            if(functional_cp_zoom_dispatch(id,message,&io,&zoom_guard,&data_guard,1,&result))return result;
            return -ENOTSUP;
        }
        int selected=bytes>=12 && ((wire[0]==0 && bytes==24 && (command==0x3003 || command==0x3000)) ||
            (wire[0]==5 && bytes==12 && command==0x4073 && wire[8]<=1 && !wire[9] && !wire[10] && !wire[11]));
        if(selected && functional_camera_setup_error)return functional_camera_setup_error;
        if(selected && real_get_source && real_get_source(message)==FUNCTIONAL_CAMERA_CONTROL_AP &&
           cp_owned_state_predecessors_ready()){
            int init_rc=fcam_bridge_init(record);
            if(init_rc)return init_rc;
        }
        __atomic_store_n(&functional_camera_control_used,1,__ATOMIC_RELEASE);
        int result;
        if(native_functional_camera_control_dispatch(id,message,&io,&guard,1,&result))return result;
    }
    if(functional_camera_enabled && id==FUNCTIONAL_MPR_CODEC_DESTINATION && message &&
       real_msg_size && real_get_source && real_msg_size(message)==48 &&
       real_get_source(message)==FUNCTIONAL_MPR_CODEC_SOURCE){
        int result=functional_mpr_prepare();if(result)return result;
        const struct full_imaging_io io={real_allocate_msg,real_free_msg,real_set_source,
            real_send_msg,real_msg_size,real_get_source,record};
        __atomic_store_n(&functional_mpr_codec_used,1,__ATOMIC_RELEASE);
        if(functional_mpr_codec_dispatch(id,message,&io,1,&result))return result;
        record("FUNCTIONAL_MPR_UNSUPPORTED ","canonical-codec-request-not-implemented physical_ASIC_verified=0 capture_verified=0");
        return -ENOTSUP;
    }
    if(cp_owned_state_enabled && !functional_camera_enabled && id==NATIVE_CP_STATE_PUBLICATION_SID) {
        __atomic_store_n(&cp_owned_state_used,1,__ATOMIC_RELEASE);
        const struct full_imaging_io io={real_allocate_msg,real_free_msg,real_set_source,
            real_send_msg,real_msg_size,real_get_source,record};
        const struct native_cp_state_publication_guard guard={cp_owned_state_reserve_resources,
            full_vef_resources_unlock,cp_owned_state_predecessors_ready};
        const struct native_cp_state_publication_providers providers={NULL,cp_owned_start_provider,cp_owned_full_provider};
        int result;
        if(native_cp_state_publication_dispatch(id,message,&io,&guard,&providers,1,&result))return result;
    }
    if(cp_notification_control_enabled && id==NATIVE_CP_NOTIFICATION_SID) {
        __atomic_store_n(&cp_notification_control_used,1,__ATOMIC_RELEASE);
        const struct full_imaging_io io={real_allocate_msg,real_free_msg,real_set_source,
            real_send_msg,real_msg_size,real_get_source,record};
        const struct native_cp_notification_guard guard={cp_notification_reserve_resources,
            full_vef_resources_unlock,cp_notification_predecessors_ready};
        int result;
        if(native_cp_notification_dispatch(id,message,&io,&guard,1,&result))return result;
        if(cp_parameter_config_receive(id,message,&result))return result;
    }
    if(functional_camera_enabled && id==FUNCTIONAL_STILL_FORMAT_SID && message && real_msg_size) {
        const unsigned char *wire=message;unsigned int bytes=real_msg_size(message);
        if(bytes>=4 && wire[0]==5 && wire[2]==0x2d && wire[3]==0x40) {
            if(bytes!=24)return -ENOTSUP;
            struct native_cp_capture_format_diagnostic_snapshot prior={0};
            native_cp_capture_format_diagnostic_snapshot(&prior);
            if(prior.requests) {
                if(functional_camera_setup_error)return functional_camera_setup_error;
                const struct full_imaging_io io={real_allocate_msg,native_still_format_real_free,real_set_source,
                    native_still_format_send,real_msg_size,real_get_source,record};
                const struct native_cp_state_publication_guard guard={functional_still_format_reserve_resources,
                    full_vef_resources_unlock,functional_still_format_predecessors_ready};
                __atomic_store_n(&functional_still_format_used,1,__ATOMIC_RELEASE);
                int result;
                if(functional_still_format_dispatch(id,message,&io,&guard,1,&result)) {
                    native_still_format_report_fault();return result;
                }
                return -ENOTSUP;
            }
        }
    }
    if(cp_capture_format_enabled && id==NATIVE_CP_CAPTURE_FORMAT_SID) {
        __atomic_store_n(&cp_capture_format_used,1,__ATOMIC_RELEASE);
        const struct full_imaging_io io={real_allocate_msg,real_free_msg,real_set_source,
            real_send_msg,real_msg_size,real_get_source,record};
        const struct native_cp_capture_format_diagnostic_guard guard={cp_capture_format_reserve_resources,
            full_vef_resources_unlock,cp_capture_format_predecessors_ready};
        int result;
        if(native_cp_capture_format_diagnostic_dispatch(id,message,&io,&guard,1,&result))return result;
    }
    if(functional_camera_enabled && id==NATIVE_CP_MOVIE_FORMAT_SID && message && real_msg_size) {
        const unsigned char *wire=message;unsigned int bytes=real_msg_size(message);
        if(bytes>=4 && wire[0]==5 && wire[2]==0 && wire[3]==0x40) {
            struct native_functional_camera_parameter_snapshot bank={0};
            struct native_functional_camera_crank_snapshot crank={0};
            native_functional_camera_parameter_snapshot(&bank);
            native_functional_camera_crank_snapshot(&crank);
            if(bank.model_called || crank.model_called || __atomic_load_n(&functional_cp_movie_format_used,__ATOMIC_ACQUIRE)) {
                if(bytes!=20)return -EMSGSIZE;
                if(!real_get_source || real_get_source(message)!=FUNCTIONAL_CAMERA_CONTROL_AP)return -EPERM;
                if(functional_camera_setup_error)return functional_camera_setup_error;
                int init_rc=fcam_bridge_init(record);if(init_rc)return init_rc;
                const struct full_imaging_io io={native_movie_format_allocate,real_free_msg,real_set_source,
                    native_movie_format_send,real_msg_size,real_get_source,record};
                const struct native_cp_state_publication_guard guard={functional_cp_movie_format_reserve_resources,
                    full_vef_resources_unlock,functional_cp_movie_format_predecessors_ready};
                const struct native_functional_camera_movie_format_context context={bank.model_instance,
                    bank.bank_generation,crank.crank_generation};
                __atomic_store_n(&functional_cp_movie_format_used,1,__ATOMIC_RELEASE);
                int result;
                if(native_functional_camera_movie_format_dispatch(id,message,&io,&guard,&context,1,&result)) {
                    if(functional_cp_movie_format_ticket_pid!=(unsigned int)getpid())return result;
                    struct native_functional_camera_movie_format_snapshot movie={0};
                    pthread_mutex_lock(functional_cp_movie_format_ticket_mutex);
                    native_functional_camera_movie_format_snapshot(&movie);
                    if(movie.owned && movie.transaction && movie.retained_request==message) {
                        if(functional_cp_movie_format_ticket.transaction!=movie.transaction) {
                            functional_cp_movie_format_ticket.request=0;functional_cp_movie_format_ticket.reply=0;
                        }
                        functional_cp_movie_format_ticket.transaction=movie.transaction;
                        functional_cp_movie_format_ticket.request=message;
                        functional_cp_movie_format_ticket.request_destination=id;
                    }
                    pthread_mutex_unlock(functional_cp_movie_format_ticket_mutex);
                    return result;
                }
                return -ENOTSUP;
            }
        }
    }
    if(cp_movie_format_enabled && id==NATIVE_CP_MOVIE_FORMAT_SID) {
        __atomic_store_n(&cp_movie_format_used,1,__ATOMIC_RELEASE);
        const struct full_imaging_io io={real_allocate_msg,real_free_msg,real_set_source,
            real_send_msg,real_msg_size,real_get_source,record};
        const struct native_cp_movie_format_diagnostic_guard guard={cp_movie_format_reserve_resources,
            full_vef_resources_unlock,cp_movie_format_predecessors_ready};
        int result;
        if(native_cp_movie_format_diagnostic_dispatch(id,message,&io,&guard,1,&result))return result;
    }
    if(functional_camera_enabled && id==NATIVE_CP_EE_CONTROLS_SID && message && real_msg_size) {
        const unsigned char *wire=message;unsigned int bytes=real_msg_size(message);
        if(bytes>=4 && wire[0]==5 && wire[2]==0x9d && wire[3]==0x40) {
            struct native_functional_camera_parameter_snapshot bank={0};
            native_functional_camera_parameter_snapshot(&bank);
            if(bank.model_called) {
                if(bytes!=12)return -EMSGSIZE;
                if(!real_get_source || real_get_source(message)!=FUNCTIONAL_CAMERA_CONTROL_AP)return -EPERM;
                if(functional_camera_setup_error)return functional_camera_setup_error;
                int init_rc=fcam_bridge_init(record);if(init_rc)return init_rc;
                const struct full_imaging_io io={native_crank_allocate,real_free_msg,real_set_source,
                    native_crank_send,real_msg_size,real_get_source,record};
                const struct native_cp_state_publication_guard guard={functional_cp_crank_control_reserve_resources,
                    full_vef_resources_unlock,functional_cp_crank_control_predecessors_ready};
                __atomic_store_n(&functional_cp_crank_control_used,1,__ATOMIC_RELEASE);
                int result;
                if(native_functional_camera_crank_dispatch(id,message,&io,&guard,1,&result)) {
                    if(functional_cp_crank_control_ticket_pid!=(unsigned int)getpid())return result;
                    struct native_functional_camera_crank_snapshot crank={0};
                    pthread_mutex_lock(functional_cp_crank_control_ticket_mutex);
                    native_functional_camera_crank_snapshot(&crank);
                    if(crank.owned && crank.transaction && crank.retained_request==message) {
                        if(functional_cp_crank_control_ticket.transaction!=crank.transaction) {
                            functional_cp_crank_control_ticket.request=0;functional_cp_crank_control_ticket.reply=0;
                        }
                        functional_cp_crank_control_ticket.transaction=crank.transaction;
                        functional_cp_crank_control_ticket.request=message;
                        functional_cp_crank_control_ticket.request_destination=id;
                    }
                    pthread_mutex_unlock(functional_cp_crank_control_ticket_mutex);
                    return result;
                }
                return -ENOTSUP;
            }
        }
    }
    if(functional_camera_enabled && id==NATIVE_CP_EE_CONTROLS_SID && message && real_msg_size) {
        const unsigned char *wire=message;unsigned int bytes=real_msg_size(message);
        if(bytes>=4 && wire[0]==5 && wire[2]==0x72 && wire[3]==0x40) {
            if(functional_cp_ou_crank_control_ticket_pid!=(unsigned int)getpid())return -ESTALE;
            struct native_functional_camera_parameter_snapshot bank={0};
            struct native_functional_camera_crank_snapshot crank={0};
            struct native_functional_camera_movie_format_snapshot movie={0};
            native_functional_camera_parameter_snapshot(&bank);native_functional_camera_crank_snapshot(&crank);
            native_functional_camera_movie_format_snapshot(&movie);
            if(bank.model_called || crank.model_called || movie.model_called ||
               __atomic_load_n(&functional_cp_parameter_bank_used,__ATOMIC_ACQUIRE) ||
               __atomic_load_n(&functional_cp_crank_control_used,__ATOMIC_ACQUIRE) ||
               __atomic_load_n(&functional_cp_movie_format_used,__ATOMIC_ACQUIRE) ||
               __atomic_load_n(&functional_cp_ou_crank_control_used,__ATOMIC_ACQUIRE)) {
                if(bytes!=12)return -EMSGSIZE;
                if(!real_get_source || real_get_source(message)!=FUNCTIONAL_CAMERA_CONTROL_AP)return -EPERM;
                if(functional_camera_setup_error)return functional_camera_setup_error;
                const struct native_functional_camera_ou_crank_context context={bank.model_instance,
                    bank.bank_generation,crank.crank_generation,movie.movie_generation};
                int init_rc=fcam_bridge_init(record);if(init_rc)return init_rc;
                const struct full_imaging_io io={real_allocate_msg,native_ou_crank_real_free,real_set_source,
                    real_send_msg,real_msg_size,real_get_source,record};
                const struct native_cp_state_publication_guard guard={functional_cp_ou_crank_control_reserve_resources,
                    full_vef_resources_unlock,functional_cp_ou_crank_control_predecessors_ready};
                __atomic_store_n(&functional_cp_ou_crank_control_used,1,__ATOMIC_RELEASE);
                int result;
                if(native_functional_camera_ou_crank_dispatch(id,message,&io,&guard,&context,1,&result)) {
                    if(functional_cp_ou_crank_control_ticket_pid!=(unsigned int)getpid())return result;
                    struct native_functional_camera_ou_crank_snapshot ou={0};
                    int saved_errno=*__errno_location();
                    if(pthread_mutex_lock(functional_cp_ou_crank_control_ticket_mutex))return result;
                    native_functional_camera_ou_crank_snapshot(&ou);
                    if(ou.owner_pid==getpid() && ou.verified && ou.owned && ou.transaction && ou.retained_request==message) {
                        functional_cp_ou_crank_control_ticket.request=message;
                        functional_cp_ou_crank_control_ticket.destination=id;
                        functional_cp_ou_crank_control_ticket.transaction=ou.transaction;
                    }
                    pthread_mutex_unlock(functional_cp_ou_crank_control_ticket_mutex);
                    *__errno_location()=saved_errno;return result;
                }
                return -ENOTSUP;
            }
        }
    }
    if(cp_ee_controls_enabled && id==NATIVE_CP_EE_CONTROLS_SID) {
        __atomic_store_n(&cp_ee_controls_used,1,__ATOMIC_RELEASE);
        const struct full_imaging_io io={real_allocate_msg,real_free_msg,real_set_source,
            real_send_msg,real_msg_size,real_get_source,record};
        const unsigned char *wire=message;
        unsigned int command=message && real_msg_size && real_msg_size(message)>=4?
            wire[2]|(unsigned int)wire[3]<<8:0;
        const struct native_cp_ee_controls_diagnostic_guard guard={cp_ee_controls_reserve_resources,
            full_vef_resources_unlock,cp_movie_format_enabled && (command==0x4072 || command==0x3012)?
                cp_ee_controls_after_movie_predecessors_ready:cp_ee_controls_predecessors_ready};
        int result;
        if(native_cp_ee_controls_diagnostic_dispatch(id,message,&io,&guard,1,&result))return result;
    }
    if(functional_camera_enabled && id==FUNCTIONAL_STARTUP_CONTROL_SID && message && real_msg_size) {
        const unsigned char *wire=message;unsigned int bytes=real_msg_size(message);
        unsigned int command=bytes>=4?wire[2]|(unsigned int)wire[3]<<8:0;
        if(bytes>=4 && wire[0]==5 && (command==0x4014 || command==0x4057)) {
            if(bytes!=(command==0x4014?24u:12u))return -ENOTSUP;
            struct native_cp_startup_controls_diagnostic_snapshot prior={0};
            native_cp_startup_controls_diagnostic_snapshot(&prior);
            unsigned int attempted=0;
            for(unsigned int i=0;i<CP_STARTUP_CONTROLS_COMMANDS;i++)
                if(prior.leases[i].opcode==command)attempted=prior.leases[i].requests;
            if(attempted) {
                if(functional_camera_setup_error)return functional_camera_setup_error;
                const struct full_imaging_io io={real_allocate_msg,native_startup_control_real_free,real_set_source,
                    native_startup_control_send,real_msg_size,real_get_source,record};
                const struct native_cp_state_publication_guard guard={functional_startup_control_reserve_resources,
                    full_vef_resources_unlock,functional_startup_control_predecessors_ready};
                __atomic_store_n(&functional_startup_control_used,1,__ATOMIC_RELEASE);
                int result;
                if(functional_startup_control_dispatch(id,message,&io,&guard,1,&result)) {
                    native_startup_control_report_fault();return result;
                }
                return -ENOTSUP;
            }
        }
    }
    if(cp_startup_controls_enabled && id==NATIVE_CP_STARTUP_CONTROLS_SID) {
        __atomic_store_n(&cp_startup_controls_used,1,__ATOMIC_RELEASE);
        const struct full_imaging_io io={real_allocate_msg,real_free_msg,real_set_source,
            real_send_msg,real_msg_size,real_get_source,record};
        const struct native_cp_startup_controls_diagnostic_guard guard={cp_startup_controls_reserve_resources,
            full_vef_resources_unlock,cp_startup_controls_predecessors_ready};
        int result;
        if(native_cp_startup_controls_diagnostic_dispatch(id,message,&io,&guard,1,&result))return result;
    }
    if((id==FULL_HDMI_CP || id==FULL_PINMEM_CP) && same_name(getenv("MENU_PINMEM_PEER_CONNECT"),FULL_PINMEM_PEER_CONNECTIONS_PROFILE)) {
        static unsigned int pin_input_audit_sequence;
        unsigned int sequence=__atomic_add_fetch(&pin_input_audit_sequence,1,__ATOMIC_RELAXED);
        const char *audit_tag=id==FULL_HDMI_CP?"FULL_HDMI_INPUT_AUDIT ":"FULL_PINMEM_INPUT_AUDIT ";
        const char *bytes_tag=id==FULL_HDMI_CP?"FULL_HDMI_INPUT_AUDIT_BYTES ":"FULL_PINMEM_INPUT_AUDIT_BYTES ";
        unsigned int size_known=message && real_msg_size,source_known=message && real_get_source;
        unsigned int bytes=size_known?real_msg_size(message):0,source=source_known?real_get_source(message):0;
        unsigned int bytes_complete=size_known && bytes<=4096,complete=bytes_complete && source_known;
        char text[300];snprintf(text,sizeof text,
            "pid=%d tid=%ld sequence=%u destination=%#x bytes=%u source=%#x size_known=%u source_known=%u bytes_complete=%u complete=%u state_verified=0 capture_verified=0",
            getpid(),syscall(178),sequence,id,bytes,source,size_known,source_known,bytes_complete,complete);
        record(audit_tag,text);
        if(bytes_complete)for(unsigned int offset=0;offset<bytes;offset+=128) {
            unsigned int count=bytes-offset;if(count>128)count=128;
            char raw[257],line[380];const unsigned char *p=message;
            for(unsigned int i=0;i<count;i++)snprintf(raw+2*i,3,"%02x",p[offset+i]);
            raw[2*count]=0;snprintf(line,sizeof line,"pid=%d tid=%ld sequence=%u offset=%u bytes=%u raw=%s",
                getpid(),syscall(178),sequence,offset,count,raw);
            record(bytes_tag,line);
        }
    }
    /* History sees every PinMem input, not only this owner's Connect key. */
    if(id==FULL_PINMEM_CP && pinmem_hdmi_video_connection_enabled) {
        int saved_errno=*__errno_location();
        full_pinmem_hdmi_video_connection_observe_input(id,message,message && real_msg_size?real_msg_size(message):0);
        *__errno_location()=saved_errno;
    }
    /* Owned endpoints reserve this gate once; unrelated messages keep the legacy gate. */
    if((id==FULL_VEF_CP && (vef_pinmem_input_connection_enabled || vef_pinmem_control_connection_enabled)) ||
            (id==FULL_PINMEM_CP && pinmem_peer_connections_enabled) ||
            (id==FULL_ADF_CP && adf_hdmi_audio_connection_enabled)) {
        const struct full_imaging_io io={real_allocate_msg,real_free_msg,real_set_source,
            real_send_msg,real_msg_size,real_get_source,record};
        int result;
        if(id==FULL_VEF_CP) {
            if(vef_pinmem_control_connection_enabled) {
                __atomic_store_n(&vef_pinmem_control_connection_used,1,__ATOMIC_RELEASE);
                const struct full_adf_proc_guard guard={vef_pinmem_control_connection_reserve_resources,full_vef_resources_unlock};
                if(full_vef_pinmem_control_connection_dispatch(id,message,&io,&guard,1,&result))return result;
            }
            if(vef_pinmem_input_connection_enabled) {
                __atomic_store_n(&vef_pinmem_input_connection_used,1,__ATOMIC_RELEASE);
                const struct full_adf_proc_guard guard={vef_pinmem_input_connection_reserve_resources,full_vef_resources_unlock};
                if(full_vef_pinmem_input_connection_dispatch(id,message,&io,&guard,1,&result))return result;
            }
        }else if(id==FULL_PINMEM_CP) {
            if(pinmem_hdmi_video_connection_enabled) {
                __atomic_store_n(&pinmem_hdmi_video_connection_used,1,__ATOMIC_RELEASE);
                const struct full_adf_proc_guard guard={pinmem_hdmi_video_connection_reserve_resources,full_vef_resources_unlock};
                if(full_pinmem_hdmi_video_connection_dispatch(id,message,&io,&guard,1,&result))return result;
            }
            if(pinmem_osd_connection_enabled) {
                __atomic_store_n(&pinmem_osd_connection_used,1,__ATOMIC_RELEASE);
                const struct full_adf_proc_guard guard={pinmem_osd_connection_reserve_resources,full_vef_resources_unlock};
                if(full_pinmem_osd_connection_native_dispatch(id,message,&io,&guard,1,&result))return result;
            }
            __atomic_store_n(&pinmem_peer_connections_used,1,__ATOMIC_RELEASE);
            const struct full_adf_proc_guard scalar={pinmem_scalar_connection_reserve_resources,full_vef_resources_unlock};
            const struct full_adf_proc_guard adf={pinmem_adf_connection_reserve_resources,full_vef_resources_unlock};
            const struct full_adf_proc_guard drawinfo={pinmem_drawinfo_connection_reserve_resources,full_vef_resources_unlock};
            if(full_scalar_connection_native_dispatch(id,message,&io,&scalar,1,&result) ||
               full_adf_connection_native_dispatch(id,message,&io,&adf,1,&result) ||
               full_pinmem_drawinfo_connection_native_dispatch(id,message,&io,&drawinfo,1,&result))return result;
        }else {
            __atomic_store_n(&adf_hdmi_audio_connection_used,1,__ATOMIC_RELEASE);
            const struct full_adf_proc_guard guard={adf_hdmi_audio_connection_reserve_resources,full_vef_resources_unlock};
            if(full_adf_hdmi_audio_connection_dispatch(id,message,&io,&guard,1,&result))return result;
        }
    }
    /* Preserve original caller PCs and unlock on every fast/error return. */
    int resource_token __attribute__((cleanup(full_vef_resource_send_leave)))=
        full_vef_resource_send_enter(id,vef_path_enabled);
    if(resource_token<0)return resource_token;
    if(id==0x9088076bU && message && real_msg_size && getenv("MENU_LIVE_KEY_FILE")) {
        static unsigned int captured;
        unsigned int ticket=__atomic_fetch_add(&captured,1,__ATOMIC_RELAXED),n=real_msg_size(message);
        if(ticket<3 && n<=4096) {
            const unsigned char *p=message;
            for(unsigned int offset=0;offset<n;offset+=128) {
                unsigned int count=n-offset;if(count>128)count=128;
                char raw[257],line[440];
                for(unsigned int j=0;j<count;j++)snprintf(raw+2*j,3,"%02x",p[offset+j]);
                snprintf(line,sizeof line,"capture=%u tid=%ld message=%p bytes=%u offset=%u raw=%s",
                         ticket,syscall(178),message,n,offset,raw);
                record("GUI_PROPERTY_BYTES ",line);
            }
        }
    }
    trace_media_mount_completion("FULL_MEDIA_MOUNT_ASYNC_SEND ",id,message);
    if (!real_send_msg) __builtin_trap();
    if(functional_camera_enabled && id==FULL_BB_TIMECODE_CONTROL_CP && message && real_msg_size) {
        unsigned int bytes=real_msg_size(message);const unsigned char *wire=message;
        unsigned int command=bytes>=4?wire[2]|(unsigned int)wire[3]<<8:0;
        if(bytes>=4 && wire[0]==0x0d && wire[1]==0x20 &&
           ((command>=0x0400 && command<=0x0402) || command==0x0409 || command==0x040a)) {
            int saved_errno=*__errno_location();int preset=command==0x0409 || command==0x040a;
            void *original_caller=__builtin_return_address(0);
            int bound=preset?native_bb_timecode_preset_input_audit(id,message,original_caller):
                native_bb_timecode_input_audit(id,message,original_caller);
            *__errno_location()=saved_errno;
            if(bound) {
                record(preset?"FUNCTIONAL_BB_TIMECODE_PRESET_INTEGRATION_REFUSED ":"FUNCTIONAL_BB_TIMECODE_INTEGRATION_REFUSED ",
                    "original-input-or-caller-unbound=1 caller_owned=1 capture_verified=0");
                return bound;
            }
            __atomic_store_n(&functional_bb_timecode_control_used,1,__ATOMIC_RELEASE);
            const struct full_imaging_io io={real_allocate_msg,real_free_msg,real_set_source,
                real_send_msg,real_msg_size,real_get_source,record};
            const struct full_bb_timecode_guard guard={functional_bb_timecode_reserve_resources,
                full_vef_resources_unlock,functional_bb_timecode_predecessors_ready};
            int result=-ENOTSUP;
            unsigned int prior_command=functional_bb_timecode_dispatch_command;
            unsigned int prior_episode_guard=functional_bb_timecode_episode_guard_passed;
            functional_bb_timecode_dispatch_command=command;
            functional_bb_timecode_episode_guard_passed=0;
            int handled=full_bb_timecode_control_dispatch(id,message,&io,&guard,1,&result);
            functional_bb_timecode_episode_guard_passed=prior_episode_guard;
            functional_bb_timecode_dispatch_command=prior_command;
            if(handled)return result;
            return -ENOTSUP;
        }
    }
    if(id==0x92840747u && full_bb_set_mode_enabled && message) {
        const struct full_imaging_io bb_io={real_allocate_msg,real_free_msg,real_set_source,
            real_send_msg,real_msg_size,real_get_source,record};
        int observed=full_bb_set_mode_observe_input(id,message,&bb_io);
        if(observed)return observed;
        if(real_msg_size && real_msg_size(message)==10 &&
           ((const unsigned char *)message)[2]==0x10 && ((const unsigned char *)message)[3]==0x01) {
            __atomic_store_n(&bb_set_mode_used,1,__ATOMIC_RELEASE);
            const struct full_adf_proc_guard bb_guard={bb_set_mode_reserve_resources,full_vef_resources_unlock};
            int bb_result;
            if(full_bb_set_mode_dispatch(id,message,&bb_io,&bb_guard,1,&bb_result))return bb_result;
        }
    }
    if (id == 0x8102021fU && getenv("MENU_DMM_UNIT_CONFIG") && message && real_msg_size) {
        unsigned int bytes = real_msg_size(message);
        if (bytes <= 64) {
            const unsigned char *in = message; char raw[129], text[280];
            for (unsigned int i = 0; i < bytes; ++i) snprintf(raw + i * 2, 3, "%02x", in[i]);
            raw[bytes * 2] = 0;
            snprintf(text, sizeof text, "tid=%ld destination=%#x source=%#x bytes=%u raw=%s",
                     syscall(178), id, real_get_source ? real_get_source(message) : 0, bytes, raw);
            record("FULL_DMM_UNIT_POST_BOOT_REQUEST ", text);
        }
    }
    if (id == 0x90030001U && getenv("MENU_DMM_UNIT_CONFIG") && message && real_msg_size) {
        unsigned int bytes = real_msg_size(message);
        if (bytes >= 4 && bytes <= 64) {
            const unsigned char *in = message; char raw[129], text[280];
            for (unsigned int i = 0; i < bytes; ++i) snprintf(raw + i * 2, 3, "%02x", in[i]);
            raw[bytes * 2] = 0;
            snprintf(text, sizeof text, "tid=%ld destination=%#x source=%#x bytes=%u raw=%s",
                     syscall(178), id, real_get_source ? real_get_source(message) : 0, bytes, raw);
            record("FULL_DMM_UNIT_POST_BOOT_CP_REQUEST ", text);
        }
    }
    if ((id==NATIVE_CP_BACKGROUND_SID || id==NATIVE_CP_CAPTURE_SID ||
         (id==NATIVE_CP_FACE_SID && functional_camera_enabled)) && getenv("MENU_CP_BACKGROUND") &&
        same_name(getenv("MENU_CP_BACKGROUND"),"virtual-mode3-cold-v1")) {
        const struct full_imaging_io io={real_allocate_msg,real_free_msg,real_set_source,
            real_send_msg,real_msg_size,real_get_source,record};
        int result;
        if (native_functional_face_send(id,message,__builtin_return_address(0),&result)) return result;
        if (native_cp_background_dispatch(id,message,&io,1,&result)) return result;
    }
    if (id == NATIVE_DMM_UNIT_SID && getenv("MENU_DMM_UNIT_CONFIG")) {
        __atomic_store_n(&dmm_unit_used, 1, __ATOMIC_RELEASE);
        const struct full_imaging_io io = {
            real_allocate_msg, real_free_msg, real_set_source, real_send_msg,
            real_msg_size, real_get_source, record
        };
        int result;
        if (native_dmm_unit_dispatch(id, message, &io, 1, &result)) return result;
    }
    if ((id == NATIVE_CP_PERIODIC_START || id == NATIVE_CP_PERIODIC_STOP) &&
        same_name(getenv("MENU_CP_PERIODIC_SERVICE"), "virtual-config-v1")) {
        const struct full_imaging_io io = {
            real_allocate_msg, real_free_msg, real_set_source, real_send_msg,
            real_msg_size, real_get_source, record
        };
        int result;
        if (native_cp_periodic_dispatch(id, message, &io, 1, &result)) return result;
    }
    if (id == NATIVE_DIG_LEVEL_SID && getenv("MENU_DIG_LEVEL") &&
        !strcmp(getenv("MENU_DIG_LEVEL"), "virtual")) {
        __atomic_store_n(&dig_level_used, 1, __ATOMIC_RELEASE);
        const struct full_imaging_io io = {
            real_allocate_msg, real_free_msg, real_set_source, real_send_msg,
            real_msg_size, real_get_source, record
        };
        int result;
        if (native_dig_level_dispatch(id, message, &io, 1, &result)) return result;
    }
    if (id == 0x912f0335U && getenv("MENU_AUDIO_BOOT_CONFIG") && message && real_msg_size) {
        unsigned int size = real_msg_size(message);
        if (size <= 64) {
            const unsigned char *in = message; char raw[129], text[256];
            for (unsigned int i = 0; i < size; ++i) snprintf(raw + i * 2, 3, "%02x", in[i]);
            raw[size * 2] = 0;
            snprintf(text, sizeof text, "tid=%ld destination=%#x source=%#x bytes=%u raw=%s",
                     syscall(178), id, real_get_source ? real_get_source(message) : 0, size, raw);
            record("DIG_LEVEL_BOOT_REQUEST ", text);
        }
    }
    /* Observe the original destination before choosing a model; native and dump routes can differ. */
    int pin_enabled = getenv("MENU_PIN_REGISTRY") != 0;
    unsigned int pin_bytes = pin_enabled && message && real_msg_size ? real_msg_size(message) : 0;
    if (message && pin_enabled &&
        (pin_bytes == 48 || pin_bytes == 64) && ((const unsigned int *)message)[1] == 0xa0a0a0a0U) {
        const unsigned char *bytes = message;
        const char digits[] = "0123456789abcdef";
        char raw[129], text[256];
        for (unsigned int i = 0; i < pin_bytes; ++i) {
            raw[i * 2] = digits[bytes[i] >> 4];
            raw[i * 2 + 1] = digits[bytes[i] & 15];
        }
        raw[pin_bytes * 2] = 0;
        snprintf(text, sizeof text, "tid=%ld destination=%#x source=%#x bytes=%u raw=%s",
                 syscall(178), id, real_get_source ? real_get_source(message) : 0, pin_bytes, raw);
        record(pin_bytes == 48 ? "PIN_QUERY " : "PIN_CONTROL_REQUEST ", text);
    }
    if (id == NATIVE_INFRABB_CP && infrabb_vef_control_connection_enabled) {
        __atomic_store_n(&infrabb_vef_control_connection_used,1,__ATOMIC_RELEASE);
        const struct full_imaging_io io={real_allocate_msg,real_free_msg,real_set_source,
            real_send_msg,real_msg_size,real_get_source,record};
        const struct full_adf_proc_guard guard={infrabb_vef_control_connection_reserve_resources,full_vef_resources_unlock};
        int result;
        if(full_infrabb_vef_control_connection_dispatch(id,message,&io,&guard,1,&result))return result;
    }
    if (id == NATIVE_INFRABB_CP && infrabb_vef_connection_enabled) {
        __atomic_store_n(&infrabb_vef_connection_used,1,__ATOMIC_RELEASE);
        const struct full_imaging_io io={real_allocate_msg,real_free_msg,real_set_source,
            real_send_msg,real_msg_size,real_get_source,record};
        const struct full_adf_proc_guard guard={infrabb_vef_connection_reserve_resources,full_vef_resources_unlock};
        int result;
        if(full_infrabb_vef_connection_dispatch(id,message,&io,&guard,1,&result))return result;
    }
    if (id == NATIVE_INFRAIMAGING_CP && imaging_adf_connection_enabled) {
        __atomic_store_n(&imaging_adf_connection_used,1,__ATOMIC_RELEASE);
        const struct full_imaging_io io={real_allocate_msg,real_free_msg,real_set_source,
            real_send_msg,real_msg_size,real_get_source,record};
        const struct full_adf_proc_guard guard={imaging_adf_connection_reserve_resources,full_vef_resources_unlock};
        int result;
        if(full_imaging_adf_connection_dispatch(id,message,&io,&guard,1,&result))return result;
    }
    if (id == NATIVE_INFRAIMAGING_CP && imaging_control_connection_enabled) {
        __atomic_store_n(&imaging_control_connection_used,1,__ATOMIC_RELEASE);
        const struct full_imaging_io io={real_allocate_msg,real_free_msg,real_set_source,
            real_send_msg,real_msg_size,real_get_source,record};
        const struct full_adf_proc_guard guard={imaging_control_connection_reserve_resources,full_vef_resources_unlock};
        int result;
        if(full_imaging_control_connection_dispatch(id,message,&io,&guard,1,&result))return result;
    }
    if (id == NATIVE_INFRAIMAGING_CP && imaging_pin_connection_enabled) {
        if(pin_control_open_guest(1)!=1)return -1021;
        __atomic_store_n(&imaging_pin_connection_used,1,__ATOMIC_RELEASE);
        const struct full_imaging_io io={real_allocate_msg,real_free_msg,real_set_source,
            real_send_msg,real_msg_size,real_get_source,record};
        const struct full_adf_proc_guard guard={imaging_pin_connection_reserve_resources,full_vef_resources_unlock};
        int result;
        if(full_imaging_pin_connection_dispatch(id,message,&io,&guard,1,&result))return result;
    }
    if ((id == FULL_VEF_CP || id == FULL_PINMEM_CP) && getenv("MENU_PIN_CONNECTION")) {
        if (pin_control_open_guest(1) != 1) {
            record("FULL_PIN_CONNECT_FAULT ", "guest-control-backing-binding-failed");
            return -1021;
        }
        if (!__atomic_exchange_n(&pin_connection_used, 1, __ATOMIC_ACQ_REL))
            record("FULL_PIN_CONNECT_BACKING ", "physical=0x500000000 bytes=8192 owner=virtual-cold pixels_consumed=0");
        const struct full_imaging_io io = {
            real_allocate_msg, real_free_msg, real_set_source, real_send_msg,
            real_msg_size, real_get_source, record
        };
        int result;
        if (full_pin_connection_dispatch(id, message, &io, 2, &result)) return result;
    }
    /* The shared model handles raw 0165 explicitly; all other raw commands still fall through. */
    if (id == FULL_VDF_INPUT && getenv("MENU_PANEL_REVERSE") &&
        !strcmp(getenv("MENU_PANEL_REVERSE"), "virtual")) {
        __atomic_store_n(&vdf_config_used, 1, __ATOMIC_RELEASE);
        const struct full_imaging_io io = {
            real_allocate_msg, real_free_msg, real_set_source, real_send_msg,
            real_msg_size, real_get_source, record
        };
        int result;
        if (full_vdf_reverse_dispatch(id, message, &io, 1, &result)) return result;
    }
    if ((id == FULL_VDF_CP || id == FULL_VDF_INPUT) && getenv("MENU_VDF_CONFIG")) {
        __atomic_store_n(&vdf_config_used, 1, __ATOMIC_RELEASE);
        const struct full_imaging_io io = {
            real_allocate_msg, real_free_msg, real_set_source, real_send_msg,
            real_msg_size, real_get_source, record
        };
        int result;
        if (headless_osd_enabled && full_vdf_panel_out_dispatch(id, message, &io,
            headless_panel_outputs_readback, 1, &result)) return result;
        if (full_vdf_dispatch(id, message, &io, 1, &result)) return result;
    }
    if (id == FULL_VEF_PATH_INPUT && vef_path_enabled) {
        unsigned int bytes=message && real_msg_size?real_msg_size(message):0;
        if(bytes>=4 && ((const unsigned short *)message)[0]==0x200d &&
           ((const unsigned short *)message)[1]==0x149) {
            unsigned int sampled=bytes<40?bytes:40;
            char raw[81],text[320];
            for(unsigned int i=0;i<sampled;i++)snprintf(raw+2*i,3,"%02x",((const unsigned char *)message)[i]);
            snprintf(text,sizeof text,"tid=%ld source=%#x bytes=%u sampled=%u raw=%s",
                syscall(178),real_get_source?real_get_source(message):0,bytes,sampled,raw);
            record("FULL_VEF_PATH_INPUT ",text);
        }
        __atomic_store_n(&vef_path_used,1,__ATOMIC_RELEASE);
        const struct full_imaging_io io={real_allocate_msg,real_free_msg,real_set_source,
            real_send_msg,real_msg_size,real_get_source,record};
        const struct full_vef_path_guard guard={vef_path_reserve_resources,full_vef_resources_unlock};
        int result;
        if(full_vef_path_dispatch(id,message,&io,&guard,1,&result))return result;
    }
    if (id == FULL_ADF_PROC_INPUT && adf_proc_enabled) {
        __atomic_store_n(&adf_proc_used,1,__ATOMIC_RELEASE);
        const struct full_imaging_io io={real_allocate_msg,real_free_msg,real_set_source,
            real_send_msg,real_msg_size,real_get_source,record};
        const struct full_adf_proc_guard guard={adf_proc_reserve_resources,full_vef_resources_unlock};
        int result;
        if(full_adf_proc_dispatch(id,message,&io,&guard,1,&result))return result;
    }
    if (id == FULL_ADF_SET_INPUT_INPUT && adf_set_input_enabled) {
        __atomic_store_n(&adf_set_input_used,1,__ATOMIC_RELEASE);
        const struct full_imaging_io io={real_allocate_msg,real_free_msg,real_set_source,
            real_send_msg,real_msg_size,real_get_source,record};
        const struct full_adf_proc_guard guard={adf_set_input_reserve_resources,full_vef_resources_unlock};
        int result;
        if(full_adf_set_input_dispatch(id,message,&io,&guard,1,&result))return result;
    }
    if (id == FULL_ADF_SET_OUTPUT_INPUT && full_adf_set_output_enabled) {
        __atomic_store_n(&adf_set_output_used,1,__ATOMIC_RELEASE);
        if(message && real_msg_size && real_msg_size(message)>=4 && !memcmp(message,"\x0d\x20\x2d\x03",4)) {
            struct full_adf_set_output_snapshot outputSnapshot={0};
            full_adf_set_output_snapshot(&outputSnapshot);
            int idle=outputSnapshot.owner_pid==getpid() && outputSnapshot.known==1 && outputSnapshot.initialized==1 &&
                !outputSnapshot.busy && !outputSnapshot.worker_active && !outputSnapshot.guard_held &&
                !outputSnapshot.faults && !outputSnapshot.requests && !outputSnapshot.live_reply &&
                !outputSnapshot.retained_request && !outputSnapshot.retained_reply && !outputSnapshot.retained_cleanup;
            char text[280];snprintf(text,sizeof text,
                "pid=%d owner_pid=%d accepted=%u initialized=%u busy=%u faults=%u requests=%u retained_request=%u before_dispatch=1 ap_consumed=0 capture_verified=0",
                getpid(),outputSnapshot.owner_pid,(unsigned int)idle,outputSnapshot.initialized,
                outputSnapshot.busy,outputSnapshot.faults,outputSnapshot.requests,(unsigned int)(outputSnapshot.retained_request!=0));
            record("FULL_ADF_SET_OUTPUT_OWNER_SNAPSHOT ",text);
            if(!idle)return -1021;
        }
        const struct full_imaging_io io={real_allocate_msg,real_free_msg,real_set_source,
            real_send_msg,real_msg_size,real_get_source,record};
        const struct full_adf_proc_guard guard={adf_set_output_reserve_resources,full_vef_resources_unlock};
        int result;
        if(full_adf_set_output_dispatch(id,message,&io,&guard,1,&result))return result;
    }
    if (id == FULL_TCIN_INPUT && getenv("MENU_TCIN_DETECT") &&
        !strcmp(getenv("MENU_TCIN_DETECT"), "virtual-inactive-v1")) {
        __atomic_store_n(&tcin_config_used, 1, __ATOMIC_RELEASE);
        const struct full_imaging_io io = {
            real_allocate_msg, real_free_msg, real_set_source, real_send_msg,
            real_msg_size, real_get_source, record
        };
        int result;
        if (full_tcin_dispatch(id, message, &io, 1, &result)) return result;
    }
    if (id == FULL_TOUCH_PANEL_INPUT && getenv("MENU_TOUCH_PANEL") &&
        !strcmp(getenv("MENU_TOUCH_PANEL"), "virtual-config-v1")) {
        __atomic_store_n(&touch_config_used, 1, __ATOMIC_RELEASE);
        const struct full_imaging_io io = {
            real_allocate_msg, real_free_msg, real_set_source, real_send_msg,
            real_msg_size, real_get_source, record
        };
        int result;
        if (full_touch_panel_dispatch(id, message, &io, 1, &result)) return result;
    }
    if (id == FULL_AUDIO_INPUT && getenv("MENU_AUDIO_BOOT_CONFIG")) {
        __atomic_store_n(&audio_config_used, 1, __ATOMIC_RELEASE);
        unsigned int bytes = message && real_msg_size ? real_msg_size(message) : 0;
        if (bytes >= 8 && bytes <= 40) {
            const unsigned char *in = message;
            char raw[81], text[240];
            for (unsigned int i = 0; i < bytes; ++i) snprintf(raw + i * 2, 3, "%02x", in[i]);
            snprintf(text, sizeof text, "tid=%ld destination=%#x source=%#x bytes=%u raw=%s",
                     syscall(178), id, real_get_source ? real_get_source(message) : 0, bytes, raw);
            record("FULL_AUDIO_INPUT ", text);
        }
        const struct full_imaging_io io = {
            real_allocate_msg, real_free_msg, real_set_source, real_send_msg,
            real_msg_size, real_get_source, record
        };
        int result;
        if (full_audio_dispatch_capabilities(id, message, &io, FULL_AUDIO_BOOT,
                                            FULL_AUDIO_CAPS_INPUTLESS, &result)) return result;
    }
    if(functional_camera_enabled && id==FULL_HDMI_CP && message && real_msg_size && real_msg_size(message)>=4) {
        const unsigned char *wire=message;
        if(wire[0]==0 && wire[1]==0x25 && wire[2]==2 && wire[3]==1 &&
           (!pinmem_hdmi_video_connection_enabled || cp302c_no_transition_predecessors_ready()==1)) {
            __atomic_store_n(&hdmi_config_used,1,__ATOMIC_RELEASE);
            const struct full_imaging_io io={real_allocate_msg,real_free_msg,real_set_source,
                real_send_msg,real_msg_size,real_get_source,record};
            int result;
            if(full_hdmi_dispatch(id,message,&io,FULL_HDMI_SIGNAL_MODE_FUNCTIONAL,&result))return result;
            return -ENOTSUP;
        }
    }
    if(id==FULL_HDMI_CP && pinmem_hdmi_video_connection_enabled) {
        /* Preserve the pre-existing photo-request facts, without its old producer. */
        if(message && real_msg_size && real_msg_size(message)>=12) {
            const unsigned short *head=message;char text[160];
            snprintf(text,sizeof text,"tid=%ld frame=%#x command=%#x bytes=%u flags=%#x value=%#x source=%#x",
                syscall(178),head[0],head[1],real_msg_size(message),head[3],
                ((const unsigned int *)message)[2],real_get_source?real_get_source(message):0);
            record("HDMI_PHOTO_REQUEST ",text);
        }
        __atomic_store_n(&hdmi_config_used,1,__ATOMIC_RELEASE);
        const struct full_imaging_io io={real_allocate_msg,real_free_msg,real_set_source,
            real_send_msg,real_msg_size,real_get_source,record};
        int result;
        if(full_hdmi_video_state_dispatch(id,message,&io,FULL_HDMI_VIDEO_STATE_PROFILE,&result)) {
            native_hdmi_video_progress();return result;
        }
    }
    if (id == FULL_HDMI_CP && !pinmem_hdmi_video_connection_enabled && getenv("MENU_HDMI_BOOT_CONFIG")) {
        __atomic_store_n(&hdmi_config_used, 1, __ATOMIC_RELEASE);
        const struct full_imaging_io io = {
            real_allocate_msg, real_free_msg, real_set_source, real_send_msg,
            real_msg_size, real_get_source, record
        };
        int result;
        if (full_hdmi_dispatch(id, message, &io, FULL_HDMI_BOOT, &result)) return result;
    }
    if ((id == FULL_VEF_CP || id == FULL_PINMEM_CP || id == FULL_SCALAR_CP || id == FULL_ADF_CP || id == FULL_HDMI_PIN_CP ||
         id == NATIVE_INFRABB_CP || id == NATIVE_INFRAIMAGING_CP || id == NATIVE_DRAWINFO_CP || id == NATIVE_OSDPIN_CP) && pin_enabled) {
        __atomic_store_n(&pin_registry_used, 1, __ATOMIC_RELEASE);
        const struct full_imaging_io io = {
            real_allocate_msg, real_free_msg, real_set_source, real_send_msg,
            real_msg_size, real_get_source, record
        };
        int result;
        if (full_vef_dispatch(id, message, &io, 1, &result) ||
            full_pinmem_dispatch(id, message, &io, 1, &result) ||
            full_scalar_dispatch(id, message, &io, 1, &result) ||
            full_adf_dispatch(id, message, &io, 1, &result) ||
            full_hdmi_pin_dispatch(id, message, &io, 1, &result) ||
            native_osdpin_dispatch(id, message, &io, 1, &result) ||
            native_drawinfo_dispatch(id, message, &io, 1, &result) ||
            native_infraimaging_dispatch(id, message, &io, 1, &result) ||
            native_infrabb_dispatch(id, message, &io, 1, &result)) return result;
    }
    if (honest_no_receiver(id)) {
        static unsigned int honest_seen;
        if (honest_seen++ < 24) {
            char text[128];
            snprintf(text, sizeof text, "n=%u tid=%ld dest=%#x -> -1021 (nothing registered)",
                     honest_seen, syscall(178), id);
            record("HONEST_ROUTE ", text);
        }
        return -1021;
    }
    if (getenv("MENU_CP_TIME_SERVICE") && id == 0x90280964 && message) {
        const unsigned char *body = message;
        char text[160];
        if (cp_time_unavailable++ < 8) {
            snprintf(text, sizeof text, "n=%u opcode=%u reply_queue=%#x -> -1021 (no Darwin endpoint)",
                     cp_time_unavailable, body[1], *(const unsigned int *)(body + 4));
            record("CP_TIME_SERVICE ", text);
        }
        /* Not forwarding: the request stays owned by the caller, which frees it on this error. */
        return -1021;
    }
    if (getenv("MENU_CP_RELEASE_SERVICE") && id == 0x90040193 && message) {
        int serviced = cp_release_service(id, message);
        if (serviced == 0) return 0;
        if (serviced != -1024) return serviced;   /* unexpected failure: do not forward to a dead SID */
    }
    if (virtual_lens_hud_enabled && !functional_camera_enabled && !cp_owned_state_enabled &&
        id == VIRTUAL_LENS_HUD_CP_SOURCE && message && create_screen_calls >= 1 &&
        real_get_source && real_get_source(message) == VIRTUAL_LENS_HUD_AP_DEST) {
        if (!__atomic_exchange_n(&virtual_lens_hud_boot_published, 1u, __ATOMIC_ACQ_REL))
            virtual_lens_hud_publish_state("boot-90030001");
    }

    /* Force-dispatch from the application's own message loop, i.e. after its UI construction stack has
       unwound: calling the dispatcher from inside create_screen re-entered the manager and aborted. */
    if (create_screen_calls >= 1 && !getenv("MENU_FORCE_IN_FACTORY")) force_screen_set("in_message_loop");
    if (create_screen_calls >= 1 && !getenv("MENU_FORCE_IN_FACTORY")) {
        int right_thread = 1;
        if (getenv("MENU_UI_THREAD_ONLY") && ui_thread_id && (unsigned int)syscall(178) != ui_thread_id)
            right_thread = 0;
        if (right_thread) {
            try_menu_init();
            /* Mode activation from the application's own loop, on its UI thread: scanning here is safe
               (see PHASE-STATUS section 19) and this targets the instance the framework itself built. */
            if (getenv("MENU_ACTIVATE_MODE")) try_activate_mode();
            if ((getenv("MENU_CTOR_CENSUS") || getenv("MENU_ACTIVATE_CAPTURED")) && create_screen_calls >= 1)
                ctor_census_and_activate();
            /* The factory window fires before the manager is captured, so the same submission is also
               attempted from the UI thread once the framework really exists. */
            if (getenv("MENU_OPEN_SET") && captured_manager && create_screen_calls >= 1) try_open_set();
        }
    }
    if (create_screen_calls >= 1) try_build_controller();
    /* Top-level dispatch: the subscription registry is a different destination from the
       BB config queue, so this must sit outside the 0x92840747 branch. */
    if (subscription_enabled && id == 0x811006e9 && message) {
        int handled = subscription_service(id, message);
        if (handled >= 0) return handled;
    }
    if (id == 0x9061003c && message && real_msg_size && real_msg_size(message) >= 40) {
        const unsigned int *words = message;
        unsigned int message_bytes=real_msg_size(message);
        char text[320],raw[81];
        for(unsigned int i=0;i<40;i++)snprintf(raw+2*i,3,"%02x",((const unsigned char *)message)[i]);
        snprintf(text, sizeof text, "tid=%ld op=%#x unit=%#x handle=%#x option=%#x source=%#x bytes=%u sampled=40 raw=%s",
                 syscall(178), words[0] & 65535, words[1], words[2],
                 ((const unsigned short *)message)[11], real_get_source ? real_get_source(message) : 0,message_bytes,raw);
        record("DMM_REQUEST ", text);
        unsigned int dop = words[0] & 65535;
        int face_result;
        if(native_functional_face_send(id,message,__builtin_return_address(0),&face_result))return face_result;
        if (dmm_enabled && ((dop >= 0x20 && dop <= 0x23) || dop == 0x2a))
            return dmm_send(message,(unsigned long)__builtin_return_address(0),(unsigned long)__builtin_frame_address(0));
    }
    if (capid_enabled && (id == 0x9004015e || id == 0x92850750)) return capid_send(id, message);
    if (id == 0x92840747 && message && real_msg_size && real_msg_size(message) >= 8) {
        const unsigned short *head = message;
        char text[160];
        snprintf(text, sizeof text, "tid=%ld frame=%#x property=%#x bytes=%u flags=%#x source=%#x",
                 syscall(178), head[0], head[1], real_msg_size(message), head[3],
                 real_get_source ? real_get_source(message) : 0);
        record("BB_CONFIG_REQUEST ", text);
        if (display_info_enabled && head[0] == 0x200d && head[1] == 0x16a) return display_info_send(message);
        if (display_info_enabled && head[0] == 0x200d && head[1] == 0x14c) return yuv_layout_send(message);
        if (display_info_enabled && head[0] == 0x200d && head[1] == 0x147) return plane_config_send(message);
        if (display_info_enabled && head[0] == 0x200d && (head[1] == 0x161 || head[1] == 0x13d || head[1] == 0x11a)) {
            unsigned int source = real_get_source ? real_get_source(message) : 0;
            if (!source || !real_allocate_msg || !real_set_source || !real_free_msg) return -1021;
            void *reply = 0;
            int result = real_allocate_msg(source, &reply, 12, 1);
            if (result) return result;
            result = head[1] == 0x161 ? prop_161_reply(message, real_msg_size(message), reply)
                     : head[1] == 0x13d ? prop_13d_reply(message, real_msg_size(message), reply)
                                        : prop_11a_reply(message, real_msg_size(message), reply);
            if (!result) { real_set_source(reply, 0x92840747); result = real_send_msg(source, reply); }
            if (result) { real_free_msg(source, reply); return result; }
            record(head[1] == 0x161 ? "PROP_161_SERVICE " : head[1] == 0x13d ? "PROP_13D_SERVICE " : "PROP_11A_SERVICE ",
                   head[1] == 0x161 ? "observed 10-byte 0x161 request accepted; original 0x1161 completion status 0"
                   : head[1] == 0x13d ? "observed 10-byte 0x13d request accepted; original 0x113d completion status 0"
                                      : "observed 14-byte 0x11a request accepted; original 0x111a completion status 0");
            real_free_msg(0x92840747, message);
            return 0;
        }
        if (hdmi_format_enabled && head[0] == 0x200d && head[1] == 0x32f) return hdmi_parameter_send(id, message);
        /* c178: im.elf infra_wrapper_bb:964 send_ignore_response_i forwards the original
         * "ignore response" notice (frame 0x200d, property 0x14e, 28 bytes) to the BB
         * queue; the original BB consumes it with no reply. Consume it here — a
         * refused send is fatal for the original wrapper (bb_ipsx:964 assert). */
        if (head[0] == 0x200d && head[1] == 0x14e) {
            char ignore_text[96];
            snprintf(ignore_text, sizeof ignore_text, "bytes=%u source=%#x consumed_no_reply",
                     real_msg_size(message), real_get_source ? real_get_source(message) : 0);
            record("BB_IGNORE_RESPONSE_CONSUMED ", ignore_text);
            real_free_msg(0x92840747, message);
            return 0;
        }
    }
    if (id == 0x909c015b && message && real_msg_size && real_msg_size(message) >= 12) {
        const unsigned short *head = message;
        char text[160];
        snprintf(text, sizeof text, "tid=%ld frame=%#x code=%#x bytes=%u flags=%#x mode=%u source=%#x",
                 syscall(178), head[0], head[1], real_msg_size(message), head[3],
                 ((const unsigned char *)message)[8], real_get_source ? real_get_source(message) : 0);
        record("PIN_REQUEST ", text);
        if (display_info_enabled && head[0] == 0 && head[1] == 0x101) return pin_disconnect_send(message);
    }
    if (id == 0x909a015a && !pinmem_hdmi_video_connection_enabled && message && real_msg_size && real_msg_size(message) >= 12) {
        const unsigned short *head = message;
        char text[160];
        snprintf(text, sizeof text, "tid=%ld frame=%#x command=%#x bytes=%u flags=%#x value=%#x source=%#x",
                 syscall(178), head[0], head[1], real_msg_size(message), head[3],
                 ((const unsigned int *)message)[2], real_get_source ? real_get_source(message) : 0);
        record("HDMI_PHOTO_REQUEST ", text);
        if (hdmi_photo_enabled && head[0] == 0x2500 && head[1] == 0x102) return hdmi_parameter_send(id, message);
        if (display_info_enabled && head[0] == 0x2500 && head[1] == 0x109) {
            unsigned int source = real_get_source ? real_get_source(message) : 0;
            if (!source || !real_allocate_msg || !real_set_source || !real_free_msg) return -1021;
            void *reply = 0;
            int result = real_allocate_msg(source, &reply, 12, 1);
            if (result) return result;
            result = pin_hdmi_reply(message, real_msg_size(message), reply);
            if (!result) { real_set_source(reply, id); result = real_send_msg(source, reply); }
            if (result) { real_free_msg(source, reply); return result; }
            record("PIN_HDMI_SERVICE ", "observed 0x2500/0x109 request accepted; original 0x8109 completion status 0");
            real_free_msg(id, message);
            return 0;
        }
    }
    if (id == 0x00930101 && message && real_msg_size && real_msg_size(message) >= 16) {
        const unsigned short *head = message;
        const unsigned long long *addresses = message;
        char text[192];
        snprintf(text, sizeof text, "tid=%ld cmd=%#x count=%u reply=%#llx caller=%p",
                 syscall(178), head[0], head[2], addresses[1], __builtin_return_address(0));
        record("SA_ADDRESS_REQUEST ", text);
        if (head[0] == 0xb850 && head[2] <= 8 && real_msg_size(message) >= 16U + 8U * head[2])
            for (unsigned int i = 0; i < head[2]; ++i) {
                snprintf(text, sizeof text, "index=%u address=%#llx", i, addresses[2 + i]);
                record("SA_ADDRESS_INPUT ", text);
            }
        int result = sa_address_enabled && head[0] == 0xb850 ? sa_address_send(message) : real_send_msg(id, message);
        snprintf(text, sizeof text, "tid=%ld result=%d", syscall(178), result);
        record("SA_ADDRESS_SEND_RETURN ", text);
        return result;
    }
    if (id == 0x912503d0 && message && real_msg_size && real_msg_size(message) == 20 &&
        *(const unsigned int *)message == 0) {
        /* libInfraGetVersion.so+0xe08 lens getter: 20-byte {0} request, dynamic-id reply
           queue in msg source, 1s wait. Reply validated at +0xeec: [+0]==0 status,
           [+4] type<=4 with (1<<type)&0x1d, version at +8/+0xa/+0xe. Type 0 = generic. */
        unsigned int source = real_get_source ? real_get_source(message) : 0;
        char text[160];
        snprintf(text, sizeof text, "tid=%ld source=%#x caller=%p",
                 syscall(178), source, __builtin_return_address(0));
        record("LENS_VERSION_REQUEST ", text);
        if (source && real_allocate_msg && real_set_source && real_free_msg && real_send_msg) {
            void *reply = 0;
            int result = real_allocate_msg(source, &reply, 20, 1);
            if (!result) {
                for (int i = 0; i < 20; ++i) ((unsigned char *)reply)[i] = 0;
                /* status 0 (success), lens type 0 (generic, in 0x1d mask), version 0 */
                real_set_source(reply, 0x912503d0);
                result = real_send_msg(source, reply);
                if (result) real_free_msg(source, reply);
            }
            snprintf(text, sizeof text, "tid=%ld reply=%d", syscall(178), result);
            record("LENS_VERSION_SERVICE ", result ? "reply delivery failed" :
                    "20-byte lens reply delivered: status 0, type 0, version 0");
            unsigned int from = lens_pool_lookup(message);
            real_free_msg(from ? from : 0x912503d0, message);
            return result;
        }
    }
    if (id == 0x912503d0 && getenv("QEMU_NO_CP_UPDATER")) {
        record("TRANSPORT_UNAVAILABLE ", "CP updater 0x912503d0; request not consumed");
        return -1021;
    }
    if (id == 0x9004015e && message) {
        const unsigned int *words = message; /* capidtbl requests are 24 bytes */
        char text[192];
        snprintf(text, sizeof text, "tid=%ld dest=%#x words=%#x,%#x,%#x,%#x,%#x,%#x caller=%p",
                 syscall(178), id, words[0], words[1], words[2], words[3], words[4], words[5],
                 __builtin_return_address(0));
        record("CAPID_SEND ", text);
        int result = real_send_msg(id, message);
        snprintf(text, sizeof text, "tid=%ld dest=%#x result=%d", syscall(178), id, result);
        record("CAPID_SEND_RETURN ", text);
        return result;
    }
    if (bb_ready_inject_enabled && bb_ready_pending && bb_key_seen && id != 0x811006e9) {
        bb_ready_pending = 0;
        record("BB_OUTPUT_READY ", "deferred fulfilment released after the key injection");
        bb_output_ready_event();
    }
    if (message && real_msg_size) {
        unsigned int size = real_msg_size(message);
        unsigned int code = size >= 4 ? ((const unsigned short *)message)[1] : 0;
        /* Known periodic noise: heartbeat/log-drain channels, plus the 0x20f keepalive on
           the model event queue (real key events on 0x5503e0 use code 0x1400 and stay visible). */
        if (id == 0x5503e0 && code == 0x20f && file_media_flush_pending_fn) {
            file_media_flush_pending_fn();
            start_sd_ack_retry_worker();
        }
        if (id == 0x8f013a || id == 0x8f0139 || id == 0x92b4086f || (id == 0x5503e0 && code == 0x20f))
            return real_send_msg(id, message);
        char text[180];
        snprintf(text, sizeof text, "tid=%ld dest=%#x code=%#x bytes=%u source=%#x caller=%p",
                 syscall(178), id, code, size,
                 real_get_source ? real_get_source(message) : 0, __builtin_return_address(0));
        record("SND_MSG_OTHER ", text);
        /* Payload capture for unmapped CP-facing destinations (event registration probes). */
        if (id == 0x811006e9 || id == 0x80920871 || id == 0x80920572 || id == 0x807a0020 ||
            id == 0x7a804c || id == 0x7ae098 || id == 0x7ae118 || id == 0x5503e0) {
            const unsigned char *bytes = message;
            unsigned int shown = size < 24 ? size : 24;
            char hex[180];
            int at = 0;
            for (unsigned int i = 0; i < shown && at < 150; ++i) at += snprintf(hex + at, sizeof hex - at, "%02x", bytes[i]);
            snprintf(text, sizeof text, "tid=%ld dest=%#x code=%#x payload=%s", syscall(178), id, code, hex);
            record("SND_MSG_PAYLOAD ", text);
        }
    }
    unsigned int observed = record_osd_transport("OSD_TRANSPORT_SEND ", id, message);
    if(id==GUI_MODEL_QUEUE && file_media_flush_pending_fn) {
        file_media_flush_pending_fn();start_sd_ack_retry_worker();
    }
    int result,ap_traced=0;
    if(functional_camera_enabled && id==FUNCTIONAL_FACE_AP_DMM && message && real_msg_size && real_get_source && real_msg_size(message)==40) {
        int saved_errno=*__errno_location();unsigned int source=real_get_source(message);
        unsigned int op=((const unsigned short *)message)[0];
        int verified=!functional_face_original_caller(op,__builtin_return_address(0),source);
        ap_traced=functional_face_ap_begin(&functional_face_ap_state,1,verified,syscall(178),id,source,message,40,functional_face_ap_record_event)==1;
        *__errno_location()=saved_errno;
    }
    if(!gui_model_service_send(id,message,&result))result=real_send_msg(id,message);
    if(ap_traced) {
        int saved_errno=*__errno_location();
        functional_face_ap_sent(&functional_face_ap_state,syscall(178),result,functional_face_ap_record_event);
        *__errno_location()=saved_errno;
    }
    if (observed) {
        char text[96];
        snprintf(text, sizeof text, "call=%u endpoint=%#x result=%d", observed, id, result);
        record("OSD_TRANSPORT_SEND_RETURN ", text);
    }
    return result;
}
int kikilog_set_notify_cb(unsigned int id) {
    if (!real_kikilog_notify) __builtin_trap();
    int result = real_kikilog_notify(id);
    char text[64];
    snprintf(text, sizeof text, "id=%#x result=%d", id, result);
    record("KIKILOG_NOTIFY ", text);
    return result;
}
static void capture_gpe(unsigned int operation, int gpe, int core, const void *parameters, unsigned int bytes) {
    if (!parameters) return;
    unsigned int index = __atomic_fetch_add(&gpe_capture_count, 1, __ATOMIC_RELAXED);
    if (index >= 256) {
        if (index == 256) record("GPE_CAPTURE_LIMIT ", "first 256 requests; later requests still executed");
        return;
    }
    unsigned int buffer[40] = {operation, (unsigned int)gpe, (unsigned int)core, bytes};
    unsigned char *target = (unsigned char *)(buffer + 4);
    const unsigned char *source = parameters;
    for (unsigned int i = 0; i < bytes; ++i) target[i] = source[i];
    int fd = open("/tmp/gpe-requests.bin", 0x441, 0644);
    if (fd >= 0) { write(fd, buffer, bytes + 16); close(fd); }
    char text[64];
    snprintf(text, sizeof text, "op=%u gpe=%d core=%d bytes=%u", operation, gpe, core, bytes);
    record("GPE_REQUEST ", text);
    if (index < 256) {
        char hex[289];
        const char digits[] = "0123456789abcdef";
        for (unsigned int i = 0; i < bytes; ++i) { hex[i * 2] = digits[source[i] >> 4]; hex[i * 2 + 1] = digits[source[i] & 15]; }
        hex[bytes * 2] = 0;
        record("GPE_PARAMETERS ", hex);
    }
}
static int (*real_osd_set_entry)(void *, const void *);
static unsigned long headless_libobj;
static struct hosd_native headless_native;
static unsigned int headless_stop, headless_started, headless_thread_live;
static pthread_t headless_thread;
static int (*headless_join)(pthread_t, void **);
static int headless_try_raster(void) { return pthread_mutex_trylock(headless_raster_mutex); }
static int headless_unlock_raster(void) { return pthread_mutex_unlock(headless_raster_mutex); }
/* The installed headless output is LCD-only; no EVF output consumer is created. */
static unsigned int headless_lcd_output_enabled=1, headless_evf_output_enabled;
static int headless_panel_owner_pid;
static int headless_panel_outputs_readback(unsigned int *lcd, unsigned int *evf) {
    int rc=-ENODATA;
    pthread_mutex_lock(headless_lifecycle_mutex);
    if(headless_panel_owner_pid==getpid() && headless_thread_live && !headless_stop) {
        *lcd=headless_lcd_output_enabled;*evf=headless_evf_output_enabled;rc=0;
    }
    pthread_mutex_unlock(headless_lifecycle_mutex);return rc;
}
static int headless_frame(struct hosd_frame *frame, unsigned char *pixels) {
    if(!headless_lcd_output_enabled)return -ENODATA;
    return hosd_capture_frame(headless_libobj, &headless_native, frame, pixels);
}
/* The entry's first four verified instructions are PC-independent. */
static void *headless_fin_continue __attribute__((used));
__asm__(
".text\n"
".align 2\n"
".globl headless_fin_original\n"
".type headless_fin_original, %function\n"
"headless_fin_original:\n"
"stp x29,x30,[sp,#-48]!\n"
"mov w0,#0x4000\n"
"mov x29,sp\n"
"stp x19,x20,[sp,#16]\n"
"adrp x16,headless_fin_continue\n"
"ldr x16,[x16,#:lo12:headless_fin_continue]\n"
"br x16\n");
extern unsigned long headless_fin_original(void);
static unsigned long (*headless_finish)(void) = headless_fin_original;
static unsigned char *fast_shm_map;
static struct fast_shm_ctrl *fast_shm_ctrl;
static struct fast_shm_video_ctrl *fast_shm_video;
static unsigned char *fast_shm_video_buf;
static struct virtual_cmos_movie_writer fast_video_writer;
static uint32_t fast_video_xfer_handled;
static uint32_t fast_video_xfer_posted;
static unsigned int vcmos_mode_switch = 1u;
static unsigned int fast_shm_active;
static unsigned int fast_shm_osd_next_slot;
static pthread_t fast_input_thread;
static int fast_input_thread_live;

static int fast_shm_is_active(void) {
    return __atomic_load_n(&fast_shm_active, __ATOMIC_ACQUIRE) != 0U;
}
static void fast_shm_request_video_stop(void) {
    if (!fast_shm_is_active() || !fast_shm_video) return;
    if (__atomic_load_n(&fast_shm_video->rec_active, __ATOMIC_ACQUIRE)) {
        __atomic_add_fetch(&fast_shm_video->rec_stop_seq, 1U, __ATOMIC_RELEASE);
    }
}
static unsigned int fast_shm_set_mode_switch(unsigned int status) {
    if (status >= 1U && status <= 3U) {
        __atomic_store_n(&vcmos_mode_switch, status, __ATOMIC_RELEASE);
        if (fast_shm_is_active() && fast_shm_video) {
            __atomic_store_n(&fast_shm_video->rec_mode_switch, status, __ATOMIC_RELEASE);
        }
    }
    return __atomic_load_n(&vcmos_mode_switch, __ATOMIC_ACQUIRE);
}
static unsigned int fast_shm_get_mode_switch(void) {
    return __atomic_load_n(&vcmos_mode_switch, __ATOMIC_ACQUIRE);
}
static void fast_shm_notify_rec_toggle(unsigned int code) {
    if (!fast_shm_is_active() || !fast_shm_video) return;
    uint32_t seq = __atomic_add_fetch(&fast_shm_video->rec_toggle_seq, 1U, __ATOMIC_RELEASE);
    char text[128];
    snprintf(text, sizeof text, "code=%#x mode=%u toggle_seq=%u active=%u",
             code, fast_shm_get_mode_switch(), seq,
             __atomic_load_n(&fast_shm_video->rec_active, __ATOMIC_ACQUIRE));
    record("VIRTUAL_CMOS_VIDEO_REC_TRIGGER ", text);
}
static void fast_shm_process_video_xfers(void) {
    if (!fast_shm_is_active() || !fast_shm_video || !fast_shm_video_buf) return;
    for (;;) {
        uint32_t req_seq = __atomic_load_n(&fast_shm_video->xfer_req_seq, __ATOMIC_ACQUIRE);
        if (req_seq == fast_video_xfer_handled) break;
        uint32_t op = __atomic_load_n(&fast_shm_video->xfer_op, __ATOMIC_RELAXED);
        uint32_t len = __atomic_load_n(&fast_shm_video->xfer_len, __ATOMIC_RELAXED);
        uint64_t total = __atomic_load_n(&fast_shm_video->xfer_total_bytes, __ATOMIC_RELAXED);
        uint64_t exp_hash = __atomic_load_n(&fast_shm_video->xfer_expected_hash, __ATOMIC_RELAXED);
        int rc = -22;
        if (!vcmos_ops_ready()) {
            rc = -19;
        } else if (op == FAST_SHM_VIDEO_OP_BEGIN) {
            fast_shm_video->xfer_readback_ok = 0U;
            fast_shm_video->xfer_file_num = 0U;
            fast_shm_video->xfer_bytes_written = 0ULL;
            fast_shm_video->xfer_guest_hash = 0ULL;
            fast_shm_video->xfer_guest_path[0] = '\0';
            rc = virtual_cmos_movie_begin(&fast_video_writer, &vcmos_ops);
            if (rc == 0) {
                fast_shm_video->xfer_file_num = fast_video_writer.file_number;
                snprintf(fast_shm_video->xfer_guest_path,
                         sizeof fast_shm_video->xfer_guest_path, "%s", fast_video_writer.path);
            }
        } else if (op == FAST_SHM_VIDEO_OP_CHUNK) {
            if (len > FAST_SHM_VIDEO_BUF_SIZE) {
                rc = -22;
            } else {
                rc = virtual_cmos_movie_write_chunk(&fast_video_writer, &vcmos_ops,
                                                    fast_shm_video_buf, len);
                if (rc == 0) {
                    fast_shm_video->xfer_bytes_written = (uint64_t)fast_video_writer.bytes_written;
                    fast_shm_video->xfer_guest_hash = fast_video_writer.running_fnv1a64;
                }
            }
        } else if (op == FAST_SHM_VIDEO_OP_COMMIT) {
            struct virtual_cmos_capture_result res;
            __builtin_memset(&res, 0, sizeof res);
            rc = virtual_cmos_movie_commit(&fast_video_writer, &vcmos_ops,
                                           (size_t)total, exp_hash, &res);
            if (rc == 0) {
                fast_shm_video->xfer_file_num = res.file_number;
                fast_shm_video->xfer_readback_ok = res.readback_verified ? 1U : 0U;
                fast_shm_video->xfer_bytes_written = (uint64_t)res.bytes;
                fast_shm_video->xfer_guest_hash = res.fnv1a64;
                snprintf(fast_shm_video->xfer_guest_path,
                         sizeof fast_shm_video->xfer_guest_path, "%s", res.path);
            } else {
                fast_shm_video->xfer_readback_ok = 0U;
            }
            char text[224];
            snprintf(text, sizeof text,
                     "rc=%d path=%s bytes=%lu fnv1a64=%016lx readback=%d software_video_record=1 original_CP=0",
                     rc, res.path, (unsigned long)res.bytes,
                     (unsigned long)res.fnv1a64, res.readback_verified);
            record("VIRTUAL_CMOS_VIDEO_RECORD ", text);
        } else if (op == FAST_SHM_VIDEO_OP_ABORT) {
            virtual_cmos_movie_abort(&fast_video_writer, &vcmos_ops);
            fast_shm_video->xfer_readback_ok = 0U;
            rc = 0;
        }
        __atomic_store_n(&fast_shm_video->xfer_status, (int32_t)rc, __ATOMIC_RELEASE);
        fast_video_xfer_handled = req_seq;
        __atomic_store_n(&fast_shm_video->xfer_ack_seq, req_seq, __ATOMIC_RELEASE);
    }
}
static unsigned char *fast_shm_playback_bg_ptr(void) {
    if (!fast_shm_is_active() || !fast_shm_map) return 0;
    return fast_shm_map + FAST_SHM_PLAYBACK_BG_OFF;
}
static void fast_shm_set_playback_bg(int active) {
    if (!fast_shm_is_active() || !fast_shm_ctrl) return;
    if (active) {
        __atomic_add_fetch(&fast_shm_ctrl->playback_bg_seq, 1U, __ATOMIC_RELEASE);
        __atomic_fetch_or(&fast_shm_ctrl->display_flags, FAST_SHM_FLAG_PLAYBACK_BG, __ATOMIC_ACQ_REL);
        if (__atomic_load_n(&fast_shm_ctrl->osd_seq, __ATOMIC_ACQUIRE) > 0ULL) {
            __atomic_add_fetch(&fast_shm_ctrl->osd_seq, 1ULL, __ATOMIC_RELEASE);
        }
    } else {
        uint32_t prev = __atomic_fetch_and(&fast_shm_ctrl->display_flags, ~FAST_SHM_FLAG_PLAYBACK_BG, __ATOMIC_ACQ_REL);
        if ((prev & FAST_SHM_FLAG_PLAYBACK_BG) &&
            __atomic_load_n(&fast_shm_ctrl->osd_seq, __ATOMIC_ACQUIRE) > 0ULL) {
            __atomic_add_fetch(&fast_shm_ctrl->osd_seq, 1ULL, __ATOMIC_RELEASE);
        }
    }
}
static void fast_shm_touch_blink(void) {
    if (!fast_shm_is_active() || !fast_shm_ctrl) return;
    __atomic_add_fetch(&fast_shm_ctrl->blink_seq, 1U, __ATOMIC_RELEASE);
}
static int fast_shm_read_custom_cmos(uint8_t *rgb_out) {
    if (!fast_shm_is_active() || !fast_shm_ctrl || !fast_shm_map || !rgb_out) return 0;
    if (__atomic_load_n(&fast_shm_ctrl->custom_cmos_active, __ATOMIC_ACQUIRE) != 1U) return 0;
    for (unsigned int attempt = 0; attempt < 4U; ++attempt) {
        uint32_t seq1 = __atomic_load_n(&fast_shm_ctrl->custom_cmos_seq, __ATOMIC_ACQUIRE);
        __builtin_memcpy(rgb_out, fast_shm_map + FAST_SHM_CUSTOM_CMOS_OFF, FAST_SHM_RGB_BYTES);
        uint32_t seq2 = __atomic_load_n(&fast_shm_ctrl->custom_cmos_seq, __ATOMIC_ACQUIRE);
        if (seq1 == seq2) {
            return __atomic_load_n(&fast_shm_ctrl->custom_cmos_active, __ATOMIC_ACQUIRE) == 1U ? 1 : 0;
        }
    }
    return __atomic_load_n(&fast_shm_ctrl->custom_cmos_active, __ATOMIC_ACQUIRE) == 1U ? 1 : 0;
}
static unsigned char *fast_shm_acquire_osd_slot(unsigned int *slot_out) {
    if (!fast_shm_is_active() || !fast_shm_map) return 0;
    unsigned int slot = fast_shm_osd_next_slot & 1U;
    if (slot_out) *slot_out = slot;
    return fast_shm_map + (slot ? FAST_SHM_OSD1_OFF : FAST_SHM_OSD0_OFF);
}
static void fast_shm_publish_osd(unsigned int slot, unsigned long seq, unsigned long pixel_seq,
                                 unsigned int frame_id, unsigned long frame_phys,
                                 int is_shooting, int pixels_updated) {
    (void)seq;
    if (!fast_shm_is_active() || !fast_shm_ctrl) return;
    if (pixels_updated) {
        fast_shm_osd_next_slot = (slot ^ 1U) & 1U;
        __atomic_store_n(&fast_shm_ctrl->osd_slot, slot & 1U, __ATOMIC_RELAXED);
        __atomic_store_n(&fast_shm_ctrl->osd_pixel_seq, (uint64_t)pixel_seq, __ATOMIC_RELAXED);
        __atomic_store_n(&fast_shm_ctrl->osd_frame_phys, (uint64_t)frame_phys, __ATOMIC_RELAXED);
        __atomic_store_n(&fast_shm_ctrl->osd_frame_id, (uint32_t)frame_id, __ATOMIC_RELAXED);
    }
    if (is_shooting) {
        __atomic_fetch_or(&fast_shm_ctrl->display_flags, FAST_SHM_FLAG_SHOOTING, __ATOMIC_ACQ_REL);
    } else {
        __atomic_fetch_and(&fast_shm_ctrl->display_flags, ~FAST_SHM_FLAG_SHOOTING, __ATOMIC_ACQ_REL);
    }
    __atomic_add_fetch(&fast_shm_ctrl->osd_seq, 1ULL, __ATOMIC_RELEASE);
}
static int fast_shm_send_app32(unsigned int key, unsigned int sub, unsigned int status,
                               unsigned int ex, unsigned int from) {
    if (!real_allocate_msg || !real_set_source || !real_send_msg || !real_free_msg) return 3;
    const unsigned int queue = 0x005503e0U;
    void *msg = 0;
    int rc = -1;
    /* Use non-blocking OSAL allocation with bounded retry (~200ms) so fast_input_worker
     * never blocks permanently if AppFw stops draining queue 0x5503e0. */
    for (unsigned int attempt = 0; attempt < 40U; ++attempt) {
        rc = real_allocate_msg(queue, &msg, 32U, 0U);
        if (rc == 0 && msg) break;
        msg = 0;
        if (rc != -1023 && rc != -1022) break;
        long req[2] = {0L, 5000000L};
        syscall(101 /* SYS_nanosleep */, req, 0);
    }
    if (rc || !msg) return 3;
    unsigned int *w = (unsigned int *)msg;
    for (int i = 0; i < 8; ++i) w[i] = 0U;
    w[0] = key;
    w[1] = sub;
    w[2] = status;
    w[4] = ex;
    w[6] = from;
    real_set_source(msg, queue);
    rc = real_send_msg(queue, msg);
    if (rc) {
        real_free_msg(queue, msg);
        return 4;
    }
    return 0;
}
static void *fast_input_worker(void *arg) {
    (void)arg;
    struct fast_shm_ctrl *ctrl = fast_shm_ctrl;
    if (!ctrl) return 0;
    __atomic_store_n(&ctrl->guest_input_ready, 1U, __ATOMIC_RELEASE);
    record("FAST_SHM_INPUT_READY ", "direct shared-memory App32 ring active; zero UART round-trip");
    unsigned int idle_spins = 0U;
    while (!__atomic_load_n(&headless_stop, __ATOMIC_ACQUIRE)) {
        if (fast_shm_video) {
            uint32_t vreq = __atomic_load_n(&fast_shm_video->xfer_req_seq, __ATOMIC_ACQUIRE);
            if (vreq != fast_video_xfer_posted) {
                fast_video_xfer_posted = vreq;
                idle_spins = 0U;
                vcmos_post_work(1024U);
            }
        }
        uint64_t tail = __atomic_load_n(&ctrl->key_tail, __ATOMIC_RELAXED);
        uint64_t head = __atomic_load_n(&ctrl->key_head, __ATOMIC_ACQUIRE);
        if (tail == head) {
            long req[2] = {0L, idle_spins < 400U ? 1000000L : 4000000L};
            if (idle_spins < 400U) ++idle_spins;
            syscall(101 /* SYS_nanosleep */, req, 0);
            continue;
        }
        idle_spins = 0U;
        struct fast_shm_key_cmd cmd = ctrl->ring[tail & FAST_SHM_RING_MASK];
        int rc = 0;
        if (cmd.op == FAST_SHM_KEY_OP_EVENT) {
            rc = fast_shm_send_app32(cmd.key, cmd.sub, cmd.status, cmd.ex, cmd.from);
        } else if (cmd.op == FAST_SHM_KEY_OP_TAP) {
            unsigned int hold = cmd.hold_us <= 100000U ? cmd.hold_us : 15000U;
            int r1 = fast_shm_send_app32(cmd.key, cmd.sub, 1U, cmd.ex, cmd.from);
            if (!r1 && hold) {
                long req[2] = {0L, (long)hold * 1000L};
                syscall(101 /* SYS_nanosleep */, req, 0);
            }
            int r2 = fast_shm_send_app32(cmd.key, cmd.sub, 0U, cmd.ex, cmd.from);
            rc = r1 ? r1 : r2;
        } else {
            rc = 2;
        }
        __atomic_store_n(&ctrl->key_last_rc, rc, __ATOMIC_RELAXED);
        __atomic_add_fetch(&ctrl->key_sent_count, 1U, __ATOMIC_RELAXED);
        __atomic_store_n(&ctrl->key_tail, tail + 1ULL, __ATOMIC_RELEASE);
        __atomic_store_n(&ctrl->key_ack_seq, cmd.seq, __ATOMIC_RELEASE);
    }
    __atomic_store_n(&ctrl->guest_input_ready, 0U, __ATOMIC_RELEASE);
    return 0;
}
static void fast_shm_init(int (*create)(pthread_t *, const void *, void *(*)(void *), void *)) {
    const char *env = getenv("MENU_FAST_SHM");
    if (!env || !same_name(env, "1")) return;
    int fd = open("/dev/mem", 2);
    if (fd < 0) {
        record("FAST_SHM_FALLBACK ", "open /dev/mem failed; using legacy path");
        return;
    }
    void *mapped = mmap(0, FAST_SHM_MAP_SIZE, 3, 1, fd, FAST_SHM_PHYS_BASE);
    close(fd);
    if (mapped == (void *)-1) {
        record("FAST_SHM_FALLBACK ", "mmap reserved window failed; using legacy path");
        return;
    }
    struct fast_shm_ctrl *ctrl = (struct fast_shm_ctrl *)((unsigned char *)mapped + FAST_SHM_CTRL_OFF);
    uint32_t magic = __atomic_load_n(&ctrl->magic, __ATOMIC_ACQUIRE);
    uint32_t ver = __atomic_load_n(&ctrl->version, __ATOMIC_ACQUIRE);
    if (magic != FAST_SHM_MAGIC || ver != FAST_SHM_VERSION) {
        munmap(mapped, FAST_SHM_MAP_SIZE);
        record("FAST_SHM_FALLBACK ", "host fast-shm header absent; using legacy path");
        return;
    }
    fast_shm_map = (unsigned char *)mapped;
    fast_shm_ctrl = ctrl;
    fast_shm_osd_next_slot = 0U;
    struct fast_shm_video_ctrl *vctrl = (struct fast_shm_video_ctrl *)((unsigned char *)mapped + FAST_SHM_VIDEO_CTRL_OFF);
    if (__atomic_load_n(&vctrl->magic, __ATOMIC_ACQUIRE) == FAST_SHM_VIDEO_MAGIC &&
        __atomic_load_n(&vctrl->version, __ATOMIC_ACQUIRE) == FAST_SHM_VIDEO_VERSION) {
        fast_shm_video = vctrl;
        fast_shm_video_buf = (unsigned char *)mapped + FAST_SHM_VIDEO_BUF_OFF;
        __atomic_store_n(&vctrl->rec_mode_switch, vcmos_mode_switch, __ATOMIC_RELEASE);
        __atomic_store_n(&vctrl->guest_video_ready, 1U, __ATOMIC_RELEASE);
    }
    __atomic_store_n(&fast_shm_active, 1U, __ATOMIC_RELEASE);
    struct hosd_fast_sink sink = {fast_shm_acquire_osd_slot, fast_shm_publish_osd};
    hosd_set_fast_sink(&sink);
    virtual_cmos_set_custom_rgb_provider(fast_shm_read_custom_cmos);
    __atomic_store_n(&ctrl->guest_display_ready, 1U, __ATOMIC_RELEASE);
    if (create && create(&fast_input_thread, 0, fast_input_worker, 0) == 0) {
        fast_input_thread_live = 1;
    } else {
        record("FAST_SHM_INPUT_WARN ", "fast_input_worker pthread_create failed; host will fallback to serial");
    }
    char text[160];
    snprintf(text, sizeof text, "phys=0x%lx size=0x%x display=1 input=%d video=%d zero_vfat=1",
             (unsigned long)FAST_SHM_PHYS_BASE, FAST_SHM_MAP_SIZE, fast_input_thread_live,
             fast_shm_video ? 1 : 0);
    record("FAST_SHM_ENABLED ", text);
}

static unsigned long observe_grm_fin(void) {
    /* Serialize both startup and actual teardown; no FB access can outlive join. */
    if (pthread_mutex_lock(headless_lifecycle_mutex)) return (unsigned long)-1;
    __atomic_store_n(&headless_stop, 1, __ATOMIC_RELEASE);
    if (fast_input_thread_live && headless_join) {
        (void)headless_join(fast_input_thread, 0);
        fast_input_thread_live = 0;
    }
    if (fast_shm_video) {
        __atomic_store_n(&fast_shm_video->guest_video_ready, 0U, __ATOMIC_RELEASE);
    }
    if (fast_shm_ctrl) {
        __atomic_store_n(&fast_shm_ctrl->guest_display_ready, 0U, __ATOMIC_RELEASE);
    }
    hosd_set_fast_sink(0);
    if (headless_thread_live) {
        if (!headless_join || headless_join(headless_thread, 0)) {
            record("OSD_HEADLESS_FAILED ", "join failed; native grm_fin refused");
            pthread_mutex_unlock(headless_lifecycle_mutex);
            return (unsigned long)-1;
        }
        headless_thread_live = 0;
    }
    record("OSD_HEADLESS_JOINED ", "receiver exited before native grm_fin");
    unsigned long result = headless_finish();
    pthread_mutex_unlock(headless_lifecycle_mutex);
    return result;
}
static int install_headless_fin(unsigned long base) {
    unsigned int *entry = (unsigned int *)(base + 0x104404);
    if (entry[0] != 0xa9bd7bfd || entry[1] != 0x52880000 || entry[2] != 0x910003fd || entry[3] != 0xa90153f3)
        return -1;
    void *page = (void *)((unsigned long)entry & ~4095UL);
    if (mprotect(page, 4096, 7)) return -1;
    headless_fin_continue = (void *)(base + 0x104414);
    entry[0] = 0x58000050; entry[1] = 0xd61f0200;
    *(unsigned long *)(entry + 2) = (unsigned long)observe_grm_fin;
    clear_cache_range(entry, 16);
    return mprotect(page, 4096, 5);
}
static void start_headless_osd(void) {
    static struct hosd_ops ops;
    static struct gui_model_store_ops model_ops;
    if (!headless_osd_enabled || !real_draw_framebuffer || !real_rcv_msg_tmo ||
        !real_msg_size || !real_get_source || !real_free_msg || !real_allocate_msg ||
        !real_set_source || !real_send_msg) return;
    if (pthread_mutex_lock(headless_lifecycle_mutex)) return;
    if (headless_started || headless_stop) { pthread_mutex_unlock(headless_lifecycle_mutex); return; }
    headless_started = 1;
    if (!software_rgba4444) { record("OSD_HEADLESS_FAILED ", "requires explicit software GPE RGBA4444 mode"); goto done; }
    int (*stat_queue)(unsigned int, unsigned int *) = real_dlsym((void *)-1, "osal_stat_msgq");
    if (hosd_claim("/tmp/headless-osd.claim", "/proc/modules", stat_queue, record)) {
        record("OSD_HEADLESS_FAILED ", "exclusive startup checks failed; receiver not started");
        goto done;
    }
    headless_libobj = (unsigned long)real_draw_framebuffer - 0x174dbcUL;
    ops = (struct hosd_ops){real_rcv_msg_tmo, real_msg_size, real_get_source, real_free_msg,
                           real_allocate_msg, real_set_source, real_send_msg, headless_frame, record, &headless_stop};
    unsigned long b = headless_libobj;
    headless_native = (struct hosd_native){
        real_dlsym((void *)-1, "osal_wai_sem_tmo"), real_dlsym((void *)-1, "osal_sig_sem"),
        (void *)(b + 0x100d28), (void *)(b + 0x100cd8), (void *)(b + 0x100cec), (void *)(b + 0x100d3c),
        (void *)(b + 0x100cb0), (void *)(b + 0x100eac), (void *)(b + 0x100c3c), headless_try_raster, headless_unlock_raster, record};
    /* Resolve before creating the worker: it must never enter the loader lock. */
    int (*create)(pthread_t *, const void *, void *(*)(void *), void *) = real_dlsym((void *)-1, "pthread_create");
    headless_join = real_dlsym((void *)-1, "pthread_join");
    if (!headless_native.wait_sem || !headless_native.signal_sem || !create || !headless_join || install_headless_fin(b)) {
        record("OSD_HEADLESS_FAILED ", "native lease symbols/actual grm_fin entry hook unavailable"); goto done;
    }
    fast_shm_init(create);
    if (create(&headless_thread, 0, hosd_worker, &ops))
        record("OSD_HEADLESS_FAILED ", "pthread creation unavailable");
    else { headless_thread_live = 1; headless_panel_owner_pid=getpid(); }
    if(headless_thread_live && getenv("MENU_GUI_MODELS") &&
       same_name(getenv("MENU_GUI_MODELS"),"virtual-inline-v1")) {
        unsigned int state[4]={0};
        int status=stat_queue(GUI_MODEL_QUEUE,state);
        char text[180];
        snprintf(text,sizeof text,"queue=%#x status=%d pending=%u async=%u broadcast=%u sync=%u",
                 GUI_MODEL_QUEUE,status,state[0],state[1],state[2],state[3]);
        record("GUI_MODEL_STARTUP_QUEUE ",text);
        int claim=-1;
        if(!status && !state[1] && !state[2] && !state[3])claim=open("/tmp/gui-model.claim",0x80c1,0600);
        if(claim<0 || close(claim))record("GUI_MODEL_FAILED ","exclusive model queue startup check failed");
        else {
            model_ops=(struct gui_model_store_ops){real_rcv_msg_tmo,real_msg_size,real_free_msg,
                                                  hosd_persist,record,&headless_stop};
            if(gui_model_service_start(&model_ops))record("GUI_MODEL_FAILED ","model service startup failed");
        }
    }
done:
    pthread_mutex_unlock(headless_lifecycle_mutex);
}
static unsigned int notify_draw_count, draw_framebuffer_count;
static void record_frame_call(const char *prefix, unsigned int count, void *object, unsigned long result) {
    if (count > 8) return;
    char text[192];
    snprintf(text, sizeof text, "call=%u tid=%ld this=%p result=%#lx update_state=%u draw_state=%u",
             count, syscall(178), object, result, *(unsigned int *)(appfw_base + 0x5c1efe4),
             *(unsigned int *)(appfw_base + 0x5c1efe0));
    record(prefix, text);
}
static unsigned long observe_notify_draw(void *object) {
    unsigned int count = __atomic_add_fetch(&notify_draw_count, 1, __ATOMIC_RELAXED);
    record_frame_call("FRAME_NOTIFY_ENTER ", count, object, 0);
    unsigned long result = real_notify_draw(object);
    record_frame_call("FRAME_NOTIFY_RETURN ", count, object, result);
    /* Native-window (ramfb) runs never reach drawFramebuffer, so the verified UI-thread
       injection point is also pumped from the real UX draw callback. */
    return result;
}
static void record_frame_buffers(unsigned int count) {
    if (count > 8) return;
    unsigned long base = (unsigned long)real_draw_framebuffer - 0x174dbcUL;
    unsigned long manager = *(unsigned long *)(base + 0x2ebde0UL);
    if (!manager) return;
    unsigned long fb = *(unsigned long *)(manager + 8);
    if (!fb) return;
    unsigned long on = *(unsigned long *)(fb + 0x68), off = *(unsigned long *)(fb + 0x70);
    if (!((on == fb + 0x20 && off == fb + 0x40) || (on == fb + 0x40 && off == fb + 0x20))) return;
    /* FrameBuffer::update copies desired width/height/format (+0x14) to current fields (+8). */
    char text[224];
    snprintf(text, sizeof text, "call=%u width=%u height=%u bmp_format=%u on=%#lx off=%#lx on_bitmap=%#lx off_bitmap=%#lx",
             count, *(unsigned short *)(fb + 8), *(unsigned short *)(fb + 10),
             *(unsigned int *)(fb + 12), *(unsigned long *)(on + 0x18),
             *(unsigned long *)(off + 0x18), *(unsigned long *)on, *(unsigned long *)off);
    record("FRAME_BUFFERS ", text);
}
static void record_frame_sync(unsigned int count) {
    if (count > 8) return;
    unsigned long base = (unsigned long)real_draw_framebuffer - 0x174dbcUL;
    unsigned long manager = *(unsigned long *)(base + 0x2ebde0UL);
    if (!manager) return;
    unsigned long fb = *(unsigned long *)(manager + 8);
    unsigned long ready = *(unsigned long *)(manager + 0x10), cb = *(unsigned long *)(manager + 0x48);
    unsigned long external = *(unsigned long *)(manager + 0x20);
    unsigned long gate = external ? *(unsigned long *)(external + 0x48) : 0;
    char text[320];
    snprintf(text, sizeof text, "call=%u manager=%#lx ready_obj=%#lx ready_id=%#x callback_obj=%#lx callback_id=%#x external=%#lx external_gate=%#lx external_id=%#x",
             count, manager, ready, ready ? *(unsigned int *)(ready + 8) : 0,
             cb, cb ? *(unsigned int *)(cb + 8) : 0, external, gate, gate ? *(unsigned int *)(gate + 8) : 0);
    record("FRAME_SYNC_OBJECTS ", text);
    if (fb) {
        snprintf(text, sizeof text, "call=%u framebuffer=%#lx fb80_id=%#x fb90_id=%#x mgr60=%u fb78=%u",
                 count, fb, *(unsigned int *)(fb + 0x88), *(unsigned int *)(fb + 0x98),
                 *(unsigned char *)(manager + 0x60), *(unsigned char *)(fb + 0x78));
        record("FRAME_SYNC_FLAGS ", text);
    }
    unsigned long native = *(unsigned long *)(base + 0x2ec900UL);
    if (native) {
        snprintf(text, sizeof text, "call=%u libobj=%#lx table=%#lx native18=%#lx native78=%#lx nativec8=%#lx",
                 count, base, native, *(unsigned long *)(native + 0x18),
                 *(unsigned long *)(native + 0x78), *(unsigned long *)(native + 0xc8));
        record("FRAME_NATIVE_TABLE ", text);
    }
}
static void try_apply_menu_after_frame(void) {
    /* MENU_APPLY_SWEEP=<hex,hex,...> tries several screen ids in one run: each frame re-enters while
       current is back at 0x308 (the nine-parameter apply restores to 0x4b7/0x308), so one run can
       answer "which id is the shooting screen" instead of one id per six-minute boot. */
    static unsigned int attempted;
    static const char *sweep_cursor;
    if (!getenv("MENU_APPLY_MENU") || !captured_manager || !create_screen_returned || create_screen_active) return;
    const char *sweep = getenv("MENU_APPLY_SWEEP");
    if (!sweep || !*sweep) { if (attempted) return; }
    else if (!sweep_cursor) sweep_cursor = sweep;
    if ((unsigned int)syscall(178) != ui_thread_id) return;
    attempted = 1;
    unsigned long manager = captured_manager;
    unsigned long controller = *(unsigned long *)(manager + 0x330);
    unsigned int current = *(unsigned int *)(manager + 0x348);
    unsigned int selector = *(unsigned int *)(appfw_base + 0x7ed79a8);
    unsigned int mirror = *(unsigned int *)(appfw_base + 0x83d9d00);
    unsigned long p30 = *(unsigned long *)(manager + 0x30), p10 = *(unsigned long *)(manager + 0x10);
    char text[224];
    /* Sweeping: accept any current screen and use it as `from`, otherwise a failed transition would
       stall the sweep after the first id (measured: only one MENU_APPLY_ENTER for a five-id list). */
    /* Measured: the second sweep step was SKIPPED although p30/p10/selector were all normal, i.e. the
       exact controller-identity checks below no longer held after the first apply (the manager swapped
       controller state). For plain id enumeration those checks carry no value, so relax them while a
       sweep is running and keep them strict for the single-target case. */
    int sweeping = sweep_cursor != 0;
    if (*(unsigned long *)manager != appfw_base + 0x5b0c480UL ||
        (!sweeping && current != 0x308) ||
        (!sweeping && (controller != appfw_base + 0x7603190UL ||
                       *(unsigned long *)controller != appfw_base + 0x5b0e298UL)) ||
        !p30 || !p10 ||
        (!sweeping && selector > 2)) {
        snprintf(text, sizeof text, "current=%#x controller=%#lx p30=%#lx p10=%#lx selector=%u mirror=%u",
                 current, controller, p30, p10, selector, mirror);
        record("MENU_APPLY_SKIPPED ", text);
        return;
    }
    snprintf(text, sizeof text, "tid=%u manager=%#lx current=%#x selector=%u mirror=%u boot_controller=%#lx",
             ui_thread_id, manager, current, selector, mirror, controller);
    if (!sweep) attempted = 1;
    record("MENU_APPLY_ENTER ", text);
    /* Target override for the shooting screen. The controller ids are consecutive
       (0x346 = menu, see BOOT-TROUBLESHOOTING), and MENU_ACTIVATE_MODE showed that the
       shooting controller is never activated by the firmware itself, so the only way to
       reach that screen is to apply to its id. MENU_APPLY_TARGET=<hex> keeps the proven
       menu target as the default and lets the candidate be measured instead of guessed. */
    unsigned int from = sweep_cursor ? current : 0x4b7, to = 0x346, restore = 0x4b7;
    const char *target_spec = getenv("MENU_APPLY_TARGET");
    if (sweep_cursor) {
        while (*sweep_cursor == ',' || *sweep_cursor == ' ') ++sweep_cursor;
        if (!*sweep_cursor) return;
        static char one[16];
        unsigned int n = 0;
        while (sweep_cursor[n] && sweep_cursor[n] != ',' && n < sizeof one - 1) { one[n] = sweep_cursor[n]; ++n; }
        one[n] = 0;
        sweep_cursor += n;
        target_spec = one;
    }
    if (target_spec && target_spec[0]) {
        unsigned int value = 0, digits = 0;
        const char *q = target_spec;
        if (q[0] == '0' && (q[1] == 'x' || q[1] == 'X')) q += 2;
        while (digits < 8) {
            char c = *q; unsigned int nib;
            if (c >= '0' && c <= '9') nib = (unsigned int)(c - '0');
            else if (c >= 'a' && c <= 'f') nib = (unsigned int)(c - 'a' + 10);
            else if (c >= 'A' && c <= 'F') nib = (unsigned int)(c - 'A' + 10);
            else break;
            value = (value << 4) | nib; ++q; ++digits;
        }
        if (digits) to = value;
    }
    /* Same nine-argument apply ABI as firmware boot; the final zero is a stack argument. */
    typedef void (*apply_t)(void *, const unsigned int *, const unsigned int *, const unsigned int *,
                            unsigned int, unsigned int, unsigned int, unsigned int, unsigned int);
    ((apply_t)(appfw_base + 0x1e78870))((void *)manager, &from, &to, &restore, 0, 1, 0, 0, 0);
    snprintf(text, sizeof text, "current=%#x controller=%#lx", *(unsigned int *)(manager + 0x348),
             *(unsigned long *)(manager + 0x330));
    record("MENU_APPLY_RETURN ", text);
}
static unsigned long observe_draw_framebuffer(void *object) {
    unsigned int count = __atomic_add_fetch(&draw_framebuffer_count, 1, __ATOMIC_RELAXED);
    record_frame_call("FRAME_DRAW_ENTER ", count, object, 0);
    record_frame_sync(count);
    unsigned long result = real_draw_framebuffer(object);
    if(getenv("MENU_DMM_UNIT_CONFIG") && (unsigned int)syscall(178)==ui_thread_id)
        capture_dialog_resource();
    record_frame_call("FRAME_DRAW_RETURN ", count, object, result);
    record_frame_buffers(count);
    log_option_install_ready("frame");
    install_honest_route_hook();
    install_pipeline_endpoint();
    try_apply_menu_after_frame();
    try_inject_key();

    dump_manager_slots();
    if (count == 9) record("FRAME_LOG_LIMIT ", "first 8 frame calls logged; all later calls forwarded");
    return result;
}
/* sequence_boot::run_i asks udate (0x0090013d cmd 0x30) for the boot factor and 0x00910042 for
   time through osal_snd_sync_direct. appFw's own PLT stub at appFw+0x165dea0 loads the GOT slot at
   VA 0x5bc1758; storing this wrapper there observes both without touching the library file and
   without running the lazy resolver. Read-only: the wrapper always forwards and never rewrites a
   reply, so this cannot manufacture a successful boot. */
/* libInfraOptionInstall keeps its readiness flag in a static u32 at library VA 0x44084; while it is
   0 the 0x01ae852d provider answers "not ready" (business status 9) and sequence_boot's license
   query keeps failing. Read the flag itself so that claim is observed, not inferred. */
struct dl_phdr_info_local { unsigned long dlpi_addr; const char *dlpi_name; const void *dlpi_phdr; unsigned short dlpi_phnum; };
extern int dl_iterate_phdr(int (*)(struct dl_phdr_info_local *, unsigned long, void *), void *);
struct base_lookup { const char *needle; unsigned long base; };
static int base_lookup_cb(struct dl_phdr_info_local *info, unsigned long size, void *data) {
    struct base_lookup *lookup = (struct base_lookup *)data;
    (void)size;
    if (info->dlpi_name && __builtin_strstr(info->dlpi_name, lookup->needle)) { lookup->base = info->dlpi_addr; return 1; }
    return 0;
}
static unsigned long find_library_base(const char *needle) {
    struct base_lookup lookup = { needle, 0 };
    dl_iterate_phdr(base_lookup_cb, &lookup);
    return lookup.base;
}
/* libInfraOptionInstall's readiness (0x44084) can only become 1 when its worker (entry 0xbfb8)
   consumes an OSAL message with cmd 6 that its own init posts through 0xbd14. Queue ids match, so
   the open question is whether the worker runs and whether the send happens after it starts.
   Both probes replay the overwritten instructions verbatim and verify the expected bytes first. */
static unsigned int opt_worker_entered, opt_send_entered;
static unsigned int opt_send_queue, opt_send_cmd;
void capture_option_worker(unsigned long arg) {
    if (opt_worker_entered++ < 4) {
        char text[128];
        snprintf(text, sizeof text, "n=%u arg=%#lx tid=%ld", opt_worker_entered, arg, syscall(178));
        record("OPT_WORKER_ENTER ", text);
    }
}
void capture_option_send(unsigned long queue, unsigned long body) {
    if (opt_send_entered++ < 6) {
        opt_send_queue = (unsigned int)queue;
        opt_send_cmd = (body > 0x100000UL && body < 0x800000000000UL) ? *(unsigned int *)body : 0xffffffffU;
        char text[128];
        snprintf(text, sizeof text, "n=%u queue=%#lx cmd=%u tid=%ld", opt_send_entered, queue, opt_send_cmd, syscall(178));
        record("OPT_SEND_ENTER ", text);
    }
}
__asm__(
".text\n"
".globl opt_worker_trampoline\n"
".type opt_worker_trampoline, %function\n"
"opt_worker_trampoline:\n"
PROBE_SAVE_ARGS
"    bl capture_option_worker\n"
PROBE_RESTORE_ARGS
"    .inst 0xa9b27bfd\n"          /* stp x29,x30,[sp,#-224]! */
"    .inst 0xd00000c1\n"          /* adrp x1,0x25000 */
"    .inst 0x911b3c21\n"          /* add x1,x1,#0x6cf */
"    .inst 0x910003fd\n"          /* mov x29,sp */
"    adrp x16, opt_worker_continue\n"
"    ldr x16, [x16, #:lo12:opt_worker_continue]\n"
"    br x16\n"
".globl opt_send_trampoline\n"
".type opt_send_trampoline, %function\n"
"opt_send_trampoline:\n"
PROBE_SAVE_ARGS
"    bl capture_option_send\n"
PROBE_RESTORE_ARGS
"    .inst 0xa9bc7bfd\n"          /* stp x29,x30,[sp,#-64]! */
"    .inst 0x52800023\n"          /* mov w3,#1 */
"    .inst 0x52802502\n"          /* mov w2,#0x128 */
"    .inst 0x910003fd\n"          /* mov x29,sp */
"    adrp x16, opt_send_continue\n"
"    ldr x16, [x16, #:lo12:opt_send_continue]\n"
"    br x16\n"
);
extern void opt_worker_trampoline(void);
extern void opt_send_trampoline(void);
static void *opt_worker_continue, *opt_send_continue;
static void install_option_probes(void) {
    unsigned long base = find_library_base("libInfraOptionInstall.so");
    if (!base) { record("OPT_PROBE_FAILED ", "libInfraOptionInstall.so not mapped"); return; }
    opt_worker_continue = (void *)(base + 0xbfb8UL + 16);
    opt_send_continue = (void *)(base + 0xbd14UL + 16);
    arm_entry_probe(base + 0xbfb8UL, (const unsigned int[4]){0xa9b27bfd, 0xd00000c1, 0x911b3c21, 0x910003fd},
                    (void *)opt_worker_trampoline, opt_worker_continue, "option worker 0xbfb8");
    arm_entry_probe(base + 0xbd14UL, (const unsigned int[4]){0xa9bc7bfd, 0x52800023, 0x52802502, 0x910003fd},
                    (void *)opt_send_trampoline, opt_send_continue, "option send 0xbd14");
}
static unsigned int option_ready_logged;
static void log_option_install_ready(const char *when) {
    if (option_ready_logged++ >= 4) return;
    unsigned long base = find_library_base("libInfraOptionInstall.so");
    char text[160];
    if (!base) { snprintf(text, sizeof text, "%s libInfraOptionInstall.so not mapped", when); record("OPT_READY ", text); return; }
    unsigned int ready = *(unsigned int *)(base + 0x44084UL);
    unsigned int arg_queue = *(unsigned int *)(base + 0x44048UL);   /* worker thread arg = receive queue */
    unsigned int snd_queue = *(unsigned int *)(base + 0x44058UL);   /* queue used by the cmd-6 send */
    unsigned int arg_plus4 = *(unsigned int *)(base + 0x4404cUL);
    unsigned int w44060 = *(unsigned int *)(base + 0x44060UL);
    snprintf(text, sizeof text, "%s base=0x%lx ready@0x44084=%u argq@0x44048=%#x argq4=0x%x sndq@0x44058=%#x w44060=%#x tid=%ld",
             when, base, ready, arg_queue, arg_plus4, snd_queue, w44060, syscall(178));
    record("OPT_READY ", text);
}
extern long syscall(long, ...);
static int observe_send_sync_direct(unsigned int id, void *message) {
    if (!real_send_sync_direct) real_send_sync_direct = real_dlsym((void *)-1, "osal_snd_sync_direct");
    if (!real_send_sync_direct) return -1;
    unsigned int size = (real_msg_size && message) ? real_msg_size(message) : 0;
    char text[320];
    const unsigned int *w = (const unsigned int *)message;
    /* osal_snd_sync_direct carries a caller-built struct, not an OSAL message, so osal_msg_size()
       reports 0 for it. Read a fixed 32-byte window instead (every observed call site passes at
       least that) so the request and the filled-in reply are both visible. */
    unsigned int window = (size > 48) ? 48 : (size ? size : 48);
    snprintf(text, sizeof text, "tid=%ld ENTER dest=%#x bytes=%u caller=%p w=%08x,%08x,%08x,%08x,%08x,%08x",
             syscall(178), id, size, (void *)((unsigned long)__builtin_return_address(0) - appfw_base),
             (message && window >= 4) ? w[0] : 0, (message && window >= 8) ? w[1] : 0,
             (message && window >= 12) ? w[2] : 0, (message && window >= 16) ? w[3] : 0,
             (message && window >= 20) ? w[4] : 0, (message && window >= 24) ? w[5] : 0);
    record("SYNC_DIRECT ", text);
    int result = real_send_sync_direct(id, message);
    if (id == 0x01ae852dU) log_option_install_ready("after-01ae852d");
    snprintf(text, sizeof text, "tid=%ld RETURN dest=%#x result=%d w=%08x,%08x,%08x,%08x,%08x,%08x,%08x,%08x | %08x,%08x,%08x,%08x",
             syscall(178), id, result,
             (message && window >= 4) ? w[0] : 0, (message && window >= 8) ? w[1] : 0,
             (message && window >= 12) ? w[2] : 0, (message && window >= 16) ? w[3] : 0,
             (message && window >= 20) ? w[4] : 0, (message && window >= 24) ? w[5] : 0,
             (message && window >= 28) ? w[6] : 0, (message && window >= 32) ? w[7] : 0,
             (message && window >= 36) ? w[8] : 0, (message && window >= 40) ? w[9] : 0,
             (message && window >= 44) ? w[10] : 0, (message && window >= 48) ? w[11] : 0);
    record("SYNC_DIRECT ", text);
    return result;
}
/* osal_snd_sync_msg is the transport behind the 0x01ae852d license query and behind most of
   appFw's boot-time requests. A failing send there returns -1020 (0xfffffc04) and the caller
   treats it as fatal, so the SID of each failure has to be observed rather than guessed.
   appFw's PLT stub at appFw+0x165fc40 loads the GOT slot at VA 0x5bc2628. Read-only wrapper: it
   forwards every call and never rewrites a reply. */
static long (*real_send_sync_msg)(unsigned int, void *);
static unsigned int sync_msg_seen;
static long observe_send_sync_msg(unsigned int id, void *message) {
    if (!real_send_sync_msg) real_send_sync_msg = real_dlsym((void *)-1, "osal_snd_sync_msg");
    if (!real_send_sync_msg) return -1;
    if (honest_no_receiver(id)) {
        static unsigned int honest_sync;
        if (honest_sync++ < 16) {
            char text[128];
            snprintf(text, sizeof text, "n=%u tid=%ld dest=%#x -> -1021 (nothing registered)",
                     honest_sync, syscall(178), id);
            record("HONEST_ROUTE_SYNC ", text);
        }
        return -1021;
    }
    long result = real_send_sync_msg(id, message);
    unsigned int failures = (result != 0) ? 1u : 0u;
    static unsigned int failed;
    if (failures) ++failed;
    if (sync_msg_seen < 200 && (failures || getenv("MENU_SYNC_MSG_ALL"))) {
        unsigned int size = (real_msg_size && message) ? real_msg_size(message) : 0;
        const unsigned int *words = (const unsigned int *)message;
        char text[240];
        /* __osal_snd_sync_msg (libosal_uipc 0x61ec) keeps only the low 15 bits of w0 as the
           routing id (`ands w5,w0,#0x7fff`), so the raw argument is a composite value and printing
           it unmasked looks like a pointer. Report both. */
        snprintf(text, sizeof text,
                 "n=%u tid=%ld raw=%#x id=%#x result=%ld fails=%u bytes=%u caller=appFw+%#lx w=%08x,%08x,%08x,%08x,%08x,%08x",
                 ++sync_msg_seen, syscall(178), id, id & 0x7fff, result, failed, size,
                 (unsigned long)((unsigned long)__builtin_return_address(0) - appfw_base),
                 (message && size >= 4) ? words[0] : 0, (message && size >= 8) ? words[1] : 0,
                 (message && size >= 12) ? words[2] : 0, (message && size >= 16) ? words[3] : 0,
                 (message && size >= 20) ? words[4] : 0, (message && size >= 24) ? words[5] : 0);
        record("SYNC_MSG ", text);
    }
    return result;
}
static void install_sync_msg_probe(unsigned long base) {
    real_send_sync_msg = real_dlsym((void *)-1, "osal_snd_sync_msg");
    if (!real_send_sync_msg) { record("SYNC_MSG_ARM_FAILED ", "no osal_snd_sync_msg"); return; }
    unsigned long page = base + 0x5bc2000UL;
    if (mprotect((void *)page, 4096, 3) != 0) { record("SYNC_MSG_ARM_FAILED ", "GOT page"); return; }
    *(unsigned long *)(base + 0x5bc2628UL) = (unsigned long)observe_send_sync_msg;
    record("SYNC_MSG_ARMED ", "appFw osal_snd_sync_msg GOT slot 0x5bc2628");
}
/* Every async send is interesting here: the group-0 sequence worker blocks on a future whose reply
   would arrive through one of them. appFw's osal_snd_msg@plt loads the GOT slot at VA 0x5bc1d70. */
static unsigned int async_send_seen;
static int observe_send_async(unsigned int id, void *message) {
    ensure_real_send_msg();
    if (!real_send_msg) return -1;
    if (id != 0x008f013a && async_send_seen < 400) {
        unsigned int size = (real_msg_size && message) ? real_msg_size(message) : 0;
        const unsigned int *words = (const unsigned int *)message;
        char text[224];
        snprintf(text, sizeof text, "n=%u tid=%ld dest=%#x bytes=%u caller=appFw+%#lx w=%08x,%08x,%08x",
                 ++async_send_seen, syscall(178), id, size,
                 (unsigned long)((unsigned long)__builtin_return_address(0) - appfw_base),
                 (message && size >= 4) ? words[0] : 0, (message && size >= 8) ? words[1] : 0,
                 (message && size >= 12) ? words[2] : 0);
        record("ASYNC_SEND ", text);
    } else ++async_send_seen;
    return real_send_msg(id, message);
}
static void install_async_send_probe(unsigned long base) {
    unsigned long page = base + 0x5bc1000UL;
    if (mprotect((void *)page, 4096, 3) != 0) { record("ASYNC_SEND_ARM_FAILED ", "GOT page"); return; }
    *(unsigned long *)(base + 0x5bc1d70UL) = (unsigned long)observe_send_async;
    record("ASYNC_SEND_ARMED ", "appFw osal_snd_msg GOT slot 0x5bc1d70");
}
static void install_sync_direct_probe(unsigned long base) {
    unsigned long page = base + 0x5bc1000UL;
    if (mprotect((void *)page, 4096, 3) != 0) { record("SYNC_DIRECT_ARM_FAILED ", "GOT page not writable"); return; }
    *(unsigned long *)(base + 0x5bc1758UL) = (unsigned long)observe_send_sync_direct;
    record("SYNC_DIRECT_ARMED ", "appFw osal_snd_sync_direct GOT slot 0x5bc1758");
}
static void install_frame_observers(unsigned long base) {
    if (!getenv("MENU_FRAME_OBSERVE")) return;
    if (!real_notify_draw || !real_draw_framebuffer) {
        record("FRAME_PROBES_FAILED ", "libObj exports not captured before appFw init");
        return;
    }
    if (mprotect((void *)(base + 0x5bc2000), 4096, 3) != 0) {
        record("FRAME_PROBES_FAILED ", "appFw GOT page not writable");
        return;
    }
    *(unsigned long *)(base + 0x5bc2098) = (unsigned long)observe_notify_draw;
    *(unsigned long *)(base + 0x5bc2370) = (unsigned long)observe_draw_framebuffer;
    record("FRAME_PROBES_ARMED ", "verified appFw notifyDraw/drawFramebuffer import slots");
}
static int (*real_osd_pin_send)(void *, unsigned int, unsigned int, unsigned int);
static unsigned long (*real_lz_decode)(void *);
static unsigned int lz_decode_count;
static unsigned long osd_libobj_base;
static int (*real_resource_open)(const char *, int, ...);
static void *(*real_resource_fopen)(const char *, const char *);
extern int *__errno_location(void);
static unsigned int resource_open_count;
static void record_resource_open(const char *path, long result, int error) {
    if (!path || !(strstr(path, "image_") || strstr(path, "global.xdb") || strstr(path, ".ltt") ||
                  strstr(path, "fontlist") || strstr(path, "TEXTRM_FONT_LIST") || same_name(path, "/dev/ldec"))) return;
    unsigned int count = __atomic_add_fetch(&resource_open_count, 1, __ATOMIC_RELAXED);
    if (count <= 128) {
        char text[384];
        snprintf(text, sizeof text, "call=%u result=%ld errno=%d path=%.260s", count, result, error, path);
        record("RESOURCE_OPEN ", text);
    } else if (count == 129) record("RESOURCE_LOG_LIMIT ", "first 128 matching resource opens recorded");
}
static int observe_resource_open(const char *path, int flags, ...) {
    int result;
    if ((flags & 0x40) || (flags & 0x410000) == 0x410000) {
        __builtin_va_list args;
        __builtin_va_start(args, flags);
        unsigned int mode = __builtin_va_arg(args, unsigned int);
        __builtin_va_end(args);
        result = real_resource_open(path, flags, mode);
    } else result = real_resource_open(path, flags);
    int error = *__errno_location();
    record_resource_open(path, result, result < 0 ? error : 0);
    *__errno_location() = error;
    return result;
}
static void *observe_resource_fopen(const char *path, const char *mode) {
    void *result = real_resource_fopen(path, mode);
    int error = *__errno_location();
    record_resource_open(path, result ? 1 : -1, result ? 0 : error);
    *__errno_location() = error;
    return result;
}
static unsigned long software_lz_decode(void *object) {
    const unsigned char *p = object;
    if (!p || !osd_libobj_base) return 0;
    void *stream = *(void *const *)(p + 8), *image = *(void *const *)(p + 0x10);
    unsigned int format = *(const unsigned int *)(p + 0x18);
    unsigned int width = *(const unsigned short *)(p + 0x1c), height = *(const unsigned short *)(p + 0x1e);
    unsigned int input_size = *(const unsigned int *)(p + 0x20);
    unsigned int bpp = format == 1 ? 4 : format == 7 ? 2 : format == 8 ? 1 : 0;
    if (!stream || !image || !bpp || !width || !height || width > 8192 || height > 8192 ||
        !input_size || input_size > 0x1000000) {
        record("RESOURCE_LZ_CPU_FAIL ", "unsupported descriptor"); return 0;
    }
    unsigned long row_bytes = ((width + 15UL) & ~15UL) * bpp;
    unsigned long size = row_bytes * height;
    if (size > 0x1000000) { record("RESOURCE_LZ_CPU_FAIL ", "output exceeds bound"); return 0; }
    unsigned long table = *(unsigned long *)stream;
    if (!table || *(unsigned long *)(table + 0x58) != osd_libobj_base + 0x133cc8UL) {
        record("RESOURCE_LZ_CPU_FAIL ", "input stream getter does not match verified pure getter"); return 0;
    }
    const unsigned char *input = *(const unsigned char *const *)((const unsigned char *)stream + 0x10);
    if (sony_lz77_decode(input, input_size, 0, size)) {
        record("RESOURCE_LZ_CPU_FAIL ", "compressed stream failed bounded validation"); return 0;
    }
    unsigned long image_table = *(unsigned long *)image;
    if (!image_table || !*(unsigned long *)(image_table + 0x58)) return 0;
    unsigned int stride = 0;
    typedef void *(*lock_t)(void *, unsigned int *);
    typedef void (*unlock_t)(void *);
    typedef void (*size_t_fn)(void *, unsigned short *, unsigned short *);
    void *output = ((lock_t)(osd_libobj_base + 0x130de8))(image, &stride);
    if (!output) { record("RESOURCE_LZ_CPU_FAIL ", "output bitmap not writable"); return 0; }
    unsigned short output_width = 0, output_height = 0;
    ((size_t_fn)*(unsigned long *)(image_table + 0x58))(image, &output_width, &output_height);
    int result = 5;
    if (stride == row_bytes && output_width >= width && output_height >= height)
        result = sony_lz77_decode(input, input_size, output, size);
    unsigned long nonzero = 0;
    if (!result) for (unsigned long i = 0; i < size; ++i) nonzero += ((const unsigned char *)output)[i] != 0;
    ((unlock_t)(osd_libobj_base + 0x130e00))(image);
    char text[224];
    snprintf(text, sizeof text, "format=%u width=%u height=%u input=%u output=%lu stride=%u bitmap=%ux%u nonzero=%lu result=%d",
             format, width, height, input_size, size, stride, output_width, output_height, nonzero, result);
    record(result ? "RESOURCE_LZ_CPU_FAIL " : "RESOURCE_LZ_CPU_OK ", text);
    return result == 0;
}
static unsigned long observe_lz_decode(void *object) {
    unsigned int count = __atomic_add_fetch(&lz_decode_count, 1, __ATOMIC_RELAXED);
    char text[256];
    if (count <= 64 && object) {
        const unsigned char *p = object;
        unsigned long stream = *(const unsigned long *)(p + 8);
        unsigned long table = stream ? *(const unsigned long *)stream : 0;
        unsigned long getter = table ? *(const unsigned long *)(table + 0x58) : 0;
        snprintf(text, sizeof text, "call=%u object=%p format=%u width=%u height=%u input_bytes=%u stream=%#lx getter=%#lx output=%p",
                 count, object, *(const unsigned int *)(p + 0x18), *(const unsigned short *)(p + 0x1c),
                 *(const unsigned short *)(p + 0x1e), *(const unsigned int *)(p + 0x20), stream, getter,
                 *(void *const *)(p + 0x10));
        record("RESOURCE_LZ_ENTER ", text);
    }
    unsigned long result = getenv("QEMU_SOFTWARE_LZ77") ? software_lz_decode(object) : real_lz_decode(object);
    int error = *__errno_location();
    if (count <= 64) {
        snprintf(text, sizeof text, "call=%u result=%#lx errno=%d", count, result, error);
        record("RESOURCE_LZ_RETURN ", text);
    } else if (count == 65) record("RESOURCE_LZ_LIMIT ", "first 64 decoder calls logged");
    *__errno_location() = error;
    return result;
}
static int (*real_osd_wait_sem)(unsigned int, unsigned int);
static int (*real_osd_signal_sem)(unsigned int);
static unsigned int osd_prepare_count, osd_send_count;
static unsigned int osd_wait_count, osd_signal_count;
static unsigned int frame_wait_count;
static unsigned int ux_wait_tid;
static int observe_osd_wait_sem(unsigned int id, unsigned int timeout) {
    unsigned long caller = (unsigned long)__builtin_return_address(0);
    int target = caller == osd_libobj_base + 0x100224;
    int frame_target = !target && __atomic_load_n(&draw_framebuffer_count, __ATOMIC_RELAXED) >= 2 &&
        timeout == 0xffffffffu && (unsigned int)syscall(178) == ui_thread_id;
    unsigned int count = target ? __atomic_add_fetch(&osd_wait_count, 1, __ATOMIC_RELAXED)
        : frame_target ? ++frame_wait_count : 0;
    /* The successful MENU/confirm path ran on this same thread: the one parked in the UX
       frame wait loop (libObj Semaphore::lock, infinite timeout). Remember it once. */
    if (!target && timeout == 0xffffffffu && caller == osd_libobj_base + 0x1027ac &&
        !__atomic_load_n(&ux_wait_tid, __ATOMIC_ACQUIRE))
        __atomic_store_n(&ux_wait_tid, (unsigned int)syscall(178), __ATOMIC_RELEASE);
    int logged = (target && count <= 16) || (frame_target && count <= 128);
    char text[192];
    if (logged) {
        unsigned long parent = 0;
        if (caller == osd_libobj_base + 0x1027ac) {
            /* Verified Semaphore::lock saves x29/x30 in a 16-byte frame before this call. */
            unsigned long frame = (unsigned long)__builtin_frame_address(0);
            unsigned long upper = *(unsigned long *)frame;
            if (!(upper & 15) && upper > frame && upper - frame < 4096)
                parent = *(unsigned long *)(upper + 8);
        }
        snprintf(text, sizeof text, "call=%u tid=%ld pid=%ld sem=%#x timeout=%#x caller=libObj+%#lx parent=%#lx",
                 count, syscall(178), (long)getpid(), id, timeout, caller-osd_libobj_base, parent);
        record(target ? "OSD_WAIT_ENTER " : "FRAME_SEM_WAIT_ENTER ", text);
        if (frame_target && count <= 2) {
            typedef int (*stat_t)(unsigned int, unsigned int *);
            stat_t stat_msgq = (stat_t)real_dlsym((void *)-1, "osal_stat_msgq");
            /* Query only queues already used by the completed first-frame path. */
            const unsigned int queues[] = {0x8280074d, 0x8280084d, 0x8288076c};
            if (stat_msgq) for (unsigned int i = 0; i < 3; ++i) {
                unsigned int state[4] = {0, 0, 0, 0};
                int status = stat_msgq(queues[i], state);
                snprintf(text, sizeof text, "wait_call=%u endpoint=%#x result=%d state=%u,%u,%u,%u",
                         count, queues[i], status, state[0], state[1], state[2], state[3]);
                record("OSD_KERNEL_QUEUE ", text);
            }
        }
    }
    int result = real_osd_wait_sem(id, timeout);
    if (logged) {
        snprintf(text, sizeof text, "call=%u sem=%#x result=%d", count, id, result);
        record(target ? "OSD_WAIT_RETURN " : "FRAME_SEM_WAIT_RETURN ", text);
    }
    /* Drive the original input callback from the thread that owns the UX wait loop. */
    if (frame_target && count == 129) record("FRAME_SEM_LOG_LIMIT ", "first 128 UI-thread waits logged");
    return result;
}
static int observe_osd_signal_sem(unsigned int id) {
    int result = real_osd_signal_sem(id);
    if (osd_libobj_base && id == *(unsigned int *)(osd_libobj_base + 0x2ebe68)) {
        unsigned int count = __atomic_add_fetch(&osd_signal_count, 1, __ATOMIC_RELAXED);
        if (count <= 16) {
            char text[128];
            snprintf(text, sizeof text, "call=%u tid=%ld sem=%#x result=%d", count, syscall(178), id, result);
            record("OSD_WAIT_SIGNAL ", text);
        }
    }
    return result;
}
static int observe_osd_set_entry(void *stream, const void *entry) {
    unsigned int count = __atomic_add_fetch(&osd_prepare_count, 1, __ATOMIC_RELAXED);
    if (count <= 64 && entry) {
        const unsigned char *p = entry;
        char text[224];
        snprintf(text, sizeof text, "call=%u target=%u width=%u height=%u rt=%#lx be=%#lx",
                 count, *(const unsigned short *)(p + 0x20),
                 *(const unsigned short *)(p + 0x24), *(const unsigned short *)(p + 0x26),
                 *(const unsigned long *)(p + 0x48), *(const unsigned long *)(p + 0x58));
        record("OSD_PREPARE ", text);
    }
    int result = real_osd_set_entry(stream, entry);
    if (count <= 64) {
        char text[80];
        snprintf(text, sizeof text, "call=%u result=%d", count, result);
        record("OSD_PREPARE_RETURN ", text);
    }
    return result;
}
static int observe_osd_pin_send(void *pin, unsigned int a1, unsigned int a2, unsigned int a3) {
    unsigned int count = __atomic_add_fetch(&osd_send_count, 1, __ATOMIC_RELAXED);
    if (count <= 64 && pin) {
        const unsigned int *p = pin;
        char text[160];
        snprintf(text, sizeof text, "call=%u dest=%#x source=%#x state=%u args=%#x,%#x,%#x",
                 count, p[7], p[11], p[12], a1, a2, a3);
        record("OSD_SEND ", text);
    }
    int result = real_osd_pin_send(pin, a1, a2, a3);
    if (count <= 64) {
        char text[80];
        snprintf(text, sizeof text, "call=%u result=%d", count, result);
        record("OSD_SEND_RETURN ", text);
    }
    if (count == 65) record("OSD_LOG_LIMIT ", "first 64 sends logged; later calls still forwarded");
    return result;
}
static void install_osd_observers(void *handle) {
    if (osd_libobj_base) return;
    void *anchor = real_dlsym(handle, "GRM_screenGetOnBitmap");
    real_osd_set_entry = real_dlsym(handle, "_ZN27C_DataflowInfra_StdData_OSD25SetEntry_OsdImageSizeInfoEP34C_DataflowInfra_Entry_OsdImageSize");
    real_osd_pin_send = real_dlsym(handle, "_ZN16DataflowInfraPin4SendEjjj");
    if (!anchor || !real_osd_set_entry || !real_osd_pin_send) {
        record("OSD_PROBES_FAILED ", "required exports unresolved");
        return;
    }
    unsigned long base = (unsigned long)anchor - 0xf8e94UL;
    /* JUMP_SLOT offsets verified with readelf on the original c0897d72 libObj.so. */
    if (mprotect((void *)(base + 0x27e000), 8192, 3) != 0) {
        record("OSD_PROBES_FAILED ", "GOT pages not writable");
        return;
    }
    *(unsigned long *)(base + 0x27ec98) = (unsigned long)observe_osd_set_entry;
    *(unsigned long *)(base + 0x27f528) = (unsigned long)observe_osd_pin_send;
    osd_libobj_base = base;
    real_osd_wait_sem = real_dlsym(handle, "osal_wai_sem_tmo");
    real_osd_signal_sem = real_dlsym(handle, "osal_sig_sem");
    if (real_osd_wait_sem && real_osd_signal_sem) {
        *(unsigned long *)(base + 0x27e1a0) = (unsigned long)observe_osd_wait_sem;
        *(unsigned long *)(base + 0x27f540) = (unsigned long)observe_osd_signal_sem;
        record("OSD_WAIT_PROBES_ARMED ", "VDT submit wait at libObj+0x100220 and matching semaphore signals");
    } else record("OSD_WAIT_PROBES_FAILED ", "OSAL semaphore exports unresolved");
    real_resource_open = real_dlsym(handle, "open");
    real_resource_fopen = real_dlsym(handle, "fopen");
    if (real_resource_open && real_resource_fopen) {
        *(unsigned long *)(base + 0x27e490) = (unsigned long)observe_resource_open;
        *(unsigned long *)(base + 0x27f040) = (unsigned long)observe_resource_fopen;
        record("RESOURCE_PROBES_ARMED ", "libObj image bank/database/font opens; errno and return values preserved");
    }
    unsigned long *decode_slot = (unsigned long *)(base + 0x277900);
    if (*decode_slot == base + 0x15a8b8 && mprotect((void *)(base + 0x277000), 4096, 3) == 0) {
        real_lz_decode = (unsigned long (*)(void *))*decode_slot;
        *decode_slot = (unsigned long)observe_lz_decode;
        record("RESOURCE_LZ_PROBE_ARMED ", "verified Lz77Decoder::decodeImpl vtable slot");
    } else record("RESOURCE_LZ_PROBE_FAILED ", "decoder slot did not match original implementation");
    char text[144];
    snprintf(text, sizeof text, "libObj=%#lx set_entry=+0x27ec98 pin_send=+0x27f528", base);
    record("OSD_PROBES_ARMED ", text);
}
int software_draw_initialize(int gpe) {
    if (!software_gpe) return real_draw_initialize ? real_draw_initialize(gpe) : 5;
    if (gpe != 0) return 5;
    if (raster_fd < 0) raster_fd = open("/dev/mem", 2);
    if (software_rgba4444) record("GPE_RGBA_MODEL ", "opt-in straight RGBA4444/source-over/nearest model; hardware pixel equivalence unverified");
    record("GPE_SOFTWARE_INIT ", raster_fd >= 0 ? "physical bitmap access ready; hardware FIFO unused" : "bitmap access unavailable");
    return raster_fd >= 0 ? 0 : 5;
}
int software_gperm_initialize(const void *object) {
    if (!software_gpe) return real_gperm_initialize ? real_gperm_initialize(object) : 5;
    return object ? software_draw_initialize(((const int *)object)[2]) : 5;
}
static int raster_completion(unsigned int sequence, unsigned int source, const unsigned char *callback_info) {
    void (*callback)(const void *) = *(void (**)(const void *))callback_info;
    struct { unsigned int sequence, reserved; unsigned long argument; } info =
        {sequence, 0, *(const unsigned long *)(callback_info + 8)};
    if (callback) callback(&info);
    if (source) { int status = 0; if (!real_draw_complete || !real_draw_complete(source, &status, sizeof status)) return 5; }
    return 0;
}
int software_fill_worker(int gpe, int core, unsigned int sequence, unsigned int source, const void *parameters) {
    if (!software_gpe) return real_worker_fill ? real_worker_fill(gpe, core, sequence, source, parameters) : 5;
    int previous_failure = raster_failed;
    raster_failed = 1;
    if (!parameters || gpe != 0 || core != 0 || raster_fd < 0) return 5;
    const unsigned int *p = parameters;
    unsigned long long address = *(const unsigned long long *)parameters;
    size_t bytes = ((size_t)p[3] + p[5]) * p[6] * (p[7] ? 4 : 2);
    if (address < 0x410000000ULL || address >= 0x500000000ULL || !bytes || bytes > 0x4000000 ||
        bytes > 0x500000000ULL - address) return 5;
    unsigned long base = address & ~4095ULL;
    size_t offset = address - base, length = (offset + bytes + 4095) & ~4095UL;
    if (pthread_mutex_lock(headless_raster_mutex)) return 5;
    void *mapped = mmap(0, length, 3, 1, raster_fd, base);
    if (mapped == (void *)-1) { pthread_mutex_unlock(headless_raster_mutex); return 5; }
    int result = gpe_uniform_fill((unsigned char *)mapped + offset, bytes, p);
    if (result && software_rgba4444) result = gpe_fill_rgba4444((unsigned char *)mapped + offset, bytes, p);
    if (munmap(mapped, length)) result = 5;
    if (pthread_mutex_unlock(headless_raster_mutex)) result = 5;
    char text[180];
    snprintf(text, sizeof text, "sequence=%u address=%#llx bytes=%lu width=%u height=%u format=%u result=%d",
             sequence, address, bytes, p[4], p[5], p[7], result);
    record("GPE_SOFTWARE_FILL ", text);
    if (result) { raster_failed = 1; return result; }
    const unsigned char *raw = parameters;
    result = raster_completion(sequence, source, raw + 0x28);
    raster_failed = result ? 1 : previous_failure;
    return result;
}
int software_blit_worker(int gpe, int core, unsigned int sequence, unsigned int source, const void *parameters) {
    if (!software_gpe) return real_worker_blit ? real_worker_blit(gpe, core, sequence, source, parameters) : 5;
    capture_gpe(1, gpe, core, parameters, 0x90);
    int previous_failure = raster_failed;
    raster_failed = 1;
    if (!parameters || gpe != 0 || core != 0 || raster_fd < 0) return 5;
    const unsigned char *raw = parameters;
    struct gpe_copy_plan plan;
    struct gpe_sprite_plan sprite;
    int use_sprite = 0;
    /* Non-null callbacks need the deferred command-5 FIFO; libObj's verified path uses NULL. */
    if (*(const unsigned long *)(raw + 0x80)) {
        record("GPE_SOFTWARE_UNSUPPORTED ", "deferred non-null callback is not implemented");
        return 5;
    }
    if (gpe_plan_copy(parameters, &plan)) {
        if (!software_rgba4444 || gpe_plan_sprite(parameters, &sprite)) {
            record("GPE_SOFTWARE_UNSUPPORTED ", "BitBlit outside supported copy or opt-in sprite subset");
            return 5;
        }
        plan = sprite.memory;
        use_sprite = 1;
    }
    if (!raw[0x7a] && !source) return 5;
    if (!plan.rows) {
        int result = raster_completion(sequence, source, raw + 0x80);
        raster_failed = result ? 1 : previous_failure;
        return result;
    }
    unsigned long dst_base = plan.destination & ~4095ULL, src_base = plan.source & ~4095ULL;
    unsigned long dst_offset = plan.destination - dst_base, src_offset = plan.source - src_base;
    unsigned long dst_length = (dst_offset + plan.destination_span + 4095) & ~4095UL;
    unsigned long src_length = (src_offset + plan.source_span + 4095) & ~4095UL;
    if (pthread_mutex_lock(headless_raster_mutex)) return 5;
    void *dst = mmap(0, dst_length, 3, 1, raster_fd, dst_base);
    if (dst == (void *)-1) { pthread_mutex_unlock(headless_raster_mutex); return 5; }
    void *src = mmap(0, src_length, 1, 1, raster_fd, src_base);
    if (src == (void *)-1) { munmap(dst, dst_length); pthread_mutex_unlock(headless_raster_mutex); return 5; }
    int result = use_sprite
        ? gpe_draw_sprite((unsigned char *)dst + dst_offset, plan.destination_span,
                          (const unsigned char *)src + src_offset, plan.source_span, &sprite)
        : gpe_copy_rows((unsigned char *)dst + dst_offset, plan.destination_span,
                        (const unsigned char *)src + src_offset, plan.source_span, &plan);
    if (munmap(src, src_length)) result = 5;
    if (munmap(dst, dst_length)) result = 5;
    if (pthread_mutex_unlock(headless_raster_mutex)) result = 5;
    char text[192];
    snprintf(text, sizeof text, "sequence=%u src=%#llx dst=%#llx rows=%u line=%lu result=%d",
             sequence, plan.source, plan.destination, plan.rows, plan.line, result);
    record(use_sprite ? "GPE_SOFTWARE_SPRITE_APPROX " : "GPE_SOFTWARE_COPY ", text);
    if (result) return result;
    result = raster_completion(sequence, source, raw + 0x80);
    raster_failed = result ? 1 : previous_failure;
    return result;
}
int software_flush_worker(int gpe, int core, unsigned int sequence, unsigned int source, const void *parameters) {
    if (!software_gpe) return real_worker_flush ? real_worker_flush(gpe, core, sequence, source, parameters) : 5;
    if (!parameters || gpe != 0 || core != 0 || raster_fd < 0 || raster_failed) return 5;
    /* The original worker FIFO has already executed all prior CPU operations. */
    record("GPE_SOFTWARE_FLUSH ", "prior raster writes finished; using original callback/SID completion format");
    return raster_completion(sequence, source, (const unsigned char *)parameters + 8);
}
int observe_gpe_fill(int gpe, int core, unsigned int *sequence, const void *parameters) {
    if (!real_gpe_fill) __builtin_trap();
    capture_gpe(0, gpe, core, parameters, 0x38);
    return real_gpe_fill(gpe, core, sequence, parameters);
}
int observe_gpe_blit(int gpe, int core, unsigned int *sequence, const void *parameters) {
    if (!real_gpe_blit) __builtin_trap();
    capture_gpe(1, gpe, core, parameters, 0x90);
    return real_gpe_blit(gpe, core, sequence, parameters);
}
void *dlsym(void *handle, const char *name) {
    if (!real_dlsym) initialize();
    void *symbol = real_dlsym(handle, name);
    record(symbol ? "RESOLVED " : "NO_SYMBOL ", name);
    if (symbol && same_name(name, "Application_System_Init")) {
        /* App dependencies can be local to this dlopen group and absent during our preload constructor. */
        sd_ack_create=real_dlsym(handle,"pthread_create");
        sd_ack_detach=real_dlsym(handle,"pthread_detach");
        start_headless_osd();
        real_application_init = symbol;
        appfw_base = (unsigned long)symbol - 0x1796918;
        start_live_key_worker();
        if (!getenv("MENU_OBSERVE_SELFTEST")) install_create_screen_sentinel(appfw_base);
        if (!getenv("MENU_OBSERVE_SELFTEST")) install_frame_observers(appfw_base);
        if (!getenv("MENU_OBSERVE_SELFTEST")) install_virtual_lens_hud_probes(appfw_base);
        if (!getenv("MENU_OBSERVE_SELFTEST")) install_apo_wake_probes(appfw_base);
        if (!getenv("MENU_OBSERVE_DISABLE_UX2_HOOK") && !getenv("MENU_OBSERVE_SELFTEST")) {
            unsigned int patched = patch_uxengine_init2(appfw_base);
            char text[96];
            snprintf(text, sizeof text, "result=%u appfw_base=%#lx wrapper=%#lx",
                     patched, appfw_base, (unsigned long)observe_uxengine_init2);
            record(patched == 1 ? "UX2_HOOK " : "UX2_HOOK_FAILED ", text);
        }
        return observe_application_init;
    }
    if (symbol && same_name(name, "udtr_ufp_init")) {
        real_updater_init = symbol;
        return observe_updater_init;
    }
    if (symbol && same_name(name, "udtr_ufp_exit")) {
        real_updater_exit = symbol;
        return observe_updater_exit;
    }
    if (symbol && same_name(name, "osal_dynamic_id")) {
        real_dynamic_id = symbol;
        return osal_dynamic_id;
    }
    if (symbol && same_name(name, "osal_reg_sync_msg_queue_cb")) {
        real_reg_sync = symbol;
        return osal_reg_sync_msg_queue_cb;
    }
    if (symbol && same_name(name, "osal_snd_msg")) {
        real_send_msg_raw = symbol;
        real_send_msg = symbol ? observed_send_msg : 0;
        return osal_snd_msg;
    }
    if (symbol && same_name(name, "osal_rcv_msg_tmo")) {
        real_rcv_msg_tmo = symbol;
        return osal_rcv_msg_tmo;
    }
    if (symbol && same_name(name, "u_osal_rcv_msg_tmo")) {
        real_u_rcv_msg_tmo = symbol;
        return u_osal_rcv_msg_tmo;
    }
    if (symbol && same_name(name, "osal_valloc_msg_wait")) {
        native_real_allocate_msg = symbol;
        real_allocate_msg = native_tracked_allocate_msg;
        return osal_valloc_msg_wait;
    }
    if (symbol && same_name(name, "osal_free_msg")) {
        real_free_msg = symbol;
        return osal_free_msg;
    }
    if (symbol && same_name(name, "osal_snd_sync_msg")) {
        real_send_sync = symbol;
        return osal_snd_sync_msg;
    }
    if (symbol && same_name(name, "osal_snd_sync_direct") && 0) {
        real_send_sync_direct = symbol;
    }
    if (symbol && same_name(name, "kikilog_set_notify_cb")) {
        real_kikilog_notify = symbol;
        return kikilog_set_notify_cb;
    }
    if (symbol && same_name(name, "_ZN5mpgpe13GpermFillRectENS_3GpeENS_7IntCoreEPjRKNS_13FillRectParamE")) {
        real_gpe_fill = symbol;
        return observe_gpe_fill;
    }
    if (symbol && same_name(name, "_ZN5mpgpe12GpermBitBlitENS_3GpeENS_7IntCoreEPjRKNS_12BitBlitParamE")) {
        real_gpe_blit = symbol;
        return observe_gpe_blit;
    }
    return symbol;
}
int pthread_attr_setschedpolicy(void *attr, int policy) {
    if (!real_attr_policy) initialize();
    (void)policy;
    return real_attr_policy(attr, 0);
}
int pthread_attr_setschedparam(void *attr, const void *parameter) {
    if (!real_attr_param) initialize();
    int normal_priority = 0;
    (void)parameter;
    return real_attr_param(attr, &normal_priority);
}
int pthread_setschedparam(pthread_t thread, int policy, const void *parameter) {
    if (!real_thread_param) initialize();
    int normal_priority = 0;
    (void)policy; (void)parameter;
    return real_thread_param(thread, 0, &normal_priority);
}
int sched_setscheduler(int pid, int policy, const void *parameter) {
    if (!real_scheduler) initialize();
    int normal_priority = 0;
    (void)policy; (void)parameter;
    return real_scheduler(pid, 0, &normal_priority);
}
