# ms.sh (sourced): programs that want Microsoft C, for the ports of PiXPSP1, with its SDK (obj/xp/sdk of a build tree, made by build/make-xpsdk.sh
# there) and the headers of a current Windows SDK, in the container of the compiler (Microsoft C under Wine). What they link is the SDK's: the
# C run-time is XP's msvcrt.dll, with xpcrt.lib for what it has not.
#   ms PORT COMMAND...      runs COMMAND (make, mostly) in the repository, mounted at /src; ms-in.sh is what it finds there
#   PIXP_BUILD_ARM32, PIXP_BUILD_ARM64   the build trees (default ~/pixp-build/work/RASPI, .../work64/RASPI); CJ=5: compiles at once
MSR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
ms() {
    local port=$1 A B; shift
    case $port in arm32) A=arm B=${PIXP_BUILD_ARM32:-$HOME/pixp-build/work/RASPI} ;; arm64) A=arm64 B=${PIXP_BUILD_ARM64:-$HOME/pixp-build/work64/RASPI} ;; *) echo "usage: build.sh [arm32] [arm64]"; return 2 ;; esac
    local SDK=$B/obj/xp/sdk MSVC=${MSVC_DIR:-$(readlink -f "$B/../../nt35")/msvc}
    [ -f "$SDK/lib/$A/xpcrt.lib" ] || { echo "no SDK for $port in $SDK (build/make-xpsdk.sh of PiXPSP1)"; return 1; }
    docker run --rm --network none -e A=$A -e PORT=$port -e CJ="${CJ:-5}" -e ERRS="${ERRS:-4}" -e LERRS="${LERRS:-40}" -v "$MSVC":/opt/msvc:ro -v "$SDK":/sdk:ro -v "$MSR":/src -w "/src/${MSD:-}" \
        -e OWN="$(id -u):$(id -g)" --entrypoint bash tenox7/msvc-arm32 /src/common/ms-in.sh "$@"
}
