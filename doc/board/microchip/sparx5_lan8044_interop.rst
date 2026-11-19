.. SPDX-License-Identifier: GPL-2.0+

LAN8044 interoperability test on the EDS-X
==========================================

This page describes how to test the EDS-X's LAN8044 front ports against
third-party 25G NICs: every NIC connection, at every rate and in every line
mode the ports support, with negotiation, forced links, traffic in both
directions and repeated renegotiation. It also says how to compare the results
with the earlier Sparx5 interoperability test, which used the same PC and some
of the same NICs (see `Comparison with the Sparx5 test`_).

The test is run from U-Boot. For what the ports do and the commands used here,
see :doc:`sparx5_lan8044`.

What is tested
--------------

- **Partners:** each NIC connected to the EDS-X, each through its own DAC and
  cage.
- **Rates:** 25G, 10G and 1G, where the NIC supports them.
- **Line modes:** clause-73 negotiation with clause-72 training; forced links
  with each FEC (none, BASE-R/clause 74, RS-FEC/clause 91 at 25G); one end
  negotiating against a forced end; partners with no common ability.
- **Traffic:** exact frame counts in both directions at several sizes, after
  every link-up; line-rate traffic towards the EDS-X.
- **Stability:** repeated renegotiation started by either end, and the boot
  path, where the switch sets the ports up from the devicetree.
- **The host link** (Sparx5 to LAN8044, inside the EDS-X) in its negotiated
  and forced modes, against one partner.
- **U-Boot networking** (DHCP and TFTP) over each NIC link.

Not covered: optics and copper SFPs (no such modules in the PC), pause frames,
traffic at line rate from the EDS-X (U-Boot sends from its CPU, far below line
rate), and frames longer than U-Boot's 1522-byte limit.

Test setup
----------

::

    +------------------------------+          +------------------------------+
    | PC                           |          | EDS-X                        |
    |                              |  25G DAC |  slot 1 (LAN8044 card)       |
    |  Intel E810-XXV              +----------+  SFP0  MIIM 24  chip port 59 |
    |  Intel XXV710                +----------+  SFP1  MIIM 25  chip port 58 |
    |  Broadcom BCM57414           +----------+  SFP2  MIIM 26  chip port 57 |
    |                              |          |                              |
    |                              |          |  console                     |
    +------------------------------+          +------------------------------+

The EDS-X has no management port connected, so U-Boot is reached on its console
only, and its network traffic goes out of the front ports to the PC.

Cabling
~~~~~~~

.. list-table::
   :header-rows: 1

   * - EDS-X port
     - Cage
     - NIC (Linux driver)
     - Cable
   * - 59 (MIIM 24)
     - slot 1 SFP0
     - Intel E810-XXV (``ice``)
     - 25G DAC, 2 m
   * - 58 (MIIM 25)
     - slot 1 SFP1
     - Intel XXV710 (``i40e``)
     - 25G DAC, 2 m
   * - 57 (MIIM 26)
     - slot 1 SFP2
     - Broadcom BCM57414 (``bnxt_en``)
     - 25G DAC, 2 m

Cages MIIM 27-31 are free. The LAN8044's MIIM base, the first argument of the
``malibu_*`` commands, is ``0x6110102b0``. Below, ``<if>`` is the NIC's Linux
interface, ``<p>`` the EDS-X chip port and ``<m>`` its MIIM address.

The NICs' own modes, as their drivers list them (``ethtool <if>``), and how
far ``ethtool`` can set them:

.. list-table::
   :header-rows: 1

   * - NIC
     - Link modes
     - FEC modes
     - Setting them
   * - E810-XXV
     - 25000baseCR, 10000baseCR, 1000baseX
     - None, RS, BASER
     - negotiation can't be turned off on a DAC: the driver refuses it on a
       PHY that supports negotiation and isn't BASE-T, so the E810 can't be
       forced. The rate is chosen by ``advertise <mask>`` only; ``speed`` is
       refused.
   * - XXV710
     - 25000baseCR only
     - None, RS, BASER
     - the speed can't be set. A change to negotiation takes effect only when
       a FEC change reconfigures the PHY, which can take over 30 s, and no
       link settings are accepted while the link is down. ``duplex`` is
       refused.
   * - BCM57414
     - 25000baseCR, 10000baseCR, 1000baseX
     - RS, BASER
     - negotiation, speed and FEC can all be set. Its counters update once a
       second.

Record each NIC's state as found before the first case, and restore it at the
end (`After the test`_).

The EDS-X image
~~~~~~~~~~~~~~~

Any ``mscc_sparx5_pcb13x_*`` image with ``CONFIG_CMD_SPARX5_DEBUG``,
``CONFIG_CMD_MALIBU_PROBE`` and ``CONFIG_CMD_MALIBU_DEBUG``: the test uses
``sparx5_*``, ``malibu_sfp``, ``malibu_status``, ``malibu_kr_status``,
``malibu_kr_log``, ``malibu_eq``, ``malibu_link_line`` and
``malibu_fifo_kick``. Record the U-Boot version string with the results.

Checking the cabling
~~~~~~~~~~~~~~~~~~~~

