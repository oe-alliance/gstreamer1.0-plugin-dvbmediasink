#ifndef _common_h
#define _common_h

/* configure sets it from the git revision, see configure.ac */
#ifndef PLUGIN_VERSION
#define PLUGIN_VERSION VERSION
#endif

#include <unistd.h>
#include <stdint.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <linux/dvb/audio.h>
#include <linux/dvb/video.h>
#include <fcntl.h>
#include <poll.h>
#include <stdio.h>

#include <time.h>
#include <sys/time.h>
#include <stdlib.h>


typedef struct queue_entry
{
	GstBuffer *buffer;
	struct queue_entry *next;
	size_t start;
	size_t end;
} queue_entry_t;

void queue_push(queue_entry_t **queue_base, GstBuffer *buffer, size_t start, size_t end);
void queue_pop(queue_entry_t **queue_base);
int queue_front(queue_entry_t **queue_base, GstBuffer **buffer, size_t *start, size_t *end);

void pes_set_pts(long long timestamp, unsigned char *pes_header);
void pes_set_payload_size(size_t size, unsigned char *pes_header);

void gst_sleepms(uint32_t msec);
void gst_sleepus(uint32_t usec);
gboolean get_dts_downmix_setting();
gboolean get_ac3_downmix_setting();
gboolean get_downmix_ready();
gboolean is_video_ready();

/* gint64 (*)(instance): the action signals get-decoder-time and get-video-codec.
 * GLib's generic marshaller keeps only the low 32 bits of a gint64 return value
 * on 32-bit ARM (an idle sink answered 0xffffffff instead of -1), so they get
 * this one, the code glib-genmarshal made for them. */
void dvbsink_marshal_INT64__VOID(GClosure *closure, GValue *return_value, guint n_param_values,
	const GValue *param_values, gpointer invocation_hint, gpointer marshal_data);
#endif
