/* getopt.c: getopt and getopt_long as in the GNU C library (MinGW has them, Microsoft's C library has not): arguments
   that are no options move to the end, unless the letters begin with '+' (they end the options) or '-' (each is
   returned, as the argument of an option 1); optind = 0 begins again */
#include <stdio.h>
#include <string.h>
#include <getopt.h>
char *optarg; int optind = 1, opterr = 1, optopt = '?';
static char *next; static int first, last;     /* the arguments passed over: first to last - 1 */
static void move(char **v)  /* those passed over go behind the options just read */
{
    while (last < optind) { char *t = v[last]; int i; for (i = last; i > first; i--) v[i] = v[i - 1]; v[first++] = t; last++; }
}
int getopt_long(int argc, char *const *argv, const char *opts, const struct option *lo, int *index)
{
    char **v = (char **)argv; const char *p; int c, order, colon;
    optarg = NULL;
    if (optind == 0) { optind = 1; next = NULL; first = last = 1; }
    if (!first) first = last = optind;
    order = *opts == '+' ? 1 : *opts == '-' ? 2 : 0; if (*opts == '+' || *opts == '-') opts++;
    colon = *opts == ':';
    if (!next || !*next) {
        next = NULL;
        if (last > optind) last = optind;
        if (first > optind) first = optind;
        if (first != last && last != optind) move(v); else if (last != optind) first = last = optind;
        if (!order) { while (optind < argc && (v[optind][0] != '-' || !v[optind][1])) optind++; last = optind; }
        if (optind < argc && !strcmp(v[optind], "--")) {
            optind++; if (first != last) move(v); else first = optind;
            last = argc; optind = argc;
        }
        if (optind >= argc) { if (first != last) optind = first; return -1; }
        if (v[optind][0] != '-' || !v[optind][1]) { if (order == 1) return -1; optarg = v[optind++]; return 1; }
        next = v[optind] + 1;
        if (lo && *next == '-') {
            const struct option *o, *f = NULL; size_t n = strcspn(++next, "="); int exact = 0, many = 0;
            for (o = lo; o->name; o++) if (!strncmp(o->name, next, n)) {
                if (strlen(o->name) == n) { f = o; exact = 1; break; }
                if (!f) f = o; else if (f->has_arg != o->has_arg || f->flag != o->flag || f->val != o->val) many = 1;
            }
            p = next[n] ? next + n + 1 : NULL; optind++;
            if (!f || (many && !exact)) { if (opterr && !colon) fprintf(stderr, "%s: %s option '--%s'\n", v[0], f ? "ambiguous" : "unrecognized", next); next = NULL; optopt = 0; return '?'; }
            next = NULL;
            if (p) { if (!f->has_arg) { if (opterr) fprintf(stderr, "%s: option '--%s' doesn't allow an argument\n", v[0], f->name); optopt = f->val; return '?'; } optarg = (char *)p; }
            else if (f->has_arg == 1) {
                if (optind < argc) optarg = v[optind++];
                else { if (opterr && !colon) fprintf(stderr, "%s: option '--%s' requires an argument\n", v[0], f->name); optopt = f->val; return colon ? ':' : '?'; }
            }
            if (index) *index = (int)(f - lo);
            if (f->flag) { *f->flag = f->val; return 0; }
            return f->val;
        }
    }
    c = (unsigned char)*next++; p = c == ':' || c == ';' ? NULL : strchr(opts, c);
    if (!*next) optind++;
    if (!p) { if (opterr && !colon) fprintf(stderr, "%s: invalid option -- '%c'\n", v[0], c); optopt = c; return '?'; }
    if (p[1] == ':') {
        if (*next) { optarg = next; optind++; }
        else if (p[2] != ':') {
            if (optind < argc) optarg = v[optind++];
            else { if (opterr && !colon) fprintf(stderr, "%s: option requires an argument -- '%c'\n", v[0], c); optopt = c; c = colon ? ':' : '?'; }
        }
        next = NULL;
    }
    return c;
}
int getopt(int argc, char *const *argv, const char *opts) { return getopt_long(argc, argv, opts, NULL, NULL); }