Cables are paired by DAC serial number at the start of every run, never taken
from the cabling table. The two ends of an FS DAC carry the same serial with
``-1`` and ``-2`` appended.

- EDS-X: ``malibu_sfp 0x6110102b0 24-31`` lists each cage's module, part and
  serial.
- PC: ``ethtool -m <if>`` gives ``Vendor SN``.

A NIC port whose serial matches no EDS-X cage is left out of the run.

How a case is run
-----------------

Every case is one configuration of both ends, run a given number of times. Each
run (an *iteration*) is one attempt: it is graded as it comes, and a failed
iteration is recorded as failed. A recovery step, where one is needed before
the next iteration, is recorded beside it and does not change its result.

Setting both ends
~~~~~~~~~~~~~~~~~

Every case sets both ends explicitly before its first iteration, whatever the
previous case left behind. A line that came up before its cable was fitted, or
that fell back to forced, keeps that state until it is told otherwise.

EDS-X, for the port under test (``<p>``, MIIM ``<m>``):

.. list-table::
   :header-rows: 1

   * - To get
     - Command
   * - the port's rate
     - ``sparx5_rate <p> 25000`` (or ``10000``, ``1000``); takes the rate's
       defaults: RS-FEC on the line at 25G, none below
   * - line negotiated now
     - ``sparx5_aneg <p> line``: advertises the port's rate only, with RS-FEC
       requested at 25G; falls back to forced after 3 s
   * - line forced, with a FEC
     - ``sparx5_aneg <p> line-off``, then
       ``malibu_link_line 0x6110102b0 <m> <rate> <media> <fec>``; ``<fec>`` 0
       none, 1 RS-FEC, 2 BASE-R; ``<media>`` is the module's preset (4,
       25G-DAC2M, for the DACs above)

Change only the port under test; `Neighbour check`_ covers the others.

NIC (``<if>``):

.. list-table::
   :header-rows: 1

   * - To get
     - Command
   * - negotiation at one rate
     - ``ethtool -s <if> autoneg on speed 25000 duplex full``
   * - negotiation at all its rates
     - ``ethtool -s <if> autoneg on advertise <mask>`` with the NIC's own
       supported modes
   * - forced
     - ``ethtool -s <if> autoneg off speed 25000 duplex full``
   * - a FEC
     - ``ethtool --set-fec <if> encoding auto`` (or ``rs``, ``baser``, ``off``)
   * - a link restart
     - ``ip link set <if> down``, 2 s, ``ip link set <if> up``; or
       ``ethtool -r <if>`` to restart negotiation alone

A setting the NIC's driver refuses makes that case N/A for the NIC: record the
error message, and the state ``ethtool`` reports after the setting, which is
not always the one asked for. Some drivers refuse link settings while the link
is down, and some refuse arguments they don't use (such as ``duplex``): set a
forced mode while the link is up, with as few arguments as possible. FEC
changes are accepted either way.

Per driver:

- ``ice`` (E810) refuses every ``autoneg`` and ``speed`` change, so it always
  negotiates; ``advertise <mask>`` is accepted.
- ``i40e`` (XXV710) applies an ``autoneg``, ``speed`` or ``advertise`` change
  only when a FEC change reconfigures its PHY: after the change, set the FEC
  to another value, 2 s, and back. Its PHY can take over 30 s to relink. Set
  to ``autoneg off``, it goes on negotiating ("Autoneg cannot be disabled on
  this phy"). With FEC ``auto``, its NIC firmware 9.58 can stop sending
  clause-73 pages altogether (``Auto-negotiation: off``) until ``ethtool -r``.
- ``bnxt_en`` (BCM57414) takes every setting, and reports ``Active FEC
  encoding: Off`` on a negotiated link that runs RS-FEC.

On the EDS-X console, send no empty lines: U-Boot repeats the last command on
one, and a ``ping`` without ``netretry=no`` set doesn't end by itself.

Judging the link
~~~~~~~~~~~~~~~~

An iteration's link is judged from both ends, 30 s after its start at the
latest (some NICs take over 10 s to link after a change):

- **PC:** ``ethtool <if>`` (``Link detected``, ``Speed``, ``Link partner
  advertised auto-negotiation``) and ``ethtool --show-fec <if>`` (``Active FEC
  encoding``).
- **EDS-X, negotiation:** ``malibu_kr_status 0x6110102b0 <m>``, line side:
  ``an_complete``, the resolved ``speed`` and FEC, ``page_received``.
  ``sparx5_aneg <p> line`` also prints how the negotiation ended and how long
  it took: ``line negotiated``, ``line linked by parallel detection`` (the
  LAN8044 firmware completed it against a partner that sent no page, which
  links only when the partner runs no FEC), or ``line not negotiated (<why>),
  back to fixed``.
- **A fresh negotiation:** the partner's base page (``LP_BP0-2`` in the raw
  line of ``malibu_kr_status``) carries a random nonce, so a negotiation that
  ran shows a new page. Without a new page, the result is left over from an
  earlier negotiation and the iteration is not counted as negotiated.
