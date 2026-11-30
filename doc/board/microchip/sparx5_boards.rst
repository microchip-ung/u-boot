.. SPDX-License-Identifier: GPL-2.0+

Sparx5: adding a board
======================

U-Boot's Sparx5 support is split in two layers, so that a board of one's own
can be added next to Microchip's reference boards and built from the same
tree, without changing or copying Microchip's board code.

- **The SoC**, ``CONFIG_ARCH_SPARX5``: everything every Sparx5 board needs, in
  ``arch/arm/mach-sparx5/`` and the Sparx5 drivers.
- **A board target**, chosen under it in ``arch/arm/mach-sparx5/Kconfig``,
  which adds the board's own code, devicetree, environment and defconfig.

This is how ARM SoC families are organised in U-Boot generally (Rockchip,
AT91 and others): the family is an ``ARCH_`` symbol in the target choice of
``arch/arm/Kconfig``, and its boards a second choice in the family's machine
directory. Two board targets are in the tree:

``CONFIG_TARGET_SPARX5``
    Microchip's reference boards, the pcb134, the pcb135 and the EDS-X
    evaluation system, in ``board/mscc/sparx5/``. The board is detected at
    boot, so the ``mscc_sparx5_pcb13x_*`` images serve all three.

``CONFIG_TARGET_SPARX5_EXAMPLE``
    A minimal board built on the SoC alone, in
    ``board/microchip/sparx5_example/``, as a template (`The example board`_).

What the SoC provides
---------------------

``ARCH_SPARX5`` selects the CPU, interrupt controller, driver model and serial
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

The SoC's drivers depend on ``ARCH_SPARX5``, not on a board: the clock,
pin control, serial GPIO, SDHCI and switch drivers.

What a board provides
---------------------

A target symbol
    In ``arch/arm/mach-sparx5/Kconfig``, in the "Sparx5 board" ``choice``,
    and a ``source`` line for the board's Kconfig next to the others there::

        config TARGET_MYBOARD
                bool "My Sparx5 board"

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
      port properties. An SFP cage wired straight to the SerDes has no PHY
      (`SFP cages without a PHY`_).

A defconfig, ``configs/<board>_defconfig``
    Setting ``CONFIG_ARCH_SPARX5``, ``CONFIG_TARGET_MYBOARD``,
    ``CONFIG_DEFAULT_DEVICE_TREE``,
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

SFP cages without a PHY
-----------------------

An SFP cage can sit straight on one of the Sparx5's SerDes, with no PHY
between, as the PCB135's four SFP28 cages do on the 25G SerDes 29 to 32
(chip ports 60 to 63). The network can then run over the cage: the port reads
its link from the switch's own PCS, and its rate from the module.

The port's node has no ``phy-handle``. It gives:

- ``phys = <IF_SFI FA_SERDES_TYPE_25G n>`` (or ``FA_SERDES_TYPE_10G``) for a
  BaseR port on SerDes *n*;
- ``microchip,bandwidth``, the highest rate the port runs and the one the
  switch's calendar is laid out for;
- optionally ``microchip,host-fec``: ``"kr"`` for clause 74, which is the
  default at 25G, or ``"none"``, the default at 10G. On a port without a PHY
  it is the FEC on the line, which the link partner must run too;
- optionally ``microchip,line-aneg = "off"``, to keep a 1G port from
  negotiating (see below);
- ``sfp``, a phandle to an ``sff,sfp`` node, as Linux describes a cage, with
  any of:

  - ``tx-disable-gpios``: the module's transmitter disable, held asserted
    until the network start brings the port up;
  - ``mod-def0-gpios``: the module's presence;
  - ``i2c-bus``: the I2C bus to the module's ID EEPROM.

From ``mscc,sparx5_pcb135.dtsi``, where the cage signals are on the third
serial GPIO controller, three bits per port, and each cage has a channel of
an I2C mux::

    sfp_eth60: sfp-eth60 {
            compatible = "sff,sfp";
            i2c-bus = <&i2c_sfp1>;
            tx-disable-gpios = <&sgpio2 28 GPIO_ACTIVE_LOW>;
            mod-def0-gpios = <&sgpio2 60 GPIO_ACTIVE_LOW>;
    };

    port60: port@60 {
            reg = <60>;
            label = "SFP0";
            microchip,bandwidth = <25000>;
            phys = <IF_SFI FA_SERDES_TYPE_25G 29>;
            sfp = <&sfp_eth60>;
    };

A serial GPIO pin is *bit* × 32 + *port*, so bit 1 of port 28 is pin 60. The
cages' I2C mux there is ``i2c-mux-pinctrl``: the controller's clock goes out
on one pin per cage, the pin's ``twi_scl_m`` function with ``output-high``
selecting its cage.

