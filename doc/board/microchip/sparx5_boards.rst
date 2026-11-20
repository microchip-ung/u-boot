.. SPDX-License-Identifier: GPL-2.0+

Sparx5: adding a board
======================

U-Boot's Sparx5 support is split in two layers, so that a board of one's own
can be added next to Microchip's reference boards and built from the same
tree, without changing or copying Microchip's board code.

- **The SoC**, ``CONFIG_SOC_SPARX5``: everything every Sparx5 board needs, in
  ``arch/arm/mach-sparx5/`` and the Sparx5 drivers.
- **A board target**, which selects ``SOC_SPARX5`` and adds the board's own
  code, devicetree, environment and defconfig.

Two board targets are in the tree:

``CONFIG_TARGET_SPARX5``
    Microchip's reference boards, the pcb134, the pcb135 and the EDS-X
    evaluation system, in ``board/mscc/sparx5/``. The board is detected at
    boot, so the ``mscc_sparx5_pcb13x_*`` images serve all three.

``CONFIG_TARGET_SPARX5_EXAMPLE``
    A minimal board built on the SoC alone, in
    ``board/microchip/sparx5_example/``, as a template (`The example board`_).

This follows the split the MIPS VCore-III boards already use
(``SOC_VCOREIII`` in ``arch/mips/mach-mscc/Kconfig``).

What the SoC provides
---------------------

``SOC_SPARX5`` selects the CPU, interrupt controller, driver model and serial
support, the ``boot0`` hook and the early and late architecture hooks. Its
code, in ``arch/arm/mach-sparx5/``, provides for every board:

- the memory map, MMU and cache setup, and ``reset_cpu``;
- ``boot0``: faster SPI NOR reads, the instruction cache, the debug UART, the
  generic timer and the interrupt controller's reset;
- ``dram_init``, which trains the DDR controller with the configuration in the
  devicetree's DDR node and tests the data and address buses. With
  ``CONFIG_SPARX5_SKIP_DRAM_INIT`` it only reads the size, for an image
  entered into DRAM that is already trained;
- ``arch_misc_init``: the second CPU's start, and the LCPLL's fractional mode
  from the reference clock strap;
- ``arch_early_init_r``: the SPI boot master's chip-select mask, once U-Boot no
  longer runs from the SPI NOR;
- ``external_cs_manage``: SPI chip-select ownership between the two SPI
  controllers;
- ``board_quiesce_devices``, which removes the switch before Linux starts;
- ``board_debug_uart_init``, for the console on GPIO 10 and 11. It is weak: a
  board whose console is elsewhere implements its own;
- the environment callbacks that keep ``mmc_bak`` and ``nand_bak`` in step
  with ``mmc_cur`` and ``nand_cur``;
- the shared configuration header, ``include/configs/sparx5.h``
  (``CONFIG_SYS_CONFIG_NAME`` defaults to ``sparx5``).

The SoC's drivers depend on ``SOC_SPARX5``, not on a board: the clock,
pin control, serial GPIO, SDHCI and switch drivers.

What a board provides
---------------------

A target symbol
    In ``arch/arm/Kconfig``, in the target ``choice``, selecting
    ``SOC_SPARX5``, and a ``source`` line for the board's Kconfig::

        config TARGET_MYBOARD
                bool "My Sparx5 board"
                select SOC_SPARX5

A board directory, ``board/<vendor>/<board>/``
    - ``Kconfig``, inside ``if TARGET_MYBOARD``, setting ``SYS_BOARD`` and
      ``SYS_VENDOR`` (and ``SYS_CONFIG_NAME``, for a configuration header of
      its own);
    - ``Makefile``;
    - a C file with at least ``board_init``. Optional hooks:

      - ``sparx5_board_switch_init()``, declared in ``<asm/arch/sparx5.h>``:
        setup the switch's ports need when the switch starts, such as PHYs to
        take out of reset or a serial GPIO controller carrying their signals.
        The switch driver calls it once its core is up and before it
        configures any port. The default does nothing;
      - ``board_late_init``, with ``CONFIG_BOARD_LATE_INIT``;
      - ``board_debug_uart_init``, for a console other than the SoC's
        default.
    - its default environment, ``<name>.env``, built in with
      ``CONFIG_ENV_SOURCE_FILE="<name>"``.

    A board in a vendor directory of its own does not get
    ``board/mscc/common/``, and with it ``ft_board_setup``: leave
    ``CONFIG_OF_BOARD_SETUP`` off, or implement it.

