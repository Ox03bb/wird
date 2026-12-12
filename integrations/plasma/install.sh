#!/usr/bin/env bash
set -Eeuo pipefail

script_dir="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
source "$script_dir/common.sh"
wird_plasma_init

usage() {
    cat <<'EOF'
Usage: install.sh

Builds Wird's Plasma runtime, installs the applet for the current user, and
adds its QML modules to the Plasma session import path.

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
    printf 'Error: install.sh does not accept these arguments: %s\n' "$*" >&2
    usage >&2
    exit 2
fi

wird_plasma_require_environment

if [[ -e "$install_prefix" || -L "$install_prefix" ]]; then
    if ! wird_plasma_check_install_marker; then
        printf 'Error: install directory already exists and is not owned by this integration: %s\n' \
            "$install_prefix" >&2
        exit 1
    fi
fi

wird_plasma_check_environment_file
if wird_plasma_package_is_installed; then
    wird_plasma_verify_installed_applet
    upgrade_applet=1
else
    package_status=$?
    if (( package_status != 1 )); then
        exit "$package_status"
    fi
    upgrade_applet=0
fi
if [[ ! -f "$applet_dir/metadata.json" || ! -f "$applet_dir/contents/ui/main.qml" ]]; then
    printf 'Error: Plasma applet package is incomplete in %s.\n' "$applet_dir" >&2
    exit 1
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
wird_plasma_write_install_marker
wird_plasma_write_environment_file
if (( upgrade_applet )); then
    kpackagetool6 --type Plasma/Applet --upgrade "$package_dir"
else
    kpackagetool6 --type Plasma/Applet --install "$package_dir"
fi

printf 'Wird is installed for this user and registered as a Plasma widget.\n'
printf 'Log out and back in to load the QML import path in plasmashell.\n'