- **What the partner asked for:** the third word of the partner's base page
  (``LP_BP2``, bits D32-D47) carries its FEC bits: 0x1000 (D44, F2) requests
  RS-FEC, 0x2000 (D45, F3) requests BASE-R FEC, 0x4000 (D46, F0) is 10G FEC
  ability and 0x8000 (D47, F1) a 10G FEC request. The second word's 0x8000
  and 0x4000 (D31, D30) are 25GBASE-CR and 25GBASE-CR-S. Record them for
  every negotiated case: whether the partner requested RS-FEC decides whether
  the LAN8044 trains (`Current NIC drivers and firmware`_).
- **Training failure:** ``mdio read miim-bus1 <m in hex> 0x7.0x97``, bit 3
  (``TR_FAIL``). The driver clears it before each negotiation it starts
  (``sparx5_aneg <p> line``), so then a set bit belongs to the iteration just
  run. Where the firmware negotiates on its own (H2, H3), nothing clears it:
  read it before and after the iteration.
- **What the NIC did:** ``ethtool <if>``'s ``Auto-negotiation``, not the
  setting asked for: both Intel drivers report it as on only when a
  negotiation completed. The BCM57414's driver reports its setting instead,
  so for that NIC the EDS-X side tells whether a negotiation ran. Read the
  FEC the NIC was set to as well (``Configured FEC encodings`` from ``ethtool
  --show-fec <if>``, ``Advertised FEC modes`` from ``ethtool <if>``): a
  driver can refuse or reinterpret a setting without an error. Count the NIC's
  link drops from ``/sys/class/net/<if>/carrier_down_count`` before and after
  the iteration.
- **Both datapath sides:** ``malibu_status 0x6110102b0 <m>`` for the LAN8044
  line and host PCS and the RS-FEC counters, and ``sparx5_pcs <p>`` for the
  Sparx5 side. Status bits latch, and the counters clear when read, so read
  them once to clear and once to judge.

For forced and fallback links, record which end came up first and the time
from the change to link on each end.

Grading traffic
~~~~~~~~~~~~~~~

After each link-up, in both directions, 1000 frames at each of 60, 512 and 1514
bytes (64, 516 and 1518 bytes with FCS). The frame counts must match exactly,
with no CRC errors at either end.

- **EDS-X to PC:** ``sparx5_txtest -f <p> <bytes> 1000 <NIC MAC>``. The frames
  are unicast to the NIC, flooded to every front port that is up, and counted
  at the NIC under test. ``-f`` reports the port's faults during the burst: the
  switch transmit monitor, MAC aborts and underflows, PCS lock changes and the
  LAN8044 host side's errored blocks. All must be zero.
- **PC to EDS-X:** 1000 raw frames sent on ``<if>`` with an ``AF_PACKET``
  socket, counted by ``sparx5_cnt <p>`` (``DEV: rx ... bc``, ``crc err``). The
  Sparx5 doesn't forward frames between front ports, so each frame also shows
  as one transmit drop on ``<p>`` (``XQS tx drops``), which is expected.

The NIC counters to read, from ``ethtool -S <if>``:

.. list-table::
   :header-rows: 1

   * - NIC
     - Received frames
     - Bytes
     - CRC errors
     - Local faults
   * - E810 (``ice``)
     - ``rx_unicast.nic``
     - ``rx_bytes.nic``
     - ``rx_crc_errors.nic``
     - ``mac_local_faults.nic``
   * - XXV710 (``i40e``)
     - ``port.rx_unicast``
     - ``port.rx_bytes``
     - ``port.rx_crc_errors``
     - ``port.mac_local_faults``
   * - BCM57414 (``bnxt_en``)
     - ``rx_ucast_frames``
     - ``rx_bytes``
     - ``rx_fcs_err_frames``
     - --

Use the port-level counters, as above, not the per-queue ones. Whether the byte
counter includes the FCS differs per driver: check it on the first burst
against frames times size. The frame count is the criterion.

Outcomes
~~~~~~~~

Each iteration gets exactly one outcome:

.. list-table::
   :header-rows: 1

   * - Outcome
     - Meaning
   * - PASS
     - the link came up as the case expects and all six bursts are exact
   * - NO-LINK
     - no link at one end or both within 30 s
   * - NEG-FAIL
     - a case that expects negotiation ended without it: not completed, no new
       partner page, ``TR_FAIL`` set, linked by parallel detection, or fell
       back to forced (record whether the link then passed traffic)
   * - FEC-DIFF
     - the two ends report different FEC. A link with RS-FEC at one end only
       passes no frames, so if traffic passes, one report is wrong: the
       LAN8044 line side's RS-FEC status (``mdio read miim-bus1 <m in hex>
       1.0xc9``, bit 14 codeword alignment, bits 11:8 marker lock) and enable
       (``1.0xe022`` bit 0) tell which
   * - NIC-STATE
     - the NIC didn't do what the case needs (it didn't negotiate where the
       case needs it to, or did where it must be forced): recorded, not counted
       for the case
   * - STALL
     - both ends report link and the burst lost every frame
   * - LOSS
     - some frames lost, or CRC errors
   * - N/A
     - the NIC or its driver doesn't offer the mode

For a STALL, check where the frames stop, then recover so the next iteration
starts from a working link:

