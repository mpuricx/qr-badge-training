Exercise 5: Badge to Golioth over Bluetooth
###########################################

The badge of exercise 4 with the WiFi transport replaced by Bluetooth Low
Energy: the badge talks to a gateway in range, and the gateway talks to
`Golioth`_. ``src/cloud.c`` is unchanged, which is the point of `Pouch`_.
As committed, the badge advertises but does not wait for the exchange. In the
exercise you complete ``src/transport_ble.c``.

Using this sample you will learn:

* How Pouch separates what is exchanged from how it travels
* How a device asks a gateway for a sync through its advertisement
* How to wait for an asynchronous event with a semaphore and a timeout

This exercise needs a running Pouch gateway in Bluetooth range. Your trainer
provides it.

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

   $ workshop run zephyr-badge-training -- build -p always -b xiao_ee05/esp32s3/procpu 05_badge_ble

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

KEY1 and KEY2 work as in exercise 3. KEY3 advertises until a gateway has
carried one exchange, then shows the status page with the result:

.. code-block::

   Cloud: synced over Bluetooth

.. _Golioth: https://golioth.io
.. _Pouch: https://github.com/golioth/pouch
