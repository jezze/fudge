configsrv &
log -output-service console/0 &
mq -query ".networks[type=dynamic]" -format "dhcpsrv -ethernet-service {device} &" data/config/network.mq | sh &
respawn -command "shell -keyboard-service keyboard/1" &
mq -query .mounts -format "automount -service {service} -index {index} -partition {partition} -name {name}" data/config/mount.mq | sh &
audiosrv &
wm &
wclock &
wbutton -in panel-settings -icon settings -label Settings -command "initrd:bin/wsettings initrd:data/config/wm.mqs initrd:data/config/localization.mqs initrd:data/config/video.mqs initrd:data/config/audio.mqs initrd:data/config/keyboard.mqs initrd:data/config/mouse.mqs initrd:data/config/touch.mqs initrd:data/config/network.mqs initrd:data/config/wm-bindings.mqs" &
wbutton -in panel-quit -icon power -label Quit -command initrd:bin/wquit &
