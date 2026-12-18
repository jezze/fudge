configsrv &
mq -query ".networks[type=dynamic]" -format "dhcpsrv -ethernet-service {device} -type {type} &" data/mq/network.mq | sh &
respawn -command "shell -keyboard-service keyboard/1" &
mq -query .mounts -format "automount -service {service} -label {label} -name {name} &" data/mq/mount.mq | sh &
audiosrv &
wm -startup initrd:data/sh/wm.sh &
