#!/bin/sh
# Minimal QNX 7.1 Print Manager command test.
# First start printmgr manually in another QNX terminal:
#   cd /tmp
#   ./printmgr &
# Then run:
#   sh /tmp/acceptance-test.sh

echo "===================================="
echo " PRINT MANAGER COMMAND TEST"
echo "===================================="

echo "----- HELP -----"
cat /dev/local/printmgr-help

echo "----- INITIAL STATUS -----"
cat /dev/local/printmgr

echo "----- SUBMIT JOBS -----"
echo "submit A 3 1" > /dev/local/printmgr
sleep 1
echo "submit A 2 2" > /dev/local/printmgr
echo "submit B 4 3" > /dev/local/printmgr
sleep 1

echo "----- PAUSE PRINTER A -----"
echo "pause A" > /dev/local/printmgr
sleep 1
echo "submit A 2 1" > /dev/local/printmgr

echo "----- RESUME PRINTER A -----"
echo "resume A" > /dev/local/printmgr

echo "----- PAUSE AND RESUME PRINTER B -----"
echo "pause B" > /dev/local/printmgr
sleep 1
echo "resume B" > /dev/local/printmgr

echo "----- CANCEL COMMAND PARSING -----"
echo "cancel 999999" > /dev/local/printmgr

echo "----- INVALID COMMANDS -----"
echo "submit C 3 1" > /dev/local/printmgr
echo "submit A 0 1" > /dev/local/printmgr
echo "submit A 3 9" > /dev/local/printmgr
echo "pause C" > /dev/local/printmgr
echo "resume C" > /dev/local/printmgr
echo "badcommand" > /dev/local/printmgr

echo "----- STATISTICS -----"
echo "stats" > /dev/local/printmgr
sleep 1

echo "----- RESET STATISTICS -----"
echo "reset" > /dev/local/printmgr
echo "stats" > /dev/local/printmgr

echo "----- FINAL DEVICE STATUS -----"
cat /dev/local/printmgr

echo "===================================="
echo " COMMAND TESTS SENT"
echo "===================================="
echo "When finished, shut down printmgr manually with:"
echo "echo quit > /dev/local/printmgr"
