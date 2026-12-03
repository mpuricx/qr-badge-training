Exercise 4: Badge to Golioth over WiFi
######################################

The finished badge of exercise 3, connected to `Golioth`_ with `Pouch`_ over
WiFi. As committed, pressing KEY3 syncs with Golioth but exchanges nothing
useful. In the exercise you report the battery level to the cloud, and change
the name on the badge from the cloud.

Using this sample you will learn:

* What Pouch is and how an application uses it
* How a device proves its identity with a certificate and a private key, and
  how to store them on the device instead of in the firmware
* How to report data to Golioth's Stream service
* How to receive values from Golioth's Settings service

The files that are new compared to exercise 3:

* ``src/cloud.c`` -- what the badge sends and receives; the file you work in
* ``src/transport_wifi.c`` -- WiFi and the HTTPS connection to the gateway
* ``src/credentials.c`` -- loads the certificate and key from the file system
* ``src/details.c`` -- keeps name, title and company across restarts
* ``app.overlay`` -- the LittleFS file system

No certificate, key or WiFi password is part of this repository.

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

   $ workshop run zephyr-badge-training -- build -p always -b xiao_ee05/esp32s3/procpu 04_badge_wifi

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

KEY1 and KEY2 work as in exercise 3. KEY3 joins the stored WiFi network, syncs
with Golioth and shows the status page with the result:

.. code-block::

   Cloud: synced over WiFi

.. _Golioth: https://golioth.io
.. _Pouch: https://github.com/golioth/pouch
