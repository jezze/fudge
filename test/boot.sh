log -output-service console/0 &
audiosrv &
mountsrv -service block -index 0 -partition 0 -name tfat &
mountsrv -service block -index 0 -partition 1 -name text2 &
initrd:test/runner
