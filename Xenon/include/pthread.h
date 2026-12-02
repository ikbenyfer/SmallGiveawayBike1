/* Xbox 360 (libxenon): geen threads. Deze nep-pthread laat pthread_create mislukken, zodat de code
 * terugvalt op werk in de hoofdthread (nlstream, online spelen). Mutexen doen niets.
 * De types (pthread_t, pthread_mutex_t, ...) komen uit newlib (sys/types.h). */
#ifndef SGB_XENON_PTHREAD_H
#define SGB_XENON_PTHREAD_H

#include <sys/types.h>

#ifndef PTHREAD_MUTEX_INITIALIZER
#define PTHREAD_MUTEX_INITIALIZER 0
#endif
#ifndef PTHREAD_COND_INITIALIZER
#define PTHREAD_COND_INITIALIZER 0
#endif

static inline int pthread_create(pthread_t *t, const pthread_attr_t *a, void *(*f)(void *), void *arg) {
    (void)t; (void)a; (void)f; (void)arg;
    return 11;   /* EAGAIN */
}
static inline int pthread_detach(pthread_t t) { (void)t; return 0; }
static inline int pthread_mutex_lock(pthread_mutex_t *m) { (void)m; return 0; }
static inline int pthread_mutex_unlock(pthread_mutex_t *m) { (void)m; return 0; }
static inline int pthread_cond_wait(pthread_cond_t *c, pthread_mutex_t *m) { (void)c; (void)m; return 0; }
static inline int pthread_cond_signal(pthread_cond_t *c) { (void)c; return 0; }

#endif