A devicetree, ``arch/arm/dts/<board>.dts``
    Including ``mscc,sparx5.dtsi``, and listed in ``arch/arm/dts/Makefile``
    under the board's target symbol. It needs:

    - the DDR node's configuration (``&ddr``: ``microchip,mem-size``,
      ``-speed``, ``-bus-width``, ``-name`` and the register groups), which
      ``dram_init`` reads on every boot. The reference boards' DDR fragments
      (``mscc,sparx5_ddr3.dtsi``, ``mscc,sparx5_pcb8415_ddr3.dtsi``) show the
      format;
    - ``&uart0`` enabled, and the boot SPI NOR under ``&spi0``;
    - for networking, ``&switch`` with a node per port (``reg``,
      ``phy-handle``, ``phys``, ``microchip,bandwidth``, and optionally a
      ``label``, the port's name in the ``switch`` command's output, such as
      its front-panel name) and the PHYs on the
      ``mdioN`` buses they sit on. ``mscc,sparx5_edsx.dtsi`` describes the
      port properties.

A defconfig, ``configs/<board>_defconfig``
    Setting ``CONFIG_TARGET_MYBOARD``, ``CONFIG_DEFAULT_DEVICE_TREE``,
    ``CONFIG_ENV_SOURCE_FILE``, ``CONFIG_TEXT_BASE`` (``0x00000000`` for an
    image booted from the SPI NOR) and the drivers the board uses. Keep it
    minimised with ``make savedefconfig``.

With LAN8044 PHYs, ``CONFIG_PHY_MICROCHIP_LAN80XX`` drives them, and
``CONFIG_PHY_MICROCHIP_LAN80XX_MCU_DFU`` adds clause-73 negotiation and
clause-72 training. ``CONFIG_CMD_MALIBU_PROBE`` and ``CONFIG_CMD_MALIBU_DEBUG``
add their bring-up and characterisation commands (:doc:`sparx5_lan8044`).

The example board
-----------------

``board/microchip/sparx5_example/``, ``arch/arm/dts/sparx5_example.dts`` and
``configs/mscc_sparx5_example_defconfig`` are a complete minimal board:

- a ``board_init`` that does nothing, and a three-line environment;
- the console, DDR and SPI NOR with the environment;
- the switch with one port, the NPI port: chip port 64, 1G SGMII on 6G
  SerDes 0 to a VSC8221 copper PHY at address 28 on ``mdio3``, whose pins are
  muxed in the devicetree.

Its devicetree describes those parts of the EDS-X evaluation system (its DDR3,
its NOR, and its copper management port), so its image runs on an EDS-X. Copy the
four places above under a name of one's own and change the devicetree to
describe the board.

Building each board from one tree
---------------------------------

Every board has its own defconfig, so each image is one out-of-tree build::

    export ARCH=arm CROSS_COMPILE=aarch64-linux-
    for b in mscc_sparx5_pcb13x_emmc mscc_sparx5_example; do
            make O=build/$b ${b}_defconfig
            make O=build/$b -j$(nproc)
    done

Each ``build/<board>/u-boot.bin`` is then the image to write to the board's
SPI NOR, at offset 0.

For an image to load into DRAM that is already trained, over JTAG, build the
board's defconfig with a DRAM load address, without DDR training and without
the environment in flash::

    make O=build/myboard_ram myboard_defconfig
    scripts/config --file build/myboard_ram/.config \
            --set-val TEXT_BASE 0x742000000 \
            --enable SPARX5_SKIP_DRAM_INIT \
            --disable ENV_IS_IN_SPI_FLASH
    make O=build/myboard_ram olddefconfig
    make O=build/myboard_ram -j$(nproc)

``mscc_sparx5_pcb13x_ram_defconfig`` is the reference boards' version of that
image.
