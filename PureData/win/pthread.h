/* The few pthread calls Pure Data makes, on Windows' own locks and threads. Written for Twinlane. */
#ifndef TWINLANE_PTHREAD_H
#define TWINLANE_PTHREAD_H
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#include <windows.h>
#include <process.h>
#include <time.h>
#include <stdlib.h>
#include <errno.h>

typedef SRWLOCK pthread_mutex_t; typedef CONDITION_VARIABLE pthread_cond_t; typedef int pthread_mutexattr_t, pthread_condattr_t, pthread_attr_t, pthread_rwlockattr_t;
typedef struct { SRWLOCK lock; volatile LONG writer; } pthread_rwlock_t;
typedef struct { HANDLE handle; DWORD id; } pthread_t;
#define PTHREAD_MUTEX_INITIALIZER SRWLOCK_INIT
#define PTHREAD_COND_INITIALIZER CONDITION_VARIABLE_INIT
#define PTHREAD_RWLOCK_INITIALIZER { SRWLOCK_INIT, 0 }

static __inline int pthread_mutex_init (pthread_mutex_t* m, const pthread_mutexattr_t* a) { (void) a; InitializeSRWLock (m); return 0; }
static __inline int pthread_mutex_destroy (pthread_mutex_t* m) { (void) m; return 0; }
static __inline int pthread_mutex_lock (pthread_mutex_t* m) { AcquireSRWLockExclusive (m); return 0; }
static __inline int pthread_mutex_trylock (pthread_mutex_t* m) { return TryAcquireSRWLockExclusive (m) ? 0 : EBUSY; }
static __inline int pthread_mutex_unlock (pthread_mutex_t* m) { ReleaseSRWLockExclusive (m); return 0; }

static __inline int pthread_cond_init (pthread_cond_t* c, const pthread_condattr_t* a) { (void) a; InitializeConditionVariable (c); return 0; }
static __inline int pthread_cond_destroy (pthread_cond_t* c) { (void) c; return 0; }
static __inline int pthread_cond_signal (pthread_cond_t* c) { WakeConditionVariable (c); return 0; }
static __inline int pthread_cond_broadcast (pthread_cond_t* c) { WakeAllConditionVariable (c); return 0; }
static __inline int pthread_cond_wait (pthread_cond_t* c, pthread_mutex_t* m) { return SleepConditionVariableSRW (c, m, INFINITE, 0) ? 0 : EINVAL; }
static __inline int pthread_cond_timedwait (pthread_cond_t* c, pthread_mutex_t* m, const struct timespec* until)
{
    struct timespec now; long long ms; timespec_get (&now, TIME_UTC);
    ms = (long long) (until->tv_sec - now.tv_sec) * 1000 + (until->tv_nsec - now.tv_nsec) / 1000000; if (ms < 0) ms = 0;
    return SleepConditionVariableSRW (c, m, (DWORD) ms, 0) ? 0 : ETIMEDOUT;
}

static __inline int pthread_rwlock_init (pthread_rwlock_t* l, const pthread_rwlockattr_t* a) { (void) a; InitializeSRWLock (&l->lock); l->writer = 0; return 0; }
static __inline int pthread_rwlock_destroy (pthread_rwlock_t* l) { (void) l; return 0; }
static __inline int pthread_rwlock_rdlock (pthread_rwlock_t* l) { AcquireSRWLockShared (&l->lock); return 0; }
static __inline int pthread_rwlock_tryrdlock (pthread_rwlock_t* l) { return TryAcquireSRWLockShared (&l->lock) ? 0 : EBUSY; }
static __inline int pthread_rwlock_wrlock (pthread_rwlock_t* l) { AcquireSRWLockExclusive (&l->lock); l->writer = 1; return 0; }
static __inline int pthread_rwlock_trywrlock (pthread_rwlock_t* l) { if (! TryAcquireSRWLockExclusive (&l->lock)) return EBUSY; l->writer = 1; return 0; }
static __inline int pthread_rwlock_unlock (pthread_rwlock_t* l) { if (l->writer) { l->writer = 0; ReleaseSRWLockExclusive (&l->lock); } else ReleaseSRWLockShared (&l->lock); return 0; }

typedef struct { void* (*run) (void*); void* arg; } tl_thread_start;
static unsigned __stdcall tl_thread_main (void* p) { tl_thread_start s = *(tl_thread_start*) p; free (p); s.run (s.arg); return 0; }
static __inline int pthread_create (pthread_t* t, const pthread_attr_t* a, void* (*run) (void*), void* arg)
{
    tl_thread_start* s = (tl_thread_start*) malloc (sizeof (*s)); unsigned id = 0; (void) a; if (! s) return ENOMEM; s->run = run; s->arg = arg;
    t->handle = (HANDLE) _beginthreadex (NULL, 0, tl_thread_main, s, 0, &id); t->id = id; if (! t->handle) { free (s); return EAGAIN; } return 0;
}
static __inline int pthread_join (pthread_t t, void** result) { WaitForSingleObject (t.handle, INFINITE); CloseHandle (t.handle); if (result) *result = NULL; return 0; }
static __inline int pthread_detach (pthread_t t) { CloseHandle (t.handle); return 0; }
static __inline pthread_t pthread_self (void) { pthread_t t; t.handle = GetCurrentThread(); t.id = GetCurrentThreadId(); return t; }
static __inline int pthread_equal (pthread_t a, pthread_t b) { return a.id == b.id; }
#endif
