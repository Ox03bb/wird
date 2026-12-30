#!/usr/bin/env bash
set -Eeuo pipefail

script_dir="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
project_root="$(cd -- "$script_dir/../.." && pwd)"
quickshell_config_name="${QUICKSHELL_CONFIG_NAME:-end4-pC}"

usage() {
    cat <<'EOF'
Usage: install.sh [-c NAME | --config-name NAME]

Builds Wird's Quickshell modules and daemon, installs them into an end-4pC-
compatible Quickshell configuration, and applies the integration patch.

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
config_parent="$(dirname -- "$config_dir")"
config_folder="$(basename -- "$config_dir")"
backup_base="$config_parent/${config_folder}-wird-backup"
backup_dir="$backup_base"
backup_attempt=1
while [[ -e "$backup_dir" || -L "$backup_dir" ]]; do
    backup_dir="${backup_base}-${backup_attempt}"
    backup_attempt=$((backup_attempt + 1))
done
install_prefix="$config_dir/modules/ii/background/wird-runtime"
build_dir="${BUILD_DIR:-${XDG_CACHE_HOME:-$HOME/.cache}/wird/${quickshell_config_name}-build}"
daemon_path="$install_prefix/libexec/wird/wird-daemon"
qml_import_path="$install_prefix/lib/qt6/qml"
install_marker="$install_prefix/.wird-end4pc-install"
patch_file="$script_dir/patches/end4-pC.patch"
resize_patch_file="$script_dir/patches/end4-pC-resize.patch"
free_resize_patch_file="$script_dir/patches/end4-pC-resize-free.patch"
size_mode_property='property string sizeMode: "3x2"'
shell_file="$config_dir/shell.qml"

if [[ "$(uname -s)" != "Linux" ]]; then
    printf 'Error: this integration requires Linux.\n' >&2
    exit 1
fi

for command in patch; do
    if ! command -v "$command" >/dev/null 2>&1; then
        printf 'Error: required command not found: %s\n' "$command" >&2
        exit 1
    fi
done

if [[ ! -d "$config_dir" || ! -f "$shell_file" ]]; then
    printf 'Error: Quickshell config not found: %s\n' "$config_dir" >&2
    exit 1
fi

if [[ ! -f "$patch_file" ]]; then
    printf 'Error: integration patch not found: %s\n' "$patch_file" >&2
    exit 1
fi
if [[ ! -f "$resize_patch_file" || ! -f "$free_resize_patch_file" ]]; then
    printf 'Error: resize integration patch not found: %s\n' "$resize_patch_file" >&2
    exit 1
fi

if grep -Fq "WIRD_DAEMON_PATH=$daemon_path" "$shell_file"; then
    widget_file="$config_dir/modules/ii/background/widgets/WirdDailyWidget.qml"
    if grep -Fq "QML_IMPORT_PATH=$qml_import_path" "$shell_file" \
        && grep -Fq 'WirdDailyWidget' "$config_dir/modules/ii/background/WidgetsLoader.qml" \
        && grep -Fq 'import WirdClient as WirdClientModule' "$widget_file" \
        && grep -Fq 'import WirdUI as WirdUIModule' "$widget_file" \
        && [[ -x "$daemon_path" ]] \
        && [[ -f "$qml_import_path/WirdClient/qmldir" ]] \
        && [[ -f "$qml_import_path/WirdUI/qmldir" ]]; then
        if [[ -e "$install_marker" ]] \
            && [[ "$(cat "$install_marker")" != "wird-end4pC-runtime-v1" ]]; then
            printf 'Error: unexpected install marker: %s\n' "$install_marker" >&2
            exit 1
        fi
        config_file="$config_dir/modules/common/Config.qml"
        if grep -Fq 'ResizeHandler {' "$widget_file" \
            && grep -Fq "$size_mode_property" "$config_file"; then
            printf 'Wird is already integrated with stepped sizes in %s\n' "$config_dir"
            exit 0
        fi

        for relative_path in \
            modules/common/Config.qml \
            modules/ii/background/widgets/WirdDailyWidget.qml; do
            if [[ -e "$config_dir/$relative_path.wird-sizes-backup" \
                || -L "$config_dir/$relative_path.wird-sizes-backup" ]]; then
                printf 'Error: size backup already exists: %s\n' \
                    "$config_dir/$relative_path.wird-sizes-backup" >&2
                exit 1
            fi
        done

        # Older installs have free-form resizing, which must be reversed first.
        has_free_resize=0
        if grep -Fq 'ResizeHandler {' "$widget_file"; then
            has_free_resize=1
        fi

        preflight_dir="$(mktemp -d)"
        trap 'rm -rf -- "$preflight_dir"' EXIT
        for relative_path in \
            modules/common/Config.qml \
            modules/ii/background/widgets/WirdDailyWidget.qml; do
            mkdir -p -- "$preflight_dir/$(dirname -- "$relative_path")"
            cp -a -- "$config_dir/$relative_path" "$preflight_dir/$relative_path"
        done
        if { (( has_free_resize )) \
                && ! patch --batch --reverse --silent -p1 -d "$preflight_dir" < "$free_resize_patch_file"; } \
            || ! patch --batch --forward --silent -p1 -d "$preflight_dir" < "$resize_patch_file"; then
            printf 'Error: cannot safely add stepped sizes to the Wird integration in %s.\n' "$config_dir" >&2
            printf 'No files were changed.\n' >&2
            exit 1
        fi

        # The new widget needs a runtime that provides SizeModes.
        printf 'wird-end4pC-runtime-v1\n' > "$install_marker"
        if ! grep -Fq 'SizeModes' "$qml_import_path/WirdUI/qmldir"; then
            END4_CONFIG_DIR="$config_dir" BUILD_DIR="$build_dir" bash "$script_dir/update.sh"
        fi
        if ! grep -Fq 'SizeModes' "$qml_import_path/WirdUI/qmldir"; then
            printf 'Error: the installed Wird runtime has no size modes; build from source instead.\n' >&2
            exit 1
        fi

        for relative_path in \
            modules/common/Config.qml \
            modules/ii/background/widgets/WirdDailyWidget.qml; do
            cp -a -- "$config_dir/$relative_path" "$config_dir/$relative_path.wird-sizes-backup"
            cp -- "$preflight_dir/$relative_path" "$config_dir/$relative_path"
        done
        printf 'Wird stepped sizes enabled. Restart Quickshell to load the updated widget.\n'
        exit 0
    fi
    printf 'Error: found a partial Wird integration in %s; refusing to overwrite files.\n' "$config_dir" >&2
    exit 1
fi

escaped_daemon_path="${daemon_path//\\/\\\\}"
escaped_daemon_path="${escaped_daemon_path//&/\\&}"
escaped_daemon_path="${escaped_daemon_path//|/\\|}"
escaped_qml_import_path="${qml_import_path//\\/\\\\}"
escaped_qml_import_path="${escaped_qml_import_path//&/\\&}"
escaped_qml_import_path="${escaped_qml_import_path//|/\\|}"
configured_patch="$(mktemp)"
backup_temp=""
cleanup() {
    rm -f -- "$configured_patch"
    if [[ -n "$backup_temp" && -d "$backup_temp" ]]; then
        rm -rf -- "$backup_temp"
    fi
}
trap cleanup EXIT
sed \
    -e "s|@WIRD_DAEMON_PATH@|$escaped_daemon_path|g" \
    -e "s|@WIRD_QML_IMPORT_PATH@|$escaped_qml_import_path|g" \
    "$patch_file" > "$configured_patch"

if ! patch --dry-run --silent -p1 -d "$config_dir" < "$configured_patch"; then
    printf 'Error: integration patch does not match %s; no config files were changed.\n' "$config_dir" >&2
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

backup_temp="$(mktemp -d -- "$config_parent/.${config_folder}-wird-backup.tmp.XXXXXX")"
if ! cp -a -- "$config_dir/." "$backup_temp/"; then
    printf 'Error: failed to create config backup in %s\n' "$backup_dir" >&2
    exit 1
fi
if ! chmod --reference="$config_dir" "$backup_temp" || ! touch -r "$config_dir" "$backup_temp"; then
    printf 'Error: failed to preserve config directory metadata in the backup.\n' >&2
    exit 1
fi
if ! mv -T -n -- "$backup_temp" "$backup_dir"; then
    printf 'Error: failed to save config backup: %s\n' "$backup_dir" >&2
    exit 1
fi
if [[ -e "$backup_temp" ]]; then
    printf 'Error: config backup appeared during installation; refusing to overwrite: %s\n' "$backup_dir" >&2
    exit 1
fi
backup_temp=""
printf 'Quickshell config backup created: %s\n' "$backup_dir"

cmake --install "$build_dir"

if [[ ! -x "$daemon_path" ]]; then
    printf 'Error: daemon was not installed as expected: %s\n' "$daemon_path" >&2
    exit 1
fi

if ! grep -Fq 'SizeModes' "$qml_import_path/WirdUI/qmldir"; then
    printf 'Error: the installed Wird runtime has no size modes; build from source instead.\n' >&2
    exit 1
fi

patch --batch --forward --backup --suffix=.wird-backup -p1 -d "$config_dir" < "$configured_patch"
patch --batch --forward --backup --suffix=.wird-resize-backup \
    -p1 -d "$config_dir" < "$resize_patch_file"
printf 'wird-end4pC-runtime-v1\n' > "$install_marker"
printf 'Wird integration installed. Restart Quickshell to load the widget.\n'
