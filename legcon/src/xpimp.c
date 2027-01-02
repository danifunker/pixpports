/* xpimp.c: the functions legcon's crates import by name that Windows XP has not got: for each the import's pointer, which
   the linker takes in place of an import library's, and the function (linked as an object, ahead of the libraries) */
#include <winsock2.h>
#include <windows.h>

static LONG WINAPI gen_random(void *alg, UCHAR *buf, ULONG n, ULONG flags)
{
    static BOOLEAN (WINAPI *volatile gen)(void *, ULONG);   /* RtlGenRandom (by name: nt4compat has one too) */
    (void)alg; (void)flags;
    if (!gen) gen = (BOOLEAN (WINAPI *)(void *, ULONG))GetProcAddress(LoadLibraryA("advapi32.dll"), "SystemFunction036");
    return gen && gen(buf, n) ? 0 : (LONG)0xC0000001;
}
void *__imp_BCryptGenRandom = (void *)gen_random;

typedef struct { SOCKET fd; SHORT events, revents; } POLLFD_;
#define IN_ 0x300   /* POLLRDNORM | POLLRDBAND */
#define OUT_ 0x10   /* POLLWRNORM */
#define ERR_ 1
static int WSAAPI poll_(POLLFD_ *p, ULONG n, INT ms)
{
    fd_set r, w, e;
    struct timeval t;
    ULONG i;
    int any = 0, got;
    FD_ZERO(&r); FD_ZERO(&w); FD_ZERO(&e);
    if (n > FD_SETSIZE) { WSASetLastError(WSAEINVAL); return SOCKET_ERROR; }
    for (i = 0; i < n; i++) {
        p[i].revents = 0;
        if (p[i].fd == INVALID_SOCKET) continue;
        any = 1;
        if (p[i].events & IN_) FD_SET(p[i].fd, &r);
        if (p[i].events & OUT_) FD_SET(p[i].fd, &w);
        FD_SET(p[i].fd, &e);
    }
    if (!any) { Sleep(ms); return 0; }
    t.tv_sec = ms / 1000; t.tv_usec = ms % 1000 * 1000;
    got = select(0, &r, &w, &e, ms < 0 ? NULL : &t);
    if (got <= 0) return got;
    for (got = 0, i = 0; i < n; i++) {
        if (p[i].fd == INVALID_SOCKET) continue;
        if (FD_ISSET(p[i].fd, &r)) p[i].revents |= p[i].events & IN_;
        if (FD_ISSET(p[i].fd, &w)) p[i].revents |= OUT_;
        if (FD_ISSET(p[i].fd, &e)) p[i].revents |= ERR_;    /* (a connection refused) */
        got += p[i].revents != 0;
    }
    return got;
}
void *__imp_WSAPoll = (void *)poll_;

/* (with no control data, which the callers here have none of, it is WSASendTo) */
typedef struct { struct sockaddr *name; INT namelen; WSABUF *bufs; DWORD count; WSABUF control; DWORD flags; } MSG_;
static int WSAAPI send_msg(SOCKET s, MSG_ *m, DWORD flags, DWORD *sent, WSAOVERLAPPED *o, LPWSAOVERLAPPED_COMPLETION_ROUTINE done)
{ return WSASendTo(s, m->bufs, m->count, sent, flags, m->name, m->namelen, o, done); }
void *__imp_WSASendMsg = (void *)send_msg;

/* chrono: the rules of a year. XP keeps one set, for every year */
static BOOL WINAPI zone_for_year(USHORT year, void *dynamic, TIME_ZONE_INFORMATION *out)
{ (void)year; (void)dynamic; return GetTimeZoneInformation(out) != TIME_ZONE_ID_INVALID; }
void *__imp_GetTimeZoneInformationForYear = (void *)zone_for_year;
