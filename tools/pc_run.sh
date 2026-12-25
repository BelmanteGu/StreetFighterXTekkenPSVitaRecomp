#!/bin/bash
# pc_run.sh <last frame> <a picture every n frames> "<RECOMP_INPUT script>" ["NAME=VALUE ..."]: a scripted run on the PC without a window; the
# pictures and test.log in <game library>/recomp/test
cd $(dirname $0)/../nativ; TEST_FRAMES=$1 SHOT_EVERY=$2 TEST_INPUT="$3" EXTRA_ENV="$4" TEST_TIMEOUT=${T:-170} ../tools/lim.sh timeout ${T:-170} ./vitarecomp test PCSE00005 2>&1 | tail -3 | cut -c1-300
