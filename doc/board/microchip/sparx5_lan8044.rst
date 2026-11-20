.. SPDX-License-Identifier: GPL-2.0+

Sparx5 EDS-X with LAN8044 (Malibu-25) PHY cards
===============================================

The EDS-X evaluation system (EVB-VSC7558TSN, PCB8415) carries a Sparx5 VSC7558
switch with two slots for plug-in PHY cards. With LAN8044 (Malibu-25) cards in
those slots, the EDS-X gets eight 25G SFP28 front ports. This page covers the
cards, what U-Boot does with them, how the devicetree describes them, and the
commands for bringing them up and examining them.

The Sparx5 reference boards (pcb134, pcb135) and the EDS-X share the
``mscc_sparx5_pcb13x_*`` images. The board is told apart at boot, and each gets
its own devicetree.

Hardware
--------

The EDS-X base board
~~~~~~~~~~~~~~~~~~~~

- Sparx5 VSC7558 switch, with SPI NOR flash, eMMC and DDR3 (1250 MT/s).
- A copper management port: chip port 64, a VSC8221 PHY on the third MIIM
  controller (``mdio3``), SGMII to the switch. It is the port U-Boot uses when
  no front port is cabled.
- Two plug-in slots for PHY cards, *Slot 1* and *Slot 2*, on the left side of
  the board. Each connects four Sparx5 25G SerDes lanes, the first MIIM
  controller (``mdio0``) and power to the card.

The LAN8044 card (EV57U68A)
~~~~~~~~~~~~~~~~~~~~~~~~~~~

Each card carries one LAN8044 quad-channel PHY and four SFP28 cages, and has
EV57U68A silk-screened on it. (Microchip's reference software uses that name to
identify the card, though its port tables are named after EV57U67A.)

Each LAN8044 channel sits between one switch port and one cage:

- the **host side** is a 25G BaseR link over the board to the Sparx5;
- the **line side** goes to the SFP28 cage, to a DAC, an optical module or a
  copper (1000BASE-T) SFP.

The two sides are configured together but run their own SerDes, PCS and FEC.
The LAN8044 runs as a PCS retimer: frames pass from one side to the other
without a MAC in between.

Fitting the cards
~~~~~~~~~~~~~~~~~

Each LAN8044 card has four SFP28 cages and plugs into *Slot 1* or *Slot 2* on
the left side of the EDS-X. Each slot has five connectors, which the card's own
connectors match:

==========  ====================  ==================
Slot        Marked connectors     Unmarked connector
==========  ====================  ==================
*Slot 1*    S25, S26, S27, S28    rightmost: power
*Slot 2*    S29, S30, S31, S32    rightmost: power
==========  ====================  ==================

The marked connectors are numbered after the Sparx5 SerDes lanes they carry,
S25 being lane 25, so *Slot 1* feeds chip ports 56-59 and *Slot 2* chip ports
60-63 (see `Ports and addresses`_). The rightmost connector of each slot is
unmarked and carries the card's power.

Fit and remove cards with the EDS-X powered off: the power connector is part
of the same slot. Either slot can be left empty, and its four ports then have
no PHY.

U-Boot does not detect the cards: the devicetree describes both slots as fitted
with LAN8044 cards (see `Devicetree`_). Microchip's Linux reference software
does detect them, from an EEPROM on each slot's I2C bus at address 0x57; where
that EEPROM cannot be read, it falls back to the U-Boot environment variables
``plugin_module`` (slot 1) and ``plugin_module2`` (slot 2), for example
``env set plugin_module EV57U68A``.

Ports and addresses
~~~~~~~~~~~~~~~~~~~

Within each card the channels are wired in reverse, so the leftmost cage is the
highest MIIM address:

====  ============  ====  =========  ===========  ===========
Slot  Cage          MIIM  Chip port  Sparx5 lane  LAN8044 ch.
====  ============  ====  =========  ===========  ===========
1     SFP3 (left)   27    56         25           3
1     SFP2          26    57         26           2
1     SFP1          25    58         27           1
1     SFP0 (right)  24    59         28           0
2     SFP3 (left)   31    60         29           3
2     SFP2          30    61         30           2
2     SFP1          29    62         31           1
2     SFP0 (right)  28    63         32           0
====  ============  ====  =========  ===========  ===========