The drivers are ``CONFIG_MSCC_SGPIO`` for the serial GPIO controller, and
``CONFIG_DM_I2C``, ``CONFIG_SYS_I2C_DW``, ``CONFIG_I2C_MUX`` and
``CONFIG_I2C_MUX_PINCTRL`` (or ``CONFIG_I2C_MUX_GPIO`` for a GPIO mux) for the
module's EEPROM.

At the first network start, each such port with a module:

- runs at the module's rate where that is below ``microchip,bandwidth``, from
  the nominal rate in its ID EEPROM: a 1G module in a 25G cage runs at 1G;
- at 10G and 25G, takes the SerDes preset for the module: SR for an optical
  module, DAC for a direct-attach cable.

Then every port without a PHY has its module's transmitter turned on and is
configured, and all are given one shared wait for their links, which ends as
soon as all are up. The rate and preset are read once per boot; ``sparx5_rate``
and ``sparx5_fec`` change them by hand until reboot.

A gigabit port, a BaseR port run at 1G included, runs 1000BASE-X. It
negotiates with clause 37, advertising full duplex, as a partner switch port
normally expects, unless ``microchip,line-aneg = "off"`` (or ``sparx5_aneg
<port> line-off``) keeps it forced, or its module is 1000BASE-T copper,
whose host side varies from module to module and which stays forced. A
partner must do the same: one negotiating end and one forced end do not
link. The port is up when the gigabit PCS is in sync and has the link, and,
when it negotiates, negotiation has completed without a remote fault from
the partner. A 10G or 25G port is up when its transmit monitor sees only
idles.

``i2c reset``, on the controller's bus (``i2c dev 0``), clocks free a device
that holds the I2C data line low, from the ``gpio`` pin state and ``gpios``
the controller's node gives for that.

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

.. _sparx5-switch-command:

The switch command
------------------

``switch`` shows the switch's ports, for bringing a board up and checking it
afterwards. It needs no options in the defconfig: it is built with the switch
driver.

::

    switch [ports] [-d] [<ports>]     each port's state (the default)
    switch map [<ports>]              how each port is wired
    switch sfp [<ports>]              each SFP cage and its module

``<ports>`` is a chip port, a range or a list, as in ``59``, ``56-59`` or
``56,58,60-63``; without it every port in the devicetree is shown. Options
start with ``-`` and may come before or after the port list.

Port labels
~~~~~~~~~~~

Each port is named by its devicetree node's ``label`` property, typically the
name on the front panel::

    port59: port@59 {
            reg = <59>;
            label = "S1-SFP0";
            ...
    };

A port without a ``label`` has none in the ``switch`` output, and is shown as
``Port N`` in the port lines the network start prints. The label names the
port and nothing else: the driver does not look at it otherwise.

switch ports
~~~~~~~~~~~~

One line per port, the same line the network start prints for it, under its
label and chip port::

    => switch 59,60,64
    Label    Port  Link  Rate Intf   FEC         Host        Line        Media       PHY
    S1-SFP0    59  Up    25G SFI    rs/cl74     host:fixed  line:an     25g-dac2m   LAN8044 @24
    S2-SFP3    60  Down  25G SFI    rs/-        host:fixed              25g-dac1m   LAN8044 @31
                    PHY: host link down
    NPI        64  Up     1G SGMII                                                  Vitesse VSC8221 @28

On the PCB135, whose cages have no PHY (`SFP cages without a PHY`_), with a
DAC in SFP0, 1G modules in SFP1 and SFP2, and SFP3 empty::

    => switch 60-63
    Label    Port  Link  Rate Intf   FEC         Host        Line        Media       PHY
    SFP0       60  Up    25G SFI    cl74                                dac         SFP
    SFP1       61  Up     1G SFI                                                    SFP
    SFP2       62  Up     1G SFI                                                    SFP
    SFP3       63  Down  25G SFI    cl74                                            SFP (empty)

=============  ================================================================
Column         Meaning
=============  ================================================================
``Label``      the port's ``label`` property
``Port``       the chip port
``Link``       the link as it is when the command runs: a LAN8044's line side
               as the PHY reports it, another PHY's link bit, and for a port
               without a PHY what the switch end reads
``Rate``       the rate the port runs
``Intf``       its interface to the PHY, or to the module for a cage without
               one: ``SGMII``, ``SFI`` (BaseR) and so on
``FEC``        for a LAN8044, the FEC each side runs, line then host, as read
               back from the PHY: ``rs`` RS-FEC, ``cl74`` clause 74, ``-``
               none. For a cage without a PHY, the one FEC it runs on its
               line, at 10G and 25G
``Host``       for a LAN8044, how its host link came up: ``host:fixed``
               forced, ``host:an`` negotiated, ``host:an+tr`` negotiated and
               trained, ``host:fixed!`` forced after a negotiation that did
               not complete