#. ``malibu_status`` and ``sparx5_pcs <p>``: is the fault on the line side, on
   the host link, or in the Sparx5?
#. ``malibu_fifo_kick 0x6110102b0 <m> line``, then grade again. Record whether
   that cleared it. The iteration stays a STALL either way.

Test groups
-----------

The case counts below are per NIC. Run the groups in this order: each one
builds on the state the one before it confirmed.

A. Inventory
~~~~~~~~~~~~

Read only, before anything is changed.

- The cabling check above.
- Versions: U-Boot version string; PC kernel, ``ethtool -i <if>`` (driver and
  NIC firmware) for each NIC.
- Each NIC's state as found: ``ethtool <if>`` and ``ethtool --show-fec <if>``.
- Each module's EEPROM from both ends: ``malibu_sfp`` against ``ethtool -m``.
  Record the line media U-Boot picks for the module at each rate (the
  ``media`` line of ``malibu_sfp``).

B. 25G, negotiated
~~~~~~~~~~~~~~~~~~

EDS-X: ``sparx5_rate <p> 25000``, then ``sparx5_aneg <p> line`` for each
iteration. Expected for B1 and B2: negotiated 25G, trained, RS-FEC at both
ends, PASS.

.. list-table::
   :header-rows: 1

   * - Case
     - NIC
     - Iterations
   * - B1
     - negotiating, 25G only, FEC ``auto``
     - 20
   * - B2
     - negotiating, every rate it supports, FEC ``auto`` (its default)
     - 20
   * - B3
     - as B1, FEC ``rs``
     - 5
   * - B4
     - as B1, FEC ``baser``
     - 5
   * - B5
     - as B1, FEC ``off``
     - 5

In B3-B5, record the FEC both ends report. The LAN8044 requests RS-FEC; how
each NIC resolves that against its own request is what these cases show, and a
FEC-DIFF there is the finding rather than a fault of the setup.

In every B case, record the FEC the NIC was set to and advertises (`Judging the
link`_), and the FEC bits in its base page: with LAN8044 firmware 2.37,
training completes only when the partner requests RS-FEC, so the page, not the
setting, predicts the result.

For the first iteration of B1 and of B2, also capture the LAN8044 firmware's
negotiation trace, to see how many negotiation and training cycles the link
took:

#. ``malibu_kr_log 0x6110102b0 <m> on``, then ``malibu_kr_log 0x6110102b0 <m>
   clr``.
#. ``sparx5_aneg <p> line``.
#. ``malibu_kr_log 0x6110102b0 <m> aneg``, and ``malibu_eq 0x6110102b0 <m>``
   for the trained transmit taps and the receive equaliser.

A link that took more than one negotiation cycle is a PASS if it came up, but
the number of cycles is recorded: it is the measure the Sparx5 test failed on.

C. 25G, forced
~~~~~~~~~~~~~~

Both ends forced at 25G, each FEC on each end. EDS-X: ``sparx5_aneg <p>
line-off``, ``malibu_link_line 0x6110102b0 <m> 25000 4 <fec>``. NIC:
``ethtool -s <if> autoneg off speed 25000 duplex full`` and ``ethtool
--set-fec``. 3 iterations per cell, each started by a NIC link restart.

.. list-table::
   :header-rows: 1
   :stub-columns: 1

   * - EDS-X line FEC / NIC FEC
     - ``off``
     - ``baser``
     - ``rs``
   * - none (``0``)
     - C1: PASS
     - C2: no traffic
     - C3: no traffic
   * - BASE-R (``2``)
     - C4: no traffic
     - C5: PASS
     - C6: no traffic
   * - RS-FEC (``1``)
     - C7: no traffic
     - C8: no traffic
     - C9: PASS

The off-diagonal cells are expected to give NO-LINK or STALL. Their purpose is
to show that a FEC mismatch can't pass for a working link. Any frame that gets
through there is a finding.

D. One end negotiating
~~~~~~~~~~~~~~~~~~~~~~

10 iterations each, at 25G with RS-FEC.

.. list-table::
   :header-rows: 1

   * - Case
     - EDS-X
     - NIC
     - Expected
   * - D1
     - negotiating (``sparx5_aneg <p> line``)
     - forced, RS-FEC
     - the line falls back to forced after 3 s (``line not negotiated``), then
       PASS
   * - D2
     - forced (``line-off``, ``malibu_link_line ... 25000 4 1``)
     - negotiating, 25G only
     - depends on the NIC: record whether and how fast it links (parallel
       detection or its own fallback)

D1's PASS is the result for a partner that can't negotiate. In D2, record the
time to link and whether ``ethtool`` shows the NIC still negotiating.

E. 10G
~~~~~~

EDS-X: ``sparx5_rate <p> 10000``. At 10G the LAN8044 advertises 10GBASE-KR and
runs no FEC by default. After the group, set the port back with ``sparx5_rate
<p> 25000``.