The MIIM controller for the cards is at ``0x6110102b0``; the bring-up commands
take that address and a list of MIIM addresses.

What the LAN8044 gives the EDS-X
--------------------------------

- **1G, 10G and 25G** on every front port, chosen per port, and changeable at
  run time. A port's host and line sides always run the same rate, as the
  LAN8044 requires; only their format (media and FEC) can differ.
- **FEC per side:** clause 74 (BASE-R) at 10G and 25G, and RS-FEC (clause 91)
  at 25G, chosen apart for the host and line sides.
- **Clause-73 auto-negotiation with clause-72 link training** on the line
  side, so a DAC link comes up against a partner left on its default
  auto-negotiation, as 25GBASE-CR expects. The LAN8044 runs negotiation and
  training on an on-die MCU, whose firmware U-Boot downloads on every power-on;
  the chip keeps no copy of its own.
- **SFP module awareness:** U-Boot reads each module's ID EEPROM and sets the
  line side's equaliser and rate from it, so DACs of different lengths,
  optics and copper SFPs work without a devicetree change.
- **Copper SFPs:** a 1000BASE-T module runs the line side in SGMII with
  clause 37.

What U-Boot does with the cards
-------------------------------

Network boot
~~~~~~~~~~~~

The main use is network boot over a front port: ``dhcp``, ``tftp`` and
``ping`` work through any cabled 25G, 10G or 1G port, as they do through the
management port. The images' update scripts (``nor_dlup`` and the like) use
``dhcp`` and so work over the front ports too.

At the first network start of a boot, U-Boot brings every port up:

#. It downloads the MCU firmware into each LAN8044 package that needs it.
#. For each port with a LAN8044, it reads the module in the cage and chooses
   the rate and line equaliser (see `How a port's settings are chosen`_), then
   configures both sides of the channel, once per boot.
#. It brings up the switch end of each host link.
#. It negotiates each line side that has a DAC in its cage, with clause 73 and
   clause-72 training. A line that does not negotiate within 3 s runs forced at
   the port's rate.
#. It prints one line per port.

Later network starts in the same boot leave the configuration as it is, so
they are quick and do not disturb working links. Once the line side has
negotiated, the LAN8044 negotiates it again by itself whenever the partner's
link drops and returns.

Reading the port line
~~~~~~~~~~~~~~~~~~~~~

::

    S1-SFP3   Up    25G SFI    rs/cl74     host:fixed  line:an     25g-dac2m   LAN8044 @27

=================  ===============================================================
Field              Meaning
=================  ===============================================================
``S1-SFP3``        the port's label, its node's ``label`` property, or
                   ``Port 56`` for a port without one
``Up``/``Down``    the port's link, as the switch sees it
``25G SFI``        the port's rate and interface
``rs/cl74``        the FEC each LAN8044 side runs, line then host, as read back
                   from the PHY: ``rs`` RS-FEC, ``cl74`` clause 74, ``-`` none
``host:...``       how the host link came up: ``fixed`` forced by the devicetree,
                   ``an`` negotiated, ``an+tr`` negotiated and trained,
                   ``fixed!`` forced after a negotiation that did not complete
``line:...``       the same for the line side; blank where the line cannot
                   negotiate (optics, 1G, empty cage)
``25g-dac2m``      the line equaliser preset in use; a ``*`` marks one set by the
                   devicetree rather than read from the module
``LAN8044 @27``    the PHY and its MIIM address; ``, 1000BASE-T`` follows for a
                   copper SFP
=================  ===============================================================

``switch`` (or ``switch ports``) shows the same line again at any time, under
each port's label and with its link read at that moment, and adds a line where
the LAN8044 reports what the first does not show: its host link down, a high
bit error rate on the line, or another rate than the port's. ``switch -d``
adds that line for every port, with the details of the port's physical
connection as its PHY reports them. ``switch map`` shows how each port is
wired: its switch device, SerDes, PHY and MIIM bus.

