# curl for PiXPSP1

curl 8.24.0 for both ports of PiXPSP1 (Windows XP SP1 on the Raspberry Pi), 32-bit ARM and ARM64, with a TLS library of its
own: TLS 1.3 and 1.2, where XP's own stops at TLS 1.0. HTTP/2, FTP, mail, WebSocket and the rest of curl's protocols are
in it; HTTP/3, SCP/SFTP, IDN, Kerberos and NTLM are not. An unofficial build, not from the curl project.

`curl-ca-bundle.crt`, the list of certificate authorities (Mozilla's, from curl.se), has to stay beside `curl.exe`. There is no
installer: put the directory where you like, and in the PATH if you want.

It has Mbed TLS 3.6.8, nghttp2 1.72.0 and zlib 1.3.1. Licences: `licenses/`.

## Building

    ./build.sh                  # both ports: out/<port>/curl, and libraries for other ports in out/<port>/lib

It needs [ruststdwinnt4](https://github.com/danifunker/ruststdwinnt4) beside this repository (its `tools/x86/nt4-gcc`: clang with
the headers of Windows XP), and clang 18. The sources are fetched once, each checked by its SHA-256.

`../common/nt4cc.sh` is the build that this and the other programs made so share. What Windows XP lacks for more than one of them
(slim locks, condition variables, newer C functions, mathematics) is in
[`crt/xp`](https://github.com/danifunker/ruststdwinnt4/tree/main/crt/xp) of ruststdwinnt4, with its tests.

## Runs

In QEMU on both ports (2027-01-01), not on a real board: HTTP/2 over TLS 1.3, TLS 1.2, a certificate that is out of date, one
that is self-signed and one for another host (all three refused), and five times two files at once, identical. Not tried: the
other protocols.