``Line``       the same for its line side, where the cage holds a DAC; blank
               where the line cannot negotiate. For a cage without a PHY at
               1G, ``line:an`` when it negotiates clause 37, ``line:fixed``
               when it does not
``Media``      for a LAN8044, the line equaliser preset; a ``*`` marks one set
               in the devicetree rather than taken from the module. For a
               cage without a PHY, at 10G and 25G, the SerDes preset taken
               from the module: ``sr`` or ``dac``
``PHY``        the PHY and its address on its MIIM bus; ``, 1000BASE-T``
               follows for a copper SFP. For a cage without a PHY that can
               tell whether it holds a module, ``SFP``, or ``SFP (empty)``
=============  ================================================================

Before the first network start the ports are not configured yet, and each
line reads ``not started``.

For a LAN8044 port, a second line, ``PHY: ...``, follows when the PHY reports
something the first line does not show:

- ``host link down``: the PHY does not see the switch on the host link;
- ``line high BER``: the line is locked, but at a high bit error rate;
- ``PHY runs <rate>``: the PHY runs another rate than the port;
- ``PCS not enabled`` or ``state not readable``.

A port whose PHY reports nothing out of the ordinary gets no second line.

**-d** (detailed) gives every port the second line, whatever its state, with
the details of its physical connection as its PHY reports them::

    => switch -d 59,64
    Label    Port  Link  Rate Intf   FEC         Host        Line        Media       PHY
    S1-SFP0    59  Up    25G SFI    rs/cl74     host:fixed  line:an     25g-dac2m   LAN8044 @24
                    PHY: 25G aneg 25G, line up, host up, fec rs/cl74
    NPI        64  Up     1G SGMII                                                  Vitesse VSC8221 @28
                    PHY: link up, autoneg complete

For a LAN8044, that is the rate its PCS runs, whether its line negotiates and
what it resolved to (``forced``, ``aneg <rate>``, or ``aneg ..`` while
unresolved), each side's link (``up/HIBER`` for a line locked at a high bit
error rate) and each side's FEC. For a clause-22 PHY it is the link and
negotiation state in its status register; a port without a PHY reads
``PHY: none``.

switch map
~~~~~~~~~~

How each port is wired, from the devicetree, valid straight after boot::

    => switch map 59,64
    Label    Port  Device    SerDes   Intf    Max  PHY                        Negotiation
    S1-SFP0    59  DEV25G_3  25G #28  SFI     25G  miim-bus1 @24 LAN8044      host:off line:on
    NPI        64  DEV2G5_64 6G #0    SGMII    1G  miim-bus2 @28 Vitesse VSC8221
    CPU port 65

=================  ============================================================
Column             Meaning
=================  ============================================================
``Device``         the port's switch device for its interface: ``DEV10G_N``
                   or ``DEV25G_N`` for a BaseR port, which runs on its
                   ``DEV2G5`` instead while at 1G, and ``DEV2G5_N`` for any
                   other
``SerDes``         the SerDes type and number from the port's ``phys``
``Intf``           its interface to the PHY
``Max``            the highest rate, ``microchip,bandwidth``
``PHY``            the MIIM bus and address of the port's PHY, as ``mdio``
                   takes them, and the PHY
``Negotiation``    for a LAN8044, whether its host and line links are to
                   negotiate (``microchip,host-aneg``, ``microchip,line-aneg``);
                   for a cage without a PHY, whether it negotiates at 1G
                   (``microchip,line-aneg``)
=================  ============================================================

switch sfp
~~~~~~~~~~

Each SFP cage, a LAN8044's or one on the SerDes without a PHY
(`SFP cages without a PHY`_): its signals, then what the module's ID EEPROM
says it is. Without ``<ports>`` every port with a cage is shown; a port asked
for by number that has none reads ``no SFP cage``::

    => switch sfp 59,60
    Label    Port  Cage
    S1-SFP0    59  module present, transmitter on, tx_fault 0, rx_los 0
      id 0x03  connector 0x21  rate 25500 Mb/s  copper length 2 m
      compliance 00 00 00 00 00 04 00 00  ext 0x0d
      module   direct-attach cable, runs 25G
      vendor   "FS"
      part     "S28-PC02"
      rev      "A"
      serial   "F2032660188-1"
    S2-SFP3    60  cage empty, transmitter on, tx_fault 1, rx_los 1

A LAN8044's cage is read through the PHY, its presence, transmitter
disable, transmitter fault and loss-of-signal pins and its module over the
PHY's I2C bridge, as ``malibu_sfp`` reads it. A cage on the SerDes shows
the signals its ``sff,sfp`` node gives, presence and the transmitter, and
reads its module over its ``i2c-bus``.

The module lines are its SFF-8472 code bytes and names, and on the
``module`` line what it is, with the rate the port would run it at: a
direct-attach cable or an optical module at 10G and 25G, or the 1000BASE
kind of a 1G module.