How a port's settings are chosen
--------------------------------

Rate
~~~~

A port runs at its devicetree rate (``microchip,bandwidth``), unless the module
in its cage cannot run that fast. Then it runs at the module's rate, taken
from the nominal bit rate in the module's ID EEPROM: 25G from 25 GBd, 10G from
10 GBd, 1G below. A 1G optic or a copper SFP in a 25G port therefore comes up
at 1G with no devicetree change. The rate is never raised above the
devicetree's. An empty cage, or a module whose EEPROM cannot be read, keeps the
devicetree rate.

The link partner must run the same rate. A partner that cannot read the module
in its own cage may stay at its highest rate and need forcing.

Line equaliser preset
~~~~~~~~~~~~~~~~~~~~~

The line side's transmit taps and receive equalisation follow, in order of
precedence:

#. the PHY node's ``microchip,line-media``, if set;
#. otherwise the module, from its ID EEPROM:

   ================================  =============  ====================
   Module                            at 25G         at 10G / 1G
   ================================  =============  ====================
   DAC, 1 m                          ``25g-dac1m``  ``dac`` / ``sr``
   DAC, any other or unknown length  ``25g-dac2m``  ``dac`` / ``sr``
   Optic (SR, LR, ER)                ``25g-sr``     ``sr``
   1000BASE-T copper SFP             (not used)     ``1000base-t`` at 1G
   ================================  =============  ====================

#. otherwise, with the cage empty or the module not recognised, the rate's
   default: ``25g-dac1m`` at 25G, ``dac`` at 10G, ``sr`` at 1G.

A copper SFP gets ``1000base-t`` at 1G whatever the devicetree sets, since its
PHY needs the line side in SGMII.

Line negotiation
~~~~~~~~~~~~~~~~

The line side negotiates where the cage holds a DAC and the port runs 10G or
25G, unless the devicetree turns it off. It advertises only the port's own rate,
with RS-FEC at 25G. Optics, 1G and empty cages stay forced.

Devicetree
----------

The EDS-X devicetree is ``arch/arm/dts/sparx5_edsx.dts``; the board
description, including the cards, is ``arch/arm/dts/mscc,sparx5_edsx.dtsi``.

How the defaults are set
~~~~~~~~~~~~~~~~~~~~~~~~

Each front port is a switch port node with its rate, its SerDes and a
``phy-handle`` to its LAN8044 channel on ``mdio0``::

    &switch {
        ethernet-ports {
            port56: port@56 {
                reg = <56>;
                label = "S1-SFP3";
                microchip,bandwidth = <25000>;
                phy-handle = <&phy27>;
                phys = <IF_SFI FA_SERDES_TYPE_25G 25>;
                microchip,host-aneg = "off";
            };
            ...
        };
    };

    &mdio0 {
        status = "okay";
        phy27: ethernet-phy@27 { reg = <27>; };
        ...
    };

As shipped, every front port runs 25G with a forced host link, and every PHY
node is empty: the line settings come from the module in the cage, since what
sits in a cage is not part of the board.

Port node properties
~~~~~~~~~~~~~~~~~~~~

These go in the switch's ``port@N`` node.

=======================  =====================================  ========================
Property                 Values                                 Default
=======================  =====================================  ========================
``phys``                 ``<IF_SFI FA_SERDES_TYPE_25G lane>``:  (required)
                         a BaseR port and its Sparx5
                         SerDes lane
``microchip,bandwidth``  ``<1000>``, ``<10000>``, ``<25000>``   1000 (a port without it
                         (Mb/s): the most the port runs         keeps 1G behaviour)
``microchip,host-fec``   ``"none"``, ``"kr"`` (clause 74)       ``"kr"`` at 25G,
                                                                ``"none"`` below
``microchip,host-aneg``  ``"on"``, ``"off"``                    ``"on"``; the EDS-X sets
                                                                ``"off"``
