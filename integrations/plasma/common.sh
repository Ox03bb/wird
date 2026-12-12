#!/usr/bin/env bash

wird_plasma_init() {
    project_root="$(cd -- "$script_dir/../.." && pwd)"
    applet_dir="$script_dir"
    package_dir=""
    applet_id="org.wird.daily"
    install_prefix="${WIRD_PLASMA_PREFIX:-$HOME/.local/opt/wird-plasma}"
    build_dir="${BUILD_DIR:-${XDG_CACHE_HOME:-$HOME/.cache}/wird/plasma-build}"
    config_home="${XDG_CONFIG_HOME:-$HOME/.config}"
    data_home="${XDG_DATA_HOME:-$HOME/.local/share}"

    install_prefix="$(realpath -m -- "$install_prefix")"
    qml_import_path="$install_prefix/lib/qt6/qml"
    daemon_path="$install_prefix/libexec/wird/wird-daemon"
    install_marker="$install_prefix/.wird-plasma-install"
    package_dir_user="$(realpath -m -- "$data_home/plasma/plasmoids/$applet_id")"
}

wird_plasma_require_environment() {
    if [[ "$(uname -s)" != "Linux" ]]; then
        printf 'Error: the Plasma integration requires Linux.\n' >&2
        return 1
    fi
    if (( EUID == 0 )); then
        printf 'Error: run this script as your desktop user, not as root.\n' >&2
        return 1
    fi
    if [[ "$install_prefix" != /* || "${install_prefix##*/}" != "wird-plasma" \
        || "$install_prefix" != "$HOME"/*/wird-plasma ]]; then
        printf 'Error: WIRD_PLASMA_PREFIX must be a dedicated ~/.../wird-plasma directory.\n' >&2
        return 1
    fi
    if [[ "$config_home" != /* ]]; then
        printf 'Error: XDG_CONFIG_HOME must be an absolute path.\n' >&2
        return 1
    fi
    if [[ "$data_home" != /* ]]; then
        printf 'Error: XDG_DATA_HOME must be an absolute path.\n' >&2
        return 1
    fi
    config_home="$(realpath -m -- "$config_home")"
    data_home="$(realpath -m -- "$data_home")"
    env_dir="$config_home/plasma-workspace/env"
    env_file="$env_dir/wird-plasma.sh"
    package_dir_user="$data_home/plasma/plasmoids/$applet_id"
    for command in kpackagetool6 realpath cmp grep mktemp sed; do
        if ! command -v "$command" >/dev/null 2>&1; then
            printf 'Error: required command not found: %s\n' "$command" >&2
            return 1
        fi
    done
}

wird_plasma_require_build_tools() {
    if ! command -v cmake >/dev/null 2>&1; then
        printf 'Error: required command not found: cmake\n' >&2
        return 1
    fi
}

wird_plasma_render_environment() {
    local qml_path daemon_path_escaped
    printf -v qml_path '%q' "$qml_import_path"
    printf -v daemon_path_escaped '%q' "$daemon_path"
    printf '# Managed by Wird Plasma integration; do not edit.\n'
    printf 'export QML_IMPORT_PATH=%s${QML_IMPORT_PATH:+:$QML_IMPORT_PATH}\n' "$qml_path"
    printf 'export QML2_IMPORT_PATH=%s${QML2_IMPORT_PATH:+:$QML2_IMPORT_PATH}\n' "$qml_path"
    printf 'export WIRD_DAEMON_PATH=%s\n' "$daemon_path_escaped"
}

wird_plasma_render_legacy_environment() {
    local qml_path
    printf -v qml_path '%q' "$qml_import_path"
    printf '# Managed by Wird Plasma integration; do not edit.\n'
    printf 'export QML_IMPORT_PATH=%s${QML_IMPORT_PATH:+:$QML_IMPORT_PATH}\n' "$qml_path"
    printf 'export QML2_IMPORT_PATH=%s${QML2_IMPORT_PATH:+:$QML2_IMPORT_PATH}\n' "$qml_path"
}

wird_plasma_check_environment_file() {
    if [[ -e "$env_file" || -L "$env_file" ]]; then
        if [[ -L "$env_file" ]] \
            || { ! cmp -s "$env_file" <(wird_plasma_render_environment) \
                && ! cmp -s "$env_file" <(wird_plasma_render_legacy_environment); }; then
            printf 'Error: refusing to replace an unmanaged or modified file: %s\n' \
                "$env_file" >&2
            return 1
        fi
    fi
}

wird_plasma_write_environment_file() {
    mkdir -p -- "$env_dir"
    local temporary_file
    if [[ -e "$env_file" ]]; then
        wird_plasma_check_environment_file
        if cmp -s "$env_file" <(wird_plasma_render_environment); then
            return
        fi

        temporary_file="$(mktemp -- "$env_dir/.wird-plasma.XXXXXX")"
        wird_plasma_render_environment > "$temporary_file"
        if ! mv -f -- "$temporary_file" "$env_file"; then
            rm -f -- "$temporary_file"
            printf 'Error: could not update Plasma environment file: %s\n' "$env_file" >&2
            return 1
        fi
        return
    fi

    temporary_file="$(mktemp -- "$env_dir/.wird-plasma.XXXXXX")"
    wird_plasma_render_environment > "$temporary_file"
    if ! mv -n -- "$temporary_file" "$env_file"; then
        rm -f -- "$temporary_file"
        printf 'Error: could not install Plasma environment file: %s\n' "$env_file" >&2
        return 1
    fi
    if [[ -e "$temporary_file" ]]; then
        rm -f -- "$temporary_file"
        wird_plasma_check_environment_file
    fi
}

wird_plasma_check_install_marker() {
    [[ -d "$install_prefix" && ! -L "$install_prefix" \
        && -f "$install_marker" && ! -L "$install_marker" ]] \
        && cmp -s "$install_marker" <(printf 'wird-plasma-install-v1\n')
}

wird_plasma_require_install_marker() {
    if ! wird_plasma_check_install_marker; then
        printf 'Error: no verified Wird Plasma installation found in %s.\n' \
            "$install_prefix" >&2
        return 1
    fi
}

wird_plasma_package_is_installed() {
    local packages
    if ! packages="$(kpackagetool6 --type Plasma/Applet --list)"; then
        printf 'Error: could not query installed Plasma applets with kpackagetool6.\n' >&2
        return 2
    fi
    if grep -Fxq "$applet_id" <<< "$packages"; then
        return 0
    fi
    return 1
}

wird_plasma_verify_installed_applet() {
    local package_info package_path
    if ! package_info="$(kpackagetool6 --type Plasma/Applet --show "$applet_id")"; then
        printf 'Error: could not inspect the installed Plasma applet.\n' >&2
        return 2
    fi
    package_path="$(sed -n 's/^  Path *: //p' <<< "$package_info")"
    if [[ -z "$package_path" ]] \
        || [[ "$(realpath -m -- "$package_path")" != "$package_dir_user" ]] \
        || [[ ! -f "$package_dir_user/metadata.json" ]] \
        || [[ ! -f "$package_dir_user/contents/ui/main.qml" ]] \
        || ! grep -Fq "\"Id\": \"$applet_id\"" "$package_dir_user/metadata.json" \
        || ! grep -Fq 'import WirdClient' "$package_dir_user/contents/ui/main.qml" \
        || ! grep -Fq 'import WirdUI' "$package_dir_user/contents/ui/main.qml"; then
        printf 'Error: registered applet %s is not a verified user-installed Wird widget; refusing to replace or remove it.\n' \
            "$applet_id" >&2
        return 1
    fi
}

wird_plasma_build_and_install_runtime() {
    cmake -S "$project_root" -B "$build_dir" \
        -DCMAKE_INSTALL_PREFIX="$install_prefix" \
        -DCMAKE_INSTALL_LIBDIR=lib \
        -DCMAKE_INSTALL_LIBEXECDIR=libexec \
        -DBUILD_APP=OFF \
        -DBUILD_DAEMON=ON \
        -DBUILD_CLIENT=ON \
        -DBUILD_WIDGET=OFF \
        -DBUILD_PLASMA_WIDGET=ON \
        -DWIRD_BUILD_TESTS=OFF
    cmake --build "$build_dir" --parallel
    cmake --install "$build_dir"
}

wird_plasma_check_runtime() {
    if [[ ! -x "$daemon_path" || ! -f "$qml_import_path/WirdClient/qmldir" \
        || ! -f "$qml_import_path/WirdUI/qmldir" ]]; then
        printf 'Error: Wird runtime installation is incomplete in %s.\n' \
            "$install_prefix" >&2
        return 1
    fi
}

wird_plasma_write_install_marker() {
    mkdir -p -- "$install_prefix"
    printf 'wird-plasma-install-v1\n' > "$install_marker"
}

wird_plasma_prepare_package() {
    package_dir="$(mktemp -d)"
    cp -- "$applet_dir/metadata.json" "$package_dir/metadata.json"
    cp -a -- "$applet_dir/contents" "$package_dir/contents"
}

wird_plasma_cleanup_package() {
    if [[ -n "$package_dir" && -d "$package_dir" ]]; then
        rm -rf -- "$package_dir"
    fi
}
