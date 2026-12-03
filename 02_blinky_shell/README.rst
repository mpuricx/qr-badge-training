Exercise 2: Blinky and the Zephyr shell
#######################################

This sample blinks the user LED of the XIAO module from a dedicated thread.
On top of that, you will add the Zephyr shell so you can inspect and control
the running application.

Using this sample you will learn:

* How an LED is described in the devicetree and used from C
* How to enable the Zephyr shell and what it enables along with itself
* How to inspect a running system with the ``kernel`` and ``device`` commands
* How to drive the LED and read the keys with the ``gpio`` commands
* How to register a shell command of your own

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

   $ workshop run zephyr-badge-training -- build -p always -b xiao_ee05/esp32s3/procpu 02_blinky_shell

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

On startup the LED blinks at 500 ms intervals and a log message is printed.
Once you have added ``CONFIG_SHELL=y`` to ``prj.conf``, pressing Enter on the
serial connection gives you a prompt:

.. code-block::

   uart:~$ kernel thread stacks

By the end of the exercise you will also have your own command:

.. code-block::

   uart:~$ training led toggle
   uart:~$ training blink 100
