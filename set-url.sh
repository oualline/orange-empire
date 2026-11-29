#!/usr/bin/bash

if [ $LOGNAME == "sdo" ] ; then
	echo git remote set-url origin /media/sdo/FLAT/GARDEN/git
else
	echo git remote set-url origin /mnt/usb/GARDEN/git
fi