``microchip,line-aneg``  ``"on"``, ``"off"``                    ``"on"``
``label``                a string: the port's name in the       none; the EDS-X names
                         ``switch`` command's output            its ports by slot and
                                                                cage (``S1-SFP3``)
=======================  =====================================  ========================

``microchip,host-aneg`` negotiates the host link -- the board trace between the
Sparx5 and the LAN8044 -- with clause 73 at 10G and 25G. The EDS-X keeps it
forced: the trace is fixed, so a negotiation there settles nothing.

``microchip,line-aneg = "off"`` keeps the line side forced, for a partner that
is forced too.

PHY node properties
~~~~~~~~~~~~~~~~~~~

These go in the LAN8044 channel's ``ethernet-phy@N`` node on ``mdio0``, and
override what the module would give.

=========================  ==============================  ======================
Property                   Values                          Default
=========================  ==============================  ======================
``microchip,line-media``   ``"sr"``, ``"dac"``,            from the module, else
                           ``"25g-sr"``, ``"25g-dac1m"``,  the rate's (see
                           ``"25g-dac2m"``,                `Line equaliser
                           ``"1000base-t"``                preset`_)
``microchip,line-fec``     ``"none"``, ``"kr"``            ``"rs"`` at 25G (as
                           (clause 74), ``"rs"``           25GBASE-CR requires),
                           (RS-FEC)                        ``"none"`` below
=========================  ==============================  ======================

Example: a port fixed at 10G towards a forced partner over a 3 m DAC::

    &port57 {
        microchip,bandwidth = <10000>;
        microchip,line-aneg = "off";
    };

    &phy26 {
        microchip,line-media = "dac";
        microchip,line-fec = "none";
    };

Devicetree settings apply at the devicetree's own rate. When a port's rate is
changed at run time, or chosen lower for its module, the new rate's defaults
apply instead, since a value chosen for one rate need not suit another (RS-FEC
is 25G only).

Configuration options
---------------------

========================================  ==============================================
Option                                    Gives
========================================  ==============================================
``CONFIG_PHY_MICROCHIP_LAN80XX``          the LAN8044 driver
``CONFIG_PHY_MICROCHIP_LAN80XX_MCU_DFU``  the MCU firmware download and clause-73
                                          negotiation; without it every link runs forced
``CONFIG_CMD_SPARX5_DEBUG``               the switch-side commands below
``CONFIG_CMD_MALIBU_PROBE``               the LAN8044 bring-up commands below
``CONFIG_CMD_MALIBU_DEBUG``               the characterisation commands below, and the
                                          driver code they use
========================================  ==============================================

The ``mscc_sparx5_pcb13x_*`` defconfigs enable the driver and its MCU support;
the three command sets are off by default.

Commands
--------

None of these are needed to use the ports. They change or examine their
operation, for bring-up and fault finding. Changes made with them last until
reboot.

Switch side
~~~~~~~~~~~

With ``CONFIG_CMD_SPARX5_DEBUG``. Ports are chip port numbers; a list is
``56``, ``56-59`` or ``56,58,60-63``.

``sparx5_rate <chip-ports> <1000|10000|25000>``
    Change ports' rate now, both ends of the host link and the LAN8044's line
    side together. Change all four ports of a card at once. The new rate's
    defaults apply, and the line media is read from the module again. The link
    partner must be set to the same rate.

``sparx5_aneg <chip-ports> [status|on|off|train|no-training|line|line-off]``
    Show or change negotiation. ``status`` (the default) reads the port's
    clause-73/72 state. ``on`` and ``off`` negotiate the host link or force
    it; ``train`` negotiates it with clause-72 training. ``line`` negotiates
    the line side now, and ``line-off`` forces it.

``sparx5_fec <chip-port> <none|kr>``
    Set the switch end's host-side FEC. The LAN8044's host side must be set to
    match.

