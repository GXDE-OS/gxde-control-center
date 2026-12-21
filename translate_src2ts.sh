#!/bin/bash
cd `dirname $0`
/usr/lib/qt6/bin/lupdate -recursive src/frame/ src/quick/ -ts translations/gxde-control-center_*.ts