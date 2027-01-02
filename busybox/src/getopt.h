/* getopt.h: MinGW has one; the functions are in BusyBox own build (getopt_long of ../common) */
#ifndef PIXP_GETOPT_H
#define PIXP_GETOPT_H
extern char *optarg; extern int optind, opterr, optopt, optreset;
struct option { const char *name; int has_arg; int *flag; int val; };
#define no_argument 0
#define required_argument 1
#define optional_argument 2
int getopt(int argc, char *const *argv, const char *opts);
int getopt_long(int argc, char *const *argv, const char *opts, const struct option *longopts, int *index);
#define getopt_long_only getopt_long     /* (for nbd-client alone) */
#endif