``sparx5_pcs <chip-port> [on|off]``
    The switch end's transmit monitor, which the driver uses for link.
    ``on`` loops the PCS back at the PMA, so the reading depends on nothing
    outside the switch, which tells a local fault from a bad far end; ``off``
    ends the loopback.

``sparx5_txtest [-f <port>] <bytes> [count] [dst-mac]``
    Send test frames of a given size, broadcast by default. With ``-f`` it
    reads a port's fault state before and after the burst.

``sparx5_cnt <chip-port> [on|off]``
    A port's frame counters; ``on``/``off`` sets whether it forwards.

LAN8044 bring-up
~~~~~~~~~~~~~~~~

With ``CONFIG_CMD_MALIBU_PROBE``. These reach the LAN8044 over its MIIM bus,
apart from the switch driver. They take the MIIM controller's address and a
list of MIIM addresses: ``malibu_status 0x6110102b0 24-27``.

``malibu_probe <miim> <ports>``
    Identify the PHY at each address.

``malibu_status <miim> <ports>``
    Each side's SerDes, PCS and FEC state, in bring-up order, so the first
    failing line points at the problem.

``malibu_sfp <miim> <ports>``
    A cage's status pins (presence, TX_DISABLE, TX_FAULT, RX_LOS) and what its
    module is, with the line preset U-Boot would choose at each rate.
    ``tx on|off`` drives the module's transmitter; ``rd``, ``rd16``, ``wr16``
    and ``bbrd`` read and write the module's EEPROM and a copper module's PHY.

``malibu_link <miim> <ports> <speed> [media] [line-fec] [host-fec]``
    Configure a channel at a fixed speed, outside the switch driver.
    ``malibu_link_line`` does the line side alone.

LAN8044 characterisation
~~~~~~~~~~~~~~~~~~~~~~~~

With ``CONFIG_CMD_MALIBU_DEBUG``, for measuring links and the chip.

==================  ===========================================================
Command             Use
==================  ===========================================================
malibu_ports        every LAN8044 channel with its mode and link state
malibu_eq           a channel's trained transmit taps and receive equaliser
malibu_kr_status    clause-73 negotiation and training state
malibu_kr           start clause-73 negotiation on a channel
malibu_kr_cfg       the clause-73 configuration the MCU holds
malibu_kr_log       the MCU firmware's own clause-73 trace
malibu_pktmon       the packet monitor's frame counters
malibu_fifo_kick    pulse a side's PCS and KR datapath resets
malibu_rxrst        reset a channel's analog receive front end
malibu_lpbk         loop a SerDes back inside the chip
malibu_prbs         start the SerDes bit-error self test
malibu_prbs_arm     restart the self test's checker
malibu_prbs_stat    the self test's state and error counts
malibu_soak         how often restarting one end of a link spoils the other's
                    receive
malibu_txtune       override the transmit equalisation for an experiment
malibu_phy_test     run the PHY driver's connect, config and startup on a PHY
malibu_mcu          silicon revision, straps and the MCU mailbox flag
malibu_mcu_start    set the strap override and reset the MCU
malibu_mcu_mbox     send one raw packet to the MCU mailbox
malibu_mcu_dfu      download the MCU firmware and start it
==================  ===========================================================

The MCU and clause-73 commands also need
``CONFIG_PHY_MICROCHIP_LAN80XX_MCU_DFU``. Each command's ``help`` gives its
arguments.

Known issues
------------

- **Line stall after negotiation.** Now and then -- about one negotiation in
  10 to 20 -- a negotiated DAC line reports up at both ends but passes no
  frames from the switch to the line. It happens whether U-Boot or the
  LAN8044's firmware negotiates. ``malibu_fifo_kick <miim> <port> line`` clears
  it; so does another negotiation, or a power cycle.
- **TR_FAIL latch.** Rarely, a line's clause-72 training fails and the LAN8044
  then aborts every later training on that line until a power cycle. The line
  runs forced in the meantime.
- **10G host link.** On some ports, a 10G host link can come up with the
  switch end failing to lock. U-Boot configures the PHY again once when it
  sees this.

These are under investigation with the LAN8044 team.
