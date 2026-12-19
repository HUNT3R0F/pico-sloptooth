#!/usr/bin/env bash
# Host-side simulation of the HCI bridge. Needs only gcc.
set -e
cd "$(dirname "$0")"
gcc -std=gnu11 -Wall -Wextra -DPICOLINK_HOST_TEST -Istubs -I../src \
    bridge_sim.c ../src/hci_bridge.c -o /tmp/bridge_sim
/tmp/bridge_sim
