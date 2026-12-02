/* Xbox 360 (libxenon): geen threads. Deze nep-pthread laat pthread_create mislukken, zodat de code
 * terugvalt op werk in de hoofdthread (nlstream, online spelen). Mutexen doen niets. */
#ifndef SGB_XENON_PTHREAD_H
#define SGB_XENON_PTHREAD_H

#define pthread_t sgb_pthread_t
#define pthread_mutex_t sgb_pthread_mutex_t
#define pthread_cond_t sgb_pthread_cond_t
#define pthread_attr_t sgb_pthread_attr_t
typedef int sgb_pthread_t;
typedef int sgb_pthread_mutex_t;
typedef int sgb_pthread_cond_t;
typedef int sgb_pthread_attr_t;

#define PTHREAD_MUTEX_INITIALIZER 0
#define PTHREAD_COND_INITIALIZER 0

static inline int pthread_create(sgb_pthread_t *t, const sgb_pthread_attr_t *a, void *(*f)(void *), void *arg) {
    (void)t; (void)a; (void)f; (void)arg;
    return 11;   /* EAGAIN */
}
static inline int pthread_detach(sgb_pthread_t t) { (void)t; return 0; }
static inline int pthread_mutex_lock(sgb_pthread_mutex_t *m) { (void)m; return 0; }
static inline int pthread_mutex_unlock(sgb_pthread_mutex_t *m) { (void)m; return 0; }
static inline int pthread_cond_wait(sgb_pthread_cond_t *c, sgb_pthread_mutex_t *m) { (void)c; (void)m; return 0; }
static inline int pthread_cond_signal(sgb_pthread_cond_t *c) { (void)c; return 0; }

#endif
