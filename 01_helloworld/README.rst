Exercise 1: Hello World
#######################

The Hello World sample, adapted `from the Zephyr tree`_. It prints the board
target for which the app was built to the console, once every two seconds.

Using this sample you will learn:

* How to build and flash a Zephyr application for the badge
* That Kconfig symbols are accessible to your programs
* How a board that is not part of Zephyr reaches the build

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

   $ workshop run zephyr-badge-training -- build -p always -b xiao_ee05/esp32s3/procpu 01_helloworld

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

When the app runs it prints, every two seconds:

.. code-block::

   Hello World! xiao_ee05/esp32s3/procpu

.. _from the Zephyr tree: https://github.com/zephyrproject-rtos/zephyr/tree/main/samples/hello_world
