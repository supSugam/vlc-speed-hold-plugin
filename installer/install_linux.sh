#!/usr/bin/env bash
set -euo pipefail

REPO="supSugam/vlc-speed-hold-plugin"
PLUGIN_NAME="libspeed_hold_plugin.so"
USE_SYSTEM=false
USE_LOCAL=false
RELEASE_VERSION="latest"

while [[ $# -gt 0 ]]; do
    case "$1" in
        --system) USE_SYSTEM=true; shift ;;
        --local) USE_LOCAL=true; shift ;;
        --version)
            RELEASE_VERSION="${2:?Missing tag after --version}"
            shift 2
            ;;
        *)
            echo "Unknown option: $1"
            echo "Usage: $0 [--system] [--local] [--version <tag>]"
            exit 1
            ;;
    esac
done

download_file() {
    local url="$1"
    local dest="$2"
    if command -v curl >/dev/null 2>&1; then
        curl -fsSL -o "$dest" "$url"
    elif command -v wget >/dev/null 2>&1; then
        wget -q -O "$dest" "$url"
    else
        echo "Error: curl or wget is required."
        exit 1
    fi
}

detect_t64_abi() {
    local candidate
    for candidate in /usr/lib/*/vlc/plugins/control/libhotkeys_plugin.so /usr/lib*/vlc/plugins/control/libhotkeys_plugin.so; do
        if [[ -f "$candidate" ]] && LC_ALL=C grep -Fqa "vlc_entry__3_0_0ft64" "$candidate"; then
            return 0
        fi
    done
    return 1
}

resolve_install_dir() {
    if [[ "$USE_SYSTEM" == true ]]; then
        if command -v pkg-config >/dev/null 2>&1 && pkg-config --exists vlc-plugin; then
            echo "$(pkg-config vlc-plugin --variable=pluginsdir)/video_filter"
            return
        fi
        for dir in /usr/lib/x86_64-linux-gnu/vlc/plugins /usr/lib/aarch64-linux-gnu/vlc/plugins /usr/lib64/vlc/plugins /usr/lib/vlc/plugins; do
            if [[ -d "$dir" ]]; then
                echo "$dir/video_filter"
                return
            fi
        done
        echo "Error: Could not find system VLC plugins directory." >&2
        exit 1
    fi
    echo "$HOME/.local/share/vlc/plugins/video_filter"
}

install_binary() {
    local src="$1"
    local dest_dir="$2"
    if [[ "$USE_SYSTEM" == true && "$(id -u)" -ne 0 ]]; then
        sudo mkdir -p "$dest_dir"
        sudo install -m 0755 "$src" "$dest_dir/$PLUGIN_NAME"
    else
        mkdir -p "$dest_dir"
        install -m 0755 "$src" "$dest_dir/$PLUGIN_NAME"
    fi
}

verify_installed_plugin() {
    command -v vlc >/dev/null 2>&1 || return 0
    vlc --no-plugins-cache -H -p speed_hold 2>/dev/null | grep -q "speed-hold-subtitle"
}

INSTALL_DIR="$(resolve_install_dir)"
TMP_DIR="$(mktemp -d)"
trap 'rm -rf "$TMP_DIR"' EXIT

if [[ "$USE_LOCAL" == true ]]; then
    if command -v pkg-config >/dev/null 2>&1 && pkg-config --exists vlc-plugin && command -v make >/dev/null 2>&1; then
        make clean
        make linux
        install_binary "./$PLUGIN_NAME" "$INSTALL_DIR"
        make clean
    elif [[ -f "build/linux/$PLUGIN_NAME" ]]; then
        install_binary "build/linux/$PLUGIN_NAME" "$INSTALL_DIR"
    else
        echo "Error: Run inside the repo with libvlc-dev installed, or build first."
        exit 1
    fi
else
    if [[ "$RELEASE_VERSION" == "latest" ]]; then
        BASE_URL="https://github.com/$REPO/releases/latest/download"
    else
        BASE_URL="https://github.com/$REPO/releases/download/$RELEASE_VERSION"
    fi

    ARCH="$(uname -m)"
    CANDIDATES=()
    case "$ARCH" in
        x86_64|amd64)
            if detect_t64_abi; then
                CANDIDATES=("libspeed_hold_plugin-linux-amd64-t64.so" "libspeed_hold_plugin-linux-amd64.so")
            else
                CANDIDATES=("libspeed_hold_plugin-linux-amd64.so" "libspeed_hold_plugin-linux-amd64-t64.so")
            fi
            ;;
        aarch64|arm64)
            CANDIDATES=("libspeed_hold_plugin-linux-arm64.so")
            ;;
        *)
            echo "Error: Unsupported architecture: $ARCH"
            exit 1
            ;;
    esac

    INSTALLED=false
    for asset in "${CANDIDATES[@]}"; do
        echo "Downloading $asset..."
        if download_file "$BASE_URL/$asset" "$TMP_DIR/$PLUGIN_NAME"; then
            install_binary "$TMP_DIR/$PLUGIN_NAME" "$INSTALL_DIR"
            if verify_installed_plugin; then
                INSTALLED=true
                break
            fi
            if [[ "$USE_SYSTEM" == true && "$(id -u)" -ne 0 ]]; then
                sudo rm -f "$INSTALL_DIR/$PLUGIN_NAME"
            else
                rm -f "$INSTALL_DIR/$PLUGIN_NAME"
            fi
        fi
    done

    if [[ "$INSTALLED" != true ]]; then
        echo "Prebuilt binary did not match your host VLC ABI; attempting source build..."
        if command -v git >/dev/null 2>&1 && command -v make >/dev/null 2>&1 && \
           command -v pkg-config >/dev/null 2>&1 && pkg-config --exists vlc-plugin; then
            git clone --depth 1 "https://github.com/$REPO.git" "$TMP_DIR/repo"
            make -C "$TMP_DIR/repo" linux
            install_binary "$TMP_DIR/repo/$PLUGIN_NAME" "$INSTALL_DIR"
        else
            echo "Error: Install build tools & VLC dev headers (e.g. 'sudo apt install build-essential pkg-config libvlc-dev libvlccore-dev git') and re-run."
            exit 1
        fi
    fi
fi

if command -v vlc >/dev/null 2>&1; then
    vlc --reset-plugins-cache --version >/dev/null 2>&1 || true
fi

echo "Success! Installed to $INSTALL_DIR/$PLUGIN_NAME"
echo "Enable 'Pause/Speed Hold' in VLC: Tools -> Preferences -> All -> Interface -> Control interfaces & Video -> Filters, then restart VLC."
