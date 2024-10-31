bash common.sh

apt-get -qq -y -o=Dpkg::Use-Pty=0 install vim i2c-tools libusb-1.0-0-dev wiringpi screen rsync libftdi1-dev
# removed insserv 
apt-get -qq -y -o=Dpkg::Use-Pty=0 autoremove


# Now taken care of by the systemd module below
#update-rc.d hwclock.sh enable

# Taken care of below?
#if ( grep -s /etc/modules i2c-dev ) ; then
#    echo "modules.conf correct"
#else
#    echo "i2c-bcm2708" >>  /etc/modules-load.d/modules.conf 
#    echo "i2c-dev" >>  /etc/modules-load.d/modules.conf 
#fi

chown -R pi:pi /home/pi
(cd /home/pi/orange/programs/rtc;make install)

# RTC
if false; then
    # This appears to not be needed as this should work
    #rm -f /etc/init.d/hwclock.sh
    #mv ./etc/init.d/hwclock.sh /etc/init.d

    if ( grep -s /etc/modules rtc-ds1307 ) ; then
	echo "modules correct"
    else
	echo "rtc-ds1307" >>  /etc/modules-load.d/modules.conf 
    fi

    echo ds1307 0x68 > /sys/class/i2c-adapter/i2c-1/new_device

    mkdir -p /etc/conf.d
    cp /root/etc/rtc-i2c           /etc/conf.d/rtc-i2c 
    cp /root/etc/rtc-i2c.conf      /etc/modules-load.d/rtc-i2c.conf 
    cp /root/etc/rtc-i2c.rules     /etc/udev/rules.d/rtc-i2c.rules 
    cp /root/etc/rtc-i2c.service   /lib/systemd/system/rtc-i2c.service
fi

sed -i -e 's/#dtparam=i2c_arm=on/dtparam=i2c_arm=on/' /boot/config.txt

systemctl daemon-reload
systemctl enable rtc-i2c

# 
rm -f ~garden/bin/*
su -c "(cd /home/pi/orange/programs;make;make install)" pi
