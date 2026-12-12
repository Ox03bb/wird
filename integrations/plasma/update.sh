#!/usr/bin/env bash
set -Eeuo pipefail

script_dir="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
source "$script_dir/common.sh"
wird_plasma_init

usage() {
    cat <<'EOF'
Usage: update.sh

Builds the current Wird sources, updates the installed QML modules and daemon,
and upgrades the Plasma applet package.

Environment:
  WIRD_PLASMA_PREFIX  Private runtime directory
                      (default: ~/.local/opt/wird-plasma)
  BUILD_DIR           CMake build directory
                      (default: ${XDG_CACHE_HOME:-~/.cache}/wird/plasma-build)
EOF
}

if (($#)); then
    if [[ "$#" == 1 && "$1" == "--help" ]]; then
        usage
        exit 0
    fi
    printf 'Error: update.sh does not accept these arguments: %s\n' "$*" >&2
    usage >&2
    exit 2
fi

wird_plasma_require_environment
wird_plasma_require_install_marker
wird_plasma_check_environment_file
if wird_plasma_package_is_installed; then
    wird_plasma_verify_installed_applet
else
    package_status=$?
    if (( package_status != 1 )); then
        exit "$package_status"
    fi
fi

trap 'wird_plasma_cleanup_package' EXIT
wird_plasma_prepare_package
case "${WIRD_INSTALL_METHOD:-build}" in
    build)
        wird_plasma_require_build_tools
        wird_plasma_build_and_install_runtime
        ;;
    release)
        source "$script_dir/../release.sh"
        wird_install_release_runtime plasma "$install_prefix"
        ;;
    *)
        printf 'Error: unknown installation method: %s\n' "$WIRD_INSTALL_METHOD" >&2
        exit 2
        ;;
esac
wird_plasma_check_runtime
wird_plasma_write_environment_file
if wird_plasma_package_is_installed; then
    kpackagetool6 --type Plasma/Applet --upgrade "$package_dir"
else
    package_status=$?
    if (( package_status != 1 )); then
        exit "$package_status"
    fi
    kpackagetool6 --type Plasma/Applet --install "$package_dir"
fi

printf 'Wird Plasma was updated. Log out and back in to reload the Plasma session.\n'
