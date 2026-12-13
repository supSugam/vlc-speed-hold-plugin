#!/usr/bin/env bash
set -euo pipefail

REPO="supSugam/vlc-speed-hold-plugin"
PLUGIN_NAME="libspeed_hold_plugin.dylib"
RELEASE_VERSION="latest"

if [[ "${1:-}" == "--version" && -n "${2:-}" ]]; then
    RELEASE_VERSION="$2"
fi

ARCH="$(uname -m)"
case "$ARCH" in
    arm64) ASSET_NAME="libspeed_hold_plugin-macos-arm64.dylib" ;;
    x86_64) ASSET_NAME="libspeed_hold_plugin-macos-x64.dylib" ;;
    *)
        echo "Error: Unsupported architecture: $ARCH"
        exit 1
        ;;
esac

if [[ "$RELEASE_VERSION" == "latest" ]]; then
    DOWNLOAD_URL="https://github.com/$REPO/releases/latest/download/$ASSET_NAME"
else
    DOWNLOAD_URL="https://github.com/$REPO/releases/download/$RELEASE_VERSION/$ASSET_NAME"
fi

USER_PLUGIN_DIR="$HOME/Library/Application Support/org.videolan.vlc/plugins/video_filter"
mkdir -p "$USER_PLUGIN_DIR"

echo "Installing $PLUGIN_NAME for macOS ($ARCH)..."
echo "Downloading from $DOWNLOAD_URL..."
if command -v curl >/dev/null 2>&1; then
    curl -fsSL -o "$USER_PLUGIN_DIR/$PLUGIN_NAME" "$DOWNLOAD_URL"
elif command -v wget >/dev/null 2>&1; then
    wget -q -O "$USER_PLUGIN_DIR/$PLUGIN_NAME" "$DOWNLOAD_URL"
else
    echo "Error: curl or wget is required."
    exit 1
fi

chmod 755 "$USER_PLUGIN_DIR/$PLUGIN_NAME"
echo "Success! Plugin installed to $USER_PLUGIN_DIR/$PLUGIN_NAME"
echo "Restart VLC and enable 'Pause/Speed Hold' in Preferences -> All -> Interface -> Control interfaces & Video -> Filters."
echo "Note: If macOS Gatekeeper or VLC blocks user plugins, copy it to /Applications/VLC.app/Contents/MacOS/plugins/."
