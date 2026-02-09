#include "trace.h"
#include <stdarg.h>
#include <stdlib.h>
#include "iringbuf.h"

static FILE *itrace_fp = NULL;
static FILE *mtrace_fp = NULL;
static FILE *ftrace_fp = NULL;

void trace_init(void) {
  if (!itrace_fp) itrace_fp = fopen("itrace.log", "a");
  if (!mtrace_fp) mtrace_fp = fopen("mtrace.log", "a");
  if (!ftrace_fp) ftrace_fp = fopen("ftrace.log", "a");
}

void trace_close(void) {
  if (itrace_fp) { fclose(itrace_fp); itrace_fp = NULL; }
  if (mtrace_fp) { fclose(mtrace_fp); mtrace_fp = NULL; }
  if (ftrace_fp) { fclose(ftrace_fp); ftrace_fp = NULL; }
  iringbuf_close();
}

static void vwrite_fp(FILE **fpp, const char *fmt, va_list ap) {
  if (!*fpp) {
    /* fallback to stdout if not opened */
    vfprintf(stdout, fmt, ap);
    fflush(stdout);
    return;
  }
  vfprintf(*fpp, fmt, ap);
  fflush(*fpp);
}

void itrace_log(const char *fmt, ...) {
  va_list ap; va_start(ap, fmt); vwrite_fp(&itrace_fp, fmt, ap); va_end(ap);
}

void mtrace_log(const char *fmt, ...) {
  va_list ap; va_start(ap, fmt); vwrite_fp(&mtrace_fp, fmt, ap); va_end(ap);
}

void ftrace_log(const char *fmt, ...) {
  va_list ap; va_start(ap, fmt); vwrite_fp(&ftrace_fp, fmt, ap); va_end(ap);
}
