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

Fudge runs on several architectures. Each one has a README with its cross
compiler, configurations and how to run it:

| Architecture | Configurations         | Cross compiler      | Notes              |
|--------------|------------------------|---------------------|--------------------|
| x86          | x86-mboot, x86-mboot2  | i386-unknown-elf    | README.x86.md      |
| x86_64       | x86_64-mboot2          | x86_64-unknown-elf  | README.x86_64.md   |
| arm          | arm-integratorcp       | arm-unknown-eabi    | README.arm.md      |
| riscv32      | riscv32-virt           | riscv32-unknown-elf | README.riscv32.md  |
| riscv64      | riscv64-virt           | riscv64-unknown-elf | README.riscv64.md  |
| m68k         | m68k-m68kvirt          | m68k-unknown-elf    | README.m68k.md     |

## Getting the source

```sh
$ git clone https://github.com/jezze/fudge.git
$ cd fudge
```

## Building a cross compiler (crosstool-ng)

Fudge is always built with a cross compiler for its target, also for x86 and
x86_64 on an x86 host. Building one can be a tedious task but luckily there is
a tool called crosstool-ng that automates the entire process.

Download and install crosstool-ng. The recommended version is 1.29.0.

```sh
$ wget http://crosstool-ng.org/download/crosstool-ng/crosstool-ng-1.29.0.tar.bz2
$ tar xjf crosstool-ng-1.29.0.tar.bz2
$ cd crosstool-ng-1.29.0
$ ./configure
$ make
$ sudo make install
```

Create a folder for the toolchain in your home directory and cd to it:

```sh
$ mkdir -p ~/temp/<cross compiler>
$ cd ~/temp/<cross compiler>
```

Configure the toolchain by running:

```sh
$ ct-ng menuconfig
```

This starts the configuration tool. Choose the settings your architecture's
README lists. The resulting name (the tuple) must match the cross compiler in
the table above, since that is what the build calls. Exit the configuration
tool by pressing exit a few times and save the settings when asked.

Start building the cross compiler:

```sh
$ ct-ng build
```

Depending on your system this may take some time, usually around 10-15 minutes.
By default it is installed in ~/x-tools/<cross compiler>/. Please refer to the
crosstool-ng website for more information on how to customize your setup.

Before building Fudge, add the cross compiler to your $PATH. Unless you changed
the install path, this should work:

```sh
$ export PATH=~/x-tools/<cross compiler>/bin:$PATH
```

The change to $PATH disappears when you leave the current session, so you will
need to set it again from time to time.

## Building Fudge

First set the configuration, which is written to mk/config.mk, then build.
make help lists the configurations.

```sh
$ make <configuration>
$ make
```

You should now have a kernel called fudge and a ramdisk image called fudge.cpio
in the top directory of your source tree. make clean removes the build of the
current configuration, so run it before switching to another one.

## Running Fudge in QEMU with vmctrl

There is a script called vmctrl that you can use to run Fudge as a virtual
machine in QEMU. -x picks the architecture (x86 if left out).

```sh
$ ./vmctrl run -x <architecture>
```

This will start an instance of Fudge called node1. Some configurations can not
be loaded by QEMU directly and need a disk or an ISO; their README says so.
vmctrl help lists all options. Which storage, network and sound devices an
architecture has is in its README.

The node will not have any networking abilities by default. The simplest way to
enable networking is the -N flag, which adds a network card on QEMU's user mode
networking and does not need root. ethernet/0 is dynamic in
data/config/network.mq, so the node asks QEMU for its address with DHCP, gets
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
data/config/network.mq (type static with address, gateway 10.0.5.80, netmask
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

-S attaches fudge.qcow2 and -d <disk> another image. Partitions are mounted by
filesystem label, not by position (data/config/mount.mq): FUDGE_EFI as efi:,
FUDGE_BOOT as boot:, FUDGE_ROOT as root:, FUDGE_HOME as home: and an ISO with the
volume ID FUDGE_MEDIA as media:. disk_setup sets the first three; partitions without one of
these labels are left alone. GRUB loads the kernel, ramdisk and bin/init from
the boot partition.
An image made before labels were added can be labelled in place with e2label and
fatlabel (on the partitions after ./vmctrl disk_connect).

## Community

There is a discord server:

Link: https://discord.gg/4nNq6Grhtz

There is also an irc channel:

Server: irc.libera.chat

Channel: #fudge