.. list-table::
   :header-rows: 1

   * - Case
     - EDS-X
     - NIC
     - Iterations
     - Expected
   * - E1
     - negotiating
     - negotiating, 10G only
     - 10
     - negotiated 10G, PASS
   * - E2
     - negotiating
     - negotiating, every rate it supports
     - 10
     - negotiated 10G, PASS
   * - E3
     - forced, FEC none
     - forced 10G, FEC ``off``
     - 3
     - PASS
   * - E4
     - forced, BASE-R (``malibu_link_line ... 10000 1 2``)
     - forced 10G, FEC ``baser``
     - 3
     - PASS

If the host link, rather than the line, fails at 10G (the NIC has link but
``malibu_status`` shows no host block lock, or ``sparx5_pcs`` no idle), record
it as a host-link failure, apart from the line results.

F. 1G
~~~~~

EDS-X: ``sparx5_rate <p> 1000``; the line runs 1000BASE-X with its clause-37
negotiation off. 3 iterations each:

- F1: NIC forced, ``ethtool -s <if> autoneg off speed 1000 duplex full``.
- F2: NIC negotiating at 1G (clause 37).

The expected outcome is not known for either: record it. Set the port back to
25G afterwards.

G. No common ability
~~~~~~~~~~~~~~~~~~~~

3 iterations each, expected to fail cleanly:

- G1: EDS-X negotiating at 25G, NIC negotiating at 10G only.
- G2: EDS-X negotiating at 10G, NIC negotiating at 25G only.

Expected: the EDS-X reports the line not negotiated and falls back to forced at
its own rate, and the NIC shows no link. Then set both ends to a matching mode
(B1 for G1) and check one PASS, to show that nothing was left stuck.

H. Renegotiation
~~~~~~~~~~~~~~~~

The stability measure, at 25G with both ends negotiating (B1's setting):

- H1: 50 iterations of ``sparx5_aneg <p> line`` (the EDS-X starts each one).
- H2: 50 iterations of a NIC link restart (``ip link set down`` and ``up``):
  the LAN8044 firmware renegotiates after the link loss.
- H3: 20 iterations of ``ethtool -r <if>`` (the NIC restarts negotiation).

Grade every iteration fully. Report per NIC: PASS, STALL (and how many the
kick cleared), NEG-FAIL with and without ``TR_FAIL``, and the distribution of
the time to link. Earlier runs against a Sparx5 PCB135 give the rates to
compare with: about 1 in 23 negotiations stalled, every one cleared by the
kick; about 1 in 35 failed to train, and the next negotiation of that line
always trained.

I. Boot path
~~~~~~~~~~~~

How the ports come up without any command, from the devicetree's defaults, with
every NIC in B2's setting (or its state as found, if that is part of what
should be tested):

#. ``reset`` on the EDS-X console.
#. Start the network once, for example ``ping <the PC's address>`` (see
   group L for addresses). The switch configures every port and negotiates
   every DAC line.
#. Check each port's status line (``line:an``, ``line:fixed!``), then grade
   each link.

10 boots. If the EDS-X's power can be switched remotely, also run 5 power
cycles, which also load the LAN8044 firmware afresh.

J. Line-rate receive
~~~~~~~~~~~~~~~~~~~~

The bit-error measure, on the receive direction U-Boot can count. The PC's
``pktgen`` sends to the EDS-X at the highest rate it reaches, to a locally
administered unicast address that isn't the EDS-X's own (for example
``02:00:00:00:00:01``), so that the frames stay in the switch and nothing goes
to U-Boot's CPU.

- J1: each link alone, 30 s of 1518-byte frames, then 30 s of 64-byte frames.
- J2: all links at once, 30 s of 1518-byte frames.

Before and after each run, read ``sparx5_cnt <p>``, ``malibu_status`` (line and
host) and ``sparx5_pcs <p>``. PASS: the EDS-X counts every frame ``pktgen``
reports sent, with no CRC errors, no uncorrected RS-FEC codewords and no host
errored blocks. Record the corrected codewords and the rate reached. Keep a run
below 2^32 frames, the counters' width. Check that the console still answers
during the run.

K. Host link
~~~~~~~~~~~~

The internal link between the Sparx5 and the LAN8044, run once, against the E810
at 25G with the line negotiated (B1). After each step, check that the line is
still up, then grade:

- K1: host link forced (``sparx5_aneg <p> off``), the EDS-X's default.
- K2: host link negotiated (``sparx5_aneg <p> on``).
- K3: host link negotiated with training (``sparx5_aneg <p> train``), then
  ``sparx5_aneg <p> no-training``.

Host FEC (``microchip,host-fec``) can only be changed with a devicetree
variant. If one is built, repeat K1 with ``"none"``.

L. U-Boot networking
~~~~~~~~~~~~~~~~~~~~

The ports as U-Boot's network. With no management port, these are U-Boot's
only network links. For each NIC in turn, alone:

#. On the PC: an address on ``<if>`` from a private subnet of its own, and
   ``dnsmasq`` (installed, not running) serving DHCP and TFTP on that interface
   only.
#. On the EDS-X: ``dhcp``, then ``tftpboot`` of a file of known size and CRC
   (``crc32`` in U-Boot against ``crc32`` or ``cksum`` on the PC).

Only one NIC serves DHCP at a time: U-Boot sends on every port, so two servers
would both answer. PASS: an address, the file's exact size and CRC. 3
iterations per NIC.

