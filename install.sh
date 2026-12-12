#!/usr/bin/env bash
set -Eeuo pipefail

script_dir="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"

usage() {
    cat <<'EOF'
Usage: ./install.sh

Interactively installs, updates, or uninstalls Wird for KDE Plasma 6 or a
Quickshell configuration for the current user. Do not run this installer
with sudo.
EOF
}

if (($#)); then
    if [[ "$#" == 1 && "$1" == "--help" ]]; then
        usage
        exit 0
    fi
    printf 'Error: this installer does not accept arguments: %s\n' "$*" >&2
    usage >&2
    exit 2
fi

if [[ ! -t 0 ]]; then
    printf 'Error: the installer needs an interactive terminal.\n' >&2
    exit 1
fi
if (( EUID == 0 )); then
    printf 'Error: run this installer as your desktop user, not as root.\n' >&2
    exit 1
fi

printf 'Wird installer (current user)\n\n'
printf '  1) Install\n'
printf '  2) Update\n'
printf '  3) Uninstall\n'
printf '  4) Cancel\n'

while true; do
    printf '\nChoose an operation [1-4]: '
    if ! read -r choice; then
        printf '\nError: could not read your selection.\n' >&2
        exit 1
    fi
    case "$choice" in
        1)
            operation=install
            ;;
        2)
            operation=update
            ;;
        3)
            operation=uninstall
            ;;
        4)
            printf 'Installation cancelled.\n'
            exit 0
            ;;
        *)
            printf 'Please enter a number from 1 to 4.\n'
            ;;
    esac
    if [[ -n "${operation:-}" ]]; then
        break
    fi
done

install_method=build
if [[ "$operation" != "uninstall" ]]; then
    printf '\nChoose an installation method:\n'
    printf '  1) Install prebuilt files from the latest GitHub release\n'
    printf '  2) Build manually from source (current method)\n'
    while true; do
        printf '\nChoose a method [1-2]: '
        if ! read -r choice; then
            printf '\nError: could not read your selection.\n' >&2
            exit 1
        fi
        case "$choice" in
            1)
                install_method=release
                break
                ;;
            2)
                install_method=build
                break
                ;;
            *)
                printf 'Please enter 1 or 2.\n'
                ;;
        esac
    done
fi

printf '\nChoose a platform:\n'
printf '  1) KDE Plasma 6\n'
printf '  2) Quickshell\n'
printf '  3) Cancel\n'
while true; do
    printf '\nChoose a platform [1-3]: '
    if ! read -r choice; then
        printf '\nError: could not read your selection.\n' >&2
        exit 1
    fi
    case "$choice" in
        1)
            platform=plasma
            break
            ;;
        2)
            platform=quickshell
            break
            ;;
        3)
            printf 'Operation cancelled.\n'
            exit 0
            ;;
        *)
            printf 'Please enter 1, 2, or 3.\n'
            ;;
    esac
done

if [[ "$install_method" == "release" ]]; then
    source "$script_dir/integrations/release.sh"
    wird_check_release_runtime_asset "$platform"
fi

if [[ "$platform" == "plasma" ]]; then
    WIRD_INSTALL_METHOD="$install_method" \
        exec bash "$script_dir/integrations/plasma/$operation.sh"
fi

quickshell_root="${XDG_CONFIG_HOME:-$HOME/.config}/quickshell"
configs=()
if [[ -d "$quickshell_root" ]]; then
    while IFS= read -r -d '' config_dir; do
        config_name="${config_dir##*/}"
        case "${config_name,,}" in
            *backup*|*back-up*|*.bak|*~)
                continue
                ;;
        esac
        if [[ -f "$config_dir/shell.qml" ]]; then
            configs+=("$config_dir")
        fi
    done < <(find "$quickshell_root" -mindepth 1 -maxdepth 1 -type d -print0 | sort -z)
fi

if ((${#configs[@]} == 1)); then
    config_dir="${configs[0]}"
    printf '\nUsing the Quickshell configuration found at:\n  %s\n' "$config_dir"
elif ((${#configs[@]} > 1)); then
    printf '\nFound multiple Quickshell configurations:\n'
    for index in "${!configs[@]}"; do
        printf '  %d) %s\n' "$((index + 1))" "${configs[$index]}"
    done
    while true; do
        printf 'Choose a configuration [1-%d]: ' "${#configs[@]}"
        if ! read -r choice; then
            printf '\nError: could not read your selection.\n' >&2
            exit 1
        fi
        if [[ "$choice" =~ ^[0-9]+$ ]] \
            && (( choice >= 1 && choice <= ${#configs[@]} )); then
            config_dir="${configs[$((choice - 1))]}"
            break
        fi
        printf 'Please enter a number from 1 to %d.\n' "${#configs[@]}"
    done
else
    printf '\nNo Quickshell configuration with shell.qml was found under:\n  %s\n' \
        "$quickshell_root"
    while true; do
        printf 'Enter the full path to your Quickshell configuration (or q to cancel): '
        if ! read -r config_dir; then
            printf '\nError: could not read the configuration path.\n' >&2
            exit 1
        fi
        if [[ "$config_dir" == "q" || "$config_dir" == "Q" ]]; then
            printf 'Installation cancelled.\n'
            exit 0
        fi
        case "$config_dir" in
            "~")
                config_dir="$HOME"
                ;;
            "~/"*)
                config_dir="$HOME/${config_dir#~/}"
                ;;
        esac
        if [[ -d "$config_dir" && -f "$config_dir/shell.qml" ]]; then
            break
        fi
        printf 'That folder does not contain a shell.qml file. Try again, or enter q to cancel.\n'
    done
fi

config_dir="$(cd -- "$config_dir" && pwd -P)"
END4_CONFIG_DIR="$config_dir" WIRD_INSTALL_METHOD="$install_method" \
    bash "$script_dir/integrations/quickshell/$operation.sh"
