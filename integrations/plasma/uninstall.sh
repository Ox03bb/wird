#!/usr/bin/env bash
set -Eeuo pipefail

script_dir="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
source "$script_dir/common.sh"
wird_plasma_init

usage() {
    cat <<'EOF'
Usage: uninstall.sh

Removes the current user's Wird Plasma widget, its private runtime, and its
managed Plasma QML import-path file. Reading progress and settings are kept.

Environment:
  WIRD_PLASMA_PREFIX  Private runtime directory
                      (default: ~/.local/opt/wird-plasma)
EOF
}

if (($#)); then
    if [[ "$#" == 1 && "$1" == "--help" ]]; then
        usage
        exit 0
    fi
    printf 'Error: uninstall.sh does not accept these arguments: %s\n' "$*" >&2
    usage >&2
    exit 2
fi

wird_plasma_require_environment
wird_plasma_check_environment_file

if wird_plasma_package_is_installed; then
    wird_plasma_verify_installed_applet
    kpackagetool6 --type Plasma/Applet --remove "$applet_id"
else
    package_status=$?
    if (( package_status != 1 )); then
        exit "$package_status"
    fi
    printf 'The Plasma widget package is already absent; removing its runtime.\n'
fi

if wird_plasma_check_install_marker; then
    if [[ -e "$env_file" ]]; then
        rm -- "$env_file"
    fi
    rm -rf -- "$install_prefix"
elif [[ -e "$install_prefix" || -L "$install_prefix" ]]; then
    printf 'The applet was removed, but the unverified runtime directory was left untouched: %s\n' \
        "$install_prefix"
else
    printf 'The applet was removed; no verified runtime directory was present.\n'
fi

printf 'Wird Plasma was removed. Log out and back in to reload the Plasma session.\n'
