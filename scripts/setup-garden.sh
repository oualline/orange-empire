if [[ "$-" == *x* ]]; then
    # "set -x is enabled"
    DEBUG=-x
else
    # "set -x is not enabled"
    DEBUG=""
fi

if [ ! -f common.done ] ; then
    bash $DEBUG common.sh
fi

apt-get -qq -y -o=Dpkg::Use-Pty=0 install i2c-tools libusb-1.0-0-dev libftdi1-dev libgpiod-dev libftdi1-dev

# removed insserv 
apt-get -qq -y -o=Dpkg::Use-Pty=0 autoremove

# RTC
if false; then
    # Now taken care of by the systemd module below
    #update-rc.d hwclock.sh enable

    # Taken care of below?
    #if ( grep -s /etc/modules i2c-dev ) ; then
    #    echo "modules.conf correct"
    #else
    #    echo "i2c-bcm2708" >>  /etc/modules-load.d/modules.conf 
    #    echo "i2c-dev" >>  /etc/modules-load.d/modules.conf 
    #fi

    (cd /home/dev/orange/programs/rtc;make install)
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

    sed -i -e 's/#dtparam=i2c_arm=on/dtparam=i2c_arm=on/' /boot/config.txt

    systemctl daemon-reload
    systemctl enable rtc-i2c
fi

# 
rm -f ~garden/bin/*
su -c "(cd /home/dev/orange/programs;make;make install)" dev
