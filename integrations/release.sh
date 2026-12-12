#!/usr/bin/env bash

wird_release_runtime_asset_name() {
    local integration="$1"
    local architecture

    case "$(uname -m)" in
        x86_64)
            architecture=x86_64
            ;;
        aarch64|arm64)
            architecture=aarch64
            ;;
        *)
            printf 'Error: GitHub release installs are not available for architecture %s.\n' \
                "$(uname -m)" >&2
            return 1
            ;;
    esac

    case "$integration" in
        plasma|quickshell)
            printf 'wird-linux-%s-%s.tar.gz\n' "$architecture" "$integration"
            ;;
        *)
            printf 'Error: unsupported release integration: %s\n' "$integration" >&2
            return 2
            ;;
    esac
}

wird_check_release_runtime_asset() {
    local asset_name asset_url

    if ! command -v curl >/dev/null 2>&1; then
        printf 'Error: required command not found: curl\n' >&2
        return 1
    fi
    if ! asset_name="$(wird_release_runtime_asset_name "$1")"; then
        return 1
    fi

    asset_url="https://github.com/Ox03bb/wird/releases/latest/download/$asset_name"
    printf 'Checking for the latest GitHub release asset:\n  %s\n' "$asset_name"
    if ! curl --fail --location --silent --show-error --head "$asset_url" >/dev/null; then
        printf 'Error: no downloadable latest release asset was found for this platform (%s). No installation was started.\n' \
            "$asset_name" >&2
        return 1
    fi
    printf 'Release asset is available.\n'
}

wird_install_release_runtime() (
    local integration="$1"
    local install_prefix="$2"
    local asset_name asset_url temporary_dir

    for command in curl tar; do
        if ! command -v "$command" >/dev/null 2>&1; then
            printf 'Error: required command not found: %s\n' "$command" >&2
            return 1
        fi
    done

    if ! asset_name="$(wird_release_runtime_asset_name "$integration")"; then
        return 1
    fi
    asset_url="https://github.com/Ox03bb/wird/releases/latest/download/$asset_name"
    temporary_dir="$(mktemp -d)"
    trap 'rm -rf -- "$temporary_dir"' EXIT

    printf 'Downloading the latest Wird release asset:\n  %s\n' "$asset_url"
    if ! curl --fail --location --retry 2 --output "$temporary_dir/runtime.tar.gz" "$asset_url"; then
        printf 'Error: could not download the release asset. Confirm that the latest GitHub release includes %s.\n' \
            "$asset_name" >&2
        return 1
    fi
    if ! tar --extract --gzip --file "$temporary_dir/runtime.tar.gz" \
        --directory "$temporary_dir" --no-same-owner --no-same-permissions; then
        printf 'Error: the GitHub release asset is not a valid gzip tar archive.\n' >&2
        return 1
    fi

    if [[ ! -x "$temporary_dir/libexec/wird/wird-daemon" \
        || ! -x "$temporary_dir/libexec/wird/wird-update-runtime" \
        || ! -f "$temporary_dir/lib/qt6/qml/WirdClient/qmldir" \
        || ! -f "$temporary_dir/lib/qt6/qml/WirdUI/qmldir" ]]; then
        printf 'Error: release asset %s does not contain a complete Wird runtime.\n' \
            "$asset_name" >&2
        return 1
    fi

    mkdir -p -- "$install_prefix/lib" "$install_prefix/libexec"
    cp -a -- "$temporary_dir/lib/." "$install_prefix/lib/"
    cp -a -- "$temporary_dir/libexec/." "$install_prefix/libexec/"
)
