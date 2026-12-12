#!/usr/bin/env bash
set -Eeuo pipefail

usage() {
    printf 'Usage: wird-update-runtime <plasma|quickshell> <install-prefix> <release-archive>\n'
}

if (($# != 3)); then
    usage >&2
    exit 2
fi

integration="$1"
install_prefix="$2"
archive="$3"

case "$integration" in
    plasma)
        expected_marker="wird-plasma-install-v1"
        marker="$install_prefix/.wird-plasma-install"
        ;;
    quickshell)
        expected_marker="wird-end4pC-runtime-v1"
        marker="$install_prefix/.wird-end4pc-install"
        ;;
    *)
        printf 'Error: unsupported integration: %s\n' "$integration" >&2
        exit 2
        ;;
esac

if [[ ! -d "$install_prefix" || -L "$install_prefix" \
    || ! -f "$marker" || -L "$marker" ]] \
    || [[ "$(cat -- "$marker")" != "$expected_marker" ]]; then
    printf 'Error: unexpected Wird installation marker: %s\n' "$marker" >&2
    exit 1
fi
if [[ ! -f "$archive" || -L "$archive" ]]; then
    printf 'Error: release archive is missing or unsafe: %s\n' "$archive" >&2
    exit 1
fi

for command in tar mktemp mv; do
    if ! command -v "$command" >/dev/null 2>&1; then
        printf 'Error: required command not found: %s\n' "$command" >&2
        exit 1
    fi
done

temporary_dir="$(mktemp -d -- "$install_prefix/.wird-update.XXXXXX")"
archive_dir="$temporary_dir/unpacked"
backup_dir="$temporary_dir/backup"
mkdir -p -- "$archive_dir" "$backup_dir"
old_lib=0
old_libexec=0
new_lib=0
new_libexec=0

cleanup() {
    local status=$?
    local rollback_failed=0
    trap - EXIT
    if (( status != 0 )); then
        if (( new_libexec )); then
            rm -rf -- "$install_prefix/libexec" || rollback_failed=1
        fi
        if (( old_libexec )); then
            mv -- "$backup_dir/libexec" "$install_prefix/libexec" || rollback_failed=1
        fi
        if (( new_lib )); then
            rm -rf -- "$install_prefix/lib" || rollback_failed=1
        fi
        if (( old_lib )); then
            mv -- "$backup_dir/lib" "$install_prefix/lib" || rollback_failed=1
        fi
        if (( rollback_failed )); then
            printf 'Error: rollback failed; backup files were preserved in %s\n' \
                "$backup_dir" >&2
            exit "$status"
        fi
    fi
    rm -rf -- "$temporary_dir"
    exit "$status"
}
trap cleanup EXIT

if ! tar --list --gzip --file "$archive" > "$temporary_dir/archive.list"; then
    printf 'Error: release asset is not a valid gzip tar archive.\n' >&2
    exit 1
fi
while IFS= read -r entry; do
    case "$entry" in
        lib|lib/*|libexec|libexec/*)
            ;;
        *)
            printf 'Error: release archive contains an unexpected path: %s\n' "$entry" >&2
            exit 1
            ;;
    esac
done < "$temporary_dir/archive.list"

if ! tar --extract --gzip --file "$archive" --directory "$archive_dir" \
    --no-same-owner --no-same-permissions; then
    printf 'Error: could not extract the release archive.\n' >&2
    exit 1
fi
if [[ ! -x "$archive_dir/libexec/wird/wird-daemon" \
    || ! -x "$archive_dir/libexec/wird/wird-update-runtime" \
    || ! -f "$archive_dir/lib/qt6/qml/WirdClient/qmldir" \
    || ! -f "$archive_dir/lib/qt6/qml/WirdUI/qmldir" \
    || -L "$archive_dir/libexec/wird/wird-daemon" \
    || -L "$archive_dir/libexec/wird/wird-update-runtime" ]]; then
    printf 'Error: release archive does not contain a complete Wird runtime.\n' >&2
    exit 1
fi

if [[ -e "$install_prefix/lib" || -L "$install_prefix/lib" ]]; then
    mv -- "$install_prefix/lib" "$backup_dir/lib"
    old_lib=1
fi
if [[ -e "$install_prefix/libexec" || -L "$install_prefix/libexec" ]]; then
    mv -- "$install_prefix/libexec" "$backup_dir/libexec"
    old_libexec=1
fi
mv -- "$archive_dir/lib" "$install_prefix/lib"
new_lib=1
mv -- "$archive_dir/libexec" "$install_prefix/libexec"
new_libexec=1

printf 'Wird runtime updated successfully for %s.\n' "$integration"