M. Cage rotation (optional)
~~~~~~~~~~~~~~~~~~~~~~~~~~~

Move the cables so that each NIC is fitted in each of the three cages in turn,
and repeat B1 (5 iterations) and C9 (1 iteration) in each position. This
separates a NIC's behaviour from one cage's channel. Pair the cables again by
serial after each move.

Neighbour check
~~~~~~~~~~~~~~~

After any case that changed a port's rate or line mode, grade one burst on each
of the other cabled ports, unchanged. A neighbour that stopped passing traffic
fails the case that changed the port under test.

Results
-------

Per iteration, record:

- case, NIC, cage, iteration number, outcome;
- EDS-X line state (``line:an``, ``line:fixed!``, ``line:fixed``), resolved
  speed, FEC at both ends, new partner page (yes or no), ``TR_FAIL``;
- time to link at each end;
- the six burst counts, CRC errors at both ends, the RS-FEC counters;
- for a STALL: where it stopped, and whether the kick cleared it;
- for the traced iterations: the number of negotiation and training cycles.

Per NIC, summarise one row per case: iterations, and the count of each outcome.
Keep the raw console and PC output with the results.

After the test
--------------

- Each NIC back to its state as found (group A): negotiation on or off, speed,
  FEC. These need not be the same for every NIC.
- ``dnsmasq`` stopped and the test addresses removed (group L).
- ``reset`` on the EDS-X, which returns every port to its devicetree settings.

Comparison with the Sparx5 test
-------------------------------

An earlier test ran the same kind of NICs against a Sparx5 PCB135 port, which
has no PHY: the Sparx5's own SerDes ran clause 73 and 72, under mesa-demo. It
used the same kind of PC and a 2-3 m 25G DAC.

How it was tested: the Sparx5 port advertised all rates and FEC abilities,
with RS-FEC requested at 25G and BASE-R at 10G, and each NIC ran in its default
setting. For each NIC and rate, the result was whether the link came up and
whether it did so through training or through the NIC's parallel detection. The
port's negotiation event history and the NIC's equaliser requests
(``mesa-cmd port kr status <port> irq``, ``eq``) were kept for each NIC.

Results then:

.. list-table::
   :header-rows: 1

   * - NIC
     - 10G
     - 25G
   * - Intel XXV710 (XXV710DA2BLK)
     - OK, through parallel detection
     - failed: the NIC restarted negotiation 500 ms after training; the link
       later came up at 25G through parallel detection
   * - Broadcom AOC-S25G-B2S-O (BCM57414)
     - OK, through training
     - failed: as the XXV710; the link later trained at 10G
   * - Mellanox ConnectX-4 Lx
     - OK, through training
     - OK, through training
   * - Intel E810-XXVAM2
     - not supported
     - OK, through training
   * - Spirent TestCenter
     - not supported
     - OK, through training

Changing the Sparx5's transmit amplitude or equaliser defaults, or the FEC,
didn't change the results. Without negotiation on the Sparx5, all NICs linked
at 25G through their own parallel detection, with error-free traffic.

The cause was published as a Sparx5 erratum. After training, the Sparx5
reconfigures its SerDes from the 64-bit training mode to 40-bit data mode,
which interrupts the link for 5-6 ms while the partner is in AN_GOOD_CHK. A
partner whose adaptive receive equaliser sees the link go up and then down
again restarts negotiation once its 500 ms ``link_fail_inhibit_timer`` expires.
The same issue was raised for the LAN8044 and closed on RTL simulation of 10G
and 25G training, on the grounds that the LAN8044's KR interface to its SerDes
stays at 40 bits, so the reconfiguration never happens. It was not tested
against NICs on silicon. This test does that.

How the results compare:

.. list-table::
   :header-rows: 1

   * - Sparx5 result
     - Cases here
     - Notes
   * - 25G, NIC in its default setting
     - B2, with the first iteration's trace
     - the measure is the number of negotiation and training cycles: a restart
       after training is the Sparx5 failure
   * - 10G, NIC in its default setting
     - E2
     - the Sparx5 advertised both rates; here the EDS-X advertises 10G only,
       so the negotiation can only resolve to 10G
   * - 25G with negotiation off on the Microchip end
     - D2
     - the Sparx5 test's observation that every NIC links through parallel
       detection
   * - 25G against each FEC
     - B3-B5, C
     - the Sparx5 test found the FEC made no difference

Differences to keep in mind when comparing:

- The PHY is a LAN8044, whose negotiation and training run in its MCU firmware
  (2.37 here), not in the Sparx5.
- The EDS-X advertises the port's rate only, with RS-FEC requested at 25G; the
  Sparx5 advertised every rate and FEC ability.
- Kernel, NIC drivers and NIC firmware are newer, and the E810 here is an
  E810-XXV that lists 10G; record their versions (group A).
- There is no Mellanox NIC or Spirent tester in the PC now.

B2 and E2 show whether the Sparx5 test's 25G failures carry over to the
LAN8044. For groups A-D they don't: see `Test results`_.

Test results
------------

