#!/bin/sh
set -eu
cd "$(dirname "$0")/heroes4"
exec >launch.log 2>&1
test -s game/heroes4.exe && test -s game/Data/heroes4.h4r || exit 1

# Keep the original overlay and the save mirror together, out of PortMaster.
unset XDG_DATA_HOME XDG_CONFIG_HOME XDG_CACHE_HOME H4_GAME_DIR H4_SYNC_RCLONE
player=user/.local/share/ReHoMM4/player
mkdir -p "$player" save-mirror
for file in layout gamepad.conf; do
    [ -e "$player/$file" ] || cp "defaults/$file" "$player/"
done
if [ -r "$HOME/.asoundrc" ]; then cp "$HOME/.asoundrc" user/; fi
export HOME="$PWD/user" H4_FILES_DIR="$PWD" H4_SYNC_FOLDER="$PWD/save-mirror"
export LD_LIBRARY_PATH="$PWD/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"

# spruce supplies the loader and Mali. This build has only the CPU compositor.
export SDL_VIDEO_DRIVER=kmsdrm SDL_KMSDRM_ATOMIC=0 SDL_RENDER_DRIVER=opengles2
export SDL_AUDIO_DRIVER=alsa SDL_JOYSTICK_HIDAPI=0
unset SDL_GAMECONTROLLERCONFIG_FILE
SDL_GAMECONTROLLERCONFIG="$(cat defaults/flip.txt)"
export SDL_GAMECONTROLLERCONFIG
export H4_GFX=soft H4_DIRECTPLAY=0 H4_GPU_CURSOR=0 H4_SKIP_INTRO=1
# Without it the zoomed picture is blurry.
export H4_FILTER=bicubic-sharp
exec ./ReHoMM4
