#!/usr/bin/env bash
set -Eeuo pipefail

script_dir="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
project_root="$(cd -- "$script_dir/../.." && pwd)"
quickshell_config_name="${QUICKSHELL_CONFIG_NAME:-end4-pC}"

usage() {
    cat <<'EOF'
Usage: update.sh [-c NAME | --config-name NAME]

Builds and installs changed Wird files into an existing end-4pC Quickshell integration.
It does not modify the Quickshell configuration or create a config backup.

Options:
  -c, --config-name NAME  Quickshell config folder name

Environment:
  QUICKSHELL_CONFIG_NAME  Quickshell config folder name
                          (default: end4-pC; overridden by -c)
  END4_CONFIG_DIR         Full config directory path (overrides the folder name)
  BUILD_DIR               CMake build directory
                          (default: ${XDG_CACHE_HOME:-~/.cache}/wird/<folder-name>-build)
EOF
}

while (($#)); do
    case "$1" in
        -c|--config-name)
            if [[ $# -lt 2 || -z "${2:-}" ]]; then
                printf 'Error: %s requires a folder name.\n' "$1" >&2
                usage >&2
                exit 2
            fi
            quickshell_config_name="$2"
            shift 2
            ;;
        -h|--help)
            usage
            exit 0
            ;;
        *)
            printf 'Error: unknown option: %s\n' "$1" >&2
            usage >&2
            exit 2
            ;;
    esac
done

if [[ "$quickshell_config_name" == */* || "$quickshell_config_name" == "." || "$quickshell_config_name" == ".." ]]; then
    printf 'Error: config name must be a folder name, not a path.\n' >&2
    exit 2
fi

config_dir="${END4_CONFIG_DIR:-${HOME}/.config/quickshell/${quickshell_config_name}}"
build_dir="${BUILD_DIR:-${XDG_CACHE_HOME:-$HOME/.cache}/wird/${quickshell_config_name}-build}"
install_prefix="$config_dir/modules/ii/background/wird-runtime"
daemon_path="$install_prefix/libexec/wird/wird-daemon"
qml_import_path="$install_prefix/lib/qt6/qml"
install_marker="$install_prefix/.wird-end4pc-install"
shell_file="$config_dir/shell.qml"
widget_file="$config_dir/modules/ii/background/widgets/WirdDailyWidget.qml"
config_file="$config_dir/modules/common/Config.qml"

if [[ "$(uname -s)" != "Linux" ]]; then
    printf 'Error: this integration requires Linux.\n' >&2
    exit 1
fi
if [[ ! -f "$install_marker" ]] \
    || [[ "$(cat "$install_marker")" != "wird-end4pC-runtime-v1" ]]; then
    printf 'Error: Wird is not installed in %s; run install.sh first.\n' "$config_dir" >&2
    exit 1
fi
if [[ ! -f "$shell_file" || ! -x "$daemon_path" \
    || ! -f "$qml_import_path/WirdClient/qmldir" \
    || ! -f "$qml_import_path/WirdUI/qmldir" \
    || ! -f "$widget_file" || ! -f "$config_file" ]]; then
    printf 'Error: Wird installation is incomplete in %s; run install.sh to repair it.\n' "$config_dir" >&2
    exit 1
fi
if ! grep -Fq "WIRD_DAEMON_PATH=$daemon_path" "$shell_file" \
    || ! grep -Fq "QML_IMPORT_PATH=$qml_import_path" "$shell_file" \
    || ! grep -Fq 'ResizeHandler {' "$widget_file" \
    || ! grep -Fq 'property real width: 420' "$config_file" \
    || ! grep -Fq 'property real height: 680' "$config_file"; then
    printf 'Error: Quickshell config does not match the installed Wird integration.\n' >&2
    printf 'Run install.sh to repair or upgrade the integration.\n' >&2
    exit 1
fi

case "${WIRD_INSTALL_METHOD:-build}" in
    build)
        if ! command -v cmake >/dev/null 2>&1; then
            printf 'Error: required command not found: cmake\n' >&2
            exit 1
        fi
        cmake -S "$project_root" -B "$build_dir" \
            -DCMAKE_INSTALL_PREFIX="$install_prefix" \
            -DCMAKE_INSTALL_LIBDIR=lib \
            -DCMAKE_INSTALL_LIBEXECDIR=libexec \
            -DBUILD_APP=OFF \
            -DBUILD_DAEMON=ON \
            -DBUILD_CLIENT=ON \
            -DBUILD_WIDGET=ON \
            -DWIRD_BUILD_TESTS=OFF
        cmake --build "$build_dir" --parallel
        cmake --install "$build_dir"
        ;;
    release)
        source "$script_dir/../release.sh"
        wird_install_release_runtime quickshell "$install_prefix"
        ;;
    *)
        printf 'Error: unknown installation method: %s\n' "$WIRD_INSTALL_METHOD" >&2
        exit 2
        ;;
esac

printf 'Updated changed Wird files in %s. Restart Quickshell to load them.\n' "$config_dir"