Groups A-D have been run twice against the three NICs in the cabling table,
both times with U-Boot from the LAN8044 pull request and LAN8044 firmware
2.37. Groups E-M have not been run yet. The newest results come first.

.. list-table::
   :header-rows: 1

   * - Run
     - E810-XXV
     - XXV710
     - BCM57414
     - Groups
   * - `Current NIC drivers and firmware`_
     - ice 2.7.6, NVM 5.10
     - i40e 2.30.83, NVM 9.58
     - bnxt_en 239.1.170.0, firmware 218.0
     - A, B, D (the XXV710's D2 not run)
   * - `Linux 6.8 drivers`_
     - in-kernel ice, NVM 2.50
     - in-kernel i40e, NVM 6.01
     - in-kernel bnxt_en, firmware 218.0
     - A-D

Both runs used the same PC, kernel (Linux 6.8), cables and cages.

Current NIC drivers and firmware
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Each NIC on its vendor's current driver and NIC firmware: on the E810, ice
2.7.6 with NVM 5.10; on the XXV710, i40e 2.30.83 with NVM 9.58; on the
BCM57414, bnxt_en 239.1.170.0, its firmware left at 218.0. Group C was not run
again. The XXV710's B column is from a second run, which also recorded the
NIC's FEC setting and advertisement in every iteration; its first run was
stopped in D2 to investigate its B results.

The U-Boot image the run used reported a link made by parallel detection as
negotiated. Current images report it as ``linked by parallel detection``,
checked against the XXV710 in 3 of 3, with real negotiations against the E810
and the BCM57414 still reported as negotiated. The table counts such
iterations by what happened.

.. list-table::
   :header-rows: 1
   :stub-columns: 1

   * - Case
     - E810-XXV
     - XXV710
     - BCM57414
   * - B1: 25G, NIC FEC ``auto``
     - 18 PASS, 2 LOSS
     - NIC-STATE 20 of 20: the NIC sent no pages; linked without FEC by
       parallel detection, passing traffic
     - 19 passing traffic, 1 STALL, 1 NEG-FAIL
   * - B2: NIC at all its rates
     - 19 PASS, 1 LOSS
     - as B1
     - 17 passing traffic, 3 STALL
   * - B3: NIC FEC ``rs``
     - 5 PASS
     - 5 PASS, negotiated and trained in 203 ms
     - 5 passing traffic
   * - B4: NIC FEC ``baser``
     - 5 NO-LINK
     - 5 NO-LINK: the NIC answered, training didn't finish
     - 5 NEG-FAIL, the forced fallback passing traffic
   * - B5: NIC FEC ``off``
     - 4 NO-LINK, 1 NEG-FAIL
     - 4 NEG-FAIL, the forced fallback passing traffic; 1 linked without FEC
     - 5 NEG-FAIL, the forced fallback passing traffic
   * - D1: NIC forced
     - N/A, the E810 can't be forced
     - NIC-STATE 10 of 10: the NIC went on negotiating, and trained, in
       223 ms
     - 10 PASS, the EDS-X falling back in 3.4 s
   * - D2: EDS-X forced
     - 10 NO-LINK
     - not run
     - 10 PASS, link in 2.2 s

The BCM57414's iterations "passing traffic" are graded FEC-DIFF by the
harness: the NIC reports ``Active FEC encoding: Off`` whenever it negotiated,
while the LAN8044 reports RS-FEC. The LAN8044's line side shows RS-FEC running
on such a link (``fec91_ena`` set, codeword alignment and alignment-marker
lock, the codeword counters clean under traffic), and a link with RS-FEC at
one end only would pass no frames. So RS-FEC runs at both ends, and the NIC's
report is wrong. On a forced link the NIC reports RS correctly. Apart from
the stalls and losses listed, every burst was exact in both directions, with
no CRC errors.

What the results show:

- **25G negotiation and training work against all three NICs when the NIC
  requests RS-FEC.** The LAN8044 negotiated in a median of 244 ms against the
  E810, 203 ms against the XXV710 with
  FEC ``rs`` (223 ms in D1) and 144 ms against the BCM57414, and no NIC
  restarted negotiation after training. The same as with the Linux 6.8
  drivers.
- **Training completes only when the partner requests RS-FEC.** Firmware
  traces against the XXV710, with its FEC set four ways, show what decides it:
  requesting RS-FEC (base page bit F2), it trained 9 of 9 times in about
  200 ms; advertising only 10G FEC ability (F0), requesting BASE-R FEC (F3),
  or no FEC, training didn't finish (once, with no FEC, a fourth attempt did
  after 2 s, the LAN8044 then reporting clause-74 FEC against the NIC's none).
  It is what B4 and B5 show against all three NICs, as they did with the Linux
  6.8 drivers. In a
  training that doesn't finish, the partner reports its receiver ready about
  95 ms in, the LAN8044 never does, and about 390 ms after training started
  the partner restarts the negotiation, every 450 ms for as long as it is let
  run. This has been reported to the LAN8044 firmware team.
- **The XXV710 on NVM 9.58 doesn't negotiate with its FEC on ``auto``.** It
  sends no clause-73 pages at all (its ``ethtool`` reports
  ``Auto-negotiation: off``), and the LAN8044 firmware's parallel detection
  links it at 25G without FEC in 626 ms. Made to negotiate (``ethtool -r``),
  it advertises 25G-CR and CR-S with only F0, and training doesn't finish.
  With FEC ``rs`` it negotiates and trains, also when set to forced (D1),
  which its driver can't apply. With NVM 6.01 it didn't negotiate with FEC
  ``auto`` either.
- **Against a forced LAN8044** (D2), the BCM57414 links through its own
  fallback in about 2 s and the E810 doesn't link, as with the Linux 6.8
  drivers.
- **The line stall** appeared in 4 of 105 negotiations, all against the
  BCM57414 (4 of 45, against 1 of 45 with its Linux 6.8 driver), and none
  against the E810 (3 over its three runs with its Linux 6.8 driver).
  ``malibu_fifo_kick``
  cleared every one. The samples are too small to tell whether the drivers
  changed the rate.
- **The E810 lost a single 60-byte frame** in the first burst after link-up in
  3 of 40 negotiations (B1, B2), the rest of the burst arriving. With its
  Linux 6.8 driver that happened once over three runs.
- **The BCM57414's FEC setting can depend on how its link last came up:** with
  FEC ``rs``, it advertises no FEC modes (``Advertised FEC modes: Not
  reported``). B3 negotiated in 5 of 5 straight after the FEC was set, but 6
  further negotiations from a forced link, or after a bounce of the NIC's
  link, all failed with training not finishing. With FEC ``auto`` the same
  negotiations completed. Not yet understood.

Linux 6.8 drivers
~~~~~~~~~~~~~~~~~

Each NIC on the driver in the Linux 6.8 kernel, with NIC firmware (NVM) 2.50
on the E810, 6.01 on the XXV710 and 218.0 on the BCM57414.

.. list-table::
   :header-rows: 1
   :stub-columns: 1

   * - Case
     - E810-XXV
     - XXV710
     - BCM57414
   * - B1: 25G, NIC FEC ``auto``
     - 20 PASS (60 of 60 over three runs)
     - NIC-STATE 40 of 40: the NIC didn't negotiate
     - 18 PASS, 1 STALL, 1 NEG-FAIL
   * - B2: NIC at all its rates
     - 19 PASS, 1 STALL (over three runs: 55 PASS, 3 STALL, 1 frame lost
       once, 1 NIC-STATE)
     - as B1
     - 20 PASS
   * - B3: NIC FEC ``rs``
     - 5 PASS
     - 5 PASS, negotiated and trained
     - 5 PASS
   * - B4: NIC FEC ``baser``
     - 4 NO-LINK, 1 NEG-FAIL
     - 5 NO-LINK
     - 5 NEG-FAIL, the forced fallback passing traffic
   * - B5: NIC FEC ``off``
     - 3 NO-LINK, 2 NEG-FAIL
     - 4 NO-LINK, 1 FEC-DIFF that passed traffic (EDS-X clause 74, NIC none)
     - 5 NEG-FAIL, the forced fallback passing traffic
   * - C: both forced
     - N/A, the E810 can't be forced
     - same FEC: 9 PASS; different FEC: 18 NO-LINK
     - same FEC: 9 PASS; different FEC: 18 NO-LINK
   * - D1: NIC forced
     - N/A
     - 10 PASS, the EDS-X falling back in 3 s
     - 10 PASS, the EDS-X falling back in 3 s
   * - D2: EDS-X forced
     - 10 NO-LINK (45 s each)
     - 10 PASS, link in 2.2 s
     - 10 PASS, link in 2.2 s

Every burst that passed was exact in both directions, with no CRC errors.

What the results show:

- **25G negotiation and training work against all three NICs**, when the NIC
  requests RS-FEC or leaves the FEC to negotiation. The LAN8044 negotiated in
  a median of 244 ms against the E810, 205 ms against the XXV710 and 144 ms
  against the BCM57414, and no NIC restarted negotiation after training. The
  XXV710 and the BCM57414, which failed 25G training against the Sparx5,
  train against the LAN8044.
- **A NIC requesting BASE-R or no FEC doesn't negotiate with the LAN8044**,
  against any of the three: the partner answers, training doesn't finish, and
  the line falls back to forced RS-FEC. Only the BCM57414 then links. This is
  the main open question.
- **Against a forced LAN8044**, the XXV710 and the BCM57414 link through their
  own fallback in about 2 s; the E810 doesn't link.
- **The line stall** (both ends report link, no frames from the EDS-X to the
  NIC) appeared in 4 of 165 negotiations, about 1 in 41. ``malibu_fifo_kick``
  cleared every one.
- **The XXV710 doesn't negotiate with its FEC on ``auto``**, its negotiation
  not completing; with ``rs`` it negotiates. Its NIC firmware (6.01) is far
  behind the current release.
- In 4 of 40 negotiations the E810 reported link, lost it 100 ms later and had
  it back 200 ms after that, while the LAN8044 negotiated once and traffic
  passed. Its likely cause is the LAN8044 driver's FIFO pulse after an RS-FEC
  negotiation; not confirmed.
