#!/bin/sh
# Run a program on a hidden X display, muted. The desktop is Wayland: with WAYLAND_DISPLAY set,
# SDL opens a real window on the user's screens and ignores xvfb-run's DISPLAY, so it is unset here.
# Pass +set s_initsound 0 to the game as well. Kill the run by its process group, then check with pgrep.
unset WAYLAND_DISPLAY
SDL_VIDEODRIVER=x11
SDL_AUDIODRIVER=dummy
export SDL_VIDEODRIVER SDL_AUDIODRIVER
exec xvfb-run -a -s "-screen 0 1280x720x24" "$@"
