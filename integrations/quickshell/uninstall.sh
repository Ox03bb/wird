#!/usr/bin/env bash
set -Eeuo pipefail

script_dir="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
quickshell_config_name="${QUICKSHELL_CONFIG_NAME:-end4-pC}"

usage() {
    cat <<'EOF'
Usage: uninstall.sh [-c NAME | --config-name NAME]

Reverses the Wird end-4pC configuration patch and removes the integration's
marked runtime directory. It does not stop or restart Quickshell.

Options:
  -c, --config-name NAME  Quickshell config folder name

Environment:
  QUICKSHELL_CONFIG_NAME  Quickshell config folder name
                          (default: end4-pC; overridden by -c)
  END4_CONFIG_DIR         Full config directory path (overrides the folder name)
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
install_prefix="$config_dir/modules/ii/background/wird-runtime"
daemon_path="$install_prefix/libexec/wird/wird-daemon"
qml_import_path="$install_prefix/lib/qt6/qml"
install_marker="$install_prefix/.wird-end4pc-install"
patch_file="$script_dir/patches/end4-pC.patch"
resize_patch_file="$script_dir/patches/end4-pC-resize.patch"
shell_file="$config_dir/shell.qml"
widget_file="$config_dir/modules/ii/background/widgets/WirdDailyWidget.qml"
config_file="$config_dir/modules/common/Config.qml"

if [[ "$(uname -s)" != "Linux" ]]; then
    printf 'Error: this integration requires Linux.\n' >&2
    exit 1
fi

if ! command -v patch >/dev/null 2>&1; then
    printf 'Error: required command not found: patch\n' >&2
    exit 1
fi

if [[ ! -d "$config_dir" || ! -f "$shell_file" ]]; then
    printf 'Error: Quickshell config not found: %s\n' "$config_dir" >&2
    exit 1
fi

if [[ ! -f "$install_marker" ]] \
    || [[ "$(cat "$install_marker")" != "wird-end4pC-runtime-v1" ]]; then
    printf 'Error: Wird runtime ownership marker missing or invalid: %s\n' "$install_marker" >&2
    printf 'Refusing to remove an unverified directory.\n' >&2
    exit 1
fi
if [[ ! -f "$resize_patch_file" ]]; then
    printf 'Error: resize integration patch not found: %s\n' "$resize_patch_file" >&2
    exit 1
fi

if [[ ! -x "$daemon_path" || ! -f "$qml_import_path/WirdClient/qmldir" \
    || ! -f "$qml_import_path/WirdUI/qmldir" || ! -f "$widget_file" ]]; then
    printf 'Error: Wird installation is incomplete; refusing to remove files.\n' >&2
    exit 1
fi

if ! grep -Fq "WIRD_DAEMON_PATH=$daemon_path" "$shell_file" \
    || ! grep -Fq "QML_IMPORT_PATH=$qml_import_path" "$shell_file" \
    || ! grep -Fq 'WirdDailyWidget' "$config_dir/modules/ii/background/WidgetsLoader.qml"; then
    printf 'Error: end-4pC integration no longer matches the installed patch.\n' >&2
    printf 'No files were changed.\n' >&2
    exit 1
fi

escaped_daemon_path="${daemon_path//\\/\\\\}"
escaped_daemon_path="${escaped_daemon_path//&/\\&}"
escaped_daemon_path="${escaped_daemon_path//|/\\|}"
escaped_qml_import_path="${qml_import_path//\\/\\\\}"
escaped_qml_import_path="${escaped_qml_import_path//&/\\&}"
escaped_qml_import_path="${escaped_qml_import_path//|/\\|}"
configured_patch="$(mktemp)"
preflight_dir=""
cleanup() {
    rm -f -- "$configured_patch"
    if [[ -n "$preflight_dir" && -d "$preflight_dir" ]]; then
        rm -rf -- "$preflight_dir"
    fi
}
trap cleanup EXIT
sed \
    -e "s|@WIRD_DAEMON_PATH@|$escaped_daemon_path|g" \
    -e "s|@WIRD_QML_IMPORT_PATH@|$escaped_qml_import_path|g" \
    "$patch_file" > "$configured_patch"

has_resize_handler=0
has_resize_width=0
has_resize_height=0
has_size_mode=0
grep -Fq 'ResizeHandler {' "$widget_file" && has_resize_handler=1
grep -Fq 'property real width: 420' "$config_file" && has_resize_width=1
grep -Fq 'property real height: 680' "$config_file" && has_resize_height=1
grep -Fq 'property string sizeMode: "3x2"' "$config_file" && has_size_mode=1
# Stepped sizes and the older free-form resize are reversed by different patches.
if (( has_size_mode )); then
    has_resize_width=1
    has_resize_height=1
elif (( has_resize_handler )); then
    resize_patch_file="$script_dir/patches/end4-pC-resize-free.patch"
fi
if (( has_resize_handler != has_resize_width || has_resize_handler != has_resize_height )); then
    printf 'Error: incomplete Wird resize integration; refusing to remove files.\n' >&2
    exit 1
fi
has_resize=$has_resize_handler

preflight_dir="$(mktemp -d)"
for relative_path in \
    shell.qml \
    modules/common/Config.qml \
    modules/ii/background/WidgetsLoader.qml \
    modules/ii/background/widgets/WirdDailyWidget.qml \
    services/DesktopWidgets.qml; do
    mkdir -p -- "$preflight_dir/$(dirname -- "$relative_path")"
    cp -a -- "$config_dir/$relative_path" "$preflight_dir/$relative_path"
done
if (( has_resize )); then
    if ! patch --batch --reverse --silent -p1 -d "$preflight_dir" < "$resize_patch_file"; then
        printf 'Error: cannot safely reverse the Wird resize patch; no files were changed.\n' >&2
        exit 1
    fi
fi
if ! patch --dry-run --reverse --silent -p1 -d "$preflight_dir" < "$configured_patch"; then
    printf 'Error: cannot safely reverse the Wird patch in %s; no files were changed.\n' "$config_dir" >&2
    exit 1
fi

backup_suffix=".wird-pre-uninstall-$$"
resize_backup_suffix="${backup_suffix}-resize"
backup_attempt=0
while true; do
    backup_collision=0
    for relative_path in \
        shell.qml \
        modules/common/Config.qml \
        modules/ii/background/WidgetsLoader.qml \
        modules/ii/background/widgets/WirdDailyWidget.qml \
        services/DesktopWidgets.qml; do
        backup_path="$config_dir/$relative_path$backup_suffix"
        resize_backup_path="$config_dir/$relative_path$resize_backup_suffix"
        if [[ -e "$backup_path" || -L "$backup_path" \
            || -e "$resize_backup_path" || -L "$resize_backup_path" ]]; then
            backup_collision=1
            break
        fi
    done
    if (( backup_collision == 0 )); then
        break
    fi
    backup_attempt=$((backup_attempt + 1))
    backup_suffix=".wird-pre-uninstall-$$-$backup_attempt"
    resize_backup_suffix="${backup_suffix}-resize"
done

if (( has_resize )); then
    patch --batch --reverse --backup --suffix="$resize_backup_suffix" \
        -p1 -d "$config_dir" < "$resize_patch_file"
fi
patch --batch --reverse --backup --suffix="$backup_suffix" -p1 -d "$config_dir" < "$configured_patch"
rm -rf -- "$install_prefix"
if (( has_resize )); then
    printf 'Wird integration removed; pre-uninstall files were saved with suffixes %s and %s.\n' \
        "$backup_suffix" "$resize_backup_suffix"
else
    printf 'Wird integration removed; pre-uninstall files were saved with suffix %s.\n' "$backup_suffix"
fi
printf 'Restart Quickshell to load the original configuration.\n'
