#!/usr/bin/bash

if [ $LOGNAME == "sdo" ] ; then
	echo git remote set-url /media/sdo/FLAT/GARDEN/git
else
	echo git remote set-url /mnt/usb/GARDEN/git
fi
