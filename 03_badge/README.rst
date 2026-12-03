Exercise 3: Conference badge
############################

The conference badge. As committed, it shows one page with your name, job
title and company, and then does nothing. In the exercise you make it read the
battery, change the page with the three keys, and sleep between key presses.

Using this sample you will learn:

* How application options are defined in ``Kconfig`` and set in ``prj.conf``
* How a display driver from a module is used through Zephyr's display API
  and LVGL
* How to handle keys with the input subsystem
* How to read a battery voltage through the sensor API
* How to design for battery life with deep sleep and wake-up keys

The files:

* ``src/main.c`` -- the flow of the application; the file you work in
* ``src/ui.c`` -- the pages, drawn with LVGL
* ``src/battery.c`` -- battery voltage and charge estimate
* ``src/power.c`` -- deep sleep and wake-up
* ``Kconfig`` -- the badge's own options, such as ``CONFIG_BADGE_NAME``
* ``prj.conf`` -- your name, title, company and QR code text

Hardware
********

This application is written for the Seeed Studio XIAO ePaper Display Board
EE05, the ``xiao_ee05/esp32s3/procpu`` board target.

Build Instructions
******************

Prerequisites
=============

Follow the README in the root of this repository to create the workspace and
launch the Workshop environment.

Build project
=============

Run this from the workspace directory on your host -- the directory holding
``.workshop/`` and this repository's clone at ``app/``:

.. code-block:: console

   $ workshop run zephyr-badge-training -- build -p always -b xiao_ee05/esp32s3/procpu 03_badge

The ``build`` action changes into ``/project/app`` for you. Use ``-p always``
whenever the previous build in ``app/build`` was for a different application.

Flash project
=============

Connect the badge to your computer with a USB-C data cable, then:

.. code-block:: console

   $ workshop run zephyr-badge-training -- flash
   $ workshop run zephyr-badge-training -- console

Application Behavior
********************

As committed, the badge shows the name page a few seconds after it starts:
company in the top left corner, name in the middle, job title below.

By the end of the exercise KEY1 shows the name page, KEY2 a QR code and KEY3 a
status page, the battery level is shown in the top right corner, and the badge
sleeps whenever it is not connected to a computer.
