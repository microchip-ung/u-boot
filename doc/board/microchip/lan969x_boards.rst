.. SPDX-License-Identifier: GPL-2.0+

LAN969x: adding a board
=======================

U-Boot's LAN969x support is split in two layers, as Sparx5's is
(:doc:`sparx5_boards`), so that a board of one's own can be added next to
Microchip's boards and built from the same tree, without changing or copying
Microchip's board code.

- **The SoC**, ``CONFIG_ARCH_LAN969X``: everything every LAN969x board needs,
  in ``arch/arm/mach-lan969x/`` and the LAN969x drivers.
- **A board target**, chosen under it in ``arch/arm/mach-lan969x/Kconfig``,
  which adds the board's own code, devicetree, environment and defconfig.

One board target is in the tree, ``CONFIG_TARGET_LAN969X``: Microchip's own
boards, in ``board/microchip/lan969x/``. The board is detected at boot, so one
image serves the Sunrise FPGA board, the EV23X71A, the EV89P81A and the
pcb10001, each on its own devicetree; the EV09P11A, which has no DDR, runs the
SRAM-only image.

On LAN969x, U-Boot runs after TF-A, which has trained the DDR already. U-Boot
asks TF-A for the boot source, the DRAM size, the board number and the SRAM
segments, so a board's devicetree has no DDR configuration to carry.

What the SoC provides
---------------------

``ARCH_LAN969X`` selects ARM64, TF-A boot support, driver model, serial support
and the devicetree. Its code, in ``arch/arm/mach-lan969x/``, provides for
every board:

- the memory map;
- the TF-A services: the boot source, the DRAM size, the board number and the
  SRAM segments;
- ``env_get_location()``: the environment's location by boot source, on the
  eMMC, in the QSPI NOR or on the SD card;
- ``reset_cpu``, weak;
- ``dram_init`` and ``dram_init_banksize``: the DRAM size from TF-A, or the
  compile-time default, and the DDR and SRAM banks;
- ``board_quiesce_devices``, which removes the switch before Linux starts;
- ``board_debug_uart_init``, for the console on FC0 (GPIO 3 and 4). It is
  weak: a board whose console is elsewhere implements its own;
- the on-chip OTP: ``lan969x_otp_init()`` and the readers for the MAC
  address, the MAC count, the PCB, the part ID and the serial number,
  declared in ``<asm/arch/soc.h>``;
- the shared configuration header, ``include/configs/lan969x.h``
  (``CONFIG_SYS_CONFIG_NAME`` defaults to ``lan969x``).

``CONFIG_TARGET_LAN969X_SRAM`` builds an image that runs from the on-chip
SRAM only, for a board without DDR.

The SoC's drivers depend on ``ARCH_LAN969X``, not on a board: the clock, SDHCI,
SPI and switch drivers.

What a board provides
---------------------

The same as a Sparx5 board, except for the devicetree's DDR configuration
(see :doc:`sparx5_boards`, *What a board provides*):

A target symbol
    In ``arch/arm/mach-lan969x/Kconfig``, in the "LAN969x board" ``choice``,
    and a ``source`` line for the board's Kconfig next to the one there::

        config TARGET_MYBOARD
                bool "My LAN969x board"

A board directory, ``board/<vendor>/<board>/``
    - ``Kconfig``, inside ``if TARGET_MYBOARD``, setting ``SYS_BOARD`` and
      ``SYS_VENDOR`` (and ``SYS_CONFIG_NAME``, for a configuration header of
      its own);
    - ``Makefile``;
    - a C file with at least ``board_init``. Optional hooks:

      - ``lan969x_board_has_ddr()``, declared in ``<asm/arch/soc.h>``: false
        for a board without DDR, which then gets only the SRAM banks. The
        default is true;
      - ``sparx5_board_switch_init()``, declared in ``<asm/arch/soc.h>``:
        setup the switch's ports need when the switch starts, such as PHYs to
        take out of reset. The switch driver calls it once its core is up and
        before it configures any port. The default does nothing;
      - ``board_late_init``, with ``CONFIG_BOARD_LATE_INIT``, for instance to
        set the MAC addresses from the OTP;
      - ``board_debug_uart_init``, for a console other than the SoC's
        default.
    - its default environment, ``<name>.env``, built in with
      ``CONFIG_ENV_SOURCE_FILE="<name>"``.

    Microchip's board directory also builds ``board/mscc/common/fdt_env.c``
    in, which provides ``ft_board_setup()`` for ``CONFIG_OF_BOARD_SETUP``.
    The LAN969x defconfigs leave that option off, so a board of one's own
    need not carry it.

A devicetree, ``arch/arm/dts/<board>.dts``
    Including ``lan969x_a0.dtsi`` and ``lan969x.dtsi``, and listed in
    ``arch/arm/dts/Makefile`` under the board's target symbol. It needs the
    console and the boot flash enabled, and, for networking, ``&switch`` with
    a node per port (``reg``, ``phys``, ``phy-handle``, and optionally a
    ``label``) and the PHYs on the ``mdioN`` buses they sit on. Microchip's
    boards' devicetrees, such as ``lan969x_ev23x71a.dts``, show a management
    port.

A defconfig, ``configs/<board>_defconfig``
    Setting ``CONFIG_ARCH_LAN969X``, ``CONFIG_TARGET_MYBOARD``,
    ``CONFIG_DEFAULT_DEVICE_TREE``,
    ``CONFIG_ENV_SOURCE_FILE``, ``CONFIG_TFABOOT``, the environment drivers for
    the boot media the board supports (``CONFIG_ENV_IS_IN_MMC``,
    ``_SPI_FLASH``, ``_FAT``) and the drivers the board uses. Keep it
    minimised with ``make savedefconfig``.

A template
----------

There is no LAN969x example board in the tree. The Sparx5 example board
(:doc:`sparx5_boards`, *The example board*) shows the four places a board
takes -- the target symbol, the board directory, the devicetree and the
defconfig -- and serves as the template, with these differences:

- the target goes in ``arch/arm/mach-lan969x/Kconfig``'s board choice, and
  the defconfig sets ``CONFIG_ARCH_LAN969X`` instead of ``CONFIG_ARCH_SPARX5``;
- the devicetree includes ``lan969x_a0.dtsi`` and ``lan969x.dtsi``, and has no
  DDR configuration;
- the defconfig starts from ``mchp_lan969x_defconfig`` rather than the Sparx5
  one, keeping ``CONFIG_TFABOOT`` and the environment drivers.

Building
--------

Every board has its own defconfig, so each image is one out-of-tree build::

    export ARCH=arm CROSS_COMPILE=aarch64-linux-
    make O=build/myboard myboard_defconfig
    make O=build/myboard -j$(nproc)

``build/myboard/u-boot.bin`` is the image TF-A starts. Microchip's
configurations are ``mchp_lan969x_defconfig``, its SRAM-only variant
``mchp_lan969x_sram_defconfig``, and ``mchp_lan969x_signed_defconfig``, which
verifies the signature of the images it boots.

The switch command
------------------

``switch`` shows the switch's ports and how they are wired, under the labels
the port nodes give them; it works on LAN969x as on Sparx5 (see
:ref:`sparx5-switch-command`). On LAN969x, ``switch map`` leaves the Device
column as ``-``.
