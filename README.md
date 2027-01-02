# Fudge Operating System

http://www.fudgeos.com/

## Overview

Fudge is a concurrent-focused operating system. Fudge is different from most
other operating systems in that it adheres strongly to the actor model. The
kernel and every task in the system communicates by posting messages to each
other's mailboxes.

The way this is implemented makes concurrency feel like a natural part of your
programs especially in comparison to the asynchronous programming models used in
file-centric operating systems.

Fudge tries to keep as little state as possible inside the kernel itself to
avoid complexity. There is for instance no out-of-the-box support for dynamic
memory allocation. Drivers are implemented as loadable kernel modules but they
are typically only big enough to support only the most basic of functionality,
leaving the higher level logic to be done in userspace because there is no best
solution to every use case so a user can choose to implement things differently
if they wish.

Each program has a channel which it uses to read messages from it's mailbox. For
each type of message a program can register a callback that will be run when a
message of a certain type appears. Messages without a registered callback will
be dropped. It is also possible to poll messages manually from the channel.

## Architectures

| Architecture | Runs on                                                         |
|--------------|-----------------------------------------------------------------|
| x86          | 32-bit PCs and QEMU, BIOS or UEFI                               |
| x86_64       | 64-bit PCs and QEMU, BIOS or UEFI                               |
| aarch64      | QEMU's virt machine (Cortex-A53)                                |
| arm          | the Integrator/CP board (ARM926EJ-S) in QEMU                    |
| riscv32      | QEMU's virt machine                                             |
| riscv64      | QEMU's virt machine                                             |
| m68k         | QEMU's virt machine (68040) and Amigas (only tried in FS-UAE)   |

## Building and installing

Please read the Fudge Handbook: https://www.fudgeos.com/docs/

## Running Fudge in QEMU with vmctrl

There is a script called vmctrl that you can use to run Fudge as a virtual
machine in QEMU. -x picks the architecture (x86 if left out).

```sh
$ ./vmctrl run -x <architecture>
```

This will start an instance of Fudge called node1. vmctrl help lists all
options, and which storage, network and sound devices an architecture has.

QEMU can not load the multiboot2 configurations (x86-mboot2 and x86_64-mboot2)
directly. They boot from a disk image (-S, see Disk images) or from an ISO made
with make fudge.iso (-i fudge.iso). -u boots the disk through UEFI instead of
the BIOS.

The node will not have any networking abilities by default. The simplest way to
enable networking is the -N flag, which adds a network card on QEMU's user mode
networking and does not need root. ethernet/0 is dynamic in
data/mq/network.mq, so the node asks QEMU for its address with DHCP, gets
10.0.5.1 and uses QEMU as the gateway on 10.0.5.80, so it can reach the outside
world right away. The host can not
connect to the node this way and nodes can not talk to each other.

```sh
$ ./vmctrl run -x <architecture> -N
```

To let nodes talk to each other, use -t and a name. Your user need to be
allowed to create TAP interfaces on your host machine. Typically using sudo will
allow you to do this.

```sh
$ sudo ./vmctrl run -x <architecture> -t <name>
```

There is no DHCP server on the bridge, so give each node a static entry in
data/mq/network.mq (type static with address, gateway 10.0.5.80, netmask
and dns) before building.

Once you started one or more instances of Fudge, each with a different name you
can bridge their networks together with this command.

```sh
$ sudo ./vmctrl connect
```

Now each virtual machine should be able to find and talk to each other. In
order for them to be able to talk to the outside world you need to set up
network address translation on your host machine. This can be done by issuing
the following command:

```sh
$ sudo ./vmctrl nat eth0
```

Replace eth0 with the name of the network interface that is connected to the
internet. You only need to run this command once unless you reboot your host
machine.

## Running the tests

make test builds a second ramdisk (fudge.test.cpio, and fudge.test.iso for
multiboot2 configurations) whose init runs the test programs in test/ instead of
starting the system. test/run boots it in QEMU without a display, reads the
results from the serial port and prints them as each test finishes, in TAP (Test
Anything Protocol), so any TAP consumer can read them:

```sh
$ make test
$ test/run
```

-s sets the number of CPUs (default 4) and -t the timeout in seconds (default 300).
test/run exits with 0 when every test passed, 1 when one failed and 2 when the
boot hung, reported as Bail out! naming the test that was running.

Each test is one TAP test point. What a test prints, the kernel and log messages
and the line naming the test about to run are diagnostics, starting with #.

Each test has a deadline in test/runner.c. A test that passes it is killed and
reported as not ok and hung, and the next test runs. Before the kill, the runner
prints the task and mailbox tables from sysinfo, one line each starting with # dump.
Known problems are tests, not notes: the known list in test/runner.c names each
failing test with the reason it fails. Such a test is reported as not ok with the
reason as its TODO, and once it passes it is reported as not ok, to be taken off
the list.

Where the machine has a sound card (all but arm), test/run records what it plays and
checks that the ramp the audio test plays came out complete and in order, reported as
the test audio-out after the runner's tests. Where it attaches a disk, the test
disks-attached checks that the disks test read it rather than skipped.

## Disk images

You can create a fudge.qcow2 image and install Fudge on it. First build Fudge,
then create the image:

```sh
$ ./vmctrl disk_create
```

Then set it up. This copies the build onto the image (disk_setup_gpt makes a GPT
instead of an MBR) and usually requires root privileges:

```sh
$ sudo ./vmctrl disk_setup fudge.qcow2
```

On arm the disk is an SD card, and QEMU only takes those whose size is a power of
2, so create it with for example ./vmctrl disk_create -s 4G.

-S attaches fudge.qcow2 and -d <disk> another image. Partitions are mounted by
filesystem label, not by position (data/mq/mount.mq): FUDGE_EFI as efi:,
FUDGE_BOOT as boot:, FUDGE_ROOT as root:, FUDGE_HOME as home: and an ISO with the
volume ID FUDGE_MEDIA as media:. disk_setup sets the first three; partitions without one of
these labels are left alone. GRUB loads the kernel, ramdisk and bin/init from
the boot partition.
An image made before labels were added can be labelled in place with e2label and
fatlabel (on the partitions after ./vmctrl disk_connect).

For an Amiga, build m68k-amiga and make a bootable card or disk (needs amitools).
This has not been tried on real hardware yet:

```sh
$ ./vmctrl disk_create -f raw -s 16M -n fudge-amiga
$ ./vmctrl disk_setup_amiga fudge-amiga.raw
$ sudo dd if=fudge-amiga.raw of=/dev/<card> bs=1M conv=fsync
```

## Community

There is a discord server:

Link: https://discord.gg/4nNq6Grhtz

There is also an irc channel:

Server: irc.libera.chat

Channel: #fudge

